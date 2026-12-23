#include "ui/ingame/map_marks.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace restta::ui::ingame {
namespace {

constexpr render::Argb kNone = 0;
constexpr render::Argb kYellow = 0xffffff00;
constexpr render::Argb kRed = 0xffff0000;
constexpr render::Argb kPurple = 0xffffa800;
constexpr render::Argb kBlue = 0xff289cff;

struct Row {
    std::string_view signal;
    int a_first;
    int a_last;
    int show_from;  // smallest b that shows the mark, below it the mark is gone (2: created hidden)
    MapIcon icon;
    render::Argb ping;
    std::string_view node;  // place of the mark when the signal carries none
};

// Type, colour and visibility of each mark from the list_entry_add_4f9b40 calls of the mission scripts (Nvidia build,
// addresses in docs/engine/tactical-map.md). First match wins.
constexpr Row kRows[] = {
    {"c1m1b_icon", 0xe, 0xe, 1, MapIcon::Target, kNone, ""},
    {"c1m1b_icon", 0xf, 0xf, 1, MapIcon::Destination, kRed, ""},
    {"c1m1c_zone_icon", 1, 1, 0, MapIcon::Vehicle, kYellow, ""},
    {"c1m3_pointer", 0, 2, 1, MapIcon::Target, kYellow, ""},
    {"c1m3_pointer", 3, 3, 1, MapIcon::Rescue, kRed, ""},
    {"c1m4_icon", 0, 1, 1, MapIcon::Rescue, kYellow, ""},
    {"c1m5_icon", 0, 1, 1, MapIcon::Destination, kYellow, ""},
    {"c1m5_icon", 2, 3, 1, MapIcon::Rescue, kYellow, ""},
    {"c1m6_marker", 1, 1, 2, MapIcon::Destination, kYellow, ""},
    {"c1m6_marker", 2, 2, 1, MapIcon::Destination, kYellow, ""},
    {"c1m7_marker", 2, 2, 2, MapIcon::Rescue, kRed, ""},
    {"c1m7_marker", 3, 3, 2, MapIcon::Destination, kPurple, ""},
    {"c2m1_icon", 0, 2, 1, MapIcon::Destination, kRed, ""},
    {"c2m2_icon", 0, 9, 1, MapIcon::Repair, kNone, ""},
    {"c2m3_icon", 2, 2, 1, MapIcon::Guard, kRed, ""},
    {"c2m3_icon", 1, 7, 1, MapIcon::Destination, kRed, ""},
    {"c2m4_icon", 0, 0, 1, MapIcon::Repair, kRed, "SS3"},
    {"c2m4_icon", 1, 1, 1, MapIcon::Destination, kPurple, "SS5"},
    {"c2m4_icon", 9, 9, 1, MapIcon::Destination, kPurple, "HPad3e"},
    {"c2m5_icon", 0, 2, 1, MapIcon::Vehicle, kYellow, ""},
    {"c2m6_icon", 0, 0, 1, MapIcon::Rescue, kRed, ""},
    {"c2m6_icon", 1, 1, 1, MapIcon::Destination, kPurple, ""},
    {"c2m7_icon", 0, 0, 1, MapIcon::Destination, kNone, "SS3"},
    {"c2m7_icon", 1, 1, 1, MapIcon::Destination, kYellow, "SS4"},
    {"c2m7_icon", 2, 2, 1, MapIcon::Destination, kYellow, "SS7"},
    {"c2m7_icon", 3, 3, 1, MapIcon::Rescue, kYellow, "Pen2"},
    {"c3m1_marker", 1, 1, 2, MapIcon::Rescue, kYellow, ""},
    {"c3m1_marker", 2, 2, 1, MapIcon::Rescue, kNone, ""},
    {"c3m3_icon", 3, 3, 1, MapIcon::Destination, kPurple, "SS8"},
    {"c3m3_icon", 4, 4, 1, MapIcon::Destination, kPurple, "SDoor"},
    {"c3m4_marker", 0, 1, 1, MapIcon::Destination, kPurple, ""},
    {"c3m7_marker", 0, 5, 1, MapIcon::Target, kNone, ""},
    {"c3m7_marker", 6, 6, 1, MapIcon::Teleporter, kRed, ""},
};

struct Clock {
    std::string_view signal;
    render::Argb colour;
    bool blink;
};

constexpr Clock kClocks[] = {
    {"c1m1b_timer", kRed, true},    {"c1m3_timer", kRed, false},     {"c2m1_countdown", kRed, true},
    {"c2m3_countdown", kRed, true}, {"c2m5_countdown", kRed, false}, {"c3m3_nova", kRed, false},
    {"c3m6_timer", kRed, true},     {"c3m7_timer", kBlue, false},
};

const Row* find_row(const game::GameEvent& e) {
    for (const Row& r : kRows)
        if (r.signal == e.text && e.a >= r.a_first && e.a <= r.a_last) return &r;
    return nullptr;
}

}  // namespace

