// Tests des Missionsskripts C1M7 (mission/scripts/c1m7.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Der Test erzeugt nur Ereignisse, die Spieler und Systeme im Spiel erzeugen würden (Knoten betreten,
// Dialogende, Zeit, Tod von Bugs und Einheiten, Ende einer gestarteten Skriptsequenz, Bewegung, Rückholboot,
// Einsteigen in der Rückholzone). Mit RESTTA_DATA: Pfade und Kamera der Sequenzen in der Installation; Tabellen,
// Logmarken, Code-Konstanten, Wegnetz und Platzierung in test_c1m7_data.cpp. Pakete w7-skripte-c1m6, w8-c1m6.
#include "test.h"
#include "test_c1_files.h"
#include "test_c1_run.h"

#include "core/files.h"
#include "mission/level_table.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m7.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_mesh.h"
#include "test_nav_load.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using namespace restta::mission::scripts;
using game::units::OrderKind;

namespace {

// Attrappe der Missionssteuerung.
class FakeHost final : public c1test::HostBase {
public:
    FakeHost() : HostBase({14, "C1M7"}) {}
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.model = req.model;
        u.flags = req.flags;
        u.label = req.label;
        u.kind = !req.model.empty()        ? game::units::UnitKind::Object
                 : req.side == Side::Human ? game::units::UnitKind::Soldier
                                           : game::units::UnitKind::Structure;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        return units().add(u);
    }
    std::optional<CameraLook> camera_look() const override { return look; }

    std::optional<CameraLook> look;  // Blick der Kamera (leer: wie ohne Kamera)
};

UnitId add_unit(FakeHost& h, vec3 p, c1test::UnitSpec spec) {
    spec.position = p;
    return h.units().add(c1test::unit_of(spec));
}

// Szene wie die Platzierung von c1m7: Strike-Team (Leutnant Platz 0, Soldat Platz 6), Zim, Sigma 5 ("Troop01" bis
// "Troop05"), vier Begleiter (schlafen, unsichtbar), Spucker an den Zonen, Wanzenlöcher zweier Wellen.
struct Run : c1test::SeenRun<FakeHost, C1m7Script> {
    UnitId lieutenant = kNoUnit, trooper = kNoUnit, zim = kNoUnit;
    std::vector<UnitId> troops, escorts, spitters, holes;

    Run() {
        host.nodes = {{"LZ", {517.0f, 60.0f, 21.0f}},
                      {"SS6", {730.0f, 380.0f, 3.0f}},
                      {"RZone", {1220.0f, 830.0f, 12.0f}},
                      {"Left", {870.0f, 1200.0f, 1.0f}},
                      {"Right", {910.0f, 1200.0f, 1.0f}}};
        lieutenant = add_unit(host, {520, 70, 22},
                              {Side::Human, "", game::units::UnitLeader | game::units::UnitStrikeTeam, -1, 0});
        trooper = add_unit(host, {522, 70, 22}, {Side::Human, "", game::units::UnitStrikeTeam, -1, 6});
        zim = add_unit(host, {879.8f, 1195.7f, 2.6f}, {Side::Human, "ZIM", game::units::UnitAsleep});
        const vec3 tp[5] = {{874, 1187.5f, 0.2f},
                            {882, 1186.5f, 0},
                            {916.5f, 1196.5f, 0.1f},
                            {885.6f, 1206, 0},
                            {903.5f, 1207.7f, 0.8f}};
        for (int i = 0; i < 5; ++i) {
            char label[16];
            std::snprintf(label, sizeof label, "Troop%02d", i + 1);
            troops.push_back(add_unit(host, tp[i], {Side::Human, label, game::units::UnitAsleep}));
        }
        for (int i = 0; i < 4; ++i)
            escorts.push_back(add_unit(host, {1263, 850.0f - 5 * i, 16},
                                       {Side::Human, "Escort", game::units::UnitAsleep | game::units::UnitHidden}));
        // Spucker: zwei an Zone a, einer an Zone b (beide im Umkreis von 110 m um 0x574c98), einer weit weg.
        for (const vec3 p : {vec3{830, 1220, 11}, vec3{835, 1224, 11}, vec3{945, 1234, 11}, vec3{264, 544, 17}})
            spitters.push_back(add_unit(host, p, {Side::Computer, "", 0, 0x18}));
        for (const char* l : {"1_1", "1_2", "2_1"})
            holes.push_back(add_unit(host, {100, 100, 0}, {Side::Computer, l, 0, 0x22}));
        script.create(host);
        collect();
    }
    void finish_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.b = 200 + number;
        const C1m7Dialogue* d = c1m7_dialogue(number);
        e.text = "C1M7_Dialogue_" + std::string(d ? d->tag : "");
        host.events().push(e);
        step();
    }
    void node(std::string_view note, UnitId unit = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.unit = unit == kNoUnit ? lieutenant : unit;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        host.events().push(e);
        step();
    }
    // Rückholung: Einheit betritt die aktive Zone mit Schalter 0x3 und geht an Bord (UnitRetrieved), die Rückholung
    // blendet sie aus (retrieval.h).
    void board(UnitId id) {
        if (Unit* u = host.units().find(id)) u->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
        push(EventKind::UnitRetrieved, id);
    }
    int old_signals() const {
        int n = 0;
        for (const GameEvent& e : seen)
            for (const char* s :
                 {"c1m7_msg", "c1m7_sse", "c1m7_rzone", "sequence_end", "unit_retrieved", "c1m7_unit_msg"})
                if (e.kind == EventKind::ScriptSignal && e.text == s) ++n;
        return n;
    }
    void kill(UnitId id) {
        Unit* u = host.units().find(id);
        u->flags |= game::units::UnitDead;
        u->health = 0;
        host.events().push(EventKind::UnitKilled, id, kNoUnit, static_cast<int32_t>(u->type));
        step();
    }
    size_t index_of(std::string_view line) const {
        return static_cast<size_t>(std::find(host.lines.begin(), host.lines.end(), std::string(line)) -
                                   host.lines.begin());
    }
    std::vector<GameEvent> signals(std::string_view text) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == text) out.push_back(e);
        return out;
    }
    // Nachrichten an Einheiten (EventKind::UnitControl, 13.73) mit Nummer msg.
    std::vector<GameEvent> controls(int32_t msg) const {
        std::vector<GameEvent> out;
        for (const GameEvent& e : events(EventKind::UnitControl))
            if (e.a == msg) out.push_back(e);
        return out;
    }
    // Landung bis SS6 (Dialoge SS1, SS2, SS4 zu Ende, Sequenz SS6 läuft).
    void to_ss6() {
        step();
        seconds(5.4);
        node("SS1");
        finish_dialogue(kC1m7Ss1);
        node("SS2");
        finish_dialogue(kC1m7Ss2);
        seconds(20.2);
        seconds(15.2);
        finish_dialogue(kC1m7Ss4);
        node("SS5");
        node("SS6");
    }
    // Kurzweg bis "Haul the brain away" (wie der Ablauf im Siegtest, ohne Prüfungen).
    void to_haul() {
        to_ss6();
        sequence_ended(kC1m7SeqSs5);
        sequence_ended(kC1m7SeqSs6);
        node("SS7");
        finish_dialogue(kC1m7Ss7);
        seconds(17.2);
        finish_dialogue(kC1m7Ss7b);
        node("SS8");
        for (size_t i = 0; i < 3; ++i) kill(spitters[i]);
        for (size_t i = 0; i < 5; ++i) host.units().find(troops[i])->place(c1m7_sigma5_targets()[i].p, 0);
        step();
    }
    // Ganzer Weg zum Sieg (wie der Ablauf im Siegtest, ohne Prüfungen).
    void win() {
        to_haul();
        seconds(17.2);
        finish_dialogue(kC1m7Ss8);
        seconds(5.2);
        host.units().find(lieutenant)->place(c1m7_escort_targets()[0].p, 0);
        step();
        for (const UnitId id : {lieutenant, trooper, script.desilva()}) board(id);
        step();
        for (size_t i = 0; i < 4; ++i) node("RZone", escorts[i]);
        step();
        seconds(4.2);
    }
    bool has_flag(UnitId id, uint32_t f) const {
        const Unit* u = host.unit_list().find(id);
        return u && u->has(f);
    }
};

