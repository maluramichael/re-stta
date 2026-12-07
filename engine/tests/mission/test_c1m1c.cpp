// Tests des Missionsskripts C1M1C (mission/scripts/c1m1c.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Dialogende, Knoten,
// Tod von Bugs und Wanzenloch, BugCaptured und CaptureCollected vom Fanggerät, RetrievalState und UnitRetrieved von der
// Rückholung, SequenceEnded vom Abspieler nach SequenceStart mit derselben Kennung und demselben Pfad, Bewegung, Zeit).
// Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knoten im Wegnetz,
// Bugs in der Platzierung, Pfade der Sequenzen unter export/sse/ und das Kartenobjekt "retBoat" von c1m1c. Paket
// w7-skripte-training, umgestellt auf die gemeinsamen Ereignisse in w8-training (Entscheidung 13.27).
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "game_data/mission_interface.h"
#include "mission/controller.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m1a.h"
#include "mission/scripts/c1m1c.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/terrain_file.h"
#include "world/world.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using game::GameEvent;
using game::units::kNoUnit;
using game::units::OrderKind;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;
using game::units::UnitKind;

namespace {

constexpr double kTick = 1.0 / 30;

class FakeHost final : public ScriptHost {
public:
    game::units::UnitList& units() override { return units_; }
    game::EventQueue& events() override { return events_; }
    MsvcRand& rng() override { return rng_; }
    const LevelEntry& level() const override { return level_; }
    MissionStatus& status() override { return status_; }
    nav::NavMesh* nav() override { return nullptr; }
    world::World* world() override { return world_; }
    uint64_t tick() const override { return events_.tick(); }
    UnitId spawn(const SpawnRequest&) override { return kNoUnit; }
    bool remove(UnitId id) override { return units_.remove(id); }
    std::optional<vec3> node_position(std::string_view note) const override {
        for (const auto& [k, v] : nodes)
            if (files::iequals(k, note)) return v;
        return std::nullopt;
    }
    void show_objective(int line) override { objective_lines.push_back(line); }
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override {
        dialogues.push_back(number);
        dialogue_names.emplace_back(name);
        last_def = def;
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int, std::optional<vec3>) override {}
    void camera_move(vec3, vec3 eye_from, vec3, vec3 eye_to, float seconds) override {
        camera_eyes.push_back(eye_from);
        camera_eyes.push_back(eye_to);
        camera_seconds = seconds;
    }
    void camera_release() override { ++releases; }
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }

    LevelEntry level_{7, "C1M1C"};
    world::World* world_ = nullptr;
    game::units::UnitList units_;
    game::EventQueue events_;
    MsvcRand rng_{1};
    MissionStatus status_;
    std::map<std::string, vec3> nodes;
    std::vector<int> objective_lines;
    std::vector<int> dialogues;
    std::vector<std::string> dialogue_names;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<vec3> camera_eyes;
    float camera_seconds = 0.0f;
    int releases = 0;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
};

const vec3 kRZone{522.1f, 91.5f, 6.8f};

// Vier Soldaten (Platz 0 Leutnant mit Fanggewehr 186, Platz 1 Fanggewehr 187), drei Psycho-Arbeiter, ein Wanzenloch.
struct Run {
    FakeHost host;
    C1m1cScript script;
    std::vector<UnitId> soldiers;
    std::vector<UnitId> workers;
    UnitId bughole = kNoUnit;
    uint64_t tick_no = 0;
    std::vector<GameEvent> seen;  // alle Ereignisse ab Create
    uint64_t cursor = 0;

