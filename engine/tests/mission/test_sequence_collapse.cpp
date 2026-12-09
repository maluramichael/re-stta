// Tanker und Wandeinsturz in C1M7 SS5, Trümmer, CameraLock mit Winkeln und CameraTrack (Paket w10-sequenzen):
// Ablauf mit Attrappen, Zahlen der Klassentabelle gegen die Exe und die Installation, Kartenobjekte der Felswand.
#include "exe_image.h"
#include "test.h"

#include "assets/pdo.h"
#include "core/files.h"
#include "core/random.h"
#include "game/events.h"
#include "game/units/attr_table.h"
#include "game/units/unit.h"
#include "game/units/unit_anim_table.h"
#include "mission/sequence_class_table.h"
#include "mission/sequence_player.h"
#include "world/sse_file.h"
#include "world/world.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace restta::mission;
namespace units = restta::game::units;
using game::EventKind;
using game::GameEvent;

namespace {

constexpr double kTick = 1.0 / 30.0;

std::string def(int length, int components) {
    return "[Definition]\nName=\"t\"\nLength=" + std::to_string(length) +
           "\nNumComponents=" + std::to_string(components) + "\n";
}

struct Bench {
    units::UnitList units;
    game::EventQueue q;
    uint64_t cursor = 0;
    uint64_t tick = 0;
    std::vector<GameEvent> got;
    std::vector<std::optional<CameraLook>> cameras;
    std::vector<SpawnRequest> spawned;
    std::vector<units::UnitId> spawned_ids;
    std::vector<units::UnitId> removed;
    std::vector<std::pair<int, std::optional<vec3>>> effects;
    std::vector<std::pair<units::UnitId, MapStructureState>> structures;
    std::map<std::string, std::string> texts;
    MsvcRand rng{7};
    std::unique_ptr<SequencePlayer> player;

    explicit Bench(bool with_collapse = true) {
        q.begin_tick(++tick);
        SequencePlayer::Hooks h;
        h.spawn = [this](const SpawnRequest& r) {
            spawned.push_back(r);
            units::Unit u;
            u.type = r.type;
            u.kind = r.type == units::kNoType ? units::UnitKind::Object : units::UnitKind::Bug;
            u.side = r.side;
            u.flags = r.flags;
            u.model = r.model;
            u.radius = 0.5f;
            const units::UnitId id = units.add(u);
            units.find(id)->place(r.position, r.yaw);
            spawned_ids.push_back(id);
            return id;
        };
        h.remove = [this](units::UnitId id) {
            removed.push_back(id);
            return units.remove(id);
        };
        h.camera = [this](std::optional<CameraLook> l) { cameras.push_back(l); };
        h.play_effect = [this](int e, std::optional<vec3> p) { effects.emplace_back(e, p); };
        h.light = [](units::UnitId) { return std::optional<vec3>(vec3{118.0f, 120.0f, 76.0f}); };
        if (with_collapse) {
            h.floor = [](vec3) { return std::optional<float>(8.5f); };
            h.map_structure = [this](units::UnitId id, MapStructureState s) {
                structures.emplace_back(id, s);
                return std::optional<vec3>(vec3{532.0f, 401.0f, 0.0f});
            };
            h.rng = &rng;
        }
        player = std::make_unique<SequencePlayer>(
            units, q,
            [this](std::string_view path) -> Result<world::SseFile> {
                const auto it = texts.find(std::string(path));
                if (it == texts.end()) return Error{"fehlt: " + std::string(path)};
                return world::parse_sse(it->second);
            },
            std::move(h));
    }
    void step() {
        player->tick(kTick);
        q.read(cursor, [&](const GameEvent& e) { got.push_back(e); });
        q.begin_tick(++tick);
    }
    void steps(int n) {
        for (int i = 0; i < n; ++i) step();
    }
    int count(EventKind k) const {
        return static_cast<int>(std::count_if(got.begin(), got.end(), [k](const GameEvent& e) { return e.kind == k; }));
    }
    std::vector<std::string> sequences() const { return player->debug_lines(); }
};

// Wie c1m7_ss5.sse, nur kürzer: Klasse bei 0, CollapseWall bei 320, Ende bei 960.
std::string ss5_text() {
    return def(960, 1) +
           "[C0]\nName=Scene Root\nNCK=2\nN0=0\nN0C0=7 \"ssc1m7ss5\" \"T\" \" \"\nN1=320\n"
           "N1C0=8 \"T\" \"CollapseWall\" \" \"\n";
}

bool has_line(const std::vector<std::string>& lines, std::string_view part) {
    return std::any_of(lines.begin(), lines.end(),
                       [part](const std::string& l) { return l.find(part) != std::string::npos; });
}

}  // namespace

