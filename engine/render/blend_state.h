// Gerätezustand je Mischart ohne OpenGL: aus BlendMode (und dem Schalter von Durchgang 5) wird ein BlendState mit
// eigenen Aufzählungen. gl_backend setzt ihn auf GL um; hier ist alles ohne Fenster testbar
// (engine/tests/render/test_blend_state.cpp). Dazu kleine Rechnungen des GL-Teils, die ohne GL prüfbar sein sollen:
// Briefkasten, Abbildung Bildschirmpixel zu Clip-Raum (wie der Vertex-Shader), Windung auf dem Bildschirm.
//
// Belege (docs/engine/renderer.md 3.5 und 4.2):
//   feature_set_render_state_100093a0 (D3D.dll, Nachbau src/d3d/game/d3d_08.cpp): SRCBLEND/DESTBLEND (Zustände 0x13,
//     0x14), ZWRITEENABLE (0xe), ZBIAS (0x2f), FOGCOLOR (0x22), Stufe 0 ADDRESS/MINFILTER/MAGFILTER/MIPFILTER
//     (0xc, 0x11, 0x10, 0x12) je Mischart; Mischart 6 nimmt die Faktoren aus Byte 1 und 2 der Durchgangsflags und
//     quadriert die Nebelfarbe je Kanal.
//   set_default_render_states_100058d0 (D3D.dll, src/d3d/game/d3d_00.cpp): Grundzustand, Nebelfarbe 0xca6138,
//     ALPHABLENDENABLE immer 1, ZFUNC LESSEQUAL, CULLMODE NONE.
#pragma once

#include "core/math.h"
#include "render/types.h"

#include <cstdint>
#include <optional>

namespace restta::render {

// Blendfaktor (D3DBLEND, Werte des Originals in Klammern).
enum class BlendFactor : uint8_t {
    Zero,              // (1)
    One,               // (2)
    SrcColor,          // (3)
    OneMinusSrcColor,  // (4)
    SrcAlpha,          // (5)
    OneMinusSrcAlpha,  // (6)
    DstAlpha,          // (7)
    OneMinusDstAlpha,  // (8)
    DstColor,          // (9)
    OneMinusDstColor,  // (10)
};

// Adressierung der Textur (D3DTSS_ADDRESS: CLAMP 3, WRAP 1).
enum class TextureWrap : uint8_t { Clamp, Repeat };
// Filter für Verkleinerung und Vergrößerung (D3DTSS_MINFILTER/MAGFILTER: POINT 1, LINEAR 2). Beide sind im Original
// je Mischart immer gleich.
enum class TextureFilter : uint8_t { Nearest, Linear };

// Zustand des Geräts für eine Mischart. Was nicht hier steht, ist für alle Mischarten gleich (gl_backend):
// Mischen immer an (ALPHABLENDENABLE 1, auch bei ONE/ZERO), Tiefentest LEQUAL, Stufe 0 Farbe und Alpha je
// Textur mal Vertexfarbe, Nebel je Vertex.
struct BlendState {
    BlendFactor src = BlendFactor::One;
    BlendFactor dst = BlendFactor::Zero;
    bool depth_write = true;  // ZWRITEENABLE
    // Von der Tiefe abzuziehen (CPU-Weg, render_polygon_biased_1000aa00), nicht unter 0. Mischart 2: 0.0003
    // (0x399d4952), 7: 0.0001 (0x38d1b717). Der GL-Teil wendet ihn nicht an, die Projektion tut es.
    float depth_offset = 0.0f;
    uint8_t zbias = 0;  // D3D7 ZBIAS 0..16, GL über glPolygonOffset (Annahme, gl_backend)
    TextureWrap wrap = TextureWrap::Clamp;
    TextureFilter filter = TextureFilter::Linear;
    bool mipmaps = true;             // MIPFILTER LINEAR; wirkt nur bei Texturen mit Mip-Stufen
    bool square_fog_colour = false;  // Mischart 6: Nebelfarbe je Kanal (c/255)^2 * 255

