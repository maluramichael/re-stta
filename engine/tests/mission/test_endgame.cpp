// Tests des Missionsskripts ENDGAME (mission/scripts/endgame.h): Ablauf der Phasen mit Blenden, Liste, Esc und Sieg nur
// mit Ereignissen, die Abspieler und Eingabe erzeugen; mit RESTTA_DATA die Tabelle gegen die Exe und die Sequenzdatei
// der Installation. Aufgabe #3547.
#include "test_chapter_host.h"

#include "game/flow.h"
#include "game_data/mission_interface.h"
#include "mission/script_registry.h"
#include "mission/scripts/endgame.h"
#include "mission/scripts/scripts.h"
#include "world/sse_file.h"

using namespace restta;
using namespace restta::mission;
using namespace restta::mission::scripts;
using game::EventKind;
using Phase = EndgameScript::Phase;
using game::GameEvent;

namespace {

constexpr double kTickSeconds = chaptertest::kTick;

struct Run : chaptertest::Run<EndgameScript> {
    Run() { begin(); }
    void sequence_ends() { push(EventKind::SequenceEnded, game::units::kNoUnit, kEndgameSequenceId); }
    void esc() { signal(kSignalSkip); }
    // Ticks, bis die Bedingung gilt (höchstens limit Sekunden); false bei Zeitüberschreitung.
    template <class F>
    bool until(F&& done, double limit = 3000.0) {
        const int n = static_cast<int>(limit / kTickSeconds);
        for (int i = 0; i < n; ++i) {
            if (done()) return true;
            tick_once();
        }
        return done();
    }
    // Bis die Liste läuft: Blende aus (3 s), Blende ein (3 s).
    void to_credits() {
        sequence_ends();
        REQUIRE(until([&] { return (script.flags() & EndgameScript::kList) != 0 && !script.fading(); }));
    }
};

}  // namespace

TEST("mission: ENDGAME Tabelle der Namensliste: 80 Gruppen, Überschriften 921 bis 1000") {
    const std::span<const EndgameCreditGroup> g = endgame_credit_groups();
    REQUIRE(g.size() == static_cast<size_t>(kEndgameGroupCount));
    int names = 0;
    for (size_t i = 0; i < g.size(); ++i) {
        CHECK_EQ(g[i].title_line, kEndgameCreditsFirstLine + static_cast<int>(i));
        CHECK(g[i].names >= 1 && g[i].names <= kEndgameMaxNames);
        for (int k = 0; k < g[i].names; ++k) CHECK(g[i].name[static_cast<size_t>(k)] < 95);
        names += g[i].names;
    }
    CHECK_EQ(names, 141);
    CHECK_EQ(endgame_credit_name(0, 0), 0);
    CHECK_EQ(endgame_credit_name(0, 1), -1);
    CHECK_EQ(endgame_credit_name(50, 11), 53);
    CHECK_EQ(endgame_credit_name(80, 0), -1);
    CHECK_EQ(endgame_credit_name(3, -1), -1);
}

TEST("mission: ENDGAME Zeilen der Liste wie name_list_draw_4ed240") {
    // Gruppe 0 hat einen Namen: Überschrift (+16, +32), Name (+32), Gruppenende (+102,4), Überschrift der Gruppe 1.
    const auto rows = endgame_credit_rows(0, -1, 100.0f, 480.0f);
    REQUIRE(rows.size() >= 4);
    CHECK_EQ(rows[0].group, 0);
    CHECK_EQ(rows[0].line, -1);
    CHECK_EQ(rows[0].y, 100.0f);
    CHECK_EQ(rows[1].line, 0);
    CHECK_EQ(rows[1].y, 148.0f);
    CHECK_EQ(rows[2].group, 1);
    CHECK_EQ(rows[2].line, -1);
    CHECK_NEAR(rows[2].y, 282.4f, 0.001f);
    // Unter dem Rand nichts; Lage am Rand zeichnet nichts.
    CHECK(endgame_credit_rows(0, -1, 480.0f, 480.0f).empty());
    // Obere Zeile eines Namens in der Gruppe 2 (zwei Namen).
    const auto rows2 = endgame_credit_rows(2, 1, -10.0f, 100.0f);
    REQUIRE(!rows2.empty());
    CHECK_EQ(rows2[0].line, 1);
}

TEST("mission: ENDGAME Dauer der Liste ist endlich und folgt der Tabelle") {
    const double s = endgame_credits_seconds(480.0f, kTickSeconds);
    CHECK(s > 60.0);
    CHECK(s < 1200.0);
    // Eine höhere Anzeige braucht länger bis zur ersten Zeile.
    CHECK(endgame_credits_seconds(600.0f, kTickSeconds) > s);
    // Feinere Ticks ändern die Dauer kaum.
    CHECK_NEAR(endgame_credits_seconds(480.0f, kTickSeconds / 2), s, 3.0);
}

