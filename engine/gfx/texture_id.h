// Textur-Kennung für alle Schichten ab gfx: Texturregister, Modellbibliothek, Renderer (render/types.h übernimmt sie).
#pragma once

#include <cstdint>

namespace restta::gfx {

// Textur-Kennung. 0 = keine; vergebene Kennungen laufen ab 1 fortlaufend wie SPPD_TextureGetID 0x10011450
// (Entscheidung architektur.md: nicht 0xffffffff).
using TextureId = uint32_t;
inline constexpr TextureId kNoTexture = 0;

}  // namespace restta::gfx
