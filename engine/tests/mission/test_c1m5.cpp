// Tests des Missionsskripts C1M5 (mission/scripts/c1m5.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Entscheidung 13.27):
// Knoten betreten ("node:<Notiz>"), Zeit, Dialogende, Tod von Einheiten (UnitKilled), Landung (DropshipLanded von
// Tabellenlandung und Landungsschiff, DropshipDone), Fang des Hoppers (BugCaptured, dann CaptureCollected), Nachrichten
// und Ende der Sequenzen (SequenceMessage, SequenceEnded nur nach SequenceStart mit derselben Kennung und demselben
// Pfad), Rückholung (RetrievalState, RetrievalCalled, RetrievalBoatLanded, UnitRetrieved erst nach den passenden
// RetrievalZone). Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale,
// Pfade und Kamera der Sequenzen unter export/sse, Knoten und Zonen im Wegnetz von c1m5 und der Sieg mit dem echten
// Wegnetz. Pakete w7-skripte-c1m4, w8-c1m4.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/controller.h"
#include "mission/level_table.h"
#include "mission/retrieval.h"
#include "mission/script_registry.h"
#include "mission/scripts/c1m26_events.h"
#include "mission/scripts/c1m5.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace restta::test_c1m45 {  // test_c1m4_sse.cpp
bool sse_camera_on(std::string_view data);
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

class C1m5Host final : public ScriptHost {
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
        u.flags = req.flags;
        u.kind = req.side == Side::Computer ? game::units::UnitKind::Bug : game::units::UnitKind::Soldier;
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
    }

    LevelEntry level_{12, "C1M5"};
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
};

struct Run {
    C1m5Host host;
    C1m5Script script;
    UnitId lt = kNoUnit;
    UnitId trooper = kNoUnit;
    uint64_t tick_no = 0;
    uint64_t cursor = 0;
    std::vector<GameEvent> signals;   // ScriptSignal
    std::vector<GameEvent> bindings;  // SequenceAttach und SequenceDetach (13.73)
    std::vector<GameEvent> holes;     // BugholeControl (13.73)
    std::vector<GameEvent> starts;    // SequenceStart
    std::vector<GameEvent> rates;     // SequenceRate
    std::vector<GameEvent> zones;     // RetrievalZone
    std::vector<int32_t> ended;       // Kennungen, deren SequenceEnded der Test geschickt hat

    // capture: Fanggerät (Typ 0xba) als Waffe 0 des Leutnants.
    explicit Run(bool capture = true, nav::NavMesh* mesh = nullptr) {
        host.mesh = mesh;
        host.nodes = {{"SS1", {199.5f, 308.8f, 32.1f}},
                      {"SS2", {213.5f, 810.3f, 18.7f}},
                      {"SS3", {412.4f, 810.5f, 26.0f}},
                      {"SS4", {492.4f, 740.6f, 34.9f}}};
        for (int i = 0; i < 2; ++i) {
            Unit u;
            u.side = Side::Human;
            u.flags = game::units::UnitStrikeTeam | (i == 0 ? game::units::UnitLeader : 0u);
            u.platoon_slot = 36 + i;  // Plätze im Zug wie mission/units.cpp (36 bis 56)
            u.place({180.0f + static_cast<float>(i), 300.0f, 30.0f}, 0);
            if (i == 0 && capture) u.weapons[0].type = static_cast<game::units::TypeId>(0xba);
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
    void push(EventKind kind, UnitId unit = kNoUnit, int32_t a = 0, int32_t b = 0, UnitId other = kNoUnit) {
        GameEvent e;
        e.kind = kind;
        e.unit = unit;
        e.other = other;
        e.a = a;
        e.b = b;
        push(e);
    }
    int hole_messages(int32_t id, int32_t what) const {
        int n = 0;
        for (const GameEvent& e : holes) n += e.a == id && e.b == what ? 1 : 0;
        return n;
    }
    // SequenceAttach bzw. SequenceDetach einer Sequenz (13.73), in Reihenfolge.
    std::vector<GameEvent> bound(EventKind kind, C1m5Sequence s) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : bindings)
            if (e.kind == kind && e.a == static_cast<int32_t>(s)) out.push_back(e);
        return out;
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
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        e.unit = unit;
        e.pos = host.nodes[std::string(note)];
        push(e);
    }
    void killed(UnitId unit) {
        const Unit* u = host.units_.find(unit);
        const int32_t type = u ? static_cast<int32_t>(u->type) : 0;
        if (Unit* m = host.units_.find(unit)) m->flags |= game::units::UnitDead;
        push(EventKind::UnitKilled, unit, type);
    }
    // ---------------------------------------------------------------- Sequenzen (Abspieler)
    const GameEvent* started(C1m5Sequence s) const {
        for (auto it = starts.rbegin(); it != starts.rend(); ++it)
            if (it->a == static_cast<int32_t>(s)) return &*it;
        return nullptr;
    }
    int start_count(C1m5Sequence s) const {
        int n = 0;
        for (const GameEvent& e : starts) n += e.a == static_cast<int32_t>(s) ? 1 : 0;
        return n;
    }
    bool running(C1m5Sequence s) const {
        return started(s) && std::count(ended.begin(), ended.end(), static_cast<int32_t>(s)) < start_count(s);
    }
    void end_sequence(C1m5Sequence s) {
        REQUIRE(running(s));
        GameEvent e;
        e.kind = EventKind::SequenceEnded;
        e.a = static_cast<int32_t>(s);
        e.text = started(s)->text;
        ended.push_back(e.a);
        push(e);
    }
    // Nachricht eines Objekts der laufenden Sequenz s.
    void message(C1m5Sequence s, int32_t number, std::string_view command) {
        REQUIRE(running(s));
        GameEvent e;
        e.kind = EventKind::SequenceMessage;
        e.a = number;
        e.text = std::string(command);
        push(e);
    }
    // ---------------------------------------------------------------- Rückholung und Fang
    int zone_count(RetrievalAction a, std::string_view note) const {
        int n = 0;
        for (const GameEvent& e : zones) n += e.a == static_cast<int32_t>(a) && files::iequals(e.text, note) ? 1 : 0;
        return n;
    }
    void call_retrieval() {
        REQUIRE(zone_count(RetrievalAction::Activate, kC1m5NodeRDoor) > 0);
        push(EventKind::RetrievalState, kNoUnit, 0, static_cast<int32_t>(RetrievalZoneState::Ready));
        push(EventKind::RetrievalCalled, lt);
    }
    void board(UnitId unit) {
        REQUIRE(zone_count(RetrievalAction::Unlock, kC1m5NodeRDoor) > 0);
        if (Unit* u = host.units_.find(unit)) u->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, unit, 0);
    }
    // Fang mit dem Fanggerät (0x91d an den Bug), dann abgeholt (0x91f der Klasse 0xba an die Mission).
    void capture(UnitId bug) {
        const Unit* u = host.units_.find(bug);
        REQUIRE(u != nullptr);
        const int32_t type = static_cast<int32_t>(u->type);
        push(EventKind::BugCaptured, bug, type, 0, lt);
        push(EventKind::CaptureCollected, bug, type);
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    int count_signal(std::string_view text, int32_t a = -1000) const {
        int n = 0;
        for (const GameEvent& e : signals) n += e.text == text && (a == -1000 || e.a == a) ? 1 : 0;
        return n;
    }
    int hoppers() const {
        int n = 0;
        host.units_.for_each([&](const Unit& u) { n += u.type == 0x13 && u.alive() ? 1 : 0; });
        return n;
    }
    UnitId first_hopper() const {
        UnitId id = kNoUnit;
        host.units_.for_each([&](const Unit& u) {
            if (id == kNoUnit && u.type == 0x13 && u.alive()) id = u.id;
        });
        return id;
    }
    // Landung, Ende der Sequenzen Initialise und DropShip, SS1, SS2, Ende ss2, SS4: Ziel 3.
    void to_objective3() {
        push(EventKind::DropshipLanded);
        end_sequence(C1m5Sequence::Initialise);
        end_sequence(C1m5Sequence::DropShip);
        node("SS1", lt);
        node("SS2", lt);
        end_sequence(C1m5Sequence::Ss2);
        node("SS4", lt);
    }
};

