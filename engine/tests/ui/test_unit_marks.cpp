// Tests for the marks over living units (ui/ingame/unit_marks.h), the rules of
// docs/engine/oberflaeche/verhalten.md 3.9.
#include "invented_b2d.h"
#include "test.h"

#include "assets/b2d.h"
#include "ui/canvas.h"
#include "ui/ingame/unit_marks.h"

#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::ui;
using namespace restta::ui::ingame;
using restta::game::units::Side;
using restta::game::units::TypeId;
using restta::game::units::Unit;

namespace {

// The boxes of hud/uniticon.b2d the marks use; the u of each box tells them apart.
constexpr std::string_view kBoxes = R"([F0]
D="unit_icons" 176 66
B0="Kernel" 0 0 0 0 22 22 0 0 0.01 0.1 0.1 0.1
B1="PFC" 0 8 0 22 22 22 0 0 0.08 0.1 0.1 0.1
B2="Medic" 0 10 44 22 22 22 0 0 0.10 0.1 0.1 0.1
[F1]
D="health" 23 3
B0="Box" 0 0 0 0 23 3 0 0 0.2 0.6 0.2 0.02
[F2]
D="Fuel" 6 6
B0="Box" 0 0 0 0 6 6 0 0 0.3 0.5 0.05 0.05
[F3]
D="LT_FRAME" 32 40
B0="Box" 0 0 0 0 32 40 0 0 0.4 0.6 0.25 0.3
[F4]
D="black_bar" 23 3
B0="black_bar" 0 0 0 0 23 3 0 0 0.7 0.9 0.2 0.02
)";

constexpr TypeId kTrooper = 92;  // command suit
constexpr TypeId kMarauder = 98;

Unit soldier(TypeId type = kMarauder) {
    Unit u;
    u.type = type;
    u.health = 50.0f;
    u.max_health = 100.0f;
    u.psi = 40.0f;
    u.weapons[0] = {.type = 150, .ammo = 30, .max_ammo = 60};
    return u;
}

Unit selected(TypeId type = kMarauder) {
    Unit u = soldier(type);
    u.flags |= game::units::UnitSelected;
    return u;
}

// A soldier of rank 0 on the second place, armour 30 of 60.
UnitFacts facts() {
    return {.place = 1, .rank = 0, .armour = 30.0f, .armour_max = 60.0f, .store = 0.5f, .delivery_left = 0.0f};
}

UnitMark mark(const Unit& u, const UnitFacts& f = facts(), MarkView view = MarkView::World) {
    return unit_mark(u, view, f);
}

}  // namespace

TEST("ui: marks over living units of the platoon only, no civilians, no bugs, no hidden") {
    CHECK(!mark(selected()).empty());
    Unit u = selected();
    u.side = Side::Computer;
    CHECK(mark(u).empty());
    u = selected();
    u.flags |= game::units::UnitHidden;
    CHECK(mark(u).empty());
    u = selected();
    u.flags |= game::units::UnitDead;
    CHECK(mark(u).empty());
    for (const int civilian : {110, 115, 140, 141, 142}) CHECK(mark(selected(static_cast<TypeId>(civilian))).empty());
    UnitFacts f = facts();
    f.place = -1;
    CHECK(mark(selected(), f).empty());
}

TEST("ui: marks over living units: the box shows possession, specialist type or rank") {
    Unit u = selected(116);
    CHECK(mark(u).code == 12);  // engineer
    CHECK(mark(selected(121)).code == 10);
    CHECK(mark(selected(124)).code == 11);
    CHECK(mark(selected(132)).code == 9);
    u.possessed = true;
    CHECK(mark(u).code == 13);
    UnitFacts f = facts();
    f.hud_shown = true;
    const std::pair<int, int> ranks[] = {{0, 8}, {1, 7}, {2, 6}, {3, 6}, {4, 4},
                                         {5, 3}, {6, 2}, {7, 1}, {8, 0}, {11, 0}};
    for (const auto& [rank, box] : ranks) {
        f.rank = rank;
        CHECK(mark(selected(), f).code == box);
    }
    f.rank = -1;
    CHECK(mark(selected(), f).code == -1);
}