void MapMarks::on_signal(const game::GameEvent& e, const NodePosition& nodes) {
    if (e.kind != game::EventKind::ScriptSignal) return;
    if (e.text == "c2m7_map") {
        revealed_ = e.a != 0;
        return;
    }
    if (clock_signal(e)) return;
    const Row* row = find_row(e);
    if (!row) return;
    const bool show = e.b >= row->show_from;
    if (!show) return hide(e);
    vec3 pos = e.pos;
    if (!row->node.empty() && nodes) {
        const std::optional<vec3> node = nodes(row->node);
        if (!node) return;
        pos = *node;
    }
    // A mark shown again replaces itself; a slot may hold several (C3M1: one per flashing zombie and tag).
    std::erase_if(entries_, [&](const Entry& m) {
        return m.signal == e.text && m.a == e.a && m.mark.unit == e.unit &&
               (e.unit != game::units::kNoUnit || (m.mark.pos.x == pos.x && m.mark.pos.y == pos.y));
    });
    entries_.push_back({e.text, e.a, {row->icon, row->ping, pos, e.unit}});
}

void MapMarks::hide(const game::GameEvent& e) {
    // Without a unit every mark of the slot goes.
    std::erase_if(entries_, [&](const Entry& m) {
        return m.signal == e.text && m.a == e.a && (e.unit == game::units::kNoUnit || m.mark.unit == e.unit);
    });
}

bool MapMarks::clock_signal(const game::GameEvent& e) {
    for (const Clock& c : kClocks) {
        if (c.signal != e.text) continue;
        if (e.text == "c1m1b_timer") {
            run_clock(e.value, c.colour, c.blink);
        } else if (e.text == "c1m3_timer") {
            run_clock(e.value, c.colour, c.blink);
            running_ = e.b != 0;
        } else if (e.a == 1) {
            run_clock(e.value, c.colour, c.blink);
        } else {
            running_ = false;  // stopped or over: the time stays
            blink_ = false;
        }
        return true;
    }
    return false;
}

void MapMarks::run_clock(double seconds, render::Argb colour, bool blink) {
    left_ = seconds;
    colour_ = colour;
    blink_ = blink;
    phase_ = 0.0;
    running_ = true;
}

void MapMarks::tick(double seconds) {
    phase_ = std::fmod(phase_ + seconds, 2 * kBlinkSeconds);
    if (running_) left_ = std::max(0.0, left_ - seconds);
}

std::vector<MapMark> MapMarks::marks() const {
    std::vector<MapMark> out;
    out.reserve(entries_.size());
    for (const Entry& e : entries_) out.push_back(e.mark);
    return out;
}

std::string MapMarks::clock() const {
    const int total = static_cast<int>(left_);
    char buf[16];
    std::snprintf(buf, sizeof buf, "%02d:%02d", total / 60, total % 60);
    return buf;
}

}  // namespace restta::ui::ingame
