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

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <string>
#include <tuple>
#include <vector>

namespace {

namespace pf = restta::platform;
namespace rlog = restta::log;
namespace render = restta::render;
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

int g_checks = 0, g_failed = 0;
void check(bool pass, const char* what) {
    ++g_checks;
    if (pass) {
        rlog::info("ok: %s", what);
    } else {
        ++g_failed;
        rlog::error("FEHLER: %s", what);
    }
}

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
bool g_raw_ready = false;
int g_tested_modes = 0;
void watch_log(rlog::Level level, const char* text, void*) {
    if (level != rlog::Level::Info) return;
    if (std::strncmp(text, "Rohbewegung: bereit", 19) == 0) g_raw_ready = true;
    if (std::strstr(text, "nur geprüft, Fenster unsichtbar")) ++g_tested_modes;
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

bool cursor_phases(const Options& opt) {
    pf::WindowConfig wc;
    wc.title = "restta platformtest";
    wc.activate = !opt.background;
    wc.visible = !opt.background;
    pf::Window window;
    if (!window.open(wc)) {
        rlog::error("Fenster: open fehlgeschlagen");
        return false;
    }
    bool ok = g_raw_ready;
    rlog::info("Raw Input: %s", g_raw_ready ? "registriert" : "FEHLT");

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
            window.set_cursor_mode(phases[static_cast<size_t>(phase)]);
            const bool same = window.cursor_mode() == phases[static_cast<size_t>(phase)];
            rlog::info("Phase %d: Cursormodus %s ab Bild %d%s", phase, mode_name(phases[static_cast<size_t>(phase)]),
                       frame, same ? "" : ", cursor_mode() weicht ab");
            if (!same) ok = false;
        }
        PhaseStats& st = stats[static_cast<size_t>(phase)];
        pf::Event e;
        while (window.poll_event(e)) {
            switch (e.type) {
                case pf::EventType::MouseDelta:
                    ++st.deltas;
                    st.sum_dx += e.dx;
                    st.sum_dy += e.dy;
                    if (opt.debug) rlog::info("MouseDelta %d %d", e.dx, e.dy);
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
        // Farbe je Modus, damit man beim Probieren sieht, welche Phase läuft.
        const pf::CursorMode m = phases[static_cast<size_t>(phase)];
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
    rlog::info("Phasen Ende nach %d Bildern, %lld MouseDelta", frame, total);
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

// Unsichtbares Fenster; Ereignisse vom Anlegen sind schon abgeholt.
bool open_hidden(pf::Window& w, int width, int height, bool activate = true) {
    pf::WindowConfig wc;
    wc.title = "restta anzeigeprobe";
    wc.width = width;
    wc.height = height;
    wc.activate = activate;
    wc.visible = false;
    if (!w.open(wc)) {
        check(false, "unsichtbares Fenster öffnen");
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
void check_window_modes() {
    {
        pf::Window w;
        if (!open_hidden(w, 800, 600)) return;
        HWND h = own_window();
        check(h != nullptr, "eigenes Fenster gefunden");
        if (!h) return;
        const DWORD style = static_cast<DWORD>(GetWindowLongW(h, GWL_STYLE));
        check((style & WS_OVERLAPPEDWINDOW) == WS_OVERLAPPEDWINDOW, "Fenster: WS_OVERLAPPEDWINDOW");
        check(client_is(h, 800, 600), "Fenster: Zeichenfläche 800x600");
        MINMAXINFO mm = {};
        SendMessageW(h, WM_GETMINMAXINFO, 0, reinterpret_cast<LPARAM>(&mm));
        check(mm.ptMaxTrackSize.x == 16384 && mm.ptMaxTrackSize.y == 16384, "Größengrenze 16384");

        RECT before = {};
        GetWindowRect(h, &before);
        const DEVMODEA desktop = current_mode();
        MONITORINFO mi = {};
        mi.cbSize = sizeof mi;
        GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTOPRIMARY), &mi);

        check(w.set_window_mode(pf::WindowMode::Borderless), "randlos: gewechselt");
        check(w.window_mode() == pf::WindowMode::Borderless && w.fullscreen(), "randlos: gemeldet");
        RECT r = {};
        GetWindowRect(h, &r);
        const DWORD popup = static_cast<DWORD>(GetWindowLongW(h, GWL_STYLE));
        check((popup & WS_POPUP) != 0 && (popup & WS_CAPTION) != WS_CAPTION, "randlos: WS_POPUP ohne Titel");
        check(EqualRect(&r, &mi.rcMonitor) != 0, "randlos: deckt den Monitor des Fensters");
        check(!IsWindowVisible(h), "randlos: bleibt unsichtbar");
        int cw = 0, ch = 0;
        w.size(cw, ch);
        check(cw == mi.rcMonitor.right - mi.rcMonitor.left && ch == mi.rcMonitor.bottom - mi.rcMonitor.top,
              "randlos: size() ist die Monitorgröße");

        check(w.set_window_mode(pf::WindowMode::Windowed), "zurück ins Fenster");
        GetWindowRect(h, &r);
        check(EqualRect(&r, &before) != 0 && client_is(h, 800, 600), "Fenster: alte Lage und Zeichenfläche");
        check((GetWindowLongW(h, GWL_STYLE) & WS_CAPTION) == WS_CAPTION, "Fenster: wieder mit Titelleiste");
        check(!IsWindowVisible(h), "Fenster: bleibt unsichtbar");
        check(!w.set_window_mode(pf::WindowMode::Windowed), "gleicher Modus: nichts geändert");

        const int tested = g_tested_modes;
        check(w.set_window_mode(pf::WindowMode::Fullscreen), "exklusiv: gewechselt (nur geprüft)");
        check(w.window_mode() == pf::WindowMode::Fullscreen && g_tested_modes == tested + 1,
              "exklusiv: nächster Modus mit CDS_TEST");
        check(same_mode(desktop, current_mode()), "exklusiv: Bildschirm nicht umgestellt");
        check(w.set_window_mode(pf::WindowMode::Windowed) && client_is(h, 800, 600), "exklusiv zurück ins Fenster");
    }
    {
        pf::Window big;
        if (!open_hidden(big, 3000, 2000)) return;
        check(client_is(own_window(), 3000, 2000), "Fenster größer als der Bildschirm (Aufnahmen)");
    }
    {
        pf::Window back;
        if (!open_hidden(back, 640, 480, false)) return;
        check(!back.set_window_mode(pf::WindowMode::Borderless) && !back.set_fullscreen(true) &&
                  back.window_mode() == pf::WindowMode::Windowed,
              "Hintergrundmodus: nie Vollbild");
    }
}

// Pflichtfall 4: Alt+Enter als Folge von Nachrichten.
void check_alt_enter() {
    {
        pf::Window w;
        if (!open_hidden(w, 320, 240)) return;
        HWND h = own_window();
        SendMessageW(h, WM_SYSKEYDOWN, VK_RETURN, kEnterScan | kAlt);
        std::vector<pf::Event> e = drain(w);
        check(e.size() == 1 && e[0].type == pf::EventType::DisplayToggle, "Alt+Enter: genau ein DisplayToggle");
        SendMessageW(h, WM_SYSKEYDOWN, VK_RETURN, kEnterScan | kAlt | kRepeat);
        check(drain(w).empty(), "Alt+Enter gehalten: kein zweites Umschalten");
        check(SendMessageW(h, WM_SYSCHAR, VK_RETURN, kEnterScan | kAlt) == 0 && drain(w).empty(),
              "WM_SYSCHAR mit Enter verschluckt");
        // Alt zuerst losgelassen: Wiederholung und Loslassen des Enter kommen nicht an.
        SendMessageW(h, WM_KEYDOWN, VK_RETURN, kEnterScan | kRepeat);
        SendMessageW(h, WM_KEYUP, VK_RETURN, kEnterScan);
        check(drain(w).empty() && !w.input().down(pf::Key::Enter), "Enter von Alt+Enter ist keine Taste");
        SendMessageW(h, WM_KEYDOWN, VK_RETURN, kEnterScan);
        e = drain(w);
        check(e.size() == 1 && e[0].type == pf::EventType::KeyDown && e[0].key == pf::Key::Enter,
              "Enter allein bleibt eine Taste");
        SendMessageW(h, WM_KEYUP, VK_RETURN, kEnterScan);
        check(count(drain(w), pf::EventType::KeyUp) == 1, "Enter allein: Loslassen kommt an");
    }
    {
        pf::Window back;
        if (!open_hidden(back, 320, 240, false)) return;
        alt_enter(own_window());
        check(drain(back).empty(), "Hintergrundmodus: Alt+Enter wirkungslos");
    }
}

// Pflichtfälle 5 und 7: Freigaben des Mausfangs und Eingaben als Nachrichten.
void check_capture_messages() {
    pf::Window w;
    if (!open_hidden(w, 640, 480)) return;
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
    check(!EqualRect(&clip, &wanted), "unsichtbares Fenster fängt die Maus nie (nicht im Vordergrund)");
    w.set_mouse_clip(nullptr);

    SendMessageW(h, WM_ENTERSIZEMOVE, 0, 0);
    check(count(drain(w), pf::EventType::FocusLost) == 1, "Fenster ziehen (WM_ENTERSIZEMOVE): FocusLost");
    SendMessageW(h, WM_EXITSIZEMOVE, 0, 0);
    check(count(drain(w), pf::EventType::FocusGained) == 1, "nach dem Ziehen: FocusGained");
    SendMessageW(h, WM_SIZE, SIZE_MINIMIZED, 0);
    check(count(drain(w), pf::EventType::FocusLost) == 1, "Minimieren: FocusLost");

    SendMessageW(h, WM_KEYDOWN, 'W', static_cast<LPARAM>(0x11) << 16);
    SendMessageW(h, WM_SYSKEYDOWN, VK_MENU, (static_cast<LPARAM>(0x38) << 16) | kAlt);
    check(w.input().down(pf::Key::W) && w.input().down(pf::Key::LeftAlt), "W und Alt gedrückt");
    SendMessageW(h, WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0);
    std::vector<pf::Event> e = drain(w);
    const auto wheel =
        std::find_if(e.begin(), e.end(), [](const pf::Event& x) { return x.type == pf::EventType::MouseWheel; });
    check(wheel != e.end() && wheel->wheel == 1, "Mausrad: eine Raste");
    SendMessageW(h, WM_ACTIVATE, WA_INACTIVE, 0);
    SendMessageW(h, WM_KILLFOCUS, 0, 0);
    check(count(drain(w), pf::EventType::FocusLost) == 1, "Alt+Tab (WA_INACTIVE, WM_KILLFOCUS): FocusLost");
    check(!w.input().down(pf::Key::W) && !w.input().down(pf::Key::LeftAlt), "Fokusverlust: alle Tasten los");
}

// DisplayControl am unsichtbaren Fenster: Alt+Enter schaltet und speichert, Fang scharf und frei, Debug "display".
void check_display_control() {
    pf::Window w;
    if (!open_hidden(w, 800, 600)) return;
    HWND h = own_window();
    const DEVMODEA desktop = current_mode();
    std::vector<cfg::DisplaySettings> saved;
    const auto pump_to = [&w](app::DisplayControl& control) {
        int consumed = 0;
        for (const pf::Event& e : drain(w)) consumed += control.on_event(e) ? 1 : 0;
        return consumed;
    };
    const auto display_command = [](dbg::Registry& reg, std::string_view line) {
        dbg::Output out;
        const dbg::Handler* handler = reg.find("display");
        if (!handler) return std::string("fehlt");
        const auto parsed = dbg::parse_line(line);
        const dbg::Outcome result = (*handler)(parsed->args, out);
        std::string text = result.kind() == dbg::Outcome::Kind::Done ? "" : "FEHLER " + result.message() + "\n";
        for (const std::string& l : out.lines()) text += l + "\n";
        return text;
    };

    {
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
        check(w.window_mode() == pf::WindowMode::Windowed, "Start mit Mode=window");

        alt_enter(h);
        check(pump_to(control) >= 1 && w.window_mode() == pf::WindowMode::Borderless,
              "Alt+Enter: Fenster -> randlos (FullscreenMode)");
        check(saved.size() == 1 && saved[0].mode == cfg::ScreenMode::Borderless, "Alt+Enter speichert Mode");
        alt_enter(h);
        pump_to(control);
        check(w.window_mode() == pf::WindowMode::Windowed && client_is(h, 800, 600),
              "Alt+Enter: zurück mit alter Größe");
        check(saved.size() == 2 && saved[1].mode == cfg::ScreenMode::Window, "Rückweg gespeichert");

        // Mausfang im Fenster: erst nach Klick, im Menü frei, nach Fokusverlust entschärft.
        display.set_window_size(800, 600);
        SendMessageW(h, WM_SETFOCUS, 0, 0);
        pump_to(control);
        control.frame(true, display.viewport());
        check(display_command(reg, "display").find("scharf nein, aktiv nein") != std::string::npos,
              "Fang: vor dem Klick frei");
        SendMessageW(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(400, 300));
        SendMessageW(h, WM_LBUTTONUP, 0, MAKELPARAM(400, 300));
        pump_to(control);
        control.frame(true, display.viewport());
        const std::string armed = display_command(reg, "display");
        rlog::info("display:\n%s", armed.c_str());
        check(armed.find("scharf ja, aktiv ja") != std::string::npos, "Fang: nach Klick ins Bild");
        SendMessageW(h, WM_ENTERSIZEMOVE, 0, 0);
        SendMessageW(h, WM_EXITSIZEMOVE, 0, 0);
        pump_to(control);
        control.frame(true, display.viewport());
        check(display_command(reg, "display").find("scharf nein, aktiv nein") != std::string::npos,
              "Fang: nach dem Ziehen entschärft");
        check(display_command(reg, "display shot x.png").rfind("FEHLER", 0) == 0, "display shot ohne Verbindung");
        control.set_window_shot([](std::string_view path) { return std::optional<std::string>(std::string(path)); });
        check(display_command(reg, "display shot x.png") == "fenster -> x.png\n", "display shot mit Verbindung");
    }
    {
        // FullscreenMode = fullscreen: exklusiv, am unsichtbaren Fenster nur geprüft.
        app::DisplayControl::Links links;
        links.window = &w;
        app::DisplayControl control(links);
        cfg::DisplaySettings settings;
        settings.fullscreen_mode = cfg::ScreenMode::Fullscreen;
        control.apply_start(settings, app::CommandLine{});
        const int tested = g_tested_modes;
        alt_enter(h);
        pump_to(control);
        check(w.window_mode() == pf::WindowMode::Fullscreen && g_tested_modes == tested + 1 &&
                  same_mode(desktop, current_mode()),
              "Alt+Enter mit FullscreenMode=fullscreen: exklusiv nur geprüft");
        alt_enter(h);
        pump_to(control);
        check(w.window_mode() == pf::WindowMode::Windowed, "und zurück ins Fenster");
    }
    {
        // --mode borderless gilt für den Lauf, im Hintergrund nie.
        app::DisplayControl::Links links;
        links.window = &w;
        app::CommandLine cl;
        cl.mode = cfg::ScreenMode::Borderless;
        {
            app::DisplayControl control(links);
            control.apply_start(cfg::DisplaySettings{}, cl);
            check(w.window_mode() == pf::WindowMode::Borderless, "--mode borderless beim Start");
            w.set_window_mode(pf::WindowMode::Windowed);
        }
        links.background = true;
        const size_t before = saved.size();
        links.save = [&saved](const cfg::DisplaySettings& d) { saved.push_back(d); };
        app::DisplayControl control(links);
        control.apply_start(cfg::DisplaySettings{}, cl);
        check(w.window_mode() == pf::WindowMode::Windowed, "Hintergrund: --mode ohne Wirkung");
        pf::Event toggle;
        toggle.type = pf::EventType::DisplayToggle;
        check(control.on_event(toggle) && w.window_mode() == pf::WindowMode::Windowed && saved.size() == before,
              "Hintergrund: Alt+Enter verbraucht, ohne Wirkung");
    }
}

// Pflichtfall 10: Ein sichtbares Hintergrundfenster liegt ohne Aktivierung ganz hinten, der Vordergrund gehört in
// keiner Probe diesem Prozess.
void check_background_window() {
    pf::WindowConfig wc;
    wc.title = "restta hintergrundprobe";
    wc.width = 320;
    wc.height = 240;
    wc.activate = false;
    pf::Window w;
    if (!w.open(wc)) {
        check(false, "Hintergrundfenster öffnen");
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
    check(!ours, "Hintergrundfenster: Vordergrund gehört nie dem Testprozess");
    check(IsWindowVisible(own_window()) != 0, "Hintergrundfenster: sichtbar angelegt (ganz hinten)");
    // Handbuch 18 (#3753): außerhalb aller Bildschirme, ein Klick auf die Taskleiste (SC_RESTORE) holt es, WM_CLOSE
    // schickt es wieder weg (kein Quit), erst das nächste WM_CLOSE auf das unsichtbare Fenster beendet den Lauf.
    const HWND h = own_window();
    const auto on_screen = [h] { return MonitorFromWindow(h, MONITOR_DEFAULTTONULL) != nullptr; };
    check(!on_screen(), "Hintergrundfenster: außerhalb aller Bildschirme");
    SendMessageW(h, WM_SYSCOMMAND, SC_RESTORE, 0);
    check(on_screen(), "Hintergrundfenster: Klick auf die Taskleiste holt es auf den Bildschirm");
    SendMessageW(h, WM_CLOSE, 0, 0);
    w.pump();
    check(!on_screen() && count(drain(w), pf::EventType::Quit) == 0,
          "Hintergrundfenster: WM_CLOSE schickt es wieder weg");
    SendMessageW(h, WM_CLOSE, 0, 0);
    w.pump();
    check(count(drain(w), pf::EventType::Quit) == 1,
          "Hintergrundfenster: WM_CLOSE auf das unsichtbare Fenster beendet");
}

#endif  // _WIN32

// Synthetisches Bild 640x480: linke Hälfte oben grün, unten blau, rechte Hälfte rot.
constexpr render::Argb kRed = 0xffc00000u, kGreen = 0xff00c000u, kBlue = 0xff0000c0u;

void draw_scene(render::Renderer& r) {
    r.begin_frame();
    r.clear(true, true, kRed);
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

bool near_colour(render::Argb got, int red, int green, int blue, int tolerance) {
    return std::abs(render::argb_r(got) - red) <= tolerance && std::abs(render::argb_g(got) - green) <= tolerance &&
           std::abs(render::argb_b(got) - blue) <= tolerance;
}

// Pflichtfall 6: Bildkante und Ränder aus dem eigenen Bildspeicher, gegen die Rechnung ohne GL.
void check_borders_gl() {
    pf::Window w;
    if (!open_hidden(w, 1280, 720)) return;
    render::Renderer r;
    if (const auto st = r.init(w); !st) {
        check(false, "Renderer für die Randprobe");
        return;
    }
    // Referenz auf der CPU aus demselben Bild.
    std::vector<uint8_t> picture(640 * 480 * 4, 255);
    for (int y = 0; y < 480; ++y)
        for (int x = 0; x < 640; ++x) {
            const render::Argb c = x >= 320 ? kRed : y < 240 ? kGreen : kBlue;
            uint8_t* p = &picture[(static_cast<size_t>(y) * 640 + static_cast<size_t>(x)) * 4];
            p[0] = render::argb_r(c);
            p[1] = render::argb_g(c);
            p[2] = render::argb_b(c);
        }
    render::BlurGrid grid;
    render::blur_downsample(picture.data(), 640, 480, 640 * 4, grid);

    draw_scene(r);
    check(r.display().viewport() == (render::DisplayRect{160, 0, 960, 720}), "1280x720: Bild 960x720 ab x = 160");
    check(r.read_pixel(170, 100) == kGreen && r.read_pixel(170, 600) == kBlue && r.read_pixel(1000, 360) == kRed,
          "Bildinhalt unverändert");
    const int probes[][2] = {{20, 100}, {20, 600}, {1260, 360}, {100, 360}, {1140, 50}};
    bool match = true;
    for (const auto& p : probes) {
        const render::Argb got = r.read_pixel(p[0], p[1]);
        const auto want = render::blur_sample(grid, 1280, 720, p[0], p[1]);
        rlog::info("Rand (%d,%d): %u,%u,%u, Rechnung %u,%u,%u", p[0], p[1], unsigned(render::argb_r(got)),
                   unsigned(render::argb_g(got)), unsigned(render::argb_b(got)), unsigned(want[0]), unsigned(want[1]),
                   unsigned(want[2]));
        match = match && near_colour(got, want[0], want[1], want[2], 6);
    }
    check(match, "unscharfer Rand wie die Rechnung ohne GL (Toleranz 6)");
    check(near_colour(r.read_pixel(20, 100), 0, 96, 0, 8), "Rand links oben: halbes Grün");
    check(near_colour(r.read_pixel(20, 600), 0, 0, 96, 8), "Rand links unten: halbes Blau (nicht gespiegelt)");
    check(near_colour(r.read_pixel(1260, 360), 96, 0, 0, 8), "Rand rechts: halbes Rot");
    check(r.read_pixel(160, 100) == kGreen && r.read_pixel(159, 100) != kGreen, "Bildkante genau bei x = 160");
    w.swap();

    render::DisplayOptions black;
    black.borders = render::Borders::Black;
    r.display().set_options(black);
    draw_scene(r);
    check(r.read_pixel(20, 100) == 0xff000000u && r.read_pixel(159, 100) == 0xff000000u &&
              r.read_pixel(1120, 360) == 0xff000000u && r.read_pixel(160, 100) == kGreen &&
              r.read_pixel(1119, 360) == kRed,
          "Borders=black: Ränder schwarz, Bildkanten genau");
    int ww = 0, wh = 0;
    const std::vector<uint8_t> rgb = r.read_window_rgb(ww, wh);
    check(ww == 1280 && wh == 720 && rgb.size() == 1280u * 720u * 3u && rgb[(360u * 1280u + 20u) * 3u] == 0,
          "read_window_rgb liefert das ganze Fenster");
    w.swap();

    // Einsatz in Fenstergröße: keine Ränder, kein Rechnen.
    r.display().set_options(render::DisplayOptions{});
    r.set_logical_size(1280, 720);
    const uint32_t before = r.border_stats().updates;
    draw_scene(r);
    check(r.border_stats().updates == before && r.read_pixel(0, 100) == kGreen && r.read_pixel(1279, 360) == kRed,
          "logisch = Fenster: keine Ränder, keine Neuberechnung");
    w.swap();

    // Neu gerechnet wird nur alle kInterval Bilder; Zeit je Neuberechnung messen.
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
    check(updates >= kFrames / 4 && updates <= kFrames / 4 + 1, "Neuberechnung jedes vierte Bild");
    rlog::info("Ränder 1280x720: %.3f ms je Neuberechnung, %.3f ms je Bild gesamt (%u Neuberechnungen)",
               r.border_stats().average_ms, per_frame, updates);
    r.shutdown();
}

}  // namespace

int restta_main(int argc, char** argv) {
    rlog::open(pf::exe_dir() + "restta_platformtest.log");
    rlog::set_sink(&watch_log, nullptr);
    const Options opt = parse_args(argc, argv);
    rlog::info("restta_platformtest: %d Bilder%s%s", opt.frames, opt.background ? ", Hintergrund" : "",
               opt.capture ? ", mit Captured" : "");

    if (opt.background) pf::set_env("RESTTA_BACKGROUND", "1");  // before the mode list starts SDL (Dock icon on macOS)
    check(check_modes(), "Bildschirmmodi sortiert und ohne doppelte");
    check(cursor_phases(opt), "Rohbewegung angemeldet, Cursormodi wie gesetzt");
#ifdef _WIN32
    check_window_modes();
    check_alt_enter();
    check_capture_messages();
    check_display_control();
    if (opt.background) check_background_window();
#endif
    check_borders_gl();

    rlog::info("Ende: %d Prüfungen, %d Fehler, Ergebnis %s", g_checks, g_failed, g_failed ? "FEHLER" : "ok");
    rlog::set_sink(nullptr, nullptr);
    rlog::close();
    return g_failed ? 1 : 0;
}