// Weg zum Sieg nur mit Ereignissen des Spiels (Bericht: Weg des Spielers).
void play_to_win(Run& r) {
    const C1m5Values& v = c1m5_values();
    r.push(EventKind::DropshipLanded);
    r.push(EventKind::DropshipLanded, 999);  // das Landungsschiff der Sequenz meldet auch: zählt nicht
    CHECK_EQ(static_cast<int>(r.host.music.size()), 1);
    CHECK_EQ(r.host.music.back(), v.battle_music);
    CHECK_EQ(r.script.state(), 1);
    r.seconds(8.2);
    CHECK_EQ(r.script.state(), 2);
    r.push(EventKind::DropshipDone, 999);
    CHECK_EQ(r.count("Dropship complete!"), 1);
    r.end_sequence(C1m5Sequence::Initialise);
    r.end_sequence(C1m5Sequence::DropShip);
    CHECK(!r.script.busy());
    // Fort Smith (SS1), Pioniere (SS2, Sequenz ss2 mit Pionier und Kapsel, EngineerTalk).
    r.node("SS1", r.lt);
    CHECK_EQ(r.count("[c1m5] Unit entering Fort Smith!"), 1);
    CHECK_EQ(r.script.objective(), 1);
    CHECK_EQ(r.host.objective_lines.back(), 0x2a8);
    CHECK_EQ(r.hole_messages(3, kC1HoleWake), 1);
    CHECK_EQ(r.hole_messages(3, kC1HoleActivate), 1);
    r.push(EventKind::DialogueFinished, kNoUnit, 0);
    r.node("SS2", r.lt);
    REQUIRE(r.running(C1m5Sequence::Ss2));
    CHECK_EQ(r.started(C1m5Sequence::Ss2)->unit, r.script.engineer(0));
    CHECK_EQ(r.started(C1m5Sequence::Ss2)->other, r.script.capsule());
    CHECK_EQ(r.started(C1m5Sequence::Ss2)->b, game::kSequenceCamera);
    r.message(C1m5Sequence::Ss2, kC1m5MsgEngineerTalk, kC1m5CmdEngineerTalk);
    CHECK_EQ(r.host.dialogues.back(), 1);
    r.end_sequence(C1m5Sequence::Ss2);
    // Fackel (SS3, Sequenz ss3 mit Rate 2).
    r.node("SS3", r.lt);
    REQUIRE(r.running(C1m5Sequence::Ss3));
    REQUIRE(!r.rates.empty());
    CHECK_EQ(r.rates.back().a, static_cast<int32_t>(C1m5Sequence::Ss3));
    CHECK_EQ(r.rates.back().value, v.flare_rate);
    r.end_sequence(C1m5Sequence::Ss3);
    // Familie (SS4): ein Bug in 10 m hält sie zurück, bis er tot ist.
    Unit bug;
    bug.side = Side::Computer;
    bug.kind = game::units::UnitKind::Bug;
    bug.type = static_cast<game::units::TypeId>(0x10);
    bug.place(r.host.nodes["SS4"] + vec3{6.0f, 0.0f, 0.0f}, 0);
    const UnitId b = r.host.units_.add(bug);
    r.node("SS4", r.lt);
    CHECK_EQ(r.script.objective(), 3);
    CHECK_EQ(r.host.objective_lines.back(), 0x2aa);
    r.step(5);
    CHECK(!r.script.family_found());
    r.killed(b);
    CHECK(r.script.family_found());
    CHECK_EQ(r.count("[c1m5] Unit entering SS4 (found family)!"), 1);
    CHECK_EQ(r.host.dialogues.back(), 2);
    CHECK_EQ(r.host.last_def.unknown_10, 0x92);  // zweite Zeile des Dialogs
    CHECK_EQ(r.script.objective(), 4);
    CHECK_EQ(r.host.objective_lines.back(), 0x2ab);
    CHECK_EQ(r.script.state(), 6);
    CHECK_EQ(r.hoppers(), 3);
    REQUIRE(r.running(C1m5Sequence::Ss4));
    CHECK_EQ(r.started(C1m5Sequence::Ss4)->unit, r.script.engineer(0));
    CHECK_EQ(r.started(C1m5Sequence::Ss4)->other, r.script.civilian());
    // Hopper gefangen: erst BugCaptured (0x91d, wertet das Skript nicht aus), dann abgeholt (0x91f): Ziel 5, 10 s
    // später Ziel 6 mit Dialog und aktiver Zone RDoor.
    const UnitId hopper = r.first_hopper();
    REQUIRE(hopper != kNoUnit);
    r.push(EventKind::BugCaptured, hopper, 0x13, 0, r.lt);
    CHECK_EQ(r.script.objective(), 4);
    r.push(EventKind::CaptureCollected, hopper, 0x13);
    CHECK_EQ(r.script.objective(), 5);
    r.seconds(9.8);
    CHECK_EQ(r.script.objective(), 5);
    r.seconds(0.4);
    CHECK_EQ(r.script.objective(), 6);
    CHECK_EQ(r.host.objective_lines.back(), 0x2ad);
    CHECK_EQ(r.host.dialogues.back(), 3);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, kC1m5NodeRDoor), 1);
    // 60 s nach dem letzten Nullen von +0x04: Zone CDoor aktiv, frei, Sequenz ss4 läuft mit Rate 1 weiter; das
    // Zivilschiff landet (CivsShipLand), die Sequenz endet.
    r.seconds(50.5);
    CHECK_EQ(r.script.state(), 7);
    CHECK_EQ(r.zone_count(RetrievalAction::Activate, kC1m5NodeCDoor), 1);
    REQUIRE(!r.rates.empty());
    CHECK_EQ(r.rates.back().a, static_cast<int32_t>(C1m5Sequence::Ss4));
    CHECK_EQ(r.rates.back().value, v.civil_ship_rate);
    r.message(C1m5Sequence::Ss4, kC1m5MsgCivsShipLand, kC1m5CmdCivsShipLand);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, kC1m5NodeCDoor), 1);
    r.end_sequence(C1m5Sequence::Ss4);
    CHECK_EQ(r.zone_count(RetrievalAction::Deactivate, kC1m5NodeCDoor), 1);
    // Rückholung: Ruf frei, Ruf, Ret-in (zweiter Klick ohne Wirkung), Boot gelandet, Ende von Ret-in öffnet RDoor.
    r.call_retrieval();
    CHECK_EQ(r.count("C1M5: called for retrieval boat"), 1);
    CHECK_EQ(r.script.objective(), 7);
    REQUIRE(r.running(C1m5Sequence::RetIn));
    CHECK_EQ(r.started(C1m5Sequence::RetIn)->b, 0);
    r.push(EventKind::RetrievalCalled, r.lt);
    CHECK_EQ(r.start_count(C1m5Sequence::RetIn), 1);
    CHECK_EQ(r.count("C1M5: called for retrieval boat"), 1);
    {
        GameEvent boat;
        boat.kind = EventKind::RetrievalBoatLanded;
        boat.pos = r.script.zone(0).pos;
        r.push(boat);
    }
    r.end_sequence(C1m5Sequence::RetIn);
    CHECK_EQ(r.zone_count(RetrievalAction::Unlock, kC1m5NodeRDoor), 1);
    r.push(EventKind::RetrievalState, kNoUnit, 0, static_cast<int32_t>(RetrievalZoneState::Open));
    r.board(r.trooper);
    r.step(3);
    CHECK_EQ(r.count("Unit entering R-Zone: Ret boat out!"), 0);
    r.board(r.lt);
    CHECK_EQ(r.count("Unit entering R-Zone: Ret boat out!"), 1);
    CHECK_EQ(r.host.music.back(), v.victory_music);
    REQUIRE(r.started(C1m5Sequence::RetOut) != nullptr);
    CHECK_EQ(r.started(C1m5Sequence::RetOut)->b, game::kSequenceCamera);
    CHECK_EQ(r.script.state(), 12);
    r.seconds(9.8);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.4);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.script.state(), 2);
    CHECK_EQ(r.host.status_.result_line, -1);
    r.end_sequence(C1m5Sequence::RetOut);
}

}  // namespace

