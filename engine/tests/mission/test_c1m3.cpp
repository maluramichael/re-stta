// Tests des Missionsskripts C1M3 (mission/scripts/c1m3.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Seit w8-c1m2 nur über die gemeinsamen Ereignisse (Entscheidung 13.27): Der Test erzeugt nur, was
// Spieler und Systeme im Spiel erzeugen würden (Zeit, Dialogende, Wecken der Verwundeten, Tod der Plasma-Bugs und von
// Terranern, RetrievalState und RetrievalCalled, SequenceEnded als Antwort auf ein SequenceStart mit derselben Kennung
// und demselben Pfad, UnitRetrieved der Rückholung, DropshipLanded der Tabellenlandung). Mit RESTTA_DATA: Tabellen,
// Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Rückholzone und Plasma-Bugs von c1m3,
// Einträge und Kamerakomponenten der Sequenzen (diese in test_c1m3_data.cpp), Pfade und Zonen aus einem ganzen
// Ablauf. Pakete w7-skripte-c1m2, w8-c1m2.
#include "dialogue_check.h"
#include "test.h"
#include "test_c1_files.h"
#include "test_c1_run.h"
#include "test_exe_code.h"

#include "core/files.h"
#include "exe_image.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "mission/level_table.h"
#include "mission/mission_files.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m3.h"
#include "mission/scripts/scripts.h"
#include "mission/sequence_player.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "nav/obstacles.h"
#include "world/sse_file.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace restta::mission::scripts;

namespace {

class C1m3Host final : public c1test::HostBase {
public:
    C1m3Host() : HostBase({10, "C1M3"}) {}
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.label = req.label;
        u.flags = req.flags;
        u.health = 1.0f;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        return units().add(u);
    }
    std::optional<vec3> node_position(std::string_view note) const override {
        if (files::iequals(note, "RZone")) return vec3{138.62709f, 540.878174f, 41.431168f};
        return std::nullopt;
    }
    void show_objective(int line) override {
        HostBase::show_objective(line);
        status().objective_text.clear();  // wie MissionController::show_objective
    }
    // Platzhalter statt Spieltexten, damit der zusammengesetzte Zieltext prüfbar ist.
    std::string locale_text(int line) const override { return "[" + std::to_string(line) + "]"; }
};

// Einsatz: Strike-Team (Leutnant und ein Soldat) und drei Plasma-Bugs (Typ 0x15) wie die Platzierung von c1m3. Der
// Test spielt die Systeme: er merkt sich jedes SequenceStart und jede RetrievalZone und beendet Sequenzen nur mit
// SequenceEnded, das Kennung und Pfad des Starts übernimmt.
struct Run : c1test::TickRun<C1m3Host, C1m3Script> {
    std::vector<UnitId> plasma;