    explicit Run(bool capture_weapons = true) {
        host.nodes = {{"START", {89.2f, 132.5f, 4.4f}}, {"LZ", {50.6f, 155.9f, 4.4f}}, {"RZone", kRZone}};
        for (int k = 1; k <= 9; ++k)
            host.nodes["loser" + std::to_string(k)] = {44.0f, 120.0f + 3.0f * static_cast<float>(k), 5.4f};
        for (int s = 0; s < 4; ++s) {
            Unit u;
            u.side = Side::Human;
            u.type = 92;
            u.platoon_slot = 36 + s;  // Platz in der .plt (13.24, 13.29)
            u.flags = game::units::UnitStrikeTeam | (s == 0 ? game::units::UnitLeader : 0u);
            u.weapons[0].type = capture_weapons && s < 2 ? static_cast<game::units::TypeId>(186 + s) : 190;
            u.place({100.0f, 100.0f + 10.0f * static_cast<float>(s), 5.0f}, 0);
            soldiers.push_back(host.units_.add(u));
        }
        for (int i = 0; i < 3; ++i) {
            Unit b;
            b.side = Side::Computer;
            b.kind = UnitKind::Bug;
            b.type = 0x1c;
            b.max_speed = 4.0f;
            b.place({400.0f + 10.0f * static_cast<float>(i), 400.0f, 3.0f}, 0);
            workers.push_back(host.units_.add(b));
        }
        Unit h;
        h.side = Side::Computer;
        h.kind = UnitKind::Structure;
        h.type = 34;
        h.place({500.0f, 163.0f, 6.8f}, 0);
        bughole = host.units_.add(h);
        script.create(host);
        collect();
    }
    void collect() {
        host.events_.read(cursor, [&](const GameEvent& e) { seen.push_back(e); });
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
    void finish_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.b = 300 + number;
        e.text = "C1M1C_Dialogue_SS" + std::to_string(number);
        push(e);
    }
    void kill(UnitId id) {
        Unit* u = host.units_.find(id);
        u->flags |= game::units::UnitDead;
        host.events_.push(EventKind::UnitKilled, id, soldiers[0], static_cast<int32_t>(u->type));
        step();
    }
    // Fanggerät (game/weapons, 0x91d): unit = Bug, other = Schütze, a = Typ des Bugs.
    void capture(UnitId bug) {
        host.events_.push(EventKind::BugCaptured, bug, soldiers[0], static_cast<int32_t>(host.units_.find(bug)->type));
        step();
    }
    // Fangschiff holt den Bug ab (0x91f): unit = Bug, a = Typ.
    void collected(UnitId bug) {
        host.events_.push(EventKind::CaptureCollected, bug, kNoUnit, static_cast<int32_t>(host.units_.find(bug)->type));
        step();
    }
    // Rückholung meldet den Zustand der Zone 0 bzw. eine Einheit an Bord.
    void zone_state(RetrievalZoneState s) {
        host.events_.push(EventKind::RetrievalState, kNoUnit, kNoUnit, 0, static_cast<int32_t>(s));
        step();
    }
    void retrieved(UnitId unit) {
        host.events_.push(EventKind::UnitRetrieved, unit, kNoUnit, 0);
        step();
    }
    // Nachricht ohne eigene Art (0x935, 0x939).
    void message(int msg) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(kSignalC1m1cMessage);
        e.a = msg;
        push(e);
    }
    void node(std::string_view note, UnitId unit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = unit;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        push(e);
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    int signals(std::string_view text) const {
        int n = 0;
        for (const GameEvent& e : seen) n += (e.kind == EventKind::ScriptSignal && e.text == text) ? 1 : 0;
        return n;
    }
    const GameEvent* last_signal(std::string_view text) const {
        const GameEvent* r = nullptr;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == text) r = &e;
        return r;
    }
    std::vector<GameEvent> of_kind(EventKind kind) const {
        std::vector<GameEvent> r;
        for (const GameEvent& e : seen)
            if (e.kind == kind) r.push_back(e);
        return r;
    }
    int last_dialogue() const { return host.dialogues.empty() ? 0 : host.dialogues.back(); }
    void start() {
        step();
        seconds(5.1);
        CHECK_EQ(last_dialogue(), 1);
        finish_dialogue(1);
    }
};

// Marken je Level aus Welle 7, die es seit w8-training nicht mehr gibt (13.27).
constexpr std::string_view kOldSignals[] = {"c1m1c_retrieval", "c1m1c_retboat", "c1m1c_result_text"};

}  // namespace

