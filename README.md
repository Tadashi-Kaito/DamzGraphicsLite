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

## Current status
- [x] ARM64 shared-library build with NDK r26d
- [x] AML metadata and GTA SA package restriction
- [x] Config path resolution using AML Android data directory
- [x] Settings parser and default `settings.ini` creation
- [x] User-confirmed successful game startup: v0.1.1, v0.1.3, v0.1.7, and v0.1.9
- [x] Renderer research: per-texture filter metadata and mip-level constraints documented in [RENDERER_RESEARCH.md](RENDERER_RESEARCH.md)
- [ ] Read-only probe of texture-dictionary streaming and iteration symbols (v0.2.0)
- [ ] Verify texture loading call path and game-thread lifecycle on GTA SA 2.10
- [ ] Implement reversible per-texture filtering only after the probe and ABI review
- [ ] In-game settings UI
- [ ] FPS and visual-quality profiling on Redmi 9C

## Known unstable versions
- v0.1.6 and v0.1.8 caused black screens on the user's device. Do not install these versions.
- v0.1.7 and v0.1.9 were confirmed to enter gameplay. v0.1.9 is the current known-stable baseline.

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

## Renderer research
Texture filtering appears to be represented per texture in RenderWare's `RwTexture::filterAddressing` field. This is a better candidate than overriding a global render state, but it still needs a safe point after texture dictionaries are loaded. Mipmapped filter modes must only be selected for rasters with actual mip levels. The Android-specific mipmap-generation warning and source references are documented in [RENDERER_RESEARCH.md](RENDERER_RESEARCH.md).

DamzGraphicsLite will not call `RwTextureRasterGenerateMipmaps()`, register game-event callbacks, or install a renderer hook until the target symbol addresses, ABI, call path, and lifecycle are verified.

## Stability notes
The v0.1.6 build added a callback to the game's 2D drawing event and produced a black screen on the user's device. The exact low-level cause has not been proven. v0.1.7 removed that callback and restored the safe config-only implementation; the user confirmed it launched. v0.1.8 added a directory validation change and also produced a black screen; v0.1.9 rolled back to the v0.1.7 implementation and the user confirmed it launched successfully.

A successful compile alone does not establish runtime safety. Renderer changes must be isolated and tested on-device.

## Graphics approach
Sharpening and filtering can improve perceived clarity but cannot recreate detail missing from source textures. Actual vehicle and road detail improvements require compatible replacement textures. Any future rendering change must be measured for visual impact and frame-time cost on Redmi 9C-class hardware.

## Credits
- AML headers: RusJJ / AndroidModLoader.
- GTA SA Android RenderWare SDK declarations: 0xavion / gtasa-android-plugins-base.

## Build
GitHub Actions builds `libs/arm64-v8a/libDamzGraphicsLite64.so` and uploads it as the `DamzGraphicsLite64` artifact.