TEST("mission: C1M5 Fabrik und Create legen Pioniere, Familie, Kapsel, Sequenzen, Zonen und Symbole an") {
    std::unique_ptr<MissionScript> s = make_c1m5();
    REQUIRE(s != nullptr);
    CHECK(s->name() == "C1M5");
    Run r;
    const C1m5Values& v = c1m5_values();
    REQUIRE(r.host.lines.size() >= 2u);
    CHECK_EQ(r.host.lines[0], std::string("C1M5: Mission Created - Objectives are LOCATE_JOE_SMITH,LOCATE_ENGINEER,"
                                          "LOCATE_FAMILY,CAPTURE_HOPPER,GOTO_RZONE,FINISHED_MISSION,"));
    CHECK_EQ(r.host.lines[1], std::string("C1M5: Mission Created - SS are Dropship SS2,SS3,SS4,Ret-in,Ret-out"));
    // Sechs Objekte wie 0x4b7dc0: drei Pioniere, Zivilistin, Kind bei z = -100, Kapsel bei z = -300.
    REQUIRE(r.host.spawns.size() == 6u);
    const int types[] = {0x74, 0x74, 0x74, 0x6f, 0x8e, 0x24};
    for (size_t i = 0; i < 6; ++i) {
        CHECK_EQ(static_cast<int>(r.host.spawns[i].type), types[i]);
        CHECK(r.host.spawns[i].side == Side::Human);
        CHECK_EQ(r.host.spawns[i].position.z, i == 5 ? v.capsule_depth : v.object_depth);
    }
    CHECK(r.script.engineer(2) != kNoUnit);
    CHECK(r.script.capsule() != kNoUnit);
    // Pioniere und Familie verborgen und nicht wählbar bis zu ihrer Sequenz (im Original unter der Karte).
    for (const UnitId id :
         {r.script.engineer(0), r.script.engineer(1), r.script.engineer(2), r.script.civilian(), r.script.child()}) {
        const Unit* u = r.host.units_.find(id);
        REQUIRE(u != nullptr);
        CHECK(u->has(game::units::UnitHidden));
        CHECK(u->has(game::units::UnitNoSelect));
    }
    // Die Kapsel ist sichtbar (Initialise stellt sie an "PodDoor_B") und nimmt keinen Schaden.
    const Unit* pod = r.host.units_.find(r.script.capsule());
    REQUIRE(pod != nullptr);
    CHECK(!pod->has(game::units::UnitHidden));
    CHECK(pod->has(game::units::UnitInvulnerable));
    // Sequenzen Initialise (Darsteller: die Kapsel) und DropShip (Kamera), Pfade aus der Tabelle.
    REQUIRE(r.starts.size() == 2u);
    CHECK_EQ(r.starts[0].a, static_cast<int32_t>(C1m5Sequence::Initialise));
    CHECK_EQ(r.starts[0].unit, r.script.capsule());
    CHECK_EQ(r.starts[0].b, 0);
    CHECK_EQ(r.starts[1].a, static_cast<int32_t>(C1m5Sequence::DropShip));
    CHECK_EQ(r.starts[1].b, game::kSequenceCamera);
    for (const GameEvent& e : r.starts) CHECK_EQ(e.text, std::string(c1m5_sequences()[static_cast<size_t>(e.a)].path));
    // Zwei Zonen an den Türen: RDoor Rückholzone (Schalter 1), CDoor 0x80.
    REQUIRE(r.zones.size() == 2u);
    CHECK_EQ(r.zones[0].a, static_cast<int32_t>(RetrievalAction::Create));
    CHECK_EQ(r.zones[0].text, std::string(kC1m5NodeRDoor));
    CHECK_EQ(r.zones[0].b, static_cast<int32_t>(kC1m5ZoneRetrieval));
    CHECK_EQ(r.zones[1].text, std::string(kC1m5NodeCDoor));
    CHECK_EQ(r.zones[1].b, static_cast<int32_t>(kC1m5ZoneFlag80));
    CHECK_EQ(r.hole_messages(2, kC1HoleImmune), 1);
    CHECK_EQ(r.count_signal(kSignalC1m5Icon), 4);
    REQUIRE(r.host.effects.size() == 1u);
    CHECK_EQ(r.host.effects[0], v.ambient_effect);
    CHECK_EQ(r.host.objective_lines.back(), 0x2a7);
    CHECK(r.script.busy());
    // Die übrigen vier Töne im Abstand von 0,47 s.
    r.seconds(2.5);
    CHECK_EQ(r.script.ambient_started(), 5);
    CHECK_EQ(static_cast<int>(r.host.effects.size()), 5);
    CHECK(r.script.debug_state().find("c1m5_pioniere:") != std::string::npos);
    CHECK(r.script.debug_state().find("c1m5_landung: 0") != std::string::npos);
    CHECK_EQ(r.count_signal("launch_v"), 0);
    CHECK_EQ(r.count_signal("c1m5_sse_start"), 0);
    CHECK_EQ(r.count_signal("c1m5_zone"), 0);
}

