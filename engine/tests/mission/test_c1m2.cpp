// Tests des Missionsskripts C1M2 (mission/scripts/c1m2.h) mit einer Attrappe von ScriptHost und echter UnitList und
// EventQueue. Seit w8-c1m2 nur über die gemeinsamen Ereignisse (Entscheidung 13.27): Der Test erzeugt nur, was
// Spieler und Systeme im Spiel erzeugen würden (DropshipLanded der Tabellenlandung und des Landungsschiffs,
// SequenceEnded als Antwort auf ein SequenceStart mit derselben Kennung und demselben Pfad, SequenceMessage der
// Sequenzobjekte, Knoten, Tod von Wanzenlöchern und Soldaten, RetrievalState und RetrievalCalled, Zeit).
// Mit RESTTA_DATA: Tabellen, Logmarken und Code-Konstanten gegen die Exe, Zieltexte in der Locale, Knoten im Wegnetz
// von c1m2, Sequenzen und ihre Kamerakomponenten in der Installation, Pfade und Zonen aus einem ganzen Ablauf,
// Kartenobjekte in der Karte von c1m2. Tabellen, Locale und Wegnetz stehen in test_c1m2_data.cpp. Pakete
// w7-skripte-c1m2, w8-c1m2.
#include "dialogue_check.h"
#include "test.h"
#include "test_c1_files.h"
#include "test_c1_run.h"
#include "test_exe_code.h"

#include "core/files.h"
#include "exe_image.h"
#include "game_data/locale.h"
#include "mission/bughole_file.h"
#include "mission/bugholes.h"
#include "mission/level_table.h"
#include "mission/retrieval.h"
#include "mission/scripts/c1m2.h"
#include "mission/scripts/scripts.h"
#include "nav/nav_file.h"
#include "nav/nav_mesh.h"
#include "world/terrain_file.h"
#include "world/world.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using namespace restta::mission::scripts;

namespace {

// Suche einer Instanz der Karte über ihren Namen oder den Namen ihrer Klasse.
enum class NameKind { Instance, Class };

// Attrappe der Missionssteuerung. locale_text liefert Platzhalter (keine Spieltexte im Repo), damit der
// zusammengesetzte Zieltext prüfbar ist.
class C1m2Host final : public c1test::HostBase {
public:
    C1m2Host() : HostBase({9, "C1M2"}) {}
    UnitId spawn(const SpawnRequest& req) override {
        Unit u;
        u.type = req.type;
        u.side = req.side;
        u.label = req.label;
        u.flags = req.flags;
        u.kind = game::units::UnitKind::Soldier;
        u.health = 1.0f;
        u.place(req.position, req.yaw);
        spawns.push_back(req);
        return units().add(u);
    }
    void show_objective(int line) override {
        HostBase::show_objective(line);
        status().objective_text.clear();  // wie MissionController::show_objective
    }
    std::string locale_text(int line) const override {
        if (locale) return std::string(locale->line(line));
        return "[" + std::to_string(line) + "]";
    }
    const game_data::LocaleTable* locale = nullptr;  // mit RESTTA_DATA die Locale der Installation
};

// Einsatz wie im Spiel: Strike-Team (Leutnant und ein Soldat), fünf Wanzenlöcher (Typ 0x22, wie die fünf Typ-9-Knoten
// mit Bit 24 in c1m2), ein Bug, Knoten aus dem Wegnetz von c1m2. Der Test spielt die Systeme: er merkt sich jedes
// SequenceStart und jede RetrievalZone und beantwortet Sequenzen nur mit SequenceEnded, das Kennung und Pfad des
// Starts übernimmt.
struct Run : c1test::TickRun<C1m2Host, C1m2Script> {
    UnitId bug = kNoUnit;
    std::vector<UnitId> holes;

