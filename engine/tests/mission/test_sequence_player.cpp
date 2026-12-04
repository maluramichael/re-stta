// Abspieler der Skriptsequenzen (mission/sequence_player.h, Paket w8-sequenzen): Zeit, Ende, Rate, Schleife, Abbruch,
// Kamera, Objekte der Klassen, Nachrichten an die Mission, Darsteller; Klassentabelle gegen die Exe; Sequenzen der
// Installation (C1M2 DropShip, Rückholboote, C1M4 Transporter, alle Sequenzen von Kapitel 1 bis zum Ende).
#include "exe_image.h"
#include "test.h"

#include "core/files.h"
#include "game/events.h"
#include "game/units/unit.h"
#include "mission/sequence_class_table.h"
#include "mission/sequence_player.h"
#include "world/sse_file.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
namespace units = restta::game::units;
using game::EventKind;
using game::GameEvent;

namespace {

constexpr double kTick = 1.0 / 30.0;

// Prüfstand: echte UnitList und EventQueue, Hooks als Lambdas, Lader aus Texten im Speicher oder der Installation.
struct Rig {
    units::UnitList units;
    game::EventQueue q;
    uint64_t cursor = 0;
    uint64_t tick = 0;
    std::vector<GameEvent> got;
    std::vector<std::optional<CameraLook>> cameras;
    std::vector<SpawnRequest> spawned;
    std::vector<units::UnitId> removed;
    std::vector<std::pair<int, std::optional<vec3>>> effects;
    std::map<std::string, std::string> texts;  // Pfad -> Inhalt
    std::unique_ptr<files::FileSystem> fs;
    std::unique_ptr<SequencePlayer> player;

    explicit Rig(bool with_camera = true) {
        q.begin_tick(++tick);
        SequencePlayer::Hooks h;
        h.spawn = [this](const SpawnRequest& r) {
            spawned.push_back(r);
            units::Unit u;
            u.kind = units::UnitKind::Object;
            u.side = r.side;
            u.flags = r.flags;
            u.label = r.label;
            u.model = r.model;
            const units::UnitId id = units.add(u);
            units.find(id)->place(r.position, r.yaw);
            return id;
        };
        h.remove = [this](units::UnitId id) {
            removed.push_back(id);
            return units.remove(id);
        };
        if (with_camera) h.camera = [this](std::optional<CameraLook> l) { cameras.push_back(l); };
        h.play_effect = [this](int e, std::optional<vec3> p) { effects.emplace_back(e, p); };
        player = std::make_unique<SequencePlayer>(
            units, q,
            [this](std::string_view path) -> Result<world::SseFile> {
                if (fs) return world::load_sse(*fs, path);
                const auto it = texts.find(std::string(path));
                if (it == texts.end()) return Error{"fehlt: " + std::string(path)};
                return world::parse_sse(it->second);
            },
            std::move(h));
    }
    // Ein Tick: Ereignisse des Skripts sind schon in q, dann der Abspieler, dann lesen.
    void step(double seconds = kTick) {
        player->tick(seconds);
        q.read(cursor, [&](const GameEvent& e) { got.push_back(e); });
        q.begin_tick(++tick);
    }
    int count(EventKind k) const {
        return static_cast<int>(std::count_if(got.begin(), got.end(), [k](const GameEvent& e) { return e.kind == k; }));
    }
    std::vector<GameEvent> of(EventKind k) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : got)
            if (e.kind == k) out.push_back(e);
        return out;
    }
    // Ticks bis zum ersten SequenceEnded mit Kennung id (höchstens limit), -1 ohne.
    int run_until_end(int32_t id, int limit) {
        for (int n = 1; n <= limit; ++n) {
            step();
            for (const GameEvent& e : got)
                if (e.kind == EventKind::SequenceEnded && e.a == id) return n;
        }
        return -1;
    }
};

std::string def(int length, int count) {
    return "[Definition]\nName=\"probe.max\"\nLength=" + std::to_string(length) +
           "\nNumComponents=" + std::to_string(count) + "\n";
}

