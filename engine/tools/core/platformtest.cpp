// restta_platformtest: prüft die Plattform an echten, aber unsichtbaren Fenstern. Paket w2-plattform
// (Bildschirmmodi, Rohbewegung, Cursormodus) und seit w9-anzeige die Anzeige nach Handbuch 22 (Fenstermodi, Alt+Enter,
// Mausfang, Hintergrundmodus, unscharfe Ränder im GL-Teil). Log: exe_dir() + restta_platformtest.log.
//
// Aufruf: restta_platformtest [--frames N] [--background] [--capture] [--debug]
//   --frames N     Phasen der Cursormodi: nach N Bildern beenden (Vorgabe 300, etwa 10 s)
//   --background   automatische Läufe: auch die Phasen im unsichtbaren Fenster, dazu die Probe, dass ein
//                  Hintergrundfenster nie in den Vordergrund kommt
//   --capture      zusätzlich eine Phase Captured (Zeiger auf das Fenster beschränkt). Nur von Hand: im
//                  automatischen Lauf würde die Maus des Benutzers eingesperrt.
//   --debug        jedes MouseDelta einzeln ins Log
//
// Die Anzeige-Prüfungen nutzen nur unsichtbare Fenster: kein exklusives Vollbild (nur CDS_TEST), kein ClipCursor
// (das Fenster ist nie vorne), keine Eingaben außer Nachrichten an das eigene Fenster. Ausnahme ist die
// Hintergrundprobe: ein sichtbares Fenster ohne Aktivierung ganz hinten, nur mit --background.
// Exit 0, wenn alle Prüfungen gelingen.
#include "app/display_control.h"
#include "core/debug_commands.h"
#include "core/log.h"
#include "platform/gl.h"
#include "platform/platform.h"
#include "render/border_blur.h"
#include "render/renderer.h"
#include "tools/tool_window.h"

#ifndef _WIN32
#include <SDL.h>
#endif

#include <algorithm>
#include <array>
#include <cstdlib>
#include <cstring>
#include <string>
#include <tuple>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace render = restta::render;
namespace tools = restta::tools;
#ifdef _WIN32  // only the window checks of Windows use these
namespace app = restta::app;
namespace cfg = restta::config;
namespace dbg = restta::debug;
#endif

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
        if (!std::strcmp(a, "--frames") && i + 1 < argc)
            o.frames = std::atoi(argv[++i]);
        else if (!std::strcmp(a, "--background"))
            o.background = true;
        else if (!std::strcmp(a, "--capture"))
            o.capture = true;
        else if (!std::strcmp(a, "--debug"))
            o.debug = true;
        else
            rlog::warn("Unbekanntes Argument: %s", a);
    }
    if (o.frames < 1) o.frames = 1;
    return o;
}

// Prüfzähler und Meldungen des Backends aus dem Log (watch_log).
struct Probe {
    int checks = 0;
    int failed = 0;
    bool raw_ready = false;
    int tested_modes = 0;

    void check(bool pass, const char* what) {
        ++checks;
        if (pass) {
            rlog::info("ok: %s", what);
        } else {
            ++failed;
            rlog::error("FEHLER: %s", what);
        }
    }
};

const char* mode_name(pf::CursorMode m) {
    switch (m) {
        case pf::CursorMode::Normal:
            return "Normal";
        case pf::CursorMode::Hidden:
            return "Hidden";
        case pf::CursorMode::Captured:
            return "Captured";
    }
    return "?";
}

