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
constexpr units::TypeId kFlamer = 158;
constexpr units::TypeId kTrooper = 30;
constexpr units::TypeId kTanker = 25;
constexpr int32_t kFlamerClass = 0xa2;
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
    row(kFlamer, 0x800);  // weapon that sets on fire
    row(kTrooper, 0x800);
    t.rows[kTrooper].stats.size = 30.0f;
    row(kTanker, 0);
    row(51, 0);  // rock
    t.rows[51].stats.mass = 400.0f;
    row(53, 0);  // piece of the tanker
    t.rows[53].stats.mass = 400.0f;
    return t;
}

struct Fixture {
    units::AttrTable attr = make_attr();
    float ground = 0.0f;
    EffectSystem fx{attr, [this](float, float) -> std::optional<float> { return ground; }};
    units::UnitList units;
    EventQueue events;
    std::vector<ShotVisual> visuals;
    std::vector<Projectile> projectiles;
    std::vector<TrailSource> jets;
    std::vector<FirePatch> fires;
    uint64_t tick = 0;

    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            fx.tick({&events, &units, visuals, projectiles, {}, jets, fires}, kStep, ++tick);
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
    float shaken = 0.0f, shaken_far = 0.0f;
    for (int i = 0; i < 20; ++i) {
        f.step();
        shaken = std::max(shaken, std::abs(f.fx.shake_at({10, 0, 0}).pitch));
        shaken_far = std::max(shaken_far, std::abs(f.fx.shake_at({200, 0, 0}).pitch));
    }
    CHECK(shaken > 0.001f);
    CHECK(shaken <= 0.007f);  // strength 0.7 times 0.01
    CHECK_NEAR(shaken_far, 0.0f, 0.0f);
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
    REQUIRE(!sink.polygons.empty());
    for (const auto& polygon : sink.polygons) {
        CHECK(polygon.kind == render::PolyKind::Additive);
        CHECK_EQ(polygon.texture, 5u);
    }
    CHECK_EQ(f.events.next_seq(), seq);
    f.fx.clear();
    CHECK(f.fx.particles().empty());
}

TEST("game: effects, a particle fades out towards the ground") {
    Fixture f;
    f.shot(ShotVisualKind::GrenadeBlast);  // half size 2 at a height of 1: reaches down to -1
    f.step();
    REQUIRE(f.fx.particles().size() == 1u);
    const render::Argb colour = f.fx.particles()[0].colour;
    // Looks level along y: up in the picture is up in the world.
    world::CameraView view;
    view.world_to_view = mat4::look_at({0, -20, 0}, {0, 0, 0}, {0, 0, 1});
    const mat4 to_world = inverse(view.world_to_view);
    DrawTime t;
    t.tick = f.tick;
    t.alpha = 1.0f;
    render::RecordingSceneSink low;
    f.fx.draw(low, view, t);
    int dark = 0, full = 0;
    for (const auto& polygon : low.polygons) {
        for (const auto& v : polygon.vertices) {
            const float z = transform_point(to_world, v.pos).z;
            CHECK(z > -0.01f);  // cut at the ground
            if (z < 0.01f) {
                CHECK_EQ(v.colour & 0x00ffffffu, 0u);
                ++dark;
            }
            if (z >= 0.7f) {
                CHECK_EQ(v.colour, colour);
                ++full;
            }
        }
    }
    CHECK(dark > 0);
    CHECK(full > 0);
    f.ground = -10.0f;
    render::RecordingSceneSink high;
    f.fx.draw(high, view, t);
    CHECK_EQ(high.polygons.size(), 1u);
}

