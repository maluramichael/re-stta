#include "ui/ingame/tactical_map.h"

#include "ui/screen.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace restta::ui::ingame {

namespace {

constexpr float kCell = 5.0f;           // metres per picture pixel (one terrain grid step)
constexpr float kPicture = 256.0f;      // edge of tacmap_<level>
constexpr float kSmallWidth = 160.0f;   // picture window of the small map
constexpr float kSmallHeight = 120.0f;  //
constexpr float kBigZoom = 1.25f;       // 320 / 256
constexpr float kBigRight = 11.0f;      // picture to the right edge
constexpr float kBigTop = 15.0f;        //
constexpr float kSmallFrame = 238.0f;   // tacmap_on and tacmap_off
constexpr float kBigFrame = 360.0f;     // big_map
constexpr float kRightBarTop = 51.0f;   // 0x424c0000, below the frame's corner
constexpr float kTopBarEnd = 168.0f;    // 208 (0x55c928) - 40 (0x55c4c4)
constexpr size_t kMaxPoints = 250;      //
constexpr double kPingStart = 0.25;     // +0x530
constexpr double kPingEnd = 2.0;        //
constexpr int kLayerMap = 310;          // above the HUD frames (300)
constexpr int kLayerClock = 320;        //
constexpr render::Argb kWhite = render::argb(0xff, 0xff, 0xff, 0xff);
// Colour of a small map dot by point type (table 0x587080).
constexpr std::array<render::Argb, 20> kDotColours = {0x7f7f7f00, 0xff00ff00, 0xff0000ff, 0xff35c9ff, 0xffff0000,
                                                      0xffff0000, 0xffffffff, 0xffff0000, 0xff0000ff, 0xffffffff,
                                                      0xffffffff, 0xff4e1c00, 0xff0000ff, 0xffa800ff, 0xff00ff00,
                                                      0xff00ff00, 0xff00ff00, 0xff00ff00, 0xff00ff00, 0xff00ff00};

// Boxes of the frame with this name, empty without it.
std::vector<FrameBox> frame_boxes(const assets::B2dDocument& doc, std::string_view frame,
                                  const TextureLookup& textures) {
    const assets::B2dFrame* f = doc.find_frame(frame);
    return f ? make_frame_boxes(doc, *f, textures) : std::vector<FrameBox>{};
}

float margin(uint32_t points) {
    const int cut = (257 - static_cast<int>(std::min(points, 257u))) / 2;  // whole picture pixels
    return static_cast<float>(cut);
}

float clamp_centre(float v, uint32_t points, float half) {
    const float low = std::max(half, (kPicture - static_cast<float>(points)) / 2.0f + half);
    return std::max(std::min(v, kPicture - low), low);
}

void put(Canvas& canvas, const FrameBox& box, const RectF& dst, render::Argb colour = kWhite) {
    if (box.drawn()) canvas.quad(box.texture, dst, box.uv, colour);
}

// The box with the picture: some frames of the briefing maps carry untextured boxes for the objective icons before it.
FrameBox picture_box(const assets::B2dDocument& doc, std::string_view frame, const TextureLookup& textures) {
    for (const FrameBox& box : frame_boxes(doc, frame, textures))
        if (box.drawn()) return box;
    return {};
}

}  // namespace

MapPixel map_pixel(const MapField& field, const vec3& world) {
    const float u0 = (kPicture - (static_cast<float>(field.points_x) - 1.0f)) / 2.0f;
    const float v1 = (kPicture + (static_cast<float>(field.points_y) - 1.0f)) / 2.0f;
    return {u0 + world.x / kCell, v1 - world.y / kCell};
}

RectF big_map_rect(const MapField& field, float width) {
    const float w = (kPicture - 2.0f * margin(field.points_x)) * kBigZoom;
    const float h = (kPicture - 2.0f * margin(field.points_y)) * kBigZoom;
    return RectF::xywh(width - kBigRight - w, kBigTop, w, h);
}

vec3 big_map_world(const RectF& map, float x, float y) {
    constexpr float kPerPixel = kCell / kBigZoom;
    return {(x - map.x0) * kPerPixel, (map.height() - (y - map.y0)) * kPerPixel, 0.0f};
}

MapPixel small_map_origin(const MapField& field, MapPixel centre) {
    return {clamp_centre(centre.x, field.points_x, kSmallWidth / 2) - kSmallWidth / 2,
            clamp_centre(centre.y, field.points_y, kSmallHeight / 2) - kSmallHeight / 2};
}