std::string fmt3(const char* fmt, double a, double b, double c) {
    char buf[160];
    std::snprintf(buf, sizeof buf, fmt, a, b, c);
    return buf;
}

// Ablauf, Teil 1: Landung, Kamerahalte 4 und 5, Kamera frei.
void land(Run& r, const C1m7Values& v) {
    // Zustand 0: Landung am Knoten LZ, Blick (0, 1, 0), Kamera Halt 4 für 4 s, Ziel 1.
    r.step();
    CHECK(r.logged("C1M7: Begin mission"));
    CHECK(r.logged("C1M7: Dropship landed"));
    CHECK(r.logged(fmt3("C1M7: Landing point (%f,%f,%f)", 517.0, 60.0, 21.0)));
    const auto launch = r.signals(kSignalC1m7Launch);
    REQUIRE(launch.size() == 1);
    CHECK_EQ(launch[0].pos.x, 517.0f);
    CHECK_NEAR(launch[0].value, 1.5707963, 1e-6);
    CHECK_EQ(r.script.state(), 1);
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 1);
    REQUIRE(r.host.cameras.size() == 1);
    CHECK_EQ(r.host.cameras[0].eye_from.x, c1m7_camera_keys()[4].eye.x);
    CHECK_EQ(r.host.cameras[0].seconds, 4.0f);
    CHECK(r.logged("C1M7: Make Strike team non-passive"));
    CHECK(r.logged("C1M7: Squad1 Slot=0 UnitID=" + std::to_string(r.lieutenant) + " set to non-passive"));
    CHECK(r.logged("C1M7: Squad2 Slot=0 UnitID=" + std::to_string(r.trooper) + " set to non-passive"));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.landing_sound) != r.host.effects.end());
    // Zustand 1: nach 4 s Halt 5 für 1 s, nach 5,25 s Kamera frei.
    r.seconds(4.1);
    REQUIRE(r.host.cameras.size() == 2);
    CHECK_EQ(r.host.cameras[1].eye_from.y, c1m7_camera_keys()[5].eye.y);
    CHECK_EQ(r.host.releases, 0);
    r.seconds(1.2);
    CHECK_EQ(r.host.releases, 1);
}

