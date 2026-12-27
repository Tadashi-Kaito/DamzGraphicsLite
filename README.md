# DamzGraphicsLite

Lightweight graphics enhancement plugin for GTA San Andreas Android.

## Target
- GTA SA Android 2.10
- ARM64 only (`arm64-v8a`)
- Android NDK r26d / `ndk-build`
- Intended device baseline: Redmi 9C-class hardware
- Performance objective: 30–40 FPS where device and game workload allow it; not a guaranteed frame rate.

## AML compatibility
- Uses AML's established `MYMOD`, `NEEDGAME`, `ON_MOD_PRELOAD`, and `ON_MOD_LOAD` declarations.
- Build workflow pins AML headers at `84abff8a0c8606b9e8147030171ccad5c3be4500`.
- The pinned `iaml.h` declares `IAML_VER 01030000`; this is the interface-header version.
- Config storage uses AML's `GetAndroidDataPath()` instead of a hard-coded Android storage path.

## Current status (v0.1.9)
- [x] ARM64 shared-library build with NDK r26d
- [x] AML metadata and GTA SA package restriction
- [x] Config path resolution using AML Android data directory
- [x] Settings parser and default `settings.ini` creation
- [x] User-confirmed successful game startup: v0.1.1, v0.1.3, v0.1.7, and v0.1.9
- [x] User-confirmed black-screen regressions: v0.1.6 and v0.1.8; do not install those versions
- [ ] Validate v0.1.9 settings persistence and exact runtime path
- [ ] Research and validate a renderer integration path without game-event callbacks or unverified hooks
- [ ] Implement graphics changes in isolated, reversible stages
- [ ] In-game settings UI
- [ ] FPS and visual-quality profiling on Redmi 9C

## Config file
The plugin resolves its base folder from AML at runtime and uses:
`<AML Android data path>/DamzMods/DamzGraphicsLite/settings.ini`

Available keys and accepted ranges:
- `preset`: 0–2
- `sharpening`: 0.00–1.00
- `texture_clarity`: 0.00–1.00
- `lighting`: 0.00–1.00
- `contrast`: 0.50–1.50
- `night_brightness`: 0.50–2.00

These values are currently parsed and logged only. They do not change game rendering yet.

## Stability notes
The v0.1.6 build added a read-only callback to the game's 2D drawing event and produced a black screen on the user's device. The exact low-level cause has not been proven. v0.1.7 removed that callback and restored the safe config-only implementation; the user confirmed it launched. v0.1.8 added a directory validation change and also produced a black screen; v0.1.9 rolled back to the v0.1.7 implementation and the user confirmed it launched successfully.

Do not reintroduce drawing-event callbacks, RenderWare hooks, or render-state changes until their lifecycle and compatibility are independently verified. A successful compile alone does not establish runtime safety.

## Graphics approach
Sharpening and filtering can improve perceived clarity but cannot recreate detail missing from source textures. Actual vehicle and road detail improvements require compatible replacement textures. Any future rendering change must be measured for visual impact and frame-time cost on Redmi 9C-class hardware.

## Credits
- AML headers: RusJJ / AndroidModLoader.
- GTA SA Android RenderWare SDK declarations: 0xavion / gtasa-android-plugins-base.

## Build
GitHub Actions builds `libs/arm64-v8a/libDamzGraphicsLite64.so` and uploads it as the `DamzGraphicsLite64` artifact.