// Landungsschiff: Komponente Ship fliegt von (0,0,0) nach (100,0,0) m, legt SSDropShipM an, Tür zu bei 2400, stirbt
// bei 4000; Kamera mit Ziel; Szene mit Sequenzklasse SSC1M4SS1.
std::string ship_text() {
    return def(4800, 4) +
           "[C0]\nName=Scene Root\nNPK=0\nNRK=0\nNCK=2\n"
           "N0=0\nN0C0=7 \"ssc1m4ss1\" \"Task\" \" \"\nN0C1=8 \"Task\" \"SetUnitMode\" \"idle idle\"\n"
           "N1=1600\nN1C0=8 \"Task\" \"StopTrucks\" \" \"\nN1C1=8 \"Task\" \"PickupTrucks\" \" \"\n"
           "[C1]\nName=Camera\nTarget=Camera Target\nNPK=1\nNRK=0\nNCK=1\n"
           "P0=0 0 0 0 0 0 0 0 -1000 500\nN0=0\nN0C0=1 1\n"
           "[C2]\nName=Camera Target\nNPK=1\nNRK=0\nNCK=0\nP0=0 0 0 0 0 0 0 100 200 0\n"
           "[C3]\nName=Ship\nNPK=2\nNRK=0\nNCK=3\n"
           "P0=0 0 0 0 0 0 0 0 0 0\nP1=4800 0 0 0 0 0 0 10000 0 0\n"
           "N0=0\nN0C0=7 \"SSDropShipM\" \"ShipTask\" \" \"\nN0C1=8 \"ShipTask\" \"DropShipSetName\" \"DS_1\"\n"
           "N0C2=3 \"DS_1\"\n"
           "N1=2400\nN1C0=8 \"ShipTask\" \"DropShipDoorClose\" \" \"\n"
           "N2=4000\nN2C0=8 \"ShipTask\" \"DropShipDie\" \" \"\n";
}

}  // namespace

TEST("mission: Sequenz Klassentabelle Suchregeln") {
    CHECK_EQ(sequence_classes().size(), size_t{23});
    const SequenceClassEntry* c = find_sequence_class("ssc1m4ss1");  // ohne Groß-/Kleinschreibung (0x538280)
    REQUIRE(c != nullptr);
    CHECK_EQ(c->name, std::string_view("SSC1M4SS1"));
    CHECK(find_sequence_class("ssc1m4TRUCKDROPIN") == nullptr);  // in der Exe nicht angemeldet
    CHECK(find_sequence_class("FlareEffect2") == nullptr);
    // ORIGINAL: "SetUnitMode" steht zweimal; pair_table_lookup_51ca20 liefert den ersten (Wert 0, ohne Fall).
    const SequenceCommandEntry* e = find_sequence_command(*c, "setunitmode");
    REQUIRE(e != nullptr);
    CHECK_EQ(e->value, 0);
    CHECK(e->action == SequenceAction::None);
    CHECK_EQ(find_sequence_command(*c, "PickupTrucksGone")->message, 0x93d);
    // ORIGINAL: Das Frachtschiff kennt "Die" nicht, nur "Die2" (Wert -1, ohne Wirkung).
    const SequenceClassEntry* cargo = find_sequence_class("SSCargoShipM");
    REQUIRE(cargo != nullptr);
    CHECK(find_sequence_command(*cargo, "Die") == nullptr);
    CHECK(find_sequence_command(*cargo, "Die2")->action == SequenceAction::Die);
    // 0x915 beim Schließen der Tür, 0x917 bei Land (Rückholboot).
    CHECK_EQ(find_sequence_command(*find_sequence_class("SSDropShip"), "DropShipDoorClose")->message, 0x915);
    CHECK(find_sequence_command(*find_sequence_class("SSDropShip"), "DropShipDoorOpen")->action == SequenceAction::Sound);
    CHECK_EQ(find_sequence_command(*find_sequence_class("SSRetrievalBoat"), "land")->message, 0x917);
}

