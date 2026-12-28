// ui::frontend::FrontEndHost der Engine (Paket w4-zusammenbau): Dienste, Einhänger der Hauptschleife, Ton und Ergebnis
// für den Front-End-Task 0x22 (ui/frontend/front_end.h).
//
// Dateien, Locale und Sprache kommen aus der Engine. Was Nachbarpakete umsetzen (Schrift ui::TextRenderer, Leveltabelle
// mission::level_table(), Bildschirmverwaltung ui::ScreenManager, audio::SoundSystem, Zeichenfläche
// render::CanvasRenderer), steckt die Integration als std::function in links() ein; dieses Paket baut ohne sie.
// Ohne Einhänger: text() misst und zeichnet nichts, levels() und training_levels() sind leer, make_screens() liefert
// nullptr mit Fehler im Log, Ton ist stumm, gezeichnet wird nichts, Tooltip und Ladegruppen haben keine Wirkung.
// Seit Welle 5 (w5-zusammenbau) setzt die Engine Tooltip (ui::MouseCursor) und Ladegruppen (audio::SoundSystem) ein;
// aufgerufen werden sie erst mit der Front-End-Nacharbeit in Welle 6. Die Wahl aus mission_selected liest
// EngineMissionHost (app/mission_host.h) für den Einsatz.
//
// Eingabe und Zeichnen: Der Task meldet seine Empfänger mit add_input und add_draw an und mit remove ab (architektur.md
// 3). Die Engine ruft je Tick deliver_input (alle Eingabe-Empfänger in Reihenfolge des Anmeldens) und je Bild
// draw_surface (alle Zeichner auf dem Canvas der Integration). Abmelden ist auch aus einem laufenden Empfänger heraus
// erlaubt; der Eintrag wird ab sofort übersprungen.
//
// Spielstände (seit Welle 6, w6-zusammenbau, Entscheidung 13.14): write_platoon schreibt platoons/<Datei> in die Wurzel
// für eigene Stände (set_save_root, gewählt mit choose_save_root); die Engine setzt dieselbe Wurzel als erste in ihre
// Dateischicht, damit das Spiel eigene Stände vor denen des Spielordners liest.
#pragma once

#include "core/files.h"
#include "ui/frontend/front_end.h"
#include "ui/frontend/image_source.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

// Wo eigene Spielstände liegen (Entscheidung 13.14): Ordner, unter dem platoons/ angelegt wird.
enum class SavePlace : uint8_t { GameDir, SettingsDir, UserDir };
struct SaveRoot {
    std::string dir;  // nativer Ordner, Trenner am Ende wie geliefert (Spielordner, Ordner der --settings-Datei, ...)
    SavePlace place = SavePlace::GameDir;
};
// Wahl nach 13.14: mit --settings (settings_dir = Ordner der Datei, nicht leer) dort, nie im Spielordner; sonst der
// Spielordner, wenn writable(game_dir), sonst user_dir (platform::user_config_dir(); leer: doch der Spielordner, das
// Schreiben scheitert dann). writable wird nur ohne --settings und höchstens einmal gerufen.
SaveRoot choose_save_root(const std::string& game_dir, const std::string& user_dir, const std::string& settings_dir,
                          const std::function<bool(const std::string&)>& writable);
const char* save_place_name(SavePlace place);
// Spielstände des Hook-Nachbaus (#5470): Unter Program Files schrieb er sie in den VirtualStore
// (local_app_data + "/VirtualStore/" + Spielordner ohne Laufwerk), den die Engine mit ihrem Manifest nicht sieht.
// Kopiert dessen platoons/ einmalig nach user_dir, nur solange dort kein platoons/ liegt (Gelöschtes kommt so nicht
// wieder). Rückgabe: Zahl der kopierten Dateien.
int take_virtual_store_saves(const std::string& game_dir, const std::string& local_app_data,
                             const std::string& user_dir);
// Dateiname für write_platoon: ein Name ohne Ordner ("training.plt", "sg3.plt"), keine Trenner, kein "..", nicht leer.
bool valid_platoon_file_name(std::string_view name);

