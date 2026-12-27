# DamzGraphicsLite

Lightweight graphics enhancement plugin for GTA San Andreas Android.

## Target
- GTA SA Android 2.10
- ARM64 only (`arm64-v8a`)
- Android NDK r26d / `ndk-build`
- Intended device baseline: Redmi 9C-class hardware
- Performance objective: 30–40 FPS where the device and game workload allow it; this is not a guaranteed frame rate.

## AML compatibility strategy
- Uses the long-standing `MYMOD`, `NEEDGAME`, `ON_MOD_PRELOAD`, and `ON_MOD_LOAD` declarations only.
- Build workflow pins the AML header snapshot at `84abff8a0c8606b9e8147030171ccad5c3be4500`.
- The pinned `iaml.h` declares `IAML_VER 01030000`. This is the interface-header version, not the AML app/core version.
- Config storage now uses the documented AML `GetAndroidDataPath()` interface instead of a hard-coded `/sdcard/Android/data/... ` path.

## Current implementation status
- [x] ARM64 shared-library build
- [x] AML mod metadata and GTA SA package restriction
- [x] Minimal safe-startup build (v0.1.1)
- [x] Read-only renderer symbol diagnostics (v0.1.2–v0.1.3)
- [x] Persistent settings parser and default config creation
- [x] Config path resolved from AML Android data directory (v0.1.5)
- [x] Read-only `Render2dStuff` event lifecycle diagnostic (v0.1.6; no RenderWare state changes)
- [x] Runtime startup test for v0.1.1 and v0.1.3 reported successful by the user
- [ ] Runtime startup/config-file test for v0.1.5 (pending)
- [ ] Confirm v0.1.6 drawing-event diagnostic on device
- [ ] Diagnose previous black-screen regression
- [ ] Reintroduce RenderWare state access only after a clean startup test
- [ ] Enable and validate actual graphics-setting changes
- [ ] In-game settings UI
- [ ] FPS and visual-quality profiling on Redmi 9C

## Config file
The plugin resolves its base folder from AML at runtime, then creates:
`<AML Android data path>/DamzMods/DamzGraphicsLite/settings.ini`
The exact absolute path is logged as `Resolved config path`. The plugin logs directory-creation and file-write failures instead of silently ignoring them.

## Black-screen regression / safe startup
The previous v0.1.0 build compiled successfully but caused a black screen when installed. The user confirmed GTA SA starts normally when the plugin is removed. The exact runtime fault is not yet proven.

Version 0.1.1 disabled all RenderWare symbol lookups, initialization callbacks, and hooks. The user confirmed the game starts with v0.1.1; v0.1.3's read-only symbol probe was also reported to start successfully. Version 0.1.5 changes only config-path resolution and file diagnostics. Version 0.1.6 adds one read-only callback to the documented `Events::drawingEvent` (`Render2dStuff`) event so its runtime lifecycle can be verified. The callback only logs once; it does not call RenderWare functions, read or change render states, or install custom hooks. Renderer work remains gated on a clean startup test and verified API/lifecycle research.

## Graphics approach
Sharpening/filtering can improve perceived clarity but cannot recreate detail missing from source textures; real vehicle/road detail improvements require compatible replacement textures. Any future filtering override must be validated against RenderWare state lifetime and the game's render pipeline, with a low-cost default suitable for Redmi 9C-class hardware.

## Credits
- AML headers: RusJJ / AndroidModLoader.
- GTA SA Android RenderWare SDK declarations: 0xavion / gtasa-android-plugins-base (MIT; upstream license retained in its repository).

## Build
GitHub Actions builds `libs/arm64-v8a/libDamzGraphicsLite64.so` and uploads it as the `DamzGraphicsLite64` artifact.
