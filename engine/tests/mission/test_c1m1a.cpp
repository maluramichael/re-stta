// Tests des Missionsskripts C1M1A (mission/scripts/c1m1a.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Dialogende, Kamera,
// Knoten, Drehen mit der rechten Maustaste, Bewegen und Anhalten, Stop-Knopf, Verhaltensmodus, Tod des Arbeiter-Bugs).
// Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knotenauslöser im
// Wegnetz von c1m1a. Paket w6-missionsskript.
#include "test.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/controller.h"
#include "mission/level_table.h"
#include "mission/scripts/c1m1a.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"

#include <algorithm>
#include <cmath>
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
using game::units::Behaviour;
using game::units::kNoUnit;
using game::units::OrderKind;
using game::units::Side;
using game::units::Unit;
using game::units::UnitId;

namespace {

constexpr double kTick = 1.0 / 30;

// Attrappe der Missionssteuerung.
class FakeHost final : public ScriptHost {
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
        u.kind = req.model.empty() ? game::units::UnitKind::Bug : game::units::UnitKind::Object;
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
        dialogue_names.emplace_back(name);
        last_def = def;
        status_.dialogue = std::string(name);
    }
    void play_music(int track) override { music.push_back(track); }
    void play_effect(int, std::optional<vec3>) override {}
    void camera_move(vec3 target_from, vec3 eye_from, vec3 target_to, vec3 eye_to, float seconds) override {
        cameras.push_back({target_from, eye_from, target_to, eye_to, seconds});
    }
    void camera_release() override { ++releases; }
    void set_hud_enabled(uint32_t b) override { status_.hud_enabled = b; }
    void log(std::string_view line) override { lines.emplace_back(line); }
    void finish(MissionOutcome o, std::string_view reason) override {
        if (outcome != MissionOutcome::Running) return;
        outcome = o;
        outcome_reason = std::string(reason);
    }
    std::string locale_text(int line) const override { return "Text" + std::to_string(line); }

    struct Camera {
        vec3 target_from, eye_from, target_to, eye_to;
        float seconds;
    };

    LevelEntry level_{5, "C1M1A"};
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
    std::vector<std::string> dialogue_names;
    DialogueDef last_def;
    std::vector<int> music;
    std::vector<Camera> cameras;
    int releases = 0;
    std::vector<std::string> lines;
    MissionOutcome outcome = MissionOutcome::Running;
    std::string outcome_reason;
};

// Ablauf wie im Spiel: Szene mit Spielfigur, Major Reid und Klappzielen, Ticks zu 1/30 s.
struct Run {
    FakeHost host;
    C1m1aScript script;
    UnitId cadet = kNoUnit;
    UnitId reid = kNoUnit;
    uint64_t tick_no = 0;
    uint32_t serial = 0;

    Run() {
        host.nodes = {{"SS1", {201.768997f, 280.029266f, 9.578007f}}, {"RZone", {10, 20, 0}}};
        Unit c;
        c.side = Side::Human;
        c.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
        c.place({201.0f, 280.0f, 9.0f}, 0);
        cadet = host.units_.add(c);
        Unit r;
        r.side = Side::Human;
        r.label = "Reid";
        r.flags = game::units::UnitAsleep;
        reid = host.units_.add(r);
        for (const int t : {0x2c, 0x2c, 0x2b, 0x2a, 0x2a, 0x2a}) {
            Unit p;
            p.side = Side::Computer;
            p.kind = game::units::UnitKind::Structure;
            p.type = static_cast<game::units::TypeId>(t);
            host.units_.add(p);
        }
        script.create(host);
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events_.begin_tick(++tick_no);
            script.tick(host, kTick);
        }
    }
    void finish_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.b = 100 + number;
        char name[32];
        std::snprintf(name, sizeof name, "C1M1A_Dialogue_SS%d", number);
        e.text = name;
        host.events_.push(e);
        step();
    }
    // Ende des Dialogs abwarten (1 s, Logzeile "Dialog timer cleared").
    void settle() { step(32); }
    void node(std::string_view note, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = unit == kNoUnit ? cadet : unit;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        host.events_.push(e);
        step();
    }
    void signal(std::string_view text) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        host.events_.push(e);
        step();
    }
    void velocity(float v) { host.units_.find(cadet)->velocity = {v, 0, 0}; }
    void mode(Behaviour b) {
        host.units_.find(cadet)->behaviour = b;
        host.events_.push(EventKind::ModeChanged, cadet, kNoUnit, static_cast<int32_t>(b));
        step();
    }
    void order(OrderKind k) {
        ++serial;
        host.events_.push(EventKind::OrderIssued, cadet, kNoUnit, static_cast<int32_t>(k),
                          static_cast<int32_t>(serial));
        step();
    }
    int count(std::string_view line) const {
        return static_cast<int>(std::count(host.lines.begin(), host.lines.end(), std::string(line)));
    }
    bool logged(std::string_view line) const { return count(line) > 0; }
    int last_dialogue() const { return host.dialogues.empty() ? 0 : host.dialogues.back(); }

    // Ziel 0 bis Ziel 3 (Anhalten nach SS3, Dialog SS3 zu Ende, Spielfigur läuft noch).
    void to_objective_3() {
        step();  // Zustand 0: Begin mission
        step(31);
        finish_dialogue(1);
        settle();
        node("SS2");
        finish_dialogue(2);
        settle();
        velocity(3.0f);
        node("SS4");
        step(5);
        finish_dialogue(3);
    }
    // Weiter bis Ziel 7 (Bewegen nach SS7, Dialog SS3 läuft noch).
    void to_objective_7() {
        to_objective_3();
        velocity(0.0f);
        step(2);  // Player stopped -> Ziel 4
        finish_dialogue(4);
        mode(Behaviour::Stealth);
        step();
        finish_dialogue(9);
        settle();
        velocity(3.0f);
        node("SS5");
        finish_dialogue(3);
        velocity(0.0f);
        step(2);  // Ziel 6
        finish_dialogue(5);
        mode(Behaviour::Aggressive);
        step();
        finish_dialogue(10);
        settle();
        velocity(3.0f);
        node("SS7");
    }
};

