// Zeichenschnittstelle der Oberfläche und Aufzeichnung (canvas.h).
#include "ui/canvas.h"

namespace restta::ui {

bool intersect(const RectF& a, const RectF& b, RectF* out) {
    // Reihenfolge der Vergleiche wie rect_intersect 0x536130 (bei NaN gewinnt dort die rechte Seite).
    RectF r;
    r.y0 = a.y0 > b.y0 ? a.y0 : b.y0;
    r.x0 = a.x0 > b.x0 ? a.x0 : b.x0;
    r.x1 = !(a.x1 >= b.x1) ? a.x1 : b.x1;
    r.y1 = !(a.y1 >= b.y1) ? a.y1 : b.y1;
    if (out) *out = r;
    return !r.empty();
}

void RecordingCanvas::quad(TextureId texture, const RectF& dst, const RectF& uv, Argb colour) {
    DrawCall c;
    c.kind = DrawCall::Kind::Quad;
    c.texture = texture;
    c.dst = dst;
    c.uv = uv;
    c.colour = colour;
    c.layer = layer_;
    calls_.push_back(c);
}

void RecordingCanvas::quad_rotated(TextureId texture, const RectF& dst, const RectF& uv, Argb colour, float angle,
                                   float pivot_x, float pivot_y) {
    DrawCall c;
    c.kind = DrawCall::Kind::QuadRotated;
    c.texture = texture;
    c.dst = dst;
    c.uv = uv;
    c.colour = colour;
    c.angle = angle;
    c.pivot_x = pivot_x;
    c.pivot_y = pivot_y;
    c.layer = layer_;
    calls_.push_back(c);
}

void RecordingCanvas::push_clip(const RectF& r) {
    DrawCall c;
    c.kind = DrawCall::Kind::PushClip;
    c.dst = r;
    c.layer = layer_;
    calls_.push_back(c);
    ++clip_depth_;
}

void RecordingCanvas::pop_clip() {
    DrawCall c;
    c.kind = DrawCall::Kind::PopClip;
    c.layer = layer_;
    calls_.push_back(c);
    if (clip_depth_ > 0) {
        --clip_depth_;
    } else {
        ++unbalanced_pops_;
    }
}

void RecordingCanvas::set_layer(int sort_key) {
    DrawCall c;
    c.kind = DrawCall::Kind::Layer;
    c.layer = sort_key;
    calls_.push_back(c);
    layer_ = sort_key;
}

std::vector<DrawCall> RecordingCanvas::quads() const {
    std::vector<DrawCall> out;
    for (const DrawCall& c : calls_)
        if (c.kind == DrawCall::Kind::Quad || c.kind == DrawCall::Kind::QuadRotated) out.push_back(c);
    return out;
}

void RecordingCanvas::clear() {
    calls_.clear();
    clip_depth_ = 0;
    unbalanced_pops_ = 0;
    layer_ = 0;
}

}  // namespace restta::ui
