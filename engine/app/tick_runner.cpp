// Kern der Hauptschleife ohne Fenster (app/tick_runner.h).
#include "app/tick_runner.h"

#include "core/log.h"

#include <algorithm>
#include <cstdio>

namespace restta::app {

TickRunner::TickRunner(TaskKernel& kernel, FrameTimers& frame_timers, MsTimers& ms_timers, FrameClock& game_clock)
    : kernel_(kernel), frame_timers_(frame_timers), ms_timers_(ms_timers), game_clock_(game_clock) {
    watch_jumps();
    configure(LoopConfig{});
}

TickRunner::~TickRunner() = default;

void TickRunner::watch_jumps() {
    jump_log_ = JumpSubscription(time_, [this](const TimeSource& t, JumpReason why) {
        last_jump_ = LastJump{t.tick(), why};
        const std::string_view name = jump_reason_name(why);
        log::info("Zeitquelle: Sprung %.*s bei Tick %llu (Sprung %llu, %zu Zuhörer)", static_cast<int>(name.size()),
                  name.data(), static_cast<unsigned long long>(t.tick()), static_cast<unsigned long long>(t.jumps()),
                  t.listener_count());
    });
}

std::vector<std::string> TickRunner::time_lines() const {
    std::vector<std::string> out;
    out.push_back("tick: " + std::to_string(time_.tick()));
    char buf[96];
    std::snprintf(buf, sizeof buf, "sekunden: %.3f", time_.seconds());
    out.emplace_back(buf);
    std::snprintf(buf, sizeof buf, "takt_hz: %g", time_.hz());
    out.emplace_back(buf);
    out.push_back("sprünge: " + std::to_string(time_.jumps()));
    out.push_back("zuhörer: " + std::to_string(time_.listener_count()));
    if (last_jump_) {
        out.push_back("letzter_sprung: " + std::string(jump_reason_name(last_jump_->why)) + " bei Tick " +
                      std::to_string(last_jump_->tick));
    } else {
        out.emplace_back("letzter_sprung: -");
    }
    out.push_back("schleife_ticks: " + std::to_string(ticks_));
    out.push_back("verworfen: " + std::to_string(dropped_));
    return out;
}

debug::Registration TickRunner::register_debug(debug::Registry& registry) {
    return debug::Registration(
        registry, registry.add("time", "time: Zeitquelle (Tick, Sekunden, Sprünge, Zuhörer, letzter Sprung)",
                               [this](const debug::Args&, debug::Output& out) {
                                   for (const std::string& line : time_lines()) out.line(line);
                                   return debug::Outcome::done();
                               }));
}

void TickRunner::configure(const LoopConfig& config) {
    tick_hz_ = config.tick_hz > 0.0 ? config.tick_hz : 30.0;
    if (tick_hz_ != time_.hz()) {
        // Nur das eigene Log angemeldet und noch kein Tick: neu anlegen, sonst verlören Zuhörer ihre Anmeldung.
        if (time_.tick() == 0 && time_.listener_count() <= 1) {
            jump_log_.reset();
            time_ = TimeSource(tick_hz_);
            watch_jumps();
        } else {
            log::warn("Zeitquelle: Takt bleibt bei %g Hz, verlangt sind %g Hz", time_.hz(), tick_hz_);
        }
    }
    max_catch_up_ = config.max_catch_up > 0 ? config.max_catch_up : 1;
    fixed_ = FixedClock(1.0 / tick_hz_, max_catch_up_);
    max_ticks_ = config.max_ticks;
    max_frames_ = config.max_frames;
    speed_ = config.speed > 0 ? config.speed : 0;
    headless_ = config.headless;
    speed_used_ = speed_mode();
    draw_wanted_ = config.draw_wanted;
    after_tick_ = config.after_tick;
    owed_ = 0;
    dropped_ = 0;
    reschedule_ = false;
    last_draw_ = -1.0;
    if (headless_ && max_frames_ > 0) {
        if (max_ticks_ <= 0) max_ticks_ = max_frames_;
        max_frames_ = 0;
    }
}

void TickRunner::start(double now) {
    fixed_.reset(now);
    measure_ = FrameClock(now);
    owed_ = 0;
    if (after_tick_) after_tick_(0);
}

bool TickRunner::speed_mode() const {
    return is_speed_mode(speed_, headless_);
}

void TickRunner::set_speed(int factor) {
    const int f = factor > 0 ? factor : 0;
    if (f == speed_) return;
    // Faktor 0 hat den Tick-Plan nicht weitergeführt: sonst gälte die ganze Zeit seither als Rückstand.
    if (speed_ == 0) reschedule_ = true;
    speed_ = f;
    owed_ = 0;
    speed_changed_ = true;
    if (speed_mode()) speed_used_ = true;
    // Ende eines Zeitraffers: Der Ton lief in echter Zeit, die Logik schneller. Ein Sprung ohne Zeitversatz richtet
    // alle Zuhörer neu aus (app/speed.h).
    if (f == 1) time_.jump(time_.tick(), JumpReason::Skip);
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

void TickRunner::set_world_paused(bool paused) {
    paused_ = paused;
}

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
    time_.step();  // die eine Zeitquelle: genau ein Schritt je Tick (13.76)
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

void TickRunner::take_due_steps(double now) {
    if (reschedule_) {
        fixed_.reset(now);
        reschedule_ = false;
    }
    const uint64_t factor = static_cast<uint64_t>(speed_);
    const uint64_t lost = fixed_.dropped();
    owed_ += static_cast<uint64_t>(fixed_.advance(now)) * factor;
    dropped_ += (fixed_.dropped() - lost) * factor;
    const uint64_t cap = static_cast<uint64_t>(max_catch_up_) * factor;
    if (owed_ > cap) {
        dropped_ += owed_ - cap;
        owed_ = cap;
    }
}

int TickRunner::run_due_ticks(double now) {
    if (speed_ > 0) take_due_steps(now);
    if (quit_) return 0;
    int started = 0;
    settled_ = false;
    speed_changed_ = false;
    while (speed_ == 0 || owed_ > 0) {
        if (max_ticks_ > 0 && ticks_ >= static_cast<uint64_t>(max_ticks_)) break;
        if (speed_mode() && max_frames_ > 0 && frames_ >= static_cast<uint64_t>(max_frames_)) break;
        if (speed_ > 0) --owed_;
        ++started;
        if (!run_tick()) break;
        if (!after_tick(now)) break;
        // Hat ein Einhänger die Uhr beruhigt (Laden mitten im Tick), gilt der neue Tick-Plan: kein Nachholen der
        // Ticks, die vor dem Laden fällig waren. Ein neuer Faktor gilt ab dem nächsten Durchlauf.
        if (settled_ || speed_changed_) break;
        if (!speed_mode()) continue;
        // Zeitscheibe: Nachrichten und Bild nicht verhungern lassen.
        if (clock_) {
            if (clock_() - now >= kSpeedSlice) break;
        } else if (speed_ == 0 && started >= kUnclockedBatch) {
            break;
        }
    }
    // Ohne Speed-Modus bleibt nach einem Abbruch (Ende, Laden) nichts offen.
    if (!speed_mode()) owed_ = 0;
    return started;
}

bool TickRunner::after_tick(double now) {
    if (after_tick_) {
        after_tick_(ticks_);
        kernel_.flush();
    }
    // Auch wenn after_tick das Ende verlangt hat: ein verlangtes Bild dieses Ticks (--shot-tick) wird noch gezeichnet.
    if (draw_wanted_ && draw_wanted_(ticks_)) {
        draw_with(time_now(now), 1.0f);
        if (present_) present_();
    }
    return !quit_;
}

bool TickRunner::frame_due(double now) const {
    if (!speed_mode()) return true;
    if (headless_) return false;
    // 0,9: Schlafzeiten schwanken, sonst fiele jedes zweite Bild aus.
    return last_draw_ < 0.0 || now - last_draw_ >= kSpeedSlice * 0.9;
}

double TickRunner::wait_seconds(double now) const {
    if (speed_ == 0 || owed_ > 0) return 0.0;
    return fixed_.wait_seconds(now);
}

DrawTime TickRunner::draw_with(double now, float alpha) {
    ++frames_;
    last_draw_ = now;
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

DrawTime TickRunner::draw(double now) {
    return draw_with(now, speed_mode() ? 1.0f : static_cast<float>(fixed_.alpha(now)));
}

DrawTime TickRunner::draw_loading(double now) {
    return draw_with(now, 1.0f);
}

bool TickRunner::loading_step(double now) {
    if (!headless_) {
        draw_loading(now);
        return true;
    }
    // Kopflos kein Bild, aber derselbe Flush wie danach (der Ladeablauf hängt an Nachrichten, nicht am Zeichnen).
    kernel_.flush();
    return false;
}

TickRunner::Pass TickRunner::pass(double now) {
    Pass p;
    p.ticks = run_due_ticks(now);
    if (quit_) return p;  // Ende mitten im Tick: kein Bild (game_frame kehrt sofort zurück)
    const double at = speed_mode() ? time_now(now) : now;
    if (!frame_due(at)) return p;
    p.time = draw(at);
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
    owed_ = 0;
    reschedule_ = false;
    settled_ = true;
}

}  // namespace restta::app