std::string line_of(const char* fmt, double a, double b, double c) {
    char buf[160];
    std::snprintf(buf, sizeof buf, fmt, a, b, c);
    return buf;
}

}  // namespace

TEST("mission: C1M1A Create legt Käfig und Arbeiter-Bug an, findet Reid und zählt Klappziele") {
    Run r;
    CHECK(r.logged("C1M1A: Create"));
    CHECK(r.logged("C1M1A: Play battle music"));
    REQUIRE(r.host.music.size() == 1);
    CHECK_EQ(r.host.music[0], 10);
    CHECK(r.logged("C1M1A: Create in game units"));
    REQUIRE(r.host.spawns.size() == 2);
    CHECK_EQ(r.host.spawns[0].model, std::string("Export/Pows/c1m1_bugcage.pow"));
    CHECK_EQ(r.host.spawns[0].position.x, 199.5f);
    CHECK_EQ(r.host.spawns[1].type, 0x1b);
    CHECK(r.host.spawns[1].side == Side::Computer);
    CHECK_EQ(r.host.spawns[1].position.z, 16.5f);
    CHECK(r.logged("C1M1A: Respawn Worker bug"));
    CHECK(r.logged("C1M1A: Find Special Units"));
    CHECK(r.logged("C1M1A: Special unit Reid"));
    CHECK_EQ(r.script.reid(), r.reid);
    CHECK(r.logged("C1M1A: No Red   popup targets 2"));
    CHECK(r.logged("C1M1A: No Green popup targets 1"));
    CHECK(r.logged("C1M1A: No Blue  popup targets 3"));
    CHECK(r.logged("C1M1A: Initialise Event icons"));
    CHECK_EQ(r.script.objective(), 0);
    CHECK_EQ(r.script.old_objective(), 11);
    CHECK(r.script.cage() != kNoUnit);
    CHECK(r.script.worker_bug() != kNoUnit);
    // Klappziele: 0x241 mit 0 an Rot und Blau, 0x242 mit dem Kennwert, Ereignissymbol an SS1.
    int n241 = 0, n242 = 0, icons = 0;
    for (const GameEvent& e : r.host.events_.events()) {
        if (e.kind != EventKind::ScriptSignal) continue;
        n241 += e.text == kSignalPopTarget241 && e.b == 0 ? 1 : 0;
        if (e.text == kSignalPopTarget242) {
            ++n242;
            CHECK_NEAR(e.value, e.a == 0x2c ? 0.08 : 0.065, 1e-6);
        }
        icons += e.text == kSignalEventIcon ? 1 : 0;
    }
    CHECK_EQ(n241, 2);
    CHECK_EQ(n242, 2);
    CHECK_EQ(icons, 1);
}

