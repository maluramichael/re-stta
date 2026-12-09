// Tests des Missionsskripts C1M4 (mission/scripts/c1m4.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Entscheidung 13.27):
// Knoten betreten ("node:<Notiz>" der Missionssteuerung), Zeit, Dialogende, Tod von Einheiten (UnitKilled), Landung
// (DropshipLanded von Tabellenlandung und Landungsschiff, DropshipDone), Sonderbefehl "move/stop the truck"
// (SpecialCommand), Nachrichten und Ende der Sequenzen (SequenceMessage, SequenceEnded nur nach SequenceStart mit
// derselben Kennung und demselben Pfad), Rückholung (RetrievalState, RetrievalCalled, RetrievalBoatLanded,
// UnitRetrieved erst nach den passenden RetrievalZone des Skripts). Mit RESTTA_DATA: Tabellen, Logmarken und
// Code-Konstanten gegen die Exe, Zieltexte in der Locale, Pfade und Kamera der Sequenzen unter export/sse, Knoten und
// Zonen im Wegnetz von c1m4 und der Sieg mit dem echten Wegnetz. Pakete w7-skripte-c1m4, w8-c1m4.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/controller.h"
#include "mission/level_table.h"
#include "mission/retrieval.h"
#include "mission/script_registry.h"
#include "mission/scripts/c1m26_events.h"
#include "mission/scripts/c1m4.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace restta::test_c1m45 {  // test_c1m4_sse.cpp
bool sse_camera_on(std::string_view data);
std::optional<restta::vec3> sse_position(std::string_view data, std::string_view name);
}  // namespace restta::test_c1m45

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

namespace {

constexpr double kTick = 1.0 / 30;

class C1m4Host final : public ScriptHost {
public:
    game::units::UnitList& units() override { return units_; }
    game::EventQueue& events() override { return events_; }
    MsvcRand& rng() override { return rng_; }
    const LevelEntry& level() const override { return level_; }
    MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return mesh; }
    world::World* world() override { return nullptr; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.model = req.model;
        u.flags = req.flags;
        u.kind = game::units::UnitKind::Bug;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        return units_.add(u);
    }
    bool remove(UnitId id) override {
        removed.push_back(id);
        return units_.remove(id);
    }
    std::optional<vec3> node_position(std::string_view note) const override {
        for (const auto& [k, v] : nodes)
            if (files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override {
        status_.objective_line = line;
        objective_lines.push_back(line);
    }
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override {
        dialogues.push_back(number);
        last_def = def;
        status_.dialogue = std::string(name);
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int effect, std::optional<vec3>) override { effects.push_back(effect); }
    void camera_move(vec3, vec3, vec3, vec3, float) override {}
    void camera_release() override {}
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
        outcome_tick = events_.tick();
    }

    LevelEntry level_{11, "C1M4"};
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    nav::NavMesh* mesh = nullptr;
    std::map<std::string, vec3> nodes;
    std::vector<SpawnRequest> spawns;
    std::vector<UnitId> removed;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<int> effects;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
    uint64_t outcome_tick = 0;
};

// Ablauf wie im Spiel: Leutnant und ein Soldat des Strike-Teams, Ticks zu 1/30 s. Liest alle Ereignisse mit und hält
// fest, was das Skript an Abspieler und Rückholung schickt.
struct Run {
    C1m4Host host;
    C1m4Script script;
    UnitId lt = kNoUnit;
    UnitId trooper = kNoUnit;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> signals;   // ScriptSignal
    std::vector<GameEvent> bindings;  // SequenceAttach und SequenceDetach (13.73)
    std::vector<GameEvent> modes;     // HudSpecialMode (13.73)
    std::vector<GameEvent> holes;     // BugholeControl (13.73)
    std::vector<GameEvent> starts;    // SequenceStart
    std::vector<GameEvent> rates;     // SequenceRate
    std::vector<GameEvent> zones;     // RetrievalZone
    std::vector<int32_t> ended;       // Kennungen, deren SequenceEnded der Test geschickt hat

