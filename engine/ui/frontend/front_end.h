// Front-End-Task (Klasse 0x22, entry_22_message_52abf0; docs/engine/oberflaeche.md 3.1, 3.2, Arbeitspaket U7;
// docs/engine/start-schleife.md 3.5, 3.7).
//
// Eingefroren seit der Vorbereitung von Welle 4, Umsetzung Paket w4-frontend (ui/frontend/front_end.cpp und weitere
// Dateien unter ui/frontend/). Die Wurzel (game/flow.h) legt den Task mit Modus a an (game::kFrontEndMainMenu,
// kFrontEndCampaign, kFrontEndTraining; kFrontEndMovies nur ohne Startschalter nomovies, Videos werden bis
// Meilenstein 7 übersprungen) und bekommt beim Ende ChildEnded mit b = game::kFrontEndQuit oder
// game::kFrontEndStartMission.
//
// Alles, was das Front End von außen braucht, geht über FrontEndHost: umgesetzt von der Engine (app, Paket
// w4-zusammenbau, Verbindung bei der Integration), im Test von einer Attrappe. So hängt ui nicht an app
// (Modulkarte, architektur.md 2) und das Front End baut ohne die Umsetzungen der Nachbarpakete.
#pragma once

#include "core/files.h"
#include "core/tasks.h"
#include "game/platoon_rules.h"
#include "game_data/locale.h"
#include "input/input_frame.h"
#include "mission/level_table.h"
#include "mission/mission_result.h"
#include "ui/canvas.h"
#include "ui/ingame/mission_menu.h"
#include "ui/movie_screen.h"
#include "ui/screen.h"
#include "ui/text.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string_view>
#include <vector>

namespace restta::game {
struct Research;
}
namespace restta::game::units {
struct CareerRules;
struct EquipmentRules;
}  // namespace restta::game::units

namespace restta::mods {
class MenuScripts;
}  // namespace restta::mods

namespace restta::ui::frontend {

// A resolution of the list on the options page.
struct ScreenSize {
    int width = 0;
    int height = 0;
    bool operator==(const ScreenSize&) const = default;
};

// What the options page 0x36 edits, with the offsets in the options block of the original.
struct OptionsValues {
    ScreenSize size{640, 480};    // +0x68, +0x6c
    int texture = 2;              // +0x10, quality 0 to 2
    int terrain = 1;              // +0x14
    int particles = 2;            // +0x18
    int surface = 2;              // +0x1c
    int sound_quality = 1;        // +0x20
    bool hardware_sound = true;   // +0x24
    ingame::MenuVolumes volumes;  // +0x2c to +0x34
    bool operator==(const OptionsValues&) const = default;
};

class FrontEndHost {
public:
    FrontEndHost() = default;
    virtual ~FrontEndHost() = default;
    FrontEndHost(const FrontEndHost&) = delete;
    FrontEndHost& operator=(const FrontEndHost&) = delete;
    FrontEndHost(FrontEndHost&&) = delete;
    FrontEndHost& operator=(FrontEndHost&&) = delete;

    // Dienste
    virtual const files::FileSystem& files() const = 0;
    virtual const game_data::LocaleTable& locale() const = 0;
    virtual game_data::Language language() const = 0;
    virtual const TextRenderer& text() const = 0;
    // Leveltabelle 0x596478 und Levelnamen der Trainingsknöpfe (mission/level_table.h, Paket w4-level).
    virtual std::span<const mission::LevelEntry> levels() const = 0;
    virtual std::span<const std::string_view> training_levels() const = 0;
    // Neue Bildschirmverwaltung (ui::ScreenManager, Paket w4-bildschirme); der Task besitzt sie (architektur.md 6).
    virtual std::unique_ptr<ScreenHost> make_screens() = 0;

    // Hauptschleife
    // Einhänger, solange der Task lebt (architektur.md 3: Einhänger beim Anlegen anmelden, beim Beenden abmelden).
    // Eingabe je Tick in Phase::Input mit dem InputFrame des Ticks und dessen Dauer; Zeichnen je Bild auf dem Canvas
    // der Oberfläche (logische Pixel 640x480). Rückgabe: Griff (> 0) für remove.
    using InputFn = std::function<void(const input::InputFrame& in, double tick_seconds)>;
    using DrawFn = std::function<void(Canvas& canvas)>;
    virtual uint32_t add_input(InputFn fn) = 0;
    virtual uint32_t add_draw(DrawFn fn) = 0;
    virtual void remove(uint32_t handle) = 0;
    // frame_stats_warmup 0x533f50 nach Ladevorgängen (oberflaeche.md 3.2).
    virtual void settle_clock() {}