TEST("mission: Sequenz C1M7 SS5: Tanker, Einsturz der Wand, Trümmer und Marschbefehl") {
    Bench b;
    b.texts["ss5.sse"] = ss5_text();
    units::Unit wall;
    wall.type = 69;
    wall.kind = units::UnitKind::Structure;
    const units::UnitId rockwall = b.units.add(wall);
    (void)start_sequence(b.q, 5, "ss5.sse", 0, rockwall);
    b.step();
    // Nachricht 1: Tanker an 0x5891f0 mit Blick 0x589210, Ton 0xa9.
    REQUIRE(b.spawned.size() == 1u);
    CHECK_EQ(b.spawned[0].type, units::TypeId{0x19});
    CHECK(b.spawned[0].side == units::Side::Computer);
    const units::UnitId tanker = b.spawned_ids[0];
    CHECK_NEAR(b.units.find(tanker)->position.x, 610.5, 1e-4);
    CHECK_NEAR(b.units.find(tanker)->position.z, 4.5, 1e-4);
    CHECK_NEAR(b.units.find(tanker)->yaw, std::atan2(0.5426, -0.8385), 1e-4);
    REQUIRE(b.effects.size() == 1u);
    CHECK_EQ(b.effects[0].first, 0xa9);
    CHECK(b.structures.empty());
    CHECK(has_line(b.sequences(), "gesetzt " + std::to_string(tanker) + ": art=bug licht=boden farbe=118,120,76"));
    // CollapseWall: Kartenobjekt aus, Einsturzmodell mit Animation einmal, 15 Felsen.
    b.steps(2);
    REQUIRE(b.structures.size() == 1u);
    CHECK_EQ(b.structures[0].first, rockwall);
    CHECK(b.structures[0].second == MapStructureState::Collapsing);
    REQUIRE(b.spawned.size() == 17u);
    CHECK_EQ(b.spawned[1].model, std::string("Export/Pows/collapsing_wall.pow"));
    const units::UnitId model = b.spawned_ids[1];
    CHECK(b.units.find(model)->anim == units::UnitAnim::Special);
    CHECK_NEAR(b.units.find(model)->position.x, 532.0, 1e-4);
    CHECK_NEAR(b.units.find(model)->yaw, -1.5707963, 1e-4);  // ohne Drehung
    CHECK(has_line(b.sequences(), "einsturz: struktur=" + std::to_string(rockwall)));
    for (size_t i = 2; i < b.spawned.size(); ++i) {
        CHECK(b.spawned[i].model.starts_with("Export/Pows/rock0"));
        const units::Unit* r = b.units.find(b.spawned_ids[i]);
        CHECK(r->has(units::UnitNoSelect) && r->has(units::UnitInvulnerable));
        CHECK_EQ(r->radius, 0.0f);
        CHECK_NEAR(r->position.x, 593.0, 1e-4);
        CHECK_NEAR(r->position.z, 8.5 + 1.8, 1e-4);
    }
    // Ende der Sequenz: Marschbefehl 0x266 an den Tanker, er und die Felsen bleiben.
    b.steps(4);
    CHECK_EQ(b.count(EventKind::SequenceEnded), 1);
    const units::Unit* t = b.units.find(tanker);
    REQUIRE(t != nullptr);
    CHECK(t->order.kind == units::OrderKind::Move);
    CHECK_NEAR(t->order.point.x, 539.9, 1e-3);
    CHECK_NEAR(t->order.point.y, 538.1, 1e-3);
    CHECK(b.count(EventKind::OrderIssued) == 1);
    // Die Felsen sind geflogen (Tempo 7000 · (2/3 .. 1) / 400 = 11,7 bis 17,5 m/s) und noch unterwegs.
    CHECK(b.units.find(b.spawned_ids[2])->position.x != 593.0f);
    // 8800 / 4800 s = 55 Ticks nach CollapseWall: zerstörtes Kartenobjekt, Modell weg.
    b.steps(48);
    CHECK_EQ(b.structures.size(), size_t{1});
    b.steps(3);
    REQUIRE(b.structures.size() == 2u);
    CHECK(b.structures[1].second == MapStructureState::Destroyed);
    CHECK(b.units.find(model) == nullptr);
    // Alle Felsen liegen am Boden und bleiben dort.
    b.steps(600);
    CHECK(!has_line(b.sequences(), "trümmer_fliegen"));
    for (size_t i = 2; i < b.spawned.size(); ++i) {
        const units::Unit* r = b.units.find(b.spawned_ids[i]);
        REQUIRE(r != nullptr);
        CHECK_NEAR(r->position.z, 8.5, 1e-4);
        const vec3 d = r->position - vec3{593.0f, 473.0f, 8.5f};
        CHECK(length(d) < 60.0f);
    }
}