TEST("mission: C1M1C Create: Verliererplätze, Zieltext 0x279, Rückholzone RZone, Psycho-Arbeiter halb so schnell") {
    Run r;
    CHECK_EQ(r.host.lines.at(0), std::string("C1M1C: Create"));
    CHECK_EQ(r.count("C1M1C: Create in game units"), 1);
    CHECK_EQ(r.count("C1M1C: Find Special Units"), 1);
    CHECK_EQ(r.count("C1M1C: Initialise Event icons"), 1);
    REQUIRE(!r.host.objective_lines.empty());
    CHECK_EQ(r.host.objective_lines.front(), 0x279);
    CHECK_NEAR(r.script.losers()[0].y, 123.0f, 1e-4f);
    CHECK_NEAR(r.script.losers()[8].y, 147.0f, 1e-4f);
    CHECK_NEAR(r.script.losers()[9].y, 154.0f, 1e-4f);   // hinter loser9 je 7 m
    CHECK_NEAR(r.script.losers()[17].y, 210.0f, 1e-4f);
    CHECK_NEAR(r.host.units_.find(r.workers[0])->max_speed, 2.0f, 1e-6f);
    REQUIRE(r.host.music.size() == 1u);
    CHECK_EQ(r.host.music[0], 10);
    // table_add_entry_4f2a80(RZone, 1, 0): genau eine Zone, angelegt, nicht aktiv.
    const auto zones = r.of_kind(EventKind::RetrievalZone);
    REQUIRE(zones.size() == 1u);
    CHECK_EQ(zones[0].a, static_cast<int32_t>(RetrievalAction::Create));
    CHECK_EQ(zones[0].b, kC1m1cZoneFlags);
    CHECK_EQ(zones[0].text, std::string("RZone"));
    CHECK_NEAR(zones[0].pos.x, kRZone.x, 1e-4f);
    // Erstes Bild: alle Soldaten an den Start (Verliererplatz + 35 m), Kamerafahrt 25 s, Zustand 1.
    r.step();
    CHECK_EQ(r.script.state(), 1);
    const Unit* s0 = r.host.units_.find(r.soldiers[0]);
    const Unit* s3 = r.host.units_.find(r.soldiers[3]);
    CHECK(s0->order.kind == OrderKind::Move);
    CHECK_NEAR(s0->order.point.x, 79.0f, 1e-4f);
    CHECK_NEAR(s3->order.point.y, 132.0f, 1e-4f);
    CHECK_NEAR(s0->order.facing.x, 1.0f, 1e-6f);
    REQUIRE(r.host.camera_eyes.size() == 2u);
    CHECK_NEAR(r.host.camera_eyes[0].x, 95.656f, 1e-3f);
    CHECK_NEAR(r.host.camera_eyes[1].y, 193.204f, 1e-3f);
    CHECK_NEAR(r.host.camera_seconds, 25.0f, 1e-6f);
    const auto s = make_c1m1c();
    REQUIRE(s != nullptr);
    CHECK(s->name() == std::string_view("C1M1C"));
}

TEST("mission: C1M1C ohne Knoten RZone keine Rückholzone") {
    FakeHost host;
    C1m1cScript script;
    script.create(host);
    uint64_t cursor = 0;
    int zones = 0;
    host.events_.read(cursor, [&](const GameEvent& e) { zones += e.kind == EventKind::RetrievalZone ? 1 : 0; });
    CHECK_EQ(zones, 0);
    CHECK(script.debug_state().find("c1m1c_zone: -") != std::string::npos);
}