class EngineFrontEndHost final : public ui::frontend::FrontEndHost, public ui::frontend::ImageSource {
public:
    // Einhänger der Integration.
    struct Links {
        std::function<const ui::TextRenderer*()> text;                       // FontSet (w4-canvas)
        std::function<std::span<const mission::LevelEntry>()> levels;        // mission::level_table() (w4-level)
        std::function<std::span<const std::string_view>()> training_levels;  // mission::training_levels()
        std::function<std::unique_ptr<ui::ScreenHost>()> make_screens;       // ui::ScreenManager (w4-bildschirme)
        std::function<void(int)> play_effect;                                // audio::SoundSystem (w4-ton)
        std::function<void(int)> play_music;
        std::function<void()> stop_music;
        std::function<void()> settle_clock;  // Engine: MainLoop::settle_clock
        // Zeichenfläche je Bild (Integration: render::CanvasRenderer, begin_frame darin). nullptr: nichts zeichnen.
        std::function<ui::Canvas*()> canvas;
        // Seit Welle 5 (w5-zusammenbau): Tooltip am Mauszeiger (Engine: ui::MouseCursor::set_tooltip) und
        // Ladegruppen der Effekte (Engine: audio::SoundSystem::load_effects, free_effects).
        std::function<void(std::string_view)> set_tooltip;
        std::function<void(uint32_t)> load_effects;
        std::function<void(uint32_t)> free_effects;
        // Seit Welle 6: nach write_platoon (Engine: Zwischenspeicher der Dateischicht leeren, damit sie die neue
        // Datei findet).
        std::function<void()> files_changed;
        // Seit der Vorbereitung von Welle 7: Filmausgabe (app/movie_output.h, w7-film) und Ergebnis des letzten
        // Einsatzes (mission/mission_result.h, Erzeugung w7-ablauf). Leer: nullptr.
        std::function<ui::MovieOutput*()> movie_output;
        std::function<const mission::MissionResult*()> last_mission_result;
        // Seit Welle 7 (w7-ablauf, Entscheidung 13.18): Zustand 0x5bb1a4 der Wurzel (Training) setzen, bei jeder Wahl
        // eines Einsatzes (mission_selected, preselect_mission). Engine: connect_training_flag. Leer: keine Wirkung.
        std::function<void(bool training)> set_training;
        // Seit der Integration von Welle 9: Saat neuer Züge (Engine: --seed). Leer: Uhrzeit.
        std::function<std::optional<uint32_t>()> random_seed;
        // Lua mods of the menus. Empty: none.
        std::function<mods::MenuScripts*()> menu_scripts;
        // The research tree of the mods (mods::ModSet::research). Empty: the original's upgrades.
        std::function<const game::Research*()> research;
        // Rank and medal tables of mods. Empty: none.
        std::function<const game::units::CareerRules*()> career_rules;
        std::function<const game::units::EquipmentRules*()> equipment_rules;
        // Platoon size and level limits of mods (tables/limits.ini). Empty: the original's.
        std::function<const game::PlatoonRules*()> platoon_rules;
        // Single images as textures, the soldier portraits (engine: gfx::TextureRegistry::get_id). Empty: no portraits.
        std::function<ui::TextureId(std::string_view)> image;
        // Options page 0x36 (engine: app/engine_options.cpp). Empty: defaults, nothing stored.
        std::function<ui::frontend::OptionsValues()> options_values;
        std::function<std::vector<ui::frontend::ScreenSize>()> screen_sizes;
        std::function<void(const ui::ingame::MenuVolumes&)> preview_volumes;
        std::function<void(const ui::frontend::OptionsValues&)> store_options;
        std::function<void(int)> play_dialogue;
    };

    // Gewählter Einsatz (mission_selected).
    struct Selection {
        std::string level;
        bool training = false;
    };

    // files und locale müssen länger leben als der Host (Besitz: app::Engine).
    EngineFrontEndHost(const files::FileSystem& files, const game_data::LocaleTable& locale);
    ~EngineFrontEndHost() override;
    EngineFrontEndHost(const EngineFrontEndHost&) = delete;
    EngineFrontEndHost& operator=(const EngineFrontEndHost&) = delete;
    EngineFrontEndHost(EngineFrontEndHost&&) = delete;
    EngineFrontEndHost& operator=(EngineFrontEndHost&&) = delete;

    Links& links() { return links_; }
    void set_language(game_data::Language language) { language_ = language; }

    // FrontEndHost
    const files::FileSystem& files() const override { return files_; }
    const game_data::LocaleTable& locale() const override { return locale_; }
    game_data::Language language() const override { return language_; }
    const ui::TextRenderer& text() const override;
    std::span<const mission::LevelEntry> levels() const override;
    std::span<const std::string_view> training_levels() const override;
    std::unique_ptr<ui::ScreenHost> make_screens() override;

    uint32_t add_input(InputFn fn) override;
    uint32_t add_draw(DrawFn fn) override;
    void remove(uint32_t handle) override;
    void settle_clock() override;

    void play_effect(int effect_id) override;
    void play_music(int track) override;
    void stop_music() override;
    void load_effects(uint32_t mask) override;
    void free_effects(uint32_t mask) override;
    void set_tooltip(std::string_view text) override;

