// Zeichenebenen der Engine je Bild (app/engine.h, Kopf: "Je Bild"): Reihenfolge der Ebenen, Oberfläche, Ladebildschirm,
// Blende, Mauszeiger, internes Menü, Einblendung des Schaufensters, Bildschirmfotos.
#include "app/engine.h"

#include "app/screenshot.h"
#include "core/log.h"
#include "game/fade.h"
#include "render/canvas_clip.h"
#include "render/scene_state.h"
#include "ui/cursor_table.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace restta::app {

void Engine::link_draw_layers() {
    // Zeichenebenen in dieser Reihenfolge (architektur.md 3; renderer.md 3.2; app/mission_host.h DrawLayers).
    DrawLayers layers;
    layers.begin_frame = [this](const DrawTime&) {
        if (renderer_.ready()) renderer_.begin_frame();
    };
    layers.world = [this](const DrawTime& t) {
        // Welt des Einsatzes (Kartenobjekte, Terrain über render::SceneSink, später Modelle); die Szene schickt ihre
        // Durchgänge selbst ab (flush, flush_alpha), bevor die Oberfläche kommt.
        if (recorder_ && active_scene_) active_scene_->follow().video_seconds = recorder_->seconds();
        if (renderer_.ready()) mission_host_.draw_world(t);
    };
    layers.surface = [this](const DrawTime& t) { draw_surface_layer(t); };
    layers.loading = [this](const DrawTime& t) { draw_loading_screen(t); };
    layers.fade = [this](const DrawTime&) { draw_fade(); };
    layers.cursor = [this](const DrawTime&) {
        draw_cursor();
        draw_internal_menu();
        draw_showcase_overlay();
    };
    layers.end_frame = [this](const DrawTime&) {
        if (renderer_.ready()) renderer_.end_frame();
    };
    layers.shot = [this](const DrawTime& t) { frame_outputs(t); };
    layers.scripted = [this](const DrawTime& t) { frame_script(t); };
    add_draw_layers([this](DrawFn fn) { return loop_.add_draw(std::move(fn)); }, layers);
}

void Engine::draw_surface_layer(const DrawTime& t) {
    // Oberfläche und HUD; danach wie am Ende eines Ansichtsknotens (view_draw 0x5363c0) alles abschicken, damit
    // die Blende darüber liegt (der HUD-Durchgang sortiert nach Textur, nicht nach Einreichung).
    if (!renderer_.ready()) return;
    if (front_end_.draw_surface()) {
        // HUD des Einsatzes auf demselben Canvas (Integration Welle 6, app/mission_systems.h).
        if (active_scene_ && active_scene_->extension() && fonts_.loaded())
            active_scene_->extension()->draw_surface(canvas_, fonts_);
        renderer_.flush(false);
        renderer_.flush_alpha();
        renderer_.flush_hud();
        draw_mod_previews(t);
    }
}

// The soldiers Lua mods placed, over the canvas: those of the menus, or those the mission queued for this frame.
void Engine::draw_mod_previews(const DrawTime& t) {
    std::span<const mods::ModDraw> draws = preview_draws_;
    SoldierPreview::Soldiers soldiers = std::move(preview_soldiers_);
    preview_draws_ = {};
    preview_soldiers_ = {};
    if (menu_scripts_ && !menu_scripts_->ui().draws().empty()) {
        draws = menu_scripts_->ui().draws();
        soldiers = [this](int slot) { return menu_scripts_->soldier(slot); };
    }
    if (std::none_of(draws.begin(), draws.end(),
                     [](const mods::ModDraw& d) { return d.kind == mods::ModDrawKind::Preview; }))
        return;
    if (!preview_) preview_ = std::make_unique<SoldierPreview>(files_, textures_);
    preview_->draw(renderer_, draws, soldiers, t);
}

ui::TextureId Engine::mod_image(std::string_view path) {
    const render::TextureId id = textures_.get_id(path);
    const gfx::TextureInfo* info = textures_.info(id);
    return info && info->file_found ? id : ui::kNoTexture;
}

// Nach end_frame: Bildschirmfotos (--shot, --shot-tick), Videoaufnahme und Mausfang der Anzeige.
void Engine::frame_outputs(const DrawTime& t) {
    if (wants_shot(command_line_, t.frame)) take_shot(t.frame);
    // --shot-tick (Vorbereitung Welle 9): Bild nach dem Tick, je Tick höchstens einmal (die Schleife zeichnet im
    // Speed-Modus nach diesem Tick über LoopConfig::draw_wanted).
    if (t.tick != last_shot_tick_ && wants_shot_tick(command_line_, t.tick)) {
        last_shot_tick_ = t.tick;
        take_shot_tick(t.tick);
    }
    // -showcase-record: das ganze Fenster samt Rändern, je Tick einmal.
    if (recorder_ && renderer_.ready() && recorder_->due(t.tick, record_tempo())) {
        int w = 0, h = 0;
        const std::vector<uint8_t> rgb = renderer_.read_window_rgb(w, h);
        audio::Mixer* mixer = sound_live_ ? &sound_.mixer() : nullptr;
        if (!recorder_->capture({t.tick, w, h, rgb, record_tempo()}, mixer)) loop_.request_quit();
    }
    // Anzeige je Bild (Mausfang, app/display_control.h): nur im laufenden Einsatz mit freier Eingabe.
    if (display_) {
        const bool playing = active_scene_ && active_scene_->started() && !loop_.world_paused() && !debug_;
        display_->frame(playing, renderer_.display().viewport());
    }
}