// Teil 2: Dialoge SS1 und SS2, Absturz, SS4 und der Peilsender von DeSilva.
void dialogues_to_beacon(Run& r, const C1m7Values& v) {
    // SS1 über den Knoten, SS2 nach 20 s ohne Dialog.
    r.node("SS1");
    CHECK(r.logged("C1M7: Play SS1 dialogue"));
    CHECK_EQ(r.host.dialogue_names.back(), std::string("C1M7_Dialogue_SS1"));
    CHECK_EQ(r.host.last_def.speech, 0xa0);
    r.finish_dialogue(kC1m7Ss1);
    CHECK(r.logged("C1M7: TalkingHead dialogue finished (soundID=201) (STTH_DEF=005749c8)."));
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS1 (DeSilva report)"));
    r.seconds(2.1);
    CHECK(r.logged("C1M7: Dialog timer cleared"));
    r.seconds(18.5);
    CHECK(r.logged("C1M7: Play SS2 dialogue"));
    r.finish_dialogue(kC1m7Ss2);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS2 (Barrie report)"));
    CHECK_EQ(r.script.state(), 2);
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 2);
    // Zustand 2: Absturz nach 20 s, SS4 nach weiteren 15 s, DeSilva sichtbar, Peilsender nach dem Ende von SS4.
    r.seconds(20.2);
    CHECK(r.logged("C1M7: Play SS3 crash sound"));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.crash_sound) != r.host.effects.end());
    CHECK(!r.logged("C1M7: Play SS4 dialogue"));
    r.seconds(15.2);
    CHECK(r.logged("C1M7: Play SS4 dialogue"));
    CHECK(!r.has_flag(r.script.desilva(), game::units::UnitHidden));
    r.finish_dialogue(kC1m7Ss4);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS4 (DeSilva distress call)"));
    CHECK(r.logged("C1M7: DeSilva activates beacon"));
    const auto beacon = r.events(EventKind::BeaconSound);
    REQUIRE(beacon.size() == 1u);
    CHECK_EQ(beacon.front().a, v.beacon_sound);
    CHECK_EQ(beacon.front().pos.x, r.host.nodes.at("SS6").x);
}

// Teil 3: SS5 und SS6, DeSilva im Strike-Team.
void rescue_desilva(Run& r) {
    // SS6 vor SS5 wirkt nicht; SS5 startet die Sequenz mit der Felswand und öffnet die Mauern.
    r.node("SS6");
    CHECK(!r.logged("C1M7: Rescue DeSilva triggered (SS6)"));
    r.node("SS5");
    CHECK(r.logged("C1M7: Tanker triggered (SS5)"));
    CHECK(r.logged("C1M7: Enabling Wall links"));
    auto seq = r.events(EventKind::SequenceStart);
    REQUIRE(seq.size() == 1);
    CHECK_EQ(seq[0].a, static_cast<int32_t>(kC1m7SeqSs5));
    CHECK_EQ(seq[0].text, std::string("Export/SSE/c1m7/c1m7_SS5.SSE"));
    CHECK_EQ(seq[0].b, game::kSequenceCamera);
    CHECK_EQ(seq[0].unit, r.script.rockwall());
    r.node("SS6");
    CHECK(r.logged("C1M7: Rescue DeSilva triggered (SS6)"));
    CHECK(r.logged("C1M7: DeSilva deactivates beacon"));
    seq = r.events(EventKind::SequenceStart);
    REQUIRE(seq.size() == 2);
    CHECK_EQ(seq.back().a, static_cast<int32_t>(kC1m7SeqSs6));
    CHECK_EQ(seq.back().unit, r.script.desilva());
    const auto beacon = r.events(EventKind::BeaconSound);
    REQUIRE(beacon.size() == 2u);
    CHECK_EQ(beacon.back().a, -1);
    // Ende der Sequenz SS5 wirkt nicht, Ende von SS6: DeSilva frei und im Strike-Team, Ziel 1.
    REQUIRE(r.sequence_ended(kC1m7SeqSs5));
    CHECK(!r.script.desilva_joined());
    CHECK(r.logged("C1M7: Scripted Sequence Dying (pSSTask=00000001) (pSSDef=00575278)"));
    REQUIRE(r.sequence_ended(kC1m7SeqSs6));
    CHECK(r.script.desilva_joined());
    CHECK(r.has_flag(r.script.desilva(), game::units::UnitStrikeTeam));
    CHECK(!r.has_flag(r.script.desilva(), game::units::UnitAsleep));
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 1);
}

// Teil 4: SS7 und SS7B, Spucker an den Zonen, Bergen vorbereiten.
void zim_and_spitters(Run& r) {
    // SS7 nach 40 s, SS7B nach weiteren 17 s; Ende von SS7B: Zustand 3, Ziel 3.
    r.seconds(36.0);
    CHECK(!r.logged("C1M7: Play SS7 dialogue (Zim distress call)"));
    r.seconds(4.1);
    CHECK(r.logged("C1M7: Play SS7 dialogue (Zim distress call)"));
    r.finish_dialogue(kC1m7Ss7);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS7 (Zim distress call)"));
    r.seconds(17.2);
    CHECK(r.logged("C1M7: Play SS7B dialogue (Barrie responds to Zim distress call)"));
    r.finish_dialogue(kC1m7Ss7b);
    CHECK(r.logged("C1M7: Barrie activates beacon"));
    CHECK_EQ(r.script.state(), 3);
    CHECK_EQ(r.host.objective_lines.back(), 0x2c7 + 1 + 3);
    // SS8: Spucker greifen Sigma 5 an (drei nahe, x links von 891 zwei).
    r.node("SS8");
    CHECK(r.logged("C1M7: Spitters attacking Sigma5 triggered"));
    CHECK(r.logged("C1M7: Left  spitters attack Sigma5 = 2"));
    CHECK(r.logged("C1M7: Right spitters attack Sigma5 = 1"));
    CHECK(r.host.units().find(r.spitters[0])->order.kind == OrderKind::Move);
    CHECK(r.host.units().find(r.spitters[3])->order.kind == OrderKind::None);
    CHECK(!r.logged("C1M7: Prepare to haul brain"));
    CHECK_EQ(r.script.spitters_near(), 3);
    // Spucker an den Zonen tot (Waffen): Bergen vorbereiten, Zim und Sigma 5 laufen zu ihren Zielen.
    r.kill(r.spitters[0]);
    r.kill(r.spitters[1]);
    CHECK(!r.logged("C1M7: Prepare to haul brain"));
    r.kill(r.spitters[2]);
    CHECK_EQ(r.count("C1M7: Spit bug killed"), 3);
    CHECK(r.logged("C1M7: Prepare to haul brain"));
    CHECK(r.logged("C1M7: Enable Sigma5"));
    CHECK(r.logged("C1M7: Make Sigma5 non-passive"));
}

