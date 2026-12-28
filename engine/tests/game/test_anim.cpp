// Tests für game/anim/animation.h: Abtastung, Pose, AnimationPlayer mit erfundenen Modellen; mit RESTTA_DATA alle
// Animationen der Installation.
#include "game/anim/animation.h"

#include "assets/anim_keys.h"
#include "assets/pdo.h"
#include "core/files.h"
#include "exe_image.h"
#include "test.h"

#include <algorithm>
#include <bit>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <string>

using namespace restta;
using namespace restta::game::anim;
using assets::KeyPools;
using assets::PdoModel;
using assets::PdoNode;

namespace {

constexpr float kHalfSqrt2 = 0.70710678f;

// Drehung um z um den Winkel a.
vec4 rot_z(float a) {
    return {0, 0, std::sin(a / 2), std::cos(a / 2)};
}

void set_rest(PdoNode& n, vec3 p, vec4 q) {
    const float v[7] = {p.x, p.y, p.z, q.x, q.y, q.z, q.w};
    for (int i = 0; i < 7; ++i) n.raw[0x44 / 4 + i] = std::bit_cast<uint32_t>(v[i]);
    n.raw[0x60 / 4] = std::bit_cast<uint32_t>(1.0f);
}

PdoNode make_node(const char* name, int parent, uint32_t kind = 0) {
    PdoNode n;
    n.name = name;
    n.parent = parent;
    n.kind = kind;
    set_rest(n, {}, {0, 0, 0, 1});
    return n;
}

// Pools und Spuren bauen: Schlüssel = (Zeit, Lage, Drehung); Kehrwerte wie in qtset.dat.
struct Builder {
    KeyPools pools;
    std::vector<uint32_t> track(std::initializer_list<std::tuple<float, vec3, vec4>> keys) {
        std::vector<uint32_t> out;
        const size_t first = pools.rot.size();
        for (const auto& [t, p, q] : keys) {
            const uint32_t pi = static_cast<uint32_t>(pools.pos.size());
            const uint32_t ri = static_cast<uint32_t>(pools.rot.size());
            pools.pos.push_back({p});
            pools.rot.push_back({q, t, 0.0f});
            out.push_back(assets::pack_key(pi, ri));
        }
        for (size_t i = first; i + 1 < pools.rot.size(); ++i)
            pools.rot[i].inv_duration = 1.0f / (pools.rot[i + 1].time - pools.rot[i].time);
        return out;
    }
};

// Modell mit einem Abschnitt, Knoten wie angegeben und einer Animation der Länge len.
PdoModel make_model(std::vector<PdoNode> nodes, uint32_t len = 4800) {
    PdoModel m;
    m.name = "test";
    m.node_count = static_cast<uint32_t>(nodes.size());
    m.radius = 1.0f;
    assets::PdoLevel l;
    l.node_count = m.node_count;
    l.nodes = std::move(nodes);
    m.levels.push_back(l);
    assets::PdoAnimation a;
    a.name = "walk";
    a.unknown_18 = 30;
    a.length_ticks = len;
    a.tracks.resize(m.node_count);
    m.animations.push_back(a);
    return m;
}

vec3 origin(const mat4& m) {
    return transform_point(m, {0, 0, 0});
}

bool is_near(vec3 a, vec3 b, float eps = 1e-5f) {
    return near_equal(a.x, b.x, eps) && near_equal(a.y, b.y, eps) && near_equal(a.z, b.z, eps);
}
// q und -q sind dieselbe Drehung: Vergleich über |Skalarprodukt|.
bool same_rotation(vec4 a, vec4 b, float eps = 1e-5f) {
    return near_equal(std::fabs(dot(a, b)), 1.0f, eps);
}

FrameTime frame(uint32_t tick, double seconds_avg = 1.0 / 30.0) {
    FrameTime t;
    t.seconds = seconds_avg;
    t.seconds_avg = seconds_avg;
    t.tick = tick;
    return t;
}

}  // namespace

