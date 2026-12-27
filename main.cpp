#include <mod/amlmod.h>
#include <android/log.h>
#include <plugin-sdk/game_sa/plugin.h>
#include <atomic>
#include <plugin-sdk/renderware/RwTexture.h>
#include <plugin-sdk/renderware/RwRaster.h>
#include <cstdint>
#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <sys/stat.h>

#if !defined(IAML_VER) || IAML_VER < 01030000
#error "DamzGraphicsLite requires the baseline AML interface declarations (IAML_VER 1.3.0 or newer)."
#endif

#if !defined(AML64)
#error "DamzGraphicsLite is built for arm64-v8a only."
#endif

#define DAMZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "DamzGraphicsLite", __VA_ARGS__)

struct GraphicsConfig
{
    int preset = 0;
    float sharpening = 0.0f;
    float textureClarity = 0.0f;
    float lighting = 0.0f;
    float contrast = 1.0f;
    float nightBrightness = 1.0f;
    int textureFiltering = 0;
    int textureFilterMode = 6;
};

static GraphicsConfig gConfig;
static char gConfigDir[512] = {};
static char gConfigFile[640] = {};

using TextureStreamReadFn = RwTexture* (*)(RwStream*);
using RasterGetNumLevelsFn = RwInt32 (*)(RwRaster*);

static TextureStreamReadFn gOriginalTextureStreamRead = nullptr;
static RasterGetNumLevelsFn gRasterGetNumLevels = nullptr;
static std::atomic<bool> gLoggedFirstFilteredTexture{false};

static float ClampFloat(float value, float minValue, float maxValue, float fallback)
{
    if (value != value) return fallback;
    return std::max(minValue, std::min(value, maxValue));
}

static bool BuildConfigPaths()
{
    if (!aml)
    {
        DAMZ_LOGI("AML interface is unavailable; config path cannot be resolved.");
        return false;
    }

    const char* androidDataPath = aml->GetAndroidDataPath();
    if (!androidDataPath || !androidDataPath[0])
    {
        DAMZ_LOGI("AML returned an empty Android data path; config path cannot be resolved.");
        return false;
    }

    int dirLength = std::snprintf(gConfigDir, sizeof(gConfigDir),
                                  "%s/DamzMods/DamzGraphicsLite", androidDataPath);
    if (dirLength <= 0 || static_cast<size_t>(dirLength) >= sizeof(gConfigDir))
    {
        DAMZ_LOGI("Config directory path is too long.");
        return false;
    }

    int fileLength = std::snprintf(gConfigFile, sizeof(gConfigFile),
                                   "%s/settings.ini", gConfigDir);
    if (fileLength <= 0 || static_cast<size_t>(fileLength) >= sizeof(gConfigFile))
    {
        DAMZ_LOGI("Config file path is too long.");
        return false;
    }

    DAMZ_LOGI("Resolved config path: %s", gConfigFile);
    return true;
}

static bool EnsureDirectory(const char* path)
{
    if (mkdir(path, 0775) == 0 || errno == EEXIST)
        return true;

    DAMZ_LOGI("Could not create directory %s (errno=%d).", path, errno);
    return false;
}

static bool EnsureConfigDirectory()
{
    char parentDir[512] = {};
    const char* suffix = "/DamzMods/DamzGraphicsLite";
    size_t fullLength = std::strlen(gConfigDir);
    size_t suffixLength = std::strlen(suffix);
    if (fullLength <= suffixLength || fullLength >= sizeof(parentDir))
    {
        DAMZ_LOGI("Invalid config directory path.");
        return false;
    }

    std::memcpy(parentDir, gConfigDir, fullLength - suffixLength);
    parentDir[fullLength - suffixLength] = '\0';

    char damzModsDir[512] = {};
    int parentLength = std::snprintf(damzModsDir, sizeof(damzModsDir), "%s/DamzMods", parentDir);
    if (parentLength <= 0 || static_cast<size_t>(parentLength) >= sizeof(damzModsDir))
        return false;

    return EnsureDirectory(damzModsDir) && EnsureDirectory(gConfigDir);
}

