// mission::MissionHost der Engine, Zeichenebenen, Ladebildschirm des Übergangs (app/mission_host.h).
#include "app/mission_host.h"

#include "core/log.h"
#include "game/fade.h"
#include "ui/screen_manager.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <utility>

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
    end_fade_ = false;  // neuer Einsatz: keine Schlussblende des vorigen mehr melden
    std::unique_ptr<mission::MissionScene> s = links_.make_scene ? links_.make_scene(level) : nullptr;
    if (!s) {
        log::error("Einsatz %.*s: keine Szene (%s)", static_cast<int>(level.name.size()), level.name.data(),
                   links_.make_scene ? "Szene nicht angelegt" : "Szene nicht eingesteckt, Integration Welle 5");
    }
    return s;
}

bool EngineMissionHost::loading_frame() {
    return links_.loading_frame ? links_.loading_frame() : true;
}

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
        // Eingabe-Phase auf den Einsatz (architektur.md 3: Front End und Einsatz laufen nie gleichzeitig), über den
        // Eingabe-Task, wenn es ihn gibt (route_input).
        input_active_ = true;
        if (input::InputTask* t = task()) hook_task(*t);
        if (links_.set_input_receiver)
            links_.set_input_receiver([this](const input::InputFrame& in, const FrameTime& t) { route_input(in, t); });
    }
    return entries_.back().handle;
}

void EngineMissionHost::hook_task(input::InputTask& t) {
    // send_15_479fc0: Empfänger des Tasks ist der Einsatz (im Original st_UserInput, 0x5b7ed0). Der Task kennt keine
    // FrameTime; route_input merkt sie sich vor InputTask::deliver.
    t.set_receiver([this](const input::InputFrame& in) { deliver_input(in, tick_time_); });
    hooked_task_ = &t;
}

void EngineMissionHost::route_input(const input::InputFrame& in, const FrameTime& t) {
    input::InputTask* it = task();
    if (!it || !links_.sampler) {
        deliver_input(in, t);
        return;
    }
    if (it != hooked_task_ || !it->has_receiver()) hook_task(*it);
    tick_time_ = t;
    int w = 0, h = 0;
    if (links_.display_size) links_.display_size(w, h);
    it->deliver(in, *links_.sampler, w, h);
}

bool EngineMissionHost::set_input_enabled(bool on) {
    input::InputTask* it = task();
    if (!it) return true;
    const bool was = it->set_enabled(on);
    if (on) {
        // camera_control_end_4f1bc0 -> set_input_locked_52cfe0(1): frei, Cursorbereich folgt der Anzeige, Empfänger.
        it->set_area_follows_display(true);
        if (input_active_) hook_task(*it);
    }
    return was;
}

bool EngineMissionHost::input_enabled() const {
    const input::InputTask* it = task();
    return it ? it->enabled() : true;
}

uint32_t EngineMissionHost::add_tick(TickFn fn) {
    Entry e;
    e.handle = next_handle_++;
    e.kind = Kind::Tick;
    // Phase::Input läuft in jedem Tick (die Welt-Phasen nur ohne Pause, app/loop.h); nach dem Empfänger der Eingabe,
    // weil die Engine ihren Einhänger zuerst anmeldet (wie timers_update nach input_poll in game_frame 0x402240).
    if (links_.add_phase) e.loop_handle = links_.add_phase(Phase::Input, std::move(fn));
    entries_.push_back(std::move(e));
    return entries_.back().handle;
}

void EngineMissionHost::set_loading_text(int locale_line) {
    loading_text_line_ = locale_line;
    const TaskId tr = transition();
    if (!links_.kernel || !tr) return;
    const std::string text = links_.locale_text ? links_.locale_text(locale_line) : std::string();
    // send_1115_to_5b191c_52c990(text, -1): Farbe -1 wie bei allen zehn Aufrufen in fn_4edb00 (bei 0x41a über esi,
    // vorher mit "or esi, 0xffffffff" gesetzt).
    game::transition_set_text1(*links_.kernel, tr, text, -1);
}