    Run() {
        host.nodes = {{"SS2B", {679.38147f, 769.428711f, 24.333332f}},
                      {"SS2C", {438.820953f, 108.253738f, 13.470377f}},
                      {"RZone", {607.846069f, 133.584076f, 11.69231f}}};
        Unit l;
        l.side = Side::Human;
        l.flags = game::units::UnitLeader | game::units::UnitStrikeTeam;
        l.place({600.0f, 140.0f, 11.0f}, 0);
        leader = host.units().add(l);
        Unit s = l;
        s.flags = game::units::UnitStrikeTeam;
        soldier = host.units().add(s);
        for (int i = 0; i < 5; ++i) {
            Unit h;
            h.side = Side::Computer;
            h.kind = game::units::UnitKind::Structure;
            h.type = 0x22;
            h.place({100.0f * static_cast<float>(i), 50.0f, 10.0f}, 0);
            holes.push_back(host.units().add(h));
        }
        Unit b;
        b.side = Side::Computer;
        b.kind = game::units::UnitKind::Bug;
        b.type = 0x10;
        bug = host.units().add(b);
        script.create(host);
        cursor = 0;
        collect();
    }
    void landed(UnitId ship = kNoUnit) {
        GameEvent e;
        e.kind = EventKind::DropshipLanded;
        e.unit = ship;
        e.pos = vec3{466.5f, 718.8f, 9.7f};
        host.events().push(std::move(e));
    }
    void sequence_message(int32_t number, std::string_view command) {
        GameEvent e;
        e.kind = EventKind::SequenceMessage;
        e.a = number;
        e.text = std::string(command);
        host.events().push(std::move(e));
    }
    void node(std::string_view note, UnitId unit) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = std::string(kSignalNodePrefix) + std::string(note);
        e.unit = unit;
        host.events().push(std::move(e));
    }
    void kill(UnitId id) {
        Unit* u = host.units().find(id);
        u->flags |= game::units::UnitDead;
        u->health = 0.0f;
        host.events().push(EventKind::UnitKilled, id, soldier, static_cast<int32_t>(u->type));
    }
    int count(std::string_view mark, int a = -1) const {
        int n = 0;
        for (const GameEvent& e : seen)
            if (e.kind == EventKind::ScriptSignal && e.text == mark && (a < 0 || e.a == a)) ++n;
        return n;
    }
    // Ganzer Weg bis zum Sieg wie im Spiel (Reihenfolge der Abnahme tools/restta-scripts/c1m2-sieg.txt).
    void play_to_win() {
        landed();
        tick();
        tick(30);
        landed(9999);  // Landungsschiff der Sequenz DropShip
        tick();
        end_sequence(kC1m2SequenceDropship);
        tick();
        for (const UnitId id : holes) {
            kill(id);
            tick();
        }
        zone_state(RetrievalZoneState::Waiting);
        tick(30);
        zone_state(RetrievalZoneState::Ready);
        tick();
        call_retrieval();
        tick();
        end_sequence(kC1m2SequenceRetIn);
        seconds(12.5);
    }
};

// Zusammengesetzter Zieltext "%s %d %s" mit den Platzhaltern der Attrappe.
std::string count_text(int n) {
    return "[" + std::to_string(kC1m2TextCountHead) + "] " + std::to_string(n) + " [" +
           std::to_string(kC1m2TextCountTail) + "]";
}

}  // namespace

TEST("mission: C1M2 Fabrik liefert das Skript") {
    auto s = make_c1m2();
    REQUIRE(s != nullptr);
    CHECK_EQ(std::string(s->name()), std::string("C1M2"));
}