std::string_view map_view_name(MapView view) {
    switch (view) {
        case MapView::Clock:
            return "clock";
        case MapView::Big:
            return "big";
        case MapView::Small:
            return "small";
    }
    return "?";
}

bool TacticalMap::build(const TacticalMapDocs& docs, Widget& parent, const TextureLookup& textures,
                        std::string_view level) {
    static constexpr std::array<NameId, 6> kNames = {{{"h1", kButtonBase + Hide},
                                                      {"sb", kButtonBase + SmallToBig},
                                                      {"hs", kButtonBase + Open},
                                                      {"hb", kButtonBase + ClockToBig},
                                                      {"bh", kButtonBase + BigHide},
                                                      {"bs", kButtonBase + BigToSmall}}};
    const auto frame = [&](const assets::B2dDocument& doc, std::string_view path, std::string_view name) {
        FrameSpec spec;
        spec.b2d_path = path;
        spec.frame = name;
        spec.names = kNames;
        return static_cast<FrameWidget*>(build_frame_widget(parent, doc, spec, textures).root);
    };
    clock_frame_ = frame(docs.small, "hud/small_tactmap.b2d", "tacmap_off");
    small_frame_ = frame(docs.small, "hud/small_tactmap.b2d", "tacmap_on");
    big_frame_ = frame(docs.big, "hud/big_tactmap.b2d", "big_map");
    built_ = clock_frame_ && small_frame_ && big_frame_;
    if (!built_) return false;
    for (const assets::B2dButton& pb : docs.small.find_frame("tacmap_on")->buttons)
        if (pb.control == "p1") pan_rect_ = RectF::xywh(static_cast<float>(pb.x), static_cast<float>(pb.y), 0, 0);
    const std::string name = "tacmap_" + std::string(level);
    picture_ = picture_box(docs.pictures, name, textures);
    picture_b_ = picture_box(docs.pictures, name + "_b", textures);
    dot_ = picture_box(docs.small, "pointers", textures);
    camera_small_ = picture_box(docs.small, "camera_icon", textures);
    radar_ = picture_box(docs.small, "radar_frame", textures);
    for (const FrameBox& b : frame_boxes(docs.big, "pointers", textures))
        if (b.id >= 0 && b.id < static_cast<int>(pieces_.size())) pieces_[static_cast<size_t>(b.id)] = b;
    for (const FrameBox& b : frame_boxes(docs.big, "map_boundary", textures))
        if (b.id >= 0 && b.id < static_cast<int>(boundary_.size())) boundary_[static_cast<size_t>(b.id)] = b;
    camera_big_ = pieces_[static_cast<size_t>(MapIcon::Camera)];
    apply_visibility(visible_);
    return true;
}

void TacticalMap::layout(const HudScale& scale) {
    scale_ = scale;
    if (!built_) return;
    const auto right = [&](FrameWidget* w, float width) {
        w->rect = RectF::xywh((scale.width - width) * scale.factor, 0.0f, w->rect.width(), w->rect.height());
    };
    right(clock_frame_, kSmallFrame);
    right(small_frame_, kSmallFrame);
    right(big_frame_, kBigFrame);
}

void TacticalMap::apply_visibility(bool visible) {
    visible_ = visible;
    if (!built_) return;
    clock_frame_->set_visible(visible && view_ == MapView::Clock);
    small_frame_->set_visible(visible && view_ == MapView::Small);
    big_frame_->set_visible(visible && view_ == MapView::Big);
}

void TacticalMap::set_view(MapView view) {
    view_ = view;
    panning_ = false;
    apply_visibility(visible_);
}

void TacticalMap::cycle() {
    switch (view_) {
        case MapView::Clock:
            set_view(MapView::Big);
            return;
        case MapView::Big:
            set_view(MapView::Small);
            return;
        case MapView::Small:
            set_view(MapView::Clock);
            return;
    }
}

void TacticalMap::press(int button) {
    switch (button) {
        case Hide:
        case BigHide:
            set_view(MapView::Clock);
            return;
        case SmallToBig:
        case ClockToBig:
            set_view(MapView::Big);
            return;
        case Open:
        case BigToSmall:
            set_view(MapView::Small);
            return;
        default:
            return;
    }
}

void TacticalMap::set_camera(const vec3& eye, const vec3& target) {
    eye_ = eye;
    target_ = target;
}