    explicit Run(nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"SS1", {752.4f, 910.3f, 28.9f}}, {"FEN1", {1, 2, 3}},        {"FEN2", {4, 5, 6}},
                      {"truck1", {770, 907, 22}},       {"truck2", {780, 910, 22}}, {"truck3", {790, 915, 22}}};
        for (int i = 0; i < 2; ++i) {
            Unit u;
            u.side = Side::Human;
            u.flags = game::units::UnitStrikeTeam | (i == 0 ? game::units::UnitLeader : 0u);
            u.platoon_slot = 36 + i;
            u.place({700.0f + static_cast<float>(i), 900.0f, 20.0f}, 0);
            (i == 0 ? lt : trooper) = host.units_.add(u);
        }
        cursor = host.events_.next_seq();
        script.create(host);
        collect();
    }
    void collect() {
        host.events_.read(cursor, [&](const GameEvent& e) {
            switch (e.kind) {
                case EventKind::ScriptSignal:
                    signals.push_back(e);
                    break;
                case EventKind::SequenceStart:
                    starts.push_back(e);
                    break;
                case EventKind::SequenceRate:
                    rates.push_back(e);
                    break;
                case EventKind::SequenceAttach:
                case EventKind::SequenceDetach:
                    bindings.push_back(e);
                    break;
                case EventKind::HudSpecialMode:
                    modes.push_back(e);
                    break;
                case EventKind::BugholeControl:
                    holes.push_back(e);
                    break;
                case EventKind::RetrievalZone:
                    zones.push_back(e);
                    break;
                default:
                    break;
            }
        });
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(++tick_no);
            script.tick(host, kTick);
            collect();
        }
    }
    void seconds(double s) { step(static_cast<int>(std::lround(s * 30.0))); }
    void push(GameEvent e) {
        host.events_.push(std::move(e));
        step();
    }
    void push(EventKind kind, UnitId unit = kNoUnit, int32_t a = 0, int32_t b = 0) {
        GameEvent e;
        e.kind = kind;
        e.unit = unit;
        e.a = a;
        e.b = b;
        push(e);
    }
    void signal(std::string_view text, int32_t a = 0, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        e.a = a;
        e.unit = unit;
        push(e);
    }
    void node(std::string_view note, UnitId unit) {
        signal(std::string(kSignalNodePrefix) + std::string(note), 0, unit);
    }
    void killed(UnitId unit) {
        const Unit* u = host.units_.find(unit);
        const int32_t type = u ? static_cast<int32_t>(u->type) : 0;
        if (Unit* m = host.units_.find(unit)) m->flags |= game::units::UnitDead;
        push(EventKind::UnitKilled, unit, type);
    }
    // ---------------------------------------------------------------- Sequenzen (Abspieler)
    const GameEvent* started(C1m4Sequence s) const {
        for (auto it = starts.rbegin(); it != starts.rend(); ++it)
            if (it->a == static_cast<int32_t>(s)) return &*it;
        return nullptr;
    }
    int start_count(C1m4Sequence s) const {
        int n = 0;
        for (const GameEvent& e : starts) n += e.a == static_cast<int32_t>(s) ? 1 : 0;
        return n;
    }
    bool running(C1m4Sequence s) const {
        return started(s) && std::count(ended.begin(), ended.end(), static_cast<int32_t>(s)) < start_count(s);
    }
    // Ende einer laufenden Sequenz wie der Abspieler: dieselbe Kennung, derselbe Pfad, genau einmal.
    void end_sequence(C1m4Sequence s) {
        REQUIRE(running(s));
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = static_cast<int32_t>(s);
        e.text = started(s)->text;
        ended.push_back(e.a);
        push(e);
    }
    // Nachricht eines Objekts der laufenden Sequenz Transports (ssc1m4ss1).
    void message(int32_t number, std::string_view command) {
        REQUIRE(running(C1m4Sequence::Transports));
        GameEvent e;
        e.kind = EventKind::SequenceMessage;
        e.a = number;
        e.text = std::string(command);
        push(e);
    }
    // ---------------------------------------------------------------- Rückholung und HUD
    int zone_count(RetrievalAction a, std::string_view note) const {
        int n = 0;
        for (const GameEvent& e : zones) n += e.a == static_cast<int32_t>(a) && files::iequals(e.text, note) ? 1 : 0;
        return n;
    }
    // Die Rückholung gibt den Ruf erst frei, wenn das Skript die Zone RDOOR aktiviert hat (Leutnant nah, Zone frei).
    void call_retrieval() {
        REQUIRE(zone_count(RetrievalAction::Activate, kC1m4NodeRDoor) > 0);
        push(EventKind::RetrievalState, kNoUnit, 0, static_cast<int32_t>(RetrievalZoneState::Ready));
        push(EventKind::RetrievalCalled, lt);
    }
    // Soldat an Bord, erst nach dem Öffnen der Zone RDOOR (Unlock); die Rückholung verbirgt ihn.
    void board(UnitId unit) {
        REQUIRE(zone_count(RetrievalAction::Unlock, kC1m4NodeRDoor) > 0);
        if (Unit* u = host.units_.find(unit)) u->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, unit, 0);
    }
    // Letzter Stand des Truck-Knopfs am Strike-Team (HudSpecialMode), -1 ohne Meldung.
    int truck_mode_marker() const {
        for (auto it = modes.rbegin(); it != modes.rend(); ++it)
            if (it->a == kC1m4SpecialTruck && it->unit == kNoUnit) return it->b;
        return -1;
    }
    int bound(EventKind kind, int32_t actor) const {
        int n = 0;
        for (const GameEvent& e : bindings)
            n += e.kind == kind && e.a == static_cast<int32_t>(C1m4Sequence::Transports) && e.b == actor &&
                         e.unit == script.truck(actor)
                     ? 1
                     : 0;
        return n;
    }
    // Knopf "move/stop the truck": nur im Sondermodus, b = neuer Stand des Umschalters im HUD.
    void truck(bool drive) {
        REQUIRE(truck_mode_marker() == 1);
        push(EventKind::SpecialCommand, kNoUnit, kC1m4SpecialTruck, drive ? 1 : 0);
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    int count_signal(std::string_view text, int32_t a = -1000) const {
        int n = 0;
        for (const GameEvent& e : signals) n += e.text == text && (a == -1000 || e.a == a) ? 1 : 0;
        return n;
    }
    // Bis zur Abfahrt: Leutnant betritt SS1, Dialog endet, 15 s.
    void to_trucks() {
        node("SS1", lt);
        push(EventKind::DialogueFinished, kNoUnit, 0);
        seconds(15.2);
    }
};