TEST("mission: C1M1C Ablauf mit Ereignissen: fangen, abholen, Wanzenloch, Arbeiter, Rückholung, Boot bis zum Sieg") {
    Run r;
    r.start();
    CHECK_EQ(r.count("C1M1C: End dialog C1M1C_Dialogue_SS1 ()"), 1);
    CHECK_EQ(r.host.releases, 1);
    // Erster toter Bug: SS2.
    r.kill(r.workers[0]);
    CHECK_EQ(r.count("C1M1C: Bug unit killed UnitID=5"), 1);
    CHECK_EQ(r.last_dialogue(), 2);
    r.finish_dialogue(2);
    // Fanggerät trifft einen Arbeiter (BugCaptured): SS3, Zieltext 0x27a.
    r.capture(r.workers[1]);
    CHECK_EQ(r.count("C1M1C: Bug unit Captured UnitID=6"), 1);
    CHECK_EQ(r.last_dialogue(), 3);
    CHECK_EQ(r.host.objective_lines.back(), 0x27a);
    CHECK(r.script.captured(r.workers[1]));
    r.finish_dialogue(3);
    // Das Fangschiff holt ihn ab (CaptureCollected): SS9, Zieltext 0x27b, Bit 1. Der Bug bleibt hier in der Liste (ob
    // das Fanggerät ihn entfernt, entscheidet game/weapons); gefangen zählt er nicht als lebender Arbeiter.
    r.collected(r.workers[1]);
    CHECK_EQ(r.count("C1M1C: Bug unit pickup UnitID=6"), 1);
    CHECK_EQ(r.last_dialogue(), 9);
    CHECK_EQ(r.host.objective_lines.back(), 0x27b);
    CHECK((r.script.bits() & kC1m1cBitPickup) != 0u);
    r.finish_dialogue(9);
    // Wanzenloch zerstört (UnitKilled Typ 34), letzter Arbeiter tot.
    r.kill(r.bughole);
    CHECK((r.script.bits() & kC1m1cBitBugholeDestroyed) != 0u);
    r.kill(r.workers[2]);
    CHECK((r.script.bits() & kC1m1cBitWorkersDead) != 0u);
    // Im selben Bild: SS10, Zone aktiv und offen, Symbol an der RZone, Zustand 4, Zieltext 0x277 + 1 + 4.
    CHECK_EQ(r.script.state(), 4);
    CHECK_EQ(r.last_dialogue(), 10);
    CHECK_EQ(r.host.objective_lines.back(), 0x27c);
    const auto zones = r.of_kind(EventKind::RetrievalZone);
    REQUIRE(zones.size() == 3u);
    CHECK_EQ(zones[1].a, static_cast<int32_t>(RetrievalAction::Activate));
    CHECK_EQ(zones[2].a, static_cast<int32_t>(RetrievalAction::Unlock));
    for (const GameEvent& z : zones) CHECK_EQ(z.text, std::string("RZone"));
    const GameEvent* icon = r.last_signal(kSignalC1m1cZoneIcon);
    REQUIRE(icon != nullptr);
    CHECK_NEAR(icon->pos.y, kRZone.y, 1e-4f);
    r.finish_dialogue(10);
    // Die Rückholung meldet die offene Zone; die Soldaten gehen an Bord (UnitRetrieved).
    r.zone_state(RetrievalZoneState::Open);
    CHECK_EQ(r.script.zone_state(), static_cast<int>(RetrievalZoneState::Open));
    for (size_t i = 0; i + 1 < r.soldiers.size(); ++i) r.retrieved(r.soldiers[i]);
    r.seconds(1.0);
    CHECK(std::count(r.host.dialogues.begin(), r.host.dialogues.end(), 11) == 0);
    r.retrieved(r.soldiers.back());
    CHECK_EQ(r.last_dialogue(), 11);
    r.finish_dialogue(11);
    // 10 s nach SS11 die Sequenz des Rückholboots mit Kamera, Zustand 5.
    r.seconds(9.0);
    CHECK(r.of_kind(EventKind::SequenceStart).empty());
    for (int i = 0; i < 60 && r.of_kind(EventKind::SequenceStart).empty(); ++i) r.step();
    const auto starts = r.of_kind(EventKind::SequenceStart);
    REQUIRE(starts.size() == 1u);
    CHECK_EQ(starts[0].a, kC1m1cSequenceRetBoat);
    CHECK_EQ(starts[0].text, std::string(kC1m1cRetSse));
    CHECK_EQ(starts[0].b, game::kSequenceCamera);
    CHECK_EQ(r.script.state(), 5);
    CHECK(r.script.debug_state().find("c1m1c_retboat: nicht gefunden") != std::string::npos);  // ohne Welt
    r.seconds(9.8);
    CHECK(r.host.outcome == MissionOutcome::Running);
    // Ende der Sequenz (Abspieler, dieselbe Kennung und derselbe Pfad): nur die Logzeile.
    GameEvent end;
    end.kind = EventKind::SequenceEnded;
    end.a = starts[0].a;
    end.text = starts[0].text;
    r.push(end);
    CHECK_EQ(r.count("C1M1C: Scripted Sequence Dying (pSSTask=00000000) (pSSDef=00000000)"), 1);
    CHECK(r.script.sequence_ended());
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.4);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK(r.script.debug_state().find("c1m1c_zustand: 5") != std::string::npos);
    CHECK(r.script.debug_state().find("c1m1c_an_bord: 4") != std::string::npos);
    for (const std::string_view old : kOldSignals) CHECK_EQ(r.signals(old), 0);
    // Mit RESTTA_DATA: jede Sequenz gibt es unter export/sse/, jede Zone hat einen Knoten im Wegnetz von c1m1c.
    const std::string dir = test::data_dir();
    if (dir.empty()) return;
    const files::FileSystem fs(dir);
    for (const GameEvent& s : starts) CHECK(fs.exists(s.text));
    auto file = nav::load_nav_file(fs, "c1m1c");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    for (const GameEvent& z : r.of_kind(EventKind::RetrievalZone)) CHECK(mesh.find_by_note(z.text) != nav::kNoIndex);
}

TEST("mission: C1M1C ein gefangener Arbeiter zählt nicht als lebend und berührt niemanden (vermutet 0x21c)") {
    Run r;
    r.start();
    r.capture(r.workers[0]);
    r.finish_dialogue(3);
    r.seconds(2.5);
    // Gefangener Bug neben der Spielfigur: kein Berühren.
    r.host.units_.find(r.workers[0])->position = r.host.units_.find(r.soldiers[0])->position;
    r.step();
    CHECK_EQ(r.script.leader_touches(), 0);
    r.host.units_.find(r.workers[0])->position = {400.0f, 400.0f, 3.0f};
    // Die beiden anderen sterben vor dem Abholen: der letzte setzt Bit 0x1000000.
    r.kill(r.workers[1]);
    CHECK((r.script.bits() & kC1m1cBitWorkersDead) == 0u);
    r.kill(r.workers[2]);
    CHECK((r.script.bits() & kC1m1cBitWorkersDead) != 0u);
    CHECK_EQ(r.host.objective_lines.back(), 0x27c);
}