TEST("mission: ENDGAME Fabrik und Registrierung (Klasse 29, tables_register_all_51aa30)") {
    CHECK(script_registered(kScriptClassEndgame));
    const auto made = make_endgame();
    REQUIRE(made != nullptr);
    CHECK_EQ(made->name(), std::string_view("ENDGAME"));
    CHECK_EQ(script_name(29), std::string_view("ENDGAME"));
    CHECK_EQ(kScriptClassEndgame, level_table()[24].script_class);
}

TEST("mission: ENDGAME Kampagnenweg C3M7 -> ENDGAME -> Hauptmenü (Tabelle und Ablaufsteuerung)") {
    const auto table = level_table();
    const LevelEntry* c3m7 = level_by_name(table, "C3M7");
    REQUIRE(c3m7 != nullptr);
    const LevelEntry* endgame = next_level(table, *c3m7);
    REQUIRE(endgame != nullptr);
    CHECK_EQ(endgame->name, std::string_view("ENDGAME"));
    CHECK_EQ(endgame->script_class, kScriptClassEndgame);
    // Hinter ENDGAME kein weiterer Level; die Wurzel geht nach dem Sieg im Eintrag 0x18 ins Hauptmenü (game/flow.cpp;
    // die Übergänge selbst prüfen test_flow.cpp "Einsatz Ergebnis" und test_frontend_flow.cpp "ENDGAME springt ohne
    // Besprechung in den Einsatz").
    CHECK(next_level(table, *endgame) == nullptr);
    CHECK_EQ(level_index(table, "ENDGAME"), game::kLastCampaignLevel);
    // Die Endsequenz endet mit demselben Ergebnis wie jeder Sieg: 0x924 mit 1.
    CHECK_EQ(game::kMissionWon, int64_t{1});
}

TEST("mission: ENDGAME Create startet die Endsequenz mit Kamera, das Strike-Team steht") {
    Run r;
    REQUIRE(r.starts.size() == 1);
    CHECK_EQ(r.starts[0].text, std::string(kEndgameSequencePath));
    CHECK_EQ(r.starts[0].a, kEndgameSequenceId);
    CHECK_EQ(r.starts[0].b, game::kSequenceCamera);
    CHECK(r.script.phase() == Phase::Sequence);
    const EndView& v = r.host.status().end_view;
    CHECK(v.active);
    CHECK(v.hud_hidden);
    CHECK(!v.credits);
    CHECK(!v.final_text);
    CHECK_EQ(v.fade, 1.0f);
    for (const game::units::UnitId id : r.team) CHECK(r.unit(id).has(game::units::UnitScripted));
    // Ohne 0xc13 geschieht in der Sequenz nichts; Esc zählt dort nicht (Handler: Phase < 4).
    r.seconds(100.0);
    r.esc();
    r.seconds(1.0);
    CHECK(r.script.phase() == Phase::Sequence);
    CHECK_EQ(r.host.finish_calls, 0);
    CHECK_EQ(r.host.status().end_view.fade, 1.0f);
}

TEST("mission: ENDGAME Ende der Sequenz blendet aus, dann beginnt die Liste mit Blende ein") {
    Run r;
    r.sequence_ends();
    CHECK(r.script.phase() == Phase::Credits);
    CHECK_EQ(r.script.flags(), EndgameScript::kFadeOut | EndgameScript::kPending);
    CHECK_EQ(r.script.line(), -1);
    CHECK_EQ(r.script.group(), -1);
    CHECK_EQ(r.script.scroll(), 480.0f);
    CHECK(!r.host.camera_moves.empty());  // die Kreisfahrt hat eine Pose gehalten
    // Blende in 3 s auf Schwarz.
    r.seconds(1.5);
    CHECK(r.script.fade() < 0.6f && r.script.fade() > 0.4f);
    CHECK(r.script.fading());
    REQUIRE(r.until([&] { return (r.script.flags() & EndgameScript::kList) != 0; }, 6.0));
    // Wechsel (im Tick nach dem Ende der Blende): Blende ein in 3 s, Liste an, Gruppe 0; die Liste scrollt erst nach
    // der Blende.
    CHECK_EQ(r.script.fade(), 0.0f);
    CHECK(r.script.fading());
    CHECK((r.script.flags() & EndgameScript::kFadeIn) != 0);
    CHECK((r.script.flags() & EndgameScript::kList) != 0);
    CHECK_EQ(r.script.group(), 0);
    CHECK(r.host.status().end_view.credits);
    const float y = r.script.scroll();
    r.seconds(1.0);
    CHECK_EQ(r.script.scroll(), y);
    REQUIRE(r.until([&] { return !r.script.fading(); }, 6.0));
    CHECK_EQ(r.script.fade(), 1.0f);
    r.seconds(1.0);
    CHECK(r.script.scroll() < y);
}

