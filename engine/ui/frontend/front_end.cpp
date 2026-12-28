// Front-End-Task, Klasse 0x22 (entry_22_message_52abf0 0x52abf0; docs/engine/oberflaeche.md 3.1, 3.2;
// docs/engine/start-schleife.md 3.5, 3.7). Schnittstelle in front_end.h.
//
// Belegt am Nachbau (src/re/game/text_w24_12.cpp, naked asm 1:1):
//   Art 1 (Create, a = Modus, b weitergereicht): Block 0x1818 Byte nullen; sound_stream_close_all_4f5230,
//     sound_table_597c80_by_mask_4f4550(8) (Effekte der Ladegruppe 8); Ansicht mit Ebene 7 der Tabelle 0x560990
//     und Zeichenrückruf send_35fff_7_cb_52b4e0 (setzt nur die Ansicht, zeichnet selbst nichts);
//     names_lists_create_403610("Interface/Interface.b2d", self, Ansicht, 0x58b948, 0x58bb28, 0x28) nach +0x10;
//     BugIcon-Rahmen (0x58b9c0) prüfen: je Bild muss unit_type_index_by_name_49b890 einen Typ finden, sonst bt_fatal
//     0x58cac8; icon_tables_load_4ae7e0 nach +0x1c; Zeitgeber je Bild; send_15_479fc0(self); swap_5b1cd4_47a540(1).
//     Dann nach a (Sprungtabelle 0x52b460): 0 -> 0x23 Hauptmenü; 1 -> Zug aus 0x5bb1a8 laden (fn_4af440), 0x28 mit
//     b anlegen, 0x13 mit Seite 2 und b an 0x28; 2 -> nichts; 3 -> 0x31 Trainingsauswahl; 4 -> 0x32 Filmspieler.
//     Am Ende input_dispatch_14_479fe0(0), frame_stats_warmup, field488_set_from_flag_401ad0(1).
//   Art 2: Zeitgeber, Icon-Tabellen, Rahmen, Ansicht frei; sample_free_by_mask_4f4590(8).
//   Art 5 (ein Kind ist fertig, Klasse in Kind+0xc, Ergebnis b), Tabelle 0x52b498 mit Index Klasse - 0x23:
//     0x23 Hauptmenü (Fall 0, Tabelle 0x52b4ac): 0 Weiterspielen: Zug aus 0x5bb1a8 laden, 0x27 anlegen (Debugschalter
//       0x58cd38 setzt den Level aus der Tabelle); 1 -> 0x24; 2 -> 0x25 (a = 0); 3 -> 0x36; 4 -> Art 2 mit 0 an sich
//       selbst über die Warteschlange (Ende, Ergebnis 0 an die Wurzel); 5 -> 0x31.
//     0x24 neuer Zug (Fall 1): 1 -> platoon_new_from_template_4af050(Block +0x20), Zug nach 0x5bb1a8 schreiben
//       (fn_4afa00), 0x27; sonst 0x23.
//     0x25 Laden (Fall 2): 0xa4, 0xa6, 0xa7 -> wie Art 5 von 0x23 mit 0 (Weiterspielen); 0xa5 -> wie Art 5 von 0x27
//       mit 0x1c (zurück).
//     0x27 Übersicht (Fall 3): 0x1a -> Zug frei, 0x25 (a = 1, Speichern); 0x1b -> ist der Level "endgame" (0x58caa8),
//       wie Art 5 von 0x28 mit 9, sonst 0x28 anlegen, 0x13 mit Seite 1 an 0x28; 0x1c -> Zug frei, 0x31 bei Training
//       (0x5bb1a4 == 1), sonst 0x23.
//     0x28 Kampagne (Fall 4): 9 -> Zug nach 0x5bb1a8 schreiben, Art 2 mit 1 an sich selbst (Ende, Einsatz);
//       0xa, 0x11 -> Zug neu laden, 0x27.
//     0x31 Trainingsauswahl (Fall 5): 0x92 -> 0x23; 0x93 bis 0x96 -> 0x5bb1a4 = 1, 0x5bb1a8 = "platoons/training.plt",
//       platoon_new_preset_4af160(Tabelle 0x58bf4c + Kennung * 4), Zug schreiben, 0x27.
//     0x32 Filme (Fall 6): 0 -> 0x32 mit b = 1, 1 -> 0x32 mit b = 2, 2 -> 0x23.
//     0x36 Optionen (Fall 7): 0x23.
//   0x82e: Tooltip, 0xe13 (Grafik neu laden): Rahmen und Icon-Tabellen neu.
//
// Abbildung: Der Task besitzt die Bildschirmverwaltung (FrontEndHost::make_screens) und den FrontEndContext. Die
// Wurzel der Verwaltung ist FrontEndRoot (Klasse 0x22), alle Bildschirme liegen als Kinder darüber; Art 5 ist
// FrontEndRoot::on_child_closed. Die Mission ist der Level des Zugs; mission_selected kommt direkt vor dem Ende mit 1.
// Ladegruppe 8 (seit Welle 6): FrontEndHost::load_effects(8) nach sound_stream_close_all beim Anlegen,
// free_effects(8) als letzter Schritt von Art 2 (0x52aef9).
// Züge (seit Welle 6): Trainingszug und neuer Kampagnenzug entstehen über game::units (platoon_presets.h) und gehen
// wie fn_4afa00 über FrontEndHost::write_platoon (Ort nach Entscheidung 13.14). Der Zug lebt zusätzlich im
// FrontEndContext; wo das Original ihn aus 0x5bb1a8 neu lädt (Übersicht nach 0x25, Kampagne verlassen), bleibt er hier
// im Speicher (gleicher Inhalt, die Datei ist gerade geschrieben).
#include "ui/frontend/front_end.h"

