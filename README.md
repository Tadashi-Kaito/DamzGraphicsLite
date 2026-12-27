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
- Build workflow pins the AML header snapshot at `84abff8a0c8606b9e8147030171ccad5c3be4500` instead of downloading the moving `main` branch.
- The pinned `iaml.h` declares `IAML_VER 01030000`. This is the interface-header version, not the AML app/core version.
- The compile-time guard rejects older interface declarations. Runtime loading still needs testing with the user's installed AML v1.4 build.
- GTA SA Android 2.10 RenderWare declarations are pinned to `kudanilll/gtasa-android-plugins-base` commit `9b0f47714f3206cbbb2ef5870f276c0fb21155f4`; only headers are included at this stage.

## Current implementation status
- [x] ARM64 shared-library build
- [x] AML mod metadata and GTA SA package restriction
- [x] Android log output
- [ ] Runtime load test in GTA SA Android 2.10
- [ ] Safe graphics-setting implementation
- [ ] In-game settings UI and saved configuration
- [ ] FPS and visual-quality profiling on Redmi 9C

No RenderWare/OpenGL hooks are enabled yet. Unknown game offsets, symbols, and calling conventions are deliberately not guessed. Sharpening/filtering can improve perceived clarity but cannot recreate detail missing from source textures; real vehicle/road detail improvements require compatible replacement textures.

## RenderWare filtering research
- The pinned RenderWare header confirms `rwRENDERSTATETEXTUREFILTER` and filter modes including bilinear (`rwFILTERLINEAR`) and trilinear (`rwFILTERLINEARMIPLINEAR`). The header documents bilinear as the default.
- The available header exposes `RwRenderStateGet` and `RwRenderStateSet`; the current plugin only checks whether their symbols resolve. It does not call them yet.
- No dedicated mipmapping toggle API was found in the pinned RenderWare header. The earlier speculative mipmap symbol probes were removed rather than risking false diagnostics.
- A persistent filter change still needs verification of RenderWare state lifetime and interaction with the game's render pipeline. It will not be enabled until that is confirmed; trilinear filtering may cost extra GPU time on Redmi 9C-class hardware.

## Credits
- AML headers: RusJJ / AndroidModLoader.
- GTA SA Android RenderWare SDK declarations: 0xavion / gtasa-android-plugins-base (MIT; upstream license retained in its repository).

## Build
GitHub Actions builds `libs/arm64-v8a/libDamzGraphicsLite64.so` and uploads it as the `DamzGraphicsLite64` artifact.
