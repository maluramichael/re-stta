// Tests for the search lights (game/lamps.h, render::lamp_intensity): carriers, the HUD command, the cone.
#include "test.h"

#include "game/lamps.h"
#include "render/lighting.h"

#include <vector>

using namespace restta;
using namespace restta::game;
using units::Unit;

namespace {

Unit soldier(int32_t platoon_slot, units::TypeId type = 122) {
    Unit u;
    u.type = type;
    u.side = units::Side::Human;
    u.platoon_slot = platoon_slot;
    return u;
}

}  // namespace

TEST("lamps: squad leaders and scout suits carry one") {
    for (const int slot : {36, 42, 48}) CHECK(carries_lamp(soldier(slot)));
    for (const int slot : {37, 41, 54, -1}) CHECK(!carries_lamp(soldier(slot)));
    CHECK(carries_lamp(soldier(37, 104)));
    CHECK(carries_lamp(soldier(-1, 109)));
    CHECK(!carries_lamp(soldier(37, 110)));
    Unit bug = soldier(36, 104);
    bug.side = units::Side::Computer;
    CHECK(!carries_lamp(bug));
}

TEST("lamps: burn in dark levels, the key I switches them") {
    EventQueue events;
    LampSystem lamps;
    const Unit leader = soldier(36);
    uint64_t tick = 0;
    const auto press = [&] {
        events.begin_tick(++tick);
        events.push(EventKind::HudCommand, units::kNoUnit, units::kNoUnit, kLampCommand, 1);
        lamps.tick(events);
    };
    lamps.start(false);
    CHECK(!lamps.lit(leader));
    press();
    CHECK(!lamps.lit(leader));

    events.clear();  // a new mission has its own queue
    lamps.start(true);
    CHECK(lamps.lit(leader));
    Unit dead = leader;
    dead.flags |= units::UnitDead;
    CHECK(!lamps.lit(dead));
    press();
    CHECK(!lamps.lit(leader));
    press();
    CHECK(lamps.lit(leader));
}

TEST("lamps: the cone lights what is ahead") {
    const render::Lamp lamp{vec3{0.0f, 0.0f, 2.0f}, vec2{1.0f, 0.0f}};
    const auto at = [&](float x, float y) { return render::lamp_intensity(lamp, vec3{x, y, 2.0f}, 1.0f); };
    REQUIRE(at(13.0f, 0.0f).has_value());
    CHECK_NEAR(*at(13.0f, 0.0f), 0.5f, 1e-4f);  // on the axis, half the way from the radius to 25 m
    CHECK(*at(13.0f, 3.0f) < *at(13.0f, 0.0f));
    CHECK(!at(-5.0f, 0.0f));  // behind
    CHECK(!at(26.0f, 0.0f));  // too far
    CHECK(!at(10.0f, 9.0f));  // outside the 35 degrees
}

TEST("lamps: map object vertices in the cone get brighter") {
    const std::vector<render::Lamp> lamps{{vec3{0.0f, 0.0f, 2.0f}, vec2{1.0f, 0.0f}}};
    CHECK_EQ(render::lamp_vertex_colour(0x80101010u, lamps, vec3{-5.0f, 0.0f, 2.0f}), 0x80101010u);
    const render::Argb lit = render::lamp_vertex_colour(0x80101010u, lamps, vec3{10.0f, 0.0f, 2.0f});
    CHECK_EQ(lit >> 24, 0x80u);
    CHECK(((lit >> 16) & 0xffu) > 0x10u);
    CHECK(((lit >> 16) & 0xffu) > (lit & 0xffu));  // warm: more red than blue
}