#include "core/files.h"
#include "core/log.h"
#include "game/flow.h"
#include "mission/mission_result.h"
#include "mods/menu_scripts.h"
#include "ui/frontend/campaign.h"
#include "ui/frontend/frontend_screen.h"
#include "ui/frontend/main_menu.h"
#include "ui/frontend/mod_campaign.h"
#include "ui/frontend/options_screen.h"
#include "ui/frontend/training_select.h"
#include "ui/mod_layer.h"
#include "ui/movie_screen.h"
#include "video/video_table.h"

#include <memory>
#include <string>

namespace restta::ui::frontend {

namespace {

constexpr std::string_view kEndgameLevel = "endgame";  // 0x58caa8
constexpr std::string_view kNewPlatoonLevel = "c1m2";  // 0x56d458, Level eines neuen Zugs (0x4af050)

// Wurzel der Bildschirmverwaltung: der Block des Front Ends mit der Auswertung von Art 5.
class FrontEndRoot final : public Screen {
public:
    explicit FrontEndRoot(FrontEndContext& ctx) : Screen(game::kFrontEndClass), ctx_(ctx) {}

    void start(int64_t mode, int64_t b) {
        switch (mode) {
            case game::kFrontEndMainMenu:
                open_main_menu();
                break;
            case game::kFrontEndCampaign:
                // Seit Welle 8: Modus 1 gibt es nur nach einem Sieg (Tabelle 3.7, 0x402bc8; game/flow.cpp). Liegt
                // trotzdem ein Ergebnis ohne Sieg vor, führt der Weg wie nach Niederlage und Abbruch ins Hauptmenü.
                if (const mission::MissionResult* r = ctx_.host().last_mission_result();
                    r && r->outcome != mission::MissionOutcome::Won) {
                    log::warn("Front End: Modus 1 nach %s in %s, Hauptmenü", outcome_name(r->outcome),
                              r->level.c_str());
                    open_main_menu();
                    break;
                }
                // Zug aus 0x5bb1a8; im Modus 1 ist das immer inplay.plt (das Training kommt als Modus 3 zurück).
                if (!load_inplay()) {
                    open_main_menu();
                    break;
                }
                open(std::make_unique<CampaignScreen>(ctx_, CampaignScreen::kPageDebriefing, b));
                break;
            case game::kFrontEndTraining:
                open(std::make_unique<TrainingSelectScreen>(ctx_));
                break;
            case game::kFrontEndMovies:
                // Modus 4 (seit der Vorbereitung von Welle 7): Filmbildschirm 0x32 mit dem ersten Film der Videotabelle
                // (b = 0); jeder weitere nach Art 5 Fall 6 unten. Ohne Filmspieler überspringt der Bildschirm den Film.
                open(std::make_unique<MovieScreen>(ctx_.host().movie_output(), 0));
                break;
            default:
                // ABWEICHUNG: Modus 2 und unbekannte Modi legen im Original nichts an (Front End ohne Bildschirm).
                log::warn("Front End: unbekannter Modus %lld, Hauptmenü", static_cast<long long>(mode));
                open_main_menu();
                break;
        }
    }

