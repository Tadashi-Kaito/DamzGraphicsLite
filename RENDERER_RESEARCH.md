# Renderer integration research (GTA SA Android 2.10 / arm64-v8a)

This document records source-level findings for DamzGraphicsLite. It does **not** authorize calling renderer functions or installing hooks by itself.

## Confirmed SDK declarations

The pinned AML PSDK snapshot used by this repository declares:

- `RwTexture::filterAddressing` as a packed 32-bit field on `RwTexture`.
- Bits 0–7 store the filter mode.
- Bits 8–11 and 12–15 store U and V addressing modes.
- Its inline `RwTextureSetFilterMode` helper updates only the low byte and preserves the addressing bits.
- Filter enum values include `rwFILTERNEAREST = 1`, `rwFILTERLINEAR = 2`, and mipmapped variants 3–6 (including trilinear = 6).

Source references:
- [RwTexture.h — structure and inline filter helper](https://github.com/kudanilll/gtasa-android-plugins-base/blob/9b0f47714f3206cbbb2ef5870f276c0fb21155f4/plugin-sdk/renderware/RwTexture.h)
- [RwRender.h — filter enum and render-state declarations](https://github.com/kudanilll/gtasa-android-plugins-base/blob/9b0f47714f3206cbbb2ef5870f276c0fb21155f4/plugin-sdk/renderware/RwRender.h)

## Android 2.10-specific observations from another open-source client

The Android 2.10 source tree at [JohnPeriaX/samp-mobile-gtasa-v2.10](https://github.com/JohnPeriaX/samp-mobile-gtasa-v2.10/tree/ab14f1842c37c07a5920f48fdd31fc0905556e97299a0f12ad15d3101d4e3f3a) contains additional, useful implementation notes:

- It sets filtering per texture through `filterAddressing` when creating a texture.
- It checks whether a raster actually has mip levels before choosing mipmapped filter values. If no mip chain exists, it falls back to LINEAR or NEAREST.
- It explicitly warns against calling `RwTextureRasterGenerateMipmaps()` on this Android build, citing a raster lock/unlock memory-safety problem in that implementation. DamzGraphicsLite will not call this function or force mipmap generation.
- Its comments about `_rwOpenGLSetRenderStateNoExtras` concern texture **addressing** (WRAP/CLAMP), not proof that the filter-mode byte is ignored. Do not conflate the two.

Source references:
- [ArtworkStore.cpp — mip-level checks and safe filter selection](https://github.com/JohnPeriaX/samp-mobile-gtasa-v2.10/blob/ab14f1842c37c07a5920f48fdd31fc0905556e97299a0f12ad15d3101d4e3f3a/app/src/main/cpp/SAMPMOBILE/Game/Artwork/ArtworkStore.cpp)
- [rwcore.h — packed texture field and masks](https://github.com/JohnPeriaX/samp-mobile-gtasa-v2.10/blob/ab14f1842c37c07a5920f48fdd31fc0905556e97299a0f12ad15d3101d4e3f3a/app/src/main/cpp/SAMPMOBILE/GameSA/include/RenderWare/rwcore.h)
- [ImGuiWrapper.cpp — warning about global texture-address state](https://github.com/JohnPeriaX/samp-mobile-gtasa-v2.10/blob/ab14f1842c37c07a5920f48fdd31fc0905556e97299a0f12ad15d3101d4e3f3a/app/src/main/cpp/SAMPMOBILE/UI/ImGuiWrapper.cpp)

## Candidate integration path

The most promising narrow path is to apply a filter to each texture after a GTA texture dictionary has finished loading, rather than repeatedly overriding a global render state. The PSDK declares dictionary iteration and GTA texture-dictionary stream-read functions. A future implementation must still establish:

1. The exact exported symbol addresses in the target `libGTASA.so`.
2. The function's actual call path and thread/lifecycle on GTA SA Android 2.10.
3. That the hook ABI and original-call forwarding are correct.
4. A no-op or default-preserving fallback if any symbol is missing.
5. Mip-level availability per raster before selecting a mipmapped filter.

The next diagnostic build only resolves and logs candidate symbol addresses. It does not call those APIs, install a hook, register a game event, or modify any texture/render state.

## Stability gate

- v0.1.7 and v0.1.9 were confirmed by the user to enter gameplay.
- v0.1.6 and v0.1.8 produced black screens on the user's device and must not be used.
- No renderer integration should be enabled until its lifecycle and ABI are verified and each change is tested independently on-device.