TEST("mission: ENDGAME Liste scrollt mit 32 Pixeln je Sekunde, ab Zeile 953 bis zum Dreifachen") {
    Run r;
    r.to_credits();
    const float y0 = r.script.scroll();
    r.seconds(2.0);
    CHECK_NEAR(r.script.scroll(), y0 - 2.0f * kEndgameLineStep, 2.0f);
    CHECK_EQ(r.script.speed(), 1.0f);
    // Bis zu den späten Gruppen: die Geschwindigkeit wächst auf 3.
    REQUIRE(r.until([&] { return r.script.group() > 33; }));
    r.seconds(3.0);
    CHECK_EQ(r.script.speed(), kEndgameSpeedMax);
    // Nur eine Gruppe nach der anderen: die Gruppe läuft nie rückwärts.
    int last = r.script.group();
    for (int i = 0; i < 2000 && r.script.phase() == Phase::Credits; ++i) {
        r.tick_once();
        CHECK(r.script.group() >= last);
        last = r.script.group();
    }
}

TEST("mission: ENDGAME Ablauf bis zum Sieg: Liste, Schlusstext, Blende, 0x924 mit 1") {
    Run r;
    r.to_credits();
    REQUIRE(r.until([&] { return r.script.phase() == Phase::Outro; }));
    // Liste aus, Blende aus in 1 s, danach Wechsel.
    CHECK((r.script.flags() & EndgameScript::kList) == 0);
    CHECK(!r.host.status().end_view.credits);
    CHECK_EQ(r.host.finish_calls, 0);
    REQUIRE(r.until([&] { return r.host.status().end_view.final_text; }, 5.0));
    CHECK(r.script.fading());  // Blende ein in 1 s mit dem Schlusstext
    CHECK_EQ(r.host.status().end_view.text_alpha, 0.0f);
    REQUIRE(r.until([&] { return !r.script.fading(); }, 5.0));
    r.seconds(0.5);
    CHECK(r.script.text_alpha() > 0.3f && r.script.text_alpha() < 0.8f);
    CHECK_EQ(r.host.finish_calls, 0);
    // Fünf Sekunden Halten, dann Sieg und Blende aus.
    REQUIRE(r.until([&] { return r.host.finish_calls > 0; }, 8.0));
    CHECK_EQ(r.host.finish_calls, 1);
    CHECK(r.host.outcome == MissionOutcome::Won);
    CHECK_EQ(r.host.outcome_reason, std::string("Mission completed"));
    CHECK(r.script.finished());
    CHECK(!r.host.status().end_view.final_text);
    r.seconds(2.0);
    CHECK_EQ(r.script.fade(), 0.0f);
    CHECK_EQ(r.host.finish_calls, 1);  // nur einmal
}

TEST("mission: ENDGAME Esc in der Liste und im Schlusstext bricht ab (0x934, Sieg)") {
    {
        Run r;
        r.to_credits();
        r.seconds(5.0);
        r.esc();
        CHECK(r.script.phase() == Phase::Done);
        CHECK(r.host.outcome == MissionOutcome::Won);
        CHECK_EQ(r.host.finish_calls, 1);
        CHECK(!r.host.status().end_view.credits);
        r.seconds(2.0);
        CHECK_EQ(r.script.fade(), 0.0f);  // Blende aus in 1 s
        r.esc();
        CHECK_EQ(r.host.finish_calls, 1);
    }
    {
        Run r;
        r.to_credits();
        REQUIRE(r.until([&] { return r.host.status().end_view.final_text; }));
        r.esc();
        CHECK(r.host.outcome == MissionOutcome::Won);
        CHECK(!r.host.status().end_view.final_text);
    }
    {
        // Esc während der ersten Blende (Phase 4): zählt ebenfalls.
        Run r;
        r.sequence_ends();
        r.esc();
        CHECK(r.host.outcome == MissionOutcome::Won);
    }
}

TEST("mission: ENDGAME ETacFFade blendet kurz aus und wieder ein, Destroy gibt die Kamera frei") {
    Run r;
    const GameEvent e = chaptertest::event_of(EventKind::SequenceMessage, game::units::kNoUnit, kEndgameMessageFade);
    r.push(e);
    CHECK(r.script.fade() < 1.0f);
    REQUIRE(r.until([&] { return r.script.fade() == 0.0f; }, 3.0));
    // Danach wieder auf; die Sequenz läuft weiter (Phase 0), die Liste hat nicht begonnen.
    REQUIRE(r.until([&] { return r.script.fade() == 1.0f && !r.script.fading(); }, 4.0));
    CHECK(r.script.phase() == Phase::Sequence);
    CHECK(!r.host.status().end_view.credits);
    r.script.destroy(r.host);
    CHECK_EQ(r.host.camera_releases, 1);
    CHECK(!r.host.status().end_view.active);
}