TEST("mission: C1M1A Ablauf von Ziel 0 bis Mission completed (Won)") {
    Run r;
    // Ziel 0: Begin mission, Landung an SS1, Spielfigur, Reid geweckt, Kamerafahrt 10 s, Zieltext 1.
    r.step();
    CHECK(r.logged("C1M1A: Begin mission"));
    CHECK(r.logged("C1M1A: Dropship landed"));
    CHECK(r.logged(line_of("C1M1A: Landing position  (%f,%f,%f)", 201.768997f, 280.029266f, 9.578007f)));
    CHECK(r.logged("C1M1A: Enable Major Reid"));
    CHECK(!r.host.units_.find(r.reid)->has(game::units::UnitAsleep));
    CHECK_EQ(r.script.player(), r.cadet);
    CHECK_EQ(r.script.objective(), 1);
    CHECK_EQ(r.host.objective_lines.back(), 0x261 + 1 + 1);
    REQUIRE(r.host.cameras.size() == 1);
    CHECK_EQ(r.host.cameras[0].seconds, 10.0f);
    CHECK_EQ(r.host.cameras[0].eye_from.x, 563.801025f);
    CHECK_EQ(r.host.cameras[0].eye_to.y, 363.186005f);
    // Ziel 1: SS1 nach 1 s.
    r.step(25);
    CHECK(r.host.dialogues.empty());
    r.step(6);
    CHECK(r.logged("C1M1A: Play SS1 dialogue"));
    CHECK_EQ(r.last_dialogue(), 1);
    CHECK_EQ(r.host.last_def.speech, 0x41);
    // Kamera: erste Fahrt zu Ende -> zweite Fahrt 4 s, zweite zu Ende -> nichts.
    r.signal(kSignalCamera);
    CHECK(r.logged("C1M1A: Camera Control End (2)"));
    REQUIRE(r.host.cameras.size() == 2);
    CHECK_EQ(r.host.cameras[1].seconds, 4.0f);
    CHECK_EQ(r.host.cameras[1].eye_to.z, 12.9809999f);
    r.signal(kSignalCamera);
    CHECK(r.logged("C1M1A: Camera Control End (3)"));
    CHECK_EQ(r.host.cameras.size(), 2u);
    // SS1 zu Ende: Kamera frei, Ziel 2.
    r.finish_dialogue(1);
    CHECK(r.logged("C1M1A: TalkingHead dialogue finished (soundID=101) (STTH_DEF=0057a728)."));
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS1 ()"));
    CHECK_EQ(r.host.releases, 1);
    CHECK(r.logged("C1M1A: Curr objective 1 (Text611)"));
    CHECK(r.logged("C1M1A: Next objective 2 (Text612)"));
    CHECK_EQ(r.script.objective(), 2);
    r.settle();
    CHECK(r.logged("C1M1A: Dialog timer cleared"));
    // Ziel 2: Knoten SS2 (andere Einheiten lösen nichts aus), Dialog SS2, Umsehen mit der rechten Maustaste.
    r.node("SS2", r.reid);
    CHECK(!r.logged("C1M1A: Play SS2 dialogue"));
    r.node("SS2");
    CHECK(r.logged("C1M1A: Play SS2 dialogue"));
    r.finish_dialogue(2);
    CHECK_EQ(r.host.objective_lines.back(), 0x261 + 1 + 2);
    r.settle();
    r.node("Look");
    CHECK(r.logged("C1M1A: Mouse look checking enabled"));
    {
        GameEvent e;
        e.kind = EventKind::CameraRotated;
        e.value = 0.5f;
        r.host.events_.push(e);
        r.step();
    }
    CHECK(r.logged("C1M1A: GetRMBEvent TRUE  (Hold=0.500000)"));
    CHECK(r.logged("C1M1A: Play SS9 dialogue"));
    r.finish_dialogue(9);
    r.settle();
    // SS4: Anhalten (Ziel 3). Die Figur läuft noch, nach dem Ende von SS3 bleibt sie stehen.
    r.velocity(3.0f);
    r.order(OrderKind::Move);
    CHECK(r.logged("C1M1A: Move pressed"));
    r.node("SS4");
    CHECK(r.logged("C1M1A: Play SS3 dialgoue. Stop issued (SS4)"));
    CHECK_EQ(r.script.objective(), 3);
    CHECK_EQ(r.host.objective_lines.back(), 0x261 + 1 + 3);
    r.step(10);
    r.finish_dialogue(3);
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS3 (...)"));
    r.step(10);
    CHECK_EQ(r.script.objective(), 3);
    r.velocity(0.0f);
    r.step(2);
    CHECK(r.logged("C1M1A: Player stopped"));
    CHECK(r.logged("C1M1A: Play SS4 dialogue"));
    CHECK_EQ(r.script.objective(), 4);
    r.finish_dialogue(4);
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS4 (...)"));
    // Ziel 4: Stealth innerhalb von 10 s, dann zu SS5.
    r.step(30);
    r.mode(Behaviour::Stealth);
    CHECK(r.logged("C1M1A: Stealth mode"));
    r.step();
    CHECK(r.logged("C1M1A: Play SS9 dialogue"));
    CHECK((r.script.bits2() & kBit2Stealth) != 0);
    r.finish_dialogue(9);
    r.settle();
    CHECK(!r.logged("C1M1A: PopUp targets 1 activated"));
    r.velocity(3.0f);
    r.node("SS5");
    CHECK(r.logged("C1M1A: Play SS3 dialgoue. Stop issued (SS5)"));
    CHECK_EQ(r.script.objective(), 5);
    r.finish_dialogue(3);
    // Ziel 5: Anhalten über den Stop-Knopf (Befehl Stop), die Figur meldet noch Geschwindigkeit.
    r.order(OrderKind::Stop);
    CHECK(r.logged("C1M1A: Stop pressed"));
    CHECK(r.logged("C1M1A: Play SS5 dialogue"));
    CHECK_EQ(r.script.objective(), 6);
    r.velocity(0.0f);
    r.finish_dialogue(5);
    // Ziel 6: Aggressive.
    r.mode(Behaviour::Aggressive);
    CHECK(r.logged("C1M1A: Aggressive mode"));
    r.step();
    CHECK(r.logged("C1M1A: Play SS10 dialogue"));
    r.finish_dialogue(10);
    r.settle();
    r.velocity(3.0f);
    r.node("SS7");
    CHECK(r.logged("C1M1A: Play SS3 dialgoue. Stop issued (SS7)"));
    CHECK_EQ(r.script.objective(), 7);
    // Ziel 7: UnitStopped der Bewegung reicht auch ohne Geschwindigkeit 0.
    r.host.events_.push(EventKind::UnitStopped, r.cadet);
    r.step(2);
    CHECK(r.logged("C1M1A: Play SS7 dialogue"));
    CHECK_EQ(r.script.objective(), 8);
    r.velocity(0.0f);
    r.finish_dialogue(3);
    r.finish_dialogue(7);
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS7 (...)"));
    CHECK(r.logged("C1M1A: Open Bug cage"));
    // Ziel 8: Berserk, dann den Arbeiter-Bug töten (andere Bugs zählen nicht).
    r.mode(Behaviour::Berserk);
    CHECK(r.logged("C1M1A: Berserk mode"));
    r.step();
    CHECK((r.script.bits2() & kBit2Berserk) != 0);
    r.finish_dialogue(9);
    r.settle();
    // Treffer auf den Bug (ohne Wirkung auf das Skript), dann Tod.
    r.host.events_.push(EventKind::UnitDamaged, r.script.worker_bug(), r.cadet);
    r.host.events_.push(EventKind::UnitKilled, 99, r.cadet, 0x1c);
    r.step();
    CHECK(!r.logged("C1M1A: Play SS14 dialogue"));
    const UnitId worker = r.script.worker_bug();
    r.host.units_.find(worker)->flags |= game::units::UnitDead;
    r.host.events_.push(EventKind::UnitKilled, worker, r.cadet, 0x1b);
    r.step();
    char killed[64];
    std::snprintf(killed, sizeof killed, "C1M1A: Worker bug killed ID=%u", worker);
    CHECK(r.logged(killed));
    CHECK(r.logged("C1M1A: Play SS14 dialogue"));
    CHECK_EQ(r.script.objective(), 9);
    CHECK_EQ(r.host.objective_lines.back(), 0x261 + 1 + 9);
    r.finish_dialogue(14);
    r.settle();
    // Ziel 9: über die Brücke zu SS8, Dialog SS8, Sieg.
    r.node("SS8");
    CHECK(r.logged("C1M1A: Play SS8 dialogue"));
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.finish_dialogue(8);
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS8 (...)"));
    CHECK(r.logged("C1M1A: Mission completed"));
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.script.objective(), 10);
    CHECK_EQ(r.script.failed_count(), 0);
    CHECK_EQ(r.host.status_.objective, 10);
    // Reihenfolge der Dialoge.
    const std::vector<int> want = {1, 2, 9, 3, 4, 9, 3, 5, 10, 3, 7, 9, 14, 8};
    CHECK(r.host.dialogues == want);
    // Danach bleibt das Skript stehen.
    r.step(60);
    CHECK_EQ(r.count("C1M1A: Mission completed"), 1);
}

