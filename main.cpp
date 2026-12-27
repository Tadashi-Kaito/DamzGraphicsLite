#include <mod/amlmod.h>
#include <android/log.h>

// GTA SA Android 2.10 ARM64 RenderWare declarations (compile-time foundation).
#include <plugin-sdk/game_sa/plugin.h>
#include <plugin-sdk/game_sa/Events.h>
#include <plugin-sdk/renderware/RwRender.h>

#if !defined(IAML_VER) || IAML_VER < 01030000
#error "DamzGraphicsLite requires the baseline AML interface declarations (IAML_VER 1.3.0 or newer)."
#endif

#define DAMZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "DamzGraphicsLite", __VA_ARGS__)

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.0, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    DAMZ_LOGI("DamzGraphicsLite loading (GTA SA Android arm64)");
}

ON_MOD_LOAD()
{
    DAMZ_LOGI("DamzGraphicsLite loaded.");
    DAMZ_LOGI("AML interface header baseline: %08X", IAML_VER);
    DAMZ_LOGI("Graphics hooks remain disabled until GTA SA 2.10 targets are verified.");
}