    void on_child_closed(int child_kind, int64_t result) override {
        switch (child_kind) {
            case MainMenuScreen::kKind:
                main_menu_result(result);
                break;
            case NewPlatoonScreen::kKind:
                new_platoon_result(result);
                break;
            case LoadSaveScreen::kKind:
                // Original: 0xa4, 0xa6, 0xa7 laden inplay.plt neu (Fall 0 von 0x23). inplay.plt ist dort immer der
                // laufende Zug (geschrieben bei NP_OK, beim Laden kopiert); hier lebt er im Speicher, LoadSaveScreen
                // setzt ihn beim Laden.
                if (result == kLoadCancel) {
                    overview_result(kOverviewBack);
                } else {
                    open_overview();
                }
                break;
            case OverviewScreen::kKind:
                overview_result(result);
                break;
            case CampaignScreen::kKind:
                if (result == kLaunchTeam) {
                    launch();
                } else {
                    open_overview();  // 0xa, 0x11: Zug neu laden (hier unverändert im Speicher), 0x27
                }
                break;
            case TrainingSelectScreen::kKind:
                training_result(result);
                break;
            case MovieScreen::kKind:
                // Fall 6: 0 -> 0x32 mit b = 1, 1 -> 0x32 mit b = 2, sonst (2) -> 0x23.
                if (result >= 0 && result + 1 < video::kIntroMovieCount)
                    open(std::make_unique<MovieScreen>(ctx_.host().movie_output(), static_cast<int>(result) + 1));
                else
                    open_main_menu();
                break;
            case OptionsScreen::kKind:
                open_main_menu();
                break;
            default:
                break;
        }
    }

private:
    void new_platoon_result(int64_t result) {
        if (result != 1) {
            open_main_menu();
            return;
        }
        // platoon_new_from_template_4af050(Block +0x20): Level 0x56d458, Namen aus der Vorlage; dann fn_4afa00 nach
        // 0x5bb1a8 (inplay.plt, 0x5bb1a4 ist 0 seit dem Hauptmenü) und 0x27.
        CampaignState& state = ctx_.campaign();
        state.training = false;
        state.platoon = ctx_.new_campaign_platoon();
        state.level = state.platoon->current_level;
        if (state.level.empty()) state.level = std::string(kNewPlatoonLevel);
        ctx_.write_platoon(*state.platoon);
        open_overview();
    }

    void training_result(int64_t result) {
        if (result < kTraining1 || result > kTraining4) {
            open_main_menu();
            return;
        }
        const auto names = ctx_.host().training_levels();
        const size_t k = static_cast<size_t>(result - kTraining1);
        if (k >= names.size()) {
            log::error("Front End: kein Level für Trainingsknopf %lld", static_cast<long long>(result));
            open(std::make_unique<TrainingSelectScreen>(ctx_));
            return;
        }
        // 0x5bb1a4 = 1, 0x5bb1a8 = "platoons/training.plt", platoon_new_preset_4af160(0x58bf4c[Kennung]), fn_4afa00,
        // 0x27. Der Level kommt aus der Vorlage; die Trainingsliste des Hosts ist dieselbe Reihenfolge
        // (mission/level_table.cpp) und bleibt Rückfall, wenn der Zug nicht entsteht.
        CampaignState& state = ctx_.campaign();
        state = CampaignState{};
        state.training = true;
        state.level = std::string(names[k]);
        if (auto p = ctx_.new_training_platoon(kTrainingPresets[k])) {
            state.platoon = std::move(*p);
            if (!state.platoon->current_level.empty()) state.level = state.platoon->current_level;
            ctx_.write_platoon(*state.platoon);
        }
        open_overview();
    }

