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
- [x] User-confirmed successful game startup: v0.1.1, v0.1.3, v0.1.7, v0.1.9 and v0.2.0
- [x] Renderer research: per-texture filter metadata, texture-read path, and mip-level constraints documented in [RENDERER_RESEARCH.md](RENDERER_RESEARCH.md)
- [x] v0.2.1 prototype: opt-in hook on `RwTextureGtaStreamRead`; disabled by default
- [ ] Build and inspect v0.2.1
- [ ] Verify default-off startup on device
- [ ] Verify opt-in filter behavior and visual impact on device
- [ ] Profile FPS and frame-time cost on Redmi 9C
- [ ] In-game settings UI
- [ ] Implement lighting/contrast/sharpening only after separate pipeline research

## Known unstable versions
- v0.1.6 and v0.1.8 caused black screens on the user's device. Do not install these versions.
- v0.1.7, v0.1.9 and v0.2.0 were confirmed to enter gameplay. v0.2.0 is the latest device-confirmed baseline.

## Config file
The plugin resolves its base folder from AML at runtime and uses:
`<AML Android data path>/DamzMods/DamzGraphicsLite/settings.ini`

Existing config keys:
- `preset`: 0–2
- `sharpening`: 0.00–1.00
- `texture_clarity`: 0.00–1.00
- `lighting`: 0.00–1.00
- `contrast`: 0.50–1.50
- `night_brightness`: 0.50–2.00
- `texture_filtering`: 0 or 1 (default 0, disabled)
- `texture_filter_mode`: 2 (bilinear) or 6 (trilinear when mip levels are present; otherwise bilinear)

The earlier sharpening, clarity, lighting, contrast and night-brightness values are parsed only; they do not change game rendering yet.

### Enabling the v0.2.1 texture-filter prototype
Do not enable this until the default-off v0.2.1 build has passed the user's normal startup test.

To test the prototype later, add these lines to the existing `settings.ini`:
```ini
texture_filtering=1
texture_filter_mode=6
```

Mode 6 is applied only when `RwRasterGetNumLevels` reports more than one mip level. Otherwise the texture falls back to mode 2 (bilinear). The hook changes only the low filter-mode byte in `RwTexture::filterAddressing`; U/V texture-addressing flags are preserved. It does not generate mipmaps.

## Renderer approach
The v0.2.1 prototype hooks the per-texture GTA stream-read function, calls the original first, then adjusts the returned texture's filter metadata. This follows the Android texture-loading path documented in [RENDERER_RESEARCH.md](RENDERER_RESEARCH.md). The hook is gated by `texture_filtering=1`; no hook is installed with the default setting.

DamzGraphicsLite will not call `RwTextureRasterGenerateMipmaps()`, force mipmap generation, or register drawing-event callbacks. A successful compile is not proof of runtime safety; default-off and opt-in tests are separate gates.

## Stability notes
The v0.1.6 build added a callback to the game's 2D drawing event and produced a black screen on the user's device. The exact low-level cause has not been proven. v0.1.7 removed that callback and restored the safe config-only implementation; the user confirmed it launched. v0.1.8 added a directory validation change and also produced a black screen; v0.1.9 rolled back to the v0.1.7 implementation and the user confirmed it launched successfully. v0.2.0 also passed the user's startup test.

## Graphics approach
Sharpening and filtering can improve perceived clarity but cannot recreate detail missing from source textures. Actual vehicle and road detail improvements require compatible replacement textures. Any future rendering change must be measured for visual impact and frame-time cost on Redmi 9C-class hardware.

## Credits
- AML headers: RusJJ / AndroidModLoader.
- GTA SA Android RenderWare SDK declarations: 0xavion / gtasa-android-plugins-base.
- Android texture-loading behavior cross-check: Almamu / sa_modern.

## Build
GitHub Actions builds `libs/arm64-v8a/libDamzGraphicsLite64.so` and uploads it as the `DamzGraphicsLite64` artifact.
