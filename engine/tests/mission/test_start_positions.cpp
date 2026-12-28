// Startplätze des Strike-Teams (mission/start_positions.h, Tabelle mission/start_positions_table.cpp; Paket
// w7-einsatzstart): Tabelle gegen die Leveltabelle, resolve_start, Absetzen nach der Tabelle, Debug "start"; mit
// RESTTA_DATA jeder Beleg gegen die Exe, die Punkte aus den Skriptsequenzen gegen die Installation und alle 25 Level
// mit Karte, Wegnetz und zwölf Einheiten in Formation.
#include "test.h"

#include "exe_image.h"

#include "ai/formation_file.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/math.h"
#include "game/units/unit.h"
#include "game_data/platoon_layout.h"
#include "mission/level_table.h"
#include "mission/start_positions.h"
#include "mission/units.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/world.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

using namespace restta;
using namespace restta::mission;
namespace units = restta::game::units;

namespace {

// Zwölf Einheiten des Strike-Teams bei (0, 0) wie nach misscont_create_units_4f00e0, die erste mit UnitLeader.
units::UnitList strike_team(int n) {
    units::UnitList list;
    for (int i = 0; i < n; ++i) {
        units::Unit u;
        u.type = 122;  // TERRAN_MI_0
        u.kind = units::UnitKind::Soldier;
        u.side = units::Side::Human;
        u.flags = units::UnitStrikeTeam | units::UnitCameraGroup;
        if (i == 0) u.flags |= units::UnitLeader;
        u.platoon_slot = restta::game_data::strike_slot(i);
        u.place({0.0f, 0.0f, 0.0f}, 0.0f);
        list.add(u);
    }
    return list;
}

// Wegnetz aus Knoten ohne Kanten (reicht für find_by_note).
nav::NavMesh small_net() {
    nav::NavFile f;
    const auto node = [&](int32_t id, vec3 p, const char* note) {
        nav::FileNode n;
        n.id = id;
        n.pos = p;
        n.radius = 2.0f;
        n.note = note;
        f.nodes.push_back(n);
    };
    node(0, {50.0f, 60.0f, 3.0f}, "LZ");
    node(1, {70.0f, 80.0f, 4.0f}, "SS1");
    auto net = nav::NavMesh::build(f);
    REQUIRE(net.ok());
    return net.take();
}

// Boden: Karte 0..100 in x und y, Höhe 1 + x / 100.
std::optional<float> flat_ground(float x, float y) {
    if (x < 0.0f || y < 0.0f || x > 100.0f || y > 100.0f) return std::nullopt;
    return 1.0f + x / 100.0f;
}

}  // namespace

TEST("mission: Startplätze 25 Einträge in Reihenfolge der Leveltabelle") {
    const auto starts = start_placements();
    const auto levels = level_table();
    REQUIRE(starts.size() == 25u);
    REQUIRE(levels.size() == starts.size());
    for (size_t i = 0; i < starts.size(); ++i) {
        const StartPlacement& s = starts[i];
        CHECK_EQ(std::string(s.level), std::string(levels[i].name));
        // Jede Art ist gesetzt (Unknown nur mit Begründung; die Tabelle hat keinen).
        CHECK(s.kind != StartKind::Unknown);
        // Knoten oder Punkt: ScriptLanding und NavNode brauchen einen der beiden, Point einen Punkt.
        const bool point = s.point.x != 0.0f || s.point.y != 0.0f;
        if (s.kind == StartKind::Point || s.kind == StartKind::Dropship) CHECK(point && s.node.empty());
        if (s.kind == StartKind::NavNode) CHECK(!s.node.empty());
        if (s.kind == StartKind::ScriptLanding) CHECK(point || !s.node.empty());
        CHECK(!s.formation.empty());
        // Blickrichtung in der Ebene, Länge 1.
        CHECK_NEAR(std::sqrt(s.facing.x * s.facing.x + s.facing.y * s.facing.y), 1.0, 1e-5);
        CHECK_EQ(s.facing.z, 0.0f);
    }
    // Belegt sind alle außer C1M1D und ENDGAME.
    int unproven = 0;
    for (const StartPlacement& s : starts) unproven += s.source == 0 ? 1 : 0;
    CHECK_EQ(unproven, 2);
    CHECK_EQ(find_start_placement("C1M1D")->source, 0u);
    CHECK_EQ(find_start_placement("ENDGAME")->source, 0u);
    // C1M1A landet über das Skript am Knoten SS1 mit Blick (0, 1, 0) (Entscheidung 16 a).
    const StartPlacement* a = find_start_placement("C1M1A");
    REQUIRE(a);
    CHECK(a->kind == StartKind::ScriptLanding);
    CHECK_EQ(std::string(a->node), std::string("SS1"));
    CHECK_EQ(std::string(a->formation), std::string(kLandingFormation));
    CHECK_EQ(a->facing.y, 1.0f);
}