TEST("mission: ENDGAME Dauer des Laufs entspricht der Liste plus Blenden") {
    Run r;
    r.sequence_ends();
    int ticks = 0;
    REQUIRE(r.until([&] {
        ++ticks;
        return r.host.finish_calls > 0;
    }));
    const double s = ticks * kTickSeconds;
    const double credits = endgame_credits_seconds(480.0f, kTickSeconds);
    // 3 s aus, 3 s ein, die Liste, 1 s aus, 1 s ein, 5 s Halten (und Ticks zwischen den Blenden).
    CHECK_NEAR(s, credits + 3.0 + 3.0 + 1.0 + 1.0 + 5.0, 2.0);
}

TEST("mission: ENDGAME Tabelle und Sequenz gegen die Exe und die Installation") {
    const std::string dir = test::data_dir();
    if (dir.empty()) SKIP("RESTTA_DATA fehlt");
    const test::ExeImage exe(dir);
    if (!exe.is_nvidia()) SKIP("StarshipTroopers.exe fehlt oder ist nicht der Nvidia-Stand");
    // Gruppen 0x57cc38, je 97 Wörter (0x184 Byte), Wort 0 = Überschrift, danach Nummern, Ende -1.
    const std::span<const EndgameCreditGroup> g = endgame_credit_groups();
    for (size_t i = 0; i < g.size(); ++i) {
        const uint32_t at = 0x57cc38 + static_cast<uint32_t>(i) * 0x184;
        CHECK_EQ(exe.i32(at), g[i].title_line);
        for (int k = 0; k < g[i].names; ++k)
            CHECK_EQ(exe.i32(at + 4 + 4 * static_cast<uint32_t>(k)),
                     static_cast<int32_t>(g[i].name[static_cast<size_t>(k)]));
        CHECK_EQ(exe.i32(at + 4 + 4 * static_cast<uint32_t>(g[i].names)), -1);
    }
    // Zeiger g_names_57cabc: 95 gültige Zeiger vor der Tabelle.
    CHECK_EQ(0x57cabc + 95 * 4, 0x57cc38);
    // Maße und Pfade.
    CHECK_EQ(exe.f32(0x55c75c), kEndgameLineStep);
    CHECK_EQ(exe.f32(0x55c568), kEndgameTitleExtra);
    CHECK_EQ(exe.f32(0x55c90c), kEndgameGroupGap);
    CHECK_EQ(exe.f32(0x55c360), static_cast<float>(kEndgameOrbitRate));
    CHECK_EQ(exe.f32(0x55c918), kEndgameOrbitRadiusMax);
    CHECK_EQ(exe.f32(0x55c91c), kEndgameOrbitRadiusMin);
    CHECK_EQ(exe.f32(0x57ca80), kEndgameCentre.x);
    CHECK_EQ(exe.f32(0x57ca84), kEndgameCentre.y);
    CHECK_EQ(exe.f32(0x57ca88), kEndgameCentre.z);
    CHECK_EQ(exe.cstring(0x584b54), std::string(kEndgameSequencePath));
    CHECK_EQ(exe.cstring(0x584b74), std::string("Export/Pows/DropshipEndSeq.pow"));
    CHECK_EQ(exe.cstring(0x584bb0), std::string("Export/Pows/TacfighterEndSeq.pow"));
    // Leveltabelle: ENDGAME ist Klasse 29 mit der Stufenmusik 9 (+0x70).
    const uint32_t level = 0x596478 + 24 * 200;
    CHECK_EQ(exe.i32(level), kScriptClassEndgame);
    CHECK_EQ(exe.i32(level + 0x70), 9);
    // Sequenzdatei der Installation: 398400 Einheiten = 83 s, Kamera geführt.
    const files::FileSystem fs(dir);
    const auto text = fs.read_text(kEndgameSequencePath);
    REQUIRE(text.has_value());
    CHECK(chaptertest::sse_camera_on(*text));
    const auto sse = world::load_sse(fs, kEndgameSequencePath);
    REQUIRE(sse.ok());
    CHECK_NEAR(sse->seconds(), 83.0, 0.001);
    // Nur drei Filme in der Exe und in fmv/: der Abspann ist keiner (Videotabelle 0x58cf04).
    CHECK_EQ(exe.cstring(0x58cf10), std::string("FMV/Starship Troopers.avi"));
}