TEST("mission: C1M2 Create zählt die Wanzenlöcher, legt Soldaten und RZone an, startet DropShip") {
    Run r;
    CHECK_EQ(r.script.bugholes_left(), 5);
    CHECK_EQ(r.script.state(), 0);
    CHECK(r.script.sequence_busy());
    // Je drei Soldaten Typ 0x7a an SS2B und SS2C mit Versatz (0, 0), (2.5, 0), (2.5, 2.5), Blick (0, 1, 0).
    REQUIRE(r.host.spawns.size() == 6u);
    const vec3 b = r.host.nodes["SS2B"];
    const float dx[3] = {0.0f, 2.5f, 2.5f}, dy[3] = {0.0f, 0.0f, 2.5f};
    for (int i = 0; i < 3; ++i) {
        const SpawnRequest& q = r.host.spawns[static_cast<size_t>(i)];
        CHECK_EQ(q.type, static_cast<game::units::TypeId>(0x7a));
        CHECK_EQ(q.label, std::string("Trooper"));
        CHECK(q.side == Side::Human);
        CHECK_NEAR(q.position.x, b.x + dx[i], 1e-4f);
        CHECK_NEAR(q.position.y, b.y + dy[i], 1e-4f);
        CHECK_NEAR(q.yaw, 1.5707964f, 1e-6f);
        const Unit* u = r.host.units().find(r.script.group_a()[static_cast<size_t>(i)]);
        REQUIRE(u != nullptr);
        CHECK_NEAR(u->health, 0.5f, 1e-6f);  // * 0x55c800
    }
    CHECK_NEAR(r.host.spawns[3].position.x, r.host.nodes["SS2C"].x, 1e-4f);
    // Rückholzone RZone angelegt (table_add_entry_4f2a80(RZone, 1, 0)), noch nicht aktiv.
    REQUIRE(r.zones.size() == 1u);
    CHECK_EQ(r.zones[0].a, static_cast<int32_t>(RetrievalAction::Create));
    CHECK_EQ(r.zones[0].b, 1);
    CHECK_EQ(r.zones[0].text, std::string("RZone"));
    CHECK_NEAR(r.zones[0].pos.x, r.host.nodes["RZone"].x, 1e-4f);
    CHECK_NEAR(r.zones[0].pos.y, r.host.nodes["RZone"].y, 1e-4f);
    // Sequenz DropShip über SequenceStart: Kennung = Index, Pfad der Tabelle, Kamera, ohne Darsteller.
    REQUIRE(r.starts.size() == 1u);
    CHECK_EQ(r.starts[0].a, kC1m2SequenceDropship);
    CHECK_EQ(r.starts[0].text, std::string("Export/SSE/c1m2/DropShip.SSE"));
    CHECK_EQ(r.starts[0].b, game::kSequenceCamera);
    CHECK_EQ(r.starts[0].unit, kNoUnit);
    CHECK_EQ(r.starts[0].other, kNoUnit);
    // Ohne Welt: zwei Kartenobjekte verbergen über die eigene Marke (13.27 d).
    CHECK_EQ(r.count(kSignalC1m2Instance, 0), 1);
    CHECK_EQ(r.count(kSignalC1m2Instance, 1), 1);
    // Keine ScriptSignal außer den Marken ohne eigene Art.
    for (const GameEvent& e : r.seen)
        if (e.kind == EventKind::ScriptSignal) CHECK_EQ(e.text, std::string(kSignalC1m2Instance));
    // Zufall: eine Zahl für die Explosionen, je Soldat eine (rand() % 3): sieben Aufrufe.
    MsvcRand ref(1);
    for (int i = 0; i < 7; ++i) ref.next();
    CHECK_EQ(r.host.rng().state(), ref.state());
    // C1M2 schreibt bei Create keine Logzeile.
    CHECK(r.host.lines.empty());
}

namespace {

void alert_at_ss2(Run& r) {
    const C1m2Values& v = c1m2_values();
    // Ein Bug am Knoten SS2 löst nichts aus (Flag 0x10000 nur beim Strike-Team).
    r.node("SS2", r.bug);
    r.tick();
    CHECK(r.logged("Dropship complete!"));
    CHECK(!r.logged("Unit entering SS2!"));
    CHECK_EQ(r.script.state(), 4);
    CHECK_EQ(r.host.music.size(), 1u);
    // Strike-Team an SS2: Zustand 2, Löcher mit id 3 alarmiert; nach 10 s geht der erste Soldat der Gruppe A los.
    r.node("SS2", r.soldier);
    r.tick();
    CHECK(r.logged("Unit entering SS2!"));
    CHECK_EQ(r.script.state(), 2);
    CHECK_EQ(r.count(kSignalBugholeMode, 3), 1);
    // Dazu die eigene Art (13.73): Modus an die Datei-id 3.
    int controls = 0;
    for (const GameEvent& e : r.seen)
        controls += e.kind == EventKind::BugholeControl && e.a == c1m2_values().alert_bughole_id &&
                            e.b == c1m2_values().alert_mode
                        ? 1
                        : 0;
    CHECK_EQ(controls, 1);
    r.landed(9998);  // eine weitere Landung setzt Zustand 2 nicht zurück
    r.seconds(10.2);
    CHECK_EQ(r.script.state(), 4);
    const Unit* t = r.host.units().find(r.script.group_a()[0]);
    REQUIRE(t != nullptr);
    CHECK(t->order.kind == game::units::OrderKind::Move);
    CHECK_NEAR(t->order.point.x, t->position.x - 0.5f, 1e-4f);
    CHECK(r.host.units().find(r.script.group_a()[1])->order.kind == game::units::OrderKind::None);
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.trooper_sound) != r.host.effects.end());
}