// Teil 5: Weg aus der Grube, Bergen mit Kamerafahrt, Dialog SS8, Begleiter frei.
void haul_brain(Run& r, const C1m7Values& v) {
    // Steuerblock 0x20 mit 4 an Zim und die fünf Soldaten als eigene Art (13.73), für den Weg aus der Grube.
    const auto cost = r.controls(game::kUnitControlCostClass);
    REQUIRE(cost.size() == 6u);
    CHECK_EQ(cost[0].unit, r.zim);
    for (size_t i = 0; i < 5; ++i) CHECK_EQ(cost[i + 1].unit, r.troops[i]);
    for (const GameEvent& e : cost) CHECK_EQ(e.b, 4);
    r.step();
    CHECK(r.logged("C1M7: Found Zima and Sigma5 troopers"));
    CHECK(r.logged("C1M7: Zim deactivates beacon"));
    const Unit* z = r.host.units().find(r.zim);
    CHECK(z->order.kind == OrderKind::Move);
    CHECK_EQ(z->order.point.x, v.zim_target.p.x);
    CHECK(!z->has(game::units::UnitAsleep));
    CHECK(z->has(game::units::UnitPassable));
    for (const UnitId id : r.troops) CHECK(r.has_flag(id, game::units::UnitPassable));
    // Bewegung: die Soldaten kommen an und stehen.
    for (int i = 0; i < 4; ++i)
        r.host.units()
            .find(r.troops[static_cast<size_t>(i)])
            ->place(c1m7_sigma5_targets()[static_cast<size_t>(i)].p, 0);
    r.step();
    CHECK(!r.logged("C1M7: Haul the brain away (SS8)"));
    r.host.units().find(r.troops[4])->place(c1m7_sigma5_targets()[4].p, 0);
    r.step();
    CHECK(r.logged("C1M7: Haul the brain away (SS8)"));
    CHECK(r.logged("C1M7: Sigma5 begins hauling brain to exit"));
    // Halt 1 des Bergens hält die Kamera; die zweite Einstellung kommt nach 7 s, SS8 nach 17 s.
    CHECK(r.script.camera_held());
    const int releases = r.host.releases;
    r.seconds(7.2);
    CHECK(r.logged("C1M7: Set 2nd camera shot for hauling sequence"));
    r.seconds(10.0);
    CHECK(r.logged("C1M7: Play SS8 dialogue (Cleared for retrieval)"));
    CHECK(r.last_zone_action() == RetrievalAction::Activate);
    CHECK_EQ(r.events(EventKind::RetrievalZone).back().text, std::string("RZone"));
    CHECK_EQ(r.host.releases, releases);
    r.finish_dialogue(kC1m7Ss8);
    CHECK(r.logged("C1M7: End dialog C1M7_Dialogue_SS8 (Cleared for retrieval)"));
    CHECK(r.logged("C1M7: Camera shot for hauling sequence finished"));
    CHECK_EQ(r.host.releases, releases + 1);
    CHECK(!r.script.camera_held());
    CHECK(r.logged("C1M7: Retrieval boat landed"));
    CHECK(r.logged("C1M7: Enable escorts"));
    CHECK_EQ(r.script.state(), 5);
    for (const UnitId e : r.escorts) {
        CHECK(!r.has_flag(e, game::units::UnitHidden));
        CHECK(r.host.units().find(e)->order.kind == OrderKind::Move);
    }
}

// Teil 6: Leuchtfeuer, SS9, Rückholung des Strike-Teams.
void retrieve_strike_team(Run& r) {
    // Zustand 5: Leuchtfeuer nach 5 s; das Strike-Team erreicht die Zone (Kamera folgt), SS9.
    r.seconds(5.2);
    CHECK(r.logged("C1M7: Create flares for retrieval"));
    CHECK_EQ(r.signals(kSignalC1m7Flare).size(), 4u);
    r.host.units().find(r.lieutenant)->place(c1m7_escort_targets()[0].p, 0);
    r.step();
    CHECK(r.logged("C1M7: Play SS9 dialogue (Rouch necks dialogue)"));
    // Rückholung (MISSCONT, Zone mit Schalter 0x3): wer die Zone betritt, geht ohne Ruf an Bord. "call retrieval"
    // hat in C1M7 keinen Fall.
    CHECK(!r.logged("C1M7: Player troopers retrieved"));
    r.push(EventKind::RetrievalCalled, r.lieutenant);
    CHECK_EQ(r.script.state(), 5);
    r.board(r.lieutenant);
    r.board(r.trooper);
    CHECK(!r.logged("C1M7: Player troopers retrieved"));
    r.board(r.script.desilva());
    CHECK_EQ(r.script.retrieved_count(), 3u);
    CHECK(r.logged("C1M7: Player troopers retrieved"));
    CHECK(r.logged("C1M7: Retrieval escort leave"));
    CHECK(r.logged("C1M7: Play victory music"));
    CHECK_EQ(r.host.music.back(), 8);
    CHECK(r.last_zone_action() == RetrievalAction::Deactivate);
    CHECK_EQ(r.script.state(), 6);
    CHECK_EQ(r.host.units().find(r.escorts[0])->order.point.x, 1220.0f);
    // Halt 3 (Abzug der Begleiter) hält die Kamera bis zum Sieg (das Original gibt ihn nie frei).
    CHECK(r.script.camera_held());
    // Ein spätes Rückholboot setzt Zustand 6 nicht zurück (ABWEICHUNG, c1m7.cpp).
    r.push(EventKind::RetrievalBoatLanded);
    CHECK_EQ(r.script.state(), 6);
}