TEST("game: effects, a rocket sends out a smoke wave that grows and is gone within a second") {
    Fixture f;
    f.fx.set_mesh(Mesh::SmokeWave, {{{1, 0, 0}, 0, 0}, {{0, 1, 0}, 1, 0}, {{-1, 0, 0}, 0, 1}}, 9u);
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

TEST("game: effects, a flamer sends flames along the shot that grow and leave burning ground") {
    Fixture f;
    f.shot(ShotVisualKind::Beam, kFlamerClass);
    f.step();
    REQUIRE(count(f.fx, 0x0f) == 1);
    const Particle first = f.fx.particles()[0];
    CHECK(first.motion == Motion::Flame);
    f.visuals.clear();
    f.step(6);
    REQUIRE(count(f.fx, 0x0f) == 1);
    const Particle& later = f.fx.particles()[0];
    CHECK(later.position.x > first.position.x + 2.0f);  // 12 m/s for 0.2 s
    CHECK(later.half > first.half);
    CHECK((later.colour & 0xff) < 0xff);  // darker the further it is
    f.step(60);
    CHECK_EQ(count(f.fx, 0x0f), 0);
    // The ground burns where and as long as the simulation says (game/burning_ground.h).
    CHECK_EQ(count(f.fx, 0x10), 0);
    FirePatch patch;
    patch.id = 1;
    patch.centre = {10, 0, 2};
    patch.radius = 2.0f;
    f.fires = {patch};
    f.step(400);
    REQUIRE(count(f.fx, 0x10) == 1);
    CHECK(f.fx.particles()[0].motion == Motion::Fire);
    CHECK_NEAR(f.fx.particles()[0].half, 2.0f, 0.0f);
    CHECK_NEAR(f.fx.particles()[0].position.z, 2.0f, 0.0f);
    patch.id = 2;
    f.fires.push_back(patch);
    f.step();
    CHECK_EQ(count(f.fx, 0x10), 2);
    f.fires.clear();
    f.step();
    CHECK_EQ(count(f.fx, 0x10), 0);
}

TEST("game: effects, a unit hit by fire burns and the flames follow it") {
    Fixture f;
    const units::UnitId trooper = f.bug(kTrooper);
    f.step();  // the frame time the fuel counts in
    for (int i = 0; i < 4; ++i) {
        f.hurt(trooper, kFlamer);
        f.step();
    }
    REQUIRE(f.fx.emitters().size() == 1u);
    CHECK(f.fx.emitters()[0].kind == EmitterKind::Burning);
    f.units.find(trooper)->position = {20, 5, 0};
    f.step(5);
    CHECK_NEAR(f.fx.emitters()[0].position.x, 20.0f, 0.0f);
    CHECK(count(f.fx, 0x0f) > 0);
    f.step(400);  // 4 units of fuel at half a unit a second
    CHECK(f.fx.emitters().empty());
    CHECK_EQ(count(f.fx, 0x0f), 0);
}

TEST("game: effects, a rocket and a fighter draw smoke trails that fade out") {
    Fixture f;
    f.fx.set_trail_texture(8u);
    Projectile rocket;
    rocket.id = 4;
    rocket.flight = ProjectileFlight::Rocket;
    for (int i = 0; i < 6; ++i) {
        rocket.position = {static_cast<float>(i), 0, 5};
        f.projectiles.assign(1, rocket);
        f.jets = {{1, {static_cast<float>(i) * 5.0f, 10, 40}, true}};
        f.step();
    }
    REQUIRE(f.fx.trails().size() == 2u);
    CHECK_EQ(f.fx.trails()[0].nodes.size(), size_t{6});
    const world::CameraView view;
    render::RecordingSceneSink sink;
    DrawTime t;
    t.tick = f.tick;
    t.alpha = 1.0f;
    f.fx.draw(sink, view, t);
    size_t quads = 0;
    for (const auto& p : sink.polygons) quads += p.texture == 8u ? 1u : 0u;
    CHECK_EQ(quads, 10u);  // five segments each
    // A source far from where it was starts a new trail.
    f.jets = {{1, {500, 10, 40}, true}};
    f.projectiles.clear();
    f.step();
    CHECK_EQ(f.fx.trails().size(), 3u);
    f.jets.clear();
    f.step(40);  // the rocket trail lives 1 s, the jet trails 4 s
    CHECK_EQ(f.fx.trails().size(), 2u);
    f.step(100);
    CHECK(f.fx.trails().empty());
}

TEST("game: effects, an air strike bomb bursts twice, each time with a shock wave") {
    Fixture f;
    f.shot(ShotVisualKind::AirBomb, -1, 7.0f);
    f.visuals[0].to.x = 7.0f;
    f.step();
    CHECK_EQ(f.fx.particles().size(), 2u);  // the explosion and a smaller one beside it
    REQUIRE(f.fx.rings().size() == 2u);
    CHECK(f.fx.rings()[0].mesh == Mesh::ShockWave);
    CHECK_NEAR(f.fx.rings()[0].size, 25.0f, 0.0f);
    CHECK(f.fx.rings()[1].size < 18.0f);
    f.visuals.clear();
    f.step(16);  // the second burst comes after half a second
    CHECK(f.fx.rings().size() == 2u);
    f.step(60);
    CHECK(f.fx.rings().empty());
    CHECK(f.fx.particles().empty());
}

TEST("game: effects, a closing bug hole throws rocks that come to rest on the ground") {
    Fixture f;
    f.fx.set_mesh(Mesh::Rock1, {{{1, 0, 0}, 0, 0}, {{0, 1, 0}, 1, 0}, {{0, 0, 1}, 0, 1}}, 6u);
    const units::UnitId hole = f.bug(units::kBugholeType);
    GameEvent e;
    e.kind = EventKind::UnitKilled;
    e.unit = hole;
    e.a = units::kBugholeType;
    f.events.push(std::move(e));
    f.step();
    REQUIRE(f.fx.chunks().size() == 7u);
    f.step(10);
    CHECK(f.fx.chunks()[0].position.z > 2.0f);
    f.step(600);
    for (const Chunk& c : f.fx.chunks()) {
        CHECK(c.rest);
        CHECK_NEAR(c.position.z, 0.0f, 0.0f);
    }
}

TEST("game: effects, a dying tanker breaks into pieces and blood") {
    Fixture f;
    const units::UnitId tanker = f.bug(kTanker);
    GameEvent e;
    e.kind = EventKind::UnitKilled;
    e.unit = tanker;
    e.a = kTanker;
    f.events.push(std::move(e));
    f.step();
    REQUIRE(f.fx.chunks().size() == 5u);
    for (const Chunk& c : f.fx.chunks()) {
        CHECK(c.mesh == Mesh::TankerChunk);
        CHECK(c.scale >= 0.4f);
        CHECK(c.scale <= 1.6f);
    }
    // Blood in the colour of the tanker: 50 bursts of 0 to 3 drops.
    CHECK(count(f.fx, 2) > 40);
    CHECK(count(f.fx, 2) < 110);
}

TEST("game: effects, a dying tanker plays the model of its pieces once") {
    // One triangle on a node that the clip lifts by 4 m in a second.
    assets::KeyPools pools;
    pools.pos = {{vec3{0, 0, 1}}, {vec3{0, 0, 5}}};
    pools.rot = {{vec4{0, 0, 0, 1}, 0.0f, 1.0f / 4800.0f}, {vec4{0, 0, 0, 1}, 4800.0f, 0.0f}};
    assets::PdoNode root, piece;
    piece.parent = 0;
    piece.vertices.resize(3);
    piece.vertices[1].pos = {0, 0, 1};
    piece.vertices[2].pos = {1, 0, 0};
    piece.triangles.resize(1);
    piece.triangles[0].normal = {0, -1, 0};
    piece.triangles[0].v = {0, 1, 2};
    assets::PdoModel model;
    model.node_count = 2;
    model.levels.push_back({2, 0, 0, {root, piece}});
    model.animations.push_back({"explode", 30, 4800, {{}, {{assets::pack_key(0, 0), assets::pack_key(1, 1)}}}});

    Fixture f;
    GibsModel look;
    look.model = &model;
    look.pools = &pools;
    f.fx.set_tanker_gibs(look);
    GameEvent e;
    e.kind = EventKind::UnitKilled;
    e.unit = f.bug(kTanker);
    e.a = kTanker;
    f.events.push(std::move(e));
    f.step();
    REQUIRE(f.fx.gibs().size() == 1u);
    // The clip moves the piece, and the model goes at its end.
    const auto height = [&] {
        world::CameraView view;
        view.world_to_view = mat4::look_at({30, 0, 2}, {10, 0, 2}, {0, 0, 1});
        view.view.near_z = 1.0f;
        view.view.far_z = 200.0f;
        render::RecordingSceneSink sink;
        f.fx.draw(sink, view, DrawTime{f.tick, 1.0f, 1, 0.0});
        float top = -1.0f;
        for (const auto& p : sink.polygons)
            if (p.kind == render::PolyKind::World || p.kind == render::PolyKind::WorldNoFog)
                top = std::max(top, transform_point(inverse(view.world_to_view), p.vertices[0].pos).z);
        return top;
    };
    f.step(5);
    const float early = height();
    f.step(15);
    CHECK(early > 1.0f);
    CHECK(height() > early + 1.0f);
    f.step(15);
    CHECK(f.fx.gibs().empty());
}

TEST("game: effects, the emitters of the mission scripts") {
    Fixture f;
    f.fx.add_emitter(EmitterKind::Flare, {0, 0, 1}, 1.0f);
    f.step(15);
    CHECK(count(f.fx, 9) >= 5);  // 12.5 a second
    f.step(60);
    CHECK(f.fx.emitters().empty());
    CHECK_EQ(count(f.fx, 9), 0);
    // Dust and camp fire smoke run on; dust rises fast and grows, without an end.
    f.fx.add_emitter(EmitterKind::Dust, {0, 0, 1});
    f.fx.add_emitter(EmitterKind::EndgameDust, {50, 0, 1});
    f.fx.add_emitter(EmitterKind::CampSmoke, {100, 0, 1});
    f.step(90);
    CHECK_EQ(f.fx.emitters().size(), 3u);
    float highest = 0.0f, widest = 0.0f;
    for (const Particle& p : f.fx.particles()) {
        if (p.position.x > 25.0f) continue;
        highest = std::max(highest, p.position.z);
        widest = std::max(widest, p.half);
    }
    CHECK(highest > 30.0f);
    CHECK(widest > 10.0f);
}