    bool operator==(const BlendState&) const = default;
};

// Nebelfarbe des Grundzustands (set_default_render_states_100058d0, FOGCOLOR 0xca6138), auch Vorgabe von rs[22].
inline constexpr Argb kDefaultFogColour = 0x00ca6138;

// Zustand für eine Mischart. pass5_enabled: Durchgang 5 eingeschaltet (SPPD_EnableLayer(.., 5, 1), Vorgabe an);
// dann multipliziert Mischart 0 (DESTCOLOR/ZERO), sonst ONE/ZERO (feature_set_render_state_100093a0, Feld +0xc
// von Durchgang +0x150). Mischart 6 bekommt SRCALPHA/INVSRCALPHA, die Faktoren aller Durchgänge mit Mischart 6.
BlendState blend_state(BlendMode mode, bool pass5_enabled);
// Werte für pass5_enabled mit Namen.
inline constexpr bool kPass5On = true;
inline constexpr bool kPass5Off = false;

// Wie blend_state, aber aus den Durchgangsflags des Originals (renderer.md 3.5): Byte 0 Mischart, bei Mischart 6
// Byte 1 und 2 die D3DBLEND-Faktoren. nullopt für eine Mischart, die das Original nicht kennt (4, 5, über 8: dort
// setzt feature_set_render_state_100093a0 gar nichts) oder einen Faktor ohne GL-Gegenstück.
std::optional<BlendState> blend_state_from_flags(uint32_t pass_flags, bool pass5_enabled);

// D3DBLEND-Wert (1..10) als BlendFactor; 11..13 (SRCALPHASAT, BOTHSRCALPHA, BOTHINVSRCALPHA) und Unbekanntes: nullopt.
std::optional<BlendFactor> blend_factor_from_d3d(uint32_t d3dblend);

// Nebelfarbe je Kanal quadriert: c' = round((c/255)^2 * 255), Alpha unverändert. Das Original rechnet mit x87 und
// rundet über + 2^23 (0x10028808, colour_float4_to_argb_10015a60) zur nächsten ganzen Zahl.
Argb square_fog_colour(Argb fog);
// Nebelfarbe, wie sie für diesen Zustand ans Gerät geht.
Argb effective_fog_colour(const BlendState& s, Argb fog);

// Rechnungen des GL-Teils ohne GL

// Rechteck in Fensterpixeln, y von unten wie glViewport/glScissor.
struct ViewportRect {
    int x = 0, y = 0, width = 0, height = 0;
    bool operator==(const ViewportRect&) const = default;
};

// Logische Fläche logical_w x logical_h so groß wie möglich und mittig ins Fenster, Seitenverhältnis bleibt
// (Briefkasten, Rest schwarz). Ungültige Größen: ganzes Fenster.
ViewportRect letterbox(int window_w, int window_h, int logical_w, int logical_h);

// Clip-Raum-Position eines ScreenVertex, genau wie der Vertex-Shader von gl_backend sie rechnet:
// ndc = (2·(x + 0.5)/W - 1, 1 - 2·(y + 0.5)/H, 2·depth - 1), Ergebnis vec4(ndc, 1) / rhw.
// Das + 0.5 gleicht die Pixelmitte aus: Direct3D 7 legt Pixelmitten auf ganze Koordinaten, OpenGL auf halbe
// (renderer.md 4.2 "Halbes Pixel").
vec4 screen_to_clip(const ScreenVertex& v, int logical_w, int logical_h);

// Kreuzprodukt (b - a) x (c - a) in Bildschirmpixeln mit y nach unten. Positiv heißt im Uhrzeigersinn auf dem
// Bildschirm; solche Dreiecke entfernt Direct3D mit CULLMODE CW (Durchgangsflag 0x2000000).
float screen_cross(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c);
inline bool culled_cw(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c) {
    return screen_cross(a, b, c) > 0.0f;
}

}  // namespace restta::render
