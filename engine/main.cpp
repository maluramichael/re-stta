// restta: eigene Engine für Starship Troopers: Terran Ascendancy. Liegt im Ordner einer Installation und spielt
// das Spiel mit deren Dateien. Stand: Grundlage (Fenster, OpenGL, Eingabe, Ton, feste Taktung, Dateischicht).
//
// Aufruf: restta [--frames N] [--data ORDNER] [--fullscreen] [--background] [--tone] [--nosound] [--debug]
//   --frames N     nach N Bildern beenden (Tests ohne Eingabe)
//   --data ORDNER  Spielordner; sonst Ordner der Exe, dann RESTTA_DATA, dann Arbeitsverzeichnis
//   --background   Fenster ohne Fokus öffnen (Testläufe)
//   --tone         0,5 s Sinuston 440 Hz zum Prüfen des Tons
#include "core/clock.h"
#include "core/files.h"
#include "core/log.h"
#include "core/tone.h"
#include "platform/gl.h"
#include "platform/platform.h"

#include <atomic>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;

struct Options {
    int max_frames = 0;
    std::string data_dir;
    bool fullscreen = false;
    bool background = false;
    bool tone = false;
    bool sound = true;
    bool debug = false;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (!std::strcmp(a, "--frames") && i + 1 < argc) o.max_frames = std::atoi(argv[++i]);
        else if (!std::strcmp(a, "--data") && i + 1 < argc) o.data_dir = argv[++i];
        else if (!std::strcmp(a, "--fullscreen")) o.fullscreen = true;
        else if (!std::strcmp(a, "--background")) o.background = true;
        else if (!std::strcmp(a, "--tone")) o.tone = true;
        else if (!std::strcmp(a, "--nosound")) o.sound = false;
        else if (!std::strcmp(a, "--debug")) o.debug = true;
        else rlog::warn("Unbekanntes Argument: %s", a);
    }
    return o;
}

// Spielordner erkennen: Locale, units und missions müssen da sein (Schreibweise egal, auf der Platte klein).
bool looks_like_game_dir(const std::string& dir) {
    const restta::files::FileSystem fs(dir);
    return fs.is_dir("Locale") && fs.is_dir("units") && fs.is_dir("missions");
}

std::string find_game_dir(const Options& o) {
    if (!o.data_dir.empty()) return o.data_dir;
    if (looks_like_game_dir(pf::exe_dir())) return pf::exe_dir();
    if (const char* env = std::getenv("RESTTA_DATA"); env && *env && looks_like_game_dir(env)) return env;
    return pf::current_dir();
}

const char* event_name(pf::EventType t) {
    switch (t) {
    case pf::EventType::Quit: return "Quit";
    case pf::EventType::KeyDown: return "KeyDown";
    case pf::EventType::KeyUp: return "KeyUp";
    case pf::EventType::Text: return "Text";
    case pf::EventType::MouseMove: return "MouseMove";
    case pf::EventType::MouseDown: return "MouseDown";
    case pf::EventType::MouseUp: return "MouseUp";
    case pf::EventType::MouseWheel: return "MouseWheel";
    case pf::EventType::FocusGained: return "FocusGained";
    case pf::EventType::FocusLost: return "FocusLost";
    case pf::EventType::Resized: return "Resized";
    case pf::EventType::MouseDelta: return "MouseDelta";
    }
    return "?";
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta.log");
    const Options opt = parse_args(argc, argv);
    if (opt.debug) rlog::set_level(rlog::Level::Debug);

    const std::string dir = find_game_dir(opt);
    restta::files::FileSystem fs(dir);
    rlog::info("restta, Spielordner %s", dir.c_str());
    if (!looks_like_game_dir(dir)) rlog::warn("Kein Spielordner (Locale, units, missions fehlen), weiter ohne Daten");

    pf::WindowConfig wc;
    wc.fullscreen = opt.fullscreen;
    wc.activate = !opt.background;
    pf::Window window;
    if (!window.open(wc)) return 1;
    const pf::GlInfo gl = window.gl_info();
    rlog::info("OpenGL: %s | %s | %s", gl.vendor.c_str(), gl.renderer.c_str(), gl.version.c_str());
    rlog::info("OpenGL 2.0 (glCreateShader): %s", pf::gl_proc("glCreateShader") ? "da" : "fehlt");

    // Ton: Gerät immer öffnen (Stille), Sinuston nur mit --tone.
    // Beide Backends liefern Rate und Kanalzahl wie verlangt (SDL wandelt selbst), nur die Puffergröße kann abweichen.
    std::atomic<int> tone_frames{0};  // vor audio anlegen: der Ton-Thread greift bis audio.close() darauf zu
    pf::AudioDevice audio;
    if (opt.sound) {
        const pf::AudioSpec want;
        auto tone = std::make_shared<restta::SineTone>(440.0, want.rate);
        const int ch = want.channels;
        if (audio.open(want, [tone, ch, &tone_frames](int16_t* out, int frames) {
                const int left = tone_frames.load();
                const int n = left < frames ? left : frames;
                tone->render(out, n, ch);
                std::memset(out + n * ch, 0, static_cast<size_t>(frames - n) * ch * sizeof(int16_t));
                tone_frames -= n;
            })) {
            if (opt.tone) tone_frames = want.rate / 2;
        }
    }

    // Das Spiel tickt mit 30 Hz (docs/start-und-schleife.md); bis die Spiellogik da ist, nur als Takt der Schleife.
    restta::FixedClock clock(1.0 / 30.0);
    clock.reset(pf::now_seconds());
    int frames = 0;
    bool running = true;
    while (running && window.pump()) {
        pf::Event e;
        while (window.poll_event(e)) {
            rlog::debug("Ereignis %s key=0x%02x text=%u x=%d y=%d button=%u wheel=%d", event_name(e.type),
                       static_cast<unsigned>(e.key), e.codepoint, e.x, e.y, e.button, e.wheel);
            if (e.type == pf::EventType::KeyDown && e.key == pf::Key::Escape) running = false;  // bis es Menüs gibt
        }
        const double now = pf::now_seconds();
        const int steps = clock.advance(now);
        if (steps == 0) {
            const int ms = static_cast<int>(clock.wait_seconds(now) * 1000.0);
            pf::sleep_ms(ms < 1 ? 1 : ms);  // nie Sleep(0), sonst dreht die Schleife kurz vor jedem Schritt leer
            continue;
        }
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        window.swap();
        if (opt.max_frames > 0 && ++frames >= opt.max_frames) break;
    }
    audio.close();
    window.close();
    rlog::info("Ende nach %d Bildern (%llu Schritte, %llu verworfen)", frames,
              static_cast<unsigned long long>(clock.steps()), static_cast<unsigned long long>(clock.dropped()));
    rlog::close();
    return 0;
}