TEST("mission: Sequenz Klassentabelle gegen die Exe (Namen, Paartabellen, Modelle, Nummern im Code)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (const SequenceClassEntry& c : sequence_classes()) {
        const std::string where = std::string(c.name) + ": ";
        if (exe.cstring(c.name_address) != c.name) test::fail(__FILE__, __LINE__, where + "Name");
        for (size_t i = 0; i < c.commands.size(); ++i) {
            const uint32_t at = c.table_address + static_cast<uint32_t>(i) * 8;
            if (exe.cstring(exe.u32(at)) != c.commands[i].name || exe.i32(at + 4) != c.commands[i].value)
                test::fail(__FILE__, __LINE__, where + "Paartabelle Eintrag " + std::to_string(i));
        }
        if (!c.model.empty() && exe.cstring(c.model_address) != c.model) test::fail(__FILE__, __LINE__, where + "Modell");
        if (!c.init_object.empty() && exe.cstring(c.init_object_address) != c.init_object)
            test::fail(__FILE__, __LINE__, where + "Objekt aus Nachricht 1");
        // Jede Nachrichten- und Tonnummer steht als push imm32 (68 xx xx xx xx) im Code der Klasse.
        const auto code = exe.bytes(c.code, c.code_size);
        REQUIRE(code.size() == c.code_size);
        const auto pushed = [&](int32_t v) {
            const uint8_t p[5] = {0x68, static_cast<uint8_t>(v), static_cast<uint8_t>(v >> 8),
                                  static_cast<uint8_t>(v >> 16), static_cast<uint8_t>(v >> 24)};
            return std::search(code.begin(), code.end(), p, p + 5) != code.end();
        };
        for (const SequenceCommandEntry& e : c.commands) {
            if (e.message != 0 && !pushed(e.message)) test::fail(__FILE__, __LINE__, where + std::string(e.name) + " Nachricht");
            if (e.sound >= 0 && !pushed(e.sound)) test::fail(__FILE__, __LINE__, where + std::string(e.name) + " Ton");
        }
        for (const SequenceInitMessage& m : c.init_messages)
            if (!pushed(m.message)) test::fail(__FILE__, __LINE__, where + "Nachricht aus Nachricht 1");
    }
    // Klasse 0x1f: Rate 1.0 beim Anlegen (push 0x3f800000 vor field30_exchangef_51cbf0) und Meldung 0xc13 am Ende.
    const auto h = exe.bytes(0x51bbc0, 676);
    const uint8_t c13[5] = {0x68, 0x13, 0x0c, 0x00, 0x00};
    CHECK(std::search(h.begin(), h.end(), c13, c13 + 5) != h.end());
    CHECK_EQ(exe.cstring(0x58ac58), std::string("SS: [%s] Starting! Fsynch=0x%x\n"));
    CHECK_EQ(exe.cstring(0x58abec), std::string("SS: [%s] Killed!\n"));
}

TEST("mission: Sequenz endet nach Length/4800 s mit genau einem SequenceEnded, Rate 2 halbiert die Dauer") {
    Rig r;
    r.texts["a.sse"] = def(4800, 1) + "[C0]\nName=Scene Root\n";
    (void)start_sequence(r.q, 5, "a.sse");
    r.step();  // Anlegen; die Zeit läuft ab dem nächsten Tick
    REQUIRE(r.player->running().size() == 1u);
    CHECK_EQ(r.player->running()[0].length, 4800.0);
    CHECK_EQ(r.run_until_end(5, 100), 30);  // 1 s zu 30 Ticks
    CHECK_EQ(r.count(EventKind::SequenceEnded), 1);
    CHECK_EQ(r.of(EventKind::SequenceEnded)[0].text, std::string("a.sse"));
    CHECK(r.player->running().empty());
    for (int i = 0; i < 40; ++i) r.step();
    CHECK_EQ(r.count(EventKind::SequenceEnded), 1);  // genau einmal

    Rig r2;
    r2.texts["a.sse"] = r.texts["a.sse"];
    (void)start_sequence(r2.q, 6, "a.sse");
    r2.step();
    GameEvent rate;
    rate.kind = EventKind::SequenceRate;
    rate.a = 6;
    rate.value = 2.0f;
    r2.q.push(rate);
    CHECK_EQ(r2.run_until_end(6, 100), 15);
    // c1m2_init hat Length 160: genau ein Tick.
    Rig r3;
    r3.texts["i.sse"] = def(160, 1) + "[C0]\nName=Scene Root\n";
    (void)start_sequence(r3.q, 1, "i.sse");
    r3.step();
    CHECK_EQ(r3.run_until_end(1, 10), 1);
}

