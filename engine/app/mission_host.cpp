// mission::MissionHost der Engine, Zeichenebenen, Ladebildschirm des Übergangs (app/mission_host.h).
#include "app/mission_host.h"

#include "core/log.h"
#include "ui/screen_manager.h"

#include <algorithm>
#include <string>

namespace restta::app {

// ---------------------------------------------------------------- EngineMissionHost

EngineMissionHost::EngineMissionHost(const EngineFrontEndHost& front_end) : front_end_(front_end) {}

// Kein Umschalten des Empfängers beim Abbau: die Engine baut ihre Mitglieder ab, der Empfänger gehört ihr.
EngineMissionHost::~EngineMissionHost() = default;

const mission::LevelEntry* EngineMissionHost::selected_level() const {
    const auto& sel = front_end_.selection();
    if (!sel) return nullptr;
    const std::span<const mission::LevelEntry> table =
        links_.levels ? links_.levels() : std::span<const mission::LevelEntry>();
    const mission::LevelEntry* e = mission::level_by_name(table, sel->level);
    if (!e) log::warn("Einsatz: Level %s nicht in der Leveltabelle", sel->level.c_str());
    return e;
}

bool EngineMissionHost::training() const {
    const auto& sel = front_end_.selection();
    return sel && sel->training;
}

std::unique_ptr<mission::MissionScene> EngineMissionHost::make_scene(const mission::LevelEntry& level) {
    std::unique_ptr<mission::MissionScene> s = links_.make_scene ? links_.make_scene(level) : nullptr;
    if (!s) {
        log::error("Einsatz %.*s: keine Szene (%s)", static_cast<int>(level.name.size()), level.name.data(),
                   links_.make_scene ? "Szene nicht angelegt" : "Szene nicht eingesteckt, Integration Welle 5");
    }
    return s;
}

bool EngineMissionHost::loading_frame() { return links_.loading_frame ? links_.loading_frame() : true; }

void EngineMissionHost::settle_clock() {
    if (links_.settle_clock) links_.settle_clock();
}

void EngineMissionHost::set_world_paused(bool paused) {
    if (links_.set_world_paused) links_.set_world_paused(paused);
}

uint32_t EngineMissionHost::add_input(InputFn fn) {
    Entry e;
    e.handle = next_handle_++;
    e.kind = Kind::Input;
    e.input = std::move(fn);
    entries_.push_back(std::move(e));
    if (!input_active_) {
        // Eingabe-Phase auf den Einsatz (architektur.md 3: Front End und Einsatz laufen nie gleichzeitig).
        input_active_ = true;
        if (links_.set_input_receiver)
            links_.set_input_receiver([this](const input::InputFrame& in, const FrameTime& t) { deliver_input(in, t); });
    }
    return entries_.back().handle;
}

uint32_t EngineMissionHost::add_world_phase(int phase, TickFn fn) {
    if (phase < 0 || phase > 4) {
        log::error("Einsatz: Welt-Phase %d ungültig (0 bis 4)", phase);
        return 0;
    }
    Entry e;
    e.handle = next_handle_++;
    e.kind = Kind::Phase;
    if (links_.add_phase)
        e.loop_handle = links_.add_phase(static_cast<Phase>(static_cast<int>(Phase::WorldA) + phase), std::move(fn));
    entries_.push_back(std::move(e));
    return entries_.back().handle;
}

uint32_t EngineMissionHost::add_draw(DrawFn fn) {
    Entry e;
    e.handle = next_handle_++;
    e.kind = Kind::Draw;
    e.draw = std::move(fn);
    entries_.push_back(std::move(e));
    return entries_.back().handle;
}

void EngineMissionHost::remove(uint32_t handle) {
    for (Entry& e : entries_) {
        if (e.handle != handle || !e.alive) continue;
        e.alive = false;
        if (e.kind == Kind::Phase && e.loop_handle != 0 && links_.remove_phase) links_.remove_phase(e.loop_handle);
        break;
    }
    if (input_active_ && count(Kind::Input) == 0) {
        // Letzter Eingabe-Griff weg: zurück auf das Front End.
        input_active_ = false;
        if (links_.set_input_receiver) links_.set_input_receiver({});
    }
    compact();
}

TaskId EngineMissionHost::transition() const { return links_.transition ? links_.transition() : TaskId{}; }

void EngineMissionHost::log_line(std::string_view line) {
    if (links_.log) links_.log(line);
    else log::info("%.*s", static_cast<int>(line.size()), line.data());
}

void EngineMissionHost::checkpoint(std::string_view name) {
    if (links_.checkpoint) links_.checkpoint(name);
    else log::info("[BTPROFILE]: [%.*s]", static_cast<int>(name.size()), name.data());
}

void EngineMissionHost::draw_world(const DrawTime& t) {
    ++depth_;
    // Index statt Iterator und je Eintrag eine Kopie: Zeichner dürfen sich abmelden oder neue anmelden.
    const size_t n = entries_.size();
    for (size_t i = 0; i < n && i < entries_.size(); ++i) {
        if (entries_[i].kind != Kind::Draw || !entries_[i].alive || !entries_[i].draw) continue;
        const DrawFn fn = entries_[i].draw;
        fn(t);
    }
    --depth_;
    compact();
}

void EngineMissionHost::deliver_input(const input::InputFrame& in, const FrameTime& t) {
    ++depth_;
    const size_t n = entries_.size();
    for (size_t i = 0; i < n && i < entries_.size(); ++i) {
        if (entries_[i].kind != Kind::Input || !entries_[i].alive || !entries_[i].input) continue;
        const InputFn fn = entries_[i].input;
        fn(in, t);
    }
    --depth_;
    compact();
}

size_t EngineMissionHost::count(Kind kind) const {
    return static_cast<size_t>(
        std::count_if(entries_.begin(), entries_.end(), [kind](const Entry& e) { return e.alive && e.kind == kind; }));
}

size_t EngineMissionHost::input_count() const { return count(Kind::Input); }
size_t EngineMissionHost::draw_count() const { return count(Kind::Draw); }
size_t EngineMissionHost::phase_count() const { return count(Kind::Phase); }

void EngineMissionHost::compact() {
    if (depth_ > 0) return;
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [](const Entry& e) { return !e.alive; }),
                   entries_.end());
}