void sequence_ss2b(Run& r) {
    // SS4: Dialog 1; SS3 startet die Sequenz ss2B (ohne Kamera); ihr Objekt SSC1M2SS2 schickt 0x93a: Kartenobjekt
    // zeigen.
    r.node("SS4", r.leader);
    r.node("SS3", r.leader);
    r.tick();
    CHECK_EQ(r.host.dialogues.back(), kC1m2DialogueSs4);
    CHECK(r.logged("Unit entering SS3!"));
    REQUIRE(r.started(kC1m2SequenceSs2b) == 1);
    CHECK_EQ(r.starts.back().text, std::string("Export/SSE/c1m2/ss2B.SSE"));
    CHECK_EQ(r.starts.back().b, 0);
    CHECK(r.script.sequence_busy());
    r.sequence_message(kC1m2MessageShowAsthetic, "ShipExplode");
    r.tick();
    CHECK_EQ(r.count(kSignalC1m2Instance, 0), 2);  // "Strange Asthetic Th" wieder gezeigt (b = 0)
    REQUIRE(r.end_sequence(kC1m2SequenceSs2b));
    r.tick();
    CHECK(!r.script.sequence_busy());
}

void destroy_bugholes(Run& r) {
    // Fünf Löcher zerstören; ein doppelt gemeldeter Tod zählt nur einmal. Zieltext mit Zahl, bei 1 Zeile 0x291.
    std::vector<int> lines;
    std::vector<std::string> texts;
    for (size_t i = 0; i < r.holes.size(); ++i) {
        r.kill(r.holes[i]);
        if (i == 0) r.host.events().push(EventKind::UnitKilled, r.holes[0], kNoUnit, 0x22);
        r.tick();
        lines.push_back(r.host.status().objective_line);
        texts.push_back(r.host.status().objective_text);
    }
    const std::vector<int> want = {kC1m2TextCountHead, kC1m2TextCountHead, kC1m2TextCountHead, kC1m2TextOneLeft,
                                   kC1m2TextCleared};
    CHECK(lines == want);
    const std::vector<std::string> want_texts = {count_text(4), count_text(3), count_text(2), "", ""};
    CHECK(texts == want_texts);
    CHECK_EQ(r.script.bugholes_left(), 0);
    CHECK(r.script.bugholes_cleared());
    CHECK(r.logged("Unit entering SS6"));
    CHECK_EQ(r.host.dialogues.back(), kC1m2DialogueBugholes);
}

