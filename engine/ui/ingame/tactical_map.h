// Tactical map of the mission: the small map (class 0xc6, entry_c6_message_4f7c90, draw 0x4f9350, hud/
// small_tactmap.b2d), the big map (class 0xc7, entry_c7_message_4f5a10, draw 0x4f6c80, hud/big_tactmap.b2d) and the
// clock that both frames carry. Layout, points and F10 order: docs/engine/tactical-map.md.
//
// The frames are widgets of the HUD's tree (their buttons work like the other HUD buttons), everything else is drawn
// here in HUD coordinates. The picture is tacmap_<level> of Interface/FrontEndTacMaps.b2d: 256 x 256, one pixel per
// 5 m terrain step, the field centred in it, north (+y) up.
#pragma once

#include "assets/b2d.h"
#include "core/math.h"
#include "game/units/unit.h"
#include "input/input_frame.h"
#include "ui/canvas.h"
#include "ui/frame_widget.h"
#include "ui/ingame/map_marks.h"
#include "ui/ingame/ui_scale.h"
#include "ui/text.h"
#include "ui/widget.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace restta::files {
class FileSystem;
}

namespace restta::ui::ingame {

// Terrain grid points of the level (+0x1d9c, +0x1da0); point (0, 0) is the world origin.
struct MapField {
    uint32_t points_x = 257;
    uint32_t points_y = 257;
};

struct MapPixel {
    float x = 0;
    float y = 0;
};

// Pixel of the 256 x 256 picture that shows a world point.
MapPixel map_pixel(const MapField& field, const vec3& world);
// Rectangle of the big map's picture on a HUD area width wide: cut to the field, 1.25 HUD points per picture pixel,
// 11 from the right edge and 15 from the top (entry_c7_message_4f5a10, Create).
RectF big_map_rect(const MapField& field, float width);
// World point (z 0) under a HUD point of the big map's picture (messages 7 and 8).
vec3 big_map_world(const RectF& map, float x, float y);
// Left upper picture pixel of the small map's 160 x 120 window around centre, kept on the field (message 0xb1b).
MapPixel small_map_origin(const MapField& field, MapPixel centre);

// Order of F10 (st_user_input_47ca70, 0x47d85a to 0x47d942): clock only, big map, small map, clock only.
enum class MapView : uint8_t { Clock, Big, Small };
std::string_view map_view_name(MapView view);

// The three .b2d files of the map.
struct TacticalMapDocs {
    const assets::B2dDocument& small;     // hud/small_tactmap.b2d
    const assets::B2dDocument& big;       // hud/big_tactmap.b2d
    const assets::B2dDocument& pictures;  // Interface/FrontEndTacMaps.b2d
};

// A dot or sprite of this tick.
struct MapPoint {
    MapIcon icon = MapIcon::Trooper;
    render::Argb ping = 0;
    vec3 pos;
};

class TacticalMap {
public:
    static constexpr int kButtonBase = 1000;  // widget ids, above the HUD's
    enum Button : int { Hide, SmallToBig, Open, ClockToBig, BigHide, BigToSmall, ButtonCount };

    // Builds the frames under parent. false (and nothing drawn) when a frame is missing.
    bool build(const TacticalMapDocs& docs, Widget& parent, const TextureLookup& textures, std::string_view level);
    bool built() const { return built_; }
    void set_field(const MapField& field) { field_ = field; }
    // Places the frames at the right edge of the HUD area.
    void layout(const HudScale& scale);
    // Shows the frames of the current view; visible false (cinematic, HUD off) hides the map.
    void apply_visibility(bool visible);

    MapView view() const { return view_; }
    void set_view(MapView view);
    void cycle();  // F10
    // Button of one of the frames (Button above).
    void press(int button);

    // Camera of this tick: the small map follows the target, the camera symbol looks from eye to target.
    void set_camera(const vec3& eye, const vec3& target);
    MapMarks& marks() { return marks_; }
    const MapMarks& marks() const { return marks_; }
    // Units and marks of this tick; bugholes stay on the map once seen (point_add_for_entry_4f7aa0).
    void update(const game::units::UnitList& units, std::span<const vec3> waypoints = {});
    void tick(double seconds);
    const std::vector<MapPoint>& points() const { return points_; }

    // Mouse on the map (logical pixels): drags the small map's view while the left button is held, returns the world
    // point (z 0) of a left click on the big map.
    std::optional<vec3> input(const input::InputFrame& in, const HudScale& scale);
    // Picture under a HUD point, and frames under a logical point.
    bool over(int x, int y) const;

    void draw(Canvas& canvas, const TextRenderer& text) const;

private:
    struct Window {  // where picture pixels go on the HUD area
        RectF rect;
        MapPixel origin;  // picture pixel at the left upper corner
        float zoom = 1.0f;
    };
    Window window() const;  // of the view shown (Small or Big)
    static RectF place(const Window& w, const MapPixel& p, float width, float height);
    void add_unit(const game::units::Unit& u);
    void draw_picture(Canvas& canvas, const Window& w) const;
    void draw_boundary(Canvas& canvas, const RectF& map) const;
    void draw_points(Canvas& canvas, const Window& w) const;
    void draw_sprite(Canvas& canvas, const Window& w, const MapPoint& p) const;
    void draw_camera(Canvas& canvas, const Window& w) const;
    void draw_clock(Canvas& canvas, const TextRenderer& text) const;
    const FrameWidget* frame_shown() const;

    bool built_ = false;
    bool visible_ = true;
    MapField field_;
    MapView view_ = MapView::Clock;  // +0x527 bit 1 at the start
    HudScale scale_;
    MapMarks marks_;
    std::vector<MapPoint> points_;
    std::vector<game::units::UnitId> seen_holes_;
    std::vector<vec3> holes_;
    vec3 eye_, target_;
    MapPixel pan_;
    bool panning_ = false;
    int mouse_x_ = 0, mouse_y_ = 0;
    double ping_ = 0.25;  // radar phase +0x530, 0.25 to 2.0
    FrameWidget* clock_frame_ = nullptr;
    FrameWidget* small_frame_ = nullptr;
    FrameWidget* big_frame_ = nullptr;
    RectF pan_rect_;  // PB p1 of tacmap_on: corner of the picture window
    FrameBox picture_, picture_b_;
    FrameBox dot_, camera_small_, radar_, camera_big_;
    std::array<FrameBox, 20> pieces_{};   // big "pointers", by MapIcon
    std::array<FrameBox, 5> boundary_{};  // map_boundary: top left, vbar, bottom left, hbar, bottom right
};

}  // namespace restta::ui::ingame
