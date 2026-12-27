#include <mod/amlmod.h>
#include <android/log.h>
#include <cstdint>

#if !defined(IAML_VER) || IAML_VER < 01030000
#error "DamzGraphicsLite requires the baseline AML interface declarations (IAML_VER 1.3.0 or newer)."
#endif

#if !defined(AML64)
#error "DamzGraphicsLite is built for arm64-v8a only."
#endif

#define DAMZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "DamzGraphicsLite", __VA_ARGS__)

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.2, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.2 preload (read-only symbol probe).");
}

ON_MOD_LOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.2 loaded.");

    // Read-only diagnostic: resolve the game library and renderer-init symbol.
    // Never call the resolved address, register callbacks, or install hooks here.
    if (!aml)
    {
        DAMZ_LOGI("AML interface unavailable; renderer symbol probe skipped.");
        return;
    }

    void* gameHandle = aml->GetLibHandle("libGTASA.so");
    if (!gameHandle)
    {
        DAMZ_LOGI("libGTASA.so handle unavailable; renderer symbol probe skipped.");
        return;
    }

    const uintptr_t initRwAddress =
        aml->GetSym(gameHandle, "_ZN5CGame20InitialiseRenderWareEv");

    DAMZ_LOGI("InitialiseRenderWare symbol: %s (address=%p).",
              initRwAddress ? "found" : "not found",
              reinterpret_cast<void*>(initRwAddress));
    DAMZ_LOGI("Read-only probe complete; no callbacks, hooks, or render-state changes.");
}