double Engine::record_tempo() const {
    const double tempo = command_line_.record_tempo;
    if (tempo <= 1.0 || !active_scene_) return 1.0;  // menus and their voice-overs stay as a player sees them
    return active_scene_->extension() && active_scene_->extension()->speaking() ? 1.0 : tempo;
}

void Engine::draw_performance() {
    if (!renderer_.ready()) return;
    re::perf::Display& perf = performance_.display();
    perf.frame();
    const render::Display& d = renderer_.display();
    if (const re::perf::Image* image = perf.image(d.window_width(), d.window_height())) renderer_.draw_overlay(*image);
}

void Engine::draw_internal_menu() {
    if (!menu_ || !menu_->is_open() || !renderer_.ready() || !fonts_.loaded()) return;
    const render::Display& d = renderer_.display();
    menu_->draw(canvas_, fonts_, d.logical_width(), d.logical_height());
    renderer_.flush_hud();
}

void Engine::draw_showcase_overlay() {
    if (!renderer_.ready() || !fonts_.loaded()) return;
    if (recorder_ && !video_step_.empty()) {
        const std::string place =
            active_scene_ ? "Mission " + std::string(active_scene_->level().name) : std::string("Menu");
        const std::vector<std::string> lines{place, video_step_};
        if (debug_) fonts_.set_observer({});
        const render::Display& d = renderer_.display();
        draw_showcase_lines(canvas_, fonts_, lines, {d.logical_width(), d.logical_height(), true});
        if (debug_) fonts_.set_observer([this](const ui::DrawnText& t) { debug_->record_text(t); });
        renderer_.flush_hud();
    }
    if (!showcase_) return;
    if (showcase_->quit_due(platform::now_seconds())) {
        log::info("Schaufenster: Ende nach 10 s");
        loop_.request_quit();
        return;
    }
    sync_cheats();
    showcase_->set_mission(active_scene_ ? std::string(active_scene_->level().name) : std::string());
    const std::vector<std::string> lines = showcase_->overlay(helps_.count());
    // Die Einblendung gehört nicht zu den Texten des Spiels: der Befehl texts und waitfor text sollen sie nie sehen.
    if (debug_) fonts_.set_observer({});
    const render::Display& d = renderer_.display();
    draw_showcase_lines(canvas_, fonts_, lines, {d.logical_width(), d.logical_height()});
    if (debug_) fonts_.set_observer([this](const ui::DrawnText& t) { debug_->record_text(t); });
    renderer_.flush_hud();
}

void Engine::draw_loading_screen(const DrawTime& t) {
    // Ladebildschirm 0x3b (Zeichenrückruf ui_draw_progress_panel_52c760), solange der Übergang der Wurzel lebt: nach
    // der Oberfläche, vor der Blende der Wurzel, die ihn ein- und ausblendet. Läuft auch in MainLoop::loading_frame
    // (frame_step_402410), dort mit dem Fortschritt aus TransitionFlagA/B.
    if (!renderer_.ready()) return;
    const TaskId id = flow_ ? flow_->transition() : TaskId{};
    const game::TransitionState* s = flow_ ? game::transition_state(kernel_, id) : nullptr;
    const bool was = loading_.active();
    const bool now = loading_.update(s, id, fonts_.loaded() ? &fonts_ : nullptr);
    if (now != was) {
        log::info("Ladebildschirm %s (Bild %llu)", now ? "an" : "aus", static_cast<unsigned long long>(t.frame));
    }
    if (!now) return;
    const render::Display& d = renderer_.display();
    canvas_.begin_frame();
    loading_.draw(canvas_, d.logical_width(), d.logical_height());
    renderer_.flush(false);
    renderer_.flush_alpha();
    renderer_.flush_hud();
}

void Engine::draw_fade() {
    // Blende der Wurzel (debug_overlay_draw_403e30): nur in Modus 1 und 2, als letzte Ebene vor end_frame.
    if (!renderer_.ready() || !flow_) return;
    const game::FadeState* s = flow_->fade_state();
    if (!s || !game::fade_draws(*s)) return;
    if (fade_texture_ == render::kNoTexture) fade_texture_ = textures_.get_id(game::kFadeImagePath);
    const render::Display& d = renderer_.display();
    // Tiefe der Wurzelansicht: debug_overlay_draw_403e30 ruft msg_35fff_404040 (Tabelle 0x560990, Eintrag 1, Schlüssel
    // 1000) und zeichnet über quad_submit_53a900 in deren Tiefe, also vor HUD (310, 320) und Bildschirmen (300). Ein
    // festes z = 1.0 lag in der Einsatzansicht auf der Nahebene (Tiefe 0.2) hinter dem HUD und blendete es nicht mit.
    constexpr int kRootLayer = 1000;
    const float z = render::depth_to_screen_z(render::derive_terms(renderer_.view()), render::layer_depth(kRootLayer));
    const auto quad = fade_overlay_quad(game::fade_overlay_alpha(*s), d.logical_width(), d.logical_height(), z);
    renderer_.submit_screen_polygon(quad, fade_texture_);
    renderer_.flush_hud();  // vor dem Mauszeiger abschicken (der HUD-Durchgang bündelt nach Textur)
}