TEST("mission: C1M1C 0x935 öffnet die Zone ohne SS10 und ohne Zieltext; alte Marken wirken nicht mehr") {
    Run r;
    r.start();
    // Alte Marken aus Welle 7: Fangen per c1m1c_message 0x91d und Rückkehr über den Knoten RZone zählen nicht mehr.
    GameEvent old;
    old.kind = EventKind::ScriptSignal;
    old.text = std::string(kSignalC1m1cMessage);
    old.a = 0x91d;
    old.unit = r.workers[0];
    r.push(old);
    CHECK(!r.script.captured(r.workers[0]));
    CHECK_EQ(r.count("C1M1C: Bug unit Captured UnitID=5"), 0);
    r.node("RZone", r.soldiers[1]);
    CHECK(!r.script.retrieved(r.soldiers[1]));
    const size_t objectives = r.host.objective_lines.size();
    r.message(0x935);
    CHECK_EQ(r.script.state(), 4);
    CHECK_EQ(r.host.objective_lines.size(), objectives);
    CHECK(std::count(r.host.dialogues.begin(), r.host.dialogues.end(), 10) == 0);
    const auto zones = r.of_kind(EventKind::RetrievalZone);
    REQUIRE(zones.size() == 3u);
    CHECK_EQ(zones[2].a, static_cast<int32_t>(RetrievalAction::Unlock));
    // RetrievalCalled ("call retrieval", 0x928) wertet C1M1C nicht aus.
    r.host.events_.push(EventKind::RetrievalCalled, r.soldiers[0]);
    r.step();
    CHECK(r.of_kind(EventKind::SequenceStart).empty());
}

TEST("mission: C1M1C Bug berührt Soldaten: Verliererplatz, Symbol, SS4/5/6 und danach SS8; Befreien am Symbol") {
    Run r;
    r.start();
    r.seconds(2.5);  // Dialog frei
    // Bug 2 m neben Soldat 2.
    Unit* bug = r.host.units_.find(r.workers[0]);
    const Unit* s2 = r.host.units_.find(r.soldiers[2]);
    bug->position = s2->position + vec3{2.0f, 0.0f, 0.0f};
    r.step();
    CHECK_EQ(r.count("C1M1C: Terran unit[ID=3] touched by bug[ID=5]"), 1);
    const int d = r.last_dialogue();
    CHECK(d == 4 || d == 5 || d == 6);
    CHECK_EQ(r.script.out_count(), 1);
    CHECK_EQ(r.script.slot_state(r.soldiers[2]), 2);
    CHECK_NEAR(s2->order.point.y, 123.0f, 1e-4f);  // loser1
    const GameEvent* icon = r.last_signal(kSignalC1m1cIcon);
    REQUIRE(icon != nullptr);
    CHECK_EQ(icon->a, 6);
    CHECK_EQ(icon->b, 1);
    CHECK_NEAR(icon->pos.z, s2->position.z + 2.0f, 1e-4f);
    // Draußen: kein zweites Berühren.
    r.step();
    CHECK_EQ(r.count("C1M1C: Terran unit[ID=3] touched by bug[ID=5]"), 1);
    bug->position = {400.0f, 400.0f, 3.0f};
    // Ende des Dialogs, nach dem Freiwerden (2 s) SS8.
    r.finish_dialogue(d);
    r.seconds(2.5);
    CHECK_EQ(r.last_dialogue(), 8);
    // Ein anderer Soldat am Symbol befreit ihn (Anzeige 4), das Symbol verschwindet.
    r.host.units_.find(r.soldiers[3])->position = s2->position;
    r.step();
    CHECK_EQ(r.script.slot_state(r.soldiers[2]), 4);
    CHECK_EQ(r.last_signal(kSignalC1m1cIcon)->b, 0);
}

TEST("mission: C1M1C Spielfigur berührt: SS7, alle zurück an den Start, Ende von SS7 verliert (Lost, 0x282)") {
    Run r;
    r.start();
    Unit* bug = r.host.units_.find(r.workers[0]);
    bug->position = r.host.units_.find(r.soldiers[0])->position + vec3{0.0f, 1.0f, 0.0f};
    r.step();
    CHECK_EQ(r.last_dialogue(), 7);
    CHECK_EQ(r.script.leader_touches(), 1);
    CHECK((r.script.bits() & kC1m1cBitLeaderTouched) != 0u);
    CHECK_NEAR(r.host.units_.find(r.soldiers[1])->order.point.x, 79.0f, 1e-4f);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.finish_dialogue(7);
    CHECK_EQ(r.count("C1M1C: End dialog C1M1C_Dialogue_SS7 ()"), 1);
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.status_.result_line, 0x282);  // set_result_text statt Marke
    for (const std::string_view old : kOldSignals) CHECK_EQ(r.signals(old), 0);
}

