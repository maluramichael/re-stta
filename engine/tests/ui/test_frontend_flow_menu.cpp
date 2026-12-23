// Front End: Hauptmenü, Training, neuer Zug, Weiterspielen, Abbrechen und Modi (Klickfolgen gegen die Attrappen
// aus frontend_flow_rig.h).
#include "../test.h"

#include "frontend_flow_rig.h"

#include "assets/b2d.h"
#include "core/debug_commands.h"
#include "core/files.h"
#include "core/tasks.h"
#include "game/campaign.h"
#include "game/flow.h"
#include "game/units/platoon_presets.h"
#include "game/units/preset_table.h"
#include "game/units/soldier.h"
#include "game/units/type_catalog.h"
#include "game_data/locale.h"
#include "game_data/platoon_file.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "ui/button.h"
#include "ui/editbox.h"
#include "ui/frame_widget.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/campaign_parts.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/frontend_screen.h"
#include "ui/frontend/frontend_table.h"
#include "ui/frontend/main_menu.h"
#include "ui/frontend/options_screen.h"
#include "ui/frontend/training_select.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <array>
#include <cstdio>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <string>
#include <utility>
#include <vector>

using namespace restta;
using namespace frontend_flow;
using restta::platform::Key;
namespace fe = restta::ui::frontend;

namespace {

std::string expected_level(std::string_view level) {
    const mission::LevelEntry* e = mission::level_by_name(kFakeLevels, level);
    return e ? std::string(e->name) : std::string(level);
}

// Zug als inplay.plt in einen Temp-Spielordner schreiben (nur ohne RESTTA_DATA; der Spielordner bleibt unberührt).
bool write_inplay(const std::string& root, std::string_view level) {
    game_data::PlatoonFile p;
    p.save_name = "Test";
    p.lieutenant = "Rico";
    p.platoon_name = "Alpha";
    p.current_level = std::string(level);
    const std::vector<uint8_t> bytes = game_data::write_platoon(p, "Mon Jan 01 00:00:00 2001");
    files::FileSystem fs(root);
    return fs.write_all(game_data::platoon_path(game_data::kSlotInPlay), bytes);
}

// Die getippten Namen (Zug "ab", Leutnant "cd") stehen im nächsten Bild.
void check_typed_names_drawn(Rig& r) {
    ui::RecordingCanvas canvas;
    r.host.text_renderer.drawn.clear();
    for (auto& [h, fn] : r.host.draws) fn(canvas);
    bool a = false, c = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) {
        a = a || t.text == "ab";
        c = c || t.text == "cd";
    }
    CHECK(a);
    CHECK(c);
}

// LaunchTeam drücken; Drücken in 0x28: 0x38 und 0x34.
void click_launch_with_sounds(Rig& r) {
    const size_t n = r.host.effects.size();
    REQUIRE(r.click(fe::kLaunchTeam));
    bool press = false, click34 = false;
    for (size_t i = n; i < r.host.effects.size(); ++i) {
        press = press || r.host.effects[i] == fe::kEffectPress;
        click34 = click34 || r.host.effects[i] == fe::kEffectCampaignPress;
    }
    CHECK(press);
    CHECK(click34);
}

}  // namespace