// ---------------------------------------------------------------- Zeichenebenen

std::vector<uint32_t> add_draw_layers(const std::function<uint32_t(DrawFn)>& add, const DrawLayers& layers) {
    std::vector<uint32_t> handles;
    if (!add) return handles;
    for (const DrawFn* fn : {&layers.begin_frame, &layers.world, &layers.surface, &layers.loading, &layers.fade,
                             &layers.cursor, &layers.end_frame, &layers.shot, &layers.scripted}) {
        if (*fn) handles.push_back(add(*fn));
    }
    return handles;
}

// ---------------------------------------------------------------- LoadingLayer

LoadingLayer::LoadingLayer(const files::FileSystem& fs, ui::TextureLookup textures)
    : fs_(fs), textures_(std::move(textures)) {}

LoadingLayer::~LoadingLayer() { clear(); }

void LoadingLayer::clear() {
    screen_ = nullptr;
    if (manager_) manager_->clear();
    manager_.reset();
    transition_ = {};
}

bool LoadingLayer::update(const game::TransitionState* state, TaskId transition, const ui::TextRenderer* text) {
    if (!state) {
        if (manager_) clear();
        return false;
    }
    if (!screen_ || !(transition == transition_)) {
        // Neuer Übergang (0x52c400 Nachricht 1 legt die Rahmen jedes Mal neu an, names_lists_create_403610).
        clear();
        manager_ = std::make_unique<ui::ScreenManager>(fs_, textures_);
        ui::Screen& s = manager_->set_root(std::make_unique<ui::LoadingScreen>(text));
        screen_ = static_cast<ui::LoadingScreen*>(&s);
        transition_ = transition;
    }
    screen_->apply(*state);
    return true;
}

void LoadingLayer::draw(ui::Canvas& canvas, int logical_width, int logical_height) const {
    if (!screen_) return;
    // Fläche des Bildschirms 640x480 (ui::LoadingScreen), auf die Anzeige gestreckt. Belegt für den Hintergrund
    // (list58_call_53ad60_scaled_53b090) und den Balken (quad_submit_scaled_53abe0); für den Text
    // (string_draw_minus_scaled_width_shadow_5387f0) vermutet.
    const float sx = static_cast<float>(logical_width) / 640.0f;
    const float sy = static_cast<float>(logical_height) / 480.0f;
    if (sx == 1.0f && sy == 1.0f) {
        screen_->draw(canvas);
        return;
    }
    ScaledCanvas scaled(canvas, sx, sy);
    screen_->draw(scaled);
}

// ---------------------------------------------------------------- ScaledCanvas

void ScaledCanvas::quad(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour) {
    target_.quad(texture, scaled(dst), uv, colour);
}

void ScaledCanvas::quad_rotated(ui::TextureId texture, const ui::RectF& dst, const ui::RectF& uv, ui::Argb colour,
                                float angle, float pivot_x, float pivot_y) {
    target_.quad_rotated(texture, scaled(dst), uv, colour, angle, pivot_x * sx_, pivot_y * sy_);
}

void ScaledCanvas::push_clip(const ui::RectF& r) { target_.push_clip(scaled(r)); }
void ScaledCanvas::pop_clip() { target_.pop_clip(); }
void ScaledCanvas::set_layer(int sort_key) { target_.set_layer(sort_key); }

}  // namespace restta::app