    Run() {
        Unit l;
        l.side = Side::Human;
        l.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
        l.place({546.0f, 1058.0f, 9.0f}, 0);
        leader = host.units().add(l);
        Unit s = l;
        s.flags = game::units::UnitStrikeTeam;
        soldier = host.units().add(s);
        const vec3 at[3] = {{257.59f, 835.42f, 43.47f}, {847.86f, 223.54f, 21.56f}, {369.08f, 127.71f, 40.35f}};
        for (const vec3 p : at) {
            Unit b;
            b.side = Side::Computer;
            b.kind = game::units::UnitKind::Bug;
            b.type = 0x15;
            b.place(p, 0);
            plasma.push_back(host.units().add(b));
        }
        script.create(host);
        collect();
    }
    void retrieved(UnitId id) { host.events().push(EventKind::UnitRetrieved, id, kNoUnit, 0); }
    void end_dialogue(int number) {
        GameEvent e;
        e.kind = EventKind::DialogueFinished;
        e.a = number;
        e.text = std::string(c1m3_dialogue(number)->name);
        host.events().push(std::move(e));
        tick();
    }
    void awake(UnitId id) {
        host.events().push(EventKind::UnitAwake, id);
        tick();
    }
    // Wie im Spiel: der Soldat läuft neben den Verwundeten, das Skript weckt ihn (ein Tick Meldung, einer Wirkung).
    void walk_to(UnitId id) {
        const vec3 at = host.units().find(id)->position;
        host.units().find(soldier)->place(at + vec3{3.0f, 0.0f, 0.0f}, 0);
        tick(2);
    }
    void kill(UnitId id) {
        Unit* u = host.units().find(id);
        u->flags |= game::units::UnitDead;
        u->health = 0.0f;
        host.events().push(EventKind::UnitKilled, id, soldier, static_cast<int32_t>(u->type));
        tick();
    }
    int count(std::string_view mark, int a = -1, int b = -1) const {
        int n = 0;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == mark && (a < 0 || e.a == a) && (b < 0 || e.b == b)) ++n;
        return n;
    }
    size_t log_index(std::string_view line) const {
        return static_cast<size_t>(std::find(host.lines.begin(), host.lines.end(), std::string(line)) -
                                   host.lines.begin());
    }
    // Von Create bis "Cleared for retrieval" (Zustand 4).
    void to_cleared() {
        tick();        // Zustand 0: Begin mission, Lagerfeuer
        seconds(4.2);  // SS1A nach 4 s
        end_dialogue(kC1m3DialogueSs1a);
        for (const UnitId id : script.troopers()) walk_to(id);
        end_dialogue(kC1m3DialogueSs1b);
        seconds(2.2);  // Dialogzeit abgelaufen: SS3 und SS4 dürfen spielen
        kill(plasma[0]);
        end_dialogue(kC1m3DialogueSs3);
        seconds(2.2);
        kill(plasma[1]);
        end_dialogue(kC1m3DialogueSs4);
        seconds(2.2);
        kill(plasma[2]);
        tick();  // SS2
        end_dialogue(kC1m3DialogueSs2);
        tick();  // Zustand 3 -> 4
    }
};

}  // namespace

TEST("mission: C1M3 Fabrik liefert das Skript") {
    auto s = make_c1m3();
    REQUIRE(s != nullptr);
    CHECK_EQ(std::string(s->name()), std::string("C1M3"));
}

TEST("mission: C1M3 Verwundete wachen auf, wenn ein Terraner auf 10 m herankommt") {
    Run r;
    r.tick();
    const UnitId id = r.script.troopers()[0];
    const vec3 at = r.host.units().find(id)->position;
    // Die übrigen Verwundeten liegen im Lager nah beieinander; für den Test weit weg.
    for (size_t i = 1; i < 6; ++i)
        r.host.units().find(r.script.troopers()[i])->place({2000.0f + 100.0f * static_cast<float>(i), 0.0f, 0.0f}, 0);
    // Zu weit (10,5 m), ein Bug daneben und ein anderer Schlafender zählen nicht.
    r.host.units().find(r.soldier)->place(at + vec3{10.5f, 0.0f, 0.0f}, 0);
    r.host.units().find(r.plasma[0])->place(at + vec3{1.0f, 0.0f, 0.0f}, 0);
    r.host.units().find(r.script.troopers()[1])->place(at + vec3{0.0f, 2.0f, 0.0f}, 0);
    r.tick(5);
    CHECK(r.host.units().find(id)->has(game::units::UnitAsleep));
    CHECK(r.host.units().find(id)->has(game::units::UnitPassable));
    CHECK_EQ(r.script.troopers_left(), 6);
    // Auf 10 m: genau eine Meldung, der Verwundete kommt ins Strike-Team. Er weckt dann den Schlafenden neben sich.
    r.host.units().find(r.soldier)->place(at + vec3{10.0f, 0.0f, 0.0f}, 0);
    r.tick(2);
    CHECK(!r.host.units().find(id)->has(game::units::UnitAsleep));
    CHECK(!r.host.units().find(id)->has(game::units::UnitPassable));
    CHECK(r.host.units().find(id)->has(game::units::UnitStrikeTeam));
    r.tick(10);
    CHECK_EQ(r.script.troopers_left(), 4);
    int woken = 0;
    for (const GameEvent& e : r.seen) woken += e.kind == EventKind::UnitAwake ? 1 : 0;
    CHECK_EQ(woken, 2);
    // Zieltext mit Zahl: "%s (%d %s)" (0x56e440) aus der Zeile des Zustands 1 und Zeile 0x29c.
    CHECK_EQ(r.host.status().objective_line, c1m3_text(1));
    CHECK_EQ(r.host.status().objective_text,
             "[" + std::to_string(c1m3_text(1)) + "] (4 [" + std::to_string(kC1m3TextCountSuffix) + "])");
}