    void open_main_menu() { open(std::make_unique<MainMenuScreen>(ctx_)); }
    void open_overview() { open(std::make_unique<OverviewScreen>(ctx_)); }

    bool load_inplay() {
        auto p = game_data::load_platoon(ctx_.host().files(), game_data::kSlotInPlay);
        if (!p) {
            // ABWEICHUNG: Das Original legt 0x27 auch ohne Zug an und liest dann hinter einem Nullzeiger.
            log::error("Front End: Zug %s nicht lesbar: %s",
                       std::string(game_data::platoon_path(game_data::kSlotInPlay)).c_str(), p.error().c_str());
            return false;
        }
        CampaignState& state = ctx_.campaign();
        state = CampaignState{};
        state.platoon = p.take();
        state.level = state.platoon->current_level;
        return true;
    }

    void main_menu_result(int64_t result) {
        switch (result) {
            case kContinueGame:
                if (load_inplay()) {
                    open_overview();
                } else {
                    open_main_menu();
                }
                break;
            case kNewGame:
                open(std::make_unique<NewPlatoonScreen>(ctx_));
                break;
            case kLoadGame:
                open(std::make_unique<LoadSaveScreen>(ctx_, false));
                break;
            case kGameOptions:
                open(std::make_unique<OptionsScreen>(ctx_));
                break;
            case kExitGame:
                ctx_.finish(game::kFrontEndQuit);
                break;
            case kTraining:
                open(std::make_unique<TrainingSelectScreen>(ctx_));
                break;
            default:
                break;
        }
    }

    void overview_result(int64_t result) {
        switch (result) {
            case kOverviewSave:
                // Original gibt den Zug frei und lädt ihn nach dem Speichern aus inplay.plt neu; hier bleibt er im
                // Speicher.
                open(std::make_unique<LoadSaveScreen>(ctx_, true));
                break;
            case kOverviewLaunch:
                if (files::iequals(ctx_.campaign().level, kEndgameLevel)) {
                    launch();
                } else {
                    open(std::make_unique<CampaignScreen>(ctx_, CampaignScreen::kPageBriefing));
                }
                break;
            case kOverviewBack: {
                const bool training = ctx_.campaign().training;
                ctx_.campaign().platoon.reset();
                if (training) {
                    open(std::make_unique<TrainingSelectScreen>(ctx_));
                } else {
                    open_main_menu();
                }
                break;
            }
            default:
                break;
        }
    }

    // 0x28 mit 9: Zug schreiben (fn_4afa00 nach 0x5bb1a8), Ende mit 1. Der Name kommt aus der Leveltabelle, wenn es den
    // Level gibt. Ohne Zug im Speicher (Tabellen fehlten beim Anlegen) wird nichts geschrieben.
    void launch() {
        if (ctx_.campaign().platoon) ctx_.write_platoon(*ctx_.campaign().platoon);
        const mission::LevelEntry* e = ctx_.level_entry();
        const std::string name = e ? std::string(e->name) : ctx_.campaign().level;
        ctx_.stop_music();  // Art 2 von 0x28: sound_stream_close_all_4f5230
        ctx_.host().mission_selected(name, ctx_.campaign().training);
        ctx_.finish(game::kFrontEndStartMission);
    }

    FrontEndContext& ctx_;
};

class FrontEndTask final : public Task {
public:
    explicit FrontEndTask(FrontEndHost& host) : host_(host) {}
    ~FrontEndTask() override { shut_down(); }
    FrontEndTask(const FrontEndTask&) = delete;
    FrontEndTask& operator=(const FrontEndTask&) = delete;
    FrontEndTask(FrontEndTask&&) = delete;
    FrontEndTask& operator=(FrontEndTask&&) = delete;