TEST("mission: Sequenz ohne Datei endet sofort, Stop ohne Ende-Meldung, Schleife ohne Ende") {
    Rig r;
    (void)start_sequence(r.q, 3, "fehlt.sse", game::kSequenceCamera);
    r.step();
    REQUIRE(r.count(EventKind::SequenceEnded) == 1);
    CHECK_EQ(r.of(EventKind::SequenceEnded)[0].a, 3);
    CHECK_EQ(r.of(EventKind::SequenceEnded)[0].text, std::string("fehlt.sse"));
    CHECK(r.cameras.empty());

    Rig s;
    s.texts["a.sse"] = ship_text();
    (void)start_sequence(s.q, 4, "a.sse", game::kSequenceCamera);
    s.step();
    for (int i = 0; i < 5; ++i) s.step();
    REQUIRE(s.player->running().size() == 1u);
    const units::UnitId ship = s.units.find_label("DS_1")->id;
    GameEvent stop;
    stop.kind = EventKind::SequenceStop;
    stop.a = 4;
    s.q.push(stop);
    s.step();
    CHECK(s.player->running().empty());
    CHECK_EQ(s.count(EventKind::SequenceEnded), 0);
    REQUIRE(!s.cameras.empty());
    CHECK(!s.cameras.back().has_value());          // Kamera frei (13.28)
    CHECK(s.units.find(ship) == nullptr);          // Modell des Landungsschiffs entfernt
    for (int i = 0; i < 60; ++i) s.step();
    CHECK_EQ(s.count(EventKind::SequenceEnded), 0);

    Rig l;
    l.texts["a.sse"] = def(320, 1) + "[C0]\nName=Scene Root\nNCK=3\n"
                                     "N0=0\nN0C0=7 \"ssc1m4ss1\" \"T\" \" \"\n"
                                     "N1=160\nN1C0=8 \"T\" \"StopTrucks\" \" \"\n"
                                     "N2=320\nN2C0=8 \"T\" \"CargoShipsLand\" \" \"\n";
    (void)start_sequence(l.q, 9, "a.sse", game::kSequenceLoop);
    l.step();
    for (int i = 0; i < 4; ++i) l.step();
    CHECK_EQ(l.count(EventKind::SequenceEnded), 0);
    REQUIRE(l.player->running().size() == 1u);
    const auto msg = l.of(EventKind::SequenceMessage);
    // ORIGINAL: Nach dem Neubeginn bleibt die vorige Zeit beim Ende (0x51bbc0 "Looped!"), der Befehl des ersten Ticks
    // (160) fällt aus; der Befehl bei 320 kommt in jeder Runde.
    REQUIRE(msg.size() == 3u);
    CHECK_EQ(msg[0].a, 0x93a);
    CHECK_EQ(msg[1].a, 0x93b);
    CHECK_EQ(msg[2].a, 0x93b);
    GameEvent stop2;
    stop2.kind = EventKind::SequenceStop;
    stop2.a = 9;
    l.q.push(stop2);
    l.step();
    CHECK(l.player->running().empty());
    CHECK_EQ(l.count(EventKind::SequenceEnded), 0);
}