TEST("mission: Sequenz Einsturz ohne Einhänger und Abbau mitten darin") {
    Bench n(false);
    n.texts["ss5.sse"] = ss5_text();
    (void)start_sequence(n.q, 5, "ss5.sse");
    n.steps(70);
    CHECK_EQ(n.spawned.size(), size_t{1});  // nur der Tanker
    CHECK(n.structures.empty());
    CHECK_EQ(n.count(EventKind::SequenceEnded), 1);
    Bench d;
    d.texts["ss5.sse"] = ss5_text();
    (void)start_sequence(d.q, 5, "ss5.sse");
    d.steps(5);
    const size_t calls = d.structures.size(), units_before = d.units.size();
    d.player.reset();  // kein Einhänger beim Abbau
    CHECK_EQ(d.structures.size(), calls);
    CHECK(d.removed.empty());
    CHECK_EQ(d.units.size(), units_before);
}

TEST("mission: Sequenz CameraLock mit Winkeln und CameraTrack (Kapitel 2 und 3)") {
    // Wie die dropship-Folgen von C2/C3: CameraLock ohne Eintrag "Camera" setzt nur Versatz und Winkel, CameraTrack
    // "CAM" schaltet das Folgen ein und den Eintrag CAM ab.
    Bench b;
    b.texts["d.sse"] =
        def(4800, 3) +
        "[C0]\nName=Scene Root\n"
        "[C1]\nName=Dropship01\nNPK=2\nP0=0 0 0 0 0 0 0 1000 2000 300\nP1=4800 0 0 0 0 0 0 1000 2000 300\nNCK=2\n"
        "N0=0\nN0C0=7 \"SSDS10Ship\" \"S\" \" \"\nN0C1=8 \"S\" \"CreateDObject\" \"DS10\"\n"
        "N1=1600\nN1C0=8 \"S\" \"CameraLock\" \"10 0 0 90 0 0\"\nN1C1=8 \"S\" \"CameraTrack\" \"CAM\"\n"
        "[C2]\nName=CAM\nNPK=1\nP0=0 0 0 0 0 0 0 5000 5000 900\nNCK=1\nN0=0\nN0C0=1 1\n";
    (void)start_sequence(b.q, 1, "d.sse", game::kSequenceCamera);
    b.steps(5);
    REQUIRE(!b.cameras.empty());
    CHECK_NEAR(b.cameras.back()->eye.x, 50.0, 1e-4);  // noch der Eintrag CAM
    b.steps(10);
    const CameraLook look = *b.cameras.back();
    CHECK_NEAR(look.eye.x, 20.0, 1e-4);  // Modell (10, 20, 3) + Versatz (10, 0, 0)
    CHECK_NEAR(look.eye.y, 20.0, 1e-4);
    // Blick zum Modell (-x), um 90 Grad weitergedreht: -y.
    CHECK_NEAR(look.target.x, 20.0, 1e-3);
    CHECK_NEAR(look.target.y, 10.0, 1e-3);
    CHECK_NEAR(look.target.z, 3.0, 1e-3);
    // Nach dem Umschalten kommt je Tick genau eine Pose (der Eintrag führt nicht mehr).
    const size_t before = b.cameras.size();
    b.step();
    CHECK_EQ(b.cameras.size(), before + 1);
}