TEST("game: anim Quaternionen wie 0x53cef0 und 0x53cde0") {
    // Hamilton-Produkt: i * j = k, j * i = -k.
    CHECK(quat_mul({1, 0, 0, 0}, {0, 1, 0, 0}) == (vec4{0, 0, 1, 0}));
    CHECK(quat_mul({0, 1, 0, 0}, {1, 0, 0, 0}) == (vec4{0, 0, -1, 0}));
    // Drehung um z um 90 Grad: x-Achse wird y-Achse.
    CHECK(is_near(transform_dir(quat_to_mat4(rot_z(kPi / 2)), {1, 0, 0}), {0, 1, 0}));
    // Matrix des Produkts = Produkt der Matrizen (Reihenfolge wie tqs_stack_push_53d780).
    const vec4 a = normalize(vec4{0.3f, -0.2f, 0.5f, 0.7f}), b = normalize(vec4{-0.6f, 0.1f, 0.2f, 0.4f});
    CHECK(near_equal(quat_to_mat4(quat_mul(a, b)), quat_to_mat4(a) * quat_to_mat4(b), 1e-5f));
    // nlerp: Anteil begrenzt, negatives Skalarprodukt dreht den zweiten Schlüssel um, Ergebnis mit w >= 0.
    CHECK(same_rotation(quat_nlerp(rot_z(0), rot_z(1), -3.0f), rot_z(0)));
    CHECK(same_rotation(quat_nlerp(rot_z(0), rot_z(1), 7.0f), rot_z(1)));
    CHECK(same_rotation(quat_nlerp(rot_z(0), -rot_z(1), 1.0f), rot_z(1)));
    const vec4 h = quat_nlerp(rot_z(0), -rot_z(kPi / 2), 0.5f);
    CHECK(same_rotation(h, rot_z(kPi / 4)));
    CHECK(h.w > 0.0f);
    // Vorzeichenregel 0x53cfb0: w = 0, dann entscheidet z.
    const vec4 c = quat_nlerp({0, 0, -1, 0}, {0, 0, -1, 0}, 0.5f);
    CHECK(c == (vec4{0, 0, 1, 0}));
}

TEST("game: anim Spur mit zwei Schlüsseln bei halber Zeit") {
    Builder b;
    const auto keys = b.track({{0.0f, {0, 0, 0}, rot_z(0)}, {4800.0f, {2, 4, 6}, rot_z(kPi / 2)}});
    const NodeTransform t = sample_track(keys, b.pools, {2400.0f, 1.0f}, {});
    CHECK(is_near(t.pos, {1, 2, 3}));
    CHECK(same_rotation(t.rot, rot_z(kPi / 4)));  // nlerp in der Mitte ist genau der halbe Winkel
    CHECK(near_equal(length(t.rot), 1.0f));
    // Maßstab der Art (+0x58) wirkt auf die Lage, nicht auf die Drehung.
    const NodeTransform s = sample_track(keys, b.pools, {2400.0f, 2.0f}, {});
    CHECK(is_near(s.pos, {2, 4, 6}));
    // Ein Viertel: Lage linear, Drehung nlerp (nicht slerp: Winkel etwas anders als 22,5 Grad).
    const NodeTransform q = sample_track(keys, b.pools, {1200.0f, 1.0f}, {});
    CHECK(is_near(q.pos, {0.5f, 1, 1.5f}));
    const vec4 expect = normalize(rot_z(0) + (rot_z(kPi / 2) - rot_z(0)) * 0.25f);
    CHECK(same_rotation(q.rot, expect));
    CHECK(!same_rotation(q.rot, rot_z(kPi / 8), 1e-6f));
    // Knotenmatrix: erst drehen, dann verschieben.
    const mat4 m = node_matrix(t);
    CHECK(is_near(transform_point(m, {1, 0, 0}), vec3{1 + kHalfSqrt2, 2 + kHalfSqrt2, 3}));
}

