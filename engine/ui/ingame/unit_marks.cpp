// Marks over living units, see unit_marks.h.
#include "ui/ingame/unit_marks.h"

#include "game/cloak.h"
#include "game/shield.h"
#include "game/specialists.h"
#include "ui/ingame/hud_detail.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace restta::ui::ingame {

namespace {

using game::units::OrderKind;
using game::units::TypeId;
using game::units::Unit;

constexpr int kLayer = 280;  // over the world, under every panel (Hud::kLayerFrames)

// Upper left corner of each part from the point of the mark (object_overlay_draw_495ea0).
constexpr vec2 kBoxAt{-11.0f, -25.0f};  // 0x55c728, 0x55c43c
constexpr vec2 kFrameAt{-16.0f, -28.0f};
constexpr vec2 kUpperAt{-11.0f, -1.0f};
constexpr vec2 kLowerAt{-11.0f, 2.0f};
constexpr vec2 kRightDotAt{12.0f, -1.0f};
constexpr vec2 kLeftDotAt{-19.0f, -1.0f};

constexpr Argb kArmourColour = 0xffffff00;
constexpr Argb kHealthColour = 0xffd40000;
constexpr Argb kAmmoColour = 0xff79bafd;
constexpr float kLeastArmour = 0.01f;
constexpr TypeId kRevolver = 185;
constexpr float kBlinkSeconds = 3.0f;  // list_entry_set_flag8_496fb0
constexpr float kBlinkStep = 0.25f;

constexpr int kBrain = 13, kEngineer = 12, kMist = 11, kMedic = 10, kPsi = 9;

// Civilians, scientists and the child carry no mark (id_in_set_41fb40).
bool civilian(TypeId type) {
    return (type >= 110 && type <= 115) || (type >= 140 && type <= 142);
}

// Box of a rank (table 0x496d44); ranks of mods count as the highest, -1 without a soldier.
int rank_box_code(int rank) {
    constexpr std::array<int, 9> kBoxes{8, 7, 6, 6, 4, 3, 2, 1, 0};
    return rank < 0 ? -1 : kBoxes[static_cast<size_t>(std::min(rank, 8))];
}

// status_code_by_key_496be0: the first line that fits.
int state_code(const Unit& u, int rank) {
    if (u.possessed) return kBrain;
    if (game::treatment_of(u.type) == OrderKind::Repair) return kEngineer;
    if (game::treatment_of(u.type) == OrderKind::Heal) return kMedic;
    if (game::cloaks(u.type)) return kMist;
    if (game::raises_force_shield(u.type)) return kPsi;
    return rank_box_code(rank);
}

Argb opaque(float red, float green, float blue) {
    const auto channel = [](float v) { return static_cast<Argb>(v); };
    return 0xff000000u | (channel(red) << 16) | (channel(green) << 8) | channel(blue);
}

MarkBar upper_bar(const Unit& u, const UnitFacts& facts) {
    const bool armoured = facts.armour > kLeastArmour;
    const float value = armoured ? facts.armour : u.health;
    const float full = armoured ? facts.armour_max : u.max_health;
    return {full > 0.0f ? std::clamp(value / full, 0.0f, 1.0f) : 0.0f, armoured ? kArmourColour : kHealthColour};
}

MarkBar lower_bar(const Unit& u, const UnitFacts& facts) {
    const int hand = hud_detail::hand_slot(u);
    // ORIGINAL: empty with the revolver as the first item (bit 1 of +0x24 of the answer to 0x247); that the first
    // weapon place is that item is a guess. Not limited to 1.
    const bool empty = hand < 0 || u.weapons[0].type == kRevolver;
    const float share = empty ? 0.0f : hud_detail::ammo_share(u.weapons[static_cast<size_t>(hand)]);
    const bool lit =
        facts.delivery_left <= 0.0f || static_cast<int>((kBlinkSeconds - facts.delivery_left) / kBlinkStep) % 2 == 0;
    return {share, kAmmoColour, lit};
}

// The dot "Fuel" right of the bars: shield of the command suit or charge of the repair tool, orange full, yellow empty.
std::optional<Argb> right_dot(const Unit& u, const UnitFacts& facts) {
    float share = 0.0f;
    if (game::raises_power_shield(u.type))
        share = facts.store;
    else if (game::treatment_of(u.type) == OrderKind::Repair)
        share = 1.0f;  // the engine's repair tool never runs down
    else
        return std::nullopt;
    return opaque(255.0f, 255.0f - 100.0f * share, 0.0f);
}

// The dot left of the bars: psi energy. Cheng (132) lacks the type flag 0x10 the original asks for.
std::optional<Argb> left_dot(const Unit& u, const UnitFacts& facts) {
    if (!game::raises_force_shield(u.type) || u.type == 132 || !(facts.store > 0.0f) || !(u.psi > 0.0f))
        return std::nullopt;
    return opaque(74.0f + 94.0f * facts.store, 0.0f, 112.0f + 142.0f * facts.store);
}

FrameBox first_box(const assets::B2dDocument& doc, std::string_view name, const TextureLookup& textures) {
    const assets::B2dFrame* frame = doc.find_frame(name);
    if (!frame || frame->bitmaps.empty()) return {};
    return make_frame_box(doc, frame->bitmaps.front(), textures);
}

void draw_box(Canvas& canvas, const FrameBox& box, vec2 at, Argb colour) {
    hud_detail::draw_box_in(canvas, box, RectF::xywh(at.x, at.y, box.rect.width(), box.rect.height()), colour);
}

// The black ground in full width, over it the coloured bar cut to its share, picture and texture.
void draw_bar(Canvas& canvas, const MarkIcons& icons, const MarkBar& bar, vec2 at) {
    draw_box(canvas, icons.black, at, render::kWhite);
    if (!bar.lit || !(bar.share > 0.0f)) return;
    FrameBox cut = icons.bar;
    cut.rect.x1 = cut.rect.x0 + cut.rect.width() * bar.share;
    cut.uv.x1 = cut.uv.x0 + cut.uv.width() * bar.share;
    draw_box(canvas, cut, at, bar.colour);
}

}  // namespace

