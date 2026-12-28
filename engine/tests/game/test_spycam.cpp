// Tests for the spy cam (game/spycam.h): who can send it out, flight, turning, walls, ground and ceiling, the battery,
// the end and the return of the view, the debug commands.
#include "test.h"

#include "core/debug_commands.h"
#include "game/spycam.h"
#include "weapon_test_support.h"

#include <cmath>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::game;
using namespace restta::game::units;

namespace {

constexpr TypeId kScout = 104;
constexpr TypeId kSoldier = 122;
constexpr float kSpeed = 50.0f;
constexpr float kBattery = 150.0f;
constexpr double kDt = 0.05;

struct World {
    bool wall = false;  // a wall at x = 110
    float ground = 0.0f;
    bool down = false;
    int sounds = 0;
    bool sound_on = false;
    UnitList units;
    EventQueue events;
    uint64_t tick = 0;
    SpyCamSystem cam{{kSpeed, kBattery}, map()};

    World() {
        cam.set_down([this](UnitId) { return down; });
        cam.set_sound([this](std::optional<vec3> at) {
            sound_on = at.has_value();
            ++sounds;
        });
    }
    SpyCamSystem::Map map() {
        SpyCamSystem::Map m;
        m.blocked = [this](vec3 a, vec3 b) { return wall && a.x < 110.0f && b.x >= 110.0f; };
        m.ground = [this](float, float, float z) { return z >= ground ? std::optional(ground) : std::nullopt; };
        m.min = {0.0f, 0.0f};
        m.max = {200.0f, 200.0f};
        m.ceiling = 40.0f;
        return m;
    }
    UnitId add(TypeId type, vec3 pos = {100.0f, 100.0f, 0.0f}) {
        return units.add(make_unit({type, UnitKind::Soldier, Side::Human, pos, 100.0f}));
    }
    void press(UnitId id) {
        GameEvent e;
        e.kind = EventKind::SpecialCommand;
        e.unit = id;
        e.a = kSpecialSpyCam;
        e.b = 1;
        events.push(std::move(e));
    }
    void step(int n = 1, const SpyCamInput& in = {}) {
        for (int i = 0; i < n; ++i) {
            events.begin_tick(++tick);
            cam.steer(in);
            cam.tick({units, events, kDt});
        }
    }
};

SpyCamInput forward() {
    SpyCamInput in;
    in.forward = true;
    return in;
}

bool is_near(float a, float b) {
    return std::abs(a - b) < 0.01f;
}

bool call(const debug::Registry& reg, const std::string& line) {
    const auto parsed = debug::parse_line(line);
    if (!parsed) return false;
    const debug::Handler* handler = reg.find(parsed->name);
    if (!handler) return false;
    debug::Output out;
    return (*handler)(parsed->args, out).kind() == debug::Outcome::Kind::Done;
}

}  // namespace

TEST("game: spy cam types 104 to 107 carry it, the drain grows with the suit") {
    for (int type = 100; type < 112; ++type)
        CHECK(carries_spy_cam(static_cast<TypeId>(type)) == (type >= 104 && type <= 107));
    CHECK(spy_cam_drain(104).moving == 7.5f);
    CHECK(spy_cam_drain(105).idle == 1.0f);
    CHECK(spy_cam_drain(106).moving == 15.0f);
    CHECK(spy_cam_drain(107).idle == 2.0f);
    CHECK(spy_cam_drain(108).moving == 30.0f);
}

TEST("game: spy cam starts 10 m above the scout, who becomes the only selected unit") {
    World w;
    const UnitId soldier = w.add(kSoldier);
    const UnitId scout = w.add(kScout, {100.0f, 100.0f, 3.0f});
    (void)w.units.select(soldier);
    CHECK(!w.cam.open(w.units, soldier));
    CHECK(w.cam.open(w.units, scout));
    CHECK(!w.cam.open(w.units, scout));
    CHECK(is_near(w.cam.flying().position.z, 13.0f));
    CHECK(is_near(w.cam.flying().yaw, w.units.find(scout)->yaw));
    CHECK(w.cam.flying().battery == kBattery);
    CHECK(w.units.selected() == std::vector<UnitId>{scout});
    CHECK(w.sound_on);
}