static void LoadConfig()
{
    if (!BuildConfigPaths() || !EnsureConfigDirectory())
        return;

    FILE* file = std::fopen(gConfigFile, "r");
    if (!file)
    {
        DAMZ_LOGI("Config not found or unreadable (errno=%d).", errno);
        return;
    }

    char line[160];
    while (std::fgets(line, sizeof(line), file))
    {
        char key[64] = {};
        char value[64] = {};
        if (std::sscanf(line, " %63[^=]= %63s", key, value) != 2)
            continue;

        if (!std::strcmp(key, "preset"))
            gConfig.preset = std::max(0, std::min(std::atoi(value), 2));
        else if (!std::strcmp(key, "sharpening"))
            gConfig.sharpening = ClampFloat(std::strtof(value, nullptr), 0.0f, 1.0f, 0.0f);
        else if (!std::strcmp(key, "texture_clarity"))
            gConfig.textureClarity = ClampFloat(std::strtof(value, nullptr), 0.0f, 1.0f, 0.0f);
        else if (!std::strcmp(key, "lighting"))
            gConfig.lighting = ClampFloat(std::strtof(value, nullptr), 0.0f, 1.0f, 0.0f);
        else if (!std::strcmp(key, "contrast"))
            gConfig.contrast = ClampFloat(std::strtof(value, nullptr), 0.5f, 1.5f, 1.0f);
        else if (!std::strcmp(key, "night_brightness"))
            gConfig.nightBrightness = ClampFloat(std::strtof(value, nullptr), 0.5f, 2.0f, 1.0f);
        else if (!std::strcmp(key, "texture_filtering"))
            gConfig.textureFiltering = std::max(0, std::min(std::atoi(value), 1));
        else if (!std::strcmp(key, "texture_filter_mode"))
        {
            const int mode = std::atoi(value);
            gConfig.textureFilterMode = (mode == 2 || mode == 6) ? mode : 6;
        }
    }
    std::fclose(file);
    DAMZ_LOGI("Config loaded: preset=%d sharpen=%.2f clarity=%.2f lighting=%.2f contrast=%.2f night=%.2f.",
              gConfig.preset, gConfig.sharpening, gConfig.textureClarity,
              gConfig.lighting, gConfig.contrast, gConfig.nightBrightness);
    DAMZ_LOGI("Texture filtering: enabled=%d requested_mode=%d.",
              gConfig.textureFiltering, gConfig.textureFilterMode);
}

static void SaveDefaultConfigIfMissing()
{
    if (!gConfigFile[0] && !BuildConfigPaths())
        return;

    FILE* file = std::fopen(gConfigFile, "r");
    if (file)
    {
        std::fclose(file);
        DAMZ_LOGI("Existing settings.ini found; keeping user values.");
        return;
    }

    file = std::fopen(gConfigFile, "w");
    if (!file)
    {
        DAMZ_LOGI("Could not create %s (errno=%d).", gConfigFile, errno);
        return;
    }

    bool writeOk = std::fputs(
        "# DamzGraphicsLite settings. Texture filtering is opt-in and disabled by default.\n"
        "preset=0\n"
        "sharpening=0.00\n"
        "texture_clarity=0.00\n"
        "lighting=0.00\n"
        "contrast=1.00\n"
        "night_brightness=1.00\n"
        "texture_filtering=0\n"
        "texture_filter_mode=6\n",
        file) >= 0;
    bool closeOk = std::fclose(file) == 0;

    if (writeOk && closeOk)
        DAMZ_LOGI("Default settings.ini created at %s.", gConfigFile);
    else
        DAMZ_LOGI("Writing settings.ini failed at %s.", gConfigFile);
}


static void ProbeTextureSymbols()
{
    // Read-only symbol lookup only. These functions are never called in this build.
    if (!aml)
    {
        DAMZ_LOGI("AML interface unavailable; texture symbol probe skipped.");
        return;
    }

    void* gameHandle = aml->GetLibHandle("libGTASA.so");
    if (!gameHandle)
    {
        DAMZ_LOGI("libGTASA.so handle unavailable; texture symbol probe skipped.");
        return;
    }

    struct SymbolProbe
    {
        const char* label;
        const char* name;
    };

    const SymbolProbe probes[] = {
        {"RwTexDictionaryGtaStreamRead", "_Z28RwTexDictionaryGtaStreamReadP8RwStream"},
        {"RwTextureGtaStreamRead", "_Z22RwTextureGtaStreamReadP8RwStream"},
        {"RwTexDictionaryForAllTextures",
         "_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_"},
        {"RwTexDictionaryForAllTexDictionaries",
         "_Z36RwTexDictionaryForAllTexDictionariesPFP15RwTexDictionaryS0_PvES1_"},
        {"RwRasterGetNumLevels", "_Z20RwRasterGetNumLevelsP8RwRaster"}
    };

    for (const SymbolProbe& probe : probes)
    {
        const uintptr_t address = aml->GetSym(gameHandle, probe.name);
        DAMZ_LOGI("%s: %s (%p).",
                  probe.label,
                  address ? "found" : "not found",
                  reinterpret_cast<void*>(address));
    }

    DAMZ_LOGI("Read-only texture probe complete; no texture API calls, callbacks, hooks, or rendering changes.");
}