TEST("mission: C1M1C ohne Fanggewehr auf den Plätzen 0 bis 5 sofort verloren (Lost, 0x2b0)") {
    Run r(false);
    r.step();
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.status_.result_line, 0x2b0);
}

TEST("mission: C1M1C Resurrect (0x939): Ausgeschiedene zurück, Tote bleiben draußen") {
    Run r;
    r.start();
    r.seconds(2.5);
    Unit* bug = r.host.units_.find(r.workers[0]);
    bug->position = r.host.units_.find(r.soldiers[2])->position;
    r.step();
    bug->position = r.host.units_.find(r.soldiers[3])->position;
    r.step();
    bug->position = {400.0f, 400.0f, 3.0f};
    CHECK_EQ(r.script.out_count(), 2);
    r.kill(r.soldiers[3]);  // 0x91a: Eintrag als tot markiert
    r.message(0x939);
    CHECK_EQ(r.script.out_count(), 0);
    CHECK_EQ(r.script.slot_state(r.soldiers[2]), 1);
    CHECK_EQ(r.script.slot_state(r.soldiers[3]), 2);
}

TEST("mission: C1M1C Tabellen, Logmarken und Code-Konstanten gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    const auto dialogues = c1m1c_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m1cDialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m1cDialogue& d = dialogues[i];
        CHECK_EQ(d.number, static_cast<int>(i) + 1);
        CHECK_EQ(d.address, 0x57b9a0u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
    }
    const struct {
        uint32_t address;
        const char* text;
    } marks[] = {
        {0x57be38, "C1M1C: Create"},
        {0x57be48, "C1M1C: Destroy"},
        {0x57be58, "C1M1C: Create in game units"},
        {0x57be78, "C1M1C: Find Special Units"},
        {0x57be94, "C1M1C: Special unit Reid"},
        {0x57beb0, "C1M1C: Initialise Event icons"},
        {0x57bed0, "C1M1C: Terran unit[ID=%d] touched by bug[ID=%d]"},
        {0x57bd74, "C1M1C: Bug unit pickup UnitID=%d"},
        {0x57bd98, "C1M1C: Bug unit killed UnitID=%d"},
        {0x57bdbc, "C1M1C: Bug unit Captured UnitID=%d"},
        {0x57bde0, "C1M1C: Dialog timer cleared"},
        {0x57bd54, "C1M1C: Terran awake UnitID=%d"},
        {0x57bd10, "C1M1C: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
        {0x57babc, "C1M1C: Scripted Sequence Dying (pSSTask=%08x) (pSSDef=%08x)"},
    };
    for (const auto& m : marks) CHECK_EQ(exe.cstring(m.address), std::string(m.text) + "\n");
    for (int n = 1; n <= kC1m1cDialogueCount; ++n) {
        char want[64];
        std::snprintf(want, sizeof want, "C1M1C: End dialog C1M1C_Dialogue_SS%d ()\n", n);
        CHECK_EQ(exe.cstring(0x57bce4u - static_cast<uint32_t>(n - 1) * 0x2c), std::string(want));
    }
    CHECK_EQ(exe.cstring(0x57be30), std::string(kC1m1cNodeStart));
    CHECK_EQ(exe.cstring(0x5605a4), std::string(kC1m1cNodeStartCaps));
    CHECK_EQ(exe.cstring(0x5753e0), std::string(kC1m1cNodeLz));
    CHECK_EQ(exe.cstring(0x57be28), std::string(kC1m1cLoserPrefix));
    CHECK_EQ(exe.cstring(0x57be20), std::string("%s%1d"));
    CHECK_EQ(exe.cstring(0x57bf04), std::string(kC1m1cRetBoat));
    CHECK_EQ(exe.cstring(0x57be00), std::string(kC1m1cRetSse));
    CHECK_EQ(exe.cstring(0x56ddcc), std::string(kC1m1cNodeRZone));
    const C1m1cValues& v = c1m1c_values();
    CHECK_EQ(exe.f32(0x55c344), v.first_dialog_seconds);
    CHECK_EQ(exe.f32(0x55c30c), v.ss8_delay_seconds);
    CHECK_EQ(exe.f32(0x55c358), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c358), v.marker_radius);
    CHECK_EQ(exe.f32(0x55c358), v.icon_height);
    CHECK_EQ(exe.f32(0x55c340), v.touch_radius);
    CHECK_EQ(exe.f32(0x55c4d8), v.start_offset_x);
    CHECK_EQ(exe.f32(0x55c3ec), v.win_seconds);
    CHECK_EQ(exe.f32(0x55c308), v.worker_speed_factor);
    {
        const auto b = exe.bytes(0x55c900, 8);
        double d = 0;
        if (b.size() == 8) std::memcpy(&d, b.data(), 8);
        CHECK_EQ(d, v.retboat_seconds);
    }
    for (int i = 0; i < 4; ++i) {
        CHECK_EQ(exe.f32(0x57b980 + 4 * static_cast<uint32_t>(i)), (&v.camera_rotation_from.x)[i]);
        CHECK_EQ(exe.f32(0x57b990 + 4 * static_cast<uint32_t>(i)), (&v.camera_rotation_to.x)[i]);
    }
    const auto in_code = [&](uint32_t start, size_t len, std::vector<uint8_t> pattern) {
        const auto b = exe.bytes(start, len);
        if (b.size() < pattern.size()) return false;
        return std::search(b.begin(), b.end(), pattern.begin(), pattern.end()) != b.end();
    };
    const auto le32 = [](uint8_t prefix, uint32_t u) {
        std::vector<uint8_t> p;
        if (prefix) p.push_back(prefix);
        for (int i = 0; i < 4; ++i) p.push_back(static_cast<uint8_t>(u >> (8 * i)));
        return p;
    };
    const auto bits = [](float f) {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        return u;
    };
    // 0x4e9b10: Ladegruppe, Zieltexte, Ergebnistexte, Fanggewehre, Plätze und Abstände der Verlierer.
    CHECK(in_code(0x4e9b10, 2750, le32(0x68, v.sound_group)));
    for (const int line : {v.line_start, v.line_captured, v.line_pickup, v.line_workers, v.line_retrieval_base,
                           v.line_failed_leader, v.line_failed_capture})
        CHECK(in_code(0x4e9b10, 2750, le32(0x68, static_cast<uint32_t>(line))));
    CHECK(in_code(0x4e9b10, 2750, le32(0x3d, static_cast<uint32_t>(v.capture_first))));
    CHECK(in_code(0x4e9b10, 2750, le32(0x3d, static_cast<uint32_t>(v.capture_last))));
    CHECK(in_code(0x4e9b10, 2750, {0x81, 0xfd, 0x0c, 0x02, 0x00, 0x00}));  // cmp ebp, 0x20c (Plätze 0 bis 5)
    CHECK(in_code(0x4e9b10, 2750, {0x83, 0xfb, static_cast<uint8_t>(v.loser_nodes)}));
    CHECK(in_code(0x4e9b10, 2750, {0x83, 0xfb, static_cast<uint8_t>(v.loser_count)}));
    CHECK(in_code(0x4e9b10, 2750, {0x83, 0xc1, static_cast<uint8_t>(v.loser_spacing)}));
    CHECK(in_code(0x4e9b10, 2750, {0x83, 0x7f, 0x1c, static_cast<uint8_t>(v.psycho_worker)}));
    // 0x4ea910: Typgrenzen der Soldaten und Bugs.
    CHECK(in_code(0x4ea910, 1294, {0x83, 0xf8, static_cast<uint8_t>(v.terran_first)}));
    CHECK(in_code(0x4ea910, 1294, le32(0x3d, static_cast<uint32_t>(v.terran_last))));
    CHECK(in_code(0x4ea910, 1294, {0x83, 0xf8, static_cast<uint8_t>(v.bug_first)}));
    CHECK(in_code(0x4ea910, 1294, {0x83, 0xf8, static_cast<uint8_t>(v.bug_last)}));
    // 0x4ea5d0: Augpunkte, Dauer 25 s, Blick (1, 0, 0).
    for (const float f : {v.camera_eye_from.x, v.camera_eye_from.y, v.camera_eye_from.z, v.camera_eye_to.x,
                          v.camera_eye_to.y})
        CHECK(in_code(0x4ea5d0, 486, le32(0, bits(f))));
    CHECK(in_code(0x4ea5d0, 486, le32(0x68, bits(v.camera_seconds))));
    CHECK(in_code(0x4ea5d0, 486, le32(0, bits(v.start_facing.x))));
    // Leveltabelle: Klasse 7, Musik +0x74 = 10.
    const uint32_t entry = 0x596478 + 3 * 200;
    CHECK_EQ(exe.cstring(exe.u32(entry + 4)), std::string("C1M1C"));
    CHECK_EQ(exe.i32(entry), 7);
    CHECK_EQ(exe.i32(entry + 0x74), 10);
}