void TacticalMap::add_unit(const game::units::Unit& u) {
    using game::units::UnitKind;
    if (!u.alive() || u.has(game::units::UnitHidden)) return;
    if (u.type == game::units::kBugholeType) {
        if (std::find(seen_holes_.begin(), seen_holes_.end(), u.id) == seen_holes_.end()) {
            seen_holes_.push_back(u.id);
            holes_.push_back(u.position);
        }
        return;
    }
    if (points_.size() >= kMaxPoints || u.kind == UnitKind::Object) return;
    if (u.kind == UnitKind::Bug)
        points_.push_back({MapIcon::Bug, 0, u.position});
    else if (u.side == game::units::Side::Human)
        points_.push_back({u.kind == UnitKind::Structure ? MapIcon::Building : MapIcon::Trooper, 0, u.position});
}

void TacticalMap::update(const game::units::UnitList& units, std::span<const vec3> waypoints) {
    points_.clear();
    for (const MapMark& m : marks_.marks()) {
        const game::units::Unit* u = units.find(m.unit);
        if (points_.size() < kMaxPoints) points_.push_back({m.icon, m.ping, u ? u->position : m.pos});
    }
    units.for_each([this](const game::units::Unit& u) { add_unit(u); });
    for (const vec3& p : waypoints)
        if (points_.size() < kMaxPoints) points_.push_back({MapIcon::Waypoint, 0, p});
}

void TacticalMap::tick(double seconds) {
    marks_.tick(seconds);
    ping_ += seconds;
    if (ping_ > kPingEnd) ping_ = kPingStart;
}

const FrameWidget* TacticalMap::frame_shown() const {
    switch (view_) {
        case MapView::Clock:
            return clock_frame_;
        case MapView::Big:
            return big_frame_;
        case MapView::Small:
            return small_frame_;
    }
    return nullptr;
}

TacticalMap::Window TacticalMap::window() const {
    if (view_ == MapView::Big)
        return {big_map_rect(field_, scale_.width), {margin(field_.points_x), margin(field_.points_y)}, kBigZoom};
    const RectF frame = scale_.to_hud(small_frame_->screen_rect());
    const RectF r = RectF::xywh(frame.x0 + pan_rect_.x0, frame.y0 + pan_rect_.y0, kSmallWidth, kSmallHeight);
    return {r, small_map_origin(field_, panning_ ? pan_ : map_pixel(field_, target_)), 1.0f};
}

bool TacticalMap::over(int x, int y) const {
    if (!built_ || !visible_) return false;
    return frame_shown()->screen_rect().contains(static_cast<float>(x), static_cast<float>(y));
}

std::optional<vec3> TacticalMap::input(const input::InputFrame& in, const HudScale& scale) {
    if (!built_ || !visible_ || view_ == MapView::Clock) return std::nullopt;
    const input::MouseFrame& m = in.mouse();
    const float x = static_cast<float>(m.x) / scale.factor, y = static_cast<float>(m.y) / scale.factor;
    const Window w = window();
    const bool inside = w.rect.contains(x, y);
    if (view_ == MapView::Big) {
        if ((m.pressed & platform::MouseLeft) && inside) return big_map_world(w.rect, x, y);
        return std::nullopt;
    }
    if ((m.pressed & platform::MouseLeft) && inside) {
        pan_ = {w.origin.x + kSmallWidth / 2, w.origin.y + kSmallHeight / 2};
        panning_ = true;
    } else if (panning_ && (m.buttons & platform::MouseLeft)) {
        pan_ = {w.origin.x + kSmallWidth / 2 - static_cast<float>(m.x - mouse_x_) / scale.factor,
                w.origin.y + kSmallHeight / 2 - static_cast<float>(m.y - mouse_y_) / scale.factor};
    } else {
        panning_ = false;
    }
    mouse_x_ = m.x;
    mouse_y_ = m.y;
    return std::nullopt;
}

RectF TacticalMap::place(const Window& w, const MapPixel& p, float width, float height) {
    const float x = std::floor(w.rect.x0 + (p.x - w.origin.x) * w.zoom - width / 2.0f);
    const float y = std::floor(w.rect.y0 + (p.y - w.origin.y) * w.zoom - height / 2.0f);
    return RectF::xywh(x, y, width, height);
}

void TacticalMap::draw_picture(Canvas& canvas, const Window& w) const {
    const FrameBox& box = marks_.revealed() && picture_b_.drawn() ? picture_b_ : picture_;
    if (!box.drawn()) return;
    const float x = w.origin.x / kPicture, y = w.origin.y / kPicture;
    canvas.quad(box.texture, w.rect,
                RectF{x, y, x + w.rect.width() / w.zoom / kPicture, y + w.rect.height() / w.zoom / kPicture}, kWhite);
}