// Weg zum Sieg nur mit Ereignissen des Spiels (Bericht: Weg des Spielers).
void play_to_win(Run& r) {
    const C1m4Values& v = c1m4_values();
    // Landung: Tabellenlandung (kNoUnit) und das Landungsschiff der Sequenz melden beide; Musik nur einmal.
    r.push(EventKind::DropshipLanded);
    r.push(EventKind::DropshipLanded, 999);
    CHECK_EQ(static_cast<int>(r.host.music.size()), 1);
    CHECK_EQ(r.host.music.back(), v.battle_music);
    CHECK(r.script.landed());
    r.push(EventKind::DropshipDone, 999);
    CHECK_EQ(r.count("Dropship complete!"), 1);
    r.end_sequence(C1m4Sequence::Init);
    r.end_sequence(C1m4Sequence::DropShip);
    CHECK(!r.script.sequence_running(C1m4Sequence::DropShip));
    // SS1: Dialog, 15 s später Abfahrt (Ziel 1): Sequenz Transports, Transporter an die Einträge, Truck-Knopf frei.
    r.to_trucks();
    CHECK_EQ(r.count("C1M4: SS1 trucks activated"), 1);
    CHECK_EQ(r.script.objective(), 1);
    REQUIRE(r.running(C1m4Sequence::Transports));
    // Eigene Art (13.73), dazu bis zur Integration von Welle 10 die alte Marke mit denselben Feldern.
    CHECK_EQ(r.count_signal(kSignalC1m4SseAttach, static_cast<int32_t>(C1m4Sequence::Transports)), 3);
    for (int i = 0; i < 3; ++i) CHECK_EQ(r.bound(EventKind::SequenceAttach, i), 1);
    // Abfahrt: 0x358 (0) an die Löcher der Datei-id 2, einmal (13.73).
    REQUIRE(r.holes.size() == 1u);
    CHECK_EQ(r.holes[0].a, kC1m4WakeBugholeId);
    CHECK_EQ(r.holes[0].b, kC1HoleDormant);
    CHECK_EQ(r.holes[0].value, 0.0f);
    // Truck-Knopf als HudSpecialMode, die Marke c1m4_truck_mode wird nicht mehr gesendet (sonst zweimal verarbeitet).
    CHECK_EQ(r.count_signal(kSignalC1m4TruckMode), 0);
    for (int i = 0; i < 3; ++i) {  // Bit 0x400000 an: Fahrzeuge, verwundbar, weiterhin nicht wählbar
        const Unit* u = r.host.units_.find(r.script.truck(i));
        REQUIRE(u != nullptr);
        CHECK(u->kind == game::units::UnitKind::Vehicle);
        CHECK(!u->has(game::units::UnitInvulnerable));
        CHECK(u->has(game::units::UnitNoSelect));
    }
    CHECK_EQ(r.truck_mode_marker(), 1);
    // Fahren bis zur Reisegeschwindigkeit 0,8 (SequenceRate an die Sequenz Transports).
    r.truck(true);
    CHECK_EQ(r.script.ramp(), 1);
    r.seconds(10);
    CHECK_EQ(r.script.ramp(), 8);
    REQUIRE(!r.rates.empty());
    CHECK_EQ(r.rates.back().a, static_cast<int32_t>(C1m4Sequence::Transports));
    CHECK_EQ(r.rates.back().value, v.cruise_rate);
    // Die Sequenz meldet ihre Befehle: StopTrucks, CargoShipsLand, PickupTrucks, PickupTrucksGone.
    r.message(kC1m4MsgStopTrucks, kC1m4CmdStopTrucks);
    CHECK_EQ(r.script.objective(), 2);
    CHECK_EQ(r.truck_mode_marker(), 0);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, kC1m4NodeT1Door), 1);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, kC1m4NodeT2Door), 1);
    r.step();
    CHECK((r.script.bits() & kC1m4BitZonesLocked) != 0);
    CHECK_EQ(r.zone_count(RetrievalAction::Lock, kC1m4NodeT1Door), 1);
    r.message(kC1m4MsgCargoShipsLand, kC1m4CmdCargoShipsLand);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, kC1m4NodeT2Door), 1);
    const UnitId t0 = r.script.truck(0);
    r.message(kC1m4MsgPickupTrucks, kC1m4CmdPickupTrucks);
    CHECK(r.host.units_.find(t0) == nullptr);
    r.message(kC1m4MsgPickupTrucksGone, kC1m4CmdPickupTrucksGone);
    CHECK_EQ(r.script.objective(), 3);
    CHECK_EQ(r.host.objective_lines.back(), 0x2a2);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, kC1m4NodeRDoor), 1);
    r.end_sequence(C1m4Sequence::Transports);
    // Leutnant nah an der Zone: Ruf frei, Ruf, Sequenz RetIN; das Boot landet, die Sequenz endet, die Zone öffnet.
    r.call_retrieval();
    REQUIRE(r.started(C1m4Sequence::RetIn) != nullptr);
    CHECK_EQ(r.started(C1m4Sequence::RetIn)->b, 0);
    r.push(EventKind::RetrievalCalled, r.lt);  // zweiter Klick: kein zweites Boot
    CHECK_EQ(r.start_count(C1m4Sequence::RetIn), 1);
    {
        GameEvent boat;
        boat.kind = EventKind::RetrievalBoatLanded;
        boat.pos = r.script.zone(0).pos;
        r.push(boat);
    }
    CHECK_EQ(r.script.objective(), 3);
    r.end_sequence(C1m4Sequence::RetIn);
    CHECK_EQ(r.script.objective(), 4);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, kC1m4NodeRDoor), 1);
    r.push(EventKind::RetrievalState, kNoUnit, 0, static_cast<int32_t>(RetrievalZoneState::Open));
    // Einer nach dem anderen an Bord; solange jemand draußen ist, bleibt es bei Ziel 4.
    r.board(r.trooper);
    r.step(5);
    CHECK_EQ(r.script.objective(), 4);
    r.board(r.lt);
    CHECK_EQ(r.script.retrieved(), 2);
    CHECK_EQ(r.script.objective(), 5);
    CHECK_EQ(r.host.music.back(), v.victory_music);
    REQUIRE(r.started(C1m4Sequence::RetOut) != nullptr);
    CHECK_EQ(r.started(C1m4Sequence::RetOut)->b, game::kSequenceCamera);
    CHECK_EQ(r.script.end_state(), 4);
    r.seconds(17.5);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(1.0);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.script.end_state(), 1);
    CHECK_EQ(r.host.status_.result_line, -1);
    r.end_sequence(C1m4Sequence::RetOut);
}

}  // namespace