TEST("mission: C1M3 weckt nicht mehr selbst, sobald ein System weckt, und zählt jedes Wecken einmal") {
    Run r;
    r.tick();
    const auto troopers = r.script.troopers();
    // Die übrigen Verwundeten weit weg, damit sie sich nicht gegenseitig wecken.
    for (size_t i = 2; i < 6; ++i)
        r.host.units().find(troopers[i])->place({2000.0f + 100.0f * static_cast<float>(i), 0.0f, 0.0f}, 0);
    r.host.units().find(troopers[1])->place({3000.0f, 0.0f, 0.0f}, 0);
    // mission::WakeSystem (13.75): meldet UnitAwake mit Wecker in other; hier zweimal im selben Tick.
    r.host.events().push(EventKind::UnitAwake, troopers[0], r.soldier);
    r.host.events().push(EventKind::UnitAwake, troopers[0], r.soldier);
    r.tick();
    CHECK_EQ(r.script.troopers_left(), 5);
    CHECK_EQ(r.count(kSignalC1m3Icon, 0, 0), 1);
    CHECK(r.host.units().find(troopers[0])->has(game::units::UnitStrikeTeam));
    CHECK(!r.host.units().find(troopers[0])->has(game::units::UnitAsleep));
    // Ein Soldat neben dem nächsten Verwundeten: Das Skript meldet nichts mehr, das ist jetzt Sache des Systems.
    r.seen.clear();
    r.walk_to(troopers[1]);
    r.tick(5);
    int woken = 0;
    for (const GameEvent& e : r.seen) woken += e.kind == EventKind::UnitAwake ? 1 : 0;
    CHECK_EQ(woken, 0);
    CHECK(r.host.units().find(troopers[1])->has(game::units::UnitAsleep));
    CHECK_EQ(r.script.troopers_left(), 5);
    r.host.events().push(EventKind::UnitAwake, troopers[1], r.soldier);
    r.tick();
    CHECK_EQ(r.script.troopers_left(), 4);
}

TEST("mission: C1M3 eigenes Wecken und eine gleichzeitige Meldung ergeben ein Wecken") {
    Run r;
    r.tick();
    const auto troopers = r.script.troopers();
    for (size_t i = 1; i < 6; ++i)
        r.host.units().find(troopers[i])->place({2000.0f + 100.0f * static_cast<float>(i), 0.0f, 0.0f}, 0);
    r.walk_to(troopers[0]);  // eigenes Wecken (noch kein System)
    CHECK_EQ(r.script.troopers_left(), 5);
    // Eine späte zweite Meldung zum selben Verwundeten ändert nichts.
    r.host.events().push(EventKind::UnitAwake, troopers[0], r.soldier);
    r.tick();
    CHECK_EQ(r.script.troopers_left(), 5);
    CHECK_EQ(std::count(r.host.effects.begin(), r.host.effects.end(), c1m3_values().awake_sound), 1);
}