TEST("mission: C1M5 Knoten sperren, solange eine Sequenz läuft; Pioniere lösen SS3 und SS4 nicht aus") {
    Run r;
    r.node("SS1", r.lt);  // Landungsschiff läuft noch (+0x88)
    CHECK_EQ(r.count("[c1m5] Unit entering Fort Smith!"), 0);
    r.end_sequence(C1m5Sequence::DropShip);
    CHECK(!r.script.busy());
    // SS2 ohne SS1: holt SS1 nach (Symbol), Sequenz ss2 mit Pionier und Kapsel.
    r.node("SS2", r.trooper);
    CHECK_EQ(r.count("[c1m5] Unit entering SS2 (found engineers) !"), 1);
    CHECK_EQ(r.script.objective(), 2);
    REQUIRE(r.running(C1m5Sequence::Ss2));
    // SS4 während ss2: nichts; Pionier nach dem Ende: nichts; Soldat: Ziel 3.
    r.node("SS4", r.lt);
    CHECK_EQ(r.script.objective(), 2);
    r.message(C1m5Sequence::Ss2, kC1m5MsgEngineerTalk, kC1m5CmdEngineerTalk);
    CHECK_EQ(r.host.dialogues.back(), 1);
    r.end_sequence(C1m5Sequence::Ss2);
    CHECK((r.script.bits() & kC1m5BitSs2Ended) != 0);
    r.node("SS4", r.script.engineer(0));
    CHECK_EQ(r.script.objective(), 2);
    // SS3: Fackel (Sequenz ss3 mit Rate 2, Ton 0x94), sperrt danach SS4 bis zu ihrem Ende.
    r.node("SS3", r.lt);
    CHECK_EQ(r.count("[c1m5] Unit entering SS3 (see flare)!"), 1);
    CHECK_EQ(r.host.effects.back(), c1m5_values().flare_effect);
    REQUIRE(!r.rates.empty());
    CHECK_EQ(r.rates.back().value, 2.0f);
    r.node("SS4", r.lt);
    CHECK_EQ(r.script.objective(), 2);
    r.end_sequence(C1m5Sequence::Ss3);
    // Ziel 3 (Zeile 0x2aa); ohne Bug am Knoten findet das Skript die Familie im selben Bild (Ziel 4).
    r.node("SS4", r.lt);
    CHECK(std::find(r.host.objective_lines.begin(), r.host.objective_lines.end(), 0x2aa) !=
          r.host.objective_lines.end());
    CHECK(r.script.family_found());
    CHECK_EQ(r.script.objective(), 4);
}