TEST("mission: C1M1A Fehlversuch führt zu Ziel 11 und zurück, nach drei Fehlversuchen verloren") {
    Run r;
    r.to_objective_3();
    CHECK_EQ(r.script.objective(), 3);
    // Nicht anhalten: nach 6 s Fehlversuch, Dialog SS11, Ziel 11 mit altem Ziel 3.
    r.step(178);
    CHECK(!r.logged("C1M1A: Player failed in objective 3 (Text613)"));
    r.step(4);
    CHECK(r.logged("C1M1A: Player failed in objective 3 (Text613)"));
    CHECK(r.logged("C1M1A: Play SS11 dialogue"));
    CHECK_EQ(r.script.objective(), 11);
    CHECK_EQ(r.script.old_objective(), 3);
    CHECK_EQ(r.script.failed_count(), 1);
    // SS11 zu Ende: Neustart, Spielfigur an den Start (330, 279,7) mit Blick +x, Ziel 12.
    r.finish_dialogue(11);
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS11 (...)"));
    CHECK(r.logged("C1M1A: Restart last objective 3 (Text613)"));
    CHECK_EQ(r.script.objective(), 12);
    const Unit* cadet = r.host.units_.find(r.cadet);
    CHECK_EQ(cadet->position.x, 330.0f);
    CHECK_NEAR(cadet->yaw, 0.0, 1e-6);
    CHECK_EQ(r.host.objective_lines.back(), 0x261 + 1 + 1);
    r.settle();
    // Zurück zu SS4: Ziel 3 noch einmal.
    r.velocity(3.0f);
    r.node("SS4");
    CHECK_EQ(r.count("C1M1A: Play SS3 dialgoue. Stop issued (SS4)"), 2);
    CHECK_EQ(r.script.objective(), 3);
    r.finish_dialogue(3);
    r.step(182);
    CHECK(r.logged("C1M1A: Play SS12 dialogue"));
    CHECK_EQ(r.script.objective(), 11);
    r.finish_dialogue(12);
    CHECK_EQ(r.script.objective(), 12);
    r.settle();
    r.velocity(3.0f);  // der Neustart hat die Figur angehalten
    r.node("SS4");
    r.finish_dialogue(3);
    r.step(182);
    // Dritter Fehlversuch: SS13, Ziel 10, nach dem Dialog Halt und verloren.
    CHECK(r.logged("C1M1A: Play SS13 dialogue"));
    CHECK_EQ(r.script.objective(), 10);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.finish_dialogue(13);
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS13 (...)"));
    CHECK(r.logged("C1M1A: Halt mission"));
    CHECK(r.host.outcome == MissionOutcome::Lost);
}

TEST("mission: C1M1A Fehlversuch beim Modus: ohne Stealth nach 10 s, Klappziele bei Moduswechsel") {
    Run r;
    r.to_objective_3();
    r.velocity(0.0f);
    r.step(2);
    CHECK_EQ(r.script.objective(), 4);
    r.finish_dialogue(4);
    r.step(296);
    CHECK_EQ(r.script.objective(), 4);
    r.step(6);
    CHECK(r.logged("C1M1A: Player failed in objective 4 (Text614)"));
    CHECK_EQ(r.script.objective(), 11);
    r.finish_dialogue(11);
    CHECK_EQ(r.script.objective(), 12);  // Ziel 4 startet über Ziel 3 neu (Sprungtabelle 0x4e8a78)

    // Zweiter Lauf: Stealth erreicht, dann wieder Normal -> rote Klappziele, nach 2 s Fehlversuch.
    Run s;
    s.to_objective_3();
    s.velocity(0.0f);
    s.step(2);
    s.finish_dialogue(4);
    s.mode(Behaviour::Stealth);
    s.step();
    s.finish_dialogue(9);
    s.settle();
    s.mode(Behaviour::Normal);
    CHECK(s.logged("C1M1A: PopUp targets 1 activated"));
    CHECK((s.script.bits() & kBitPopup1Active) != 0);
    s.step(59);
    CHECK_EQ(s.script.objective(), 4);
    s.step(2);
    CHECK(s.logged("C1M1A: Player failed in objective 4 (Text614)"));
    s.finish_dialogue(11);
    CHECK((s.script.bits() & kBitPopup1Active) == 0);  // 0x23b mit 0 an die roten Ziele
    bool lowered = false;
    for (const GameEvent& e : s.host.events_.events())
        lowered |= e.kind == EventKind::ScriptSignal && e.text == kSignalPopTarget23b && e.a == 0x2c && e.b == 0;
    CHECK(lowered);
}

TEST("mission: C1M1A Zustand 7 prüft die Prüfzeit schon während des Dialogs (ORIGINAL)") {
    // ORIGINAL: c1m1a_update_4e7680 prüft in Zustand 7 Bit 0x10000000 nicht. Läuft die Figur nach SS7 weiter, kommt
    // der Fehlversuch nach höchstens 6 s, auch wenn der Dialog SS3 noch nicht zu Ende ist.
    Run r;
    r.to_objective_7();
    CHECK_EQ(r.script.objective(), 7);
    r.step(182);
    CHECK(r.logged("C1M1A: Player failed in objective 7 (Text617)"));
    // Zustand 3 dagegen wartet auf das Ende von SS3.
    Run s;
    s.step();
    s.step(31);
    s.finish_dialogue(1);
    s.settle();
    s.node("SS2");
    s.finish_dialogue(2);
    s.settle();
    s.velocity(3.0f);
    s.node("SS4");
    s.step(400);
    CHECK_EQ(s.script.objective(), 3);
    CHECK(!s.logged("C1M1A: Player failed in objective 3 (Text613)"));
}

TEST("mission: C1M1A GetRMBEvent schreibt bei laufendem Dialog in jedem Tick (ORIGINAL)") {
    Run r;
    r.step();
    r.step(31);
    r.finish_dialogue(1);
    r.settle();
    r.node("SS2");  // SS2 läuft, Bit 0 gesetzt
    r.node("Look");
    GameEvent e;
    e.kind = EventKind::CameraRotated;
    e.value = 1.25f;
    r.host.events_.push(e);
    r.step(5);
    CHECK_EQ(r.count("C1M1A: GetRMBEvent TRUE  (Hold=1.250000)"), 5);
    CHECK(!r.logged("C1M1A: Play SS9 dialogue"));
    r.finish_dialogue(2);
    r.settle();
    CHECK(r.logged("C1M1A: Play SS9 dialogue"));
    CHECK_EQ(r.count("C1M1A: Play SS9 dialogue"), 1);
    // NoLook schaltet die Prüfung ab und zeigt Zieltext 1.
    r.node("NoLook");
    CHECK(r.logged("C1M1A: Mouse look checking disabled"));
    CHECK_EQ(r.host.objective_lines.back(), 0x261 + 1 + 1);
}