TEST("mission: C1M3 Create legt die Verwundeten an und findet die Plasma-Bugs") {
    Run r;
    REQUIRE(r.host.spawns.size() == 6u);
    const auto t = c1m3_troopers();
    for (size_t i = 0; i < 6; ++i) {
        const SpawnRequest& q = r.host.spawns[i];
        CHECK_EQ(q.type, static_cast<game::units::TypeId>(t[i].type));
        CHECK_EQ(q.label, std::string(t[i].name));
        CHECK((q.flags & game::units::UnitAsleep) != 0);
        CHECK_NEAR(q.position.x, t[i].position.x, 1e-4f);
        CHECK_NEAR(q.yaw, std::atan2(t[i].direction.y, t[i].direction.x), 1e-6f);
        const Unit* u = r.host.units().find(r.script.troopers()[i]);
        REQUIRE(u != nullptr);
        CHECK_NEAR(u->health, t[i].health, 1e-6f);
    }
    CHECK_EQ(r.script.troopers_left(), 6);
    CHECK_EQ(r.script.plasma_left(), 3);
    REQUIRE(r.host.music.size() == 1u);
    CHECK_EQ(r.host.music[0], 0xc);
    CHECK_EQ(r.count(kSignalC1m3Icon, -1, 1), 6);
    CHECK_EQ(r.count(kSignalC1m3Pointer, 3, 1), 1);
    // Rückholzone RZone angelegt (c1m3_set_retrieval_zone_4b4410: table_add_entry_4f2a80(RZone, 1, 0)), keine Sequenz.
    REQUIRE(r.zones.size() == 1u);
    CHECK_EQ(r.zones[0].a, static_cast<int32_t>(RetrievalAction::Create));
    CHECK_EQ(r.zones[0].b, 1);
    CHECK_EQ(r.zones[0].text, std::string("RZone"));
    CHECK_NEAR(r.zones[0].pos.x, 138.62709f, 1e-4f);
    CHECK(r.starts.empty());
    char found[64];
    std::snprintf(found, sizeof found, "C1M3: Found plasma bug UnitID=%3u", r.plasma[0]);
    const std::vector<std::string> head = {"C1M3: Create",
                                           "C1M3: Set retrieval zone",
                                           "C1M3: Play battle music",
                                           "C1M3: Create in game units",
                                           "C1M3: Find Special Units",
                                           found};
    REQUIRE(r.host.lines.size() >= head.size());
    CHECK(std::equal(head.begin(), head.end(), r.host.lines.begin()));
    CHECK(r.logged("C1M3: Found 6 wounded troopers"));
    CHECK(r.logged("C1M3: Found 3 plasma bugs"));
    CHECK_EQ(r.host.lines.back(), std::string("C1M3: Initialise Event icons"));
    // Zufall: nur die Zeit der Explosionen.
    MsvcRand ref(1);
    ref.next();
    CHECK_EQ(r.host.rng().state(), ref.state());
}

namespace {

void wake_troopers(Run& r) {
    // Sechs Verwundete wecken: jeder kommt ins Strike-Team.
    for (const UnitId id : r.script.troopers()) r.awake(id);
    CHECK_EQ(r.script.troopers_left(), 0);
    for (const UnitId id : r.script.troopers()) {
        const Unit* u = r.host.units().find(id);
        CHECK(u->has(game::units::UnitStrikeTeam));
        CHECK(!u->has(game::units::UnitAsleep));
    }
    CHECK_EQ(r.count(kSignalC1m3Icon, -1, 0), 6);
    CHECK(r.logged("C1M3: Found all wounded troopers"));
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs1b);
    CHECK_EQ(r.script.state(), 2);
    r.end_dialogue(kC1m3DialogueSs1b);
    CHECK_EQ(r.count(kSignalC1m3Pointer, 0, 1), 1);
    CHECK_EQ(r.host.status().objective_line, c1m3_text(2));
}

void kill_plasma_bugs(Run& r) {
    // Plasma-Bugs: SS3 bei zwei übrig, SS4 bei einem, dann SS2.
    r.seconds(2.2);
    r.kill(r.plasma[0]);
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs3);
    r.end_dialogue(kC1m3DialogueSs3);
    r.seconds(2.2);
    r.kill(r.plasma[1]);
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs4);
    r.end_dialogue(kC1m3DialogueSs4);
    r.seconds(2.2);
    r.kill(r.plasma[2]);
    CHECK(r.logged("C1M3: All plasma bugs killed"));
    r.tick();
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs2);
    r.end_dialogue(kC1m3DialogueSs2);
    CHECK(r.logged("C1M3: Cleared for retrieval"));
    CHECK_EQ(r.count(kSignalC1m3Timer, -1, 1), 1);
    CHECK_EQ(r.zone_actions(RetrievalAction::Activate), 1);  // table_entry_flag4_set_4f2d00
    CHECK_EQ(r.zones.back().text, std::string("RZone"));
    CHECK_EQ(r.host.music.back(), 7);
    r.tick();
    CHECK_EQ(r.script.state(), 4);
}