TEST("mission: C1M5 Pioniere und Familie erscheinen mit ihren Sequenzen und hängen an deren Einträgen") {
    Run r;
    r.end_sequence(C1m5Sequence::DropShip);
    r.node("SS2", r.lt);
    const std::array<UnitId, kC1m5ActorCount> ids = {r.script.engineer(0), r.script.engineer(1), r.script.engineer(2),
                                                     r.script.civilian(), r.script.child()};
    // ss2: nur die drei Pioniere (Index 0 bis 2); die Familie bleibt verborgen.
    // Eigene Art (13.73), dazu bis zur Integration von Welle 10 die alte Marke mit denselben Feldern.
    CHECK_EQ(r.count_signal(kSignalC1m5SseAttach, static_cast<int32_t>(C1m5Sequence::Ss2)), 3);
    CHECK_EQ(r.bound(EventKind::SequenceAttach, C1m5Sequence::Ss2).size(), 3u);
    for (int i = 0; i < kC1m5ActorCount; ++i)
        CHECK_EQ(r.host.units_.find(ids[static_cast<size_t>(i)])->has(game::units::UnitHidden),
                 i >= kC1m5EngineerCount);
    r.end_sequence(C1m5Sequence::Ss2);
    // ss4: alle fünf, in der Reihenfolge Eng01..Eng03, Civilian01, Civilian02.
    r.node("SS4", r.lt);
    r.step();
    REQUIRE(r.script.family_found());
    CHECK_EQ(r.count_signal(kSignalC1m5SseAttach, static_cast<int32_t>(C1m5Sequence::Ss4)), kC1m5ActorCount);
    const std::vector<GameEvent> ss4 = r.bound(EventKind::SequenceAttach, C1m5Sequence::Ss4);
    REQUIRE(ss4.size() == static_cast<size_t>(kC1m5ActorCount));
    for (const GameEvent& e : ss4) {
        REQUIRE(e.b >= 0 && e.b < kC1m5ActorCount);
        CHECK_EQ(e.unit, ids[static_cast<size_t>(e.b)]);
        CHECK(!r.host.units_.find(e.unit)->has(game::units::UnitHidden));
    }
    // Das Entfernen an Bord des Zivilschiffs ("DestroyUnit") ist Sache der Sequenzklasse, nicht des Skripts.
    r.end_sequence(C1m5Sequence::Ss4);
    for (const UnitId id : ids) CHECK(r.host.units_.find(id) != nullptr);
    CHECK(r.host.removed.empty());
}

TEST("mission: C1M5 Ablauf von Fort Smith bis Mission completed (Won) nur mit Ereignissen des Spiels") {
    Run r;
    play_to_win(r);
    for (const GameEvent& e : r.starts) {
        REQUIRE(e.a >= 0 && e.a < kC1m5SequenceCount);
        CHECK_EQ(e.text, std::string(c1m5_sequences()[static_cast<size_t>(e.a)].path));
    }
    for (const GameEvent& e : r.zones) CHECK(e.text == kC1m5NodeRDoor || e.text == kC1m5NodeCDoor);
    CHECK(r.script.debug_state().find("c1m5_landung: 1") != std::string::npos);
    CHECK(r.script.debug_state().find("an_bord 2") != std::string::npos);
}

TEST("mission: C1M5 alte Marken je Level und BugCaptured wirken nicht mehr") {
    Run r;
    r.signal("c1m5_dropship_landed");
    r.signal("c1m5_sse_end", static_cast<int32_t>(C1m5Sequence::DropShip));
    r.signal("sequence_end", static_cast<int32_t>(C1m5Sequence::DropShip));
    CHECK(r.host.music.empty());
    CHECK(r.script.busy());
    CHECK_EQ(r.script.state(), 0);
    r.to_objective3();
    r.step();
    REQUIRE(r.script.objective() == 4);
    const UnitId hopper = r.first_hopper();
    REQUIRE(hopper != kNoUnit);
    r.signal("c1m5_captured", 0x13, hopper);
    r.push(EventKind::BugCaptured, hopper, 0x13, 0, r.lt);
    r.step(3);
    CHECK_EQ(r.script.objective(), 4);
    // Ein abgeholter Bug eines anderen Typs zählt nicht; der Hopper schon.
    r.push(EventKind::CaptureCollected, hopper, 0x10);
    CHECK_EQ(r.script.objective(), 4);
    r.capture(hopper);
    CHECK_EQ(r.script.objective(), 5);
    r.signal("c1m5_call_retrieval");
    r.signal("call_retrieval");
    CHECK(r.started(C1m5Sequence::RetIn) == nullptr);
    // Die Befehle der Sequenzen gelten auch über den Text (a = 0).
    Run t;
    t.end_sequence(C1m5Sequence::DropShip);
    t.node("SS2", t.lt);
    t.message(C1m5Sequence::Ss2, 0, kC1m5CmdEngineerTalk);
    CHECK_EQ(t.host.dialogues.back(), 1);
}