TEST("mission: C1M4 Fabrik und Create legen Transporter, Sequenzen, Zonen und Symbol an") {
    std::unique_ptr<MissionScript> s = make_c1m4();
    REQUIRE(s != nullptr);
    CHECK(s->name() == "C1M4");
    Run r;
    const C1m4Values& v = c1m4_values();
    REQUIRE(r.host.lines.size() >= 2u);
    CHECK_EQ(r.host.lines[0],
             std::string("C1M4: Mission Created - Objectives are Locate Munitions Facility,Escort "
                         "Roscoe To The Airport,Goto Retrieval Zone,Finished Mission,Mission Failed,"));
    CHECK_EQ(r.host.lines[1],
             std::string("C1M4: Mission Created - SS are Dropship, Transport trucks, Ret-in, Ret-out"));
    // Drei Transporter vom Typ 0xc9 für den Spieler an den Lagen der Sequenz init, Blick zum Lenkpunkt (nach Westen).
    REQUIRE(r.host.spawns.size() == 3u);
    for (size_t i = 0; i < 3; ++i) {
        CHECK_EQ(r.host.spawns[i].type, static_cast<game::units::TypeId>(0xc9));
        CHECK(r.host.spawns[i].side == Side::Human);
        CHECK_EQ(r.host.spawns[i].position.x, c1m4_transports()[i].start.x);
        CHECK_EQ(r.host.spawns[i].position.y, c1m4_transports()[i].start.y);
        CHECK_NEAR(std::fabs(r.host.spawns[i].yaw), 3.124f, 0.002f);
        const Unit* u = r.host.units_.find(r.script.truck(static_cast<int>(i)));
        REQUIRE(u != nullptr);
        // Bit 0x400000 aus bis zur Abfahrt: sichtbar abgestellt, aber kein Ziel und unverwundbar.
        CHECK(u->kind == game::units::UnitKind::Object);
        CHECK(!u->has(game::units::UnitHidden));
        CHECK(u->has(game::units::UnitInvulnerable));
        CHECK(u->has(game::units::UnitNoSelect));
    }
    // Roscoe (MITransport15) fährt vorn, also am westlichsten; jede Notiz truck1..3 liegt neben ihrem Transporter.
    CHECK(c1m4_transports()[2].start.x < c1m4_transports()[1].start.x);
    CHECK(c1m4_transports()[2].start.x < c1m4_transports()[0].start.x);
    CHECK_EQ(r.script.trucks_left(), v.trucks);
    // Sequenzen init und DropShip in dieser Reihenfolge, Kennung = Index, Pfad aus der Tabelle, Kamera nach der Datei.
    REQUIRE(r.starts.size() == 2u);
    CHECK_EQ(r.starts[0].a, static_cast<int32_t>(C1m4Sequence::Init));
    CHECK_EQ(r.starts[1].a, static_cast<int32_t>(C1m4Sequence::DropShip));
    for (const GameEvent& e : r.starts) {
        const C1m4SequenceFile& f = c1m4_sequences()[static_cast<size_t>(e.a)];
        CHECK_EQ(e.text, std::string(f.path));
        CHECK_EQ(e.b, f.camera ? game::kSequenceCamera : 0);
        CHECK_EQ(e.unit, kNoUnit);
    }
    CHECK_EQ(r.starts[1].b, game::kSequenceCamera);
    // Drei Zonen an den Türen; nur RDOOR ist eine Rückholzone (Schalter 1), T1/T2 tragen 0x80.
    REQUIRE(r.zones.size() == 3u);
    const std::string_view doors[] = {kC1m4NodeRDoor, kC1m4NodeT1Door, kC1m4NodeT2Door};
    for (size_t i = 0; i < 3; ++i) {
        CHECK_EQ(r.zones[i].a, static_cast<int32_t>(RetrievalAction::Create));
        CHECK_EQ(r.zones[i].text, std::string(doors[i]));
    }
    CHECK_EQ(r.zones[0].b, static_cast<int32_t>(kZoneRetrieval));
    CHECK_EQ(r.zones[1].b, static_cast<int32_t>(kZoneFlag80));
    CHECK_EQ(r.zones[2].b, static_cast<int32_t>(kZoneFlag80));
    CHECK_EQ(r.count_signal(kSignalC1m4Icon), 2);
    CHECK_EQ(std::count(r.host.effects.begin(), r.host.effects.end(), v.fence_effect), 2);
    REQUIRE(!r.host.objective_lines.empty());
    CHECK_EQ(r.host.objective_lines.back(), 0x29f);
    CHECK_EQ(r.script.objective(), 0);
    CHECK_EQ(r.script.ramp(), 4);
    CHECK(r.script.debug_state().find("c1m4_transporter:") != std::string::npos);
    CHECK(r.script.debug_state().find("c1m4_rückholung: 0 an_bord 0") != std::string::npos);
    // Keine Landung im Skript (das Strike-Team setzt die Integration nach 13.20 ab), keine alten Marken.
    CHECK_EQ(r.count_signal("launch_v"), 0);
    CHECK_EQ(r.count_signal("c1m4_sse_start"), 0);
    CHECK_EQ(r.count_signal("c1m4_zone"), 0);
}