TEST("game: spy cam left button flies forward, right button back, the mouse turns") {
    World w;
    w.press(w.add(kScout));
    w.step();
    REQUIRE(w.cam.camera().has_value());
    w.step(10, forward());  // 0.5 s at 50 m/s
    CHECK(is_near(w.cam.flying().position.x, 125.0f));
    SpyCamInput back;
    back.back = true;
    w.step(10, back);
    CHECK(is_near(w.cam.flying().position.x, 100.0f));
    SpyCamInput both = forward();
    both.back = true;  // the left button wins
    w.step(1, both);
    CHECK(is_near(w.cam.flying().position.x, 102.5f));
    SpyCamInput turn;
    turn.dx = 500;   // 1 rad to the right
    turn.dy = -250;  // 0.5 rad up
    w.step(1, turn);
    CHECK(is_near(w.cam.flying().yaw, -1.0f));
    CHECK(is_near(w.cam.flying().pitch, 0.5f));
    turn.dx = 0;
    turn.dy = -100000;
    w.step(1, turn);
    CHECK(w.cam.flying().pitch == kSpyCamMaxPitch);
}

TEST("game: spy cam walls stop it, ground, ceiling and border keep it in") {
    World w;
    w.press(w.add(kScout));
    w.step();
    w.wall = true;
    w.step(20, forward());
    CHECK(is_near(w.cam.flying().position.x, 107.5f));  // the step that would reach it does not happen
    w.wall = false;
    w.step(100, forward());
    CHECK(is_near(w.cam.flying().position.x, 200.0f));  // border
    SpyCamInput down;
    down.dy = 100000;
    w.step(1, down);
    w.step(20, forward());
    CHECK(is_near(w.cam.flying().position.z, kSpyCamClearance));
    SpyCamInput up;
    up.dy = -100000;
    w.step(1, up);
    w.step(40, forward());
    CHECK(is_near(w.cam.flying().position.z, 40.0f));
}

TEST("game: spy cam the battery drains faster in flight and ends it when empty") {
    World w;
    const UnitId scout = w.add(kScout);
    w.press(scout);
    w.step();
    const float start = w.cam.flying().battery;
    w.step(20);  // 1 s idle at 1 per second
    CHECK(is_near(start - w.cam.flying().battery, 1.0f));
    w.step(20, forward());  // 1 s flying at 7.5 per second
    CHECK(is_near(start - w.cam.flying().battery, 8.5f));
    w.step(2830);  // 141.5 s idle
    CHECK(!w.cam.camera().has_value());
    CHECK(!w.sound_on);
    w.press(scout);  // a new camera has a full battery
    w.step();
    CHECK(w.cam.flying().battery > kBattery - 1.0f);
}

TEST("game: spy cam a second command, a knockdown and death take it back") {
    World w;
    const UnitId scout = w.add(kScout);
    w.press(scout);
    w.step();
    w.press(scout);
    w.step();
    CHECK(!w.cam.camera().has_value());

    w.press(scout);
    w.step();
    w.down = true;
    w.step();
    CHECK(!w.cam.camera().has_value());
    CHECK(!w.cam.open(w.units, scout));

    w.down = false;
    CHECK(w.cam.open(w.units, scout));
    w.units.find(scout)->health = 0.0f;
    w.units.find(scout)->flags |= UnitDead;
    w.step();
    CHECK(!w.cam.camera().has_value());
}

TEST("game: spy cam debug commands fly and turn") {
    debug::Registry registry;  // outlives the registration in the world
    World w;
    w.cam.register_debug(registry);
    CHECK(!call(registry, "spycam fly forward 5"));
    w.press(w.add(kScout));
    w.step();
    CHECK(call(registry, "spycam fly forward 10"));
    w.step(12);
    CHECK(is_near(w.cam.flying().position.x, 125.0f));
    CHECK(call(registry, "spycam turn 500,0 10"));
    w.step(10);
    CHECK(is_near(w.cam.flying().yaw, -1.0f));
    CHECK(w.cam.debug_lines().front().find("battery") != std::string::npos);
}
