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

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.3, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

ON_MOD_PRELOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.3 preload (read-only renderer symbol probe).");
}

ON_MOD_LOAD()
{
    DAMZ_LOGI("DamzGraphicsLite 0.1.3 loaded.");

    // Read-only diagnostics only. Resolve exported symbols, but never call them,
    // register RenderWare callbacks, install hooks, or modify game state.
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
    const uintptr_t renderStateSetAddress =
        aml->GetSym(gameHandle, "RwRenderStateSet");
    const uintptr_t renderStateGetAddress =
        aml->GetSym(gameHandle, "RwRenderStateGet");

    DAMZ_LOGI("InitialiseRenderWare: %s (%p).",
              initRwAddress ? "found" : "not found",
              reinterpret_cast<void*>(initRwAddress));
    DAMZ_LOGI("RwRenderStateSet: %s (%p).",
              renderStateSetAddress ? "found" : "not found",
              reinterpret_cast<void*>(renderStateSetAddress));
    DAMZ_LOGI("RwRenderStateGet: %s (%p).",
              renderStateGetAddress ? "found" : "not found",
              reinterpret_cast<void*>(renderStateGetAddress));
    DAMZ_LOGI("Read-only probe complete; no callbacks, hooks, or render-state changes.");
}