TEST("game: anim Ende der Spur und ein Schlüssel") {
    Builder b;
    const auto keys =
        b.track({{0.0f, {0, 0, 0}, rot_z(0)}, {100.0f, {1, 0, 0}, rot_z(0.5f)}, {200.0f, {5, 0, 0}, rot_z(1)}});
    // Ab der Zeit des letzten Schlüssels gilt er unverändert.
    for (const float t : {200.0f, 250.0f, 1e6f}) {
        const NodeTransform e = sample_track(keys, b.pools, {t, 1.0f}, {});
        CHECK(is_near(e.pos, {5, 0, 0}));
        CHECK(e.rot == rot_z(1));
    }
    // Genau auf einem Schlüssel: dieser (Anteil 0 zum nächsten).
    CHECK(is_near(sample_track(keys, b.pools, {100.0f, 1.0f}, {}).pos, {1, 0, 0}));
    CHECK(is_near(sample_track(keys, b.pools, {150.0f, 1.0f}, {}).pos, {3, 0, 0}));

    // Ein Schlüssel ergibt Stillstand.
    Builder c;
    const auto one = c.track({{0.0f, {7, 8, 9}, rot_z(0.3f)}});
    for (const float t : {0.0f, 160.0f, 4799.0f, 1e5f}) {
        const NodeTransform e = sample_track(one, c.pools, {t, 1.0f}, {});
        CHECK(is_near(e.pos, {7, 8, 9}));
        CHECK(e.rot == rot_z(0.3f));
    }
    // Ohne Schlüssel oder mit Index außerhalb der Pools: Ersatzwert.
    const NodeTransform fb{{1, 1, 1}, rot_z(2)};
    CHECK(sample_track({}, c.pools, {10.0f, 1.0f}, fb).pos == fb.pos);
    const uint32_t bad[] = {assets::pack_key(999, 0)};
    CHECK(sample_track(bad, c.pools, {10.0f, 1.0f}, fb).pos == fb.pos);
}

TEST("game: anim vor dem ersten Schlüssel") {
    // ORIGINAL (0x53f5d0): vor dem ersten Schlüssel ist der Anteil negativ, die Lage läuft rückwärts weiter, die
    // Drehung bleibt (nlerp begrenzt den Anteil). In den Daten beginnt jede Spur bei 0.
    Builder b;
    const auto keys = b.track({{100.0f, {0, 0, 0}, rot_z(0)}, {200.0f, {10, 0, 0}, rot_z(1)}});
    const NodeTransform t = sample_track(keys, b.pools, {50.0f, 1.0f}, {});
    CHECK(is_near(t.pos, {-5, 0, 0}));
    CHECK(same_rotation(t.rot, rot_z(0)));
}

TEST("game: anim Kind folgt dem Elter") {
    Builder b;
    auto m = make_model({make_node("Scene Root", -1), make_node("arm", 0), make_node("hand", 1)});
    m.animations[0].tracks[1].keys = b.track({{0.0f, {1, 0, 0}, rot_z(0)}, {2400.0f, {1, 0, 0}, rot_z(kPi / 2)}});
    m.animations[0].tracks[2].keys = b.track({{0.0f, {1, 0, 0}, rot_z(0)}});
    // Zeit 2400: Arm um 90 Grad gedreht, Hand eine Einheit entlang der gedrehten x-Achse.
    const Pose p = sample_pose(m, {0, 0, 2400.0f}, b.pools);
    REQUIRE(p.nodes.size() == 3);
    CHECK(near_equal(p.nodes[0], mat4::identity()));
    CHECK(is_near(origin(p.nodes[1]), {1, 0, 0}));
    CHECK(is_near(origin(p.nodes[2]), {1, 1, 0}));
    CHECK(is_near(transform_dir(p.nodes[2], {1, 0, 0}), {0, 1, 0}));
    // Zeit 0: alles gestreckt.
    const Pose p0 = sample_pose(m, {0, 0, 0.0f}, b.pools);
    CHECK(is_near(origin(p0.nodes[2]), {2, 0, 0}));
    // Ohne Animation: Ruhelage (hier alles im Ursprung).
    const Pose r = sample_pose(m, {0, -1, 2400.0f}, b.pools);
    CHECK(is_near(origin(r.nodes[2]), {0, 0, 0}));
    // Abschnitt außerhalb: leere Pose.
    CHECK(sample_pose(m, {5, 0, 0.0f}, b.pools).nodes.empty());
    // Elternindex nach dem Kind (nicht in den Daten): wird nachgereicht.
    auto m2 = make_model({make_node("Scene Root", -1), make_node("hand", 2), make_node("arm", 0)});
    m2.animations[0].tracks[1].keys = b.track({{0.0f, {1, 0, 0}, rot_z(0)}});
    m2.animations[0].tracks[2].keys = b.track({{0.0f, {1, 0, 0}, rot_z(kPi / 2)}});
    const Pose q = sample_pose(m2, {0, 0, 0.0f}, b.pools);
    CHECK(is_near(origin(q.nodes[1]), {1, 1, 0}));
}