static RwTexture* HookedTextureStreamRead(RwStream* stream)
{
    if (!gOriginalTextureStreamRead)
        return nullptr;

    RwTexture* texture = gOriginalTextureStreamRead(stream);
    if (!texture)
        return nullptr;

    const RwUInt32 requestedMode =
        static_cast<RwUInt32>(gConfig.textureFilterMode == 2 ? 2 : 6);

    RwUInt32 selectedMode = 2; // Bilinear fallback for textures without mip levels.
    if (requestedMode == 2)
    {
        selectedMode = 2;
    }
    else if (texture->raster && gRasterGetNumLevels &&
             gRasterGetNumLevels(texture->raster) > 1)
    {
        selectedMode = 6; // Trilinear, only when a mip chain exists.
    }

    // Preserve U/V addressing flags; replace only the low-byte filter mode.
    texture->filterAddressing =
        (texture->filterAddressing & ~static_cast<RwUInt32>(0xFFu)) | selectedMode;

    if (!gLoggedFirstFilteredTexture.exchange(true))
    {
        DAMZ_LOGI("Texture filter applied to streamed texture: mode=%u, mip_levels=%d.",
                  selectedMode,
                  (texture->raster && gRasterGetNumLevels)
                      ? gRasterGetNumLevels(texture->raster) : 0);
    }

    return texture;
}

static void InstallTextureFilteringIfEnabled()
{
    if (!gConfig.textureFiltering)
    {
        DAMZ_LOGI("Per-texture filtering is disabled by settings.ini; no hook installed.");
        return;
    }

    if (!aml)
    {
        DAMZ_LOGI("AML interface unavailable; per-texture filtering remains disabled.");
        return;
    }

    void* gameHandle = aml->GetLibHandle("libGTASA.so");
    if (!gameHandle)
    {
        DAMZ_LOGI("libGTASA.so handle unavailable; per-texture filtering remains disabled.");
        return;
    }

    const uintptr_t textureReadAddress =
        aml->GetSym(gameHandle, "_Z22RwTextureGtaStreamReadP8RwStream");
    if (!textureReadAddress)
    {
        DAMZ_LOGI("RwTextureGtaStreamRead symbol missing; per-texture filtering remains disabled.");
        return;
    }

    const uintptr_t rasterLevelsAddress =
        aml->GetSym(gameHandle, "_Z20RwRasterGetNumLevelsP8RwRaster");
    gRasterGetNumLevels = reinterpret_cast<RasterGetNumLevelsFn>(rasterLevelsAddress);
    if (!gRasterGetNumLevels && gConfig.textureFilterMode == 6)
        DAMZ_LOGI("RwRasterGetNumLevels missing; trilinear requests will safely fall back to bilinear.");

    const bool installed = aml->Hook(
        reinterpret_cast<void*>(textureReadAddress),
        reinterpret_cast<void*>(&HookedTextureStreamRead),
        reinterpret_cast<void**>(&gOriginalTextureStreamRead));

    if (!installed || !gOriginalTextureStreamRead)
    {
        DAMZ_LOGI("Texture stream hook installation failed; filtering remains inactive.");
        gOriginalTextureStreamRead = nullptr;
        return;
    }

    DAMZ_LOGI("Per-texture filtering hook installed. Requested mode=%d; mode 6 requires mip levels.",
              gConfig.textureFilterMode);
}

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.2.1, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.2.1 preload (safe config-only build).");
}

ON_MOD_LOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.2.1 loaded.");
    LoadConfig();
    SaveDefaultConfigIfMissing();
    ProbeTextureSymbols();
    InstallTextureFilteringIfEnabled();
    DAMZ_LOGI("Safe default mode: no event callbacks or rendering hooks are installed unless texture_filtering=1 is explicitly set.");
}