    // Merkt sich die Wahl und schreibt eine Logzeile; den Einsatz wählt danach EngineMissionHost::selected_level.
    ui::MovieOutput* movie_output() override { return links_.movie_output ? links_.movie_output() : nullptr; }
    const mission::MissionResult* last_mission_result() const override {
        return links_.last_mission_result ? links_.last_mission_result() : nullptr;
    }
    mods::MenuScripts* menu_scripts() override { return links_.menu_scripts ? links_.menu_scripts() : nullptr; }
    const game::Research* research() const override { return links_.research ? links_.research() : nullptr; }
    const game::units::CareerRules* career_rules() const override {
        return links_.career_rules ? links_.career_rules() : nullptr;
    }
    const game::units::EquipmentRules* equipment_rules() const override {
        return links_.equipment_rules ? links_.equipment_rules() : nullptr;
    }
    const game::PlatoonRules* platoon_rules() const override {
        return links_.platoon_rules ? links_.platoon_rules() : nullptr;
    }
    std::optional<uint32_t> random_seed() const override {
        return links_.random_seed ? links_.random_seed() : std::nullopt;
    }
    void mission_selected(std::string_view level_name, bool training) override;
    ui::frontend::OptionsValues options_values() const override {
        return links_.options_values ? links_.options_values() : ui::frontend::OptionsValues{};
    }
    std::vector<ui::frontend::ScreenSize> screen_sizes() const override {
        return links_.screen_sizes ? links_.screen_sizes() : std::vector<ui::frontend::ScreenSize>{};
    }
    void preview_volumes(const ui::ingame::MenuVolumes& volumes) override {
        if (links_.preview_volumes) links_.preview_volumes(volumes);
    }
    void store_options(const ui::frontend::OptionsValues& values) override {
        if (links_.store_options) links_.store_options(values);
    }
    void play_dialogue(int sound_id) override {
        if (links_.play_dialogue) links_.play_dialogue(sound_id);
    }
    // platoons/<file_name> in die Wurzel der eigenen Stände (13.14). false ohne Wurzel, bei ungültigem Namen
    // (valid_platoon_file_name), leeren Bytes oder Schreibfehler; Logzeile in jedem Fall.
    bool write_platoon(std::string_view file_name, std::span<const uint8_t> bytes) override;

    // ImageSource: kNoTexture without links().image or when the file is missing (the registry hands out an id even
    // then).
    ui::TextureId image(std::string_view game_path) override;

    // Spielstände (13.14)
    void set_save_root(const SaveRoot& root);
    const std::optional<SaveRoot>& save_root() const { return save_root_; }
    // Startschalter --mission bzw. --sweep: Wahl ohne Front End (wie mission_selected samt 0x5bb1a4, Logzeile mit
    // Herkunft origin).
    void preselect_mission(std::string_view level_name, bool training,
                           std::string_view origin = "Startschalter --mission");

    // für die Engine
    // Phase::Input: InputFrame des Ticks an alle angemeldeten Eingabe-Empfänger.
    void deliver_input(const input::InputFrame& in, double tick_seconds);
    // Oberflächen-Ebene: Canvas aus links().canvas holen und alle Zeichner darauf rufen. false ohne Canvas (dann wird
    // nichts gezeichnet, auch kein Zeichner gerufen).
    bool draw_surface();
    // Alle Zeichner auf einem gegebenen Canvas (Tests, Werkzeuge).
    void draw_on(ui::Canvas& canvas);

    size_t input_count() const;  // angemeldete, nicht abgemeldete Eingabe-Empfänger
    size_t draw_count() const;
    const std::optional<Selection>& selection() const { return selection_; }

private:
    struct Entry {
        uint32_t handle = 0;
        bool alive = true;
        InputFn input;
        DrawFn draw;
    };
    void compact();

    const files::FileSystem& files_;
    const game_data::LocaleTable& locale_;
    game_data::Language language_ = game_data::Language::English;
    Links links_;
    std::vector<Entry> inputs_;
    std::vector<Entry> draws_;
    uint32_t next_handle_ = 1;
    int depth_ = 0;  // laufende Aufrufe (Abmelden währenddessen nur markieren)
    std::optional<Selection> selection_;
    std::optional<SaveRoot> save_root_;
    files::FileSystem saves_;  // nur die Wurzel der eigenen Stände (Ziel von write_all)
};

class EngineFlowHost;
// Training nach dem Sieg (Entscheidung 13.18, Paket w7-ablauf): Jede Wahl eines Einsatzes im Front End setzt den
// Zustand 0x5bb1a4 der Wurzel (EngineFlowHost::exchange_campaign_fresh_start) auf ihr Training-Flag; nach einem Sieg
// führt die Wurzel damit ins Training 0x31 (Modus 3) statt in die Kampagne (Modus 1, game/flow.cpp
// on_transition_shown). Im Original setzt die Trainingsauswahl 1 (0x52abf0 Art 5 Fall 5, Knöpfe 0x93 bis 0x96:
// global_5bb1a4_exchange(1) nach L_52b04a) und das Hauptmenü 0 (Create 0x529c00, global_5bb1a4_exchange(ebx = 0) bei
// L_529e41); dazwischen ist 0x5bb1a4 genau das Training-Flag der Wahl, darum genügt hier die Wahl. Setzt
// front_end.links().set_training; beide müssen länger leben als die Verbindung (Besitz: app::Engine).
void connect_training_flag(EngineFrontEndHost& front_end, EngineFlowHost& flow);

}  // namespace restta::app
