// Tests of game/effects: sprite sheets, what each shot picture and event turns into, lifetimes, splats and the camera
// shake. Invented units and attribute rows.
#include "test.h"

#include "game/effects/effects.h"
#include "game/weapon_table.h"

using namespace restta;
using namespace restta::game;
using namespace restta::game::effects;

namespace {

constexpr units::TypeId kRifle = 190;
constexpr units::TypeId kClaws = 191;
constexpr units::TypeId kBug = 26;
constexpr float kStep = 1.0f / 30.0f;

units::AttrTable make_attr() {
    units::AttrTable t;
    const auto row = [&](units::TypeId id, uint32_t flags) {
        t.present[static_cast<size_t>(id)] = true;
        t.rows[static_cast<size_t>(id)].id = id;
        t.rows[static_cast<size_t>(id)].flags = flags;
    };
    row(kRifle, 0x2000);  // weapon that draws blood
    row(kClaws, 0x1000);  // weapon that leaves a puff
    row(kBug, 0x3000);
    row(units::kBugholeType, 0);
    return t;
}

struct Fixture {
    units::AttrTable attr = make_attr();
    EffectSystem fx{attr, [](float, float) -> std::optional<float> { return 0.0f; }};
    units::UnitList units;
    EventQueue events;
    std::vector<ShotVisual> visuals;
    uint64_t tick = 0;

    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            fx.tick({&events, &units, visuals, {}}, kStep, ++tick);
        }
    }
    void shot(ShotVisualKind kind, int32_t weapon_class = -1, float size = 0.0f) {
        const vec3 to = kind == ShotVisualKind::Blast ? vec3{size, 0, 0} : vec3{10, 0, 1};
        visuals.assign(1, {kind, {0, 0, 1}, to, tick + 1, 1, 7, weapon_class});
    }
    units::UnitId bug(units::TypeId type = kBug) {
        units::Unit u;
        u.type = type;
        u.position = {10, 0, 0};
        return units.add(std::move(u));
    }
    void hurt(units::UnitId victim, units::TypeId source, units::UnitId shooter = units::kNoUnit) {
        GameEvent e;
        e.kind = EventKind::UnitDamaged;
        e.unit = victim;
        e.a = source;
        e.other = shooter;
        events.push(std::move(e));
    }
};

int count(const EffectSystem& fx, uint8_t def) {
    int n = 0;
    for (const Particle& p : fx.particles()) n += p.def == def ? 1 : 0;
    return n;
}

}  // namespace

TEST("game: effects, every frame of every sprite sheet lies inside its texture") {
    for (size_t def = 0; def < kSpriteDefs.size(); ++def) {
        for (int f = 0; f < kSpriteDefs[def].frames; ++f) {
            const UvRect r = frame_uv(static_cast<uint8_t>(def), f);
            CHECK(r.u >= 0.0f && r.u + r.du <= 1.001f);
            CHECK(r.v >= 0.0f && r.v + r.dv <= 1.001f);
        }
    }
    // AirExplode: 4 by 4, frame 5 is the second of the second row.
    CHECK_NEAR(frame_uv(0x22, 5).u, 0.25f, 1e-6f);
    CHECK_NEAR(frame_uv(0x22, 5).v, 0.25f, 1e-6f);
}

TEST("game: effects, one hit flash and one smoke puff per shooter") {
    Fixture f;
    constexpr int32_t kSmartRifle = 0xa0;
    for (int i = 0; i < 3; ++i) {
        f.shot(ShotVisualKind::Tracer, kSmartRifle);
        f.step();
    }
    CHECK_EQ(count(f.fx, 0x18), 1);  // 5 frames at 30 per second
    CHECK_EQ(count(f.fx, 8), 1);     // every 0.25 s
    f.shot(ShotVisualKind::Tracer, kSmartRifle);
    f.step(8);
    CHECK(count(f.fx, 0x18) <= 1);
    f.visuals.clear();
    f.step(60);
    CHECK(f.fx.particles().empty());
}

TEST("game: effects, explosions of grenade, rocket and bomb play once") {
    Fixture f;
    f.shot(ShotVisualKind::GrenadeBlast);
    f.step();
    REQUIRE(f.fx.particles().size() == 1u);
    CHECK_EQ(f.fx.particles()[0].def, 0x22);
    CHECK_NEAR(f.fx.particles()[0].half, 2.0f, 0.0f);
    f.shot(ShotVisualKind::RocketBlast);
    f.step();
    CHECK_EQ(count(f.fx, 0x23), 1);
    f.shot(ShotVisualKind::Blast, -1, 7.0f);
    f.step();
    CHECK_EQ(count(f.fx, 0x22), 2);
    f.visuals.clear();
    f.step(60);
    CHECK(f.fx.particles().empty());
}