TEST("mission: Sequenz Objekte, Landung, Nachrichten und Kamera nur mit kSequenceCamera") {
    for (const bool with_flag : {true, false}) {
        Rig r;
        r.texts["a.sse"] = ship_text();
        (void)start_sequence(r.q, 2, "a.sse", with_flag ? game::kSequenceCamera : 0);
        r.step();
        // Beim Anlegen: Landungsschiff mit Modell und Label, Komponente gebunden.
        REQUIRE(r.spawned.size() == 1u);
        CHECK_EQ(r.spawned[0].model, std::string("Export/Pows/Dropship.pow"));
        CHECK_EQ(r.spawned[0].label, std::string("DS_1"));
        CHECK(r.spawned[0].side == units::Side::Computer);
        CHECK((r.spawned[0].flags & units::UnitNoSelect) != 0);
        const units::UnitId ship = r.units.find_label("DS_1")->id;
        // SetUnitMode bleibt ohne Wirkung (ORIGINAL, siehe Tabelle); StopTrucks und PickupTrucks bei 1600.
        CHECK_EQ(r.count(EventKind::SequenceMessage), 0);
        for (int i = 0; i < 10; ++i) r.step();
        const auto msg = r.of(EventKind::SequenceMessage);
        REQUIRE(msg.size() == 2u);
        CHECK_EQ(msg[0].a, 0x93a);
        CHECK_EQ(msg[0].text, std::string("StopTrucks"));
        CHECK_EQ(msg[1].a, 0x93c);
        // Das Schiff folgt der Komponente: nach 10 Ticks 1600 Einheiten, also ein Drittel des Wegs (Kurve ohne
        // Tangenten: 3u²(1-u) + u³ = 7/27).
        const units::Unit* u = r.units.find(ship);
        REQUIRE(u != nullptr);
        CHECK_NEAR(u->position.x, 100.0 * 7.0 / 27.0, 1e-3);
        // Tür zu bei 2400: DropshipLanded mit dem Schiff und Ton 0x2fe.
        for (int i = 0; i < 5; ++i) r.step();
        REQUIRE(r.count(EventKind::DropshipLanded) == 1);
        const GameEvent landed = r.of(EventKind::DropshipLanded)[0];
        CHECK_EQ(landed.unit, ship);
        CHECK_NEAR(landed.pos.x, 50.0, 1e-3);
        CHECK(std::any_of(r.effects.begin(), r.effects.end(), [](const auto& e) { return e.first == 0x2fe; }));
        // DropShipDie bei 4000: Modell entfernt, DropshipDone.
        for (int i = 0; i < 10; ++i) r.step();
        CHECK(r.units.find(ship) == nullptr);
        REQUIRE(r.count(EventKind::DropshipDone) == 1);
        CHECK_EQ(r.of(EventKind::DropshipDone)[0].unit, ship);
        CHECK_EQ(r.run_until_end(2, 20), 5);
        CHECK_EQ(r.count(EventKind::SequenceEnded), 1);
        if (with_flag) {
            // Kamera je Tick mit Auge = Komponente Camera (in m) und Ziel = Komponente Camera Target; zuletzt frei.
            REQUIRE(r.cameras.size() > 10u);
            REQUIRE(r.cameras[3].has_value());
            CHECK_NEAR(r.cameras[3]->eye.y, -10.0, 1e-4);
            CHECK_NEAR(r.cameras[3]->eye.z, 5.0, 1e-4);
            CHECK_NEAR(r.cameras[3]->target.x, 1.0, 1e-4);
            CHECK_NEAR(r.cameras[3]->target.y, 2.0, 1e-4);
            CHECK(!r.cameras.back().has_value());
        } else {
            CHECK(r.cameras.empty());
        }
    }
}

TEST("mission: Sequenz Rückholboot meldet die Landung und bleibt, zwei Sequenzen gleichzeitig") {
    Rig r;
    r.texts["in.sse"] = def(1600, 2) +
                        "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"SSRetrievalBoat\" \"RBoatTask\" \" \"\n"
                        "[C1]\nName=Retboat01\nNPK=1\nP0=0 0 0 0 0 0 0 1000 2000 300\nNCK=2\n"
                        "N0=0\nN0C0=8 \"RBoatTask\" \"CreateDObject\" \"RetrievalBoat\"\nN0C1=3 \"RetrievalBoat\"\n"
                        "N1=800\nN1C0=8 \"RBoatTask\" \"Land\" \" \"\n";
    r.texts["out.sse"] = def(3200, 2) +
                         "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"SSRetrievalBoat\" \"RBoatTask\" \" \"\n"
                         "[C1]\nName=Retboat01\nNPK=1\nP0=0 0 0 0 0 0 0 1000 2000 5300\nNCK=2\n"
                         "N0=0\nN0C0=8 \"RBoatTask\" \"CreateDObject\" \"RetrievalBoat\"\nN0C1=3 \"RetrievalBoat\"\n"
                         "N1=3000\nN1C0=8 \"RBoatTask\" \"DestroyDObject\" \"RetrievalBoat\"\n";
    r.texts["other.sse"] = def(2400, 1) + "[C0]\nName=Scene Root\n";
    (void)start_sequence(r.q, 1, "in.sse");
    (void)start_sequence(r.q, 2, "other.sse");
    r.step();
    CHECK_EQ(r.player->running().size(), size_t{2});
    REQUIRE(r.spawned.size() == 1u);
    CHECK_EQ(r.spawned[0].model, std::string("Export/Pows/retboat.pow"));
    const units::UnitId boat = r.units.find_label("RetrievalBoat")->id;
    CHECK_EQ(r.run_until_end(1, 20), 10);
    REQUIRE(r.count(EventKind::RetrievalBoatLanded) == 1);
    CHECK_EQ(r.of(EventKind::RetrievalBoatLanded)[0].unit, boat);
    CHECK_NEAR(r.of(EventKind::RetrievalBoatLanded)[0].pos.z, 3.0, 1e-4);
    CHECK(r.units.find(boat) != nullptr);  // Nachricht 2 gibt das Boot nicht frei (0x518d70)
    CHECK_EQ(r.player->running().size(), size_t{1});
    CHECK_EQ(r.run_until_end(2, 20), 5);  // die zweite Sequenz endet für sich
    CHECK_EQ(r.count(EventKind::SequenceEnded), 2);
    // ret_out nimmt das vorhandene Boot (CreateDObject sucht zuerst den Namen) und entfernt es mit DestroyDObject.
    (void)start_sequence(r.q, 3, "out.sse");
    r.step();
    CHECK_EQ(r.spawned.size(), size_t{1});
    r.step();
    CHECK_NEAR(r.units.find(boat)->position.z, 53.0, 1e-4);
    CHECK_EQ(r.run_until_end(3, 30), 19);  // 3200 Einheiten = 20 Ticks, einer schon oben
    CHECK(r.units.find(boat) == nullptr);
    CHECK_EQ(r.count(EventKind::DropshipDone), 0);
}