// Teil 7: Begleiter zurückgeholt, Sieg, Kamera und Reihenfolge der Logmarken.
void retrieve_escorts_and_win(Run& r) {
    // Zustand 6: Begleiter in der Zone, je einer zurückgeholt; danach 4 s bis zum Sieg.
    for (size_t i = 0; i < 4; ++i) {
        r.node("RZone", r.escorts[i]);
        CHECK(r.logged("C1M7: Escort retrieved UnitID=" + std::to_string(r.escorts[i])));
    }
    CHECK_EQ(r.script.escorts_retrieved(), 4);
    CHECK_EQ(r.host.removed.size(), 4u);
    r.step();
    CHECK(r.logged("C1M7: Retrieval escort troopers retrieved"));
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(4.2);
    CHECK(r.logged("C1M7: Mission completed"));
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK_EQ(r.script.state(), 7);
    CHECK(!r.script.camera_held());  // ABWEICHUNG: Halt 3 beim Sieg frei
    CHECK_EQ(r.old_signals(), 0);
    // Jede Kamerafahrt des Ablaufs ist freigegeben: Halte 4/5 (Landung), 1/2 (Bergen), 3 (Abzug).
    CHECK_EQ(r.host.cameras.size(), 5u);
    CHECK_EQ(r.host.releases, 3);
    // Reihenfolge der wichtigsten Logmarken.
    CHECK(r.index_of("C1M7: Dropship landed") < r.index_of("C1M7: Play SS1 dialogue"));
    CHECK(r.index_of("C1M7: Haul the brain away (SS8)") <
          r.index_of("C1M7: Play SS8 dialogue (Cleared for retrieval)"));
    CHECK(r.index_of("C1M7: Retrieval escort leave") < r.index_of("C1M7: Mission completed"));
    CHECK(r.script.debug_state().find("c1m7_zustand: 7") != std::string::npos);
}

}  // namespace

TEST("mission: C1M7 Fabrik liefert das Skript") {
    const auto s = make_c1m7();
    REQUIRE(s != nullptr);
    CHECK_EQ(s->name(), std::string_view("C1M7"));
}

TEST("mission: C1M7 Create legt DeSilva, Felswand, Leuchtfeuer und Gehirn an und findet die Truppen") {
    Run r;
    const C1m7Values& v = c1m7_values();
    CHECK(r.logged("C1M7: Create"));
    CHECK(r.logged("C1M7: Set retrieval zone"));
    CHECK(r.logged("C1M7: Play battle music"));
    REQUIRE(r.host.music.size() == 1);
    CHECK_EQ(r.host.music[0], 16);
    CHECK(r.logged("C1M7: Create in game units"));
    // DeSilva, Felswand, zwei Leuchtfeuer, Gehirn.
    REQUIRE(r.host.spawns.size() == 5);
    CHECK_EQ(r.host.spawns[0].type, 0x86);
    CHECK_EQ(r.host.spawns[0].label, std::string("DeSilva"));
    CHECK(r.host.spawns[0].side == Side::Human);
    CHECK_EQ(r.host.spawns[0].position.x, 733.0f);
    CHECK_EQ(r.host.spawns[1].type, 0x45);
    CHECK(r.host.spawns[1].side == Side::Computer);
    CHECK_EQ(r.host.spawns[1].position.z, 50.0f);
    CHECK_EQ(r.host.spawns[2].model, std::string("Export/Pows/flare.pow"));
    CHECK_EQ(r.host.spawns[3].position.x, c1m7_flares()[1].p.x);
    CHECK_EQ(r.host.spawns[4].model, std::string("Export/Pows/capturedbrain.pow"));
    CHECK_EQ(r.host.spawns[4].position.y, v.brain_position.p.y);
    // Truppen: DeSilva schläft und ist unsichtbar, Zim und Sigma 5, vier Begleiter.
    CHECK(r.script.desilva() != kNoUnit);
    CHECK(r.has_flag(r.script.desilva(), game::units::UnitAsleep));
    CHECK(r.has_flag(r.script.desilva(), game::units::UnitHidden));
    CHECK_EQ(r.script.zim(), r.zim);
    for (int i = 0; i < 5; ++i) CHECK_EQ(r.script.troop(i), r.troops[static_cast<size_t>(i)]);
    CHECK(r.logged("C1M7: Found Sigma5 trooper <Troop01> UnitID=" + std::to_string(r.troops[0])));
    CHECK_EQ(r.script.escort_count(), 4);
    CHECK_EQ(r.count("C1M7: Found Escort trooper UnitID=" + std::to_string(r.escorts[0])), 1);
    CHECK(r.logged("C1M7: Initialise Event icons"));
    CHECK(r.logged("C1M7: Protect Sigma 5"));
    CHECK(r.logged("C1M7: Protect escorts"));
    CHECK(r.has_flag(r.zim, game::units::UnitInvulnerable));
    CHECK(r.has_flag(r.troops[4], game::units::UnitInvulnerable));
    CHECK(r.has_flag(r.escorts[3], game::units::UnitInvulnerable));
    CHECK(r.logged("C1M7: Disabling Wall links"));
    // Rückholzone angelegt (Schalter 0x3), zwei Symbole, zwei Kartenmarken, zwei Leuchtfeuer; keine Sequenz.
    const auto rz = r.events(EventKind::RetrievalZone);
    REQUIRE(rz.size() == 1);
    CHECK_EQ(rz[0].a, static_cast<int32_t>(RetrievalAction::Create));
    CHECK_EQ(rz[0].b, kC1m7ZoneFlags);
    CHECK_EQ(rz[0].text, std::string("RZone"));
    CHECK_EQ(rz[0].pos.x, 1220.0f);
    CHECK_EQ(r.signals(kSignalC1m7Marker).size(), 4u);
    CHECK_EQ(r.signals(kSignalC1m7Flare).size(), 2u);
    CHECK(r.events(EventKind::SequenceStart).empty());
    CHECK_EQ(r.old_signals(), 0);
    CHECK_EQ(r.script.state(), 0);
    // Logzeilen in der Reihenfolge des Originals.
    CHECK(r.index_of("C1M7: Create") < r.index_of("C1M7: Set retrieval zone"));
    CHECK(r.index_of("C1M7: Set retrieval zone") < r.index_of("C1M7: Play battle music"));
    CHECK(r.index_of("C1M7: Create in game units") < r.index_of("C1M7: Initialise Event icons"));
    CHECK(r.index_of("C1M7: Protect escorts") < r.index_of("C1M7: Disabling Wall links"));
}