bool EngineMissionHost::begin_end_fade(float seconds) {
    const TaskId f = links_.fade ? links_.fade() : TaskId{};
    if (!links_.kernel || !f || !links_.kernel->get(f)) return false;
    // input_dispatch_1014_5b7e88_4f2140(code): 0x1014 an die Blende, Ziel 0.0 (schwarz) in 0x5b7f10 Sekunden. Die
    // Rückmeldung FadeDone an den Einsatz (x = 1, y = code) ersetzt end_fade_done.
    game::fade_start(*links_.kernel, f, TaskId{}, 1, 0, 0.0f, seconds);
    end_fade_ = true;
    return true;
}

bool EngineMissionHost::end_fade_done() const {
    if (!end_fade_) return true;
    const TaskId f = links_.fade ? links_.fade() : TaskId{};
    const game::FadeState* s = links_.kernel ? game::fade_state(*links_.kernel, f) : nullptr;
    // Ohne Blende (abgebaut) nicht warten; sonst fertig, wenn sie angehalten hat (fade_step Reached, Modus 0).
    return !s || s->request.mode != 1;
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
        if ((e.kind == Kind::Phase || e.kind == Kind::Tick) && e.loop_handle != 0 && links_.remove_phase)
            links_.remove_phase(e.loop_handle);
        break;
    }
    if (input_active_ && count(Kind::Input) == 0) {
        // Letzter Eingabe-Griff weg: zurück auf das Front End.
        input_active_ = false;
        if (input::InputTask* t = task(); t && t == hooked_task_) {
            t->set_receiver({});
            // ABWEICHUNG: Eine Sperre, die der Einsatz hinterlässt (Ende mitten in einer Skriptfahrt), gilt nicht für
            // den nächsten; im Original gibt erst dessen Skript frei (set_flags_clear_unit_bits_4ed860, 0x4f1bc0).
            t->set_enabled(true);
        }
        hooked_task_ = nullptr;
        if (links_.set_input_receiver) links_.set_input_receiver({});
    }
    compact();
}

TaskId EngineMissionHost::transition() const {
    return links_.transition ? links_.transition() : TaskId{};
}

void EngineMissionHost::log_line(std::string_view line) {
    if (links_.log)
        links_.log(line);
    else
        log::info("%.*s", static_cast<int>(line.size()), line.data());
}

