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
    };

    for (const SymbolProbe& probe : probes)
    {
        const uintptr_t address = aml->GetSym(gameHandle, probe.symbol);
        DAMZ_LOGI("RenderWare symbol %s: %s", probe.label, address ? "found" : "missing");
    }
}

static void ProbeDefaultTextureFilter()
{
    if (!aml)
        return;

    void* gameHandle = aml->GetLibHandle("libGTASA.so");
    if (!gameHandle)
        return;

    const uintptr_t address = aml->GetSym(
        gameHandle,
        "_Z46RxRenderStateVectorGetDefaultRenderStateVectorv"
    );
    if (!address)
    {
        DAMZ_LOGI("Default RenderWare state vector getter unavailable.");
        return;
    }

    using GetDefaultStateVectorFn = const RxRenderStateVector* (*)();
    const auto getDefaultStateVector =
        reinterpret_cast<GetDefaultStateVectorFn>(address);

    const RxRenderStateVector* state = getDefaultStateVector();
    if (!state)
    {
        DAMZ_LOGI("Default RenderWare state vector is null.");
        return;
    }

    const char* filterName = "unknown";
    switch (state->FilterMode)
    {
        case rwFILTERNEAREST: filterName = "nearest"; break;
        case rwFILTERLINEAR: filterName = "bilinear"; break;
        case rwFILTERMIPNEAREST: filterName = "mip-nearest"; break;
        case rwFILTERMIPLINEAR: filterName = "mip-bilinear"; break;
        case rwFILTERLINEARMIPNEAREST: filterName = "trilinear-nearest"; break;
        case rwFILTERLINEARMIPLINEAR: filterName = "trilinear"; break;
        default: break;
    }

    DAMZ_LOGI("Default RenderWare texture filter: %s (%u)",
              filterName, static_cast<unsigned>(state->FilterMode));
}

// Diagnostic pass-through hook. It deliberately forwards every render state
// unchanged; no texture-filter override is enabled until runtime traffic is verified.
static decltype(RwRenderStateSet) g_originalRenderStateSet = nullptr;
static bool g_loggedFirstFilterState = false;
static bool g_hookInstallAttempted = false;

static RwBool HookRwRenderStateSet(RwRenderState state, void* value)
{
    if (state == rwRENDERSTATETEXTUREFILTER && !g_loggedFirstFilterState)
    {
        g_loggedFirstFilterState = true;
        DAMZ_LOGI("Texture-filter state reached the hook; forwarding unchanged.");
    }

    if (!g_originalRenderStateSet)
        return false;

    return g_originalRenderStateSet(state, value);
}

static void InstallRenderStateDiagnosticHook()
{
    if (g_hookInstallAttempted)
        return;
    g_hookInstallAttempted = true;

    if (!aml)
    {
        DAMZ_LOGI("AML interface unavailable; render-state hook skipped.");
        return;
    }

    void* gameHandle = aml->GetLibHandle("libGTASA.so");
    if (!gameHandle)
    {
        DAMZ_LOGI("libGTASA.so handle unavailable; render-state hook skipped.");
        return;
    }

    const uintptr_t address = aml->GetSym(
        gameHandle, "_Z16RwRenderStateSet13RwRenderStatePv");
    if (!address)
    {
        DAMZ_LOGI("RwRenderStateSet symbol unavailable; hook skipped.");
        return;
    }

    void* original = nullptr;
    const bool installed = aml->Hook(
        reinterpret_cast<void*>(address),
        reinterpret_cast<void*>(&HookRwRenderStateSet),
        &original);

    if (!installed || !original)
    {
        DAMZ_LOGI("RwRenderStateSet diagnostic hook installation failed.");
        return;
    }

    g_originalRenderStateSet =
        reinterpret_cast<decltype(RwRenderStateSet)>(original);
    DAMZ_LOGI("RwRenderStateSet diagnostic pass-through hook installed.");
}

static void OnRenderWareInitialized()
{
    DAMZ_LOGI("RenderWare initialization completed; checking runtime symbols.");
    ProbeRenderWareSymbols();
    ProbeDefaultTextureFilter();
    // Install only after the renderer has finished initialization, avoiding
    // interception during RenderWare startup and duplicate hooks on re-entry.
    InstallRenderStateDiagnosticHook();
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

    DAMZ_LOGI("RenderWare diagnostics will run after renderer initialization.");
}