TEST("mission: C1M1A Mauern werden nie geschlossen, SS8 bis Ziel 8 gesperrt (ORIGINAL)") {
    // Wegnetz: Kette SS7 - Wall4 - SS5 - SS8 - SS1; Mauerkanten offen wie in c1m1a/bstarnetwork.txt.
    nav::NavFile file;
    int line = 1;
    const auto node = [&](int32_t id, float x, std::string note) {
        nav::FileNode n;
        n.id = id;
        n.pos = {x, 0, 0};
        n.radius = 2.0f;
        n.note = std::move(note);
        n.line = line++;
        file.nodes.push_back(n);
    };
    node(1, 0, "SS7");
    node(2, 10, "Wall4");
    node(3, 20, "SS5");
    node(4, 30, "SS8");
    node(5, 40, "SS1");
    const auto link = [&](int a, int b) {
        file.nodes[static_cast<size_t>(a - 1)].links.push_back(nav::FileLink{a, b, 0, 1.0f, 1});
        file.nodes[static_cast<size_t>(b - 1)].links.push_back(nav::FileLink{b, a, 0, 1.0f, 1});
    };
    link(1, 2);
    link(2, 3);
    link(3, 4);
    link(4, 5);
    auto built = nav::NavMesh::build(file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    const auto blocked = [&](std::string_view note) {
        int n = 0;
        for (const nav::LinkIndex l : mesh.node(mesh.find_by_note(note)).links) n += mesh.link(l).blocked() ? 1 : 0;
        return n;
    };
    // Mauer von Hand sperren, um zu sehen, dass der Neustart sie nicht wieder schließt.
    for (const nav::LinkIndex l : mesh.node(mesh.find_by_note("Wall4")).links) mesh.set_link_blocked(l, true);

    Run r;
    r.host.mesh = &mesh;
    r.step();
    CHECK_EQ(blocked("SS8"), 2);    // foreach_others_cb4e8850_0_4e88b0
    CHECK_EQ(blocked("Wall4"), 2);  // mit 0 ohne Wirkung
    r.step(31);
    r.finish_dialogue(1);
    r.settle();
    r.node("SS2");
    r.finish_dialogue(2);
    r.settle();
    r.velocity(3.0f);
    r.node("SS4");
    r.finish_dialogue(3);
    r.velocity(0.0f);
    r.step(2);
    r.finish_dialogue(4);  // öffnet Wall4
    CHECK_EQ(blocked("Wall4"), 0);
    r.step(301);  // kein Stealth: Fehlversuch, SS11, Neustart von Ziel 4
    r.finish_dialogue(11);
    CHECK(r.logged("C1M1A: Restart last objective 4 (Text614)"));
    CHECK_EQ(blocked("Wall4"), 0);  // ORIGINAL: foreach_others_cb4e8850_4e8870 mit 0 kehrt sofort zurück
    CHECK_EQ(blocked("SS8"), 2);
}

TEST("mission: C1M1A Kamerahalt blickt auf SS1, Verhaltensmodi wie Antwort 0x255") {
    const auto keys = c1m1a_camera_keys();
    REQUIRE(keys.size() == 3);
    const vec3 t = camera_key_target(keys[2], 30.9f);
    CHECK_NEAR(t.x, 201.77, 0.2);
    CHECK_NEAR(t.y, 280.03, 0.5);
    CHECK_NEAR(t.z, 9.58, 0.2);
    // Erster Halt blickt schräg nach unten in die Halle.
    const vec3 t0 = camera_key_target(keys[0], 10.0f);
    CHECK(t0.z < keys[0].eye.z);
    CHECK(t0.x < keys[0].eye.x);
    CHECK_EQ(original_mode(Behaviour::Stealth), 0);
    CHECK_EQ(original_mode(Behaviour::Normal), 1);
    CHECK_EQ(original_mode(Behaviour::Aggressive), 2);
    CHECK_EQ(original_mode(Behaviour::Berserk), 3);
    REQUIRE(c1m1a_dialogue(6) == nullptr);
    REQUIRE(c1m1a_dialogue(14) != nullptr);
    CHECK_EQ(c1m1a_dialogue(14)->address, 0x57a848u);
}

TEST("mission: C1M1A Tabellen und Logmarken gegen die Exe") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Dialoge: 13 Einträge am Stück ab 0x57a728.
    const auto dialogues = c1m1a_dialogues();
    REQUIRE(dialogues.size() == static_cast<size_t>(kC1m1aDialogueCount));
    for (size_t i = 0; i < dialogues.size(); ++i) {
        const C1m1aDialogue& d = dialogues[i];
        CHECK_EQ(d.address, 0x57a728u + static_cast<uint32_t>(i) * 24);
        CHECK_EQ(exe.i32(d.address + 0x00), d.def.head);
        CHECK_EQ(exe.i32(d.address + 0x04), d.def.speech);
        CHECK_EQ(exe.i32(d.address + 0x08), d.def.text_line);
        CHECK_EQ(exe.i32(d.address + 0x0c), d.def.unknown_0c);
        CHECK_EQ(exe.i32(d.address + 0x10), d.def.unknown_10);
        CHECK_EQ(exe.i32(d.address + 0x14), d.def.unknown_14);
    }
    // Kamerahalte.
    for (const C1m1aCameraKey& k : c1m1a_camera_keys()) {
        CHECK_EQ(exe.f32(k.eye_address + 0), k.eye.x);
        CHECK_EQ(exe.f32(k.eye_address + 4), k.eye.y);
        CHECK_EQ(exe.f32(k.eye_address + 8), k.eye.z);
        CHECK_EQ(exe.f32(k.rotation_address + 0), k.rotation.x);
        CHECK_EQ(exe.f32(k.rotation_address + 4), k.rotation.y);
        CHECK_EQ(exe.f32(k.rotation_address + 8), k.rotation.z);
        CHECK_EQ(exe.f32(k.rotation_address + 12), k.rotation.w);
    }
    // Neustarts.
    for (const C1m1aRestart& r : c1m1a_restarts()) {
        CHECK_EQ(exe.f32(r.position_address + 0), r.position.x);
        CHECK_EQ(exe.f32(r.position_address + 4), r.position.y);
        CHECK_EQ(exe.f32(r.position_address + 8), r.position.z);
        CHECK_EQ(exe.f32(r.facing_address + 0), r.facing.x);
        CHECK_EQ(exe.f32(r.facing_address + 4), r.facing.y);
        CHECK_EQ(exe.f32(r.facing_address + 8), r.facing.z);
        CHECK_EQ(exe.f32(r.yaw_address), r.camera_yaw);
        CHECK_EQ(exe.cstring(exe.u32(r.wall_address)), std::string(r.wall));
    }
    // Einzelwerte.
    const C1m1aValues& v = c1m1a_values();
    CHECK_EQ(exe.f32(0x55c30c), v.dialog_clear_seconds);
    CHECK_EQ(exe.f32(0x55c30c), v.first_dialog_seconds);
    CHECK_EQ(exe.f32(0x55c4b0), v.stop_seconds);
    CHECK_EQ(exe.f32(0x55c3ec), v.mode_seconds);
    CHECK_EQ(exe.f32(0x55c358), v.popup_fail_seconds);
    CHECK_EQ(exe.f32(0x55c55c), v.stop_speed_sq);
    CHECK_EQ(exe.i32(0x596478 + 0x74), v.battle_music);
    CHECK_EQ(exe.cstring(exe.u32(0x596478 + 4)), std::string("C1M1A"));
    CHECK_EQ(exe.f32(0x57a870), v.cage_position.x);
    CHECK_EQ(exe.f32(0x57a874), v.cage_position.y);
    CHECK_EQ(exe.f32(0x57a878), v.cage_position.z);
    CHECK_EQ(exe.f32(0x57a880), v.worker_bug_position.x);
    CHECK_EQ(exe.f32(0x57a884), v.worker_bug_position.y);
    CHECK_EQ(exe.f32(0x57a888), v.worker_bug_position.z);
    CHECK_EQ(exe.f32(0x57a900), v.camera_yaw_after_ss1);
    // Zahlen im Code: Bytefolge innerhalb der Funktion.
    const auto in_code = [&](uint32_t start, size_t len, std::vector<uint8_t> pattern) {
        const auto b = exe.bytes(start, len);
        if (b.size() < pattern.size()) return false;
        return std::search(b.begin(), b.end(), pattern.begin(), pattern.end()) != b.end();
    };
    const auto le = [](uint8_t prefix, float f) {
        uint32_t u;
        std::memcpy(&u, &f, 4);
        std::vector<uint8_t> p;
        if (prefix) p.push_back(prefix);
        for (int i = 0; i < 4; ++i) p.push_back(static_cast<uint8_t>(u >> (8 * i)));
        return p;
    };
    CHECK(in_code(0x4e81b0, 0xf0, le(0, v.poptarget_red_param)));
    CHECK(in_code(0x4e81b0, 0xf0, le(0, v.poptarget_blue_param)));
    CHECK(in_code(0x4e81b0, 0xf0, {0x6a, static_cast<uint8_t>(v.poptarget_red)}));
    CHECK(in_code(0x4e81b0, 0xf0, {0x6a, static_cast<uint8_t>(v.poptarget_green)}));
    CHECK(in_code(0x4e81b0, 0xf0, {0x6a, static_cast<uint8_t>(v.poptarget_blue)}));
    CHECK(in_code(0x4e7ab0, 0x120, le(0x68, v.first_camera_seconds)));
    CHECK(in_code(0x4e6b20, 2903, le(0x68, v.second_camera_seconds)));
    CHECK(in_code(0x4e6b20, 2903, {0x83, 0x7d, 0x18, static_cast<uint8_t>(v.worker_bug_type)}));
    // Namen und Pfade.
    CHECK_EQ(exe.cstring(0x57b354), std::string(kC1m1aCagePath));
    CHECK_EQ(exe.cstring(exe.u32(0x57a9b0)), std::string(kC1m1aCageOpenTrack));
    CHECK_EQ(exe.cstring(exe.u32(0x57a9b4)), std::string(kC1m1aCageCloseTrack));
    CHECK_EQ(exe.cstring(0x57b2d8), std::string(kC1m1aReidLabel));
    CHECK_EQ(exe.cstring(0x57513c), std::string(kC1m1aLaunch));
    CHECK_EQ(exe.cstring(exe.u32(0x57a910)), std::string(kC1m1aWall4));
    CHECK_EQ(exe.cstring(exe.u32(0x57a914)), std::string(kC1m1aWall5));
    CHECK_EQ(exe.cstring(exe.u32(0x57a918)), std::string(kC1m1aWall7));
    // Logmarken, die das Skript wörtlich schreibt (ohne Zeilenumbruch; Formate mit Platzhaltern wie in der Exe).
    const std::vector<std::pair<uint32_t, std::string>> marks = {
        {0x57aef8, "C1M1A: Create"},
        {0x57af08, "C1M1A: Destroy"},
        {0x57aedc, "C1M1A: Play battle music"},
        {0x57b214, "C1M1A: Create in game units"},
        {0x57b46c, "C1M1A: Respawn Worker bug"},
        {0x57b2a0, "C1M1A: Find Special Units"},
        {0x57b2bc, "C1M1A: Special unit Reid"},
        {0x57b27c, "C1M1A: No Red   popup targets %d"},
        {0x57b258, "C1M1A: No Green popup targets %d"},
        {0x57b234, "C1M1A: No Blue  popup targets %d"},
        {0x57b2e0, "C1M1A: Initialise Event icons"},
        {0x57af70, "C1M1A: Begin mission"},
        {0x57ae20, "C1M1A: Dropship landed"},
        {0x57adf8, "C1M1A: Landing position  (%f,%f,%f)"},
        {0x57b410, "C1M1A: Enable Major Reid"},
        {0x57af50, "C1M1A: Dialog timer cleared"},
        {0x57b1f8, "C1M1A: Play SS1 dialogue"},
        {0x57b1dc, "C1M1A: Play SS2 dialogue"},
        {0x57b1c0, "C1M1A: Play SS4 dialogue"},
        {0x57b1a4, "C1M1A: Play SS5 dialogue"},
        {0x57b188, "C1M1A: Play SS7 dialogue"},
        {0x57b16c, "C1M1A: Play SS8 dialogue"},
        {0x57b134, "C1M1A: Play SS9 dialogue"},
        {0x57b150, "C1M1A: Play SS10 dialogue"},
        {0x57b118, "C1M1A: Play SS11 dialogue"},
        {0x57b0fc, "C1M1A: Play SS12 dialogue"},
        {0x57b0e0, "C1M1A: Play SS13 dialogue"},
        {0x57b094, "C1M1A: Play SS14 dialogue"},
        {0x57b0b0, "C1M1A: Play SS3 dialgoue. Stop issued (SS4)"},
        {0x57b064, "C1M1A: Play SS3 dialgoue. Stop issued (SS5)"},
        {0x57b01c, "C1M1A: Play SS3 dialgoue. Stop issued (SS7)"},
        {0x57b04c, "C1M1A: Stealth mode"},
        {0x57b004, "C1M1A: Aggressive mode"},
        {0x57afc8, "C1M1A: Berserk mode"},
        {0x57afe0, "C1M1A: PopUp targets 1 activated"},
        {0x57afa4, "C1M1A: PopUp targets 2 deactivated"},
        {0x57af88, "C1M1A: Mission completed"},
        {0x57aeac, "C1M1A: Mouse look checking disabled"},
        {0x57ae80, "C1M1A: Mouse look checking enabled"},
        {0x57ae60, "C1M1A: Worker bug killed ID=%d"},
        {0x57ae38, "C1M1A: Terran unit killed UnitID=%d"},
        {0x57adb0, "C1M1A: Terran awake UnitID=%d"},
        {0x57ad98, "C1M1A: Stop pressed"},
        {0x57b300, "C1M1A: Move pressed"},
        {0x57ad64, "C1M1A: Camera Control End (%d)"},
        {0x57ace0, "C1M1A: TalkingHead dialogue finished (soundID=%d) (STTH_DEF=%08x)."},
        {0x57acb4, "C1M1A: End dialog C1M1A_Dialogue_SS1 ()"},
        {0x57ac88, "C1M1A: End dialog C1M1A_Dialogue_SS2 ()"},
        {0x57aa00, "C1M1A: End dialog C1M1A_Dialogue_SS14 ()"},
        {0x57b330, "C1M1A: GetRMBEvent TRUE  (Hold=%f)"},
        {0x57b318, "C1M1A: Player stopped"},
        {0x57b3a4, "C1M1A: Player failed in objective %d (%s)"},
        {0x57b3f0, "C1M1A: Curr objective %d (%s)"},
        {0x57b3d0, "C1M1A: Next objective %d (%s)"},
        {0x57b42c, "C1M1A: Restart last objective %d (%s)"},
        {0x57b488, "C1M1A: Halt mission"},
        {0x57b374, "C1M1A: Open Bug cage"},
        {0x57b454, "C1M1A: Close Bug cage"},
    };
    for (const auto& [addr, text] : marks) CHECK_EQ(exe.cstring(addr), text + "\n");
    // Zeilen mit Dialogauszug in der Klammer (Entscheidung 13.15): nur bis zur Klammer vergleichen, der Auszug steht
    // nicht im Repo; das Skript schreibt "(...)".
    // clang-format off
    const std::vector<std::pair<uint32_t, std::string>> excerpts = {
        {0x57ac58, "C1M1A: End dialog C1M1A_Dialogue_SS3 ("},
        {0x57ac20, "C1M1A: End dialog C1M1A_Dialogue_SS4 ("},
        {0x57abec, "C1M1A: End dialog C1M1A_Dialogue_SS5 ("},
        {0x57abb4, "C1M1A: End dialog C1M1A_Dialogue_SS7 ("},
        {0x57ab68, "C1M1A: End dialog C1M1A_Dialogue_SS8 ("},
        {0x57ab38, "C1M1A: End dialog C1M1A_Dialogue_SS9 ("},
        {0x57ab04, "C1M1A: End dialog C1M1A_Dialogue_SS10 ("},
        {0x57aac4, "C1M1A: End dialog C1M1A_Dialogue_SS11 ("},
        {0x57aa7c, "C1M1A: End dialog C1M1A_Dialogue_SS12 ("},
        {0x57aa2c, "C1M1A: End dialog C1M1A_Dialogue_SS13 ("},
    };
    // clang-format on
    for (const auto& [addr, text] : excerpts) {
        const std::string s = exe.cstring(addr);
        CHECK_EQ(s.substr(0, text.size()), text);
        CHECK(s.size() > text.size() + 2 && s.substr(s.size() - 2) == ")\n");
    }
}