TEST("game: anim Wurzel und statischer Knoten") {
    Builder b;
    auto m =
        make_model({make_node("Scene Root", -1), make_node("arm", 0), make_node("weapon", 1, assets::kNodeKindAttach)});
    set_rest(m.levels[0].nodes[2], {0, 0, 3}, rot_z(0));
    // Wurzel mit Schlüsseln: bleibt Einheitsmatrix (0x541200 nimmt die Lage des Objekts).
    m.animations[0].tracks[0].keys = b.track({{0.0f, {9, 9, 9}, rot_z(1)}});
    m.animations[0].tracks[1].keys = b.track({{0.0f, {1, 0, 0}, rot_z(kPi / 2)}});
    // Statischer Knoten (+0x28 Bit 1) mit Schlüsseln: wird nicht abgetastet, Ruhelage relativ zum Elter.
    m.animations[0].tracks[2].keys = b.track({{0.0f, {50, 0, 0}, rot_z(1)}});
    const Pose p = sample_pose(m, {0, 0, 0.0f}, b.pools);
    CHECK(near_equal(p.nodes[0], mat4::identity()));
    CHECK(is_near(origin(p.nodes[2]), {1, 0, 3}));
    CHECK(is_near(transform_dir(p.nodes[2], {1, 0, 0}), {0, 1, 0}));  // Drehung des Elters
    // Ein Knoten mit Art 1 (Bit 0) wird abgetastet.
    m.levels[0].nodes[2].kind = 1;
    CHECK(is_near(origin(sample_pose(m, {0, 0, 0.0f}, b.pools).nodes[2]), {1, 50, 0}));
}

TEST("game: anim Ruhelage aus dem letzten Abschnitt") {
    // ORIGINAL (0x53faa0): die Ruhelage des letzten Abschnitts gilt für alle; Lage ohne Maßstab (0x5340e0).
    Builder b;
    auto m = make_model({make_node("Scene Root", -1), make_node("tag", 0, assets::kNodeKindAttach)});
    set_rest(m.levels[0].nodes[1], {1, 0, 0}, rot_z(0));
    assets::PdoLevel second = m.levels[0];
    set_rest(second.nodes[1], {0, 2, 0}, rot_z(0));
    m.levels.push_back(second);
    m.scale = 2.0f;
    CHECK(is_near(origin(sample_pose(m, {0, 0, 0.0f}, b.pools).nodes[1]), {0, 2, 0}));
    CHECK(is_near(origin(sample_pose(m, {1, 0, 0.0f}, b.pools).nodes[1]), {0, 2, 0}));
    const NodeTransform r = rest_transform(m, 1);
    CHECK(is_near(r.pos, {0, 2, 0}));
    // Abgetastete Lagen dagegen mit Maßstab.
    m.levels[0].nodes[1].kind = 0;
    m.animations[0].tracks[1].keys = b.track({{0.0f, {1, 0, 0}, rot_z(0)}});
    CHECK(is_near(origin(sample_pose(m, {0, 0, 0.0f}, b.pools).nodes[1]), {2, 0, 0}));
}

