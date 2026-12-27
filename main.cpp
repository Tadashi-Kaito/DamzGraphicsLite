#include <mod/amlmod.h>
#include <android/log.h>

#if !defined(IAML_VER) || IAML_VER < 01030000
#error "DamzGraphicsLite requires the baseline AML interface declarations (IAML_VER 1.3.0 or newer)."
#endif

#if !defined(AML64)
#error "DamzGraphicsLite is built for arm64-v8a only."
#endif

#define DAMZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "DamzGraphicsLite", __VA_ARGS__)

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.1, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.1 preload (safe startup build).");
}

ON_MOD_LOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.1 loaded.");
    DAMZ_LOGI("Safe startup mode: RenderWare callbacks, symbol probes, and hooks are disabled.");
    DAMZ_LOGI("No game rendering state is read or modified.");
}