TEST("mission: C1M4 Ablauf von SS1 bis Mission completed (Won) nur mit Ereignissen des Spiels") {
    Run r;
    // Ein Transporter löst SS1 nicht aus.
    r.node("SS1", r.script.truck(0));
    CHECK_EQ(r.count("C1M4: SS1 Dialog activated"), 0);
    play_to_win(r);
    CHECK_EQ(r.count("C1M4: SS1 Dialog activated"), 1);
    CHECK_EQ(r.host.dialogues.front(), 0);
    // Jede gestartete Sequenz hat eine Kennung der Tabelle und deren Pfad, jede Zone eine Tür als Notiz.
    for (const GameEvent& e : r.starts) {
        REQUIRE(e.a >= 0 && e.a < kC1m4SequenceCount);
        CHECK_EQ(e.text, std::string(c1m4_sequences()[static_cast<size_t>(e.a)].path));
    }
    for (const GameEvent& e : r.zones)
        CHECK(e.text == kC1m4NodeRDoor || e.text == kC1m4NodeT1Door || e.text == kC1m4NodeT2Door);
    CHECK(r.script.debug_state().find("c1m4_landung: 1") != std::string::npos);
    CHECK(r.script.debug_state().find("c1m4_rückholung: 1 an_bord 2") != std::string::npos);
}

TEST("mission: C1M4 alte Marken je Level und der HUD-Knopf 12 wirken nicht mehr") {
    Run r;
    r.signal("c1m4_dropship_landed");
    r.signal("c1m4_dropship_complete");
    r.signal("c1m4_sse_end", static_cast<int32_t>(C1m4Sequence::DropShip));
    r.signal("dropship_landed");
    r.signal("sequence_end", static_cast<int32_t>(C1m4Sequence::DropShip));
    CHECK(r.host.music.empty());
    CHECK(!r.script.landed());
    CHECK_EQ(r.count("Dropship complete!"), 0);
    CHECK(r.script.sequence_running(C1m4Sequence::DropShip));
    r.to_trucks();
    REQUIRE(r.script.objective() == 1);
    r.signal("c1m4_sse_cmd", kC1m4MsgStopTrucks);
    CHECK_EQ(r.script.objective(), 1);
    GameEvent hud;
    hud.kind = EventKind::HudCommand;
    hud.a = 12;
    hud.b = 1;
    r.push(hud);
    CHECK_EQ(r.script.ramp(), 4);
    r.signal("c1m4_call_retrieval");
    r.signal("call_retrieval");
    CHECK(r.started(C1m4Sequence::RetIn) == nullptr);
    // Ein SequenceEnded mit einer fremden Kennung bleibt ohne Wirkung; die Befehle gelten auch über den Text (a = 0).
    r.push(EventKind::SequenceEnded, kNoUnit, 77);
    CHECK(r.script.sequence_running(C1m4Sequence::Transports));
    r.message(0, kC1m4CmdStopTrucks);
    CHECK_EQ(r.script.objective(), 2);
}

TEST("mission: C1M4 Roscoe tot führt nach 5 s in die Niederlage, auch vor der Abfahrt (ORIGINAL)") {
    // +0x20 schützt den Weg nie: schon in Ziel 0 endet der Tod des dritten Transporters (MITransport15) verloren.
    Run r;
    r.step(3);
    r.killed(r.script.truck(2));
    CHECK_EQ(r.script.end_state(), 3);
    CHECK(r.script.debug_state().find("c1m4_grund: 677") != std::string::npos);  // 0x2a5
    CHECK_EQ(r.host.status_.result_line, 0x2a5);
    CHECK_EQ(r.host.effects.back(), c1m4_values().truck_lost_effect);
    CHECK_EQ(r.count_signal(kSignalC1m4SseDetach, static_cast<int32_t>(C1m4Sequence::Transports)), 1);
    CHECK_EQ(r.bound(EventKind::SequenceDetach, 2), 1);
    r.seconds(4.8);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.4);
    CHECK(r.host.outcome == MissionOutcome::Lost);
}

TEST("mission: C1M4 Verlust der übrigen Transporter: Dialoge, und Index 0 startet die Abfahrt (ORIGINAL)") {
    Run r;
    // Erster Transporter vor SS1: Dialog "zwei übrig", nach 5 s fahren die übrigen an, obwohl niemand an SS1 war.
    r.killed(r.script.truck(0));
    CHECK_EQ(r.script.trucks_left(), 2);
    CHECK_EQ(r.host.dialogues.back(), 1);
    CHECK_EQ(r.script.pending(), 0);
    r.seconds(5.2);
    CHECK_EQ(r.count("C1M4: SS1 trucks activated"), 1);
    CHECK_EQ(r.script.objective(), 1);
    CHECK_EQ(r.script.pending(), -1);
    // Zweiter: "einer übrig", keine Niederlage.
    r.killed(r.script.truck(1));
    CHECK_EQ(r.script.trucks_left(), 1);
    CHECK_EQ(r.host.dialogues.back(), 2);
    r.seconds(6);
    CHECK(r.host.outcome == MissionOutcome::Running);
    CHECK_EQ(r.count("C1M4: SS1 trucks activated"), 1);
    CHECK_EQ(r.host.status_.result_line, -1);
}