TEST("game: anim Schleife und Halt") {
    auto m = make_model({make_node("Scene Root", -1)}, 4800);
    AnimationPlayer p(m);
    // Bilddauer 1/32 s: genau 150 Ticks je Logik-Tick (in float ohne Rundung, unabhängig vom Compiler).
    constexpr double kStep = 1.0 / 32.0;
    p.play(0, 2.0f);  // 300 je Tick
    CHECK_EQ(p.length(), 4800.0f);
    int ends = 0;
    for (uint32_t i = 1; i <= 15; ++i) ends += p.tick(frame(i, kStep));
    CHECK_EQ(ends, 0);
    CHECK_EQ(p.time(), 4500.0f);
    CHECK_EQ(p.tick(frame(16, kStep)), 1);  // 4800 ist schon das Ende: Umlauf auf 0
    CHECK_EQ(p.time(), 0.0f);
    CHECK_EQ(p.tick(frame(17, kStep)), 0);
    CHECK_EQ(p.time(), 300.0f);
    // Großer Schritt: mehrere Umläufe in einem Tick.
    p.set_speed(100.0f);  // 15000 Ticks
    CHECK_EQ(p.tick(frame(18, kStep)), 3);
    CHECK_EQ(p.time(), 300.0f + 15000.0f - 3 * 4800.0f);

    // Halt: steht auf der Länge, Tempo 0, Ende einmal gemeldet.
    p.play(0, 16.0f, EndMode::Hold);  // 2400 je Tick
    CHECK_EQ(p.tick(frame(19, kStep)), 0);
    CHECK_EQ(p.tick(frame(20, kStep)), 1);
    CHECK_EQ(p.time(), 4800.0f);
    CHECK_EQ(p.speed(), 0.0f);
    CHECK_EQ(p.tick(frame(21, kStep)), 0);
    CHECK_EQ(p.time(), 4800.0f);

    // Tempo 0 oder negativ: kein Fortschritt (0x5422a0 nur bei Tempo > 0).
    p.play(0, -1.0f);
    p.tick(frame(22));
    CHECK_EQ(p.time(), 0.0f);
    // Zeitbasis ist seconds_avg (4800 je Sekunde), nicht scale: 1/30 s ergibt 160 Ticks, 1/60 s 80.
    p.play(0, 1.0f);
    p.tick(frame(23));
    CHECK_NEAR(p.time(), 160.0, 1e-3);
    p.play(0, 1.0f);
    p.tick(frame(24, 1.0 / 60.0));
    CHECK_NEAR(p.time(), 80.0, 1e-3);
    // Länge 0 hängt nicht (ABWEICHUNG).
    auto z = make_model({make_node("Scene Root", -1)}, 0);
    AnimationPlayer q(z);
    q.play(0);
    CHECK_EQ(q.tick(frame(1)), 0);
    CHECK_EQ(q.time(), 0.0f);
    // Ohne Animation oder ohne Modell: nichts.
    AnimationPlayer none;
    none.play(0);
    CHECK_EQ(none.animation(), -1);
    CHECK_EQ(none.tick(frame(1)), 0);
    // Nach Namen, ohne Groß-/Kleinschreibung.
    CHECK(q.play("WALK"));
    CHECK(!q.play("run"));
    // Über den ganzen Namen (0x18 Byte), nicht nur 0x14 Zeichen wie bei den Anhängepunkten.
    z.animations.push_back(z.animations[0]);
    z.animations[0].name = "abcdefghijklmnopqrstA";
    z.animations[1].name = "abcdefghijklmnopqrstB";
    CHECK(q.play("ABCDEFGHIJKLMNOPQRSTB"));
    CHECK_EQ(q.animation(), 1);
}

TEST("game: anim Interpolation der Zeit zwischen zwei Ticks") {
    Builder b;
    auto m = make_model({make_node("Scene Root", -1), make_node("arm", 0)}, 450);
    m.animations[0].tracks[1].keys = b.track({{0.0f, {0, 0, 0}, rot_z(0)}, {450.0f, {45, 0, 0}, rot_z(0)}});
    AnimationPlayer p(m);
    constexpr double kStep = 1.0 / 32.0;  // genau 150 je Tick
    p.play(0);
    p.tick(frame(1, kStep));  // 0 -> 150
    CHECK_EQ(p.time_at({1, 0.5f}), 75.0f);
    CHECK_EQ(p.time_at({1, 0.0f}), 0.0f);
    CHECK_EQ(p.time_at({1, 1.0f}), 150.0f);
    // Anderer Tick (nicht gespeichert): aktueller Wert ohne Überblendung.
    CHECK_EQ(p.time_at({2, 0.5f}), 150.0f);
    // Pose zum Zeichnen mit der überblendeten Zeit: Lage 7,5 bei Zeit 75.
    Pose pose;
    p.pose_at({1, 0.5f}, b.pools, 0, pose);
    REQUIRE(pose.nodes.size() == 2);
    CHECK(is_near(origin(pose.nodes[1]), {7.5f, 0, 0}, 1e-4f));
    p.tick(frame(2, kStep));  // 300
    p.tick(frame(3, kStep));  // 450 -> Umlauf 0
    // Über das Ende vorwärts: zwischen 300 und 450 (= 0), nicht rückwärts über 150.
    CHECK_EQ(p.time_at({3, 0.5f}), 375.0f);
    CHECK_EQ(p.time_at({3, 1.0f}), 0.0f);
    // Neuer Start springt ohne Überblendung.
    p.play(0);
    CHECK_NEAR(p.time_at({3, 0.5f}), 0.0, 1e-3);
}

