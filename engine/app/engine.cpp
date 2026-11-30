// app::Engine (app/engine.h).
#include "app/engine.h"

#include "core/log.h"
#include "core/tone.h"

#include <cstdlib>
#include <cstring>
#include <memory>

namespace restta::app {

bool looks_like_game_dir(const std::string& dir) {
    const files::FileSystem fs(dir);
    return fs.is_dir("Locale") && fs.is_dir("units") && fs.is_dir("missions");
}

std::string find_game_dir(const std::string& data_dir) {
    if (!data_dir.empty()) return data_dir;
    const std::string exe = platform::exe_dir();
    if (looks_like_game_dir(exe)) return exe;
    if (const char* env = std::getenv("RESTTA_DATA"); env && *env && looks_like_game_dir(env)) return env;
    return platform::current_dir();
}

Engine::Engine(const CommandLine& command_line)
    : command_line_(command_line),
      game_dir_(find_game_dir(command_line.data_dir)),
      has_game_data_(looks_like_game_dir(game_dir_)),
      files_(game_dir_),
      loop_(window_, kernel_, frame_timers_, ms_timers_, game_clock_),
      startup_(profiler_) {
    startup_.set(StartStep::CommandLine, [this] {
        for (const std::string& w : command_line_.warnings) log::warn("%s", w.c_str());
        return true;
    });
    startup_.set(StartStep::EngineInit, [this] {
        loop_.settle_clock();
        return true;
    });
    startup_.set(StartStep::Window, [this] { return open_window(); });
    startup_.set(StartStep::Platman, [this] { return open_audio(); });
    startup_.set(StartStep::RootDone, [this] {
        loop_.settle_clock();
        return true;
    });
    startup_.set(StopStep::Root, [this] { audio_.close(); });
    startup_.set(StopStep::Display, [this] { window_.close(); });
}

Engine::~Engine() { stop(); }

bool Engine::start() {
    log::info("restta, Spielordner %s", game_dir_.c_str());
    if (!has_game_data_) log::warn("Kein Spielordner (Locale, units, missions fehlen), weiter ohne Daten");
    StartupOptions o;
    o.no_movies = command_line_.no_movies;
    o.cbugeye = command_line_.cbugeye;
    return startup_.start(o);
}

LoopConfig Engine::loop_config() const {
    LoopConfig c;
    c.vsync = !command_line_.no_vsync;
    c.max_frames = command_line_.frames;
    c.max_ticks = command_line_.ticks;
    return c;
}

int Engine::run() { return loop_.run(loop_config()); }

void Engine::stop() { startup_.stop(); }

bool Engine::open_window() {
    platform::WindowConfig wc;  // 640x480 wie das Front End (game_init 0x401e70)
    wc.fullscreen = command_line_.fullscreen;
    wc.activate = !command_line_.background;
    if (!window_.open(wc)) return false;  // Grund steht im Log
    const platform::GlInfo gl = window_.gl_info();
    log::info("OpenGL: %s | %s | %s", gl.vendor.c_str(), gl.renderer.c_str(), gl.version.c_str());
    log::info("OpenGL 2.0 (glCreateShader): %s", platform::gl_proc("glCreateShader") ? "da" : "fehlt");
    return true;
}

bool Engine::open_audio() {
    // Ton-Gerät immer öffnen (Stille), Sinuston nur mit --tone. Kein Gerät ist kein Fehler: das Spiel läuft ohne Ton.
    // Beide Backends liefern Rate und Kanalzahl wie verlangt, nur die Puffergröße kann abweichen.
    if (!command_line_.sound_enabled()) {
        log::info("Ton aus (Startschalter)");
        return true;
    }
    const platform::AudioSpec want;
    auto tone = std::make_shared<SineTone>(440.0, want.rate);
    const int ch = want.channels;
    std::atomic<int>& left_frames = tone_frames_;
    if (audio_.open(want, [tone, ch, &left_frames](int16_t* out, int frames) {
            const int left = left_frames.load();
            const int n = left < frames ? left : frames;
            tone->render(out, n, ch);
            std::memset(out + n * ch, 0, static_cast<size_t>(frames - n) * ch * sizeof(int16_t));
            left_frames -= n;
        })) {
        if (command_line_.tone) tone_frames_ = want.rate / 2;
    }
    return true;
}

}  // namespace restta::app
