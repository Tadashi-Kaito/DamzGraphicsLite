#include <mod/amlmod.h>
#include <android/log.h>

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
    DAMZ_LOGI("Graphics hooks remain disabled until GTA SA 2.10 targets are verified.");
}