TEST("game: anim Anhängepunkt per Name") {
    auto m =
        make_model({make_node("Scene Root", -1), make_node("Weapon", 0),  // Art 0: kein Anhängepunkt
                    make_node("weapon", 0, assets::kNodeKindAttach), make_node("Weapon", 0, assets::kNodeKindAttach),
                    make_node("abcdefghijklmnopqrstUVW", 0, assets::kNodeKindAttach)});
    CHECK_EQ(attach_point(m, "WEAPON"), 2);  // erster Treffer mit Art 2, ohne Groß-/Kleinschreibung
    CHECK_EQ(attach_point(m, "missing"), -1);
    CHECK_EQ(attach_point(m, "weapon2"), -1);
    CHECK_EQ(attach_point(m, "ABCDEFGHIJKLMNOPQRSTxyz"), 4);  // nur 0x14 Zeichen zählen (fn_55ba20)
    // Anhängepunkte sind statisch (Art 2 enthält Bit 1): die Pose bleibt auf der Ruhelage.
    Builder b;
    set_rest(m.levels[0].nodes[2], {0, 0, 1}, rot_z(0));
    m.animations[0].tracks[2].keys = b.track({{0.0f, {5, 5, 5}, rot_z(0)}});
    CHECK(is_near(origin(sample_pose(m, {0, 0, 0.0f}, b.pools).nodes[2]), {0, 0, 1}));
}

TEST("game: anim Zeitbasis 4800 in der Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto f = [&](uint32_t va) { return exe.f32(va); };
    CHECK_EQ(f(0x55ca0c), kTicksPerSecond);  // spw_animate_object 0x5422a0
    CHECK_EQ(f(0x5ad03c), 2.0f);             // quat_to_matrix4_53cb90
    CHECK_EQ(f(0x5ad040), 1.0f);
    CHECK_EQ(f(0x5ad054), 1.0f);  // Ziellänge in quat_nlerp_53cde0
    CHECK_EQ(f(0x55c324), 0.0f);
    CHECK_EQ(f(0x55c30c), 1.0f);
}