void retrieval_call(Run& r) {
    // Die Rückholung gibt den Ruf frei (Leutnant nah); das Skript wartet nur auf den Ruf.
    r.zone_state(RetrievalZoneState::Waiting);
    r.seconds(2.0);
    r.zone_state(RetrievalZoneState::Ready);
    r.tick();
    CHECK_EQ(r.started(kC1m3SequenceRetIn), 0);
    // Rückholung: Boot kommt (ret_in ohne Kamera), landet mit dem Ende der Sequenz; alle steigen ein; Boot fliegt ab;
    // nach 24 s gewonnen.
    r.call_retrieval();
    r.tick();
    CHECK(r.logged("C1M3:   SGF_C1M3_RETRIEVAL_START cleared."));
    CHECK(r.logged("C1M3:   SGF_C1M3_CLEARED_FOR_RETRIEVAL set."));
    REQUIRE(r.started(kC1m3SequenceRetIn) == 1);
    CHECK_EQ(r.starts.back().text, std::string("Export/SSE/C1M3/ret_in.SSE"));
    CHECK_EQ(r.starts.back().b, 0);
    // Ein zweiter Ruf schreibt die Logzeilen, startet ret_in aber nicht noch einmal (ABWEICHUNG, 13.27 b).
    r.call_retrieval();
    r.tick();
    CHECK(r.logged("C1M3:   SGF_C1M3_RETRIEVAL_START set."));
    CHECK_EQ(r.started(kC1m3SequenceRetIn), 1);
    REQUIRE(r.end_sequence(kC1m3SequenceRetIn));
    r.tick();
    CHECK(r.logged("C1M3: Retrieval boat landed"));
    CHECK_EQ(r.zone_actions(RetrievalAction::Unlock), 1);  // missioncont_unlock_rzone_4f3180
}

void board_and_win(Run& r) {
    // Solange einer am Boden ist, fliegt das Boot nicht ab.
    r.retrieved(r.leader);
    r.seconds(1.0);
    CHECK(!r.logged("C1M3: Play retrieval out"));
    r.retrieved(r.soldier);
    for (const UnitId id : r.script.troopers()) r.retrieved(id);
    r.tick();
    CHECK(r.logged("C1M3: Play retrieval out"));
    CHECK_EQ(r.host.music.back(), 8);
    REQUIRE(r.started(kC1m3SequenceRetOut) == 1);
    CHECK_EQ(r.starts.back().text, std::string("Export/SSE/C1M3/ret_out.SSE"));
    CHECK_EQ(r.starts.back().b, game::kSequenceCamera);
    r.seconds(23.8);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.5);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK(r.logged("C1M3: Mission completed"));
    CHECK_EQ(r.script.state(), 5);
    REQUIRE(r.end_sequence(kC1m3SequenceRetOut));
    r.tick();
    CHECK(r.logged("C1M3: Final Retrieval sequence ended."));
    // Jede Sequenz genau einmal, jede mit Pfad unter Export/SSE/C1M3/; Zonen Create, Activate, Unlock.
    CHECK_EQ(r.starts.size(), 3u);
    for (const GameEvent& e : r.starts) CHECK(e.text.rfind("Export/SSE/C1M3/", 0) == 0);
    CHECK_EQ(r.zones.size(), 3u);
    // Reihenfolge der Logmarken.
    CHECK(r.log_index("C1M3: Play SS1A dialogue") < r.log_index("C1M3: Found all wounded troopers"));
    CHECK(r.log_index("C1M3: Found all wounded troopers") < r.log_index("C1M3: Play SS1B dialogue"));
    CHECK(r.log_index("C1M3: Play SS3 dialogue") < r.log_index("C1M3: Play SS4 dialogue"));
    CHECK(r.log_index("C1M3: Play SS4 dialogue") < r.log_index("C1M3: Play SS2 dialogue"));
    CHECK(r.log_index("C1M3: Start retrieval sequence") < r.log_index("C1M3: Retrieval boat landed"));
    CHECK(r.log_index("C1M3: Play victory music") < r.log_index("C1M3: Mission completed"));
}

}  // namespace