TEST("mission: C1M4 Rampe wächst mit der Zeit seit Create, Tod des Leutnants hält sofort (ORIGINAL)") {
    Run r;
    r.to_trucks();
    r.truck(true);
    // Rate += Zeit +0x04 * 0,0002 je Tick; +0x04 läuft seit Create (rund 15,3 s), also rund 0,003 je Tick.
    const float before = r.script.rate();
    r.step();
    const float after = r.script.rate();
    CHECK(after - before > 0.0025f);
    CHECK(after - before < 0.0040f);
    // Umschalter im HUD: halten, wieder fahren.
    r.truck(false);
    CHECK_EQ(r.script.ramp(), 2);
    r.truck(true);
    CHECK_EQ(r.script.ramp(), 1);
    // 0x919: Leutnant tot -> sofort stehen (Rate 0, dann Rampe 4).
    r.killed(r.lt);
    r.step();
    CHECK_EQ(r.script.ramp(), 4);
    CHECK_EQ(r.script.rate(), 0.0f);
    // Nach StopTrucks schaltet das Skript den Sondermodus aus; das HUD bietet den Knopf nicht mehr an.
    r.message(kC1m4MsgStopTrucks, kC1m4CmdStopTrucks);
    CHECK(!r.script.truck_mode());
    CHECK_EQ(r.truck_mode_marker(), 0);
}

TEST("mission: C1M4 Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (const C1m4Dialogue& d : c1m4_dialogues()) {
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
        // Ende {-1, -1, 0} nach lines Zeilen.
        const uint32_t end = d.address + static_cast<uint32_t>(d.lines) * 12;
        CHECK_EQ(exe.i32(end), -1);
        CHECK_EQ(exe.i32(end + 4), -1);
        CHECK_EQ(exe.i32(end + 8), 0);
    }
    for (const C1m4SequenceFile& s : c1m4_sequences()) CHECK_EQ(exe.cstring(s.address), std::string(s.path));
    for (size_t i = 0; i < c1m4_transports().size(); ++i) {
        const C1m4Transport& t = c1m4_transports()[i];
        CHECK_EQ(t.pointer_address, 0x56e9d4u + static_cast<uint32_t>(i) * 4);
        CHECK_EQ(exe.u32(t.pointer_address), t.name_address);
        CHECK_EQ(exe.cstring(t.name_address), std::string(t.entry));
        CHECK_EQ(exe.cstring(t.node_address), std::string(t.node));
    }
    const C1m4Values& v = c1m4_values();
    CHECK_EQ(exe.f32(0x55c330), v.cruise_rate);
    CHECK_EQ(exe.f32(0x55c84c), v.ramp_factor);
    CHECK_EQ(exe.f32(0x55c344), v.fail_seconds);
    CHECK_EQ(exe.f32(0x55c758), v.win_seconds);
    // Leveltabelle 0x596478, 200 Byte je Eintrag: C1M4 ist Eintrag 6 (Klasse 11).
    const uint32_t level = 0x596478 + 6 * 200;
    CHECK_EQ(exe.i32(level), kScriptClassC1M4);
    CHECK_EQ(exe.cstring(exe.u32(level + 4)), std::string("C1M4"));
    CHECK_EQ(exe.i32(level + 0x74), v.battle_music);
    // Sofortwerte im Code von fn_4b5460 (4255 Byte).
    const auto code = exe.bytes(0x4b5460, 4255);
    REQUIRE(code.size() == 4255u);
    const auto has = [&](std::vector<uint8_t> pattern) {
        return std::search(code.begin(), code.end(), pattern.begin(), pattern.end()) != code.end();
    };
    const auto le = [](uint32_t x) {
        return std::vector<uint8_t>{static_cast<uint8_t>(x), static_cast<uint8_t>(x >> 8),
                                    static_cast<uint8_t>(x >> 16), static_cast<uint8_t>(x >> 24)};
    };
    const auto push = [&](uint32_t x) {
        std::vector<uint8_t> p{0x68};
        const auto b = le(x);
        p.insert(p.end(), b.begin(), b.end());
        return p;
    };
    const auto f2u = [](float f) {
        uint32_t u = 0;
        std::memcpy(&u, &f, 4);
        return u;
    };
    // mov dword ptr [esi + 0x70], imm32
    std::vector<uint8_t> delay{0xc7, 0x46, 0x70};
    for (uint8_t b : le(f2u(v.trucks_delay_seconds))) delay.push_back(b);
    CHECK(has(delay));
    std::vector<uint8_t> lost{0xc7, 0x46, 0x70};
    for (uint8_t b : le(f2u(v.lost_truck_seconds))) lost.push_back(b);
    CHECK(has(lost));
    CHECK(has(push(static_cast<uint32_t>(v.objective_base))));
    CHECK(has(push(static_cast<uint32_t>(v.failure_line))));
    CHECK(has(push(static_cast<uint32_t>(v.fence_effect))));
    CHECK(has(push(static_cast<uint32_t>(v.truck_effect))));
    CHECK(has(push(static_cast<uint32_t>(v.truck_lost_effect))));
    CHECK(has(push(static_cast<uint32_t>(v.sound_group))));
    CHECK(has(push(f2u(v.cruise_rate))));
    // mov dword ptr [esp + 0x28], 0xc9 (Typ der Transporter), mov ebp, 0x22 (Wanzenloch)
    std::vector<uint8_t> type{0xc7, 0x44, 0x24, 0x28};
    for (uint8_t b : le(static_cast<uint32_t>(v.transport_type))) type.push_back(b);
    CHECK(has(type));
    std::vector<uint8_t> hole{0xbd};
    for (uint8_t b : le(static_cast<uint32_t>(v.bughole_type))) hole.push_back(b);
    CHECK(has(hole));
    // mov dword ptr [esi + 0x8c], 3
    std::vector<uint8_t> trucks{0xc7, 0x86, 0x8c, 0x00, 0x00, 0x00};
    for (uint8_t b : le(static_cast<uint32_t>(v.trucks))) trucks.push_back(b);
    CHECK(has(trucks));
    // Fallprüfungen der Nachrichten: cmp eax, 0x928 (Ruf), 0x93a bis 0x93d stehen im Handler der Sequenz
    // ssc1m4ss1_message_5013d0 (push 0x93a ... 0x93d).
    std::vector<uint8_t> call{0x3d};
    for (uint8_t b : le(0x928u)) call.push_back(b);
    CHECK(has(call));
    const auto ss1 = exe.bytes(0x5013d0, 439);
    REQUIRE(ss1.size() == 439u);
    for (const uint32_t m : {0x93au, 0x93bu, 0x93cu, 0x93du}) {
        const auto p = push(m);
        CHECK(std::search(ss1.begin(), ss1.end(), p.begin(), p.end()) != ss1.end());
    }
    // Notizen der Knoten.
    const std::pair<uint32_t, std::string_view> notes[] = {
        {0x5690b8, kC1m4NodeSs1},   {0x56eb08, kC1m4NodeFen1},   {0x56eb00, kC1m4NodeFen2},
        {0x56eae0, kC1m4NodeRDoor}, {0x56ead8, kC1m4NodeT1Door}, {0x56ead0, kC1m4NodeT2Door},
        {0x56ddcc, kC1m4NodeRZone}, {0x56ed5c, kC1m4NodeRWall},
    };
    for (const auto& [addr, text] : notes) CHECK_EQ(exe.cstring(addr), std::string(text));
    // Logmarken (ohne Zeilenumbruch).
    const std::pair<uint32_t, const char*> logs[] = {
        {0x56ec1c,
         "C1M4: Mission Created - Objectives are Locate Munitions Facility,Escort Roscoe To The Airport,"
         "Goto Retrieval Zone,Finished Mission,Mission Failed,\n"},
        {0x56ebd0, "C1M4: Mission Created - SS are Dropship, Transport trucks, Ret-in, Ret-out\n"},
        {0x56ecb0, "C1M4: Mission destroyed\n"},
        {0x56ea98, "C1M4: SS1 Dialog activated\n"},
        {0x56eab4, "C1M4: SS1 trucks activated\n"},
        {0x56dd54, "Dropship complete!\n"},
        {0x56ca30, "C1M4: move/stop the truck\n"},
    };
    for (const auto& [addr, text] : logs) CHECK_EQ(exe.cstring(addr), std::string(text));
}