TEST("mission: C1M7 Ablauf von der Landung bis Mission completed (Won)") {
    Run r;
    const C1m7Values& v = c1m7_values();
    land(r, v);
    dialogues_to_beacon(r, v);
    rescue_desilva(r);
    zim_and_spitters(r);
    haul_brain(r, v);
    retrieve_strike_team(r);
    retrieve_escorts_and_win(r);
}

TEST("mission: C1M7 SS1 nach 90 s ohne Knoten, SS2 über den Knoten") {
    Run r;
    r.step();
    r.seconds(89.0);
    CHECK(!r.logged("C1M7: Play SS1 dialogue"));
    r.seconds(1.2);
    CHECK(r.logged("C1M7: Play SS1 dialogue"));
    // SS2 über den Knoten auch bei laufendem Dialog (nur Bit SS1 nötig).
    r.node("SS2");
    CHECK(r.logged("C1M7: Play SS2 dialogue"));
    CHECK_EQ(r.count("C1M7: Play SS2 dialogue"), 1);
    r.node("SS2");
    CHECK_EQ(r.count("C1M7: Play SS2 dialogue"), 1);
}

TEST("mission: C1M7 Tod von DeSilva beendet mit Ziele verfehlt") {
    Run r;
    r.step();
    r.kill(r.script.desilva());
    CHECK(r.logged("C1M7: Terran unit killed UnitID=" + std::to_string(r.script.desilva())));
    CHECK(r.logged("C1M7: Mission failed - special character killed."));
    CHECK(r.logged("C1M7: Halt mission"));
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission failed - special character killed"));
    CHECK_EQ(r.host.status().result_line, 0x2d0);  // set_string_copy_4f25b0(locale_get_string(0x2d0))
    CHECK_EQ(r.script.state(), 7);
    // Der Landungshalt lief noch: beim Anhalten frei (ABWEICHUNG).
    CHECK(!r.script.camera_held());
    CHECK_EQ(r.host.releases, 1);
    // Angehalten: weder Zeit noch Knoten wirken.
    r.node("SS1");
    r.seconds(100.0);
    CHECK(!r.logged("C1M7: Play SS1 dialogue"));
}

TEST("mission: C1M7 Tod des Leutnants: Logzeile und Halt, den Ausgang setzt die Steuerung") {
    Run r;
    r.step();
    r.kill(r.lieutenant);
    CHECK(r.logged("C1M7: Terran unit killed UnitID=" + std::to_string(r.lieutenant)));
    CHECK(r.logged("C1M7: Lieutenant killed."));
    CHECK(r.logged("C1M7: Halt mission"));
    CHECK(r.host.outcome == MissionOutcome::Running);  // LieutenantDead kommt von MissionController
    CHECK_EQ(r.script.state(), 7);
    // Ein anderer Soldat: nur die Logzeile.
    Run s;
    s.step();
    s.kill(s.trooper);
    CHECK(s.logged("C1M7: Terran unit killed UnitID=" + std::to_string(s.trooper)));
    CHECK(!s.logged("C1M7: Halt mission"));
    CHECK_EQ(s.script.state(), 1);
}

