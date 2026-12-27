#include <mod/amlmod.h>
#include <android/log.h>

// GTA SA Android 2.10 ARM64 RenderWare declarations (compile-time foundation).
#include <plugin-sdk/game_sa/plugin.h>
#include <plugin-sdk/game_sa/Events.h>
#include <plugin-sdk/renderware/RwRender.h>

#if !defined(IAML_VER) || IAML_VER < 01030000
#error "DamzGraphicsLite requires the baseline AML interface declarations (IAML_VER 1.3.0 or newer)."
#endif

#if !defined(AML64)
#error "DamzGraphicsLite is built for arm64-v8a only."
#endif

#define DAMZ_LOGI(...) __android_log_print(ANDROID_LOG_INFO, "DamzGraphicsLite", __VA_ARGS__)

MYMOD(net.damz.graphicslite, DamzGraphicsLite, 0.1.0, DamzMods)
NEEDGAME(com.rockstargames.gtasa)

static void ProbeRenderWareSymbols()
{
    if (!aml)
    {
        DAMZ_LOGI("AML interface unavailable; skipping RenderWare symbol probe.");
        return;
    }

    void* gameHandle = aml->GetLibHandle("libGTASA.so");
    if (!gameHandle)
    {
        DAMZ_LOGI("libGTASA.so handle unavailable; skipping RenderWare symbol probe.");
        return;
    }

    struct SymbolProbe
    {
        const char* label;
        const char* symbol;
    };

    static const SymbolProbe probes[] = {
        {"RenderStateVectorGetDefault", "_Z46RxRenderStateVectorGetDefaultRenderStateVectorv"},
        {"RenderStateVectorSetDefault", "_Z46RxRenderStateVectorSetDefaultRenderStateVectorP19RxRenderStateVector"},
        {"RenderStateVectorCreate", "_Z25RxRenderStateVectorCreatei"},
        {"RenderStateVectorDestroy", "_Z26RxRenderStateVectorDestroyP19RxRenderStateVector"},
        {"RwRenderStateSet", "_Z16RwRenderStateSet13RwRenderStatePv"},
        {"RwRenderStateGet", "_Z16RwRenderStateGet13RwRenderStatePv"},
        {"RwTextureSetMipmapping", "_Z22RwTextureSetMipmappingi"},
        {"RwTextureGetMipmapping", "_Z22RwTextureGetMipmappingv"},
        {"RwTextureSetAutoMipmapping", "_Z26RwTextureSetAutoMipmappingi"},
        {"RwTextureGetAutoMipmapping", "_Z26RwTextureGetAutoMipmappingv"},
    };

    for (const SymbolProbe& probe : probes)
    {
        const uintptr_t address = aml->GetSym(gameHandle, probe.symbol);
        DAMZ_LOGI("RenderWare symbol %s: %s", probe.label, address ? "found" : "missing");
    }
}

static void OnRenderWareInitialized()
{
    DAMZ_LOGI("RenderWare initialization completed; checking runtime symbols.");
    ProbeRenderWareSymbols();
}

ON_MOD_PRELOAD()
{
    DAMZ_LOGI("DamzGraphicsLite loading (GTA SA Android arm64)");
}

ON_MOD_LOAD()
{
    DAMZ_LOGI("DamzGraphicsLite loaded.");
    DAMZ_LOGI("AML interface header baseline: %08X", IAML_VER);

    // Install the callback only when the exact GTA SA 2.10 symbol resolves.
    // The callback runs after InitialiseRenderWare returns; it does not alter game state.
    void* gameHandle = aml ? aml->GetLibHandle("libGTASA.so") : nullptr;
    const uintptr_t initRwAddress = gameHandle
        ? aml->GetSym(gameHandle, "_ZN5CGame20InitialiseRenderWareEv")
        : 0;

    if (initRwAddress)
    {
        Events::initRwEvent += OnRenderWareInitialized;
        DAMZ_LOGI("RenderWare init event registered.");
    }
    else
    {
        DAMZ_LOGI("RenderWare init event symbol unavailable; runtime probe deferred.");
    }

    DAMZ_LOGI("Graphics modifications remain disabled pending runtime validation.");
}