TEST("mission: C1M1A Zieltexte stehen in der Locale") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    // locale_get_string_offset(0x261, n) für die Ziele 1 bis 9 (Zeile 0x261 + 1 + n).
    for (int n = 1; n <= 9; ++n) CHECK(!loc->line(0x261, n).empty());
    // Mit Locale schreibt die Steuerung die Texte in die Logzeilen (Text nur zur Laufzeit, nicht im Repo).
    const LevelEntry level{5, "C1M1A"};
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng;
    std::vector<std::string> lines;
    MissionController::Links l;
    l.log = [&](std::string_view s) { lines.emplace_back(s); };
    l.locale_text = [&](int line) { return std::string(loc->line(line)); };
    const MissionController c(level, units, events, rng, std::move(l));
    CHECK_EQ(c.locale_text(0x263), std::string(loc->line(0x261, 1)));
}

TEST("mission: C1M1A Knotenauslöser im Wegnetz von c1m1a") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m1a");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    // Jeder Knoten, auf den das Skript hört, hat Bit 25 und ist Saatknoten der Region unter seinem Punkt.
    for (const char* note : {"SS1", "SS2", "SS4", "SS5", "SS7", "SS8", "Look", "NoLook"}) {
        const nav::NodeIndex n = mesh.find_by_note(note);
        REQUIRE(n != nav::kNoIndex);
        CHECK((mesh.node(n).flags & MissionController::kTriggerNodeFlag) != 0);
        const auto r = mesh.region_at(mesh.node(n).pos);
        if (!r) {
            test::fail(__FILE__, __LINE__, std::string("keine Region unter ") + note);
            continue;
        }
        CHECK_EQ(mesh.region(*r).node, n);
    }
    // Mauern und RZone tragen kein Bit 25.
    CHECK((mesh.node(mesh.find_by_note("Wall4")).flags & MissionController::kTriggerNodeFlag) == 0);
    // Steuerung mit dem echten Netz: Einheit läuft von SS1 nach SS2 und löst "node:SS2" aus.
    const LevelEntry level{5, "C1M1A"};
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng;
    MissionController::Links l;
    l.log = [](std::string_view) {};
    MissionController c(level, units, events, rng, std::move(l));
    c.set_nav(&mesh);
    Unit u;
    u.side = Side::Human;
    u.place(mesh.node(mesh.find_by_note("SS1")).pos, 0);
    const UnitId id = units.add(u);
    c.create();
    uint64_t cursor = events.next_seq();
    std::vector<std::string> seen;
    const auto run = [&] {
        events.begin_tick(events.tick() + 1);
        c.tick(kTick);
        events.read(cursor, [&](const GameEvent& e) {
            if (e.kind == EventKind::ScriptSignal && e.unit == id) seen.push_back(e.text);
        });
    };
    run();
    units.find(id)->position = mesh.node(mesh.find_by_note("SS2")).pos;
    run();
    const std::vector<std::string> want = {"node:SS1", "node:SS2"};
    CHECK(seen == want);
}