TEST("mission: Sequenz Zahlen von SS5 gleich der Exe und der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const SequenceClassEntry* c = find_sequence_class("ssc1m7ss5");
    REQUIRE(c != nullptr);
    const auto same = [&exe](vec3 v, uint32_t at) {
        CHECK_NEAR(v.x, exe.f32(at), 1e-3);
        CHECK_NEAR(v.y, exe.f32(at + 4), 1e-3);
        CHECK_NEAR(v.z, exe.f32(at + 8), 1e-3);
    };
    for (const auto steps : {c->init, c->end})
        for (const SequenceStep& s : steps) {
            if (s.position_address) same(s.position, s.position_address);
            if (s.facing_address) same(s.facing, s.facing_address);
        }
    const SequenceCollapseData* w = find_sequence_command(*c, "CollapseWall")->collapse;
    REQUIRE(w != nullptr);
    same(w->debris_point, w->debris_address);
    CHECK_NEAR(w->debris_lift, exe.f32(0x55c494), 1e-4);
    // Aufruf spawn_random_debris_4722c0(Punkt, 15, 0x33, 7000.0) im Code der Klasse: push imm32 der Kraft und des
    // Punkts, push imm8 von Typ und Anzahl.
    const auto code = exe.bytes(c->code, c->code_size);
    REQUIRE(code.size() == c->code_size);
    const auto find = [&code](std::initializer_list<uint8_t> bytes) {
        return std::search(code.begin(), code.end(), bytes.begin(), bytes.end()) != code.end();
    };
    CHECK(find({0x68, 0x00, 0xc0, 0xda, 0x45}));  // 7000.0f
    CHECK_EQ(w->debris_force, 7000.0f);
    CHECK(find({0x6a, static_cast<uint8_t>(w->debris_type)}));
    CHECK(find({0x6a, static_cast<uint8_t>(w->debris_count)}));
    CHECK(find({0x68, 0xa9, 0x00, 0x00, 0x00}));  // Ton
    CHECK_EQ(exe.cstring(exe.u32(0x58d840 + 4 * static_cast<uint32_t>(w->structure_type))), std::string(w->model));
    // Masse des Felsens aus der Attributtabelle, Länge der Animation "collapse" aus dem Modell.
    const files::FileSystem fs(dir);
    const auto attr = units::load_db_attr(fs);
    REQUIRE(attr.ok());
    const units::AttrRecord* rock = attr->find(static_cast<units::TypeId>(w->debris_type));
    REQUIRE(rock != nullptr);
    CHECK_EQ(rock->stats.mass, w->debris_mass);
    const auto bytes = fs.read_all("export/pows/collapsing_wall.pdo");
    REQUIRE(bytes.has_value());
    const auto model = assets::parse_pdo(*bytes);
    REQUIRE(model.ok());
    REQUIRE(model->animations.size() == 1u);
    CHECK_EQ(model->animations[0].name, std::string("collapse"));
    CHECK_NEAR(static_cast<float>(model->animations[0].length_ticks) / 4800.0f, w->model_seconds, 1e-4);
}

TEST("mission: Sequenz Kartenobjekte der Felswand von C1M7 heil, im Einsturz, zerstört") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    world::World w;
    REQUIRE(w.load(fs, "c1m7", [](std::string_view) { return render::TextureId{}; }).ok());
    std::optional<uint32_t> intact, broken;
    for (size_t i = 0; i < w.map().instances.size(); ++i) {
        const std::string& cls = w.map().instances[i].class_name;
        if (files::iequals(cls, "FORT WALL")) intact = static_cast<uint32_t>(i);
        if (files::iequals(cls, "Fort Wall Broken")) broken = static_cast<uint32_t>(i);
        CHECK(!files::iequals(cls, "FORT WALL DESTROYED"));
    }
    REQUIRE(intact && broken);
    units::Unit u;
    u.type = 69;
    u.position = {50.0f, 50.0f, 50.0f};  // wie c1m7_create_in_game_units_4d0bc0
    const auto hidden = [&w](uint32_t i) { return (w.instance_flags(i) & world::kInstanceHidden) != 0; };
    // ORIGINAL: Die Tabelle der zerstörten Fassung nennt "FORT WALL DESTROYED" (0x58d4e8), die Karte hat
    // "Fort Wall Broken": die Klasse 0xeb findet nichts, der Tunnel dahinter steht von Anfang an.
    const std::optional<vec3> at = set_map_structure(w, u, MapStructureState::Intact);
    REQUIRE(at.has_value());
    CHECK(!hidden(*intact));
    CHECK(!hidden(*broken));
    (void)set_map_structure(w, u, MapStructureState::Collapsing);
    CHECK(hidden(*intact));
    CHECK(!hidden(*broken));
    (void)set_map_structure(w, u, MapStructureState::Destroyed);
    CHECK(hidden(*intact));
    CHECK(!hidden(*broken));
    (void)set_map_structure(w, u, MapStructureState::Intact);
    CHECK(!hidden(*intact));
    // Das Einsturzmodell an dieser Lage ohne Drehung reicht an den Punkt der Trümmer.
    const auto bytes = fs.read_all("export/pows/collapsing_wall.pdo");
    REQUIRE(bytes.has_value());
    const auto model = assets::parse_pdo(*bytes);
    REQUIRE(model.ok());
    const vec3 centre = *at + model->extent;
    CHECK_NEAR(at->x, 529.7f, 0.1f);
    CHECK_NEAR(at->y, 411.3f, 0.1f);
    CHECK(length(centre - vec3{593.0f, 473.0f, 8.5f}) < model->radius + 10.0f);
    // Andere Typen: nichts.
    u.type = 44;
    CHECK(!set_map_structure(w, u, MapStructureState::Destroyed).has_value());
}
