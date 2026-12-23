// Zeichenschnittstelle der Oberfläche (docs/engine/oberflaeche.md 3.7, 4.1, 4.3; architektur.md 10).
//
// Die Oberfläche zeichnet nur über Canvas: texturierte Vierecke mit UV und Farbe, Beschneiden und Ebenen. Kein
// OpenGL in engine/ui; den Adapter auf den Renderer (submit_screen_polygon) liefert Welle 4. RecordingCanvas zeichnet
// die Aufrufe auf, damit Widgets ohne Fenster testbar sind.
//
// Texturen kommen als fertige Kennung (render::TextureId); Namen zu Kennungen löst gfx::TextureRegistry auf, nicht
// der Canvas.
#pragma once

#include <cstdint>
#include <vector>

#include "render/types.h"

namespace restta::ui {

using render::Argb;
using render::kNoTexture;
using render::TextureId;

// Rechteck in logischen Pixeln (oder in UV). Links und oben eingeschlossen, rechts und unten ausgeschlossen, wie der
// Treffertest child_hit_test_4047b0 0x4047b0 (x >= links und x < rechts).
struct RectF {
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;

    static constexpr RectF xywh(float x, float y, float w, float h) { return {x, y, x + w, y + h}; }
    constexpr float width() const { return x1 - x0; }
    constexpr float height() const { return y1 - y0; }
    // Leer wie in rect_intersect 0x536130: y0 >= y1 oder x0 >= x1.
    constexpr bool empty() const { return !(y0 < y1) || !(x0 < x1); }
    constexpr bool contains(float x, float y) const { return x >= x0 && x < x1 && y >= y0 && y < y1; }
    constexpr RectF offset(float dx, float dy) const { return {x0 + dx, y0 + dy, x1 + dx, y1 + dy}; }
    bool operator==(const RectF&) const = default;
};

// Schnitt zweier Rechtecke wie rect_intersect 0x536130: out bekommt immer den Schnitt, Rückgabe false, wenn er leer
// ist (auch bei Rechtecken, die sich nur an einer Kante berühren).
bool intersect(const RectF& a, const RectF& b, RectF* out);

// Ein um den Punkt (pivot_x, pivot_y) um angle gedrehtes Viereck (Canvas::quad_rotated).
struct RotatedQuad {
    TextureId texture = kNoTexture;
    RectF dst;  // ungedreht, logische Pixel
    RectF uv;
    Argb colour = 0;
    float angle = 0;  // Bogenmaß
    float pivot_x = 0, pivot_y = 0;
};

class Canvas {
public:
    virtual ~Canvas() = default;

    // Viereck dst (logische Pixel) mit dem Texturausschnitt uv (u0, v0 links oben, normiert) und Farbe colour
    // (Multiplikation mit der Textur). kNoTexture zeichnet nur die Farbe. Vorbild: quad_submit_53a900 0x53a900,
    // quad_submit_rect_53aeb0 0x53aeb0 (vier Eckpunkte gleicher Farbe an den Renderer, Tabelle +0xec).
    virtual void quad(TextureId texture, const RectF& dst, const RectF& uv, Argb colour) = 0;
    // Wie quad, um den Punkt (q.pivot_x, q.pivot_y) um q.angle gedreht (quad_rotated_draw_53aa40 0x53aa40). Einheit
    // Bogenmaß; Drehsinn im Bild vermutet im Uhrzeigersinn (y nach unten), Beleg folgt mit dem Adapter.
    virtual void quad_rotated(const RotatedQuad& q) = 0;
    // Beschneiden auf r (geschachtelt, jedes push braucht ein pop). Im Original ein globaler Clip 0x5bcb08..0x5bcb14
    // für Text und sprite_quad_clipped_in_rect_53b120 für Bilder; hier ein Stapel.
    virtual void push_clip(const RectF& r) = 0;
    virtual void pop_clip() = 0;
    // Ebene für alle folgenden Aufrufe, Sortierschlüssel wie Wort 4 der Ebenentabelle 0x560990 (Bedeutung der
    // Richtung vermutet: größer = weiter hinten, oberflaeche.md 3.6).
    virtual void set_layer(int sort_key) = 0;

protected:
    Canvas() = default;
    Canvas(const Canvas&) = default;
    Canvas& operator=(const Canvas&) = default;
    Canvas(Canvas&&) = default;
    Canvas& operator=(Canvas&&) = default;
};

// Ein aufgezeichneter Aufruf. Felder, die zur Art nicht passen, bleiben auf dem Vorgabewert.
struct DrawCall {
    enum class Kind : uint8_t { Quad, QuadRotated, PushClip, PopClip, Layer };

    Kind kind = Kind::Quad;
    TextureId texture = kNoTexture;
    RectF dst;  // bei PushClip das Clip-Rechteck
    RectF uv;
    Argb colour = 0;
    float angle = 0, pivot_x = 0, pivot_y = 0;
    int layer = 0;

    bool operator==(const DrawCall&) const = default;
};

// Zeichnet alle Aufrufe in Reihenfolge auf (für Tests).
class RecordingCanvas final : public Canvas {
public:
    void quad(TextureId texture, const RectF& dst, const RectF& uv, Argb colour) override;
    void quad_rotated(const RotatedQuad& q) override;
    void push_clip(const RectF& r) override;
    void pop_clip() override;
    void set_layer(int sort_key) override;

    const std::vector<DrawCall>& calls() const { return calls_; }
    // Nur die Vierecke (Quad und QuadRotated), in Reihenfolge.
    std::vector<DrawCall> quads() const;
    // Offene push_clip; pop_clip ohne offenes push zählt unbalanced_pops (Fehler des Aufrufers, Tiefe bleibt 0).
    int clip_depth() const { return clip_depth_; }
    int unbalanced_pops() const { return unbalanced_pops_; }
    int layer() const { return layer_; }
    void clear();

private:
    std::vector<DrawCall> calls_;
    int clip_depth_ = 0;
    int unbalanced_pops_ = 0;
    int layer_ = 0;
};

}  // namespace restta::ui