TEST("mission: C1M7 Wanzenlöcher je Welle und Terran awake") {
    Run r;
    r.step();
    r.kill(r.holes[0]);
    CHECK(r.logged("C1M7: Bug hole destroyed wave=1"));
    CHECK(!r.logged("C1M7: Bug hole wave 1 destroyed"));
    r.kill(r.holes[2]);
    CHECK(r.logged("C1M7: Bug hole destroyed wave=2"));
    CHECK(r.logged("C1M7: Bug hole wave 2 destroyed"));  // Welle 1 läuft noch: else-Zweig für Welle 2
    CHECK(!r.logged("C1M7: Bug hole wave 1 destroyed"));
    r.kill(r.holes[1]);
    CHECK(r.logged("C1M7: Bug hole wave 1 destroyed"));
    CHECK_EQ(r.count("C1M7: Bug hole wave 2 destroyed"), 1);
    CHECK((r.script.bits() & kC1m7BitWave1) != 0);
    r.host.events().push(EventKind::UnitAwake, r.trooper);
    r.step();
    CHECK(r.logged("C1M7: Terran awake UnitID=" + std::to_string(r.trooper)));
}

TEST("mission: C1M7 Bergen: Ausblende am Ausgang, Gehirn folgt Sigma 5 und schickt Zim zum Ausgang") {
    Run r;
    r.to_haul();
    REQUIRE((r.script.bits() & kC1m7BitHaul) != 0);
    CHECK_EQ(r.script.state(), 3);
    // Zim 10 m vor dem Ausgang: Deckkraft 10/15 über 0x421.
    r.host.units().find(r.zim)->place({894, 1250, 0}, 0);
    r.step();
    bool fade = false;
    for (const GameEvent& e : r.controls(0x421))
        if (e.unit == r.zim) fade = std::abs(e.value - 10.0f / 15.0f) < 1e-4f;
    CHECK(fade);
    CHECK(!r.has_flag(r.zim, game::units::UnitHidden));
    CHECK(!r.logged("C1M7: Camera shot for hauling sequence finished"));
    // Sigma-5-Soldat 2 trägt das Gehirn 65 m nach Norden: Gehirn 12,5 m vor y 1258, Zim läuft zum Ausgang.
    CHECK(!r.logged("C1M7: Send Zim to exit"));
    Unit* t2 = r.host.units().find(r.troops[1]);
    t2->place({t2->position.x, t2->position.y + 65.0f, 0}, 0);
    r.step();
    CHECK(r.logged("C1M7: Send Zim to exit"));
    CHECK_EQ(r.host.units().find(r.script.brain())->position.y, 1180.5f + 65.0f);
    CHECK_EQ(r.host.units().find(r.zim)->order.point.y, c1m7_values().zim_exit.p.y);
    // Zim hinter y 1260: Deckkraft 0 beendet die Kamerafahrt des Bergens; über y 1230 einmal Ton 0x183.
    r.host.units().find(r.zim)->place({894, 1262, 0}, 0);
    r.step();
    CHECK(r.logged("C1M7: Camera shot for hauling sequence finished"));
    CHECK((r.script.bits() & kC1m7BitExitSound) != 0);
    // Deckkraft 0: verborgen, solange die Engine keine Deckkraft zeichnet (ABWEICHUNG); das Gehirn hinter y 1258 auch.
    CHECK(r.has_flag(r.zim, game::units::UnitHidden));
    CHECK(!r.has_flag(r.script.brain(), game::units::UnitHidden));
    t2 = r.host.units().find(r.troops[1]);
    t2->place({t2->position.x, t2->position.y + 15.0f, 0}, 0);
    r.step();
    CHECK(r.has_flag(r.troops[1], game::units::UnitHidden));
    CHECK(r.has_flag(r.script.brain(), game::units::UnitHidden));
}

TEST("mission: C1M7 Bergen: Sigma 5 trägt das Gehirn Richtung Ausgang, so lange wie die Kamerafahrt") {
    Run r;
    r.to_haul();
    REQUIRE((r.script.bits() & kC1m7BitHaul) != 0);
    const C1m7Values& v = c1m7_values();
    for (size_t i = 0; i < 5; ++i) {
        const Unit* u = r.host.units().find(r.troops[i]);
        REQUIRE(u != nullptr);
        CHECK(u->order.kind == OrderKind::Move);
        CHECK_EQ(u->order.point.x, c1m7_sigma5_targets()[i].p.x);
        CHECK_EQ(u->order.point.y, v.zim_exit.p.y);
        CHECK_NEAR(u->max_speed * v.shot_end_seconds, v.zim_exit.p.y - c1m7_sigma5_targets()[i].p.y, 1e-2);
    }
    CHECK_EQ(r.controls(0x232).size(), 5u);
}

namespace {

// Bis zum Angriff der Spucker auf Sigma 5.
void to_ss8(Run& r) {
    r.to_ss6();
    r.sequence_ended(kC1m7SeqSs6);
    r.node("SS7");
    r.finish_dialogue(kC1m7Ss7);
    r.seconds(17.2);
    r.finish_dialogue(kC1m7Ss7b);
    r.node("SS8");
}

}  // namespace

TEST("mission: C1M7 abgeholte (verborgene) Spucker halten die Zonen nicht besetzt") {
    Run r;
    to_ss8(r);
    CHECK_EQ(r.script.spitters_near(), 3);
    // Fanggewehr: das Fangschiff holt zwei Spucker ab (ProjectileSystem::collect verbirgt sie, sie leben weiter).
    for (size_t i = 0; i < 2; ++i)
        r.host.units().find(r.spitters[i])->flags |= game::units::UnitHidden | game::units::UnitNoSelect;
    r.step();
    CHECK_EQ(r.script.spitters_near(), 1);
    CHECK(!r.logged("C1M7: Prepare to haul brain"));
    r.kill(r.spitters[2]);
    CHECK(r.logged("C1M7: Prepare to haul brain"));
}