void retrieval_to_win(Run& r) {
    // Zone aktiv (table_entry_flag4_set_4f2d00), nur einmal; vor dem Zieltext 0x290 kam 0x294 (Rückholung).
    CHECK_EQ(r.zone_actions(RetrievalAction::Activate), 1);
    CHECK_EQ(r.zones.back().text, std::string("RZone"));
    CHECK_NEAR(r.zones.back().pos.x, r.host.nodes["RZone"].x, 1e-4f);
    REQUIRE(r.host.objective_lines.size() >= 2u);
    CHECK_EQ(r.host.objective_lines[r.host.objective_lines.size() - 2], kC1m2TextRetrieval);
    CHECK(r.host.outcome == MissionOutcome::Running);
    // Die Rückholung meldet den Zustand (Leutnant weit weg, dann nah): das Skript wartet nur auf den Ruf.
    r.zone_state(RetrievalZoneState::Waiting);
    r.seconds(5.0);
    r.zone_state(RetrievalZoneState::Ready);
    r.tick();
    CHECK_EQ(r.started(kC1m2SequenceRetIn), 0);
    // Leutnant ruft die Rückholung (0x928): Sequenz ret-in mit Kamera; ein zweiter Ruf startet sie nicht noch einmal.
    r.call_retrieval();
    r.tick();
    REQUIRE(r.started(kC1m2SequenceRetIn) == 1);
    CHECK_EQ(r.starts.back().text, std::string("Export/SSE/c1m2/ret-in.SSE"));
    CHECK_EQ(r.starts.back().b, game::kSequenceCamera);
    r.call_retrieval();
    r.tick();
    CHECK_EQ(r.started(kC1m2SequenceRetIn), 1);
    // Ende von ret-in (das Boot ist abgeschossen, kein Einsteigen): Dialog 3, Zustand 5, nach 12 s Sieg.
    REQUIRE(r.end_sequence(kC1m2SequenceRetIn));
    r.tick();
    CHECK_EQ(r.script.state(), 5);
    CHECK_EQ(r.host.dialogues.back(), kC1m2DialogueRetrieval);
    CHECK_EQ(r.count(kSignalC1m2Instance, 1), 2);  // c1m2DamRet2 wieder gezeigt (b = 0)
    const uint64_t start = r.host.events().tick();
    r.seconds(11.9);
    CHECK(r.host.outcome == MissionOutcome::Running);
    r.seconds(0.5);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    // 12 s = 360 Ticks zu 1/30 s nach dem Ende der Sequenz (Zeit läuft im Bild des Endes schon mit).
    CHECK(r.host.outcome_tick - start >= 359u && r.host.outcome_tick - start <= 362u);
    // Wörtliche Logzeilen des Originals in dieser Reihenfolge, sonst keine (C1M2 schreibt keine Siegzeile; die
    // Zeilen des Siegs schreiben Steuerung und Einsatz, Kopf von c1m2.h).
    const std::vector<std::string> logs = {"Dropship complete!", "Unit entering SS2!", "Unit entering SS3!",
                                           "Unit entering SS6"};
    CHECK(r.host.lines == logs);
    CHECK(r.script.debug_state().find("c1m2_zustand: 5") != std::string::npos);
    CHECK(r.script.debug_state().find("c1m2_rückholung_gerufen: 1") != std::string::npos);
    // Jede gestartete Sequenz hat einen Pfad unter Export/SSE/c1m2/; die Rückholung sah nur Create und Activate.
    for (const GameEvent& e : r.starts) CHECK(e.text.rfind("Export/SSE/c1m2/", 0) == 0);
    CHECK_EQ(r.zones.size(), 2u);
}

}  // namespace

TEST("mission: C1M2 Ablauf von der Landung bis zum Sieg (Won) über die gemeinsamen Ereignisse") {
    Run r;
    const C1m2Values& v = c1m2_values();
    // Landung der Tabelle (0x915, unit = kNoUnit): Zustand 1, im nächsten Bild Musik 0xb und Zustand 4.
    r.landed();
    r.tick();
    CHECK_EQ(r.script.state(), 4);
    REQUIRE(r.host.music.size() == 1u);
    CHECK_EQ(r.host.music[0], v.battle_music);
    // Sequenz DropShip zu Ende (0xc13): Dialog 0, Zieltext "%s %d %s" mit 5, Ton 0x323.
    REQUIRE(r.end_sequence(kC1m2SequenceDropship));
    r.tick();
    CHECK(!r.script.sequence_busy());
    REQUIRE(r.host.dialogues.size() == 1u);
    CHECK_EQ(r.host.dialogues[0], kC1m2DialogueDropship);
    CHECK_EQ(r.host.dialogue_names[0], std::string("C1M2_Dialogue_DropShip"));
    CHECK_EQ(r.host.last_def.speech, 0x78);
    CHECK_EQ(r.host.status().objective_line, kC1m2TextCountHead);
    CHECK_EQ(r.host.status().objective_text, count_text(5));
    CHECK(std::find(r.host.effects.begin(), r.host.effects.end(), v.dropship_sound) != r.host.effects.end());
    // Das Landungsschiff der Sequenz landet später noch einmal und ist fertig (0x916): nur die erste Landung zählt.
    r.landed(9999);
    GameEvent done;
    done.kind = EventKind::DropshipDone;
    done.unit = 9999;
    r.host.events().push(done);
    alert_at_ss2(r);
    sequence_ss2b(r);
    destroy_bugholes(r);
    retrieval_to_win(r);
}