TEST("ui: marks over living units: a box only for the lieutenant, the soldier the HUD shows and specialists") {
    CHECK(mark(soldier()).empty());
    CHECK(mark(selected()).code == -1);  // selected alone gives bars, no box
    CHECK(mark(soldier(120)).code == 10);
    Unit brain = soldier();
    brain.possessed = true;
    CHECK(mark(brain).code == 13);
    UnitFacts shown = facts();
    shown.hud_shown = true;
    CHECK(mark(selected(), shown).code == 8);
    UnitFacts lieutenant = facts();
    lieutenant.place = 0;
    const UnitMark lt = mark(soldier(), lieutenant);
    CHECK(lt.code == 8);
    CHECK(lt.lt_frame);
    CHECK(mark(selected(), lieutenant).lt_frame);
    CHECK(!mark(selected()).lt_frame);
    CHECK(!mark(soldier(120)).upper.has_value());  // bars and dots only for the selected
    CHECK(!mark(soldier(120)).lower.has_value());
}

TEST("ui: marks over living units: the upper bar is yellow armour, without armour red health") {
    const UnitMark armoured = mark(selected());
    REQUIRE(armoured.upper.has_value());
    CHECK_EQ(armoured.upper->colour, Argb{0xffffff00});
    CHECK_NEAR(armoured.upper->share, 0.5f, 1e-5f);
    UnitFacts f = facts();
    f.armour = 0.005f;
    const UnitMark bare = mark(selected(), f);
    CHECK_EQ(bare.upper->colour, Argb{0xffd40000});
    CHECK_NEAR(bare.upper->share, 0.5f, 1e-5f);
    f.armour = 90.0f;
    CHECK_NEAR(mark(selected(), f).upper->share, 1.0f, 1e-5f);
}

TEST("ui: marks over living units: the lower bar is the ammunition of the weapon in hand") {
    const UnitMark m = mark(selected());
    REQUIRE(m.lower.has_value());
    CHECK_EQ(m.lower->colour, Argb{0xff79bafd});
    CHECK_NEAR(m.lower->share, 0.5f, 1e-5f);
    Unit u = selected();
    u.weapons[1] = {.type = 151, .ammo = 90, .max_ammo = 60};
    u.active_weapon = 1;
    CHECK_NEAR(mark(u).lower->share, 1.5f, 1e-5f);  // not limited to 1
    u.weapons[0].type = 185;                        // revolver as the first item
    CHECK_NEAR(mark(u).lower->share, 0.0f, 1e-5f);
}

TEST("ui: marks over living units: the lower bar blinks after a delivery, also unselected") {
    UnitFacts f = facts();
    f.delivery_left = 3.0f;
    const UnitMark fresh = mark(soldier(), f);
    REQUIRE(fresh.lower.has_value());
    CHECK(fresh.lower->lit);
    CHECK(!fresh.upper.has_value());
    f.delivery_left = 2.7f;  // 0.3 s after: dark
    CHECK(!mark(soldier(), f).lower->lit);
    f.delivery_left = 2.45f;  // 0.55 s after: lit again
    CHECK(mark(soldier(), f).lower->lit);
    f.delivery_left = 0.0f;
    CHECK(!mark(soldier(), f).lower.has_value());
}

TEST("ui: marks over living units: the right dot is the shield of the command suit or the repair tool") {
    const UnitMark half = mark(selected(kTrooper));
    REQUIRE(half.fuel_right.has_value());
    CHECK_EQ(*half.fuel_right, Argb{0xffffcd00});  // 255 - 100 * 0.5
    UnitFacts empty_store = facts();
    empty_store.store = 0.0f;
    CHECK_EQ(*mark(selected(95), empty_store).fuel_right, Argb{0xffffff00});
    CHECK_EQ(*mark(selected(117), empty_store).fuel_right, Argb{0xffff9b00});  // the engine's tool never runs down
    CHECK(!mark(selected()).fuel_right.has_value());
    CHECK(!mark(soldier(kTrooper)).fuel_right.has_value());
}

