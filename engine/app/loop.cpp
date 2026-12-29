// Hauptschleife mit Fenster (app/loop.h): verbindet app::TickRunner mit platform::Window.
//
// Original (game_winmain 0x401b10, start-schleife.md 3.3): PeekMessage, sonst game_frame, bis app_quit_requested;
// keine Begrenzung der Bildrate, getaktet nur vom Present der D3D.dll. Hier (Entscheidung architektur.md 4, 13.2):
// je Durchlauf Nachrichten holen, fällige 30-Hz-Ticks, genau ein Bild, swap mit vsync; ohne vsync oder bei einem
// schnelleren Bildschirm bremst max_fps.
#include "app/loop.h"

#include "app/speed.h"
#include "app/tick_runner.h"
#include "core/log.h"

namespace restta::app {

namespace {

constexpr const char* kQuitReason = "Ende angefordert";

// Bildrate begrenzen: höchstens max_fps Bilder je Sekunde, mit vsync wartet meist schon swap.
struct FramePacer {
    double period = 0.0;  // 0: ohne Grenze
    double next = 0.0;

    void wait() {
        if (period <= 0.0) return;
        next += period;
        double now = platform::now_seconds();
        if (next < now - period) next = now;  // weit zurück: nicht nachholen
        while (next - now > 0.0) {
            const int ms = static_cast<int>((next - now) * 1000.0);
            platform::sleep_ms(ms < 1 ? 1 : ms);  // nie sleep_ms(0): das dreht leer
            now = platform::now_seconds();
        }
    }
};

// Speed-Modus: weder vsync noch max_fps, nur warten, wenn der Faktor gerade keinen Tick will.
void wait_for_speed(const TickRunner& r) {
    const double wait = r.wait_seconds(platform::now_seconds());
    if (wait > 0.0) {
        const int ms = static_cast<int>(wait * 1000.0);
        platform::sleep_ms(ms < 1 ? 1 : ms);
    }
}

// Grund des Endes, wenn der Lauf seine Grenze erreicht hat (TickRunner::finished).
const char* finish_reason(const TickRunner& r, const LoopConfig& config) {
    const bool frames_done =
        !config.headless && config.max_frames > 0 && r.frames() >= static_cast<uint64_t>(config.max_frames);
    if (r.quit_requested()) return kQuitReason;
    return frames_done ? "Bildzahl erreicht" : "Tickzahl erreicht";
}

// Stand beim Start der Schleife für die Zusammenfassung.
struct LoopStart {
    double t0 = 0.0;
    uint64_t ticks = 0, frames = 0, dropped = 0;
};

void log_summary(const TickRunner& r, const LoopStart& start, const char* reason, double tick_hz) {
    const double secs = platform::now_seconds() - start.t0;
    const uint64_t frames = r.frames() - start.frames, ticks = r.ticks() - start.ticks;
    log::info("Schleife beendet (%s): %llu Bilder, %llu Ticks (%llu verworfen) in %.2f s, %.1f Bilder/s, %.1f Ticks/s",
              reason, static_cast<unsigned long long>(frames), static_cast<unsigned long long>(ticks),
              static_cast<unsigned long long>(r.dropped_ticks() - start.dropped), secs,
              secs > 0.0 ? static_cast<double>(frames) / secs : 0.0,
              secs > 0.0 ? static_cast<double>(ticks) / secs : 0.0);
    // FPS der Mess-Uhr erst nach einer vollen Periode von mehr als 1 s, das Minimum erst ab der vierten (0x533d10).
    const FpsStats& fps = r.measure_clock().fps();
    if (fps.fps_min > 0.0)
        log::info("FPS der Mess-Uhr: zuletzt %.1f, höchstens %.1f, mindestens %.1f", fps.fps, fps.fps_max, fps.fps_min);
    else if (fps.fps > 0.0)
        log::info("FPS der Mess-Uhr: zuletzt %.1f, höchstens %.1f", fps.fps, fps.fps_max);
    if (r.speed_used()) log::info("%s", speed_summary(ticks, tick_hz, secs).c_str());
}

}  // namespace

struct MainLoop::Impl {
    Impl(platform::Window& w, TaskKernel& k, FrameTimers& ft, MsTimers& mt, FrameClock& c)
        : window(w), runner(k, ft, mt, c) {}

    platform::Window& window;
    TickRunner runner;
    std::function<void(const platform::Event&)> sink;
    std::function<void()> overlay;
    bool window_closed = false;
    bool vsync = true;  // LoopConfig::vsync; im Speed-Modus immer aus

    void apply_vsync() { window.set_vsync(vsync && !runner.speed_mode()); }

    void present() {
        if (overlay) overlay();
        window.swap();
    }