TEST("ui: frontend Hauptmenü rechts unten, Musik 6, Weiterspielen nur mit inplay.plt") {
    bool data = false;
    const std::string root = game_root("frontend_menu", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.top_kind() == fe::MainMenuScreen::kKind);
    CHECK_EQ(r.host.inputs.size(), size_t{1});
    CHECK_EQ(r.host.draws.size(), size_t{1});
    CHECK_EQ(r.host.settles, 1);
    REQUIRE(!r.host.music.empty());
    CHECK_EQ(r.host.music.back(), fe::kMusicMainMenu);
    auto* menu = static_cast<fe::MainMenuScreen*>(r.top());
    const ui::FrameRefs& b = menu->buttons();
    REQUIRE(static_cast<bool>(b));
    CHECK_EQ(b.root->rect.x0, 640.0f - b.width);
    CHECK_EQ(b.root->rect.y0, 480.0f - b.height);
    CHECK(r.enabled(fe::kNewGame));
    const files::FileSystem fs(r.host.fs);
    CHECK_EQ(r.enabled(fe::kContinueGame), game_data::load_platoon(fs, game_data::kSlotInPlay).ok());
    if (data) {
        // docs/eingabe.md: Optionen 554,445 trifft GameOptions, Training 380,445 trifft Training.
        CHECK_EQ(menu->ui().hit_test(554, 445), static_cast<ui::Widget*>(b.button(fe::kGameOptions)));
        CHECK_EQ(menu->ui().hit_test(380, 445), static_cast<ui::Widget*>(b.button(fe::kTraining)));
    }
    // Begrüßung über Bild 1 von FederalNetwork.
    ui::RecordingCanvas canvas;
    for (auto& [h, fn] : r.host.draws) fn(canvas);
    const bool welcome_back = menu->can_continue();
    const std::string want = welcome_back
                                 ? fe::format_line(r.host.locale_table.line(fe::kLineWelcomeBack),
                                                   game_data::load_platoon(fs, game_data::kSlotInPlay)->lieutenant)
                                 : std::string(r.host.locale_table.line(fe::kLineWelcome));
    bool found = false;
    for (const DrawnText& t : r.host.text_renderer.drawn) found = found || t.text == want;
    CHECK(found);
}

