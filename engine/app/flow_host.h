// game::FlowHost der Engine (Paket w4-zusammenbau): verbindet die Ablaufsteuerung (game/flow.h, Wurzel 0x4025f0) mit
// Profiler, Anzeige, Locale, Spielstand und Hauptschleife, dazu die Anbindung der Wurzel an den Startablauf
// (connect_root, Startup mit root_from_flow) und das Viereck der Blende.
//
// Ohne Fenster, ohne OpenGL und ohne MainLoop testbar (tests/app/test_engine_flow.cpp): Die Anzeige kommt als
// render::Display (der logische Teil des Renderers, display.cpp), Schleife, Fenster und Ton als std::function-
// Einhänger. app::Engine setzt sie auf MainLoop, platform::Window und das Ton-Gerät; die Integration hängt den Ton
// (audio::SoundSystem), die Schriften und die Leveltabelle (mission::level_index auf mission::level_table()) dazu.
// Ohne Einhänger hat ein Aufruf keine Wirkung (Rückgaben: siehe die einzelnen Funktionen).
#pragma once

#include "app/startup.h"
#include "core/files.h"
#include "core/profile.h"
#include "core/tasks.h"
#include "game/flow.h"
#include "game_data/locale.h"
#include "render/display.h"
#include "render/types.h"

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace restta::app {

// Was EngineFlowHost von außen bekommt. Zeiger dürfen nullptr sein, Funktionen leer.
struct FlowLinks {
    Profiler* profiler = nullptr;                    // Marken (profile_checkpoint 0x534c10); ohne: nur Logzeile
    render::Display* display = nullptr;              // Anzeige; ohne: set_display_* liefern false
    const game_data::LocaleTable* locale = nullptr;  // locale_text; ohne: leer
    const files::FileSystem* files = nullptr;        // Spielstand platoons/inplay.plt für campaign_level_index
    // Benutzerauflösung (Einstellungen [Display] Width, Height) für set_display_game.
    int game_width = render::kFrontEndWidth;
    int game_height = render::kFrontEndHeight;

    // Hauptschleife (Engine: MainLoop).
    std::function<void()> request_quit;
    std::function<void(bool)> set_world_paused;
    std::function<void()> settle_clock;
    // Fenster mittig auf den Bildschirm (main_window_center). Die Plattform kann das noch nicht (Wunsch im Bericht).
    std::function<void()> center_window;

    // Ton (Engine: Ton-Gerät; Integration: audio::SoundSystem).
    std::function<void()> init_sound;
    std::function<void()> bind_sound_to_window;
    std::function<void()> close_sound_streams;
    std::function<void()> play_stream_after_load;
    std::function<void(float)> set_sfx_volume;
    std::function<void()> close_sound;

    // Grafik (Integration: FontSet laden; Engine: Bild der Blende neu anmelden).
    std::function<void()> load_fonts;
    std::function<void()> reload_fade_image;

    // Index eines Levelnamens in der Leveltabelle 0x596478 wie index_by_name_59647c_4f0380 (Integration:
    // mission::level_index(mission::level_table(), name)); ohne: campaign_level_index liefert -1.
    std::function<int(std::string_view level_name)> level_index;
    // Art 8 der Wurzel je Tick (Uhrzeit nach 0x5b1a21, Nutzer offen); ohne: nichts.
    std::function<void()> root_tick;
};

class EngineFlowHost final : public game::FlowHost {
public:
    EngineFlowHost() = default;

    FlowLinks& links() { return links_; }
    const FlowLinks& links() const { return links_; }

    // Zustand 0x5bb1a4 der Wurzel (global_5bb1a4_exchange 0x52b900: setzt und gibt den alten Wert): 1 = der Zug ist
    // ein Trainingszug. Setzer im Original (Befund w7-ablauf am Nachbau): Trainingsauswahl 0x31 (0x52abf0 Art 5 Fall 5,
    // Knöpfe 0x93 bis 0x96) setzt 1, das Hauptmenü 0x23 (Create 0x529c00) setzt 0. In der Engine setzt ihn seit
    // Welle 7 jede Wahl eines Einsatzes (connect_training_flag in app/front_end_host.h, Entscheidung 13.18); vorher
    // setzte ihn niemand, darum zeigte die Nachbesprechung nach dem Training den Kampagnenzug (12/12).
    bool exchange_campaign_fresh_start(bool value);

    // game::FlowHost
    // Front End: logische Fläche 640x480 (game_init 0x401e70, SPPD_Modify mit Flags 0x83).
    bool set_display_front_end() override;
    // Spiel: Benutzerauflösung aus den Einstellungen (change_resolution_640x480_402e80, Flags 0x40). Die Logzeile
    // "Changing to user defined resolution ..." schreibt die Wurzel selbst.
    bool set_display_game() override;
    void center_window() override;

    void init_sound() override;
    void bind_sound_to_window() override;
    void close_sound_streams() override;
    void play_stream_after_load() override;
    void set_sfx_volume(float volume) override;
    void close_sound() override;

    void load_fonts() override;
    void reload_fade_image() override;

    void log_line(std::string_view line) override;
    void checkpoint(std::string_view name) override;
    std::string locale_text(int line) override;

    bool campaign_fresh_start() override;
    // Levelname aus platoons/inplay.plt (game_data::load_platoon mit kSlotInPlay, Feld CurrentLevel +0xd8 aus
    // 0x4af440(0x5bb1a8)), dann links().level_index. -1 ohne Spielstand, ohne Namen oder ohne Einhänger.
    int campaign_level_index() override;
    bool take_teleported() override {
        const bool was = teleported_;
        teleported_ = false;
        return was;
    }
    void set_teleported() { teleported_ = true; }

    void request_quit() override;
    void set_world_paused(bool paused) override;
    void settle_clock() override;
    void root_tick() override;

private:
    FlowLinks links_;
    bool fresh_start_ = false;
    bool center_warned_ = false;
    bool teleported_ = false;  // the running or next mission comes from the teleporter for testers
};

// Klasse beim Task-Kern eintragen (Teil von tables_register_all_403110). Die Integration trägt so das Front End
// (ui::frontend::register_front_end_class), den Eingabe-Task und später den Einsatz ein.
using ClassRegistrar = std::function<void(TaskKernel&)>;

// Wurzel im Startablauf (Startup mit StartupOptions::root_from_flow): Der Einhänger von StartStep::RootStart holt die
// Ablaufsteuerung über flow() (die Engine legt sie erst dann an, wenn die Einstellungen gelesen sind), trägt Wurzel,
// Blende und Übergang ein (game::Flow::register_classes), danach die registrars in ihrer Reihenfolge, und legt die
// Wurzel an (game::Flow::start, Nachricht 1 an 0x4025f0); die Wurzel schreibt die ROOT-Marken und die Video-Zeilen
// selbst, genau einmal. Ohne Wurzel scheitert der Start (Original: "Reinstall Required", reinstall_message 0x401e30).
// StopStep::Root beendet die Wurzel (global_5b1b24_release 0x402d10), danach after_stop. Die übrigen Wurzelschritte
// (Fonts bis RootDone) bekommen keinen Einhänger: Ton, Uhr und Marken laufen über den FlowHost aus der Wurzel.
// registrars muss länger leben als startup; spätere Einträge zählen bis zum Start.
struct RootLinks {
    std::function<game::Flow*()> flow;
    const std::vector<ClassRegistrar>& registrars;
    std::function<void()> after_stop;  // leer: nichts
};
void connect_root(Startup& startup, TaskKernel& kernel, RootLinks links);

// Viereck der Blende der Wurzel (debug_overlay_draw_403e30, start-schleife.md 3.8): fadeblank.ppm vollflächig über
// die logische Fläche w x h, Farbe (alpha << 24) | 0xffffff, UV 0..1, Tiefe z (Bildschirm-Polygon wie
// SPPD_RenderFVFPolygonPhysical; die Blende liegt auf Ebene 10.0 ganz vorn).
std::array<render::PolyVertex, 4> fade_overlay_quad(uint8_t alpha, int w, int h, float z = 1.0f);

}  // namespace restta::app
