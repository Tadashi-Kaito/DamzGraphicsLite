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

## v0.2.1 prototype — rejected after device test

A first opt-in prototype attempted to intercept
`_Z22RwTextureGtaStreamReadP8RwStream` and alter the returned texture's
filter metadata. The build succeeded, but the user reported a black screen
when testing v0.2.1 with the feature supposedly disabled by default.

The exact cause is not proven. Possible areas to isolate include the new
RenderWare SDK includes, code linked into the shared library, module-load
initialization, and the hook implementation itself. Do not state that the hook
was installed during the failing test: it was intended to be gated by config,
and the user's actual config/log was not available to establish that.

The experiment has been removed from v0.2.2. No texture-filter hook is present
in the v0.2.2 source. Do not re-enable this implementation without first
isolating the regression through small, independently tested changes.

## Header-only startup isolation: v0.2.4–v0.2.6

- v0.2.4 contains the base AML include plus plugin-sdk/game_sa/plugin.h; the user confirmed it reaches gameplay.
- v0.2.5 added only plugin-sdk/renderware/RwTexture.h to that source. The user reported an immediate startup black screen.
- This implicates the RwTexture.h include (or its transitive declarations/initialization/linker effects), but does not prove the exact loader-level cause.
- v0.2.6 removes RwTexture.h and adds only plugin-sdk/renderware/RwRaster.h instead. It performs no RenderWare calls, hooks, callbacks, or visual changes. A compile success is not a device-safety result.

## Further renderer research

An existing open-source SkyGFX Mobile implementation demonstrates that
GTA SA Android 2.10 visual changes can be made through engine symbol lookups,
renderer hooks, and version-specific instruction patches. Its color-filter
and shading features are not simple configuration edits: they depend on
register/stack layouts and binary offsets. This is a useful technical
reference, not a drop-in safe implementation for DamzGraphicsLite.

For this project, candidate changes must be split into small experiments:
1. Establish whether added SDK declarations alone affect plugin startup.
2. Add read-only symbol checks only after the include-only test passes.
3. Test one narrow renderer change at a time, with a known-good rollback build.
4. Measure FPS/frame time and check scene changes on Redmi 9C before expanding.

Texture sampling cannot create detail missing from the source texture. Vehicle
and road texture detail ultimately requires higher-quality replacement
textures; any filter-only approach can change sampling appearance but cannot
reconstruct source detail.

`v0.2.2` restores the proven config-only implementation from v0.2.0. The user also confirmed v0.2.4 (with only plugin.h added) enters gameplay.

## Stability gate

- v0.1.7 and v0.1.9 were confirmed by the user to enter gameplay.
- v0.2.0, v0.2.2 and v0.2.4 were also confirmed to enter gameplay.
- v0.2.5 (adding only RwTexture.h to v0.2.4) caused an immediate startup black screen. Keep v0.2.4 as the safe fallback.
- v0.1.6 and v0.1.8 produced black screens on the user's device and must not be used.
- Do not enable the v0.2.1 hook during the first startup test. The default-off build and the opt-in filter test are separate runtime test stages.