TEST("mission: C1M4 Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C1m4Values& v = c1m4_values();
    // Gezeigt werden die Ziele 0, 1 und 3 (Create, Abfahrt, PickupTrucksGone) und 5 nie; Ziel 2 (StopTrucks) zeigt das
    // Skript nicht, seine Zeile ist leer (zeigte nur das Ende der Sequenz DropShip in Ziel 2).
    for (const int n : {0, 1, 3, 5}) CHECK(!loc->line(v.objective_base, n).empty());
    CHECK(loc->line(v.objective_base, 2).empty());
    CHECK(!loc->line(v.failure_line).empty());
}

TEST("mission: C1M4 Sequenzen stehen unter export/sse, Kamera wie in der Datei, Befehle der Sequenz Transports") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const C1m4SequenceFile& s : c1m4_sequences()) {
        CHECK(files::iequals(s.path.substr(0, 11), "Export/SSE/"));
        CHECK(fs.exists(s.path));
        const auto text = fs.read_text(s.path);
        REQUIRE(text.has_value());
        CHECK_EQ(test_c1m45::sse_camera_on(*text), s.camera);
    }
    // Die Befehle, auf die das Skript hört, stehen als Befehl 8 an ssc1m4ss1Task in c1m4_Transports.SSE.
    const auto transports = fs.read_text(c1m4_sequences()[static_cast<size_t>(C1m4Sequence::Transports)].path);
    REQUIRE(transports.has_value());
    for (const std::string_view cmd :
         {kC1m4CmdStopTrucks, kC1m4CmdCargoShipsLand, kC1m4CmdPickupTrucks, kC1m4CmdPickupTrucksGone})
        CHECK(transports->find("\"ssc1m4ss1Task\" \"" + std::string(cmd) + "\"") != std::string::npos);
    // Die Einträge der Transporter gibt es in init und Transports; Lage und Lenkpunkt der Tabelle sind die ersten
    // Lageschlüssel in init, die Fahrt beginnt dort (erster Schlüssel in Transports).
    const auto init = fs.read_text(c1m4_sequences()[static_cast<size_t>(C1m4Sequence::Init)].path);
    REQUIRE(init.has_value());
    for (const C1m4Transport& t : c1m4_transports()) {
        CHECK(init->find("Name=" + std::string(t.entry)) != std::string::npos);
        CHECK(transports->find("Name=" + std::string(t.entry)) != std::string::npos);
        const auto start = test_c1m45::sse_position(*init, t.entry);
        const auto drive = test_c1m45::sse_position(*transports, t.entry);
        const auto steer = test_c1m45::sse_position(*init, t.steering);
        REQUIRE(start.has_value() && drive.has_value() && steer.has_value());
        CHECK(length(*start - t.start) < 0.01f);
        CHECK(length(*drive - t.start) < 0.01f);
        CHECK(length(*steer - t.steer) < 0.01f);
    }
}