TEST("mission: C1M2 liest die Marken je Level aus Welle 7 nicht mehr") {
    // Ein umgestelltes Skript reagiert nur auf die Arten aus game/events.h (13.27 a). Die früheren Eingangsmarken
    // bleiben ohne Wirkung; geprüft wird hier, dass sie nichts auslösen.
    Run r;
    for (const char* mark :
         {"dropship_landed", "sequence_end", "call_retrieval", "dropship_complete", "c1m2_show_asthetic"}) {
        GameEvent e;
        e.kind = EventKind::ScriptSignal;
        e.text = mark;
        e.a = kC1m2SequenceDropship;
        r.host.events().push(std::move(e));
    }
    r.seconds(1.0);
    CHECK_EQ(r.script.state(), 0);
    CHECK(r.script.sequence_busy());
    CHECK(r.host.dialogues.empty());
    CHECK(r.host.lines.empty());
    CHECK_EQ(r.started(kC1m2SequenceRetIn), 0);
    CHECK_EQ(r.count(kSignalC1m2Instance, 0), 1);
    // SequenceEnded mit unbekannter Kennung zählt nicht.
    GameEvent e;
    e.kind = EventKind::SequenceEnded;
    e.a = 7;
    r.host.events().push(e);
    e.a = -1;
    r.host.events().push(e);
    r.tick();
    CHECK(r.script.sequence_busy());
    CHECK(r.host.dialogues.empty());
}

TEST("mission: C1M2 0x928 wirkt ohne Prüfung der Löcher (ORIGINAL, Sperre im HUD)") {
    // Das Skript startet ret-in auf RetrievalCalled hin; die Sperre ist der HUD-Schalter 0x100 (+0x28), den MISSCONT
    // erst bei aktiver Zone (Activate nach dem letzten Loch) und Leutnant nahe RZone löscht. Ohne Sperre ein Sieg
    // ohne zerstörte Löcher.
    Run r;
    r.call_retrieval();
    r.tick();
    REQUIRE(r.end_sequence(kC1m2SequenceRetIn));
    r.seconds(12.5);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.zone_actions(RetrievalAction::Activate), 0);
    CHECK_EQ(r.script.bugholes_left(), 5);
}

TEST("mission: C1M2 hat keinen eigenen Zweig für die Niederlage") {
    // Tod des Strike-Teams und des Leutnants beendet den Einsatz in der Steuerung (UnitLeader -> LieutenantDead),
    // nicht im Skript; das Skript merkt sich nur die Zeit (0x919).
    Run r;
    r.landed();
    r.seconds(3.0);
    r.kill(r.soldier);
    r.kill(r.leader);
    r.seconds(20.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
    CHECK_EQ(r.script.bugholes_left(), 5);
    for (const UnitId id : r.script.group_a()) r.kill(id);
    r.seconds(1.0);
    CHECK(r.host.outcome == MissionOutcome::Running);
}

TEST("mission: C1M2 Zähler der Löcher fällt unter 0 (ORIGINAL), SS3 wartet auf das Ende der Sequenz") {
    Run r;
    // SS3, solange DropShip läuft (+0x1dc): nichts.
    r.node("SS3", r.leader);
    r.tick();
    CHECK(!r.logged("Unit entering SS3!"));
    REQUIRE(r.end_sequence(kC1m2SequenceDropship));
    r.tick();
    r.node("SS3", r.leader);
    r.tick();
    CHECK(r.logged("Unit entering SS3!"));
    // Ein Loch, das nach Create entstand (Uber-Loch, Typ 0x22), zählt beim Tod mit: -1, Text "%s %d %s" mit -1, keine
    // zweite Aktivierung der Rückholzone.
    for (const UnitId id : r.holes) r.kill(id);
    r.tick();
    CHECK_EQ(r.script.bugholes_left(), 0);
    Unit late;
    late.side = Side::Computer;
    late.type = 0x22;
    const UnitId extra = r.host.units().add(late);
    r.kill(extra);
    r.tick();
    CHECK_EQ(r.script.bugholes_left(), -1);
    CHECK_EQ(r.host.status().objective_line, kC1m2TextCountHead);
    CHECK_EQ(r.host.status().objective_text, count_text(-1));
    CHECK_EQ(r.zone_actions(RetrievalAction::Activate), 1);
}

TEST("mission: C1M2 Zufall in Zustand 4: Überflug, Explosion oder Leuchtkörper, wiederholbar") {
    const auto run = [] {
        Run r;
        r.landed();
        r.tick();
        r.end_sequence(kC1m2SequenceDropship);
        r.seconds(120.0);
        std::vector<std::pair<int, int>> out;
        for (const GameEvent& e : r.seen)
            if (e.kind == EventKind::ScriptSignal && e.text == kSignalC1m2Ambient) out.emplace_back(e.a, e.b);
        return std::make_pair(out, r.host.rng().state());
    };
    const auto a = run();
    const auto b = run();
    CHECK(a == b);
    // In 120 s mit Abständen von 10 bis 20 s bzw. 20 bis 40 s kommen Überflüge und Explosionen bzw. Leuchtkörper vor.
    int flyby = 0, other = 0;
    for (const auto& [kind, flag] : a.first) (kind == 0xef ? flyby : other)++;
    CHECK(flyby >= 2);
    CHECK(other >= 4);
}

// Daten

TEST("mission: C1M2 Zieltext nach dem DropShip nennt fünf Löcher, bh_sample ist keines") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    auto loc = game_data::load_locale(fs, game_data::Language::English);
    REQUIRE(loc.ok());
    auto file = nav::load_nav_file(fs, "c1m2");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    const LevelEntry* level = level_by_name(level_table(), "C1M2");
    REQUIRE(level != nullptr);
    // Alle bh-Dateien des Ordners wie load_mission_files, auch die Vorlage bh_sample.txt: Das Original lädt nur
    // bh_<Notiz>.txt je Knoten (send_300_mission_text_43cf10), die Vorlage gehört zu keinem.
    std::vector<MissionBughole> bh;
    for (const char* note : {"1", "2", "3", "4", "5", "sample"}) {
        auto f = load_bughole(fs, "c1m2", note);
        REQUIRE(f.ok());
        bh.push_back(MissionBughole{note, f.take()});
    }
    C1m2Host host;
    host.locale = &*loc;
    MsvcRand rand(1);
    Bugholes holes(rand, {});
    CHECK_EQ(holes.create(mesh, bh, *level, {host.units(), &host.events()}), 5);
    C1m2Script script;
    script.create(host);
    CHECK_EQ(script.bugholes_left(), 5);
    host.events().begin_tick(1);
    GameEvent end;
    end.kind = EventKind::SequenceEnded;
    end.a = kC1m2SequenceDropship;
    host.events().push(end);
    script.tick(host, kTick);
    const auto text = [&](int n) {
        return std::string(loc->line(kC1m2TextCountHead)) + " " + std::to_string(n) + " " +
               std::string(loc->line(kC1m2TextCountTail));
    };
    CHECK_EQ(host.status().objective_text, text(5));
}