TEST("mission: C1M5 ohne Fanggerät endet der Tod eines Terraners sofort verloren (ORIGINAL)") {
    // +0x04 beginnt bei 10, Fall 11 wartet auf mehr als 5 s: die Niederlage kommt im selben Bild. Auch der Tod eines
    // Pioniers zählt (0x91a für jeden Terraner).
    Run r(false);
    r.killed(r.script.engineer(1));
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK((r.script.bits() & kC1m5BitNoCapture) != 0);
    CHECK(r.script.debug_state().find("c1m5_grund: 688") != std::string::npos);  // 0x2b0
    CHECK_EQ(r.host.status_.result_line, 0x2b0);
    CHECK_EQ(r.count_signal(kSignalC1m5SseDetach, static_cast<int32_t>(C1m5Sequence::Ss2)), 1);
    CHECK_EQ(r.bound(EventKind::SequenceDetach, C1m5Sequence::Ss2).size(), 1u);
}

TEST("mission: C1M5 mit Fanggerät kein Verlust, nach dem Fang zählt es nicht mehr; Hopper kommen nach") {
    Run r(true);
    r.killed(r.trooper);
    CHECK(r.host.outcome == MissionOutcome::Running);
    CHECK_EQ(r.host.status_.result_line, -1);
    // Der Leutnant selbst trägt das Gerät: stirbt er, prüft das Skript die übrigen (keine) -> verloren. Nach dem Fang
    // nicht mehr.
    Run r2(true);
    r2.push(EventKind::CaptureCollected, kNoUnit, 0x13);
    r2.killed(r2.lt);
    CHECK(r2.host.outcome == MissionOutcome::Running);
    Run r3(true);
    r3.killed(r3.lt);
    r3.step();
    CHECK(r3.host.outcome == MissionOutcome::Lost);
    // Nur die ersten sechs Plätze zählen (+0x1f4 bis +0x208): ein Fanggerät auf Platz 42 (dem siebten) hilft nicht.
    Run r5(false);
    Unit far;
    far.side = Side::Human;
    far.flags = game::units::UnitStrikeTeam;
    far.platoon_slot = 42;
    far.weapons[1].type = static_cast<game::units::TypeId>(0xbb);
    r5.host.units_.add(far);
    Unit near6 = far;
    near6.platoon_slot = 41;
    Run r6(false);
    r6.host.units_.add(near6);
    r5.killed(r5.trooper);
    CHECK(r5.host.outcome == MissionOutcome::Lost);
    r6.killed(r6.trooper);
    CHECK(r6.host.outcome == MissionOutcome::Running);
    // Ein getöteter Hopper (0x91c, Typ 0x13) wird ersetzt: neuer Hopper bei (192, 484) in 250 bis 349 m Höhe.
    Run r4(true);
    r4.to_objective3();
    r4.step();
    REQUIRE(r4.script.family_found());
    REQUIRE(r4.hoppers() == 3);
    r4.killed(r4.first_hopper());
    CHECK_EQ(r4.hoppers(), 3);
    const SpawnRequest& last = r4.host.spawns.back();
    CHECK_EQ(static_cast<int>(last.type), 0x13);
    CHECK(last.side == Side::Computer);
    CHECK_EQ(last.position.x, 192.0f);
    CHECK_EQ(last.position.y, 484.0f);
    CHECK(last.position.z >= 250.0f && last.position.z < 350.0f);
}

