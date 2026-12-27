# Renderer integration research (GTA SA Android 2.10 / arm64-v8a)

This document records source-level findings for DamzGraphicsLite. Source analysis reduces uncertainty, but a target-device test is still required.

## Confirmed SDK declarations

The pinned AML PSDK snapshot used by this repository declares:

- `RwTexture::filterAddressing` as a packed 32-bit field on `RwTexture`.
- Bits 0–7 store the filter mode.
- Bits 8–11 and 12–15 store U and V addressing modes.
- Its inline `RwTextureSetFilterMode` helper updates only the low byte and preserves the addressing bits.
- Filter enum values include `rwFILTERNEAREST = 1`, `rwFILTERLINEAR = 2`, and mipmapped variants 3–6 (including trilinear = 6).
- `RwTextureGtaStreamRead(RwStream*)` returns one `RwTexture*`.
- `RwRasterGetNumLevels(RwRaster*)` returns the raster's mip-level count.

Source references:
- [RwTexture.h — structure, stream-read declaration, and inline filter helper](https://github.com/kudanilll/gtasa-android-plugins-base/blob/9b0f47714f3206cbbb2ef5870f276c0fb21155f4/plugin-sdk/renderware/RwTexture.h)
- [RwRaster.h — raster layout and mip-level query](https://github.com/kudanilll/gtasa-android-plugins-base/blob/9b0f47714f3206cbbb2ef5870f276c0fb21155f4/plugin-sdk/renderware/RwRaster.h)
- [RwRender.h — filter enum and render-state declarations](https://github.com/kudanilll/gtasa-android-plugins-base/blob/9b0f47714f3206cbbb2ef5870f276c0fb21155f4/plugin-sdk/renderware/RwRender.h)

## Android texture-load path

The Android texture-loading implementation reconstructed in [Almamu/sa_modern — TxdLoad.cpp](https://github.com/Almamu/sa_modern/blob/1e1a60e8a2563df4867e239b01c818310b097f41/src/Game/RwStuff/TxdLoad.cpp) shows:

1. `RwTexDictionaryGtaStreamRead` reads a dictionary and calls `RwTextureGtaStreamRead` for each contained texture.
2. Once the texture reader returns a texture, the Android path reads its `RwTextureGetFilterMode`.
3. It maps NEAREST to LINEAR and MIPNEAREST to MIPLINEAR.
4. It does not generate mipmaps in this code path.

This makes the per-texture read function a narrower integration point than a global render-state override or the game's 2D drawing event.

Source reference:
- [TxdLoad.cpp — per-texture read and Android filter adjustment](https://github.com/Almamu/sa_modern/blob/1e1a60e8a2563df4867e239b01c818310b097f41/src/Game/RwStuff/TxdLoad.cpp)

## v0.2.1 opt-in prototype

The prototype intercepts the symbol:
`_Z22RwTextureGtaStreamReadP8RwStream`

The hook ABI is `RwTexture* (RwStream*)`. It calls the original function first, then changes only the low filter-mode byte in the returned texture's `filterAddressing` field. It preserves U/V address-mode bits.

Config:
- `texture_filtering=0`: default; no hook is installed.
- `texture_filtering=1`: install the per-texture hook.
- `texture_filter_mode=2`: force bilinear.
- `texture_filter_mode=6`: use trilinear only when `RwRasterGetNumLevels()` reports more than one mip level; otherwise fall back to bilinear.

If the read symbol is missing or AML hook installation fails, the plugin logs and leaves filtering inactive. If the mip-level query is unavailable, mode 6 falls back to bilinear. The prototype never generates mipmaps.

The AML header declares `Hook(targetAddr, newFn, orgFn)`; the implementation is based on that documented target/replacement/original contract:
- [AML 1.3 header snapshot used by the build](https://github.com/RusJJ/AndroidModLoader/blob/84abff8a0c8606b9e8147030171ccad5c3be4500/mod/iaml.h)
- [AML hook API documentation](https://github.com/RusJJ/AndroidModLoader/blob/69451dcf99c00b25a666e40cebf990551bb6d145/docs/DOCUMENTATION_EN.MD)

## Important limitations and safeguards

- Mipmapped filtering is only selected for an existing mip chain; the plugin does not generate mipmaps.
- The prototype modifies the per-texture filter metadata after the game's original texture-read function returns.
- No global render state, texture address mode, texture raster, or pixel data is modified.
- The filter hook is opt-in and disabled by default. First test the build with the default settings; enable it in a separate test only after normal startup succeeds.
- On-device checks are still needed to confirm that all target textures follow this stream-read path, that no other mod conflicts with the hook, and that frame-time cost remains acceptable on Redmi 9C.
- This change affects texture sampling only. It does not create detail absent from the original textures or implement sharpening, lighting, gamma or contrast changes.

## Stability gate

- v0.1.7 and v0.1.9 were confirmed by the user to enter gameplay.
- v0.2.0 was also confirmed to enter gameplay.
- v0.1.6 and v0.1.8 produced black screens on the user's device and must not be used.
- Do not enable the v0.2.1 hook during the first startup test. The default-off build and the opt-in filter test are separate runtime test stages.