TEST("mission: C1M1C Zieltexte, Knoten im Wegnetz und Psycho-Arbeiter in der Platzierung von c1m1c") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    const C1m1cValues& v = c1m1c_values();
    for (const int line : {v.line_start, v.line_captured, v.line_pickup, v.line_workers, v.line_failed_leader,
                           v.line_failed_capture})
        CHECK(!loc->line(line).empty());
    auto file = nav::load_nav_file(fs, "c1m1c");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    // Knoten, die das Skript sucht; START und RZone lösen Meldungen aus (Bit 25).
    for (const std::string_view note : {kC1m1cNodeStart, kC1m1cNodeLz, std::string_view("RZone")})
        CHECK(mesh.find_by_note(note) != nav::kNoIndex);
    for (const std::string_view note : {kC1m1cNodeStartCaps, std::string_view("RZone")}) {
        const nav::NodeIndex n = mesh.find_by_note(note);
        REQUIRE(n != nav::kNoIndex);
        CHECK((mesh.node(n).flags & MissionController::kTriggerNodeFlag) != 0);
    }
    for (int k = 1; k <= v.loser_nodes; ++k) CHECK(mesh.find_by_note("loser" + std::to_string(k)) != nav::kNoIndex);
    const LevelEntry* level = level_by_name(level_table(), "C1M1C");
    REQUIRE(level != nullptr);
    CHECK_EQ(level->script_class, 7);
    const game::units::TypeCatalog types(game::units::type_table());
    auto files = load_mission_files(fs, *level, types);
    REQUIRE(files.ok());
    REQUIRE(files->placement.has_value());
    int workers = 0;
    for (const PlacementUnit& u : files->placement->units) workers += u.type == v.psycho_worker ? 1 : 0;
    CHECK_EQ(workers, 18);
    CHECK(!files->bugholes.empty());
    // Das Fanggewehr kommt nicht aus der Zugvorlage (Vorlage 2 hat keine Zusatzwaffen), sondern als Pflichtausrüstung
    // aus interface.txt; ohne sie verliert das Skript im ersten Bild (Ergebnistext 0x2b0).
    auto mi = game_data::load_mission_interface(fs, "c1m1c");
    REQUIRE(mi.ok());
    bool capture = false;
    for (const game_data::InterfaceUnit& u : mi->mandatory)
        capture = capture || u.type == "ST_UNIT_TYPE_WEAPON_SPECIMENCAPTURE_0";
    CHECK(capture);
}