TEST("ui: frontend Training bis mission_selected(TR_1, true)") {
    bool data = false;
    const std::string root =
        game_root("frontend_training", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.top_kind() == fe::TrainingSelectScreen::kKind);
    {
        // Vier Symbole, je auf ihren Platz beschnitten; Kopf, Überschrift und vier Beschriftungen als Text.
        auto* ts = static_cast<fe::TrainingSelectScreen*>(r.top());
        ui::RecordingCanvas canvas;
        r.host.text_renderer.drawn.clear();
        for (auto& [h, fn] : r.host.draws) fn(canvas);
        std::vector<ui::RectF> clips;
        for (const ui::DrawCall& c : canvas.calls())
            if (c.kind == ui::DrawCall::Kind::PushClip) clips.push_back(c.dst);
        REQUIRE(clips.size() == 4);
        for (int k = 0; k < 4; ++k) CHECK(clips[static_cast<size_t>(k)] == ts->icon_slot(k));
        CHECK_EQ(canvas.clip_depth(), 0);
        CHECK_EQ(canvas.unbalanced_pops(), 0);
        CHECK_EQ(ts->selection(), -1);
        const std::string_view head = r.host.locale_table.line(fe::kLineTrainingTitle);
        bool head_drawn = head.empty();
        for (const DrawnText& t : r.host.text_renderer.drawn) head_drawn = head_drawn || t.text == head;
        CHECK(head_drawn);
    }
    REQUIRE(r.click(fe::kTraining1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(!r.enabled(fe::kOverviewSave));  // Training: c4 aus
    CHECK(r.enabled(fe::kOverviewLaunch));
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    CHECK(!r.enabled(fe::kMissionBriefing));  // C1M1A: 6, 7, 8 aus
    CHECK(!r.enabled(fe::kUnitEquip));
    CHECK(r.host.selected.empty());
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string(kFakeTraining[0]));
    CHECK(r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Klickpunkte aus docs/eingabe.md bis mission_selected") {
    bool data = false;
    const std::string root =
        game_root("frontend_points", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    if (!data) SKIP("RESTTA_DATA fehlt");
    r.start(game::kFrontEndMainMenu);
    r.click_at(380, 445);  // Training
    REQUIRE(r.top_kind() == fe::TrainingSelectScreen::kKind);
    r.click_at(112, 318);  // Haken unter dem ersten Training (TR_1)
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    r.click_at(563, 458);  // Haken der Übersicht (c5)
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    r.click_at(156, 474);  // Haken der Einsatzbesprechung (LaunchTeam)
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M1A"));
    CHECK(r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend neuer Zug über die Kampagne bis mission_selected(c1m2, false)") {
    bool data = false;
    const std::string root =
        game_root("frontend_newgame", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    const int stops_before = r.host.stops;
    REQUIRE(r.click(fe::kNewGame));
    REQUIRE(r.top_kind() == fe::NewPlatoonScreen::kKind);
    CHECK_EQ(r.host.stops, stops_before);  // Ergebnis 1: Musik läuft weiter
    auto* np = static_cast<fe::NewPlatoonScreen*>(r.top());
    CHECK(!r.enabled(fe::kNpOk));  // ohne Leutnant
    // cycle_text_send_8a5_527010: das Zugnamenfeld beginnt mit Locale 0x1bc (Abzeichen 0).
    CHECK_EQ(np->platoon_box()->text(),
             std::string(r.host.locale_table.line(fe::NewPlatoonScreen::kLinePlatoonNameBase, 0)));
    np->platoon_box()->set_text("");
    fill(r, np->platoon_box(), {Key::A, Key::B}, "ab");
    fill(r, np->lieutenant_box(), {Key::C, Key::D}, "cd");
    r.tick();
    CHECK(r.enabled(fe::kNpOk));
    check_typed_names_drawn(r);
    REQUIRE(r.click(fe::kNpOk));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK(r.enabled(fe::kOverviewSave));                     // kein Training
    CHECK_EQ(r.host.music.back(), fe::kMusicCampaignFirst);  // Kampagne 0
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK(r.enabled(fe::kMissionBriefing));
    REQUIRE(r.click(fe::kUnitEquip));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageEquip));
    REQUIRE(r.click(fe::kMissionBriefing));
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageBriefing));
    if (data) {
        // Seit Welle 8 (entry_limits_ok_529300): der neue Zug erfüllt die Pflicht von c1m2 nicht (zwei Raketenwerfer,
        // ein Granatwerfer; im Strike Team steht nur der Leutnant), LaunchTeam bleibt aus.
        CHECK(!r.enabled(fe::kLaunchTeam));
        CHECK(!camp->launch_check().ok);
        CHECK(!camp->launch_check().missing.empty());
        CHECK(r.host.selected.empty());
        // Seit Welle 9: AutoSelect (0x33) füllt das Strike Team aus der Reserve und verteilt die Pflichtausrüstung.
        CHECK_EQ(camp->strike_count(), 1);
        REQUIRE(r.click(fe::kAutoSelect));
        CHECK(camp->launch_check().ok);
        CHECK_EQ(camp->strike_count(), 12);
    }
    click_launch_with_sounds(r);
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("C1M2"));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Weiterspielen mit inplay.plt bis mission_selected") {
    bool data = false;
    const std::string root = game_root("frontend_continue", &data);
    if (!data) REQUIRE(write_inplay(root, "C1M3"));
    Rig r(root, data);
    const files::FileSystem fs(root);
    auto inplay = game_data::load_platoon(fs, game_data::kSlotInPlay);
    if (!inplay) SKIP("platoons/inplay.plt fehlt im Spielordner");
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.enabled(fe::kContinueGame));
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    REQUIRE(r.click(fe::kLaunchTeam));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, expected_level(inplay->current_level));
    CHECK(!r.host.selected[0].second);
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend ExitGame endet mit kFrontEndQuit") {
    bool data = false;
    const std::string root = game_root("frontend_exit", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    const int stops_before = r.host.stops;
    REQUIRE(r.click(fe::kExitGame));
    CHECK(r.host.selected.empty());
    CHECK(r.host.stops > stops_before);  // Ergebnis 4: Musik aus
    check_ended(r, game::kFrontEndQuit);
}

