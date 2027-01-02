// Tests der gemeinsamen Grundklasse der Skripte von Kapitel 2 und 3 (mission/scripts/chapter_script.h): Verteilung der
// Ereignisse, Rückholruf, Sprechköpfe, Uhr, Wanzenlöcher, Trupp und Befehle. Paket w10-kapitel23.
#include "test_chapter_host.h"

#include <array>
#include <string>
#include <vector>

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using namespace chaptertest;

namespace {

constexpr std::array<ChapterDialogue, 2> kDialogues = {{
    {0x1000, {1, 2, 3, -1, -1, 0}, 1},
    {0x1018, {1, 4, 5, -1, -1, 0}, 1},
}};
constexpr std::array<ChapterSequence, 2> kSequences = {{
    {0x2000, "Export/SSE/test/a.sse", true},
    {0x2020, "Export/SSE/test/b.sse", false},
}};

// Skript, das jeden Rückruf mitschreibt und die Dienste der Grundklasse nach außen reicht.
class Probe final : public ChapterScript {
public:
    std::string_view name() const override { return "TEST"; }
    using ChapterScript::bughole;
    using ChapterScript::countdown_start;
    using ChapterScript::countdown_stop;
    using ChapterScript::join_team;
    using ChapterScript::lose;
    using ChapterScript::move;
    using ChapterScript::objective_count;
    using ChapterScript::play;
    using ChapterScript::start;
    using ChapterScript::stop;
    using ChapterScript::team_in_field;
    using ChapterScript::win;

    std::vector<std::string> calls;

private:
    std::span<const ChapterDialogue> dialogue_table() const override { return kDialogues; }
    std::span<const ChapterSequence> sequence_table() const override { return kSequences; }
    void on_create(ScriptHost&) override { calls.emplace_back("create"); }
    void on_destroy(ScriptHost&) override { calls.emplace_back("destroy"); }
    void on_frame(ScriptHost&, double) override {}
    void on_node(ScriptHost&, game::units::Unit&, std::string_view note) override {
        calls.push_back("node " + std::string(note));
    }
    void on_landed(ScriptHost&) override { calls.emplace_back("landed"); }
    void on_killed(ScriptHost&, const game::GameEvent& e, const game::units::Unit* u) override {
        calls.push_back("killed " + std::to_string(e.unit) + (u ? "" : " weg"));
    }
    void on_dialogue_end(ScriptHost&, int n) override { calls.push_back("dialogue " + std::to_string(n)); }
    void on_sequence_end(ScriptHost&, int id) override { calls.push_back("sequence " + std::to_string(id)); }
    void on_retrieval_called(ScriptHost&, bool first) override {
        calls.emplace_back(first ? "ruf erster" : "ruf wieder");
    }
    void on_countdown(ScriptHost&) override { calls.emplace_back("countdown"); }
    void on_event(ScriptHost&, const game::GameEvent& e) override {
        calls.push_back("event " + std::to_string(static_cast<int>(e.kind)));
    }
    std::string state_lines() const override { return "probe: ja\n"; }
};

int count(const Probe& p, std::string_view call) {
    return static_cast<int>(std::count(p.calls.begin(), p.calls.end(), std::string(call)));
}

}  // namespace

TEST("mission: Kapitelskript verteilt Ereignisse: Landung und Sequenzende einmal, jeder Ruf mit Merker") {
    Run<Probe> g;
    g.begin();
    g.landed();
    g.landed();
    CHECK_EQ(count(g.script, "landed"), 1);
    CHECK(g.script.landed());
    g.push(EventKind::RetrievalCalled, g.lt);
    g.push(EventKind::RetrievalCalled, g.lt);
    CHECK_EQ(count(g.script, "ruf erster"), 1);
    CHECK_EQ(count(g.script, "ruf wieder"), 1);
    g.node("SS1", g.lt);
    g.node("SS1", kNoUnit);  // ohne Einheit ohne Wirkung
    CHECK_EQ(count(g.script, "node SS1"), 1);
    g.script.start(g.host, 0, g.lt);
    g.step();
    CHECK(g.script.sequence_running(0));
    REQUIRE(g.started(0) != nullptr);
    CHECK_EQ(g.started(0)->b, game::kSequenceCamera);
    CHECK_EQ(g.started(0)->unit, g.lt);
    g.end_sequence(0);
    g.push(EventKind::SequenceEnded, kNoUnit, 0);
    g.push(EventKind::SequenceEnded, kNoUnit, 1);  // nie gestartet
    CHECK_EQ(count(g.script, "sequence 0"), 1);
    CHECK_EQ(count(g.script, "sequence 1"), 0);
    g.script.start(g.host, 1);
    g.script.stop(g.host, 1);
    CHECK(!g.script.sequence_running(1));
    g.script.start(g.host, 7);  // außerhalb der Tabelle
    CHECK(!g.script.sequence_running(7));
}