    int64_t on_message(TaskKernel& k, Msg msg, const MsgArgs& args) override {
        switch (msg) {
            case Msg::Create:
                create(k, args);
                break;
            case Msg::Destroy:
                shut_down();
                break;
            default:
                break;
        }
        return 0;
    }

private:
    void create(TaskKernel& k, const MsgArgs& args) {
        ctx_ = std::make_unique<FrontEndContext>(host_);
        const TaskId self = id();
        ctx_->set_finish([&k, self](int64_t result) { k.finish(self, result); });
        ctx_->stop_music();                // sound_stream_close_all_4f5230
        host_.load_effects(kEffectGroup);  // sound_table_597c80_by_mask_4f4550(8)
        effects_loaded_ = true;
        screens_ = host_.make_screens();
        if (!screens_) {
            log::error("Front End: keine Bildschirmverwaltung");
            k.finish(self, game::kFrontEndQuit);
            return;
        }
        mods_ = host_.menu_scripts();
        input_ =
            host_.add_input([this](const input::InputFrame& in, double tick_seconds) { update(in, tick_seconds); });
        draw_ = host_.add_draw([this](Canvas& canvas) { draw(canvas); });
        auto root = std::make_unique<FrontEndRoot>(*ctx_);
        FrontEndRoot* r = root.get();
        screens_->set_root(std::move(root));
        r->start(args.a, args.b);
        if (mods_) {
            mods_->attach(menu_campaign(*ctx_, *screens_));
            debriefing_reported_ = false;
        }
        host_.settle_clock();  // frame_stats_warmup
    }

    void update(const input::InputFrame& in, double tick_seconds) {
        if (!screens_) return;
        if (!mods_) {
            screens_->update(in, tick_seconds);
            return;
        }
        const bool taken = mods_->ui().pointer(mod_pointer(in));
        screens_->update(taken ? without_left_button(in) : in, tick_seconds);
        if (!screens_) return;  // the tick ended the front end
        const std::string_view name = screen_name(screens_->top());
        mods_->tick(name);
        const mission::MissionResult* r = host_.last_mission_result();
        if (name == "debriefing" && r && !debriefing_reported_) {
            debriefing_reported_ = true;
            mods_->debriefing({mission::outcome_text_en(r->outcome), r->level, r->soldiers_killed, r->enemies_killed});
        }
        // After the screens, so that the mod's tooltip wins over the button below it.
        if (const std::string* tip = mods_->ui().tooltip_update()) host_.set_tooltip(*tip);
    }

    void draw(Canvas& canvas) const {
        if (!screens_) return;
        screens_->draw(canvas);
        if (mods_) draw_mod_ui(canvas, host_.text(), mods_->ui(), [this](std::string_view p) { return mod_image(p); });
    }

    TextureId mod_image(std::string_view path) const {
        auto* images = dynamic_cast<ImageSource*>(&host_);
        return images ? images->image(path) : kNoTexture;
    }

    void shut_down() {
        if (input_) host_.remove(input_);
        if (draw_) host_.remove(draw_);
        input_ = draw_ = 0;
        if (mods_) mods_->detach();  // its campaign points into ctx_
        mods_ = nullptr;
        screens_.reset();
        ctx_.reset();
        // sample_free_by_mask_4f4590(8) als letzter Schritt von Art 2 (0x52aef9); nur einmal je Anlegen.
        if (effects_loaded_) host_.free_effects(kEffectGroup);
        effects_loaded_ = false;
    }

    // Maske der Ladegruppe: push 8 vor sound_table_597c80_by_mask_4f4550 (Art 1) und bei 0x52aef9 (Art 2).
    static constexpr uint32_t kEffectGroup = 0x8;

    FrontEndHost& host_;
    std::unique_ptr<FrontEndContext> ctx_;
    std::unique_ptr<ScreenHost> screens_;
    mods::MenuScripts* mods_ = nullptr;
    bool debriefing_reported_ = false;
    uint32_t input_ = 0;
    uint32_t draw_ = 0;
    bool effects_loaded_ = false;
};

}  // namespace

void register_front_end_class(TaskKernel& kernel, FrontEndHost& host) {
    kernel.register_class(
        game::kFrontEndClass, [&host]() -> std::unique_ptr<Task> { return std::make_unique<FrontEndTask>(host); },
        "FrontEnd");
}

}  // namespace restta::ui::frontend