TEST("ui: frontend Abbrechen führt zurück") {
    bool data = false;
    const std::string root =
        game_root("frontend_cancel", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTrainingCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kNewGame));
    REQUIRE(r.click(fe::kNpCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kGameOptions));
    REQUIRE(r.top_kind() == fe::OptionsScreen::kKind);
    REQUIRE(r.click(fe::kOptionsCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    REQUIRE(r.click(fe::kLoadGame));
    REQUIRE(r.top_kind() == fe::LoadSaveScreen::kKind);
    CHECK(r.widget(fe::kSaveOk) == nullptr);  // Laden: Speicherknöpfe versteckt
    REQUIRE(r.click(fe::kLoadCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    // Übersicht zurück: im Training zur Trainingsauswahl, Kampagne verlassen zur Übersicht.
    REQUIRE(r.click(fe::kTraining));
    REQUIRE(r.click(fe::kTraining1 + 1));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    REQUIRE(r.click(fe::kExitCampaign));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    REQUIRE(r.click(fe::kOverviewBack));
    CHECK_EQ(r.top_kind(), fe::TrainingSelectScreen::kKind);
    REQUIRE(r.click(fe::kTrainingCancel));
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    CHECK(r.ended.empty());
    CHECK(r.host.selected.empty());
    // Esc schließt im Front End nichts (keiner der Handler liest Tasten).
    r.key(Key::Escape);
    CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
}

TEST("ui: frontend Modi 3, 4, 1 und unbekannt") {
    bool data = false;
    const std::string root = game_root("frontend_modes", &data);
    {
        Rig r(root, data);
        r.start(game::kFrontEndTraining);
        CHECK_EQ(r.top_kind(), fe::TrainingSelectScreen::kKind);
    }
    {
        // Seit der Vorbereitung von Welle 7: Modus 4 legt den Filmbildschirm 0x32 an (ohne Filmspieler im Test wird
        // jeder Film im ersten Tick übersprungen), nach dem dritten Film das Hauptmenü (Art 5 Fall 6).
        Rig r(root, data);
        r.start(game::kFrontEndMovies);
        CHECK_EQ(r.top_kind(), 0x32);
        for (int i = 0; i < 40 && r.top_kind() != fe::MainMenuScreen::kKind; ++i) r.tick();
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    }
    {
        Rig r(root, data);
        r.start(2);
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
    }
    if (!data) {
        Rig r(root, data);
        r.start(game::kFrontEndCampaign);  // ohne inplay.plt: Hauptmenü
        CHECK_EQ(r.top_kind(), fe::MainMenuScreen::kKind);
        REQUIRE(write_inplay(root, "C1M2"));
    }
    const files::FileSystem fs(root);
    if (!game_data::load_platoon(fs, game_data::kSlotInPlay)) return;
    Rig r(root, data);
    r.start(game::kFrontEndCampaign);
    REQUIRE(r.top_kind() == fe::CampaignScreen::kKind);
    auto* camp = static_cast<fe::CampaignScreen*>(r.top());
    CHECK_EQ(camp->page(), static_cast<int>(fe::CampaignScreen::kPageDebriefing));
    CHECK(!camp->panel().root->visible());
    CHECK(camp->debrief_panel().root->visible());
    REQUIRE(r.click(fe::kExitDebrief));
    CHECK_EQ(r.top_kind(), fe::OverviewScreen::kKind);
}

TEST("ui: frontend endgame startet den Einsatz direkt aus der Übersicht") {
    const bool data = false;
    const std::string root = test::temp_dir("frontend_endgame");
    {
        files::FileSystem fs(root);
        fs.write_text(fe::kInterfaceB2d, fake_interface());
    }
    REQUIRE(write_inplay(root, "endgame"));
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    REQUIRE(r.click(fe::kContinueGame));
    REQUIRE(r.top_kind() == fe::OverviewScreen::kKind);
    CHECK_EQ(r.host.music.back(), fe::kMusicCampaignFirst + 2);  // ENDGAME: Kampagne 2
    REQUIRE(r.click(fe::kOverviewLaunch));
    REQUIRE(r.host.selected.size() == 1);
    CHECK_EQ(r.host.selected[0].first, std::string("ENDGAME"));
    check_ended(r, game::kFrontEndStartMission);
}

TEST("ui: frontend Töne bei Zeiger und Drücken") {
    bool data = false;
    const std::string root = game_root("frontend_sound", &data);  // erst setzen, dann lesen (Reihenfolge der Argumente)
    Rig r(root, data);
    r.start(game::kFrontEndMainMenu);
    ui::Widget* w = r.widget(fe::kTraining);
    REQUIRE(w != nullptr);
    const ui::RectF s = w->screen_rect();
    r.move(static_cast<int>(s.x0) + 2, static_cast<int>(s.y0) + 2);
    r.tick();
    REQUIRE(!r.host.effects.empty());
    CHECK_EQ(r.host.effects.back(), fe::kEffectHover);
    r.button(true);
    r.tick();
    CHECK_EQ(r.host.effects.back(), fe::kEffectPress);
}

// ORIGINAL: 0x528870 schaltet Briefing, Platoon Setup und Ausrüstung nur für c1m3, c1m1a, c1m1b, c1m1d aus; c1m1c
// fehlt in der Liste (0x58b2d8, 0x58b800, 0x58b7f8, 0x58b7f0).
TEST("ui: frontend gesperrte Level der Kampagnenleiste") {
    CHECK(fe::CampaignScreen::restricted_level("c1m1a"));
    CHECK(fe::CampaignScreen::restricted_level("C1M1B"));
    CHECK(fe::CampaignScreen::restricted_level("c1m1d"));
    CHECK(fe::CampaignScreen::restricted_level("C1M3"));
    CHECK(!fe::CampaignScreen::restricted_level("C1M1C"));
    CHECK(!fe::CampaignScreen::restricted_level("C1M2"));
    CHECK(!fe::CampaignScreen::restricted_level(""));
}

TEST("ui: frontend format_line ersetzt das erste %s") {
    CHECK_EQ(fe::format_line("Hallo Leutnant %s!", "Rico"), std::string("Hallo Leutnant Rico!"));
    CHECK_EQ(fe::format_line("100%% %s %s", "a"), std::string("100% a %s"));
    CHECK_EQ(fe::format_line("ohne", "x"), std::string("ohne"));
}

TEST("ui: frontend ohne Bildschirmverwaltung endet sofort") {
    // make_screens liefert nullptr: Fehler im Log, Ende mit kFrontEndQuit statt eines toten Front Ends.
    class NoScreens final : public fe::FrontEndHost {
    public:
        files::FileSystem fs;
        game_data::LocaleTable loc;
        FakeText text_renderer;
        std::vector<std::pair<std::string, bool>> selected;
        int added = 0;
        const files::FileSystem& files() const override { return fs; }
        const game_data::LocaleTable& locale() const override { return loc; }
        game_data::Language language() const override { return game_data::Language::English; }
        const ui::TextRenderer& text() const override { return text_renderer; }
        std::span<const mission::LevelEntry> levels() const override { return kFakeLevels; }
        std::span<const std::string_view> training_levels() const override { return kFakeTraining; }
        std::unique_ptr<ui::ScreenHost> make_screens() override { return nullptr; }
        uint32_t add_input(InputFn) override { return static_cast<uint32_t>(++added); }
        uint32_t add_draw(DrawFn) override { return static_cast<uint32_t>(++added); }
        void remove(uint32_t) override {}
        void mission_selected(std::string_view l, bool t) override { selected.push_back({std::string(l), t}); }
    };
    NoScreens host;
    std::vector<Ended> ended;
    TaskKernel kernel;
    kernel.register_class(kProbeClass, [&ended]() { return std::make_unique<ProbeTask>(ended); }, "Probe");
    fe::register_front_end_class(kernel, host);
    const TaskId probe = kernel.spawn(kProbeClass, TaskId{});
    kernel.spawn(game::kFrontEndClass, probe);
    kernel.flush();
    REQUIRE(ended.size() == 1);
    CHECK_EQ(ended[0].result, game::kFrontEndQuit);
    CHECK_EQ(host.added, 0);
}