TEST("mission: Kapitelskript erkennt nur eigene Sprechköpfe (Nummer und Name)") {
    Run<Probe> g;
    g.begin();
    g.script.play(g.host, 1);
    g.script.play(g.host, 2);  // außerhalb der Tabelle
    CHECK_EQ(g.host.dialogues.size(), 1u);
    CHECK_EQ(g.host.dialogue_names[1], std::string("TEST_Dialogue_1"));
    game::GameEvent e;
    e.kind = EventKind::DialogueFinished;
    e.a = 1;
    e.text = "C1M1A_Dialogue_SS1";  // fremder Dialog mit derselben Nummer
    g.push(e);
    CHECK_EQ(count(g.script, "dialogue 1"), 0);
    g.dialogue_done(1);
    CHECK_EQ(count(g.script, "dialogue 1"), 1);
}

TEST("mission: Kapitelskript Uhr: Marken, Ablauf einmal, Anhalten, 3600 s ohne Vorlauf") {
    Run<Probe> g;
    g.begin();
    g.script.countdown_start(g.host, 3600.0, "test_uhr");
    g.step(1);
    CHECK_EQ(g.count_signal("test_uhr", 1), 1);
    g.step(3600 * 30 - 60);  // 2 s vor dem Ende
    CHECK_EQ(count(g.script, "countdown"), 0);
    g.seconds(2.1);
    CHECK_EQ(count(g.script, "countdown"), 1);
    CHECK_EQ(g.count_signal("test_uhr", 0), 1);
    CHECK_EQ(g.script.countdown(), -1.0f);
    g.script.countdown_start(g.host, 10.0, "test_uhr");
    g.script.countdown_stop(g.host, "test_uhr");
    g.script.countdown_stop(g.host, "test_uhr");  // läuft nicht mehr: keine zweite Marke
    g.seconds(11);
    CHECK_EQ(count(g.script, "countdown"), 1);
    CHECK_EQ(g.count_signal("test_uhr", 0), 2);
}

TEST("mission: Kapitelskript Wanzenlöcher, Zieltext mit Zahl, Trupp im Feld, Befehle, Ende") {
    Run<Probe> g;
    g.begin();
    g.script.bughole(g.host, 3, {kBugholeInterval, 1000.0f});
    g.step();
    REQUIRE(g.holes.size() == 1);
    CHECK_EQ(g.holes[0].a, 3);
    CHECK_EQ(g.holes[0].b, 0x345);
    CHECK_EQ(g.holes[0].value, 1000.0f);

    g.script.objective_count(g.host, 10, 4, 11);  // ohne Locale bleibt die Zeile
    CHECK_EQ(g.host.status().objective_line, 10);
    g.host.with_locale = true;
    g.script.objective_count(g.host, 10, 4, 11);
    CHECK_EQ(g.host.status().objective_text, std::string("L10 (4 L11)"));  // "%s (%d %s)" 0x56e440

    CHECK_EQ(g.script.team_in_field(g.host), 3);
    g.retrieve(g.trooper);
    CHECK(g.script.retrieved(g.trooper));
    g.killed(g.team[2]);
    CHECK_EQ(g.script.team_in_field(g.host), 1);
    const UnitId extra = g.add(1, {0, 0, 0}, UnitKind::Soldier, Side::Human);
    g.unit(extra).flags |= game::units::UnitAsleep | game::units::UnitNoSelect | game::units::UnitPassable;
    Probe::join_team(g.host, extra);
    CHECK(!g.unit(extra).has(game::units::UnitPassable));
    CHECK_EQ(g.script.team_in_field(g.host), 2);
    CHECK(!g.unit(extra).has(game::units::UnitAsleep));

    // Ein Befehl ohne Einheit darf nie die Auswahl des Spielers bewegen.
    g.unit(g.lt).flags |= game::units::UnitSelected;
    g.script.move(g.host, kNoUnit, {1, 2, 3});
    CHECK(g.unit(g.lt).order.kind == game::units::OrderKind::None);
    g.script.move(g.host, extra, {1, 2, 3});
    CHECK(g.unit(extra).order.kind == game::units::OrderKind::Move);

    CHECK(g.script.debug_state().find("probe: ja") != std::string::npos);
    g.script.lose(g.host, 42, "Mission failed");
    g.script.win(g.host);
    CHECK_EQ(g.host.finish_calls, 1);
    CHECK_EQ(g.host.outcome, MissionOutcome::Lost);
    CHECK_EQ(g.host.status().result_line, 42);
    g.script.destroy(g.host);
    g.script.destroy(g.host);
    CHECK_EQ(count(g.script, "destroy"), 1);
}