TEST("mission: C1M4 Knoten und Zonen im Wegnetz von c1m4, Sieg mit dem echten Wegnetz") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m4");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    // SS1 löst aus (Bit 25) und ist Saatknoten seiner Region.
    const nav::NodeIndex ss1 = mesh.find_by_note(kC1m4NodeSs1);
    REQUIRE(ss1 != nav::kNoIndex);
    CHECK((mesh.node(ss1).flags & MissionController::kTriggerNodeFlag) != 0);
    const auto r = mesh.region_at(mesh.node(ss1).pos);
    REQUIRE(r.has_value());
    CHECK_EQ(mesh.region(*r).node, ss1);
    for (const std::string_view n : {kC1m4NodeFen1, kC1m4NodeFen2}) CHECK(mesh.find_by_note(n) != nav::kNoIndex);
    for (const C1m4Transport& t : c1m4_transports()) {
        const nav::NodeIndex n = mesh.find_by_note(t.node);
        REQUIRE(n != nav::kNoIndex);
        CHECK(!mesh.node(n).links.empty());
        const vec3 d = mesh.node(n).pos - t.start;
        CHECK(std::hypot(d.x, d.y) < 1.5f);
    }
    {
        // Zonen finden ihre RZone (drei verschiedene), Kanten um truck1 gesperrt; ein Soldat in der Zone T1 hält Ziel 2
        // auf, bis er sie verlässt; CargoShipsLand setzt die Kostenklasse der Kanten der Zone (ohne RWall) auf 5.
        Run run(&mesh);
        for (const UnitId id : {run.lt, run.trooper}) run.host.units_.find(id)->position = mesh.node(ss1).pos;
        for (int z = 0; z < 3; ++z) CHECK(run.script.zone(z).node != nav::kNoIndex);
        CHECK(run.script.zone(0).node != run.script.zone(1).node);
        CHECK(run.script.zone(1).node != run.script.zone(2).node);
        const nav::NodeIndex t1 = mesh.find_by_note("truck1");
        for (const nav::LinkIndex l : mesh.node(t1).links) CHECK(mesh.link(l).blocked());
        run.to_trucks();
        for (const nav::LinkIndex l : mesh.node(t1).links) CHECK(!mesh.link(l).blocked());
        const vec3 in_t1 = mesh.node(run.script.zone(1).node).pos;
        run.host.units_.find(run.trooper)->position = in_t1;
        run.step();
        CHECK_EQ(run.script.zone(1).count, 1);
        run.message(kC1m4MsgStopTrucks, kC1m4CmdStopTrucks);
        run.step(3);
        CHECK((run.script.bits() & kC1m4BitZonesLocked) == 0);
        CHECK_EQ(run.zone_count(RetrievalAction::Lock, kC1m4NodeT1Door), 0);
        run.host.units_.find(run.trooper)->position = mesh.node(ss1).pos;
        run.step();
        CHECK_EQ(run.script.zone(1).count, 0);
        CHECK((run.script.bits() & kC1m4BitZonesLocked) != 0);
        run.message(kC1m4MsgCargoShipsLand, kC1m4CmdCargoShipsLand);
        const nav::NodeIndex z1 = run.script.zone(1).node;
        int changed = 0;
        for (const nav::LinkIndex l : mesh.node(z1).links) {
            const nav::NodeIndex o = mesh.link(l).other(z1);
            if (files::iequals(mesh.node(o).note, kC1m4NodeRWall)) continue;
            CHECK_EQ(mesh.link(l).cost_class, 5);
            ++changed;
        }
        CHECK(changed > 0);
    }
    // Sieg mit einem frischen Netz: jede RetrievalZone nennt eine Notiz des Wegnetzes und liegt am Knoten RZone
    // daneben, jedes SequenceStart einen Pfad der Installation.
    auto built2 = nav::NavMesh::build(*file);
    REQUIRE(built2.ok());
    nav::NavMesh mesh2 = built2.take();
    Run run(&mesh2);
    for (const UnitId id : {run.lt, run.trooper}) run.host.units_.find(id)->position = mesh2.node(ss1).pos;
    play_to_win(run);
    CHECK(run.host.outcome == MissionOutcome::Won);
    REQUIRE(!run.zones.empty());
    for (const GameEvent& e : run.zones) {
        const nav::NodeIndex door = mesh2.find_by_note(e.text);
        REQUIRE(door != nav::kNoIndex);
        bool next_to_rzone = false;
        for (const nav::LinkIndex l : mesh2.node(door).links) {
            const nav::NodeIndex o = mesh2.link(l).other(door);
            if (files::iequals(mesh2.node(o).note, kC1m4NodeRZone) && mesh2.node(o).pos.x == e.pos.x &&
                mesh2.node(o).pos.y == e.pos.y)
                next_to_rzone = true;
        }
        CHECK(next_to_rzone);
    }
    REQUIRE(run.starts.size() == 5u);
    for (const GameEvent& e : run.starts) {
        CHECK(files::iequals(std::string_view(e.text).substr(0, 11), "export/sse/"));
        CHECK(fs.exists(e.text));
    }
}
