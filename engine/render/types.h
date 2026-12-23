// Gemeinsame Typen der Grafik: von Renderer, Texturregister, Oberfläche, Welt und Modellen gemeinsam genutzt.
// Nur Typen, keine Funktionen mit Umsetzung, kein OpenGL. Entscheidungen in docs/engine/architektur.md.
//
// Belege: Durchgänge und Mischarten docs/engine/renderer.md 3.5 (display_create_10003110, feature_create_10009870,
// feature_set_render_state_100093a0); Vertexformat FVF 0x1c4 (XYZRHW, Diffuse, Specular, 1 UV), 32 Byte.
#pragma once

#include "core/math.h"

#include <cstdint>

namespace restta::render {

// Textur-Kennung. 0 = keine; vergebene Kennungen laufen ab 1 fortlaufend wie SPPD_TextureGetID 0x10011450
// (Entscheidung architektur.md: nicht 0xffffffff).
using TextureId = uint32_t;
inline constexpr TextureId kNoTexture = 0;

// Farbe als 0xAARRGGBB wie D3DCOLOR.
using Argb = uint32_t;
inline constexpr Argb kWhite = 0xffffffff;
inline constexpr Argb kPureBlue = 0xff0000ff;
constexpr Argb argb(uint8_t a, uint8_t r, uint8_t g, uint8_t b) {
    return (Argb(a) << 24) | (Argb(r) << 16) | (Argb(g) << 8) | Argb(b);
}
constexpr uint8_t argb_a(Argb c) {
    return uint8_t(c >> 24);
}
constexpr uint8_t argb_r(Argb c) {
    return uint8_t(c >> 16);
}
constexpr uint8_t argb_g(Argb c) {
    return uint8_t(c >> 8);
}
constexpr uint8_t argb_b(Argb c) {
    return uint8_t(c);
}

// Punkt im Sichtraum der aktuellen Ansicht (Eingabe der CPU-Pipeline: Clipping, Projektion, Nebel).
struct PolyVertex {
    vec3 pos;
    Argb colour = 0xffffffff;
    float u = 0, v = 0;
};

// Fertig projizierter Punkt (Ausgabe der CPU-Pipeline, Eingabe des GL-Teils). Entspricht D3D XYZRHW mit Diffuse,
// Specular-Alpha als Nebelfaktor und einer UV.
struct ScreenVertex {
    float x = 0, y = 0;  // Pixel der logischen Fläche (640x480 oder Benutzermodus), y nach unten
    float depth = 0;     // 0..1
    float rhw = 1;       // 1 / w, für perspektivisch richtige Interpolation
    Argb colour = 0xffffffff;
    uint8_t fog = 255;  // 255 = kein Nebel, 0 = ganz Nebelfarbe (Specular-Alpha)
    float u = 0, v = 0;
};

// Mischart (Byte 0 der Durchgangsflags). Werte des Originals, die anderen kommen nicht vor.
enum class BlendMode : uint8_t {
    Opaque0 = 0,    // ONE/ZERO, mit aktivem Durchgang 5 DESTCOLOR/ZERO (Multiplikation)
    Opaque1 = 1,    // ONE/ZERO
    Additive2 = 2,  // ONE/ONE, ohne Tiefe schreiben, Tiefe - 0.0003
    Additive3 = 3,  // ONE/ONE, ohne Tiefe schreiben, ZBIAS 16
    Alpha6 = 6,     // SRCALPHA/INVSRCALPHA, WRAP, Nebelfarbe quadriert
    Alpha7 = 7,     // SRCALPHA/INVSRCALPHA, ohne Tiefe schreiben, ZBIAS 15, Tiefe - 0.0001
    Screen8 = 8,    // SRCALPHA/INVSRCALPHA, Punktfilter, keine Mipmaps (HUD)
};

// Die 13 Zeichendurchgänge. Wert = Index für SPPD_EnableLayer / RenderFVFPolygonLayer; Schlüssel (Reihenfolge
// beim Abschicken) in Klammern.
enum class Pass : uint8_t {
    TerrainFirst = 0,   // (5)   Mischart 1, Cull
    Layer1 = 1,         // (10)  Mischart 2, Cull
    TerrainSecond = 2,  // (15)  Mischart 0, Cull
    Layer3 = 3,         // (20)  Mischart 7, Cull
    Layer4 = 4,         // (25)  Mischart 3, Cull
    Layer5 = 5,         // (50)  Mischart 1; eingeschaltet macht er Mischart 0 zur Multiplikation
    Layer6 = 6,         // (100) Mischart 2
    Layer7 = 7,         // (200) Mischart 0
    Additive = 8,       // (600) Mischart 3, SPPD_RenderFVFPolygonAdditive
    World = 9,          // (400) Mischart 6, SPPD_RenderFVFPolygon, Modelle ohne Alpha
    Hud = 10,           // (800) Mischart 8, SPPD_RenderFVFPolygonPhysical
    Layer11 = 11,       // (500) Mischart 7
    AlphaSorted = 12,   // (700) Mischart 6, sortiert in 0x400 Fächern, Maler-Reihenfolge fern nach nah
};
inline constexpr int kPassCount = 13;

}  // namespace restta::render