    // Ein Durchlauf: Nachrichten, fällige Ticks, ein Bild, warten. Rückgabe: Grund des Endes, nullptr = weiter.
    const char* iterate(const LoopConfig& config, FramePacer& pacer) {
        if (runner.finished()) return finish_reason(runner, config);
        // Systemnachrichten; die Ereignisse gehen an den Empfänger (die Eingabe sammelt bis zum nächsten Tick).
        if (!window.pump()) {
            window_closed = true;
            return "Fenster geschlossen";
        }
        platform::Event e;
        while (window.poll_event(e))
            if (sink) sink(e);
        if (runner.quit_requested()) return kQuitReason;

        runner.run_due_ticks(platform::now_seconds());
        if (runner.quit_requested()) return kQuitReason;  // Ende mitten im Tick: kein Bild mehr
        // Eigene Zeit für das Bild: alpha soll den Moment des Zeichnens treffen, nicht den Beginn der Ticks.
        const double drawn_at = platform::now_seconds();
        if (runner.frame_due(drawn_at)) {
            runner.draw(drawn_at);
            present();
        }
        if (runner.speed_mode())
            wait_for_speed(runner);
        else
            pacer.wait();
        return nullptr;
    }
};

MainLoop::MainLoop(platform::Window& window, TaskKernel& kernel, FrameTimers& frame_timers, MsTimers& ms_timers,
                   FrameClock& clock)
    : impl_(std::make_unique<Impl>(window, kernel, frame_timers, ms_timers, clock)) {}

MainLoop::~MainLoop() = default;

uint32_t MainLoop::add_phase(Phase phase, PhaseFn fn) {
    return impl_->runner.add_phase(phase, std::move(fn));
}
uint32_t MainLoop::add_draw(DrawFn fn) {
    return impl_->runner.add_draw(std::move(fn));
}
void MainLoop::remove_phase(uint32_t handle) {
    impl_->runner.remove(handle);
}
void MainLoop::set_event_sink(std::function<void(const platform::Event&)> sink) {
    impl_->sink = std::move(sink);
}

void MainLoop::set_overlay(std::function<void()> draw) {
    impl_->overlay = std::move(draw);
}

void MainLoop::set_world_paused(bool paused) {
    impl_->runner.set_world_paused(paused);
}
bool MainLoop::world_paused() const {
    return impl_->runner.world_paused();
}
void MainLoop::request_quit() {
    impl_->runner.request_quit();
}
bool MainLoop::quit_requested() const {
    return impl_->runner.quit_requested();
}

TimeSource& MainLoop::time() {
    return impl_->runner.time();
}

uint64_t MainLoop::ticks() const {
    return impl_->runner.ticks();
}
uint64_t MainLoop::frames() const {
    return impl_->runner.frames();
}
uint64_t MainLoop::dropped_ticks() const {
    return impl_->runner.dropped_ticks();
}
const FpsStats& MainLoop::fps() const {
    return impl_->runner.measure_clock().fps();
}

int MainLoop::run(const LoopConfig& config) {
    Impl& m = *impl_;
    TickRunner& r = m.runner;
    r.configure(config);
    r.set_clock(platform::now_seconds);
    r.set_present([&m] { m.present(); });
    m.vsync = config.vsync;
    m.apply_vsync();
    if (r.speed_mode()) log::info("Speed-Modus: Faktor %d%s", r.speed(), r.headless() ? ", kopflos" : "");
    if (config.headless && config.max_frames > 0)
        log::warn("Kopflos zählt --frames als Ticks (ohne Bildwunsch wird nicht gezeichnet)");

    // Debug "time" nur während des Laufs: das Register (app::DebugConsole) endet vor der Schleife.
    debug::Registration time_command;
    if (debug::Registry* registry = debug::active()) time_command = r.register_debug(*registry);

    const double t0 = platform::now_seconds();
    r.start(t0);
    const LoopStart start{t0, r.ticks(), r.frames(), r.dropped_ticks()};
    FramePacer pacer{config.max_fps > 0 ? 1.0 / config.max_fps : 0.0, t0};
    const char* reason = nullptr;
    while (!reason) reason = m.iterate(config, pacer);
    log_summary(r, start, reason, config.tick_hz);
    return 0;
}

bool MainLoop::loading_frame() {
    Impl& m = *impl_;
    // ABWEICHUNG: frame_step_402410 holt keine Systemnachrichten. Hier schon (pump, ohne die Ereignisse
    // auszuliefern), damit das Fenster beim Laden bedienbar bleibt (Windows meldet sonst nach 5 s "Keine
    // Rückmeldung"); die Ereignisse bleiben gepuffert und gehen im nächsten Durchlauf von run an den Empfänger.
    if (!m.window_closed && !m.window.pump()) m.window_closed = true;
    if (m.window_closed) return false;
    if (m.runner.loading_step(platform::now_seconds())) m.present();
    return !m.runner.quit_requested();
}

void MainLoop::settle_clock() {
    impl_->runner.settle(platform::now_seconds());
}

void MainLoop::set_speed(int factor) {
    impl_->runner.set_speed(factor);
    impl_->apply_vsync();
}

int MainLoop::speed() const {
    return impl_->runner.speed();
}

}  // namespace restta::app
