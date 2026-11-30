// restta_platformtest: prüft die Plattform-Ergänzungen aus Paket w2-plattform (docs/engine/architektur.md
// Abschnitt 7): Bildschirmmodi, Rohbewegung (MouseDelta), Cursormodus. Log: exe_dir() + restta_platformtest.log.
//
// Aufruf: restta_platformtest [--frames N] [--background] [--capture] [--debug]
//   --frames N     nach N Bildern beenden (Vorgabe 300, etwa 10 s bei 30 Bildern je Sekunde)
//   --background   Fenster ohne Fokus öffnen (automatische Läufe); dann kommt kein WM_INPUT, MouseDelta bleibt 0
//   --capture      zusätzlich eine Phase Captured (Zeiger auf das Fenster beschränkt). Nur von Hand: im
//                  automatischen Lauf würde die Maus des Benutzers eingesperrt.
//   --debug        jedes MouseDelta einzeln ins Log
//
// Ablauf: Modusliste ins Log (geprüft: sortiert, ohne doppelte), Fenster öffnen (registriert Raw Input), dann die
// Phasen Normal, Hidden, [Captured,] Normal zu gleichen Teilen; je Phase Zahl und Summe der MouseDelta-Ereignisse.
// Kein Vollbild, kein Moduswechsel. Von Hand prüfen: Maus in der Phase Hidden an den Bildrand schieben und weiter
// bewegen, die Summe muss weiter wachsen. Esc beendet vorzeitig.
// Exit 0, wenn Modusliste und Raw-Input-Registrierung da sind und cursor_mode() jeden gesetzten Modus liefert.
#include "core/log.h"
#include "platform/gl.h"
#include "platform/platform.h"

#include <cstdlib>
#include <cstring>
#include <string>
#include <tuple>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;

struct Options {
    int frames = 300;
    bool background = false;
    bool capture = false;
    bool debug = false;
};

Options parse_args(int argc, char** argv) {
    Options o;
    for (int i = 1; i < argc; ++i) {
        const char* a = argv[i];
        if (!std::strcmp(a, "--frames") && i + 1 < argc) o.frames = std::atoi(argv[++i]);
        else if (!std::strcmp(a, "--background")) o.background = true;
        else if (!std::strcmp(a, "--capture")) o.capture = true;
        else if (!std::strcmp(a, "--debug")) o.debug = true;
        else rlog::warn("Unbekanntes Argument: %s", a);
    }
    if (o.frames < 1) o.frames = 1;
    return o;
}

const char* mode_name(pf::CursorMode m) {
    switch (m) {
    case pf::CursorMode::Normal: return "Normal";
    case pf::CursorMode::Hidden: return "Hidden";
    case pf::CursorMode::Captured: return "Captured";
    }
    return "?";
}

// Erkennt die Erfolgsmeldung des Backends ("Rohbewegung: bereit ...") über die Log-Senke; die Plattformschicht
// meldet die Registrierung sonst nirgends nach außen.
bool g_raw_ready = false;
void watch_log(rlog::Level level, const char* text, void*) {
    if (level == rlog::Level::Info && std::strncmp(text, "Rohbewegung: bereit", 19) == 0) g_raw_ready = true;
}

// Modusliste ins Log; prüft die Zusage aus platform.h (sortiert nach Breite, Höhe, Farbtiefe, ohne doppelte).
bool check_modes() {
    const std::vector<pf::DisplayMode> modes = pf::display_modes();
    rlog::info("Bildschirmmodi: %zu", modes.size());
    bool ok = !modes.empty();
    for (size_t i = 0; i < modes.size(); ++i) {
        const pf::DisplayMode& m = modes[i];
        rlog::info("  Modus %dx%d, %d Bit, %d Hz", m.width, m.height, m.bits, m.hz);
        if (i == 0) continue;
        const pf::DisplayMode& p = modes[i - 1];
        if (std::tie(p.width, p.height, p.bits, p.hz) == std::tie(m.width, m.height, m.bits, m.hz)) {
            rlog::error("Bildschirmmodi: doppelt an Stelle %zu", i);
            ok = false;
        } else if (std::tie(p.width, p.height, p.bits) > std::tie(m.width, m.height, m.bits)) {
            rlog::error("Bildschirmmodi: nicht sortiert an Stelle %zu", i);
            ok = false;
        }
    }
    if (modes.empty()) rlog::error("Bildschirmmodi: Liste leer");
    return ok;
}

