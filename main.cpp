#include <mod/amlmod.h>
#include <android/log.h>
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
#define DAMZ_CONFIG_DIR "/sdcard/Android/data/com.rockstargames.gtasa/files/DamzMods/DamzGraphicsLite"
#define DAMZ_CONFIG_FILE DAMZ_CONFIG_DIR "/settings.ini"

struct GraphicsConfig
{
    int preset = 0;              // 0=Low, 1=Medium, 2=High
    float sharpening = 0.0f;     // reserved; not applied in this safe-config stage
    float textureClarity = 0.0f; // reserved; not applied in this safe-config stage
    float lighting = 0.0f;       // reserved; not applied in this safe-config stage
    float contrast = 1.0f;       // reserved; not applied in this safe-config stage
    float nightBrightness = 1.0f;// reserved; not applied in this safe-config stage
};

static GraphicsConfig gConfig;

static float ClampFloat(float value, float minValue, float maxValue, float fallback)
{
    if (value != value) return fallback;
    return std::max(minValue, std::min(value, maxValue));
}

static void EnsureConfigDirectory()
{
    // Creating an already-existing directory is harmless (EEXIST).
    mkdir("/sdcard/Android/data/com.rockstargames.gtasa/files/DamzMods", 0775);
    mkdir(DAMZ_CONFIG_DIR, 0775);
}

static void LoadConfig()
{
    EnsureConfigDirectory();

    FILE* file = std::fopen(DAMZ_CONFIG_FILE, "r");
    if (!file)
    {
        DAMZ_LOGI("Config not found; writing safe defaults (errno=%d).", errno);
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
    }
    std::fclose(file);
    DAMZ_LOGI("Config loaded: preset=%d sharpen=%.2f clarity=%.2f lighting=%.2f contrast=%.2f night=%.2f.",
              gConfig.preset, gConfig.sharpening, gConfig.textureClarity,
              gConfig.lighting, gConfig.contrast, gConfig.nightBrightness);
}

static void SaveDefaultConfigIfMissing()
{
    FILE* file = std::fopen(DAMZ_CONFIG_FILE, "r");
    if (file)
    {
        std::fclose(file);
        return;
    }

    file = std::fopen(DAMZ_CONFIG_FILE, "w");
    if (!file)
    {
        DAMZ_LOGI("Could not create config file (errno=%d).", errno);
        return;
    }

    std::fputs(
        "# DamzGraphicsLite settings. Values are reserved until renderer support is validated.\n"
        "preset=0\n"
        "sharpening=0.00\n"
        "texture_clarity=0.00\n"
        "lighting=0.00\n"
        "contrast=1.00\n"
        "night_brightness=1.00\n",
        file);
    std::fclose(file);
    DAMZ_LOGI("Default settings.ini created.");
}

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.4, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.4 preload (safe config foundation).");
}

ON_MOD_LOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.4 loaded.");
    LoadConfig();
    SaveDefaultConfigIfMissing();
    DAMZ_LOGI("Config foundation ready. No RenderWare symbols, callbacks, hooks, or graphics changes are active.");
}