TEST("mission: C1M2 Pfade der SequenceStart und Notizen der RetrievalZone eines ganzen Ablaufs gibt es") {
    // Der ganze Weg bis zum Sieg ohne Daten; die Pfade und Notizen, die das Skript dabei schickt, prüft der Datenteil.
    Run r;
    r.play_to_win();
    REQUIRE(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.started(kC1m2SequenceDropship), 1);
    CHECK_EQ(r.started(kC1m2SequenceRetIn), 1);
    CHECK_EQ(r.zone_actions(RetrievalAction::Create), 1);
    CHECK_EQ(r.zone_actions(RetrievalAction::Activate), 1);
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    for (const GameEvent& e : r.starts) {
        CHECK(files::iequals(std::string_view(e.text).substr(0, 11), "Export/SSE/"));
        if (!fs.read_all(e.text).has_value()) test::fail(__FILE__, __LINE__, "Sequenz fehlt: " + e.text);
    }
    auto file = nav::load_nav_file(fs, "c1m2");
    REQUIRE(file.ok());
    auto built = nav::NavMesh::build(*file);
    REQUIRE(built.ok());
    const nav::NavMesh mesh = built.take();
    for (const GameEvent& e : r.zones)
        if (mesh.find_by_note(e.text) == nav::kNoIndex) test::fail(__FILE__, __LINE__, "Knoten fehlt: " + e.text);
}