TEST("mission: C1M7 die Spucker weichen nach dem Angriff aus den Zonen") {
    Run r;
    to_ss8(r);
    r.seconds(1.2);
    // Höchstens 60 m um 0x574c88: einer je Zone weicht zu einem Punkt außerhalb der 40 m, der ganz äußere bleibt.
    const vec3 a = r.host.units().find(r.spitters[1])->order.point, b = r.host.units().find(r.spitters[2])->order.point;
    CHECK(game::units::distance_xy(a, c1m7_values().zone_a.p) > c1m7_values().zone_radius);
    CHECK(game::units::distance_xy(b, c1m7_values().zone_b.p) > c1m7_values().zone_radius);
    CHECK_EQ(r.host.units().find(r.spitters[0])->order.point.x, 870.0f);  // Knoten "Left"
}

TEST("mission: C1M7 Kamerahalte blicken nach vorn") {
    // Halt 4 (Landung) blickt von (511, 116, 33) nach unten auf die Landezone.
    const vec3 t = c1m7_camera_target(c1m7_camera_keys()[4], kC1m7CameraTargetDistance);
    CHECK(t.z < c1m7_camera_keys()[4].eye.z);
    const vec3 d = t - c1m7_camera_keys()[4].eye;
    CHECK_NEAR(std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z), 32.5, 1e-3);
}

TEST("mission: C1M7 SS9 über den Blick der Kamera") {
    Run r;
    r.to_haul();
    r.seconds(17.2);
    r.finish_dialogue(kC1m7Ss8);
    REQUIRE(r.script.state() == 5);
    r.seconds(5.2);
    // Der Leutnant steht weit weg; die Kamera blickt aus 30 m Abstand von Begleiterziel 0 (near_574ab8_4d3360).
    r.host.look = CameraLook{c1m7_escort_targets()[0].p, c1m7_escort_targets()[0].p + vec3{0.0f, -50.0f, 0.0f}};
    r.step();
    CHECK(!r.logged("C1M7: Play SS9 dialogue (Rouch necks dialogue)"));
    r.host.look = CameraLook{c1m7_escort_targets()[0].p, c1m7_escort_targets()[0].p + vec3{0.0f, -30.0f, 10.0f}};
    r.step();
    CHECK(r.logged("C1M7: Play SS9 dialogue (Rouch necks dialogue)"));
}

TEST("mission: C1M7 Rückholboot vor dem Dialog SS8 und Flags von Sigma 5 bei SS7") {
    Run r;
    r.to_ss6();
    REQUIRE(r.sequence_ended(kC1m7SeqSs6));
    auto sigma = r.troops;
    sigma.push_back(r.zim);
    constexpr uint32_t kCleared = game::units::UnitAsleep | game::units::UnitSelected | game::units::UnitCameraGroup |
                                  game::units::UnitStrikeTeam;
    for (const UnitId id : sigma) r.host.units().find(id)->flags |= kCleared;
    r.node("SS7");
    for (const UnitId id : sigma) {
        CHECK(!r.has_flag(id, kCleared));
        CHECK(r.has_flag(id, game::units::UnitInvulnerable));
    }
    CHECK(r.has_flag(r.lieutenant, game::units::UnitStrikeTeam));
    // 0x917 von außen (RetrievalBoatLanded) wirkt wie im Original, solange das Boot noch nicht gelandet ist.
    r.push(EventKind::RetrievalBoatLanded);
    CHECK(r.logged("C1M7: Retrieval boat landed"));
    CHECK(r.logged("C1M7: Enable escorts"));
    CHECK_EQ(r.script.state(), 5);
}

TEST("mission: C1M7 Landung nur über begin_mission, DropshipLanded ohne Wirkung") {
    Run r;
    r.step();
    REQUIRE(r.signals(kSignalC1m7Launch).size() == 1);
    GameEvent l;
    l.kind = EventKind::DropshipLanded;
    r.host.events().push(l);
    r.step();
    CHECK_EQ(r.signals(kSignalC1m7Launch).size(), 1u);
    CHECK_EQ(r.count("C1M7: Dropship landed"), 1);
}

TEST("mission: C1M7 Sequenzen und Rückholzone des Siegwegs gibt es in der Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    // Kamera der Tabelle wie in der Datei: Komponente "Camera" mit Befehl "N0C0=1 1".
    c1test::check_sequence_cameras(fs, c1m7_sequences());
    // Ganzer Siegweg: jeder Pfad aus SequenceStart liegt unter export/sse/, jede Notiz aus RetrievalZone im Wegnetz.
    Run r;
    r.win();
    CHECK(r.host.outcome == MissionOutcome::Won);
    const nav::NavMesh mesh = navtest::load_mesh(dir, "c1m7");
    const c1test::WinPaths paths = c1test::check_win_paths(fs, mesh, r.seen);
    CHECK_EQ(paths.starts, 2);
    CHECK_EQ(paths.zones, 3);  // Create, Activate, Deactivate
}

TEST("mission: C1M7 stehende Strukturen lösen keinen Knoten aus (nur Soldaten, vehicle_set_node_4a0bf0)") {
    Run r;
    r.step();
    r.seconds(5.4);
    // Munitionslager des Menschen auf SS1: die Steuerung meldet auch stehende Einheiten.
    const UnitId dump = add_unit(r.host, {123, 163, 14}, {Side::Human, ""});
    r.host.units().find(dump)->kind = game::units::UnitKind::Structure;
    r.node("SS1", dump);
    CHECK(!r.logged("C1M7: Play SS1 dialogue"));
    r.node("SS1");
    CHECK(r.logged("C1M7: Play SS1 dialogue"));
}
