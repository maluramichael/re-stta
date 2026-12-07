// game::FlowHost der Engine, Anbindung der Wurzel an den Startablauf, Viereck der Blende (app/flow_host.h).
#include "app/flow_host.h"

#include "core/log.h"
#include "game_data/platoon_file.h"

#include <memory>

namespace restta::app {

bool EngineFlowHost::exchange_campaign_fresh_start(bool value) {
    const bool old = fresh_start_;
    fresh_start_ = value;
    return old;
}

bool EngineFlowHost::set_display_front_end() {
    if (!links_.display) return false;
    // game_init 0x401e70: Renderertabelle +0x1c mit 640 x 480 und Flags 0x83.
    if (!links_.display->set_logical_size(render::kFrontEndWidth, render::kFrontEndHeight)) return false;
    log::info("Anzeige: Front End %dx%d", render::kFrontEndWidth, render::kFrontEndHeight);
    return true;
}

bool EngineFlowHost::set_display_game() {
    if (!links_.display) return false;
    // change_resolution_640x480_402e80: Benutzermodus mit Flags 0x40. Die Größe kommt hier aus restta.ini statt aus
    // der Registry des Treibers (Entscheidung 13.4).
    if (!links_.display->set_logical_size(links_.game_width, links_.game_height)) return false;
    log::info("Anzeige: Spiel %dx%d (Einstellungen)", links_.game_width, links_.game_height);
    return true;
}

void EngineFlowHost::center_window() {
    if (links_.center_window) {
        links_.center_window();
        return;
    }
    // main_window_center: platform::Window kann das Fenster noch nicht verschieben (Wunsch im Bericht von
    // w4-zusammenbau). Das System legt das Fenster selbst ab.
    if (!center_warned_) log::debug("Fenster zentrieren: ohne Plattformfunktion, übergangen");
    center_warned_ = true;
}

void EngineFlowHost::init_sound() {
    if (links_.init_sound) links_.init_sound();
}
void EngineFlowHost::bind_sound_to_window() {
    if (links_.bind_sound_to_window) links_.bind_sound_to_window();
}
void EngineFlowHost::close_sound_streams() {
    if (links_.close_sound_streams) links_.close_sound_streams();
}
void EngineFlowHost::play_stream_after_load() {
    if (links_.play_stream_after_load) links_.play_stream_after_load();
}
void EngineFlowHost::set_sfx_volume(float volume) {
    if (links_.set_sfx_volume) links_.set_sfx_volume(volume);
}
void EngineFlowHost::close_sound() {
    if (links_.close_sound) links_.close_sound();
}
void EngineFlowHost::load_fonts() {
    if (links_.load_fonts) links_.load_fonts();
}
void EngineFlowHost::reload_fade_image() {
    if (links_.reload_fade_image) links_.reload_fade_image();
}

void EngineFlowHost::log_line(std::string_view line) {
    log::info("%.*s", static_cast<int>(line.size()), line.data());
}

void EngineFlowHost::checkpoint(std::string_view name) {
    if (links_.profiler) {
        links_.profiler->checkpoint("%.*s", static_cast<int>(name.size()), name.data());
    } else {
        log::info("[BTPROFILE]: [%.*s]", static_cast<int>(name.size()), name.data());
    }
}

std::string EngineFlowHost::locale_text(int line) {
    if (!links_.locale) return {};
    return std::string(links_.locale->line(line));
}

bool EngineFlowHost::campaign_fresh_start() {
    return fresh_start_;
}

int EngineFlowHost::campaign_level_index() {
    if (!links_.files) return -1;
    auto plt = game_data::load_platoon(*links_.files, game_data::kSlotInPlay);
    if (!plt) {
        log::warn("Kampagne: Spielstand nicht lesbar: %s", plt.error().c_str());
        return -1;
    }
    const std::string& name = plt->current_level;
    if (name.empty() || !links_.level_index) return -1;
    return links_.level_index(name);
}

void EngineFlowHost::request_quit() {
    if (links_.request_quit) links_.request_quit();
}
void EngineFlowHost::set_world_paused(bool paused) {
    if (links_.set_world_paused) links_.set_world_paused(paused);
}
void EngineFlowHost::settle_clock() {
    if (links_.settle_clock) links_.settle_clock();
}
void EngineFlowHost::root_tick() {
    if (links_.root_tick) links_.root_tick();
}

void connect_root(Startup& startup, TaskKernel& kernel, std::function<game::Flow*()> flow,
                  const std::vector<ClassRegistrar>& registrars, std::function<void()> after_stop) {
    // Gemeinsamer Zustand der beiden Einhänger: die Ablaufsteuerung, die RootStart angelegt hat.
    auto started = std::make_shared<game::Flow*>(nullptr);
    startup.set(StartStep::RootStart, [&kernel, flow = std::move(flow), &registrars, started] {
        game::Flow* f = flow ? flow() : nullptr;
        if (!f) {
            log::error("Ablaufsteuerung fehlt");
            return false;
        }
        *started = f;
        // tables_register_all_403110: Wurzel, Blende, Übergang, dann die Klassen der übrigen Module.
        f->register_classes();
        for (const ClassRegistrar& r : registrars)
            if (r) r(kernel);
        return static_cast<bool>(f->start());
    });
    startup.set(StopStep::Root, [started, after_stop = std::move(after_stop)] {
        if (*started) (*started)->shutdown();
        if (after_stop) after_stop();
    });
}

std::array<render::PolyVertex, 4> fade_overlay_quad(uint8_t alpha, int w, int h, float z) {
    const render::Argb colour = (static_cast<render::Argb>(alpha) << 24) | 0x00ffffffu;
    const float x1 = static_cast<float>(w), y1 = static_cast<float>(h);
    const auto at = [&](float x, float y, float u, float v) {
        render::PolyVertex p;
        p.pos = vec3{x, y, z};
        p.colour = colour;
        p.u = u;
        p.v = v;
        return p;
    };
    return {at(0, 0, 0, 0), at(x1, 0, 1, 0), at(x1, y1, 1, 1), at(0, y1, 0, 1)};
}

}  // namespace restta::app