void Engine::draw_cursor() {
    // Eigene Ebene nach der Blende der Wurzel: Der Zeiger liegt auf Ebene 900 (Tabelle 0x560990, Eintrag 2) vor den
    // Bildschirmen (300) und ihrer Blende. Ob das Original den Zeiger auch über der Blende der Wurzel zeichnet, ist
    // offen (Bericht w4-zusammenbau); hier liegt er darüber, wo die Tiefe es zulässt.
    if (!renderer_.ready() || !own_cursor_ || mouse_captured_ || !front_end_.links().canvas) return;
    if (active_scene_ && active_scene_->follow().on) return;  // the clicks belong to the camera of the tick
    cursor_.draw(canvas_);
    cursor_.draw_tooltip(canvas_, fonts_);
    renderer_.flush_hud();
}

void Engine::take_shot_tick(uint64_t tick) {
    if (!renderer_.ready()) return;
    const render::Display& d = renderer_.display();
    const int w = d.logical_width(), h = d.logical_height();
    const std::vector<uint8_t> rgb = renderer_.read_logical_rgb();
    const std::string path = platform::exe_dir() + "restta_shot_t" + std::to_string(tick) + ".png";
    if (!write_png_file(path, w, h, rgb)) {
        log::error("Bildschirmfoto Tick %llu: nicht geschrieben", static_cast<unsigned long long>(tick));
        return;
    }
    log::info("Bildschirmfoto Tick %llu: %s (%dx%d)", static_cast<unsigned long long>(tick), path.c_str(), w, h);
    const std::string line = mission_stats_line(loop_.frames());
    if (!line.empty()) log::info("%s", line.c_str());
}

void Engine::take_shot(uint64_t frame) {
    if (!renderer_.ready()) return;
    const double t0 = platform::now_seconds();
    const render::Display& d = renderer_.display();
    const int w = d.logical_width(), h = d.logical_height();
    // Fläche am Stück (Renderer::read_logical_rgb, seit Vorbereitung Welle 5); gleiche Pixelwahl wie
    // read_logical_pixel, das capture_rgb Pixel für Pixel las (7 bis 10 s je Foto).
    const std::vector<uint8_t> rgb = renderer_.read_logical_rgb();
    const std::string path = write_shot(platform::exe_dir(), frame, RgbView{w, h, rgb});
    if (path.empty()) {
        log::error("Bildschirmfoto Bild %llu: nicht geschrieben", static_cast<unsigned long long>(frame));
        return;
    }
    log::info("Bildschirmfoto Bild %llu: %s (%dx%d, %.2f s)", static_cast<unsigned long long>(frame), path.c_str(), w,
              h, platform::now_seconds() - t0);
    // Im Einsatz: Zählungen des Bildes (architektur.md 14 Verbindungen 4).
    const std::string line = mission_stats_line(frame);
    if (!line.empty()) log::info("%s", line.c_str());
}

std::string Engine::mission_stats_line(uint64_t frame) const {
    const EngineMissionScene* s = active_scene_;
    if (!s || !s->started()) return {};
    const MissionSceneStats& st = s->stats();
    const render::FrameStats& rs = renderer_.stats();
    char buf[1024];
    std::snprintf(buf, sizeof buf,
                  "Einsatz %s, Bild %llu (Tick %llu): Terrain %u sichtbare Kacheln, %u gezeichnet, %u Aufrufe, %u "
                  "Dreiecke; Kartenobjekte %u gezeichnet, %u verworfen, %u Polygone, Himmel %s; Renderer im Bild %u "
                  "Polygone, %u ganz weggeschnitten; Kamera Ziel (%.1f, %.1f, %.1f) Abstand %.1f",
                  s->map_name().c_str(), static_cast<unsigned long long>(frame),
                  static_cast<unsigned long long>(st.frame_tick), st.visible_tiles, st.terrain.tiles, st.terrain.draws,
                  st.terrain.triangles, st.world.instances_drawn, st.world.instances_culled, st.world.polygons,
                  st.world.sky ? "ja" : "nein", rs.polygons, rs.culled, static_cast<double>(st.pose.target.x),
                  static_cast<double>(st.pose.target.y), static_cast<double>(st.pose.target.z),
                  static_cast<double>(st.pose.distance));
    return buf;
}

render::TextureResolver Engine::texture_resolver() {
    return [this](render::TextureId id) -> render::GlTextureRef {
        if (!textures_.ensure_loaded(id)) return {};
        return render::GlTextureRef{render::GlTextureBackend::gl_name(textures_.backend_handle(id)),
                                    textures_.has_mipmaps(id)};
    };
}

}  // namespace restta::app