TEST("mission: Sequenz Darsteller, unbekannte Klassen und Destruktor") {
    Rig r;
    r.texts["a.sse"] = def(480, 3) +
                       "[C0]\nName=Scene Root\nNCK=1\nN0=0\nN0C0=7 \"EndTacF\" \"X\" \" \"\n"
                       "[C1]\nName=Trooper01\nNPK=2\nP0=0 0 0 0 0 0 0 0 0 0\nP1=480 0 0 0 0 0 0 3000 0 0\nNCK=1\n"
                       "N0=0\nN0C0=8 \"X\" \"Fly\" \" \"\n"
                       "[C2]\nName=Camera\nNPK=1\nP0=0 0 0 0 0 0 0 0 0 0\nNCK=1\nN0=0\nN0C0=1 1\n";
    units::Unit a;
    a.label = "Leutnant";
    const units::UnitId actor = r.units.add(a);
    units::Unit b;
    b.flags = units::UnitScripted;
    const units::UnitId second = r.units.add(b);
    (void)start_sequence(r.q, 7, "a.sse", game::kSequenceCamera, actor, second);
    r.step();
    CHECK(r.units.find(actor)->has(units::UnitScripted));
    r.step();
    r.step();
    CHECK_NEAR(r.units.find(actor)->position.x, 30.0 * 20.0 / 27.0, 1e-3);  // 320 von 480 Einheiten
    CHECK_EQ(r.run_until_end(7, 10), 1);
    CHECK_NEAR(r.units.find(actor)->position.x, 30.0, 1e-4);
    CHECK(!r.units.find(actor)->has(units::UnitScripted));  // wieder frei
    CHECK(r.units.find(second)->has(units::UnitScripted));  // war vorher gesetzt (ohne Komponente Trooper02)
    CHECK(r.spawned.empty());                                // EndTacF ist hier unbekannt

    // Destruktor: Kamera frei, auch wenn die Sequenz noch läuft.
    Rig d;
    d.texts["a.sse"] = r.texts["a.sse"];
    (void)start_sequence(d.q, 1, "a.sse", game::kSequenceCamera, actor);
    d.step();
    d.step();
    const size_t before = d.cameras.size();
    REQUIRE(before > 0u);
    CHECK(d.cameras.back().has_value());
    d.player.reset();
    REQUIRE(d.cameras.size() == before + 1);
    CHECK(!d.cameras.back().has_value());
    // Ohne Kamera-Einhänger (Vorbereitung): nichts stürzt ab.
    Rig n(false);
    n.texts["a.sse"] = r.texts["a.sse"];
    (void)start_sequence(n.q, 1, "a.sse", game::kSequenceCamera);
    n.step();
    CHECK_EQ(n.run_until_end(1, 30), 3);
    // Debug "sequences": Zeilen "schlüssel: wert" bzw. je Sequenz eine Zeile.
    Rig g;
    g.texts["a.sse"] = ship_text();
    (void)start_sequence(g.q, 4, "a.sse", game::kSequenceCamera);
    g.step();
    g.step();
    debug::Registry reg;
    g.player->register_debug(reg);
    const debug::Handler* h = reg.find("sequences");
    REQUIRE(h != nullptr);
    debug::Output out;
    (void)(*h)(debug::Args{}, out);
    REQUIRE(out.lines().size() == 4u);
    CHECK_EQ(out.lines()[0], std::string("sequenzen: 1"));
    CHECK_EQ(out.lines()[1],
             std::string("sequenz 4: pfad=a.sse zeit=0.03/1.00 s rate=1.00 kamera=führt schleife=nein"));
    CHECK_EQ(out.lines()[2], std::string("  objekt SSC1M4SS1 Task: einheit=-"));
    CHECK_EQ(out.lines()[3], std::string("  objekt SSDropShipM ShipTask: einheit=1 lage=(0.3, 0.0, 0.0)"));
}