// Erkennt Meldungen des Backends über die Log-Senke; die Plattformschicht meldet die Registrierung der Rohbewegung
// und den nur geprüften Vollbildmodus sonst nirgends nach außen.
// user: der Probe des Laufs.
void watch_log(rlog::Level level, const char* text, void* user) {
    if (level != rlog::Level::Info) return;
    Probe& p = *static_cast<Probe*>(user);
    if (std::strncmp(text, "Rohbewegung: bereit", 19) == 0) p.raw_ready = true;
    if (std::strstr(text, "nur geprüft, Fenster unsichtbar")) ++p.tested_modes;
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

// Ereignisse eines Bildes in st zählen; false nach Esc oder Quit.
bool poll_phase(pf::Window& window, PhaseStats& st, bool debug) {
    bool running = true;
    pf::Event e;
    while (window.poll_event(e)) {
        switch (e.type) {
            case pf::EventType::MouseDelta:
                ++st.deltas;
                st.sum_dx += e.dx;
                st.sum_dy += e.dy;
                if (debug) rlog::info("MouseDelta %d %d", e.dx, e.dy);
                break;
            case pf::EventType::MouseMove:
                ++st.moves;
                break;
            case pf::EventType::KeyDown:
                if (e.key == pf::Key::Escape) running = false;
                break;
            case pf::EventType::Quit:
                running = false;
                break;
            default:
                break;
        }
    }
    return running;
}

// Farbe je Modus, damit man beim Probieren sieht, welche Phase läuft.
void clear_for_mode(pf::CursorMode m) {
    glClearColor(m == pf::CursorMode::Normal ? 0.1f : 0.0f, m == pf::CursorMode::Hidden ? 0.3f : 0.0f,
                 m == pf::CursorMode::Captured ? 0.4f : 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}

// Cursormodus der Phase ab Bild frame setzen; false, wenn cursor_mode() abweicht.
bool enter_phase(pf::Window& window, pf::CursorMode mode, int phase, int frame) {
    window.set_cursor_mode(mode);
    const bool same = window.cursor_mode() == mode;
    rlog::info("Phase %d: Cursormodus %s ab Bild %d%s", phase, mode_name(mode), frame,
               same ? "" : ", cursor_mode() weicht ab");
    return same;
}

std::vector<pf::CursorMode> cursor_modes(const Options& opt) {
    std::vector<pf::CursorMode> phases = {pf::CursorMode::Normal, pf::CursorMode::Hidden};
    if (opt.capture) phases.push_back(pf::CursorMode::Captured);
    phases.push_back(pf::CursorMode::Normal);
    return phases;
}

void log_phases(const std::vector<pf::CursorMode>& phases, const std::vector<PhaseStats>& stats, int frames) {
    long long total = 0;
    for (size_t i = 0; i < phases.size(); ++i) {
        const PhaseStats& st = stats[i];
        total += st.deltas;
        rlog::info("Phase %d (%s): %d MouseDelta, Summe dx %lld dy %lld, %d MouseMove", static_cast<int>(i),
                   mode_name(phases[i]), st.deltas, st.sum_dx, st.sum_dy, st.moves);
    }
    rlog::info("Phasen Ende nach %d Bildern, %lld MouseDelta", frames, total);
}

bool cursor_phases(const Options& opt, const Probe& p) {
    pf::WindowConfig wc;
    wc.title = "restta platformtest";
    wc.activate = !opt.background;
    wc.visible = !opt.background;
    pf::Window window;
    if (!window.open(wc)) {
        rlog::error("Fenster: open fehlgeschlagen");
        return false;
    }
    bool ok = p.raw_ready;
    rlog::info("Raw Input: %s", p.raw_ready ? "registriert" : "FEHLT");

    const std::vector<pf::CursorMode> phases = cursor_modes(opt);
    const int n_phases = static_cast<int>(phases.size());
    std::vector<PhaseStats> stats(phases.size());
    int phase = -1;
    int frame = 0;
    bool running = true;
    while (running && frame < opt.frames && window.pump()) {
        const int want = frame * n_phases / opt.frames;
        if (want != phase) {
            phase = want;
            if (!enter_phase(window, phases[static_cast<size_t>(phase)], phase, frame)) ok = false;
        }
        running = poll_phase(window, stats[static_cast<size_t>(phase)], opt.debug);
        clear_for_mode(phases[static_cast<size_t>(phase)]);
        window.swap();
        pf::sleep_ms(33);
        ++frame;
    }
    window.set_cursor_mode(pf::CursorMode::Normal);  // Zeiger und Beschränkung sicher zurück, auch nach Esc
    log_phases(phases, stats, frame);
    return ok;
}

std::vector<pf::Event> drain(pf::Window& w) {
    std::vector<pf::Event> out;
    pf::Event e;
    while (w.poll_event(e)) out.push_back(e);
    return out;
}

#ifdef _WIN32
int count(const std::vector<pf::Event>& events, pf::EventType type) {
    return static_cast<int>(
        std::count_if(events.begin(), events.end(), [type](const pf::Event& e) { return e.type == type; }));
}
#endif

struct WindowSize {
    int width = 0, height = 0;
};

// Activate: wie ein Fenster im Vordergrund; Background: Hintergrundmodus (nie aktiviert).
enum class Focus { Activate, Background };

// Unsichtbares Fenster; Ereignisse vom Anlegen sind schon abgeholt.
bool open_hidden(Probe& p, pf::Window& w, WindowSize size, Focus focus = Focus::Activate) {
    pf::WindowConfig wc;
    wc.title = "restta anzeigeprobe";
    wc.width = size.width;
    wc.height = size.height;
    wc.activate = focus == Focus::Activate;
    wc.visible = false;
    if (!w.open(wc)) {
        p.check(false, "unsichtbares Fenster öffnen");
        return false;
    }
    w.pump();
    drain(w);
    return true;
}

#ifdef _WIN32

// Das Fenster der Plattform in diesem Thread (Klasse "restta"); platform::Window gibt seinen HWND nicht heraus.
HWND own_window() {
    HWND found = nullptr;
    EnumThreadWindows(
        GetCurrentThreadId(),
        [](HWND h, LPARAM p) -> BOOL {
            wchar_t name[32] = {};
            GetClassNameW(h, name, 32);
            if (lstrcmpW(name, L"restta") != 0) return TRUE;
            *reinterpret_cast<HWND*>(p) = h;
            return FALSE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found;
}

constexpr LPARAM kEnterScan = static_cast<LPARAM>(0x1C) << 16;
constexpr LPARAM kAlt = static_cast<LPARAM>(1) << 29;
constexpr LPARAM kRepeat = static_cast<LPARAM>(1) << 30;

void alt_enter(HWND h) {
    SendMessageW(h, WM_SYSKEYDOWN, VK_RETURN, kEnterScan | kAlt);
    SendMessageW(h, WM_SYSCHAR, VK_RETURN, kEnterScan | kAlt);
    SendMessageW(h, WM_SYSKEYUP, VK_RETURN, kEnterScan | kAlt);
}

DEVMODEA current_mode() {
    DEVMODEA dm = {};
    dm.dmSize = sizeof dm;
    EnumDisplaySettingsA(nullptr, ENUM_CURRENT_SETTINGS, &dm);
    return dm;
}

bool same_mode(const DEVMODEA& a, const DEVMODEA& b) {
    return a.dmPelsWidth == b.dmPelsWidth && a.dmPelsHeight == b.dmPelsHeight &&
           a.dmDisplayFrequency == b.dmDisplayFrequency && a.dmBitsPerPel == b.dmBitsPerPel;
}

bool client_is(HWND h, int width, int height) {
    RECT c = {};
    GetClientRect(h, &c);
    return c.right == width && c.bottom == height;
}

// Pflichtfall 3: Fenster und randlos am unsichtbaren Fenster, exklusiv nur geprüft.
void check_window_modes(Probe& p) {
    {
        pf::Window w;
        if (!open_hidden(p, w, {800, 600})) return;
        HWND h = own_window();
        p.check(h != nullptr, "eigenes Fenster gefunden");
        if (!h) return;
        const DWORD style = static_cast<DWORD>(GetWindowLongW(h, GWL_STYLE));
        p.check((style & WS_OVERLAPPEDWINDOW) == WS_OVERLAPPEDWINDOW, "Fenster: WS_OVERLAPPEDWINDOW");
        p.check(client_is(h, 800, 600), "Fenster: Zeichenfläche 800x600");
        MINMAXINFO mm = {};
        SendMessageW(h, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&mm));
        p.check(mm.ptMaxTrackSize.x == 16384 && mm.ptMaxTrackSize.y == 16384, "Größengrenze 16384");

        RECT before = {};
        GetWindowRect(h, &before);
        const DEVMODEA desktop = current_mode();
        MONITORINFO mi = {};
        mi.cbSize = sizeof mi;
        GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi);

        p.check(w.set_window_mode(pf::WindowMode::Borderless), "randlos: gewechselt");
        p.check(w.window_mode() == pf::WindowMode::Borderless && w.fullscreen(), "randlos: gemeldet");
        RECT r = {};
        GetWindowRect(h, &r);
        const DWORD popup = static_cast<DWORD>(GetWindowLongW(h, GWL_STYLE));
        p.check((popup & WS_POPUP) != 0 && (popup & WS_CAPTION) != WS_CAPTION, "randlos: WS_POPUP ohne Titel");
        p.check(EqualRect(&r, &mi.rcMonitor) != 0, "randlos: deckt den Monitor des Fensters");
        p.check(!IsWindowVisible(h), "randlos: bleibt unsichtbar");
        int cw = 0, ch = 0;
        w.size(cw, ch);
        p.check(cw == mi.rcMonitor.right - mi.rcMonitor.left && ch == mi.rcMonitor.bottom - mi.rcMonitor.top,
                "randlos: size() ist die Monitorgröße");

        p.check(w.set_window_mode(pf::WindowMode::Windowed), "zurück ins Fenster");
        GetWindowRect(h, &r);
        p.check(EqualRect(&r, &before) != 0 && client_is(h, 800, 600), "Fenster: alte Lage und Zeichenfläche");
        p.check((GetWindowLongW(h, GWL_STYLE) & WS_CAPTION) == WS_CAPTION, "Fenster: wieder mit Titelleiste");
        p.check(!IsWindowVisible(h), "Fenster: bleibt unsichtbar");
        p.check(!w.set_window_mode(pf::WindowMode::Windowed), "gleicher Modus: nichts geändert");

        const int tested = p.tested_modes;
        p.check(w.set_window_mode(pf::WindowMode::Fullscreen), "exklusiv: gewechselt (nur geprüft)");
        p.check(w.window_mode() == pf::WindowMode::Fullscreen && p.tested_modes == tested + 1,
                "exklusiv: nächster Modus mit CDS_TEST");
        p.check(same_mode(desktop, current_mode()), "exklusiv: Bildschirm nicht umgestellt");
        p.check(w.set_window_mode(pf::WindowMode::Windowed) && client_is(h, 800, 600), "exklusiv zurück ins Fenster");
    }
    {
        pf::Window big;
        if (!open_hidden(p, big, {3000, 2000})) return;
        p.check(client_is(own_window(), 3000, 2000), "Fenster größer als der Bildschirm (Aufnahmen)");
    }
    {
        pf::Window back;
        if (!open_hidden(p, back, {640, 480}, Focus::Background)) return;
        p.check(!back.set_window_mode(pf::WindowMode::Borderless) && !back.set_fullscreen(true) &&
                    back.window_mode() == pf::WindowMode::Windowed,
                "Hintergrundmodus: nie Vollbild");
    }
}

// Pflichtfall 4: Alt+Enter als Folge von Nachrichten.
void check_alt_enter(Probe& p) {
    {
        pf::Window w;
        if (!open_hidden(p, w, {320, 240})) return;
        HWND h = own_window();
        SendMessageW(h, WM_SYSKEYDOWN, VK_RETURN, kEnterScan | kAlt);
        std::vector<pf::Event> e = drain(w);
        p.check(e.size() == 1 && e[0].type == pf::EventType::DisplayToggle, "Alt+Enter: genau ein DisplayToggle");
        SendMessageW(h, WM_SYSKEYDOWN, VK_RETURN, kEnterScan | kAlt | kRepeat);
        p.check(drain(w).empty(), "Alt+Enter gehalten: kein zweites Umschalten");
        p.check(SendMessageW(h, WM_SYSCHAR, VK_RETURN, kEnterScan | kAlt) == 0 && drain(w).empty(),
                "WM_SYSCHAR mit Enter verschluckt");
        // Alt zuerst losgelassen: Wiederholung und Loslassen des Enter kommen nicht an.
        SendMessageW(h, WM_KEYDOWN, VK_RETURN, kEnterScan | kRepeat);
        SendMessageW(h, WM_KEYUP, VK_RETURN, kEnterScan);
        p.check(drain(w).empty() && !w.input().down(pf::Key::Enter), "Enter von Alt+Enter ist keine Taste");
        SendMessageW(h, WM_KEYDOWN, VK_RETURN, kEnterScan);
        e = drain(w);
        p.check(e.size() == 1 && e[0].type == pf::EventType::KeyDown && e[0].key == pf::Key::Enter,
                "Enter allein bleibt eine Taste");
        SendMessageW(h, WM_KEYUP, VK_RETURN, kEnterScan);
        p.check(count(drain(w), pf::EventType::KeyUp) == 1, "Enter allein: Loslassen kommt an");
    }
    {
        pf::Window back;
        if (!open_hidden(p, back, {320, 240}, Focus::Background)) return;
        alt_enter(own_window());
        p.check(drain(back).empty(), "Hintergrundmodus: Alt+Enter wirkungslos");
    }
}

// Pflichtfälle 5 und 7: Freigaben des Mausfangs und Eingaben als Nachrichten.
void check_capture_messages(Probe& p) {
    pf::Window w;
    if (!open_hidden(p, w, {640, 480})) return;
    HWND h = own_window();
    SendMessageW(h, WM_SETFOCUS, 0, 0);
    drain(w);
    const int area[4] = {10, 10, 100, 50};
    w.set_mouse_clip(area);
    RECT clip = {}, client = {};
    GetClipCursor(&clip);
    GetClientRect(h, &client);
    MapWindowPoints(h, nullptr, reinterpret_cast<POINT*>(&client), 2);
    const RECT wanted = {client.left + 10, client.top + 10, client.left + 110, client.top + 60};
    p.check(!EqualRect(&clip, &wanted), "unsichtbares Fenster fängt die Maus nie (nicht im Vordergrund)");
    w.set_mouse_clip(nullptr);

    SendMessageW(h, WM_ENTERSIZEMOVE, 0, 0);
    p.check(count(drain(w), pf::EventType::FocusLost) == 1, "Fenster ziehen (WM_ENTERSIZEMOVE): FocusLost");
    SendMessageW(h, WM_EXITSIZEMOVE, 0, 0);
    p.check(count(drain(w), pf::EventType::FocusGained) == 1, "nach dem Ziehen: FocusGained");
    SendMessageW(h, WM_SIZE, SIZE_MINIMIZED, 0);
    p.check(count(drain(w), pf::EventType::FocusLost) == 1, "Minimieren: FocusLost");

    SendMessageW(h, WM_KEYDOWN, 'W', static_cast<LPARAM>(0x11) << 16);
    SendMessageW(h, WM_SYSKEYDOWN, VK_MENU, (static_cast<LPARAM>(0x38) << 16) | kAlt);
    p.check(w.input().down(pf::Key::W) && w.input().down(pf::Key::LeftAlt), "W und Alt gedrückt");
    SendMessageW(h, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
    std::vector<pf::Event> e = drain(w);
    const auto wheel =
        std::find_if(e.begin(), e.end(), [](const pf::Event& x) { return x.type == pf::EventType::MouseWheel; });
    p.check(wheel != e.end() && wheel->wheel == 1, "Mausrad: eine Raste");
    SendMessageW(h, WM_ACTIVATE, WA_INACTIVE, 0);
    SendMessageW(h, WM_KILLFOCUS, 0, 0);
    p.check(count(drain(w), pf::EventType::FocusLost) == 1, "Alt+Tab (WA_INACTIVE, WM_KILLFOCUS): FocusLost");
    p.check(!w.input().down(pf::Key::W) && !w.input().down(pf::Key::LeftAlt), "Fokusverlust: alle Tasten los");
}

// Ereignisse des Fensters an control; liefert die Zahl der verbrauchten.
int pump_to(pf::Window& w, app::DisplayControl& control) {
    int consumed = 0;
    for (const pf::Event& e : drain(w)) consumed += control.on_event(e) ? 1 : 0;
    return consumed;
}

// Debug-Befehl "display ..." über die Registry; Ausgabezeilen mit Zeilenende, "FEHLER ..." bei einem Fehler.
std::string display_command(dbg::Registry& reg, std::string_view line) {
    dbg::Output out;
    const dbg::Handler* handler = reg.find("display");
    if (!handler) return std::string("fehlt");
    const auto parsed = dbg::parse_line(line);
    const dbg::Outcome result = (*handler)(parsed->args, out);
    std::string text = result.kind() == dbg::Outcome::Kind::Done ? "" : "FEHLER " + result.message() + "\n";
    for (const std::string& l : out.lines()) text += l + "\n";
    return text;
}

// Alt+Enter schaltet und speichert (in saved), Fang scharf und frei, Debug "display".
void check_display_toggle(Probe& p, pf::Window& w, HWND h, std::vector<cfg::DisplaySettings>& saved) {
    app::DisplayControl::Links links;
    links.window = &w;
    links.save = [&saved](const cfg::DisplaySettings& d) { saved.push_back(d); };
    app::DisplayControl control(links);
    dbg::Registry reg;
    control.register_debug(reg);
    const cfg::DisplaySettings settings;
    const app::CommandLine cl;
    control.apply_start(settings, cl);
    render::Display display;
    display.set_window_size(800, 600);
    control.attach_display(display);
    p.check(w.window_mode() == pf::WindowMode::Windowed, "Start mit Mode=window");

    alt_enter(h);
    p.check(pump_to(w, control) >= 1 && w.window_mode() == pf::WindowMode::Borderless,
            "Alt+Enter: Fenster -> randlos (FullscreenMode)");
    p.check(saved.size() == 1 && saved[0].mode == cfg::ScreenMode::Borderless, "Alt+Enter speichert Mode");
    alt_enter(h);
    pump_to(w, control);
    p.check(w.window_mode() == pf::WindowMode::Windowed && client_is(h, 800, 600), "Alt+Enter: zurück mit alter Größe");
    p.check(saved.size() == 2 && saved[1].mode == cfg::ScreenMode::Window, "Rückweg gespeichert");

    // Mausfang im Fenster: erst nach Klick, im Menü frei, nach Fokusverlust entschärft.
    display.set_window_size(800, 600);
    SendMessageW(h, WM_SETFOCUS, 0, 0);
    pump_to(w, control);
    control.frame(true, display.viewport());
    p.check(display_command(reg, "display").find("scharf nein, aktiv nein") != std::string::npos,
            "Fang: vor dem Klick frei");
    SendMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(400, 300));
    SendMessageW(h, WM_LBUTTONUP, 0, MAKELPARAM(400, 300));
    pump_to(w, control);
    control.frame(true, display.viewport());
    const std::string armed = display_command(reg, "display");
    rlog::info("display:\n%s", armed.c_str());
    p.check(armed.find("scharf ja, aktiv ja") != std::string::npos, "Fang: nach Klick ins Bild");
    SendMessageW(h, WM_ENTERSIZEMOVE, 0, 0);
    SendMessageW(h, WM_EXITSIZEMOVE, 0, 0);
    pump_to(w, control);
    control.frame(true, display.viewport());
    p.check(display_command(reg, "display").find("scharf nein, aktiv nein") != std::string::npos,
            "Fang: nach dem Ziehen entschärft");
    p.check(display_command(reg, "display shot x.png").rfind("FEHLER", 0) == 0, "display shot ohne Verbindung");
    control.set_window_shot([](std::string_view path) { return std::optional<std::string>(std::string(path)); });
    p.check(display_command(reg, "display shot x.png") == "fenster -> x.png\n", "display shot mit Verbindung");
}

// FullscreenMode = fullscreen: exklusiv, am unsichtbaren Fenster nur geprüft; desktop: Modus vor der Probe.
void check_display_exclusive(Probe& p, pf::Window& w, HWND h, const DEVMODEA& desktop) {
    app::DisplayControl::Links links;
    links.window = &w;
    app::DisplayControl control(links);
    cfg::DisplaySettings settings;
    settings.fullscreen_mode = cfg::ScreenMode::Fullscreen;
    control.apply_start(settings, app::CommandLine{});
    const int tested = p.tested_modes;
    alt_enter(h);
    pump_to(w, control);
    p.check(w.window_mode() == pf::WindowMode::Fullscreen && p.tested_modes == tested + 1 &&
                same_mode(desktop, current_mode()),
            "Alt+Enter mit FullscreenMode=fullscreen: exklusiv nur geprüft");
    alt_enter(h);
    pump_to(w, control);
    p.check(w.window_mode() == pf::WindowMode::Windowed, "und zurück ins Fenster");
}

// --mode borderless gilt für den Lauf, im Hintergrund nie.
void check_display_mode_argument(Probe& p, pf::Window& w, std::vector<cfg::DisplaySettings>& saved) {
    app::DisplayControl::Links links;
    links.window = &w;
    app::CommandLine cl;
    cl.mode = cfg::ScreenMode::Borderless;
    {
        app::DisplayControl control(links);
        control.apply_start(cfg::DisplaySettings{}, cl);
        p.check(w.window_mode() == pf::WindowMode::Borderless, "--mode borderless beim Start");
        w.set_window_mode(pf::WindowMode::Windowed);
    }
    links.background = true;
    const size_t before = saved.size();
    links.save = [&saved](const cfg::DisplaySettings& d) { saved.push_back(d); };
    app::DisplayControl control(links);
    control.apply_start(cfg::DisplaySettings{}, cl);
    p.check(w.window_mode() == pf::WindowMode::Windowed, "Hintergrund: --mode ohne Wirkung");
    pf::Event toggle;
    toggle.type = pf::EventType::DisplayToggle;
    p.check(control.on_event(toggle) && w.window_mode() == pf::WindowMode::Windowed && saved.size() == before,
            "Hintergrund: Alt+Enter verbraucht, ohne Wirkung");
}

// DisplayControl am unsichtbaren Fenster: Alt+Enter schaltet und speichert, Fang scharf und frei, Debug "display".
void check_display_control(Probe& p) {
    pf::Window w;
    if (!open_hidden(p, w, {800, 600})) return;
    HWND h = own_window();
    const DEVMODEA desktop = current_mode();
    std::vector<cfg::DisplaySettings> saved;
    check_display_toggle(p, w, h, saved);
    check_display_exclusive(p, w, h, desktop);
    check_display_mode_argument(p, w, saved);
}

// Pflichtfall 10: Ein sichtbares Hintergrundfenster liegt ohne Aktivierung ganz hinten, der Vordergrund gehört in
// keiner Probe diesem Prozess.
void check_background_window(Probe& p) {
    pf::WindowConfig wc;
    wc.title = "restta hintergrundprobe";
    wc.width = 320;
    wc.height = 240;
    wc.activate = false;
    pf::Window w;
    if (!w.open(wc)) {
        p.check(false, "Hintergrundfenster öffnen");
        return;
    }
    bool ours = false;
    for (int i = 0; i < 20; ++i) {
        w.pump();
        DWORD pid = 0;
        GetWindowThreadProcessId(GetForegroundWindow(), &pid);
        ours = ours || pid == GetCurrentProcessId();
        pf::sleep_ms(20);
    }
    p.check(!ours, "Hintergrundfenster: Vordergrund gehört nie dem Testprozess");
    p.check(IsWindowVisible(own_window()) != 0, "Hintergrundfenster: sichtbar angelegt (ganz hinten)");
    // Handbuch 18 (#3753): außerhalb aller Bildschirme, ein Klick auf die Taskleiste (SC_RESTORE) holt es, WM_CLOSE
    // schickt es wieder weg (kein Quit), erst das nächste WM_CLOSE auf das unsichtbare Fenster beendet den Lauf.
    const HWND h = own_window();
    const auto on_screen = [h] { return MonitorFromWindow(h, MONITOR_DEFAULTTONULL) != nullptr; };
    p.check(!on_screen(), "Hintergrundfenster: außerhalb aller Bildschirme");
    SendMessageW(h, WM_SYSCOMMAND, SC_RESTORE, 0);
    p.check(on_screen(), "Hintergrundfenster: Klick auf die Taskleiste holt es auf den Bildschirm");
    SendMessageW(h, WM_CLOSE, 0, 0);
    w.pump();
    p.check(!on_screen() && count(drain(w), pf::EventType::Quit) == 0,
            "Hintergrundfenster: WM_CLOSE schickt es wieder weg");
    SendMessageW(h, WM_CLOSE, 0, 0);
    w.pump();
    p.check(count(drain(w), pf::EventType::Quit) == 1,
            "Hintergrundfenster: WM_CLOSE auf das unsichtbare Fenster beendet");
}

#endif  // _WIN32

#ifndef _WIN32

void push_key(SDL_Scancode scancode, SDL_Keycode sym, Uint32 type, int modifiers = KMOD_NONE) {
    SDL_Event e = {};
    e.type = type;
    e.key.keysym.scancode = scancode;
    e.key.keysym.sym = sym;
    e.key.keysym.mod = static_cast<Uint16>(modifiers);
    SDL_PushEvent(&e);
}

void push_motion(int dx, int dy) {
    SDL_Event e = {};
    e.type = SDL_MOUSEMOTION;
    e.motion.x = 100;
    e.motion.y = 50;
    e.motion.xrel = dx;
    e.motion.yrel = dy;
    SDL_PushEvent(&e);
}

void push_button(Uint32 type) {
    SDL_Event e = {};
    e.type = type;
    e.button.button = SDL_BUTTON_RIGHT;
    SDL_PushEvent(&e);
}

void push_wheel(int notches) {
    SDL_Event e = {};
    e.type = SDL_MOUSEWHEEL;
    e.wheel.y = notches;
#if SDL_VERSION_ATLEAST(2, 0, 18)
    e.wheel.preciseY = static_cast<float>(notches);
#endif
    SDL_PushEvent(&e);
}

// What the system sends is what the game gets, in the same order. Keys by position: the key right of L types an
// umlaut on a German keyboard and stays Semicolon. Without typed text: SDL_PushEvent of sdl2-compat crashes on it.
void check_event_order(Probe& p, pf::Window& w) {
    using Type = pf::EventType;
    push_key(SDL_SCANCODE_SEMICOLON, 0xF6, SDL_KEYDOWN);
    push_motion(3, -2);
    push_key(SDL_SCANCODE_RCTRL, SDLK_RCTRL, SDL_KEYDOWN);
    push_button(SDL_MOUSEBUTTONDOWN);
    push_key(SDL_SCANCODE_SEMICOLON, 0xF6, SDL_KEYUP);
    push_button(SDL_MOUSEBUTTONUP);
    push_wheel(-2);
    w.pump();
    const std::vector<pf::Event> e = drain(w);
    const std::vector<Type> want = {Type::KeyDown,   Type::MouseMove, Type::MouseDelta, Type::KeyDown,
                                    Type::MouseDown, Type::KeyUp,     Type::MouseUp,    Type::MouseWheel};
    const bool same = std::equal(e.begin(), e.end(), want.begin(), want.end(),
                                 [](const pf::Event& got, Type type) { return got.type == type; });
    p.check(same, "Ereignisse: alle da, in der Reihenfolge des Systems");
    if (!same) {
        for (const pf::Event& got : e) rlog::info("  Ereignis %d", static_cast<int>(got.type));
        return;
    }
    p.check(e[0].key == pf::Key::Semicolon && e[3].key == pf::Key::RightCtrl, "Tasten nach ihrer Lage");
    p.check(e[2].dx == 3 && e[2].dy == -2, "Rohbewegung wie gemeldet");
    p.check(e[4].button == pf::MouseRight && e[6].button == pf::MouseRight, "rechte Maustaste");
    p.check(e[7].wheel == -2, "Mausrad: zwei Rasten");
    p.check(w.input().down(pf::Key::RightCtrl) && !w.input().down(pf::Key::Semicolon), "gehaltene Tasten");
}

void check_alt_enter(Probe& p, pf::Window& w) {
    push_key(SDL_SCANCODE_RETURN, SDLK_RETURN, SDL_KEYDOWN, KMOD_LALT);
    push_key(SDL_SCANCODE_RETURN, SDLK_RETURN, SDL_KEYUP);
    w.pump();
    const std::vector<pf::Event> e = drain(w);
    p.check(e.size() == 1 && e[0].type == pf::EventType::DisplayToggle, "Alt+Enter: genau ein DisplayToggle");
}

void check_focus_and_quit(Probe& p, pf::Window& w) {
    SDL_Event lost = {};
    lost.type = SDL_WINDOWEVENT;
    lost.window.event = SDL_WINDOWEVENT_FOCUS_LOST;
    SDL_PushEvent(&lost);
    w.pump();
    p.check(!w.input().down(pf::Key::RightCtrl), "Fokus weg: nichts bleibt gehalten");
    drain(w);
    SDL_Event quit = {};
    quit.type = SDL_QUIT;
    SDL_PushEvent(&quit);
    const bool open = w.pump();
    const std::vector<pf::Event> e = drain(w);
    p.check(!open && e.size() == 1 && e[0].type == pf::EventType::Quit, "Schließen: ein Quit");
    p.check(!w.pump() && drain(w).empty(), "nach Quit bleibt es dabei");
}

// RST-7955: the way from SDL through anvil to the events of the engine, in a hidden window.
void check_events(Probe& p) {
    pf::Window w;
    if (!open_hidden(p, w, {800, 600})) return;
    int width = 0, height = 0;
    w.size(width, height);
    p.check(width == 800 && height == 600, "unsichtbares Fenster: genau die verlangten Pixel");
    check_event_order(p, w);
    check_alt_enter(p, w);
    check_focus_and_quit(p, w);
}

#endif  // !_WIN32

// Synthetisches Bild 640x480: linke Hälfte oben grün, unten blau, rechte Hälfte rot.
constexpr render::Argb kRed = 0xffc00000u, kGreen = 0xff00c000u, kBlue = 0xff0000c0u;

void draw_scene(render::Renderer& r) {
    r.begin_frame();
    tools::clear_colour_depth(r, kRed);
    const float z = 1.0f;  // Tiefe über die Standardansicht; die Probe zeichnet nur flache Flächen
    const float w = static_cast<float>(r.display().logical_width());
    const float h = static_cast<float>(r.display().logical_height());
    const auto quad = [&](float x0, float y0, float x1, float y1, render::Argb colour) {
        render::PolyVertex v[4];
        const float xy[4][2] = {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
        for (int i = 0; i < 4; ++i) {
            v[i].pos = restta::vec3{xy[i][0], xy[i][1], z};
            v[i].colour = colour;
        }
        r.submit_screen_polygon(v, render::kNoTexture);
    };
    quad(0, 0, w * 0.5f, h * 0.5f, kGreen);
    quad(0, h * 0.5f, w * 0.5f, h, kBlue);
    r.end_frame();
}

// want: Rot, Grün, Blau.
bool near_colour(render::Argb got, const std::array<int, 3>& want, int tolerance) {
    return std::abs(render::argb_r(got) - want[0]) <= tolerance &&
           std::abs(render::argb_g(got) - want[1]) <= tolerance && std::abs(render::argb_b(got) - want[2]) <= tolerance;
}

// Referenz auf der CPU aus demselben Bild wie draw_scene.
render::BlurGrid blur_reference() {
    std::vector<uint8_t> picture(640 * 480 * 4, 255);
    for (int y = 0; y < 480; ++y)
        for (int x = 0; x < 640; ++x) {
            const render::Argb c = x >= 320 ? kRed : y < 240 ? kGreen : kBlue;
            uint8_t* px = &picture[(static_cast<size_t>(y) * 640 + static_cast<size_t>(x)) * 4];
            px[0] = render::argb_r(c);
            px[1] = render::argb_g(c);
            px[2] = render::argb_b(c);
        }
    render::BlurGrid grid;
    render::blur_downsample(picture.data(), render::PixelSize{640, 480}, 640 * 4, grid);
    return grid;
}

// Unscharfe Ränder 1280x720 gegen die Rechnung ohne GL.
void check_blurred_borders(Probe& p, render::Renderer& r, const render::BlurGrid& grid) {
    draw_scene(r);
    p.check(r.display().viewport() == (render::DisplayRect{160, 0, 960, 720}), "1280x720: Bild 960x720 ab x = 160");
    p.check(r.read_pixel(170, 100) == kGreen && r.read_pixel(170, 600) == kBlue && r.read_pixel(1000, 360) == kRed,
            "Bildinhalt unverändert");
    const int probes[][2] = {{20, 100}, {20, 600}, {1260, 360}, {100, 360}, {1140, 50}};
    bool match = true;
    for (const auto& at : probes) {
        const render::Argb got = r.read_pixel(at[0], at[1]);
        const auto want = render::blur_sample(grid, render::PixelSize{1280, 720}, at[0], at[1]);
        rlog::info("Rand (%d,%d): %u,%u,%u, Rechnung %u,%u,%u", at[0], at[1], unsigned(render::argb_r(got)),
                   unsigned(render::argb_g(got)), unsigned(render::argb_b(got)), unsigned(want[0]), unsigned(want[1]),
                   unsigned(want[2]));
        match = match && near_colour(got, {want[0], want[1], want[2]}, 6);
    }
    p.check(match, "unscharfer Rand wie die Rechnung ohne GL (Toleranz 6)");
    p.check(near_colour(r.read_pixel(20, 100), {0, 96, 0}, 8), "Rand links oben: halbes Grün");
    p.check(near_colour(r.read_pixel(20, 600), {0, 0, 96}, 8), "Rand links unten: halbes Blau (nicht gespiegelt)");
    p.check(near_colour(r.read_pixel(1260, 360), {96, 0, 0}, 8), "Rand rechts: halbes Rot");
    p.check(r.read_pixel(160, 100) == kGreen && r.read_pixel(159, 100) != kGreen, "Bildkante genau bei x = 160");
}

void check_black_borders(Probe& p, render::Renderer& r) {
    render::DisplayOptions black;
    black.borders = render::Borders::Black;
    r.display().set_options(black);
    draw_scene(r);
    p.check(r.read_pixel(20, 100) == 0xff000000u && r.read_pixel(159, 100) == 0xff000000u &&
                r.read_pixel(1120, 360) == 0xff000000u && r.read_pixel(160, 100) == kGreen &&
                r.read_pixel(1119, 360) == kRed,
            "Borders=black: Ränder schwarz, Bildkanten genau");
    int ww = 0, wh = 0;
    const std::vector<uint8_t> rgb = r.read_window_rgb(ww, wh);
    p.check(ww == 1280 && wh == 720 && rgb.size() == 1280u * 720u * 3u && rgb[(360u * 1280u + 20u) * 3u] == 0,
            "read_window_rgb liefert das ganze Fenster");
}

// Neu gerechnet wird nur alle kInterval Bilder; Zeit je Neuberechnung messen.
void check_border_interval(Probe& p, pf::Window& w, render::Renderer& r) {
    r.set_logical_size(640, 480);
    const uint32_t start = r.border_stats().updates;
    const double t0 = pf::now_seconds();
    constexpr int kFrames = 240;
    for (int i = 0; i < kFrames; ++i) {
        draw_scene(r);
        glFinish();
        w.swap();
    }
    const double per_frame = (pf::now_seconds() - t0) * 1000.0 / kFrames;
    const uint32_t updates = r.border_stats().updates - start;
    p.check(updates >= kFrames / 4 && updates <= kFrames / 4 + 1, "Neuberechnung jedes vierte Bild");
    rlog::info("Ränder 1280x720: %.3f ms je Neuberechnung, %.3f ms je Bild gesamt (%u Neuberechnungen)",
               r.border_stats().average_ms, per_frame, updates);
}

// Pflichtfall 6: Bildkante und Ränder aus dem eigenen Bildspeicher, gegen die Rechnung ohne GL.
void check_borders_gl(Probe& p) {
    pf::Window w;
    if (!open_hidden(p, w, {1280, 720})) return;
    render::Renderer r;
    if (const auto st = r.init(w); !st) {
        p.check(false, "Renderer für die Randprobe");
        return;
    }
    const render::BlurGrid grid = blur_reference();
    check_blurred_borders(p, r, grid);
    w.swap();
    check_black_borders(p, r);
    w.swap();

    // Einsatz in Fenstergröße: keine Ränder, kein Rechnen.
    r.display().set_options(render::DisplayOptions{});
    r.set_logical_size(1280, 720);
    const uint32_t before = r.border_stats().updates;
    draw_scene(r);
    p.check(r.border_stats().updates == before && r.read_pixel(0, 100) == kGreen && r.read_pixel(1279, 360) == kRed,
            "logisch = Fenster: keine Ränder, keine Neuberechnung");
    w.swap();

    check_border_interval(p, w, r);
    r.shutdown();
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_platformtest.log");
    Probe p;
    rlog::set_sink(&watch_log, &p);
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_platformtest: %d Bilder%s%s", opt.frames, opt.background ? ", Hintergrund" : "",
               opt.capture ? ", mit Captured" : "");

    if (opt.background) pf::set_env("RESTTA_BACKGROUND", "1");  // before the mode list starts SDL (Dock icon on macOS)
    p.check(check_modes(), "Bildschirmmodi sortiert und ohne doppelte");
    p.check(cursor_phases(opt, p), "Rohbewegung angemeldet, Cursormodi wie gesetzt");
#ifdef _WIN32
    check_window_modes(p);
    check_alt_enter(p);
    check_capture_messages(p);
    check_display_control(p);
    if (opt.background) check_background_window(p);
#else
    check_events(p);
#endif
    check_borders_gl(p);

    rlog::info("Ende: %d Prüfungen, %d Fehler, Ergebnis %s", p.checks, p.failed, p.failed ? "FEHLER" : "ok");
    rlog::set_sink(nullptr, nullptr);
    rlog::close();
    return p.failed ? 1 : 0;
}
