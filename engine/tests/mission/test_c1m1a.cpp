// Tests des Missionsskripts C1M1A (mission/scripts/c1m1a.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Dialogende, Kamera,
// Knoten, Drehen mit der rechten Maustaste, Bewegen und Anhalten, Stop-Knopf, Verhaltensmodus, Tod des Arbeiter-Bugs).
// Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knotenauslöser im
// Wegnetz von c1m1a (in test_c1m1a_data.cpp). Paket w6-missionsskript.
#include "dialogue_check.h"
#include "test.h"
#include "test_c1_host.h"
#include "test_exe_code.h"
#include "test_nav_load.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/pop_signals.h"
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

using namespace restta::mission::scripts;
using game::units::Behaviour;
using game::units::OrderKind;

namespace {

constexpr bool kBlocked = true;  // Verbindung gesperrt

// Attrappe der Missionssteuerung.
class FakeHost final : public c1test::HostBase {
public:
    FakeHost() : HostBase({5, "C1M1A"}) {}
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.model = req.model;
        u.flags = req.flags;
        u.kind = req.model.empty() ? game::units::UnitKind::Bug : game::units::UnitKind::Object;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        return units().add(u);
    }
    void play_dialogue(int number, std::string_view name, const DialogueDef& def) override {
        HostBase::play_dialogue(number, name, def);
        status().dialogue = std::string(name);
    }
    std::string locale_text(int line) const override { return "Text" + std::to_string(line); }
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
        cadet = host.units().add(c);
        Unit r;
        r.side = Side::Human;
        r.label = "Reid";
        r.flags = game::units::UnitAsleep;
        reid = host.units().add(r);
        for (const int t : {0x2c, 0x2c, 0x2b, 0x2a, 0x2a, 0x2a}) {
            Unit p;
            p.side = Side::Computer;
            p.kind = game::units::UnitKind::Structure;
            p.type = static_cast<game::units::TypeId>(t);
            host.units().add(p);
        }
        script.create(host);
    }
    void step(int n = 1) {
        for (int i = 0; i < n; ++i) {
            host.events().begin_tick(++tick_no);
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
        host.events().push(e);
        step();
    }
    // Ende des Dialogs abwarten (1 s, Logzeile "Dialog timer cleared").
    void settle() { step(32); }
    void node(std::string_view note, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = unit == kNoUnit ? cadet : unit;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        host.events().push(e);
        step();
    }
    void signal(std::string_view text) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(text);
        host.events().push(e);
        step();
    }
    void velocity(float v) { host.units().find(cadet)->velocity = {v, 0, 0}; }
    void mode(Behaviour b) {
        host.units().find(cadet)->behaviour = b;
        host.events().push(EventKind::ModeChanged, cadet, kNoUnit, static_cast<int32_t>(b));
        step();
    }
    void order(OrderKind k) {
        ++serial;
        host.events().push(EventKind::OrderIssued, cadet, kNoUnit, static_cast<int32_t>(k),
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
    for (const GameEvent& e : r.host.events().events()) {
        if (e.kind != EventKind::ScriptSignal) continue;
        n241 += e.text == kSignalPopTarget241 && e.b == 0 ? 1 : 0;
        if (e.text == game::kSignalPopTarget242) {
            ++n242;
            CHECK_NEAR(e.value, e.a == 0x2c ? 0.08 : 0.065, 1e-6);
        }
        icons += e.text == kSignalEventIcon ? 1 : 0;
    }
    CHECK_EQ(n241, 2);
    CHECK_EQ(n242, 2);
    CHECK_EQ(icons, 1);
}

namespace {

void won_objectives_0_1(Run& r) {
    // Ziel 0: Begin mission, Landung an SS1, Spielfigur, Reid geweckt, Kamerafahrt 10 s, Zieltext 1.
    r.step();
    CHECK(r.logged("C1M1A: Begin mission"));
    CHECK(r.logged("C1M1A: Dropship landed"));
    CHECK(r.logged(line_of("C1M1A: Landing position  (%f,%f,%f)", 201.768997f, 280.029266f, 9.578007f)));
    CHECK(r.logged("C1M1A: Enable Major Reid"));
    CHECK(!r.host.units().find(r.reid)->has(game::units::UnitAsleep));
    CHECK(r.host.units().find(r.reid)->has(game::units::UnitPassable));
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
}

void won_objectives_2_3(Run& r) {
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
        r.host.events().push(e);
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
}

void won_objectives_4_7(Run& r) {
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
    r.host.events().push(EventKind::UnitStopped, r.cadet);
    r.step(2);
    CHECK(r.logged("C1M1A: Play SS7 dialogue"));
    CHECK_EQ(r.script.objective(), 8);
    r.velocity(0.0f);
    r.finish_dialogue(3);
    r.finish_dialogue(7);
    CHECK(r.logged("C1M1A: End dialog C1M1A_Dialogue_SS7 (...)"));
    CHECK(r.logged("C1M1A: Open Bug cage"));
}

void won_objectives_8_9(Run& r) {
    // Ziel 8: Berserk, dann den Arbeiter-Bug töten (andere Bugs zählen nicht).
    r.mode(Behaviour::Berserk);
    CHECK(r.logged("C1M1A: Berserk mode"));
    r.step();
    CHECK((r.script.bits2() & kBit2Berserk) != 0);
    r.finish_dialogue(9);
    r.settle();
    // Treffer auf den Bug (ohne Wirkung auf das Skript), dann Tod.
    r.host.events().push(EventKind::UnitDamaged, r.script.worker_bug(), r.cadet);
    r.host.events().push(EventKind::UnitKilled, 99, r.cadet, 0x1c);
    r.step();
    CHECK(!r.logged("C1M1A: Play SS14 dialogue"));
    const UnitId worker = r.script.worker_bug();
    r.host.units().find(worker)->flags |= game::units::UnitDead;
    r.host.events().push(EventKind::UnitKilled, worker, r.cadet, 0x1b);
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
    CHECK_EQ(r.host.status().objective, 10);
    // Reihenfolge der Dialoge.
    const std::vector<int> want = {1, 2, 9, 3, 4, 9, 3, 5, 10, 3, 7, 9, 14, 8};
    CHECK(r.host.dialogues == want);
    // Danach bleibt das Skript stehen.
    r.step(60);
    CHECK_EQ(r.count("C1M1A: Mission completed"), 1);
}

}  // namespace

TEST("mission: C1M1A Ablauf von Ziel 0 bis Mission completed (Won)") {
    Run r;
    won_objectives_0_1(r);
    won_objectives_2_3(r);
    won_objectives_4_7(r);
    won_objectives_8_9(r);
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
    const Unit* cadet = r.host.units().find(r.cadet);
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
    for (const GameEvent& e : s.host.events().events())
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
    GameEvent e;
    e.kind = EventKind::CameraRotated;
    e.value = 1.25f;
    r.host.events().push(e);
    r.step();
    CHECK_EQ(r.count("C1M1A: GetRMBEvent TRUE  (Hold=1.250000)"), 0);
    r.node("Look");
    r.host.events().push(e);
    r.step(5);
    CHECK_EQ(r.count("C1M1A: GetRMBEvent TRUE  (Hold=1.250000)"), 5);
    CHECK(!r.logged("C1M1A: Play SS9 dialogue"));
    r.finish_dialogue(2);
    r.settle();
    CHECK(r.logged("C1M1A: Play SS9 dialogue"));
    CHECK_EQ(r.count("C1M1A: Play SS9 dialogue"), 1);
    // NoLook schaltet die Prüfung ab und zeigt Zieltext 1.
    r.node("Look");
    r.node("NoLook");
    CHECK(r.logged("C1M1A: Mouse look checking disabled"));
    CHECK_EQ(r.host.objective_lines.back(), 0x261 + 1 + 1);
    const int held = r.count("C1M1A: GetRMBEvent TRUE  (Hold=1.250000)");
    r.host.events().push(e);
    r.step();
    CHECK_EQ(r.count("C1M1A: GetRMBEvent TRUE  (Hold=1.250000)"), held);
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
    for (const nav::LinkIndex l : mesh.node(mesh.find_by_note("Wall4")).links) mesh.set_link_blocked(l, kBlocked);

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