TEST("mission: C1M2 Skriptsequenzen liegen in der Installation, Kamera nach der Datei") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    // Alle drei liegen vor (Dateinamen klein, die Dateischicht sucht ohne Groß-/Kleinschreibung). kSequenceCamera
    // genau dann, wenn eine Komponente den Befehl 1 hat (Zeile "N<k>C<j>=1 ...", Kamera der Sequenz).
    for (const C1m2Sequence& q : c1m2_sequences()) {
        const auto bytes = fs.read_all(q.path);
        REQUIRE(bytes.has_value());
        const std::string text(bytes->begin(), bytes->end());
        CHECK_EQ(c1test::sequence_has_camera(text), (q.flags & game::kSequenceCamera) != 0);
    }
    // ret-in ist die abgeschossene Rückholung: Boot explodiert, keine Tür (Kopf von c1m2.h).
    const auto ret = fs.read_all(c1m2_sequences()[kC1m2SequenceRetIn].path);
    REQUIRE(ret.has_value());
    const std::string text(ret->begin(), ret->end());
    CHECK(text.find("\"SSRetrievalBoatExplode\"") != std::string::npos);
    CHECK(text.find("\"RetrievalBoatDie\"") != std::string::npos);
    CHECK(text.find("DoorOpen") == std::string::npos);
    // ss2B legt das Objekt SSC1M2SS2 an, das 0x93a schickt (ShipExplode).
    const auto ss2b = fs.read_all(c1m2_sequences()[kC1m2SequenceSs2b].path);
    REQUIRE(ss2b.has_value());
    CHECK(std::string(ss2b->begin(), ss2b->end()).find("\"SSC1M2SS2\"") != std::string::npos);
}

TEST("mission: C1M2 Kartenobjekte in der Karte von c1m2, Create verbirgt sie") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const files::FileSystem fs(dir);
    world::World w;
    REQUIRE(w.load(fs, "c1m2", [](std::string_view) { return render::TextureId{0}; }).ok());
    const world::MapFile& map = w.map();
    // "Strange Asthetic Th" ist ein Klassenname (FOBI+0x14, zwei Instanzen: c1m2RockArch und c1m2 nahe dem
    // Suchpunkt), "c1m2DamRet2" der Name einer Instanz der Klasse Building.
    const auto named = [&](std::string_view name, NameKind kind) {
        std::vector<uint32_t> out;
        for (size_t i = 0; i < map.instances.size(); ++i)
            if (files::iequals(kind == NameKind::Class ? map.instances[i].class_name : map.instances[i].name, name))
                out.push_back(static_cast<uint32_t>(i));
        return out;
    };
    const auto asthetic = named(kC1m2AstheticName, NameKind::Class);
    const auto damret = named(kC1m2DamRetName, NameKind::Instance);
    REQUIRE(asthetic.size() == 2u);
    REQUIRE(damret.size() == 1u);
    const Run r;  // ohne Welt: Marken
    C1m2Host host;
    host.world_ptr = &w;
    host.nodes = r.host.nodes;
    C1m2Script s;
    s.create(host);
    int hidden_a = 0, hidden_d = 0;
    for (const uint32_t i : asthetic) hidden_a += (w.instance_flags(i) & world::kInstanceHidden) ? 1 : 0;
    for (const uint32_t i : damret) hidden_d += (w.instance_flags(i) & world::kInstanceHidden) ? 1 : 0;
    CHECK_EQ(hidden_a, 1);  // das nächste zum Suchpunkt (303.885, 667.504, 14.616): Instanz c1m2
    for (const uint32_t i : asthetic)
        if (w.instance_flags(i) & world::kInstanceHidden) CHECK_EQ(map.instances[i].name, std::string("c1m2"));
    CHECK_EQ(hidden_d, 1);
    // 0x93a aus ss2B zeigt "Strange Asthetic Th" wieder, das Ende von ret-in c1m2DamRet2.
    GameEvent m;
    m.kind = EventKind::SequenceMessage;
    m.a = kC1m2MessageShowAsthetic;
    host.events().push(m);
    GameEvent e;
    e.kind = EventKind::SequenceEnded;
    e.a = kC1m2SequenceRetIn;
    e.text = std::string(c1m2_sequences()[kC1m2SequenceRetIn].path);
    host.events().push(e);
    host.events().begin_tick(1);
    s.tick(host, kTick);
    hidden_a = 0;
    hidden_d = 0;
    for (const uint32_t i : asthetic) hidden_a += (w.instance_flags(i) & world::kInstanceHidden) ? 1 : 0;
    for (const uint32_t i : damret) hidden_d += (w.instance_flags(i) & world::kInstanceHidden) ? 1 : 0;
    CHECK_EQ(hidden_a, 0);
    CHECK_EQ(hidden_d, 0);
}