namespace {

// Zählstand über alle Modelle der Installation; pools und pose sind der Arbeitsstand der Abtastung.
struct AnimCensus {
    int models = 0, with_anims = 0, animations = 0, bad_tree = 0, nan = 0, not_ortho = 0, not_unit = 0, outside = 0;
    int wrong_index = 0;
    double worst = 0.0;
    std::string worst_where;
    const KeyPools* pools = nullptr;
    Pose pose;
};

bool has_pdo_extension(const std::string& name) {
    if (name.size() < 4) return false;
    std::string ext = name.substr(name.size() - 4);
    std::transform(ext.begin(), ext.end(), ext.begin(), [](char c) { return static_cast<char>(std::tolower(c)); });
    return ext == ".pdo";
}

// Vorordnung über die Kinderzahl wie 0x541200: trägt den Elter jedes Knotens in parent ein; false, wenn die
// Kinderzahlen über das Ende laufen oder Knoten übrig bleiben.
bool preorder_parents(const assets::PdoLevel& lv, std::vector<int>& parent) {
    const size_t n = lv.nodes.size();
    size_t next = 0;
    bool ok = true;
    auto walk = [&](auto&& self, size_t idx, int up) -> void {
        parent[idx] = up;
        for (uint32_t c = 0; c < lv.nodes[idx].child_count && ok; ++c) {
            if (++next >= n) {
                ok = false;
                return;
            }
            self(self, next, static_cast<int>(idx));
        }
    };
    walk(walk, 0, -1);
    return ok && next + 1 == n;
}

// Belege für den Kopf von animation.h: Wurzel 0, Elter vor Kind, Vorordnung über die Kinderzahl wie 0x541200,
// Knochen (+0x04) und Spurindex (+0x08) gleich dem Knotenindex.
void census_tree(const assets::PdoLevel& lv, AnimCensus& c) {
    const size_t n = lv.nodes.size();
    if (n == 0 || lv.nodes[0].parent != -1) ++c.bad_tree;
    std::vector<int> parent(n, -2);
    if (!preorder_parents(lv, parent)) ++c.bad_tree;
    for (size_t j = 0; j < n; ++j) {
        if (parent[j] != lv.nodes[j].parent) ++c.bad_tree;
        if (j > 0 && lv.nodes[j].parent >= static_cast<int>(j)) ++c.bad_tree;
        if (lv.nodes[j].bone != j || lv.nodes[j].unknown_08 != j) ++c.wrong_index;
    }
}

bool all_finite(const mat4& x) {
    bool finite = true;
    for (const float v : x.m) finite = finite && std::isfinite(v);
    return finite;
}

// Drehteil nicht orthonormal (normierte Drehungen ergeben orthonormale).
bool not_orthonormal(const mat4& x) {
    const vec3 c0 = transform_dir(x, {1, 0, 0}), c1 = transform_dir(x, {0, 1, 0}), c2 = transform_dir(x, {0, 0, 1});
    return std::fabs(length(c0) - 1) > 2e-3f || std::fabs(length(c1) - 1) > 2e-3f ||
           std::fabs(length(c2) - 1) > 2e-3f || std::fabs(dot(c0, c1)) > 2e-3f || std::fabs(dot(c1, c2)) > 2e-3f ||
           std::fabs(dot(c0, c2)) > 2e-3f;
}

// Eine abgetastete Pose; bound: Rahmen der Lagen, where: Modell und Animation vor der Knotennummer.
void census_pose(const Pose& pose, float bound, const std::string& where, AnimCensus& c) {
    for (size_t j = 0; j < pose.nodes.size(); ++j) {
        const mat4& x = pose.nodes[j];
        if (!all_finite(x)) {
            ++c.nan;
            continue;
        }
        if (not_orthonormal(x)) ++c.not_ortho;
        if (bound > 0.0f) {
            const double ratio = length(origin(x)) / bound;
            if (ratio > c.worst) {
                c.worst = ratio;
                c.worst_where = where + std::to_string(j);
            }
            if (ratio > 16.0) ++c.outside;
        }
    }
}

// Abgetastete Drehungen normiert.
void census_tracks(const assets::PdoAnimation& anim, float t, float scale, AnimCensus& c) {
    for (const assets::PdoTrack& track : anim.tracks) {
        if (track.keys.empty()) continue;
        const NodeTransform s = sample_track(track.keys, *c.pools, {t, scale}, {});
        if (std::fabs(length(s.rot) - 1.0f) > 1e-3f) ++c.not_unit;
    }
}

// Animation a an 17 Zeitpunkten in jedem Abschnitt.
void census_animation(const PdoModel& m, size_t a, const std::string& name, AnimCensus& c) {
    // Rahmen der Lagen: Radius bzw. größte Halbachse.
    const float bound = std::max({m.radius, std::fabs(m.extent.x), std::fabs(m.extent.y), std::fabs(m.extent.z)});
    ++c.animations;
    const float len = static_cast<float>(m.animations[a].length_ticks);
    const std::string where = name + " " + m.animations[a].name + " Knoten ";
    for (size_t level = 0; level < m.levels.size(); ++level) {
        for (int i = 0; i <= 16; ++i) {
            const float t = len * static_cast<float>(i) / 16.0f;
            sample_pose(m, {level, static_cast<int>(a), t}, *c.pools, c.pose);
            census_pose(c.pose, bound, where, c);
            if (level == 0) census_tracks(m.animations[a], t, m.scale, c);
        }
    }
}

void census_file(const files::FileSystem& fs, const std::string& name, AnimCensus& c) {
    if (!has_pdo_extension(name)) return;
    const auto file = fs.read_all("export/pows/" + name);
    REQUIRE(file.has_value());
    auto r = assets::parse_pdo(*file);
    if (!r.ok()) {
        test::fail(__FILE__, __LINE__, name + ": " + r.error());
        return;
    }
    const PdoModel& m = *r;
    ++c.models;
    if (!m.animations.empty()) ++c.with_anims;
    for (const assets::PdoLevel& lv : m.levels) census_tree(lv, c);
    for (size_t a = 0; a < m.animations.size(); ++a) census_animation(m, a, name, c);
}

}  // namespace

TEST("game: anim alle Animationen der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto pools = assets::load_key_pools(fs);
    REQUIRE(pools.ok());

    AnimCensus c;
    c.pools = &*pools;
    for (const std::string& name : fs.list("export/pows")) census_file(fs, name, c);
    std::printf("  game: anim: %d PDO, %d mit Animationen, %d Animationen, größte Lage %.3f x Rahmen (%s)\n", c.models,
                c.with_anims, c.animations, c.worst, c.worst_where.c_str());
    CHECK_EQ(c.models, 322);
    CHECK_EQ(c.with_anims, 322);
    CHECK_EQ(c.animations, 4048);
    CHECK_EQ(c.bad_tree, 0);
    CHECK_EQ(c.wrong_index, 0);
    CHECK_EQ(c.nan, 0);
    CHECK_EQ(c.not_ortho, 0);
    CHECK_EQ(c.not_unit, 0);
    CHECK_EQ(c.outside, 0);
}