struct PhaseStats {
    int deltas = 0;  // Zahl der MouseDelta-Ereignisse
    long long sum_dx = 0, sum_dy = 0;
    int moves = 0;  // MouseMove zum Vergleich (bleibt am Bildrand stehen, MouseDelta nicht)
};

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_platformtest.log");
    rlog::set_sink(&watch_log, nullptr);
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_platformtest: %d Bilder%s%s", opt.frames, opt.background ? ", Hintergrund" : "",
               opt.capture ? ", mit Captured" : "");

    bool ok = check_modes();

    pf::WindowConfig wc;
    wc.title = "restta platformtest";
    wc.activate = !opt.background;
    pf::Window window;
    if (!window.open(wc)) {
        rlog::error("Fenster: open fehlgeschlagen");
        rlog::close();
        return 1;
    }
    rlog::info("Raw Input: %s", g_raw_ready ? "registriert" : "FEHLT");
    if (!g_raw_ready) ok = false;

    std::vector<pf::CursorMode> phases = {pf::CursorMode::Normal, pf::CursorMode::Hidden};
    if (opt.capture) phases.push_back(pf::CursorMode::Captured);
    phases.push_back(pf::CursorMode::Normal);
    const int n_phases = static_cast<int>(phases.size());
    std::vector<PhaseStats> stats(phases.size());

    int phase = -1;
    int frame = 0;
    bool running = true;
    while (running && frame < opt.frames && window.pump()) {
        const int want = frame * n_phases / opt.frames;
        if (want != phase) {
            phase = want;
            window.set_cursor_mode(phases[phase]);
            const bool same = window.cursor_mode() == phases[phase];
            rlog::info("Phase %d: Cursormodus %s ab Bild %d%s", phase, mode_name(phases[phase]), frame,
                       same ? "" : ", cursor_mode() weicht ab");
            if (!same) ok = false;
        }
        PhaseStats& st = stats[phase];
        pf::Event e;
        while (window.poll_event(e)) {
            switch (e.type) {
            case pf::EventType::MouseDelta:
                ++st.deltas;
                st.sum_dx += e.dx;
                st.sum_dy += e.dy;
                if (opt.debug) rlog::info("MouseDelta %d %d", e.dx, e.dy);
                break;
            case pf::EventType::MouseMove: ++st.moves; break;
            case pf::EventType::KeyDown:
                if (e.key == pf::Key::Escape) running = false;
                break;
            case pf::EventType::Quit: running = false; break;
            default: break;
            }
        }
        // Farbe je Modus, damit man beim Probieren sieht, welche Phase läuft.
        const pf::CursorMode m = phases[phase];
        glClearColor(m == pf::CursorMode::Normal ? 0.1f : 0.0f, m == pf::CursorMode::Hidden ? 0.3f : 0.0f,
                     m == pf::CursorMode::Captured ? 0.4f : 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        window.swap();
        pf::sleep_ms(33);
        ++frame;
    }
    window.set_cursor_mode(pf::CursorMode::Normal);  // Zeiger und Beschränkung sicher zurück, auch nach Esc

    long long total = 0;
    for (int i = 0; i < n_phases; ++i) {
        const PhaseStats& st = stats[static_cast<size_t>(i)];
        total += st.deltas;
        rlog::info("Phase %d (%s): %d MouseDelta, Summe dx %lld dy %lld, %d MouseMove", i,
                   mode_name(phases[static_cast<size_t>(i)]), st.deltas, st.sum_dx, st.sum_dy, st.moves);
    }
    rlog::info("Ende nach %d Bildern, %lld MouseDelta, Ergebnis %s", frame, total, ok ? "ok" : "FEHLER");
    window.close();
    rlog::set_sink(nullptr, nullptr);
    rlog::close();
    return ok ? 0 : 1;
}