TEST("mission: C1M3 ambient bursts stop when the last plasma bug dies") {
    Run r;
    r.seconds(21);
    CHECK_EQ(r.count(kSignalC1m3Ambient), 1);
    for (const UnitId id : r.plasma) r.kill(id);
    r.seconds(21);
    CHECK_EQ(r.count(kSignalC1m3Ambient), 1);
}

TEST("mission: C1M3 only fires three and four repel walkers") {
    nav::NavMesh mesh;
    Run r;
    r.host.mesh = &mesh;
    r.tick(2);
    for (size_t i = 0; i < c1m3_fires().size(); ++i) {
        const vec3 p = c1m3_fires()[i] + vec3{2, 0, 0};
        const auto repel = nav::obstacle_repel(mesh, p, 1.0f, nav::Walker::Other);
        CHECK_EQ(repel.count, i < 2 ? 0 : 1);
        CHECK_NEAR(repel.push.x, i < 2 ? 0.0f : 1.0f, 1e-5);
    }
}

TEST("mission: C1M3 places the team once at the camp sequence entries") {
    Run r;
    SequencePlayer player(r.host.units(), r.host.events(), [](std::string_view) {
        return world::parse_sse(
            "[Definition]\nName=camp\nLength=4800\nNumComponents=2\n"
            "[C0]\nName=Trooper02\nNPK=1\nP0=0 0 0 0 0 0 0 700 800 900\n"
            "[C1]\nName=Trooper01\nNPK=1\nP0=0 0 0 0 0 0 0 400 500 600\n"
            "NRK=1\nR0=0 0 0 0 1 0 0 0.707107 0.707107\n");
    });
    r.tick();
    player.tick(kTick);
    Unit* leader = r.host.units().find(r.leader);
    CHECK_NEAR(leader->position.x, 4.0f, 1e-5);
    CHECK_NEAR(leader->position.z, 6.0f, 1e-5);
    CHECK_NEAR(leader->yaw, 0.0f, 1e-5);
    CHECK_NEAR(r.host.units().find(r.soldier)->position.y, 8.0f, 1e-5);
    CHECK_NEAR(r.host.units().find(r.soldier)->yaw, 1.5707963f, 1e-5);
    leader->place({9, 8, 7}, 0);
    player.tick(kTick);
    CHECK_EQ(leader->position.x, 9.0f);
}

TEST("mission: C1M3 Ablauf vom Lagerfeuer bis zum Sieg (Won)") {
    Run r;
    r.tick();
    CHECK(r.logged("C1M3: Begin mission"));
    CHECK(r.logged("C1M3: Dropship landed"));
    CHECK(r.logged("C1M3: Landing point (580.599976,1100.500000,5.500000) direction (1.000000 0.000000 0.000000) "));
    CHECK(r.logged("C1M3: Begin camp fire scene"));
    CHECK(r.logged("C1M3: Setting unit position for <Trooper01>"));
    CHECK(r.logged("C1M3: Setting unit position for <Trooper02>"));
    REQUIRE(r.started(kC1m3SequenceInit) == 1);
    CHECK_EQ(r.starts[0].text, std::string("Export/SSE/C1M3/c1m3init.SSE"));
    CHECK_EQ(r.starts[0].b, 0);
    CHECK_EQ(r.starts[0].unit, kNoUnit);
    CHECK_EQ(r.count(kSignalC1m3Fire), 4);
    CHECK_EQ(r.script.state(), 1);
    CHECK_EQ(r.host.status().objective_line, c1m3_text(1));
    // SS1A nach 4 s.
    r.seconds(3.8);
    CHECK(r.host.dialogues.empty());
    r.seconds(0.4);
    REQUIRE(r.host.dialogues.size() == 1u);
    CHECK_EQ(r.host.dialogues[0], kC1m3DialogueSs1a);
    r.end_dialogue(kC1m3DialogueSs1a);
    CHECK(r.logged("C1M3: End dialog C1M3_Dialogue_SS1A (...)"));
    wake_troopers(r);
    kill_plasma_bugs(r);
    retrieval_call(r);
    board_and_win(r);
}