TEST("mission: C1M1C Sequenz des Rückholboots unter export/sse/ führt die Kamera, Kartenobjekt retBoat in c1m1c") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    // Pfad wie in der Exe (0x57be00); die Datei hat die Komponente "CAM" mit Befehl 1 (Kamera an) und dauert 48000
    // Einheiten (10 s bei 4800 je s, world/sse_file.h): Grund für kSequenceCamera und für den Sieg 10 s nach dem Start.
    REQUIRE(fs.exists(kC1m1cRetSse));
    const auto text = fs.read_text(kC1m1cRetSse);
    REQUIRE(text.has_value());
    CHECK(text->find("Name=CAM") != std::string::npos);
    CHECK(text->find("N0C0=1 1") != std::string::npos);
    CHECK(text->find("Length=48000") != std::string::npos);
    // tree_find_by_key_field_ec_54a410 findet genau ein Kartenobjekt mit dem Instanznamen "retBoat".
    auto map = world::load_map_file(fs, "c1m1c");
    REQUIRE(map.ok());
    int boats = 0;
    for (const world::Instance& in : map->instances)
        boats += std::string_view(in.name).substr(0, 0x14) == kC1m1cRetBoat ? 1 : 0;
    CHECK_EQ(boats, 1);
}

TEST("mission: C1M1C Start der Boot-Sequenz verbirgt das Kartenobjekt retBoat der Karte c1m1c (Bit 4)") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    world::World w;
    REQUIRE(w.load(fs, "c1m1c", [](std::string_view) { return render::TextureId{}; }));
    uint32_t boat = 0;
    bool found = false;
    for (size_t i = 0; i < w.map().instances.size() && !found; ++i)
        if (w.map().instances[i].name == kC1m1cRetBoat) {
            boat = static_cast<uint32_t>(i);
            found = true;
        }
    REQUIRE(found);
    CHECK_EQ(w.instance_flags(boat) & world::kInstanceHidden, 0u);
    Run r;
    r.host.world_ = &w;
    r.start();
    r.message(0x935);  // Zone offen, Zustand 4
    for (const UnitId s : r.soldiers) r.retrieved(s);
    CHECK_EQ(r.last_dialogue(), 11);
    for (int i = 0; i < 400 && r.script.state() != 5; ++i) r.step();
    CHECK_EQ(r.script.state(), 5);
    CHECK((w.instance_flags(boat) & world::kInstanceHidden) != 0u);
    CHECK(r.script.debug_state().find("c1m1c_retboat: verborgen") != std::string::npos);
}