TEST("ui: marks over living units: the left dot is the psi energy of a psychic, not Cheng's") {
    const UnitMark m = mark(selected(126));
    REQUIRE(m.fuel_left.has_value());
    CHECK_EQ(*m.fuel_left, Argb{0xff7900b7});  // 74 + 94 * 0.5, 0, 112 + 142 * 0.5
    CHECK(mark(selected(127)).fuel_left.has_value());
    CHECK(!mark(selected(132)).fuel_left.has_value());
    UnitFacts empty_store = facts();
    empty_store.store = 0.0f;
    CHECK(!mark(selected(126), empty_store).fuel_left.has_value());
}

TEST("ui: marks over living units: none in the scope and the locked view, shown through the spy camera") {
    CHECK(mark(selected(), facts(), MarkView::Scope).empty());
    CHECK(mark(selected(), facts(), MarkView::Locked).empty());
    CHECK(!mark(selected(), facts(), MarkView::SpyCam).empty());
}

TEST("ui: marks over living units: places, sizes and order of the parts, the bars cut by their share") {
    auto doc = assets::parse_b2d(std::string(kB2dHead) + std::string(kBoxes));
    REQUIRE(doc.ok());
    doc->path = "hud/uniticon.b2d";  // without a file of its own the textures have no path
    const MarkIcons icons = load_mark_icons(*doc, [](std::string_view) { return TextureId{7}; });
    UnitFacts f = facts();
    f.place = 0;
    const Unit u = selected(kTrooper);
    RecordingCanvas canvas;
    draw_unit_marks(canvas, icons, std::vector<PlacedMark>{{{100.0f, 100.0f}, mark(u, f)}});
    const auto q = canvas.quads();
    REQUIRE(q.size() == 7);  // dot, ground and bar twice, frame, box
    const auto at = [&q](size_t i, float x, float y, float w, float h) {
        CHECK_NEAR(q[i].dst.x0, x, 1e-4f);
        CHECK_NEAR(q[i].dst.y0, y, 1e-4f);
        CHECK_NEAR(q[i].dst.x1 - q[i].dst.x0, w, 1e-4f);
        CHECK_NEAR(q[i].dst.y1 - q[i].dst.y0, h, 1e-4f);
    };
    at(0, 112.0f, 99.0f, 6.0f, 6.0f);                  // right dot
    at(1, 89.0f, 99.0f, 23.0f, 3.0f);                  // ground of the armour
    at(2, 89.0f, 99.0f, 11.5f, 3.0f);                  // half of it
    CHECK_NEAR(q[2].uv.x1 - q[2].uv.x0, 0.1f, 1e-5f);  // texture cut as well
    CHECK_EQ(q[2].colour, Argb{0xffffff00});
    at(3, 89.0f, 102.0f, 23.0f, 3.0f);  // ground of the ammunition
    at(4, 89.0f, 102.0f, 11.5f, 3.0f);
    at(5, 84.0f, 72.0f, 32.0f, 40.0f);     // lieutenant frame
    at(6, 89.0f, 75.0f, 22.0f, 22.0f);     // box
    CHECK_NEAR(q[6].uv.x0, 0.08f, 1e-5f);  // PFC

    canvas.clear();
    const Unit psychic = selected(126);
    draw_unit_marks(canvas, icons, std::vector<PlacedMark>{{{100.0f, 100.0f}, mark(psychic)}});
    CHECK_NEAR(canvas.quads()[0].dst.x0, 81.0f, 1e-4f);  // left dot
    CHECK_NEAR(canvas.quads()[0].dst.y0, 99.0f, 1e-4f);
}