void EngineMissionHost::checkpoint(std::string_view name) {
    if (links_.checkpoint)
        links_.checkpoint(name);
    else
        log::info("[BTPROFILE]: [%.*s]", static_cast<int>(name.size()), name.data());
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

// ---------------------------------------------------------------- Ergebnis des Einsatzes (Welle 7)

void EngineMissionHost::store_result(mission::MissionResult result) {
    last_result_ = std::move(result);
    log_line(mission_result_line(*last_result_));
}

debug::Registry::Handle EngineMissionHost::register_debug(debug::Registry& registry) {
    return registry.add("result",
                        "result: Ergebnis des zuletzt beendeten Einsatzes (level, ausgang, grund, training, sekunden, "
                        "soldaten, tote, feinde_tot, je Soldat eine Zeile)",
                        [this](const debug::Args&, debug::Output& out) {
                            if (!last_result_) {
                                out.line("ergebnis: keins (in diesem Lauf endete noch kein Einsatz)");
                                return debug::Outcome::done();
                            }
                            for (const std::string& l : mission_result_lines(*last_result_)) out.line(l);
                            return debug::Outcome::done();
                        });
}

const char* mission_outcome_text(mission::MissionOutcome outcome) {
    switch (outcome) {
        case mission::MissionOutcome::Running:
            return "läuft";
        case mission::MissionOutcome::Won:
            return "gewonnen";
        case mission::MissionOutcome::Lost:
            return "verloren";
        case mission::MissionOutcome::Aborted:
            return "abgebrochen";
        case mission::MissionOutcome::Restart:
            return "Neustart";
        case mission::MissionOutcome::LieutenantDead:
            return "Leutnant tot";
    }
    return "?";
}

std::string mission_result_line(const mission::MissionResult& r) {
    char buf[256];
    std::snprintf(buf, sizeof buf, "Ergebnis des Einsatzes: %s %s, %zu Soldaten (%d tot), %d Feinde tot, %.1f s",
                  r.level.c_str(), mission_outcome_text(r.outcome), r.soldiers.size(), r.soldiers_killed,
                  r.enemies_killed, r.seconds);
    return buf;
}

std::vector<std::string> mission_result_lines(const mission::MissionResult& r) {
    std::vector<std::string> out;
    char buf[256];
    out.push_back("level: " + r.level);
    out.push_back(std::string("ausgang: ") + mission_outcome_text(r.outcome));
    out.push_back("grund: " + (r.outcome_reason.empty() ? std::string("-") : r.outcome_reason));
    out.push_back(std::string("training: ") + (r.training ? "ja" : "nein"));
    std::snprintf(buf, sizeof buf, "sekunden: %.1f", r.seconds);
    out.push_back(buf);
    out.push_back("soldaten: " + std::to_string(r.soldiers.size()));
    out.push_back("tote: " + std::to_string(r.soldiers_killed));
    out.push_back("feinde_tot: " + std::to_string(r.enemies_killed));
    for (const mission::SoldierResult& s : r.soldiers) {
        std::snprintf(buf, sizeof buf,
                      "soldat: platz %d einheit %u typ %d lebt %s leutnant %s gesundheit %.2f/%.2f abschüsse %d "
                      "schüsse %u",
                      static_cast<int>(s.platoon_slot), static_cast<unsigned>(s.unit), static_cast<int>(s.type),
                      s.alive ? "ja" : "nein", s.leader ? "ja" : "nein", static_cast<double>(s.health),
                      static_cast<double>(s.max_health), s.kills, static_cast<unsigned>(s.shots));
        out.push_back(buf);
    }
    return out;
}

size_t EngineMissionHost::count(Kind kind) const {
    return static_cast<size_t>(
        std::count_if(entries_.begin(), entries_.end(), [kind](const Entry& e) { return e.alive && e.kind == kind; }));
}

size_t EngineMissionHost::input_count() const {
    return count(Kind::Input);
}
size_t EngineMissionHost::draw_count() const {
    return count(Kind::Draw);
}
size_t EngineMissionHost::phase_count() const {
    return count(Kind::Phase);
}
size_t EngineMissionHost::tick_count() const {
    return count(Kind::Tick);
}

void EngineMissionHost::compact() {
    if (depth_ > 0) return;
    entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [](const Entry& e) { return !e.alive; }),
                   entries_.end());
}

// ---------------------------------------------------------------- Zug des Einsatzes

int mission_platoon_slot(bool training) {
    return training ? game_data::kSlotTraining : game_data::kSlotInPlay;
}

Result<MissionPlatoon> load_mission_platoon(const files::FileSystem& fs, bool training,
                                            const std::function<Result<game_data::PlatoonFile>()>& training_preset,
                                            Diagnostics* diag) {
    const int slot = mission_platoon_slot(training);
    auto plt = game_data::load_platoon(fs, slot, diag);
    if (plt) {
        MissionPlatoon m;
        m.file = plt.take();
        m.source = std::string(game_data::platoon_path(slot));
        return m;
    }
    if (!training || !training_preset) return Error{plt.error()};
    // Training ohne Spielstand (--mission vor dem ersten Training): Vorlage 0 wie der Knopf TR_1.
    auto made = training_preset();
    if (!made)
        return Error{std::string(game_data::platoon_path(slot)) + ": " + plt.error() + "; Vorlage 0: " + made.error()};
    MissionPlatoon m;
    m.file = made.take();
    m.from_preset = true;
    m.source = "Vorlage 0";
    return m;
}

Result<MissionPlatoon> mission_platoon_from_bytes(std::span<const uint8_t> bytes, const std::string& path,
                                                  Diagnostics* diag) {
    auto plt = game_data::parse_platoon(bytes, diag);
    if (!plt) return Error{path + ": " + plt.error()};
    MissionPlatoon m;
    m.file = plt.take();
    m.source = path + " (--platoon)";
    return m;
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

LoadingLayer::~LoadingLayer() {
    clear();
}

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

void ScaledCanvas::push_clip(const ui::RectF& r) {
    target_.push_clip(scaled(r));
}
void ScaledCanvas::pop_clip() {
    target_.pop_clip();
}
void ScaledCanvas::set_layer(int sort_key) {
    target_.set_layer(sort_key);
}

}  // namespace restta::app