TEST("mission: Sequenz C1M2 DropShip.SSE der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    Rig r;
    r.fs = std::make_unique<files::FileSystem>(dir);
    const std::string path = "Export/SSE/c1m2/DropShip.SSE";  // 0x56de98
    (void)start_sequence(r.q, 0, path, game::kSequenceCamera);
    r.step();
    // Vier Landungsschiffe (SSDropShipM, DropShipSetName DS10_1 bis DS10_4) mit Dropship.pow.
    REQUIRE(r.spawned.size() == 4u);
    std::vector<std::string> labels;
    for (const SpawnRequest& s : r.spawned) {
        CHECK_EQ(s.model, std::string("Export/Pows/Dropship.pow"));
        labels.push_back(s.label);
    }
    std::sort(labels.begin(), labels.end());
    CHECK_EQ(labels[0], std::string("DS10_1"));
    CHECK_EQ(labels[3], std::string("DS10_4"));
    const units::UnitId lead = r.units.find_label("DS10_1")->id;
    // Length 160000 = 33,33 s = 1000 Ticks.
    CHECK_EQ(r.run_until_end(0, 1100), 1000);
    CHECK_EQ(r.count(EventKind::SequenceEnded), 1);
    CHECK_EQ(r.of(EventKind::SequenceEnded)[0].text, path);
    // Landung: einmal, vom Schiff DS10_1 (Dropship01 schließt die Tür).
    REQUIRE(r.count(EventKind::DropshipLanded) == 1);
    CHECK_EQ(r.of(EventKind::DropshipLanded)[0].unit, lead);
    // Drei Schiffe sterben unterwegs (DropShipDie), das vierte endet mit der Sequenz: alle entfernt.
    CHECK_EQ(r.count(EventKind::DropshipDone), 4);
    for (const std::string& l : labels) CHECK(r.units.find_label(l) == nullptr);
    CHECK_EQ(r.removed.size(), size_t{4});
    // Explosionen über play_effect (0x315, 0x316).
    CHECK(std::any_of(r.effects.begin(), r.effects.end(), [](const auto& e) { return e.first == 0x316; }));
    // Kamera: geführt (Komponente Camera, dann CameraLock am Schiff), zuletzt frei.
    REQUIRE(!r.cameras.empty());
    CHECK(r.cameras.front().has_value());
    CHECK(!r.cameras.back().has_value());
    CHECK(r.player->running().empty());
}