TEST("mission: C1M5 Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    for (const C1m5Dialogue& d : c1m5_dialogues()) {
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
        const uint32_t end = d.address + static_cast<uint32_t>(d.lines) * 12;
        CHECK_EQ(exe.i32(end), -1);
        CHECK_EQ(exe.i32(end + 4), -1);
        CHECK_EQ(exe.i32(end + 8), 0);
    }
    for (const C1m5SequenceFile& s : c1m5_sequences()) CHECK_EQ(exe.cstring(s.address), std::string(s.path));
    for (size_t i = 0; i < c1m5_engineers().size(); ++i) {
        const C1m5Engineer& e = c1m5_engineers()[i];
        CHECK_EQ(e.pointer_address, 0x56eda4u + static_cast<uint32_t>(i) * 4);
        CHECK_EQ(exe.u32(e.pointer_address), e.name_address);
        CHECK_EQ(exe.cstring(e.name_address), std::string(e.entry));
    }
    const C1m5Values& v = c1m5_values();
    const auto point = [&](const C1m5Point& p) {
        CHECK_EQ(exe.f32(p.address + 0), p.pos.x);
        CHECK_EQ(exe.f32(p.address + 4), p.pos.y);
        CHECK_EQ(exe.f32(p.address + 8), p.pos.z);
    };
    for (size_t i = 0; i < c1m5_ambient_points().size(); ++i) {
        CHECK_EQ(c1m5_ambient_points()[i].address, 0x56edb0u + static_cast<uint32_t>(i) * 12);
        point(c1m5_ambient_points()[i]);
    }
    point(v.icon_ss1);
    point(v.icon_ss2);
    point(v.marker);
    CHECK_EQ(exe.f32(0x55c850), v.sound_interval);
    CHECK_EQ(exe.f32(0x55c4e4), v.ss2_reset_seconds);
    CHECK_EQ(exe.f32(0x55c380), v.dropship_seconds);
    CHECK_EQ(exe.f32(0x55c550), v.civil_ship_seconds);
    CHECK_EQ(exe.f32(0x55c3ec), v.objective5_seconds);
    CHECK_EQ(exe.f32(0x55c344), v.fail_seconds);
    CHECK_EQ(exe.f32(0x55c484), v.hopper_height);
    const uint32_t level = 0x596478 + 7 * 200;
    CHECK_EQ(exe.i32(level), kScriptClassC1M5);
    CHECK_EQ(exe.cstring(exe.u32(level + 4)), std::string("C1M5"));
    CHECK_EQ(exe.i32(level + 0x74), v.battle_music);
    const auto le = [](uint32_t x) {
        return std::vector<uint8_t>{static_cast<uint8_t>(x), static_cast<uint8_t>(x >> 8),
                                    static_cast<uint8_t>(x >> 16), static_cast<uint8_t>(x >> 24)};
    };
    const auto f2u = [](float f) {
        uint32_t u = 0;
        std::memcpy(&u, &f, 4);
        return u;
    };
    const auto has = [&](uint32_t at, size_t size, std::vector<uint8_t> pattern) {
        const auto code = exe.bytes(at, size);
        return code.size() == size &&
               std::search(code.begin(), code.end(), pattern.begin(), pattern.end()) != code.end();
    };
    const auto with = [&](std::vector<uint8_t> head, uint32_t x) {
        for (uint8_t b : le(x)) head.push_back(b);
        return head;
    };
    // fn_4b6d20 (4147 Byte).
    constexpr uint32_t kMain = 0x4b6d20, kMainSize = 4147;
    CHECK(has(kMain, kMainSize, with({0x68}, static_cast<uint32_t>(v.objective_base))));
    CHECK(has(kMain, kMainSize, with({0x68}, static_cast<uint32_t>(v.objective_base + 1))));  // Create: 0x2a7
    CHECK(has(kMain, kMainSize, with({0x68}, static_cast<uint32_t>(v.failure_line))));
    CHECK(has(kMain, kMainSize, with({0x68}, static_cast<uint32_t>(v.ambient_effect))));
    CHECK(has(kMain, kMainSize, with({0x68}, static_cast<uint32_t>(v.flare_effect))));
    CHECK(has(kMain, kMainSize, with({0x68}, static_cast<uint32_t>(v.sound_group))));
    CHECK(has(kMain, kMainSize, with({0x68}, f2u(v.family_radius))));
    CHECK(has(kMain, kMainSize, with({0x68}, f2u(v.flare_rate))));
    CHECK(has(kMain, kMainSize, with({0x68}, f2u(v.civil_ship_rate))));
    CHECK(has(kMain, kMainSize, with({0xc7, 0x46, 0x04}, f2u(v.fail_start))));             // mov [esi+4], 10.0
    CHECK(has(kMain, kMainSize, {0x83, 0x7c, 0x24, 0x50, 0x13}));                          // cmp [esp+0x50], 0x13
    CHECK(has(kMain, kMainSize, with({0x81, 0x7b, 0x1c}, static_cast<uint32_t>(0x74))) ||  // cmp [ebx+0x1c], 0x74
          has(kMain, kMainSize, {0x83, 0x7b, 0x1c, 0x74}));
    CHECK(has(kMain, kMainSize, with({0x3d}, static_cast<uint32_t>(v.capture_first))));               // cmp eax, 0xba
    CHECK(has(kMain, kMainSize, with({0x3d}, static_cast<uint32_t>(v.capture_last))));                // cmp eax, 0xbb
    CHECK(has(kMain, kMainSize, with({0x3d}, 0x1f4u + static_cast<uint32_t>(v.capture_slots) * 4)));  // cmp eax, 0x20c
    // Verteiler: add eax, -0x91f (0xfffff6e1) vor der Bytetabelle 0x4b7da0; deren Eintrag 0 (0x91f, abgeholt) führt
    // zum Fall mit cmp [esp+0x50], 0x13, Eintrag 9 (0x928) zur Rückholung; 0x91d liegt vor der Tabelle.
    CHECK(has(kMain, kMainSize, with({0x05}, 0xfffff6e1u)));
    const auto table = exe.bytes(0x4b7da0, 23);
    REQUIRE(table.size() == 23u);
    CHECK_EQ(static_cast<int>(table[0]), 0);
    CHECK_EQ(static_cast<int>(table[0x928 - 0x91f]), 1);
    // dispatch_113_create_6_objects_4b7dc0 (619 Byte) und dispatch_113_computer_4b80b0 (198 Byte).
    for (const int t : {v.engineer_type, v.civilian_type, v.child_type, v.capsule_type})
        CHECK(has(0x4b7dc0, 619, le(static_cast<uint32_t>(t))));
    CHECK(has(0x4b7dc0, 619, le(f2u(v.object_depth))));
    CHECK(has(0x4b7dc0, 619, le(f2u(v.capsule_depth))));
    CHECK(has(0x4b80b0, 198, le(f2u(v.hopper_position.x))));
    CHECK(has(0x4b80b0, 198, le(f2u(v.hopper_position.y))));
    CHECK(has(0x4b80b0, 198, le(static_cast<uint32_t>(v.hopper_type))));
    // Notizen und Logmarken.
    const std::pair<uint32_t, std::string_view> notes[] = {
        {0x5690b8, kC1m5NodeSs1},   {0x56ddb8, kC1m5NodeSs2},   {0x56dd80, kC1m5NodeSs3}, {0x56dd68, kC1m5NodeSs4},
        {0x56ef7c, kC1m5NodeRDoor}, {0x56ef74, kC1m5NodeCDoor}, {0x56ee9c, kC1m5Flare},
    };
    for (const auto& [addr, text] : notes) CHECK_EQ(exe.cstring(addr), std::string(text));
    const std::pair<uint32_t, const char*> logs[] = {
        {0x56f090,
         "C1M5: Mission Created - Objectives are LOCATE_JOE_SMITH,LOCATE_ENGINEER,LOCATE_FAMILY,"
         "CAPTURE_HOPPER,GOTO_RZONE,FINISHED_MISSION,\n"},
        {0x56f04c, "C1M5: Mission Created - SS are Dropship SS2,SS3,SS4,Ret-in,Ret-out\n"},
        {0x56f114, "C1M5: Mission Destroyed\n"},
        {0x56eefc, "[c1m5] Unit entering Fort Smith!\n"},
        {0x56eecc, "[c1m5] Unit entering SS2 (found engineers) !\n"},
        {0x56eea4, "[c1m5] Unit entering SS3 (see flare)!\n"},
        {0x56ef48, "[c1m5] Unit entering SS4 (found family)!\n"},
        {0x56ef20, "Unit entering R-Zone: Ret boat out!\n"},
        {0x56ee78, "C1M5: called for retrieval boat\n"},
        {0x56dd54, "Dropship complete!\n"},
    };
    for (const auto& [addr, text] : logs) CHECK_EQ(exe.cstring(addr), std::string(text));
}