TEST("mission: find_start_placement ohne Groß-/Kleinschreibung") {
    const StartPlacement* a = find_start_placement("c1m2");
    REQUIRE(a);
    CHECK_EQ(std::string(a->level), std::string("C1M2"));
    CHECK(find_start_placement("C1M2") == a);
    CHECK(find_start_placement("EndGame") == &start_placements()[24]);
    CHECK(find_start_placement("C1M8") == nullptr);
    CHECK(find_start_placement("") == nullptr);
}

TEST("mission: resolve_start Knoten, Punkt, Ersatzpunkt, außerhalb") {
    const nav::NavMesh net = small_net();
    const GroundFn ground = flat_ground;
    // Knoten mit z vom Boden.
    StartPlacement s{"T", StartKind::NavNode, "lz", {}, {1.0f, 0.0f, 0.0f}, "launch_v", 0};
    auto r = resolve_start(s, &net, ground);
    REQUIRE(r);
    CHECK_NEAR(r->position.x, 50.0, 1e-6);
    CHECK_NEAR(r->position.y, 60.0, 1e-6);
    CHECK_NEAR(r->position.z, 1.5, 1e-6);
    CHECK_EQ(r->how, std::string("knoten lz"));
    CHECK_EQ(r->formation, std::string("launch_v"));
    CHECK_EQ(r->facing.x, 1.0f);
    // Ohne ground bleibt z des Knotens.
    r = resolve_start(s, &net, GroundFn{});
    REQUIRE(r);
    CHECK_NEAR(r->position.z, 3.0, 1e-6);
    // Knoten fehlt, kein Punkt: leer; mit Punkt: Ersatzpunkt.
    s.node = "XX";
    CHECK(!resolve_start(s, &net, ground));
    s.point = {20.0f, 30.0f, 99.0f};
    r = resolve_start(s, &net, ground);
    REQUIRE(r);
    CHECK_EQ(r->how, std::string("ersatzpunkt"));
    CHECK_NEAR(r->position.z, 1.2, 1e-6);
    // Ohne Wegnetz gilt der Punkt.
    s.node = "LZ";
    r = resolve_start(s, nullptr, ground);
    REQUIRE(r);
    CHECK_NEAR(r->position.x, 20.0, 1e-6);
    // Punkt.
    StartPlacement p{"T", StartKind::Point, "", {10.0f, 10.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, "", 0};
    r = resolve_start(p, &net, ground);
    REQUIRE(r);
    CHECK_EQ(r->how, std::string("punkt"));
    CHECK_NEAR(r->position.z, 1.1, 1e-6);
    // Punkt außerhalb der Karte: ground liefert nichts.
    p.point = {150.0f, 10.0f, 0.0f};
    CHECK(!resolve_start(p, &net, ground));
    // Skriptlandung am Knoten wie ein Knoten.
    const StartPlacement l{"T", StartKind::ScriptLanding, "SS1", {}, {0.0f, 1.0f, 0.0f}, "launch_v", 0};
    r = resolve_start(l, &net, ground);
    REQUIRE(r);
    CHECK_NEAR(r->position.x, 70.0, 1e-6);
    // Unknown liefert nie etwas.
    const StartPlacement u{"T", StartKind::Unknown, "SS1", {10.0f, 10.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, "", 0};
    CHECK(!resolve_start(u, &net, ground));
}

TEST("mission: land_at_start setzt das Strike-Team ab und schreibt die Logzeile") {
    const nav::NavMesh net = small_net();
    const GroundFn ground = flat_ground;
    // Formation mit drei Plätzen hinter dem Führer (Versatz in der Datei relativ zu Platz 0).
    ai::FormationFile ff;
    ai::Formation f;
    f.name = "Launch_V";
    f.count = 3;
    f.count_given = true;
    f.slots.resize(3);
    f.slots[0].offset = {10.0f, 10.0f, 0.0f};
    f.slots[1].offset = {8.0f, 8.0f, 0.0f};
    f.slots[2].offset = {12.0f, 8.0f, 0.0f};
    for (auto& sl : f.slots) sl.orientation = {0.0f, 1.0f, 0.0f};
    ff.formations.push_back(f);
    units::UnitList list = strike_team(3);
    const StartPlacement s{"T", StartKind::NavNode, "LZ", {}, {0.0f, 1.0f, 0.0f}, "launch_v", 0};
    const StartLanding l = land_at_start(list, s, &net, ground, &ff);
    CHECK(l.landed);
    CHECK_EQ(l.units, 3);
    CHECK_EQ(l.formation, std::string("Launch_V"));
    CHECK_EQ(l.how, std::string("knoten LZ"));
    CHECK_EQ(l.log_line,
             std::string("Strike-Team abgesetzt: 3 Einheiten bei (50.0, 60.0, 1.5), Formation Launch_V (Startplatz "
                         "Tabelle)"));
    const units::Unit* lead = list.find(1);
    REQUIRE(lead);
    CHECK_NEAR(lead->position.x, 50.0, 1e-5);
    CHECK_NEAR(lead->yaw, 1.5707963, 1e-5);
    const units::Unit* second = list.find(2);
    REQUIRE(second);
    CHECK_NEAR(second->position.x, 48.0, 1e-5);
    CHECK_NEAR(second->position.y, 58.0, 1e-5);
    CHECK_NEAR(second->position.z, 1.48, 1e-5);
    // Alle auf der Karte, ohne Wegnetz keine im Wegnetz.
    const StrikeTeamCheck c = check_strike_team(list, nullptr, ground);
    CHECK_EQ(c.units, 3);
    CHECK_EQ(c.on_map, 3);
    CHECK_EQ(c.in_nav, 0);
    // Formation fehlt: alle an einem Punkt, die Logzeile nennt sie.
    units::UnitList list2 = strike_team(2);
    const StartLanding l2 = land_at_start(list2, s, &net, ground, nullptr, "Test");
    CHECK_EQ(l2.units, 2);
    CHECK(l2.formation.empty());
    CHECK_EQ(l2.log_line, std::string("Strike-Team abgesetzt: 2 Einheiten bei (50.0, 60.0, 1.5), Formation launch_v "
                                      "fehlt (Test)"));
    CHECK_NEAR(list2.find(2)->position.x, 50.0, 1e-5);
    // Kein Startplatz: nichts bewegt, Logzeile mit Grund.
    units::UnitList list3 = strike_team(1);
    const StartPlacement none{"X", StartKind::Point, "", {500.0f, 500.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, "", 0};
    const StartLanding l3 = land_at_start(list3, none, &net, ground, &ff);
    CHECK(!l3.landed);
    CHECK_EQ(l3.units, 0);
    CHECK_EQ(l3.log_line, std::string("Strike-Team nicht abgesetzt: kein Startplatz für X (punkt)"));
    CHECK_NEAR(list3.find(1)->position.x, 0.0, 1e-6);
}

TEST("mission: Debug-Befehl start") {
    debug::Registry reg;  // vor den angemeldeten Objekten: sie melden sich beim Zerstören ab
    const nav::NavMesh net = small_net();
    units::UnitList list = strike_team(2);
    StartDebug dbg(list, &net, "C1M1A");
    dbg.register_debug(reg);
    const debug::Handler* h = reg.find("start");
    REQUIRE(h);
    debug::Output out;
    CHECK((*h)(debug::Args{}, out).kind() == debug::Outcome::Kind::Done);
    const std::vector<std::string> want = {
        "level: C1M1A",
        "art: skriptlandung",
        "knoten: SS1",
        "punkt: -",
        "formation: launch_v",
        "quelle: 0x4e725a",
        "lage: -",
        "blick: 0.00,1.00,0.00",
        "abgesetzt: -",
        "strike-team: 2 Einheiten, im wegnetz 0",
    };
    CHECK_EQ(out.lines().size(), want.size());
    for (size_t i = 0; i < want.size() && i < out.lines().size(); ++i) CHECK_EQ(out.lines()[i], want[i]);

    // Nach dem Absetzen.
    const GroundFn ground = flat_ground;
    const StartLanding l = land_at_start(list, *find_start_placement("C1M1A"), &net, ground, nullptr);
    REQUIRE(l.landed);
    dbg.set_landing(l, "tabelle");
    out.clear();
    dbg.cmd_start(debug::Args{}, out);
    bool lage = false, abgesetzt = false;
    for (const std::string& line : out.lines()) {
        lage = lage || line == "lage: 70.00,80.00,1.70";
        abgesetzt = abgesetzt || line == "abgesetzt: tabelle";
    }
    CHECK(lage);
    CHECK(abgesetzt);
    CHECK_EQ(out.lines().back(), std::string("strike-team: 2 Einheiten, im wegnetz 0"));

    // Level ohne Zeile.
    const StartDebug none(list, nullptr, "XYZ");
    out.clear();
    none.cmd_start(debug::Args{}, out);
    CHECK_EQ(out.lines()[1], std::string("art: -"));
}

namespace {

// Push (68 imm32) an va.
bool pushes(const test::ExeImage& exe, uint32_t va, uint32_t imm) {
    const auto b = exe.bytes(va, 5);
    return b.size() == 5 && b[0] == 0x68 && exe.u32(va + 1) == imm;
}

// Bytes an va wie erwartet.
void check_bytes(const test::ExeImage& exe, uint32_t va, std::span<const uint8_t> want) {
    const auto got = exe.bytes(va, want.size());
    REQUIRE(got.size() == want.size());
    for (size_t i = 0; i < want.size(); ++i) CHECK_EQ(int(got[i]), int(want[i]));
}

// Jede Quelle ist ein Push (68 imm32) einer Zeichenkette: Formation, Knoten oder Pfad einer Skriptsequenz des
// Levels.
void check_start_sources(const test::ExeImage& exe) {
    for (const StartPlacement& s : start_placements()) {
        if (!s.source) continue;
        const std::string name(s.level);
        const auto op = exe.bytes(s.source, 5);
        REQUIRE(op.size() == 5u);
        CHECK_EQ(name + " push " + std::to_string(op[0]), name + " push 104");
        const std::string text = exe.cstring(exe.u32(s.source + 1));
        const bool formation = files::iequals(text, s.formation);
        const bool node = !s.node.empty() && files::iequals(text, s.node);
        const bool sse = debug::contains_nocase(text, "export/sse/" + name + "/") && text.size() > 4 &&
                         files::iequals(std::string_view(text).substr(text.size() - 4), ".sse");
        if (!(formation || node || sse)) CHECK_EQ(name + ": " + text, name + ": Formation, Knoten oder Sequenz");
        // Skriptlandungen pushen "launch_v" (0x57513c).
        if (s.kind == StartKind::ScriptLanding) CHECK_EQ(exe.u32(s.source + 1), 0x57513cu);
    }
}

}  // namespace

// ---- Mit Spieldaten ------------------------------------------------------------------------------------------

TEST("mission: Belege der Startplätze in der Exe (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    check_start_sources(exe);
    CHECK_EQ(exe.cstring(0x57513c), std::string("launch_v"));
    // Knoten der Nachricht 0x915 bzw. aus Create: SS1 (C1M1A), LZ (C1M1B, C1M7, C1M1C).
    CHECK(pushes(exe, 0x4e7ac0, 0x5690b8));
    CHECK_EQ(exe.cstring(0x5690b8), std::string("SS1"));
    CHECK(pushes(exe, 0x4e8e56, 0x5753e0));
    CHECK(pushes(exe, 0x4d1393, 0x5753e0));
    CHECK(pushes(exe, 0x4e9c6a, 0x5753e0));
    CHECK_EQ(exe.cstring(0x5753e0), std::string("LZ"));
    // C1M1A L_4e724c: nach dem Push von "launch_v" schreibt mov [esp+0x24], 1.0 das y der Blickrichtung (0, 1, 0).
    const uint8_t want_mov[8] = {0xc7, 0x44, 0x24, 0x24, 0x00, 0x00, 0x80, 0x3f};
    check_bytes(exe, 0x4e725a + 5, want_mov);
    // C1M1B c1m1b_launch_v_start_4e9760: sub esp,0xc; push esi; lea eax,[esp+4] (Vektor am Anfang der Lokalen); push
    // edi; drei Pushes; dann mov [esp+0x14], 1.0 (x), mov [esp+0x18], 0 (y), mov [esp+0x1c], 0 (z): Blick (1, 0, 0).
    const uint8_t want_head[13] = {0x83, 0xec, 0x0c, 0x56, 0x8b, 0x74, 0x24, 0x18, 0x8d, 0x44, 0x24, 0x04, 0x57};
    check_bytes(exe, 0x4e9760, want_head);
    const uint8_t want_b[24] = {0xc7, 0x44, 0x24, 0x14, 0x00, 0x00, 0x80, 0x3f, 0xc7, 0x44, 0x24, 0x18,
                                0x00, 0x00, 0x00, 0x00, 0xc7, 0x44, 0x24, 0x1c, 0x00, 0x00, 0x00, 0x00};
    check_bytes(exe, 0x4e9775 + 5, want_b);
    CHECK_EQ(find_start_placement("C1M1B")->facing.x, 1.0f);
    // C3M5: Lage und Richtung der Nachricht 0x915 aus c3m5_begin_mission_4e1220 (Pushes 0x4e122f, 0x4e1234).
    CHECK(pushes(exe, 0x4e1234, 0x5792f0));
    CHECK(pushes(exe, 0x4e122f, 0x579300));
    const StartPlacement* c3m5 = find_start_placement("C3M5");
    REQUIRE(c3m5);
    CHECK_EQ(exe.f32(0x5792f0), c3m5->point.x);
    CHECK_EQ(exe.f32(0x5792f4), c3m5->point.y);
    CHECK_EQ(exe.f32(0x5792f8), c3m5->point.z);
    CHECK_EQ(exe.f32(0x579300), c3m5->facing.x);
    CHECK_EQ(exe.f32(0x579304), c3m5->facing.y);
    CHECK_EQ(exe.f32(0x579308), c3m5->facing.z);
    // SSDropShipLeave (Klasse 0xf4, "SSDropShipLeave" 0x589f08): Push 0xf4 in den Skripten (Kopf der Tabelle).
    const uint32_t leave[] = {0x4ea383, 0x4b2ad9, 0x4b61f8, 0x4b7b79, 0x4e2db5, 0x4cd552, 0x4c3e50, 0x4bc72b, 0x4c5e45,
                              0x4c5f1d, 0x4bf11b, 0x4b8d3c, 0x4c1d4a, 0x4d69dc, 0x4d85fd, 0x4dd80d, 0x4dd87b, 0x4e4afd};
    for (const uint32_t va : leave) CHECK(pushes(exe, va, 0xf4));
    CHECK_EQ(exe.cstring(0x589f08), std::string("SSDropShipLeave"));
    // Die übrigen Pushes von "launch_v" (Kopf der Tabelle).
    for (const uint32_t va : {0x4e4828u, 0x50fc31u}) CHECK(pushes(exe, va, 0x57513c));
}

namespace {

// Kleiner Leser der Skriptsequenzen (export/sse/*.sse, INI-artig) nur für die Prüfung der Tabellenpunkte:
// [C<n>] mit Name=, P<k>=Zeit plus sechs Tangentenwerte plus x y z (cm), N<k>=Zeit und N<k>C<j>=Befehl.
struct SseKey {
    double t = 0, x = 0, y = 0, z = 0;
};
struct SseComponent {
    std::string name;
    std::vector<SseKey> keys;
    std::vector<std::pair<double, std::string>> commands;  // Zeit, Text
};

// Eine Zeile ab pos ohne \r und Leerzeichen am Ende; pos rückt hinter das Zeilenende.
std::string next_line(std::string_view text, size_t& pos) {
    size_t end = text.find('\n', pos);
    if (end == std::string_view::npos) end = text.size();
    std::string line(text.substr(pos, end - pos));
    pos = end + 1;
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    return line;
}

bool numbered(const std::string& line, char kind) {
    return line.size() > 1 && line[0] == kind && line[1] >= '0' && line[1] <= '9';
}

// P<k>=Zeit plus sechs Tangentenwerte plus x y z (cm).
void read_key(SseComponent& c, const std::string& line) {
    const char* p = line.c_str() + line.find('=') + 1;
    double v[10];
    char* e = nullptr;
    int n = 0;
    for (; n < 10; ++n) {
        v[n] = std::strtod(p, &e);
        if (e == p) break;
        p = e;
    }
    if (n == 10) c.keys.push_back({v[0], v[7] / 100.0, v[8] / 100.0, v[9] / 100.0});
}

// N<k>=Zeit bzw. N<k>C<j>=Befehl zur Zeit von N<k>.
void read_command(SseComponent& c, std::vector<std::pair<int, double>>& times, const std::string& line) {
    const size_t eq = line.find('=');
    const size_t cpos = line.find('C');
    const int k = std::atoi(line.c_str() + 1);
    if (cpos != std::string::npos && cpos < eq) {
        double t = 0;
        for (const auto& [kk, tt] : times)
            if (kk == k) t = tt;
        c.commands.emplace_back(t, line.substr(eq + 1));
    } else {
        times.emplace_back(k, std::strtod(line.c_str() + eq + 1, nullptr));
    }
}

std::vector<SseComponent> read_sse(std::string_view text) {
    std::vector<SseComponent> out;
    std::vector<std::pair<int, double>> times;  // N<k>=Zeit der aktuellen Komponente
    bool inside = false;                        // in einem Abschnitt [C<n>] ([Definition] beendet ihn)
    size_t pos = 0;
    while (pos < text.size()) {
        const std::string line = next_line(text, pos);
        if (!line.empty() && line[0] == '[') {
            inside = line.size() > 2 && line[1] == 'C';
            if (inside) out.emplace_back();
            times.clear();
            continue;
        }
        if (!inside) continue;
        SseComponent& c = out.back();
        if (line.rfind("Name=", 0) == 0) {
            c.name = line.substr(5);
        } else if (numbered(line, 'P')) {
            read_key(c, line);
        } else if (numbered(line, 'N')) {
            read_command(c, times, line);
        }
    }
    return out;
}

// Lage zur Zeit t, linear zwischen den Schlüsseln (so ist die Tabelle gerechnet).
SseKey at_time(const std::vector<SseKey>& keys, double t) {
    SseKey a = keys.front();
    for (const SseKey& k : keys)
        if (k.t <= t) a = k;
    for (const SseKey& b : keys) {
        if (b.t > t) {
            const double u = (t - a.t) / (b.t - a.t);
            return {t, a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u};
        }
    }
    return a;
}

// Komponente und Stelle je Level; "DoorOpen" = Zeit des ersten Befehls mit DoorOpen, "P0" = erster Schlüssel,
// "Ende" = letzter Schlüssel.
struct Want {
    const char* level;
    const char* component;
    const char* where;
};
constexpr Want kWants[] = {
    {"C1M2", "Dropship01", "DoorOpen"},
    {"C1M3", "Trooper01", "P0"},
    {"C1M4", "Dropship01", "DoorOpen"},
    {"C1M5", "Dropship01", "DoorOpen"},
    {"C1M6", "Dropship01", "DoorOpen"},
    {"C2M1", "Dropship01", "DoorOpen"},
    {"C2M2", "Dropship01", "DoorOpen"},
    {"C2M3", "Dropship01", "DoorOpen"},
    {"C2M4", "Dropship01", "DoorOpen"},
    {"C2M5", "Dropship01", "DoorOpen"},
    {"C2M6", "Dropship01", "DoorOpen"},
    {"C2M7", "DS10 Point", "DoorOpen"},
    {"C3M1", "Point01", "Ende"},
    {"C3M2", "Dropship01", "DoorOpen"},
    {"C3M3", "Dropship01", "DoorOpen"},
    {"C3M4", "Dropship01", "DoorOpen"},
    {"C3M6", "Dropship-Cargo01", "DoorOpen"},
};

std::string_view as_text(const std::vector<uint8_t>& bytes) {
    return {reinterpret_cast<const char*>(bytes.data()), bytes.size()};
}

// Die letzte Komponente mit diesem Namen; nullptr ohne.
const SseComponent* find_component(const std::vector<SseComponent>& comps, std::string_view name) {
    const SseComponent* c = nullptr;
    for (const SseComponent& x : comps)
        if (x.name == name) c = &x;
    return c;
}

// Stelle w.where der Komponente; DoorOpen ohne Befehl: CHECK schlägt fehl, erster Schlüssel.
SseKey key_of(const SseComponent& c, std::string_view where) {
    SseKey k = c.keys.front();
    if (where == "Ende") k = c.keys.back();
    if (where == "DoorOpen") {
        bool found = false;
        for (const auto& [t, cmd] : c.commands) {
            if (cmd.find("DoorOpen") == std::string::npos) continue;
            k = at_time(c.keys, t);
            found = true;
            break;
        }
        CHECK(found);
    }
    return k;
}

// Punkt des Startplatzes von w.level gegen die Sequenz; false, wenn Datei oder Komponente fehlt.
bool check_want(const files::FileSystem& fs, const test::ExeImage& exe, const Want& w) {
    const StartPlacement* s = find_start_placement(w.level);
    REQUIRE(s);
    const std::string path = exe.cstring(exe.u32(s->source + 1));
    auto bytes = fs.read_all(path);
    if (!bytes) {
        CHECK_EQ(std::string(w.level) + ": " + path + " fehlt", std::string());
        return false;
    }
    const std::vector<SseComponent> comps = read_sse(as_text(*bytes));
    const SseComponent* c = find_component(comps, w.component);
    if (!c || c->keys.empty()) {
        CHECK_EQ(std::string(w.level) + ": " + w.component + " fehlt", std::string());
        return false;
    }
    const SseKey k = key_of(*c, w.where);
    CHECK_NEAR(k.x, s->point.x, 0.01);
    CHECK_NEAR(k.y, s->point.y, 0.01);
    CHECK_NEAR(k.z, s->point.z, 0.01);
    return true;
}

// C3M7: "CAM TARG" P0 aus C3m7_Intro.SSE.
void check_c3m7_intro(const files::FileSystem& fs, const test::ExeImage& exe) {
    const StartPlacement* c3m7 = find_start_placement("C3M7");
    auto intro = fs.read_all(exe.cstring(exe.u32(0x4e5741 + 1)));
    REQUIRE(intro);
    for (const SseComponent& x : read_sse(as_text(*intro))) {
        if (x.name != "CAM TARG") continue;
        REQUIRE(!x.keys.empty());
        CHECK_NEAR(x.keys.front().x, c3m7->point.x, 0.01);
        CHECK_NEAR(x.keys.front().y, c3m7->point.y, 0.01);
        CHECK_NEAR(x.keys.front().z, c3m7->point.z, 0.01);
    }
}

// Abnahmelauf Welle 6: Landung am Knoten SS1 (201.8, 280.0, 9.6); die Logzeile der Brücke nennt die Lage des Knotens,
// die Einheit steht 2 m tiefer auf dem Hallenboden (Höhenfeld 7,578, test_units.cpp).
void check_c1m1a_start(const ResolvedStart& r, const nav::NavMesh& net, int plain_in_nav) {
    CHECK_NEAR(r.position.x, 201.8, 0.05);
    CHECK_NEAR(r.position.y, 280.0, 0.05);
    CHECK_NEAR(r.position.z, net.node(net.find_by_note("SS1")).pos.z - 2.0f, 1e-3);
    CHECK_NEAR(net.node(net.find_by_note("SS1")).pos.z, 9.6, 0.05);
    CHECK_EQ(r.how, std::string("knoten SS1"));
    CHECK_EQ(plain_in_nav, 12);
}

}  // namespace

TEST("mission: Punkte der Startplätze aus den Skriptsequenzen (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const files::FileSystem fs(dir);
    int checked = 0;
    for (const Want& w : kWants)
        if (check_want(fs, exe, w)) ++checked;
    CHECK_EQ(checked, 17);
    check_c3m7_intro(fs, exe);
}

TEST("mission: Startplatz aller 25 Einsätze im Wegnetz und auf der Karte (Daten)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto ff = ai::load_formation_file(fs);
    REQUIRE(ff.ok());
    int levels = 0;
    for (const LevelEntry& level : level_table()) {
        const std::string name(level.name);
        const StartPlacement* s = find_start_placement(level.name);
        REQUIRE(s);
        world::World w;
        const Status st = w.load(fs, level.name, [](std::string_view) { return render::TextureId{0}; });
        REQUIRE(st.ok());
        auto nf = nav::load_nav_file(fs, level.name);
        REQUIRE(nf.ok());
        auto net = nav::NavMesh::build(*nf);
        REQUIRE(net.ok());
        const GroundFn ground = [&w](float x, float y) { return w.ground_height(x, y); };
        const std::optional<ResolvedStart> r = resolve_start(*s, &*net, ground);
        if (!r) {
            CHECK_EQ(name + ": kein Startplatz", name + ": Startplatz");
            continue;
        }
        CHECK(w.ground_height(r->position.x, r->position.y).has_value());
        // ENDGAME: Das Wegnetz hat sieben Knoten der Typen 9 und 0xe und keinen Ring, also keine Region (Messung
        // 3.12.); dort gilt nur "auf der Karte".
        const bool has_regions = !net->regions().empty();
        CHECK_EQ(name + " Regionen " + std::to_string(has_regions),
                 name + (name == "ENDGAME" ? " Regionen 0" : " Regionen 1"));
        if (has_regions)
            CHECK_EQ(name + " Start im Wegnetz " + std::to_string(net->region_at(r->position).has_value()),
                     name + " Start im Wegnetz 1");
        // Zwölf Einheiten mit der Formation der Tabelle, Plätze gegen das Wegnetz geprüft.
        const ai::Formation* f = find_formation(*ff, r->formation);
        REQUIRE(f);
        units::UnitList list = strike_team(12);
        CHECK_EQ(land_strike_team(list, r->position, r->facing, f, ground, &*net), 12);
        const StrikeTeamCheck c = check_strike_team(list, &*net, ground);
        CHECK_EQ(c.units, 12);
        if (has_regions) CHECK_EQ(name + " im Wegnetz " + std::to_string(c.in_nav), name + " im Wegnetz 12");
        CHECK_EQ(name + " auf der Karte " + std::to_string(c.on_map), name + " auf der Karte 12");
        // Ohne Prüfung gegen das Netz (erste Fassung von land_strike_team) zum Vergleich.
        units::UnitList plain = strike_team(12);
        land_strike_team(plain, r->position, r->facing, f, ground);
        const StrikeTeamCheck cp = check_strike_team(plain, &*net, ground);
        std::printf("             %-8s %-14s (%7.1f, %7.1f, %6.1f) im Wegnetz %2d/12 (ohne Prüfung %2d)\n",
                    name.c_str(), r->how.c_str(), static_cast<double>(r->position.x),
                    static_cast<double>(r->position.y), static_cast<double>(r->position.z), c.in_nav, cp.in_nav);
        if (name == "C1M1A") check_c1m1a_start(*r, *net, cp.in_nav);
        ++levels;
    }
    CHECK_EQ(levels, 25);
}