TEST("mission: Sequenz Rückholboote und Transporter der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    {
        // C1M5 ret-in: Land bei N3 meldet 0x917.
        Rig r;
        r.fs = std::make_unique<files::FileSystem>(dir);
        (void)start_sequence(r.q, 1, "export/sse/c1m5/ret-in.sse");
        r.step();
        CHECK_EQ(r.run_until_end(1, 500), 450);  // 72000 Einheiten = 15 s
        REQUIRE(r.count(EventKind::RetrievalBoatLanded) == 1);
        const units::Unit* boat = r.units.find_label("RetrievalBoat");
        REQUIRE(boat != nullptr);  // bleibt für ret-out
        CHECK_EQ(r.of(EventKind::RetrievalBoatLanded)[0].unit, boat->id);
    }
    {
        // ORIGINAL: C1M2 ret-in hat kein Land (das Boot wird abgeschossen: DestroyDObject, RetrievalBoatDie); keine
        // Landung, das Boot ist danach weg. Ebenso C1M3 ret_in (kein Land).
        Rig r;
        r.fs = std::make_unique<files::FileSystem>(dir);
        (void)start_sequence(r.q, 2, "Export/SSE/c1m2/ret-in.SSE", game::kSequenceCamera);
        r.step();
        CHECK_EQ(r.run_until_end(2, 700), 600);
        CHECK_EQ(r.count(EventKind::RetrievalBoatLanded), 0);
        CHECK(r.units.find_label("RetrievalBoat") == nullptr);
        Rig c;
        c.fs = std::make_unique<files::FileSystem>(dir);
        (void)start_sequence(c.q, 3, "Export/SSE/c1m3/ret_in.sse");
        c.step();
        CHECK(c.run_until_end(3, 600) > 0);
        CHECK_EQ(c.count(EventKind::RetrievalBoatLanded), 0);
    }
    {
        // C1M4 Transporter: Nachrichten der Klasse SSC1M4SS1 in der Reihenfolge der Datei.
        Rig r;
        r.fs = std::make_unique<files::FileSystem>(dir);
        (void)start_sequence(r.q, 4, "Export/SSE/c1m4/c1m4_transports.sse");
        r.step();
        CHECK_EQ(r.run_until_end(4, 7100), 7000);
        const auto m = r.of(EventKind::SequenceMessage);
        REQUIRE(m.size() == 4u);
        CHECK_EQ(m[0].a, 0x93a);
        CHECK_EQ(m[0].text, std::string("StopTrucks"));
        CHECK_EQ(m[1].a, 0x93b);
        CHECK_EQ(m[2].a, 0x93c);
        CHECK_EQ(m[3].a, 0x93d);
        CHECK_EQ(r.spawned.size(), size_t{2});  // DS10_1, DS10_2 mit Cargo.pow
        if (!r.spawned.empty()) CHECK_EQ(r.spawned[0].model, std::string("Export/Pows/Cargo.pow"));
    }
}

TEST("mission: Sequenz alle Sequenzen von Kapitel 1 laufen bis zum Ende") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    std::map<std::string, std::vector<int>> messages;
    int files = 0;
    for (const char* level : {"c1m1c", "c1m2", "c1m3", "c1m4", "c1m5", "c1m6", "c1m7"}) {
        for (const std::string& name : fs.list(std::string("export/sse/") + level)) {
            const std::string path = std::string("export/sse/") + level + "/" + name;
            auto f = world::load_sse(fs, path);
            REQUIRE(f.ok());
            Rig r;
            r.fs = std::make_unique<files::FileSystem>(dir);
            (void)start_sequence(r.q, 1, path, game::kSequenceCamera);
            r.step();
            const int want = static_cast<int>((f->length + 159) / 160);
            const int n = r.run_until_end(1, want + 5);
            if (n != want) test::fail(__FILE__, __LINE__, path + ": Ende nach " + std::to_string(n) + " Ticks");
            if (r.count(EventKind::SequenceEnded) != 1) test::fail(__FILE__, __LINE__, path + ": SequenceEnded");
            if (!r.cameras.empty() && r.cameras.back().has_value()) test::fail(__FILE__, __LINE__, path + ": Kamera");
            for (const GameEvent& e : r.of(EventKind::SequenceMessage)) messages[std::string(level) + "/" + name].push_back(e.a);
            ++files;
        }
    }
    CHECK_EQ(files, 39);
    // Nachrichten an die Mission aus den Sequenzklassen (Bericht w8-sequenzen).
    CHECK(messages["c1m2/ss2b.sse"] == std::vector<int>{0x93a});
    CHECK(messages["c1m5/ss2.sse"] == std::vector<int>{0x93a});
    CHECK(messages["c1m5/ss4.sse"] == std::vector<int>{0x93b});
    CHECK(messages["c1m6/c1m6initialize.sse"] == (std::vector<int>{0x93d, 0x93d}));
    CHECK(messages["c1m6/c1m6s4.sse"] == (std::vector<int>{0x93d, 0x93f, 0x93e}));
}