TEST("mission: C1M5 Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C1m5Values& v = c1m5_values();
    // Gezeigt werden die Ziele 0 bis 4 und 6; Ziel 5 und 7 zeigt das Skript nicht (Zeile 5 ist leer).
    for (const int n : {0, 1, 2, 3, 4, 6, 7}) CHECK(!loc->line(v.objective_base, n).empty());
    CHECK(loc->line(v.objective_base, 5).empty());
    CHECK(!loc->line(v.failure_line).empty());
}

TEST("mission: C1M5 Sequenzen stehen unter export/sse, Kamera wie in der Datei, Befehle und Pioniere") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const C1m5SequenceFile& s : c1m5_sequences()) {
        CHECK(files::iequals(s.path.substr(0, 11), "Export/SSE/"));
        CHECK(fs.exists(s.path));
        const auto text = fs.read_text(s.path);
        REQUIRE(text.has_value());
        CHECK_EQ(test_c1m45::sse_camera_on(*text), s.camera);
    }
    const auto ss2 = fs.read_text(c1m5_sequences()[static_cast<size_t>(C1m5Sequence::Ss2)].path);
    const auto ss3 = fs.read_text(c1m5_sequences()[static_cast<size_t>(C1m5Sequence::Ss3)].path);
    const auto ss4 = fs.read_text(c1m5_sequences()[static_cast<size_t>(C1m5Sequence::Ss4)].path);
    REQUIRE(ss2.has_value());
    REQUIRE(ss3.has_value());
    REQUIRE(ss4.has_value());
    CHECK(ss2->find("\"ssc1m5ss2Task\" \"" + std::string(kC1m5CmdEngineerTalk) + "\"") != std::string::npos);
    CHECK(ss4->find("\"ssc1m5ss4Task\" \"" + std::string(kC1m5CmdCivsShipLand) + "\"") != std::string::npos);
    for (const C1m5Engineer& e : c1m5_engineers())
        CHECK(ss2->find("Name=" + std::string(e.entry)) != std::string::npos);
    CHECK(ss3->find("Name=" + std::string(kC1m5Flare)) != std::string::npos);
    // Die Einträge, an die das Skript die Darsteller hängt, stehen in ss4 (und Eng01..Eng03 in ss2).
    for (const std::string_view entry : {"Eng01", "Eng02", "Eng03", "Civilian01", "Civilian02"})
        CHECK(ss4->find("Name=" + std::string(entry)) != std::string::npos);
}

TEST("mission: C1M5 Knoten und Zonen im Wegnetz von c1m5, Sieg mit dem echten Wegnetz") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m5");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    // Jeder Knoten, auf den das Skript hört, löst aus (Bit 25) und ist Saatknoten seiner Region.
    for (const std::string_view note : {kC1m5NodeSs1, kC1m5NodeSs2, kC1m5NodeSs3, kC1m5NodeSs4}) {
        int found = 0;
        mesh.for_each_by_note(note, [&](nav::NodeIndex n) {
            ++found;
            CHECK((mesh.node(n).flags & MissionController::kTriggerNodeFlag) != 0);
            const auto r = mesh.region_at(mesh.node(n).pos);
            if (!r) {
                test::fail(__FILE__, __LINE__, "keine Region unter " + std::string(note));
                return true;
            }
            CHECK_EQ(mesh.region(*r).node, n);
            return true;
        });
        CHECK(found >= 1);
    }
    const nav::NodeIndex ss4 = mesh.find_by_note(kC1m5NodeSs4);
    REQUIRE(ss4 != nav::kNoIndex);
    {
        // Zonen RDoor und CDoor mit verschiedenen RZone; ein Soldat in CDoor hält das Zivilschiff auf.
        Run run(true, &mesh);
        for (const UnitId id : {run.lt, run.trooper}) run.host.units_.find(id)->position = mesh.node(ss4).pos;
        REQUIRE(run.script.zone(0).node != nav::kNoIndex);
        REQUIRE(run.script.zone(1).node != nav::kNoIndex);
        CHECK(run.script.zone(0).node != run.script.zone(1).node);
        run.host.units_.find(run.trooper)->position = mesh.node(run.script.zone(1).node).pos;
        run.step();
        CHECK_EQ(run.script.zone(1).count, 1);
        CHECK_EQ(run.script.zone(0).count, 0);
    }
    // Sieg mit dem echten Wegnetz: jede RetrievalZone nennt eine Notiz des Netzes und liegt am Knoten RZone daneben,
    // jedes SequenceStart einen Pfad der Installation.
    Run run(true, &mesh);
    for (const UnitId id : {run.lt, run.trooper}) run.host.units_.find(id)->position = mesh.node(ss4).pos;
    play_to_win(run);
    CHECK(run.host.outcome == MissionOutcome::Won);
    REQUIRE(!run.zones.empty());
    for (const GameEvent& e : run.zones) {
        const nav::NodeIndex door = mesh.find_by_note(e.text);
        REQUIRE(door != nav::kNoIndex);
        bool next_to_rzone = false;
        for (const nav::LinkIndex l : mesh.node(door).links) {
            const nav::NodeIndex o = mesh.link(l).other(door);
            if (files::iequals(mesh.node(o).note, "RZone") && mesh.node(o).pos.x == e.pos.x &&
                mesh.node(o).pos.y == e.pos.y)
                next_to_rzone = true;
        }
        CHECK(next_to_rzone);
    }
    REQUIRE(run.starts.size() == 7u);
    for (const GameEvent& e : run.starts) {
        CHECK(files::iequals(std::string_view(e.text).substr(0, 11), "export/sse/"));
        CHECK(fs.exists(e.text));
    }
}