// draw of the big map (0x4f6c80): three corners and four bars around the cut picture, the right side up to the edge.
void TacticalMap::draw_boundary(Canvas& canvas, const RectF& map) const {
    const auto& [top_left, vbar, bottom_left, hbar, bottom_right] = boundary_;
    const float cw = top_left.rect.width(), ch = top_left.rect.height();
    put(canvas, top_left, RectF::xywh(map.x0 - cw, map.y0 - ch, cw, ch));
    put(canvas, bottom_left, RectF::xywh(map.x0 - cw, map.y1, cw, ch));
    put(canvas, bottom_right, RectF::xywh(map.x1, map.y1, cw, ch));
    const float bh = hbar.rect.height(), bw = vbar.rect.width();
    put(canvas, hbar, RectF{map.x0, map.y0 - bh, scale_.width - kTopBarEnd, map.y0});
    put(canvas, hbar, RectF{map.x0, map.y1, map.x1, map.y1 + bh});
    put(canvas, vbar, RectF{map.x0 - bw, map.y0, map.x0, map.y1});
    put(canvas, vbar, RectF{map.x1, kRightBarTop, map.x1 + bw, map.y1});
}

void TacticalMap::draw_sprite(Canvas& canvas, const Window& w, const MapPoint& p) const {
    const auto icon = static_cast<size_t>(p.icon);
    const MapPixel px = map_pixel(field_, p.pos);
    if (view_ == MapView::Small) {
        put(canvas, dot_, place(w, px, dot_.rect.width(), dot_.rect.height()), kDotColours[icon]);
        return;
    }
    const FrameBox& piece = pieces_[icon];
    put(canvas, piece, place(w, px, piece.rect.width(), piece.rect.height()));
}

void TacticalMap::draw_points(Canvas& canvas, const Window& w) const {
    for (const MapPoint& p : points_) draw_sprite(canvas, w, p);
    if (view_ == MapView::Small)
        for (const vec3& hole : holes_) draw_sprite(canvas, w, {MapIcon::BugHole, 0, hole});
    // Radar ping of the marks: the disc grows in four steps.
    const float size = static_cast<float>(std::floor(ping_ * 4.0) * 0.25) * radar_.rect.width();
    for (const MapPoint& p : points_)
        if (p.ping != 0) put(canvas, radar_, place(w, map_pixel(field_, p.pos), size, size), p.ping);
}

void TacticalMap::draw_camera(Canvas& canvas, const Window& w) const {
    const FrameBox& box = view_ == MapView::Big ? camera_big_ : camera_small_;
    if (!box.drawn()) return;
    const RectF r = place(w, map_pixel(field_, target_), box.rect.width(), box.rect.height());
    // The cone of camera.ppm opens upwards (north), the canvas turns clockwise.
    const float angle = std::atan2(target_.x - eye_.x, target_.y - eye_.y);
    canvas.quad_rotated({box.texture, r, box.uv, kWhite, angle, r.x0 + r.width() / 2, r.y0 + r.height() / 2});
}

void TacticalMap::draw_clock(Canvas& canvas, const TextRenderer& text) const {
    const FrameWidget* frame = frame_shown();
    const FrameBox* at = frame->find_box(1);  // on_timer_display
    if (!at || !marks_.clock_visible()) return;
    const RectF r = scale_.to_hud(frame->screen_rect());
    TextStyle style;
    style.font = FontId::TextBlocks;
    style.colour = marks_.clock_colour();
    style.align = TextAlign::Center;
    canvas.set_layer(kLayerClock);
    // Centred in the box and one point down, as on the original's screen.
    text.draw(canvas, marks_.clock(), r.x0 + (at->rect.x0 + at->rect.x1) / 2, r.y0 + at->rect.y0 + 1.0f, style);
}

void TacticalMap::draw(Canvas& canvas, const TextRenderer& text) const {
    if (!built_ || !visible_) return;
    if (view_ != MapView::Clock) {
        const Window w = window();
        canvas.set_layer(kLayerMap);
        if (view_ == MapView::Big) draw_boundary(canvas, w.rect);
        canvas.push_clip(w.rect);
        draw_picture(canvas, w);
        draw_points(canvas, w);
        draw_camera(canvas, w);  // over the dots: the original tints the unit under the cone
        canvas.pop_clip();
    }
    draw_clock(canvas, text);
}

}  // namespace restta::ui::ingame