TEST("mission: C1M1A mit Steuerung und Wegnetz von c1m1a bis zum Sieg (Vorgaben ohne Engine)") {
    // Ganze Kette ohne Attrappe: MissionController lädt das Skript nach der Klasse, Dialoge enden nach der Vorgabe
    // (13.11, 3 s), Knoten lösen über die Regionen des echten Wegnetzes aus. Der Test bewegt nur die Spielfigur
    // (Lage, Geschwindigkeit, Modus) und meldet den Tod des Arbeiter-Bugs wie Bewegung, HUD und Waffen im Spiel.
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto file = nav::load_nav_file(fs, "c1m1a");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    nav::NavMesh mesh = built.take();
    const LevelEntry* level = level_by_name(level_table(), "C1M1A");
    REQUIRE(level != nullptr);
    game::units::UnitList units;
    game::EventQueue events;
    MsvcRand rng;
    std::vector<std::string> lines;
    MissionController::Links l;
    l.log = [&](std::string_view s) { lines.emplace_back(s); };
    MissionController c(*level, units, events, rng, std::move(l));
    c.set_nav(&mesh);
    const auto at = [&](const char* note) { return mesh.node(mesh.find_by_note(note)).pos; };
    Unit cadet;
    cadet.side = Side::Human;
    cadet.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
    cadet.place(at("SS1"), 0);
    const UnitId id = units.add(cadet);
    REQUIRE(c.load_script());
    c.create();
    uint64_t tick = 0;
    const auto run = [&](double seconds) {
        for (int i = 0; i < static_cast<int>(std::lround(seconds * 30)); ++i) {
            events.begin_tick(++tick);
            c.tick(kTick);
        }
    };
    const auto logged = [&](std::string_view s) { return std::find(lines.begin(), lines.end(), s) != lines.end(); };
    Unit& u = *units.find(id);
    const auto go = [&](const char* note, float speed) {
        u.velocity = {speed, 0, 0};
        u.position = at(note);
    };
    run(5.5);  // SS1 nach 1 s, Ende nach 3 s, Dialogzeit 1 s
    CHECK_EQ(c.status().objective, 2);
    go("SS2", 3);
    run(4.5);
    CHECK(logged("C1M1A: Play SS2 dialogue"));
    go("Look", 3);
    run(0.1);
    events.push(EventKind::CameraRotated);
    run(4.5);
    CHECK(logged("C1M1A: Play SS9 dialogue"));
    go("SS4", 3);
    run(3.2);
    CHECK_EQ(c.status().objective, 3);
    u.velocity = {};
    run(4.5);
    CHECK_EQ(c.status().objective, 4);
    u.behaviour = Behaviour::Stealth;
    run(4.5);
    go("SS5", 3);
    run(3.2);
    CHECK_EQ(c.status().objective, 5);
    u.velocity = {};
    run(4.5);
    CHECK_EQ(c.status().objective, 6);
    u.behaviour = Behaviour::Aggressive;
    run(4.5);
    go("SS7", 3);
    run(0.1);
    CHECK_EQ(c.status().objective, 7);
    u.velocity = {};
    run(4.5);
    CHECK_EQ(c.status().objective, 8);
    u.behaviour = Behaviour::Berserk;
    run(4.5);
    const auto* script = dynamic_cast<const C1m1aScript*>(c.script());
    REQUIRE(script != nullptr);
    Unit* worker = units.find(script->worker_bug());
    REQUIRE(worker != nullptr);
    worker->flags |= game::units::UnitDead;
    events.push(EventKind::UnitKilled, worker->id, id, worker->type);
    run(4.5);
    CHECK_EQ(c.status().objective, 9);
    go("SS8", 0);
    run(4.5);
    CHECK(logged("C1M1A: Mission completed"));
    CHECK(c.outcome() == MissionOutcome::Won);
    CHECK_EQ(c.status().outcome_reason, std::string("Mission completed"));
    CHECK(!logged("C1M1A: Player failed in objective 3 ()"));
    CHECK_EQ(script->failed_count(), 0);
}