    // Ton (ohne audio::SoundSystem: nichts)
    virtual void play_effect(int effect_id) { (void)effect_id; }  // Index in sounddef.txt (Effekttabelle 0x597c78)
    virtual void play_music(int track) { (void)track; }           // Index der Musiktabelle 0x59e218
    virtual void stop_music() {}
    // Ladegruppen der Effekte (seit Vorbereitung Welle 5, additiv): Das Front End lädt beim Anlegen die Effekte der
    // Gruppe 8 und gibt sie beim Beenden frei (0x4f4550 bzw. 0x4f4590 aus 0x52abf0; Maske belegt w5-oberflaeche).
    virtual void load_effects(uint32_t mask) { (void)mask; }
    virtual void free_effects(uint32_t mask) { (void)mask; }

    // Mauszeiger (seit Vorbereitung Welle 5, additiv)
    // Tooltip am Mauszeiger (ui::MouseCursor::set_tooltip in der Engine, Tooltip nach 0,15 s); leerer Text löscht.
    // Der Text kommt aus der Locale (Zeile 0xd8 + 1 + Kennung des Knopfs, Befund w4-frontend).
    virtual void set_tooltip(std::string_view text) { (void)text; }

    // Spielstände (seit Vorbereitung Welle 6, additiv)
    // Zugdatei schreiben (file_name wie "training.plt", bytes von game_data::write_platoon_file bzw.
    // game::units::new_preset_platoon). Ort nach Entscheidung 13.14 (Engine-Seite w6-zusammenbau): platoons/ im
    // Spielordner, wenn beschreibbar und kein --settings gesetzt; sonst neben der Einstellungsdatei bzw. im
    // Benutzerprofil. false: nicht geschrieben (Vorgabe).
    virtual bool write_platoon(std::string_view file_name, std::span<const uint8_t> bytes) {
        (void)file_name;
        (void)bytes;
        return false;
    }

    // Filme und Kampagne (seit Vorbereitung Welle 7,
    // additiv) Ausgabe der Filme für den Filmbildschirm 0x32 (ui/movie_screen.h; Engine-Seite app/movie_output, Paket
    // w7-film). nullptr: kein Filmspieler, Filme werden übersprungen.
    virtual MovieOutput* movie_output() { return nullptr; }
    // Ergebnis des zuletzt beendeten Einsatzes (mission/mission_result.h) für die Nachbesprechung (Modus 1, Seite 2;
    // Engine-Seite w7-ablauf, Auswertung w7-kampagne). nullptr, wenn in diesem Lauf noch kein Einsatz endete.
    virtual const mission::MissionResult* last_mission_result() const { return nullptr; }
    // Saat für den Zufall neuer Züge (seit der Integration von Welle 9, additiv; Engine: --seed). Leer: Uhrzeit wie
    // das Original (srand(time(NULL)) in engine_init). Mit Saat sind Abnahmeläufe über eine neue Kampagne wiederholbar.
    virtual std::optional<uint32_t> random_seed() const { return std::nullopt; }

    // Options page (0x36). Without an implementation the page shows the defaults and stores nothing.
    virtual OptionsValues options_values() const { return {}; }
    virtual std::vector<ScreenSize> screen_sizes() const { return {}; }
    virtual void preview_volumes(const ingame::MenuVolumes& volumes) { (void)volumes; }  // heard, not stored
    virtual void store_options(const OptionsValues& values) { (void)values; }
    virtual void play_dialogue(int sound_id) { (void)sound_id; }  // sound_play_dialogue_4f4c30

    // Lua mods of the menus (mods/menu_scripts.h), one for the whole session. nullptr: no mods.
    virtual mods::MenuScripts* menu_scripts() { return nullptr; }
    // The research tree with the entries of the mods (game/research.h). nullptr: the upgrades of the original.
    virtual const game::Research* research() const { return nullptr; }
    // Rank and medal tables of mods (game/units/career.h). nullptr: none.
    virtual const game::units::CareerRules* career_rules() const { return nullptr; }
    // Equipment of the mods (tables/equipment.ini). nullptr: no mods.
    virtual const game::units::EquipmentRules* equipment_rules() const { return nullptr; }
    // Platoon size and level limits of the mods (tables/limits.ini). nullptr: the original's.
    virtual const game::PlatoonRules* platoon_rules() const { return nullptr; }

    // Ergebnis
    // Ein Einsatz ist gewählt (Levelname aus levels(), z.B. "C1M1A"; training: aus der Trainingsauswahl). Danach endet
    // der Task mit game::kFrontEndStartMission. Laden und Einsatz folgen in späteren Wellen.
    virtual void mission_selected(std::string_view level_name, bool training) = 0;
};

// Trägt Klasse 0x22 (game::kFrontEndClass) beim Kern ein (Teil von tables_register_all_403110). host muss länger
// leben als der Kern.
void register_front_end_class(TaskKernel& kernel, FrontEndHost& host);

}  // namespace restta::ui::frontend