TEST("game: effects, a hit draws blood only between types with the flag, a splat stays three seconds") {
    Fixture f;
    const units::UnitId bug = f.bug();
    const units::UnitId shooter = f.bug(kRifle);
    f.units.find(shooter)->position = {0, 0, 0};  // the blood flies on, away from the shooter
    int most_drops = 0;
    size_t most_splats = 0;
    for (int i = 0; i < 40; ++i) {
        f.hurt(bug, kRifle, shooter);
        f.step();
        most_drops = std::max(most_drops, count(f.fx, 1));
        most_splats = std::max(most_splats, f.fx.splats().size());
    }
    CHECK(most_drops > 0);
    CHECK(most_splats > 0u);  // drops fall to the ground at z = 0
    CHECK_EQ(count(f.fx, 6), 0);
    f.step(200);
    CHECK(f.fx.particles().empty());
    CHECK(f.fx.splats().empty());
    f.hurt(bug, kClaws);
    f.step();
    CHECK_EQ(count(f.fx, 6), 1);  // hit puff instead of blood
    CHECK_EQ(count(f.fx, 1), 0);
}

TEST("game: effects, a destroyed bug hole explodes and shakes the camera for a while") {
    Fixture f;
    const units::UnitId hole = f.bug(units::kBugholeType);
    GameEvent e;
    e.kind = EventKind::UnitKilled;
    e.unit = hole;
    e.a = units::kBugholeType;
    f.events.push(std::move(e));
    f.step();
    CHECK_EQ(count(f.fx, 0x21), 2);
    CHECK_EQ(count(f.fx, 10), 1);
    REQUIRE(f.fx.shakes().size() == 1u);
    float shaken = 0.0f, far = 0.0f;
    for (int i = 0; i < 20; ++i) {
        f.step();
        shaken = std::max(shaken, std::abs(f.fx.shake_at({10, 0, 0}).pitch));
        far = std::max(far, std::abs(f.fx.shake_at({200, 0, 0}).pitch));
    }
    CHECK(shaken > 0.001f);
    CHECK(shaken <= 0.007f);  // strength 0.7 times 0.01
    CHECK_NEAR(far, 0.0f, 0.0f);
    f.step(60);
    CHECK(f.fx.shakes().empty());
    // The black smoke stays: 25 particles a second that live 1.5 s.
    f.step(300);
    CHECK_EQ(f.fx.emitters().size(), size_t{1});
    CHECK(count(f.fx, 6) > 30);
    CHECK(count(f.fx, 6) < 45);
    CHECK_EQ(count(f.fx, 0x21), 0);
}

TEST("game: effects, low particle quality thins the smoke of a bug hole") {
    Fixture f;
    f.fx.set_detail(0);
    const units::UnitId hole = f.bug(units::kBugholeType);
    GameEvent e;
    e.kind = EventKind::UnitKilled;
    e.unit = hole;
    e.a = units::kBugholeType;
    f.events.push(std::move(e));
    f.step(400);
    CHECK(count(f.fx, 6) > 7);  // 0.3 times 25 particles a second that live 1.5 s
    CHECK(count(f.fx, 6) < 15);
}

TEST("game: effects, drawing uses the sprite texture and leaves the events alone") {
    Fixture f;
    f.fx.set_texture_lookup(
        [](std::string_view path) -> render::TextureId { return path == "sprites/effects/AirExplode.ppm" ? 5u : 0u; });
    f.shot(ShotVisualKind::GrenadeBlast);
    const uint64_t seq = f.events.next_seq();
    f.step();
    const world::CameraView view;
    render::RecordingSceneSink sink;
    DrawTime t;
    t.tick = f.tick;
    t.alpha = 1.0f;
    f.fx.draw(sink, view, t);
    REQUIRE(sink.polygons.size() == 1u);
    CHECK(sink.polygons[0].kind == render::PolyKind::Additive);
    CHECK_EQ(sink.polygons[0].texture, 5u);
    CHECK_EQ(f.events.next_seq(), seq);
    f.fx.clear();
    CHECK(f.fx.particles().empty());
}

TEST("game: effects, a rocket sends out a smoke wave that grows and is gone within a second") {
    Fixture f;
    f.fx.set_ring_mesh({{{1, 0, 0}, 0, 0}, {{0, 1, 0}, 1, 0}, {{-1, 0, 0}, 0, 1}}, 9u);
    f.shot(ShotVisualKind::RocketBlast);
    f.step(3);
    f.visuals.clear();
    REQUIRE(f.fx.rings().size() == 1u);
    const world::CameraView view;
    render::RecordingSceneSink sink;
    DrawTime t;
    t.tick = f.tick;
    t.alpha = 1.0f;
    f.fx.draw(sink, view, t);
    size_t waves = 0;
    for (const auto& p : sink.polygons) {
        if (p.texture != 9u) continue;
        ++waves;
        // Spawned in the first step, two steps of 1/30 s later: size 25 · 2/30.
        CHECK_NEAR(p.vertices[0].pos.x, 25.0f * 2.0f / 30.0f, 1e-3f);
    }
    CHECK_EQ(waves, 1u);
    f.step(30);
    CHECK(f.fx.rings().empty());
}
