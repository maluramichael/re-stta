// Kern der Hauptschleife ohne Fenster (app/tick_runner.h).
#include "app/tick_runner.h"

#include <algorithm>

namespace restta::app {

TickRunner::TickRunner(TaskKernel& kernel, FrameTimers& frame_timers, MsTimers& ms_timers, FrameClock& game_clock)
    : kernel_(kernel), frame_timers_(frame_timers), ms_timers_(ms_timers), game_clock_(game_clock) {
    configure(LoopConfig{});
}

TickRunner::~TickRunner() = default;

void TickRunner::configure(const LoopConfig& config) {
    tick_hz_ = config.tick_hz > 0.0 ? config.tick_hz : 30.0;
    fixed_ = FixedClock(1.0 / tick_hz_, config.max_catch_up > 0 ? config.max_catch_up : 1);
    max_ticks_ = config.max_ticks;
    max_frames_ = config.max_frames;
}

void TickRunner::start(double now) {
    fixed_.reset(now);
    measure_ = FrameClock(now);
}

uint32_t TickRunner::add_phase(Phase phase, PhaseFn fn) {
    auto h = std::make_unique<Hook>();
    h->handle = next_handle_++;
    h->phase = std::move(fn);
    const uint32_t handle = h->handle;
    phase_list(phase).push_back(std::move(h));
    return handle;
}

uint32_t TickRunner::add_draw(DrawFn fn) {
    auto h = std::make_unique<Hook>();
    h->handle = next_handle_++;
    h->draw = std::move(fn);
    const uint32_t handle = h->handle;
    draws_.push_back(std::move(h));
    return handle;
}

void TickRunner::remove(uint32_t handle) {
    auto mark = [&](HookList& list) {
        for (auto& h : list) {
            if (h->handle == handle && h->alive) {
                // Nur markieren: der Eintrag kann gerade laufen (Abmelden im eigenen Rückruf). Weg ist er nach dem
                // äußersten Aufruf (compact).
                h->alive = false;
                removed_ = true;
                return true;
            }
        }
        return false;
    };
    for (HookList& list : phases_)
        if (mark(list)) break;
    mark(draws_);
    compact();
}

void TickRunner::compact() {
    if (depth_ > 0 || !removed_) return;
    auto dead = [](const std::unique_ptr<Hook>& h) { return !h->alive; };
    for (HookList& list : phases_) list.erase(std::remove_if(list.begin(), list.end(), dead), list.end());
    draws_.erase(std::remove_if(draws_.begin(), draws_.end(), dead), draws_.end());
    removed_ = false;
}

void TickRunner::set_world_paused(bool paused) { paused_ = paused; }

bool TickRunner::finished() const {
    return quit_ || (max_ticks_ > 0 && ticks_ >= static_cast<uint64_t>(max_ticks_)) ||
           (max_frames_ > 0 && frames_ >= static_cast<uint64_t>(max_frames_));
}

bool TickRunner::step_done() {
    kernel_.flush();  // message_queue_flush 0x537f60
    return !quit_;    // app_quit_requested 0x533f70
}

bool TickRunner::run_phase(Phase phase) {
    HookList& list = phase_list(phase);
    ++depth_;
    // Index statt Iterator: Einhänger dürfen während des Aufrufs neue Einträge anlegen (sie laufen erst im nächsten
    // Tick) oder sich abmelden. unique_ptr hält den laufenden Eintrag an seinem Platz, auch wenn der Vektor wächst.
    const size_t n = list.size();
    for (size_t i = 0; i < n; ++i) {
        Hook* h = list[i].get();
        if (h->alive) h->phase(game_clock_.time());
    }
    --depth_;
    compact();
    return step_done();
}

bool TickRunner::run_tick() {
    ++ticks_;
    // 1 Spiel-Uhr mit logischer Zeit (Entscheidung architektur.md 4). Das Original fragt danach "Ende?" ohne Flush.
    game_clock_.begin_tick(static_cast<double>(ticks_) / tick_hz_);
    if (quit_) return false;
    const FrameTime& t = game_clock_.time();

    // 2 ms-Summe und ms-Zeitgeber. game_frame fragt danach zweimal nach dem Ende; einmal ergibt dasselbe.
    const uint64_t total = t.total_ms;
    const auto elapsed = static_cast<uint32_t>(total - total_ms_);
    total_ms_ = total;
    ms_timers_.update(kernel_, elapsed, total);
    if (!step_done()) return false;

    // 3 Eingabe.
    if (!run_phase(Phase::Input)) return false;

    // 4 Tick-Zeitgeber mit ticks_in_period als Wert b (time_now 0x533ef0).
    frame_timers_.update(kernel_, t.ticks_in_period);
    if (!step_done()) return false;

    // 5, 6 nur ohne Pause der Welt (Global 0x5b18a8): Objektphasen, dann Zeitfaktor für den nächsten Tick. Die leere
    // fünfte Phase des Originals (engine_noop 0x53f5c0 zwischen d und e) entfällt.
    if (!paused_) {
        static constexpr Phase kWorld[] = {Phase::WorldA, Phase::WorldB, Phase::WorldC, Phase::WorldD, Phase::WorldE};
        for (Phase p : kWorld)
            if (!run_phase(p)) return false;
        game_clock_.commit_scale();
    }
    return true;
}

int TickRunner::run_due_ticks(double now) {
    const int due = fixed_.advance(now);
    if (quit_) return 0;
    int started = 0;
    settled_ = false;
    for (int i = 0; i < due; ++i) {
        if (max_ticks_ > 0 && ticks_ >= static_cast<uint64_t>(max_ticks_)) break;
        ++started;
        if (!run_tick()) break;
        // Hat ein Einhänger die Uhr beruhigt (Laden mitten im Tick), gilt der neue Tick-Plan: kein Nachholen der
        // Ticks, die vor dem Laden fällig waren.
        if (settled_) break;
    }
    return started;
}

DrawTime TickRunner::draw_with(double now, float alpha) {
    ++frames_;
    measure_.begin_tick(now);  // Mess-Uhr: echte Zeit je Bild, nur Statistik
    DrawTime dt;
    dt.tick = ticks_;
    dt.alpha = alpha;
    dt.frame = frames_;
    dt.seconds = measure_.time().seconds;
    ++depth_;
    const size_t n = draws_.size();
    for (size_t i = 0; i < n; ++i) {
        Hook* h = draws_[i].get();
        if (h->alive) h->draw(dt);
    }
    --depth_;
    compact();
    kernel_.flush();  // Flush nach views_render (game_frame 0x402240, Schritt 10)
    return dt;
}

DrawTime TickRunner::draw(double now) { return draw_with(now, static_cast<float>(fixed_.alpha(now))); }

DrawTime TickRunner::draw_loading(double now) { return draw_with(now, 1.0f); }

TickRunner::Pass TickRunner::pass(double now) {
    Pass p;
    p.ticks = run_due_ticks(now);
    if (quit_) return p;  // Ende mitten im Tick: kein Bild (game_frame kehrt sofort zurück)
    p.time = draw(now);
    p.drawn = true;
    return p;
}

void TickRunner::settle(double now) {
    // frame_stats_warmup 0x533f50 füllt die Historie der Uhr. Die Spiel-Uhr bleibt bei ihrer logischen Zeit (kein
    // Zeitsprung), die Mess-Uhr bekommt jetzt. Dazu der Tick-Plan auf jetzt: ohne das holte die feste Taktung nach
    // jedem Laden max_catch_up Ticks nach (start-schleife.md 4.3, Kommentar zu settle_clock).
    game_clock_.settle(static_cast<double>(ticks_) / tick_hz_);
    measure_.settle(now);
    fixed_.reset(now);
    settled_ = true;
}

}  // namespace restta::app
