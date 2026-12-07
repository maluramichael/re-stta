// Gerätezustand je Mischart ohne OpenGL. Belege im Kopf von blend_state.h; Tabelle docs/engine/renderer.md 3.5.
#include "render/blend_state.h"

#include <bit>

namespace restta::render {

namespace {

// Tiefenvorspannung des CPU-Wegs als Bitmuster des Originals (render_polygon_biased_1000aa00).
const float kDepthOffsetMode2 = std::bit_cast<float>(0x399d4952u);  // 0.0003
const float kDepthOffsetMode7 = std::bit_cast<float>(0x38d1b717u);  // 0.0001

BlendState opaque() {
    return {};
}  // ONE/ZERO, Tiefe schreiben, CLAMP, LINEAR mit Mipmaps

BlendState additive(uint8_t zbias, float depth_offset) {
    BlendState s;
    s.src = BlendFactor::One;
    s.dst = BlendFactor::One;
    s.depth_write = false;
    s.zbias = zbias;
    s.depth_offset = depth_offset;
    return s;
}

BlendState alpha() {
    BlendState s;
    s.src = BlendFactor::SrcAlpha;
    s.dst = BlendFactor::OneMinusSrcAlpha;
    return s;
}

}  // namespace

BlendState blend_state(BlendMode mode, bool pass5_enabled) {
    switch (mode) {
        case BlendMode::Opaque0: {
            // ORIGINAL: SRCBLEND 9 (DESTCOLOR), solange Durchgang 5 eingeschaltet ist, sonst 2 (ONE); DESTBLEND 1
            // (ZERO). Der Schalter eines fremden Durchgangs ändert also diese Mischart (Test "render: Mischart 0 ...").
            BlendState s = opaque();
            if (pass5_enabled) s.src = BlendFactor::DstColor;
            return s;
        }
        case BlendMode::Opaque1:
            return opaque();
        case BlendMode::Additive2:
            return additive(1, kDepthOffsetMode2);  // ZWRITE 0, ZBIAS 1
        case BlendMode::Additive3:
            return additive(16, 0.0f);  // ZWRITE 0, ZBIAS 0x10
        case BlendMode::Alpha6: {
            BlendState s = alpha();        // Faktoren aus den Flags, bei allen Durchgängen 5/6
            s.wrap = TextureWrap::Repeat;  // ADDRESS 1 (WRAP)
            s.square_fog_colour = true;    // ORIGINAL: Nebelfarbe quadriert (Test "render: Nebelfarbe ...")
            return s;
        }
        case BlendMode::Alpha7: {
            BlendState s = alpha();  // SRCBLEND 5, DESTBLEND 6
            s.depth_write = false;   // ZWRITE 0
            s.zbias = 15;            // ZBIAS 0xf
            s.depth_offset = kDepthOffsetMode7;
            s.wrap = TextureWrap::Repeat;
            return s;
        }
        case BlendMode::Screen8: {
            BlendState s = alpha();
            s.filter = TextureFilter::Nearest;  // MIN/MAG 1 (POINT)
            s.mipmaps = false;                  // MIPFILTER 1 (NONE)
            return s;
        }
    }
    return opaque();
}

std::optional<BlendFactor> blend_factor_from_d3d(uint32_t d3dblend) {
    switch (d3dblend) {
        case 1:
            return BlendFactor::Zero;
        case 2:
            return BlendFactor::One;
        case 3:
            return BlendFactor::SrcColor;
        case 4:
            return BlendFactor::OneMinusSrcColor;
        case 5:
            return BlendFactor::SrcAlpha;
        case 6:
            return BlendFactor::OneMinusSrcAlpha;
        case 7:
            return BlendFactor::DstAlpha;
        case 8:
            return BlendFactor::OneMinusDstAlpha;
        case 9:
            return BlendFactor::DstColor;
        case 10:
            return BlendFactor::OneMinusDstColor;
        default:
            return std::nullopt;
    }
}

std::optional<BlendState> blend_state_from_flags(uint32_t pass_flags, bool pass5_enabled) {
    const uint32_t mode = pass_flags & 0xff;
    switch (mode) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 7:
        case 8:
            return blend_state(static_cast<BlendMode>(mode), pass5_enabled);
        case 6: {
            const auto src = blend_factor_from_d3d((pass_flags >> 8) & 0xff);
            const auto dst = blend_factor_from_d3d((pass_flags >> 16) & 0xff);
            if (!src || !dst) return std::nullopt;
            BlendState s = blend_state(BlendMode::Alpha6, pass5_enabled);
            s.src = *src;
            s.dst = *dst;
            return s;
        }
        default:
            return std::nullopt;
    }
}

Argb square_fog_colour(Argb fog) {
    // round(c² / 255): c² / 255 liegt für 0..255 nie näher als 0.002 an einem halben Wert, darum ist die ganzzahlige
    // Rechnung gleich der float-Rechnung des Originals (Test für alle 256 Werte).
    const auto sq = [](uint8_t c) { return static_cast<uint8_t>((unsigned(c) * c + 127) / 255); };
    // ABWEICHUNG: Alpha bleibt; im Original ist es ungesetzter Stapelinhalt, den Direct3D für FOGCOLOR nicht nutzt.
    return argb(argb_a(fog), sq(argb_r(fog)), sq(argb_g(fog)), sq(argb_b(fog)));
}

Argb effective_fog_colour(const BlendState& s, Argb fog) {
    return s.square_fog_colour ? square_fog_colour(fog) : fog;
}

ViewportRect letterbox(int window_w, int window_h, int logical_w, int logical_h) {
    if (window_w <= 0 || window_h <= 0 || logical_w <= 0 || logical_h <= 0) return {0, 0, window_w, window_h};
    const long long ww = window_w, wh = window_h, lw = logical_w, lh = logical_h;
    if (ww * lh >= wh * lw) {
        // Fenster breiter (oder gleich): volle Höhe, Ränder links und rechts.
        const int w = static_cast<int>(wh * lw / lh);
        return {(window_w - w) / 2, 0, w, window_h};
    }
    // Fenster höher: volle Breite, Ränder oben und unten. y von unten; bei ungeradem Rest liegt das Pixel mehr unten.
    const int h = static_cast<int>(ww * lh / lw);
    return {0, (window_h - h) - (window_h - h) / 2, window_w, h};
}

vec4 screen_to_clip(const ScreenVertex& v, int logical_w, int logical_h) {
    const float sx = 2.0f / static_cast<float>(logical_w);
    const float sy = -2.0f / static_cast<float>(logical_h);
    const vec4 ndc{(v.x + 0.5f) * sx - 1.0f, (v.y + 0.5f) * sy + 1.0f, 2.0f * v.depth - 1.0f, 1.0f};
    return ndc / v.rhw;
}

float screen_cross(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c) {
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

}  // namespace restta::render