MarkIcons load_mark_icons(const assets::B2dDocument& doc, const TextureLookup& textures) {
    MarkIcons out;
    if (const assets::B2dFrame* codes = doc.find_frame("unit_icons"))
        out.codes = make_frame_boxes(doc, *codes, textures);
    out.lt_frame = first_box(doc, "LT_FRAME", textures);
    out.bar = first_box(doc, "health", textures);
    out.black = first_box(doc, "black_bar", textures);
    out.fuel = first_box(doc, "Fuel", textures);
    return out;
}

UnitMark unit_mark(const Unit& u, MarkView view, const UnitFacts& facts) {
    UnitMark out;
    if (view == MarkView::Scope || view == MarkView::Locked) return out;
    if (u.side != game::units::Side::Human || civilian(u.type) || facts.place < 0) return out;
    if (!u.alive() || u.has(game::units::UnitHidden)) return out;

    const bool lieutenant = facts.place == 0;
    const int code = state_code(u, facts.rank);
    if (lieutenant || facts.hud_shown || code >= kPsi) out.code = code;
    out.lt_frame = lieutenant;
    if (u.selected()) {
        out.upper = upper_bar(u, facts);
        out.fuel_right = right_dot(u, facts);
        out.fuel_left = left_dot(u, facts);
    }
    if (u.selected() || facts.delivery_left > 0.0f) out.lower = lower_bar(u, facts);
    return out;
}

void draw_unit_marks(Canvas& canvas, const MarkIcons& icons, std::span<const PlacedMark> marks) {
    canvas.set_layer(kLayer);
    for (const PlacedMark& m : marks) {
        const vec2 at{std::trunc(m.at.x), std::trunc(m.at.y)};
        const UnitMark& mark = m.mark;
        if (mark.fuel_right) draw_box(canvas, icons.fuel, at + kRightDotAt, *mark.fuel_right);
        if (mark.fuel_left) draw_box(canvas, icons.fuel, at + kLeftDotAt, *mark.fuel_left);
        if (mark.upper) draw_bar(canvas, icons, *mark.upper, at + kUpperAt);
        // ORIGINAL: an unselected unit after a delivery gets no height set for the coloured bar; built full.
        if (mark.lower) draw_bar(canvas, icons, *mark.lower, at + kLowerAt);
        if (mark.lt_frame) draw_box(canvas, icons.lt_frame, at + kFrameAt, render::kWhite);
        if (const FrameBox* box = hud_detail::find_in(icons.codes, mark.code))
            draw_box(canvas, *box, at + kBoxAt, render::kWhite);
    }
}

}  // namespace restta::ui::ingame