TEST("mission: C1M3 Uhr der Rückholung läuft ab: Mission failed - time elapsed (Lost)") {
    Run r;
    r.to_cleared();
    CHECK_NEAR(r.script.retrieval_left(), 210.0f - static_cast<float>(kTick), 0.05f);
    r.seconds(209.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(1.5);
    CHECK(r.host.outcome == MissionOutcome::Lost);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission failed - time elapsed"));
    CHECK(r.logged("C1M3: SGM_ST_MISSCONT_EVENT_TACTMAP_TIMER_EXPIRED."));
    CHECK(r.logged("C1M3: Mission failed - time elapsed."));
    CHECK_EQ(r.script.state(), 5);
}

TEST("mission: C1M3 Leutnant tot hält den Einsatz an, Ausgang über die Steuerung") {
    Run r;
    r.to_cleared();
    r.seconds(10.0);
    r.kill(r.leader);
    CHECK(r.logged("C1M3: Lieutenant killed."));
    CHECK(r.logged("C1M3: Halt mission"));
    CHECK_EQ(r.script.state(), 5);
    CHECK_EQ(r.count(kSignalC1m3Timer, -1, 0), 1);
    bool stopped = false;
    for (const std::string& l : r.host.lines) stopped |= l.rfind("C1M3: Timer stopped at ", 0) == 0;
    CHECK(stopped);
    // Die Uhr steht: auch nach 210 s keine Niederlage über das Skript (LieutenantDead meldet die Steuerung).
    r.seconds(220.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M3 toter Verwundeter blockiert die Suche (ORIGINAL)") {
    Run r;
    r.tick();
    r.seconds(4.2);
    r.end_dialogue(kC1m3DialogueSs1a);
    r.kill(r.script.troopers()[1]);
    CHECK(r.logged("C1M3: Wounded trooper <Medic> killed"));
    for (size_t i = 0; i < 6; ++i)
        if (i != 1) r.awake(r.script.troopers()[i]);
    CHECK_EQ(r.script.troopers_left(), 1);
    CHECK(!r.logged("C1M3: Found all wounded troopers"));
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M3 0x928 ohne Prüfung (ORIGINAL, Sperre im HUD) und Plasma-Bugs vor den Verwundeten") {
    Run r;
    r.tick();
    // Plasma-Bugs vor dem Fund: kein SS3/SS4 (Zustand 1), aber gezählt.
    for (const UnitId id : r.plasma) r.kill(id);
    CHECK_EQ(r.script.plasma_left(), 0);
    CHECK(r.logged("C1M3: All plasma bugs killed"));
    CHECK(std::find(r.host.dialogues.begin(), r.host.dialogues.end(), kC1m3DialogueSs3) == r.host.dialogues.end());
    // Alle wach: kein SS1B, Zieltext Zeile 0x296, im nächsten Bild SS2.
    for (const UnitId id : r.script.troopers()) r.awake(id);
    CHECK(!r.logged("C1M3: Play SS1B dialogue"));
    CHECK_EQ(r.host.status().objective_line, c1m3_text(0));
    CHECK_EQ(r.host.dialogues.back(), kC1m3DialogueSs2);
    // Rückholung ohne "Cleared": das Skript startet ret_in trotzdem.
    r.call_retrieval();
    r.tick();
    CHECK(r.logged("C1M3:   SGF_C1M3_CLEARED_FOR_RETRIEVAL cleared."));
    CHECK_EQ(r.started(kC1m3SequenceRetIn), 1);
}

TEST("mission: C1M3 Landung der Tabelle vor dem ersten Bild: Lagerfeuer und c1m3init nur einmal") {
    // Die Engine setzt das Strike-Team ohne launch_v nach der Startplatz-Tabelle ab und meldet DropshipLanded
    // (13.20). In C1M3 ist die einzige Landung des Originals die eigene aus c1m3_begin_mission_4b3cb0; die der Tabelle
    // ist nie die erste und darf das Lagerfeuer nicht ein zweites Mal anlegen (13.27 c).
    Run r;
    GameEvent e;
    e.kind = EventKind::DropshipLanded;
    e.pos = vec3{593.42f, 1105.94f, 5.72f};
    r.host.events().push(e);
    r.tick();
    e.unit = 4242;  // ein Landungsschiff später
    r.host.events().push(e);
    r.seconds(1.0);
    CHECK_EQ(r.started(kC1m3SequenceInit), 1);
    int landed = 0, fires = 0;
    for (const std::string& l : r.host.lines) {
        landed += l == "C1M3: Dropship landed" ? 1 : 0;
        fires += l == "C1M3: Begin camp fire scene" ? 1 : 0;
    }
    CHECK_EQ(landed, 1);
    CHECK_EQ(fires, 1);
    CHECK_EQ(r.count(kSignalC1m3Fire), 4);
    CHECK_EQ(r.script.state(), 1);
}

TEST("mission: C1M3 liest die Marken je Level aus Welle 7 nicht mehr") {
    // Ein umgestelltes Skript reagiert nur auf die Arten aus game/events.h (13.27 a). Die früheren Eingangsmarken
    // bleiben ohne Wirkung; geprüft wird hier, dass sie nichts auslösen.
    Run r;
    r.to_cleared();
    const size_t lines = r.host.lines.size();
    for (const char* mark : {"call_retrieval", "sequence_end", "unit_retrieved", "dropship_landed"}) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = mark;
        e.a = kC1m3SequenceRetIn;
        e.unit = r.leader;
        r.host.events().push(std::move(e));
    }
    r.tick();
    CHECK_EQ(r.started(kC1m3SequenceRetIn), 0);
    CHECK_EQ(r.zone_actions(RetrievalAction::Unlock), 0);
    CHECK(!(r.script.bits() & kC1m3RetrievalStart));
    CHECK_EQ(r.host.lines.size(), lines);
    // SequenceEnded mit unbekannter Kennung zählt nicht; die Kennung allein entscheidet, nicht die Schreibweise des
    // Pfads.
    r.call_retrieval();
    r.tick();
    GameEvent e;
    e.kind = EventKind::SequenceEnded;
    e.a = 9;
    r.host.events().push(e);
    r.tick();
    CHECK(!r.logged("C1M3: Retrieval boat landed"));
    e.a = kC1m3SequenceRetIn;
    e.text = "export/sse/c1m3/ret_in.sse";
    r.host.events().push(e);
    r.tick();
    CHECK(r.logged("C1M3: Retrieval boat landed"));
}

TEST("mission: C1M3 Pfade der SequenceStart und Notizen der RetrievalZone eines ganzen Ablaufs gibt es") {
    // Ganzer Weg bis zum Sieg ohne Daten; die Pfade und Notizen, die das Skript dabei schickt, prüft der Datenteil.
    Run r;
    r.to_cleared();
    r.call_retrieval();
    r.tick();
    REQUIRE(r.end_sequence(kC1m3SequenceRetIn));
    r.tick();
    r.retrieved(r.leader);
    r.retrieved(r.soldier);
    for (const UnitId id : r.script.troopers()) r.retrieved(id);
    r.tick();
    REQUIRE(r.end_sequence(kC1m3SequenceRetOut));
    r.seconds(24.5);
    REQUIRE(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.starts.size(), 3u);
    CHECK_EQ(r.zones.size(), 3u);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const GameEvent& e : r.starts) {
        CHECK(files::iequals(std::string_view(e.text).substr(0, 11), "Export/SSE/"));
        if (!fs.read_all(e.text).has_value()) test::fail(__FILE__, __LINE__, "Sequenz fehlt: " + e.text);
    }
    auto file = nav::load_nav_file(fs, "c1m3");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    for (const GameEvent& e : r.zones)
        if (mesh.find_by_note(e.text) == nav::kNoIndex) test::fail(__FILE__, __LINE__, "Knoten fehlt: " + e.text);
}
