// Tests ohne Spiel: Hook-Hilfen und überlauffeste Taktrechnung. Lauf: ctest oder build/Release/re_tests.exe
#include "../engine/game_data/locale_own.h"
#include "../engine/tests/mem_limit.h"
#include "../src/d3d/border_blur.h"
#include "../src/d3d/frame_dump.h"
#include "../src/d3d/letterbox.h"
#include "../src/d3d/reloc.h"
#include "../src/launcher/mode.h"
#include "../src/re/game/checksum.h"
#include "../src/re/game/cursor.h"
#include "../src/re/game/display_window.h"
#include "../src/re/game/frame_time.h"
#include "../src/re/game/heap.h"
#include "../src/re/game/keys.h"
#include "../src/re/game/list.h"
#include "../src/re/game/motion.h"
#include "../src/re/game/mouse_scale.h"
#include "../src/re/game/tsc.h"
#include "../src/re/game/ui_scale.h"
#include "image.h"
#include "re.h"
#include "re/leak_check.h"

#ifdef _DEBUG
#include <crtdbg.h>
#endif
#include <cstdio>
#include <cstring>
#include <string>

static int g_fail = 0;
#define CHECK(c)                                                       \
    do {                                                               \
        if (!(c)) {                                                    \
            std::printf("FEHLER %s:%d: %s\n", __FILE__, __LINE__, #c); \
            ++g_fail;                                                  \
        }                                                              \
    } while (0)

// ---- #3361: Anzeige und Steuerung automatisch und unsichtbar (re-playbook HANDBUCH.md Abschnitt 22) ----------------
// Fenster ohne WS_VISIBLE, Eingaben per SendMessage an genau dieses Fenster, nie SendInput, keybd_event, SetCursorPos
// oder ClipCursor. Geprüft wird derselbe Code wie im Spiel: display_window.h (Fenster, Alt+Enter, Mausfang),
// letterbox.h (Einpassen, Ränder), border_blur.h (unscharfe Ränder), cursor.h (Maus zurück), keys.h, mouse_scale.h.
namespace display_test {
int g_toggles = 0, g_swallowed = 0;
bool g_armed = false;
WINDOWPLACEMENT g_saved{};

// Fensterprozedur wie main_wndproc (src/re/game/window.cpp), nur mit den gemeinsamen Bausteinen.
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (const int a = re::display::capture_arm_change(m, w)) g_armed = a > 0;
    if (re::display::is_alt_enter(m, w, l)) {
        ++g_toggles;
        re::display::toggle_borderless(h, g_saved);
        return 0;
    }
    if (re::display::swallow_syschar(m, w)) {
        ++g_swallowed;
        return 0;
    }
    return DefWindowProcA(h, m, w, l);
}

HWND make_window() {
    static bool registered = false;
    if (!registered) {
        WNDCLASSA wc{};
        wc.lpfnWndProc = proc;
        wc.hInstance = GetModuleHandleA(nullptr);
        wc.lpszClassName = "restta_display_test";
        RegisterClassA(&wc);
        registered = true;
    }
    return CreateWindowExA(0, "restta_display_test", "display_test", WS_POPUP, 0, 0, 640, 480, nullptr, nullptr,
                           GetModuleHandleA(nullptr), nullptr);  // ohne WS_VISIBLE: unsichtbar
}

double factor(int w, int h, int src_w, int src_h) {
    return static_cast<double>(d3d::fit(w, h, src_w, src_h).w) / src_w;
}
bool close_to(double a, double b) {
    return a - b < 0.002 && b - a < 0.002;
}
}  // namespace display_test

static void display_tests() {
    using namespace display_test;
    SetProcessDPIAware();  // wie das Spiel (game_winmain)

    // 1. display_scale_table, Skalierung: Tabelle aus Abschnitt 22 (10-%-Regel, 25-%-Grenze, gebrochen, unter 1).
    {
        struct Case {
            int w, h;
            double f640, f1024;
        };
        const Case cases[] = {
            {800, 600, 1, 0.78125},   {1280, 720, 1.5, 0.9375}, {1366, 768, 1.6, 1},      {1600, 900, 2, 1},
            {1920, 1080, 2, 1.40625}, {2000, 855, 1.78125, 1},  {2560, 1080, 2, 1.40625}, {2560, 1440, 3, 2},
            {3440, 1440, 3, 2},       {3840, 2160, 4, 3},
        };
        for (const Case& c : cases) {
            CHECK(close_to(factor(c.w, c.h, 640, 480), c.f640));
            CHECK(close_to(factor(c.w, c.h, 1024, 768), c.f1024));
        }
    }

    // 2. display_mouse_roundtrip, Maus zurück: Punkt im eingepassten Bild landet an derselben Spielstelle (input_poll:
    // relativ zum Bild).
    {
        const d3d::Box v = d3d::fit(1600, 900, 640, 480);  // Faktor 2, bei 160,-30
        const int px = v.x + 100 * 2 + 1, py = v.y + 50 * 2 + 1;
        const auto p = re::cursor_to_game(px - v.x, py - v.y, v.w, v.h, 0, 0, 640, 480);
        CHECK(p.x == 100 && p.y == 50);
    }

    // 2b. display_fullscreen_mouse (#3788): echtes Vollbild 3440x1440, Menü 640x480 mit gleichem Seitenverhältnis
    // mittig (dgVoodoo stretched_ar): Bild 1920x1440 ab x = 760; der Cursor erreicht das ganze Menü, nicht nur 19 x 33
    // %.
    {
        const re::ImageBox b = re::aspect_fit(3440, 1440, 640, 480);
        CHECK(b.x == 760);
        CHECK(b.y == 0);
        CHECK(b.w == 1920);
        CHECK(b.h == 1440);
        const auto mid = re::cursor_to_game(1720 - b.x, 720 - b.y, b.w, b.h, 0, 0, 640, 480);
        CHECK(mid.x == 320);
        CHECK(mid.y == 240);
        const auto edge = re::cursor_to_game(2600 - b.x, 1400 - b.y, b.w, b.h, 0, 0, 640, 480);
        CHECK(edge.x == 613);
        CHECK(edge.y == 466);
        const re::ImageBox same = re::aspect_fit(1920, 1080, 1920, 1080);  // Modus gleich Monitor: unverändert
        CHECK(same.x == 0);
        CHECK(same.y == 0);
        CHECK(same.w == 1920);
        CHECK(same.h == 1080);
        const re::ImageBox tall = re::aspect_fit(1080, 1920, 640, 480);  // Hochkant: Ränder oben und unten
        CHECK(tall.x == 0);
        CHECK(tall.w == 1080);
        CHECK(tall.h == 810);
        CHECK(tall.y == 555);
    }

    // 3. display_window_modes, Fenster und randlos am unsichtbaren Fenster: Stil, Lage, zurück mit alter Zeichenfläche.
    {
        HWND h = make_window();
        CHECK(h != nullptr);
        const MONITORINFO mi = re::display::monitor_of(h);
        const SIZE c = re::display::set_windowed(h, 640, 480, mi.rcWork);
        RECT cr{}, wr{};
        GetClientRect(h, &cr);
        CHECK(c.cx == 640 && c.cy == 480 && cr.right == 640 && cr.bottom == 480);
        CHECK((GetWindowLongA(h, GWL_STYLE) & WS_CAPTION) == WS_CAPTION);
        CHECK(re::display::toggle_borderless(h, g_saved) == 1);  // wie Alt+Enter
        GetWindowRect(h, &wr);
        CHECK((GetWindowLongA(h, GWL_STYLE) & WS_POPUP) && !(GetWindowLongA(h, GWL_STYLE) & WS_CAPTION));
        CHECK(EqualRect(&wr, &mi.rcMonitor));
        CHECK(re::display::toggle_borderless(h, g_saved) == 0);
        GetClientRect(h, &cr);
        CHECK((GetWindowLongA(h, GWL_STYLE) & WS_CAPTION) == WS_CAPTION && cr.right == 640 && cr.bottom == 480);
        // zu groß für die Arbeitsfläche: gleiches Seitenverhältnis, kleiner
        const SIZE big = re::display::set_windowed(h, 16000, 9000, mi.rcWork);
        CHECK(big.cx < mi.rcWork.right - mi.rcWork.left && big.cy < mi.rcWork.bottom - mi.rcWork.top);
        CHECK(big.cx * 9 - big.cy * 16 < 16 && big.cy * 16 - big.cx * 9 < 16);  // 16:9 bis auf Rundung
        CHECK(!IsWindowVisible(h));                                             // bleibt unsichtbar
        DestroyWindow(h);
        g_saved = {};
    }

    // 4. display_alt_enter, Alt+Enter per Nachricht: einmal umschalten, gehalten nicht nochmal, WM_SYSCHAR verschluckt,
    // Enter allein nicht;
    //    das Enter erreicht das Spiel nicht (keys.h löscht es im DirectInput-Puffer, solange Alt gedrückt ist).
    {
        HWND h = make_window();
        re::display::set_windowed(h, 640, 480, re::display::monitor_of(h).rcWork);
        const LPARAM alt = LPARAM(1) << 29, repeat = LPARAM(1) << 30;
        g_toggles = g_swallowed = 0;
        SendMessageA(h, WM_SYSKEYDOWN, VK_RETURN, alt);
        CHECK(g_toggles == 1 && (GetWindowLongA(h, GWL_STYLE) & WS_POPUP));
        SendMessageA(h, WM_SYSKEYDOWN, VK_RETURN, alt | repeat);
        CHECK(g_toggles == 1);
        SendMessageA(h, WM_SYSCHAR, VK_RETURN, alt);
        CHECK(g_swallowed == 1);
        SendMessageA(h, WM_KEYDOWN, VK_RETURN, 0);
        CHECK(g_toggles == 1);
        SendMessageA(h, WM_SYSKEYDOWN, VK_RETURN, alt);
        CHECK(g_toggles == 2 && (GetWindowLongA(h, GWL_STYLE) & WS_CAPTION) == WS_CAPTION);
        uint8_t cur[256] = {}, prev[256] = {};
        cur[re::keys::kLeftAlt] = cur[re::keys::kEnter] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(cur[re::keys::kEnter] == 0);
        std::memset(cur, 0, 256);
        cur[re::keys::kEnter] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(cur[re::keys::kEnter] == 0x80);  // Enter allein bleibt Taste
        CHECK(!IsWindowVisible(h));
        DestroyWindow(h);
        g_saved = {};
    }

    // 5. display_mouse_capture, Mausfang als Entscheidung: scharf nach Klick, frei bei WA_INACTIVE, WM_KILLFOCUS,
    // WM_ENTERSIZEMOVE, Minimieren;
    //    im Menü und im Hintergrundmodus nie; Rechteck liegt im Client. Kein ClipCursor.
    {
        HWND h = make_window();
        g_armed = false;
        SendMessageA(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
        CHECK(g_armed);
        SendMessageA(h, WM_ACTIVATE, WA_INACTIVE, 0);
        CHECK(!g_armed);
        SendMessageA(h, WM_RBUTTONDOWN, MK_RBUTTON, MAKELPARAM(10, 10));
        CHECK(g_armed);
        SendMessageA(h, WM_KILLFOCUS, 0, 0);
        CHECK(!g_armed);
        SendMessageA(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
        SendMessageA(h, WM_ENTERSIZEMOVE, 0, 0);
        CHECK(!g_armed);
        SendMessageA(h, WM_LBUTTONDOWN, MK_LBUTTON, MAKELPARAM(10, 10));
        CHECK(re::display::capture_arm_change(WM_SIZE, SIZE_MINIMIZED) == -1);
        DestroyWindow(h);

        re::display::CaptureState s;
        s.armed = s.active = s.in_mission = s.has_view = true;
        s.client = {0, 0, 1594, 883};
        const d3d::Box v = d3d::fit(1594, 883, 640, 480);  // ragt oben und unten über
        s.view = {v.x, v.y, v.x + v.w, v.y + v.h};
        s.origin = {100, 50};
        RECT r{};
        CHECK(re::display::capture_target(s, &r));
        CHECK(r.left >= 100 && r.top >= 50 && r.right <= 100 + 1594 && r.bottom <= 50 + 883);  // im Client
        CHECK(r.left == 100 + v.x && r.top == 50);  // Bildkante, oben geschnitten
        auto without = [&](auto change) {
            re::display::CaptureState t = s;
            change(t);
            RECT x{};
            return !re::display::capture_target(t, &x);
        };
        CHECK(without([](auto& t) { t.in_mission = false; }));  // Menü
        CHECK(without([](auto& t) { t.background = true; }));   // Hintergrundmodus
        CHECK(without([](auto& t) { t.armed = false; }));       // vor dem ersten Klick
        CHECK(without([](auto& t) { t.active = false; }));      // nicht vorn
        CHECK(without([](auto& t) { t.enabled = false; }));     // MouseCapture = 0
        CHECK(without([](auto& t) { t.has_view = false; }));    // echtes Vollbild (dgVoodoo)
    }

    // 6. display_borders, Ränder als Pixelproben: Bild 640x480 in Rot auf 1280x720 (Faktor 1,5 gebrochen, Bild 960x720
    // ab x = 160), wie
    //    present_10004110: Inhalt gestreckt, Ränder aus der Achtel-Fläche (unscharf) oder schwarz.
    {
        const int cw = 1280, ch = 720;
        const d3d::Box v = d3d::fit(cw, ch, 640, 480);
        CHECK(v.x == 160 && v.y == 0 && v.w == 960 && v.h == 720);
        d3d::Rect b[4];
        d3d::bars(cw, ch, v, b);
        CHECK(b[0].empty() && b[1].empty() && b[2].left == 0 && b[2].right == 160 && b[3].left == 1120 &&
              b[3].right == 1280);
        static uint32_t low[120][160];  // Rückpuffer verkleinert (im Spiel per Blt)
        for (auto& row : low)
            for (auto& p : row) p = 0x00c00000;
        const d3d::blur::Format f(0xff0000, 0xff00, 0xff, 32);
        d3d::blur::Grid g;
        d3d::blur::downsample(reinterpret_cast<const uint8_t*>(low), 160, 120, 160 * 4, f, g);
        static uint32_t eighth[90][160];  // Client / 8
        d3d::blur::upsample_dark(g, reinterpret_cast<uint8_t*>(eighth), 160, 90, 160 * 4, f);
        static uint32_t out_blur[720][1280], out_black[720][1280];
        for (int y = 0; y < ch; ++y) {
            for (int x = 0; x < cw; ++x) {
                const bool inside = x >= v.x && x < v.x + v.w && y >= v.y && y < v.y + v.h;
                out_blur[y][x] = inside ? 0x00c00000u : eighth[y / 8][x / 8];
                out_black[y][x] = inside ? 0x00c00000u : 0u;
            }
        }
        CHECK(out_blur[360][640] == 0x00c00000u);  // Inhalt unverändert
        const uint32_t edge = out_blur[360][20];
        CHECK((edge & 0xffffff) != 0 && ((edge >> 16) & 0xff) < 0xc0 &&
              ((edge >> 16) & 0xff) > 0x40);                                            // getönt, dunkler
        CHECK(out_black[360][20] == 0);                                                 // schwarz
        CHECK(out_blur[360][159] != 0x00c00000u && out_blur[360][160] == 0x00c00000u);  // Bildkante bei x = 160
    }

    // 7. display_input_edges, Eingaben: Tab allein bleibt Kante, Alt+Tab nicht; Fokusverlust: nach der Rückkehr keine
    // Kanten aus Tasten,
    //    die außerhalb gedrückt oder losgelassen wurden, auch nicht Alt (keys.h). Mausrad: unverändert vom Original,
    //    kein eigener Code.
    {
        uint8_t cur[256] = {}, prev[256] = {};
        prev[re::keys::kLeftAlt] = prev[re::keys::kTab] = 0x80;             // vor Alt+Tab im Spiel gedrückt
        re::keys::sanitize(cur, prev, true);                                // zurück, alles losgelassen
        CHECK(prev[re::keys::kLeftAlt] == 0 && prev[re::keys::kTab] == 0);  // keine "los"-Kante
        prev[re::keys::kTab] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(prev[re::keys::kTab] == 0x80 && cur[re::keys::kTab] == 0);  // Tab allein: Kante bleibt
    }

    // 8. display_camera_speed, Kamera-Drehgeschwindigkeit: Zählimpulse mal Einstellung, kleine Bewegungen gehen über
    // Bilder nicht verloren.
    {
        re::mouse::Scaler s;         // 25 %
        CHECK(s.apply(400) == 100);  // 400 Impulse: 100 Einheiten, also 1 rad (0x617: 0.01 rad je Einheit)
        int sum = 0;
        for (int i = 0; i < 12; ++i) sum += s.apply(1);
        CHECK(sum == 3);
        s.factor = 0.5f;
        s.rest = 0.0f;
        CHECK(s.apply(-3) + s.apply(-3) == -3);
    }

    // 9. display_device_lost, Geräteverlust: übersprungen. Das Spiel zeichnet über DirectDraw 7 der Original-DLL unter
    // dgVoodoo; ohne Spiel
    //    und Treiber gibt es im Test kein Gerät. Alt+Tab im Spiel: siehe #3315 (Ursache war eine Tastenkante).
    std::printf("übersprungen: Geräteverlust (DirectDraw 7 unter dgVoodoo, kein Gerät im Test)\n");

    // 10. display_background, Hintergrundmodus: Fenster zeigen, ohne den Vordergrund zu ändern (show_in_background wie
    // game_init).
    {
        HWND before = GetForegroundWindow();
        HWND h = make_window();
        re::display::show_in_background(h);
        CHECK(GetForegroundWindow() == before && GetForegroundWindow() != h);
        DestroyWindow(h);
    }
}

// #4031: eigene Menütexte statt der Texte des Spiels (engine/game_data/locale_own.h): jede Zeile 1004 bis 1077 gefüllt,
// Platzhalter nur dort, wo das Spiel sie füllt (Reihenfolge in der Zeile: s = %s, d = %d).
static std::string placeholders(const char* t) {
    std::string r;
    for (; *t; ++t)
        if (*t == '%' && (t[1] == 's' || t[1] == 'd')) r += t[1];
    return r;
}

static const char* placeholders_wanted(int line) {
    switch (line) {
        case 1005:
        case 1007:
        case 1028:
            return "s";
        case 1006:
            return "ds";
        case 1011:
            return "d";
        case 1070:
            return "sss";
        default:
            return "";
    }
}

namespace own = restta::game_data;

static void own_locale_tests() {
    CHECK(own::own_locale(1003) == nullptr);
    CHECK(own::own_locale(1078) == nullptr);
    for (int l = own::kOwnLocaleFirst; l < own::kOwnLocaleFirst + own::kOwnLocaleCount; ++l) {
        const char* t = own::own_locale(l);
        CHECK(t != nullptr);
        if (t == nullptr) continue;
        CHECK(*t != 0);
        CHECK(placeholders(t) == placeholders_wanted(l));
    }
}

// Alle Prüfungen am Stück. Wiederholbar, weil re::leaked_bytes sie im Debug-Build zweimal laufen lässt.
static void run_all() {
    display_tests();
    // #4020: Frame-Dauer bei langer Laufzeit. 2,475,366,989 ms (28,6 Tage) wie in der Meldung: Das Original rechnet mit
    // float-Sekunden seit Systemstart und kommt auf 0 oder 0.25, die ms-Differenz auf die echten 16 ms.
    {
        const volatile uint32_t up_v = 2475366989u;  // volatile: sonst faltet der Compiler die Bedingung weg (C4127)
        const uint32_t up = up_v;
        const float old_a = static_cast<float>(static_cast<double>(up + 16) * static_cast<double>(0.001f)) -
                            static_cast<float>(static_cast<double>(up) * static_cast<double>(0.001f));
        const bool quantised = old_a == 0.0f || old_a == 0.25f;
        CHECK(quantised);  // der Fehler: nie 0.016
        CHECK(display_test::close_to(re::frame_seconds(up, up + 16) * 1000.0f, 16.0f));
        CHECK(display_test::close_to(re::frame_seconds(up, up + 17) * 1000.0f, 17.0f));
        CHECK(re::frame_seconds(up, up) == 0.001f);         // gleiche ms: Untergrenze
        CHECK(re::frame_seconds(up, up + 1500) == 0.001f);  // Pause über 1 s: Obergrenze
        CHECK(
            display_test::close_to(re::frame_seconds(0xffffffffu - 4, 11) * 1000.0f, 16.0f));  // Umlauf von timeGetTime
    }
    // #4021: Zeitstempel bei 28,6 Tagen Laufzeit: Bezugspunkt der erste Frame, die Schritte bleiben fein; der Versatz
    // hält "Zeitstempel 0 liegt lange zurück".
    {
        const volatile uint32_t up_v = 2475366989u;
        const uint32_t base = up_v;
        const float a = re::stamp_seconds(base, base);
        const float b = re::stamp_seconds(base + 16, base);
        CHECK(a == 3600.0f);
        const double step_ms =
            static_cast<double>(b - a) * 1000.0;  // das Original: 0 oder 250 ms; float-Schritt bei 3600 s: 0,24 ms
        CHECK(step_ms > 15.5);
        CHECK(step_ms < 16.5);
        CHECK(a - 0.0f > 3000.0f);  // ein nie gesetzter Zeitstempel 0 ist über eine Stunde her
        const double wrap_ms =
            static_cast<double>(re::stamp_seconds(11, 0xffffffffu - 4) - a) * 1000.0;  // Umlauf von timeGetTime
        CHECK(wrap_ms > 15.5);
        CHECK(wrap_ms < 16.5);
    }
    // #3315: keine Tab-Kante aus Alt+Tab oder nach der Rückkehr ins Fenster (src/re/game/keys.h).
    {
        uint8_t cur[256] = {}, prev[256] = {};
        prev[re::keys::kTab] = 0x80;  // vor dem Fokusverlust gedrückt, losgelassen außerhalb des Spiels
        re::keys::sanitize(cur, prev, true);
        CHECK(prev[re::keys::kTab] == 0);  // also keine "los"-Kante
        cur[re::keys::kLeftAlt] = cur[re::keys::kTab] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(cur[re::keys::kTab] == 0);  // Alt+Tab im Spiel: Tab zählt nicht
        cur[re::keys::kEnter] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(cur[re::keys::kEnter] == 0);  // Alt+Enter (#3314): Enter zählt nicht
        std::memset(cur, 0, 256);
        prev[re::keys::kRightAlt] = 0x80;
        prev[re::keys::kTab] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(prev[re::keys::kTab] == 0);  // Alt im vorigen Stand: auch beim Loslassen keine Kante
        std::memset(prev, 0, 256);
        prev[re::keys::kTab] = 0x80;
        re::keys::sanitize(cur, prev, false);
        CHECK(prev[re::keys::kTab] == 0x80 && cur[re::keys::kTab] == 0);  // Tab allein bleibt eine Kante
    }

    own_locale_tests();

    // #4022: UI-Skalierung im Einsatz (src/re/game/ui_scale.h): gültige Faktoren und Reihenfolge des Esc-Eintrags.
    {
        CHECK(re::ui_scale_valid(3, 2560, 1440));
        CHECK(!re::ui_scale_valid(4, 2560, 1440));  // 1440 / 4 = 360 < 480
        CHECK(re::ui_scale_next(1, 2560, 1440) == 2);
        CHECK(re::ui_scale_next(2, 2560, 1440) == 3);
        CHECK(re::ui_scale_next(3, 2560, 1440) == 1);  // 4 geht nicht, zurück auf Fenster
        CHECK(re::ui_scale_next(3, 3840, 2160) == 4);
        CHECK(re::ui_scale_next(4, 3840, 2160) == 1);
        CHECK(re::ui_scale_next(1, 800, 600) == 1);  // zu klein für jeden Faktor
        CHECK(re::ui_scale_current_factor(2560, 853) == 3);
        CHECK(re::ui_scale_current_factor(2560, 2560) == 1);
    }

    // #3316: Rohbewegung skalieren, Rest geht nicht verloren (src/re/game/mouse_scale.h).
    {
        re::mouse::Scaler s;  // 25 %
        int sum = 0;
        for (int i = 0; i < 8; ++i) sum += s.apply(1);
        CHECK(sum == 2);  // 8 Impulse zu je 1 ergeben 2, nicht 0
        CHECK(s.apply(-40) == -10);
        s.factor = 1.0f;
        s.rest = 0.0f;
        CHECK(s.apply(7) == 7);
    }

    std::vector<uint8_t> b;
    // Zeitpunkte der Testbilder (#3581)
    CHECK(d3d::due_shot("10,20", 0, 9) == 0 && d3d::due_shot("10,20", 0, 10) == 10);
    CHECK(d3d::due_shot("10,20", 10, 19) == 0 && d3d::due_shot("10,20", 10, 25) == 20 &&
          d3d::due_shot("x", 0, 99) == 0);
    CHECK(re::parse_hex("e8 9b 00 00 00", b) && b.size() == 5 && b[0] == 0xe8 && b[1] == 0x9b);
    CHECK(re::parse_hex("a1A0185b00c3", b) && b.size() == 6 && b[1] == 0xa0 && b[5] == 0xc3);
    CHECK(!re::parse_hex("e8 9", b));
    CHECK(!re::parse_hex("zz", b));

    CHECK(re::listed("all", "locale_load"));
    CHECK(re::listed("a,locale_load,b", "locale_load"));
    CHECK(!re::listed("locale_load_x", "locale_load"));
    CHECK(!re::listed("", "locale_load"));
    CHECK(re::listed("a,0x500000-0x510000", "x", 0x50abcd));
    CHECK(!re::listed("0x500000-0x510000", "x", 0x510000));
    CHECK(!re::listed("0x500000-0x510000", "x"));

    // RE_REDIRECT: Zeiger wird nur umgebogen, wenn er den Originalwert hat und der owner nicht per STTA_RE_OFF aus ist.
    {
        static uint32_t ok_slot = 0x551fdd, wrong_slot = 0x123456, off_slot = 0x551fdd;
        static int target = 0;
        ok_slot = off_slot = 0x551fdd;
        wrong_slot = 0x123456;
        const size_t registered = re::redirects().size();
        const auto at = [](uint32_t& s) { return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&s)); };
        re::register_redirect(at(ok_slot), &target, 0x551fdd, "redir_ok");
        re::register_redirect(at(wrong_slot), &target, 0x551fdd, "redir_wrong");
        re::register_redirect(at(off_slot), &target, 0x551fdd, "redir_off");
        re::install_all("redir_off");
        CHECK(ok_slot == static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&target)));
        CHECK(wrong_slot == 0x123456);
        CHECK(off_slot == 0x551fdd);
        re::redirects().resize(registered);  // die Anmeldungen gehören nur diesem Durchgang
        re::redirects().shrink_to_fit();
    }

    // D3D_HOOK-Byteprüfung bei verschoben geladener DLL: SPPD_SetTerrainAmbientColour 0x1000e8d0 mit Rand 3 Byte,
    // absolute Adresse 0x1002847c an 0x1000e8d5 (ganz im Fenster) und eine zweite an 0x1000e8db (ragt hinaus).
    {
        const intptr_t delta = 0x1340000 - 0x10000000;
        const uint32_t moved = 0x1002847c + static_cast<uint32_t>(delta);
        uint8_t win[15] = {0xcc, 0xcc, 0xcc, 0x8b, 0x4c, 0x24, 0x04, 0xa1, 0, 0, 0, 0, 0x89, 0x0d, 0x11};
        std::memcpy(win + 8, &moved, 4);
        const std::vector<uint32_t> relocs = {0x1000e8d5, 0x1000e8db};
        d3d::unrelocate(win, sizeof win, 0x1000e8cd, relocs, delta);
        const uint8_t file[] = {0x8b, 0x4c, 0x24, 0x04, 0xa1, 0x7c, 0x84, 0x02, 0x10};
        CHECK(std::memcmp(win + 3, file, sizeof file) == 0);
        CHECK(win[12] == 0x89 && win[13] == 0x0d && win[14] == 0x11);  // ragt hinaus: unverändert
        uint8_t same[15];
        std::memcpy(same, win, sizeof same);
        d3d::unrelocate(same, sizeof same, 0x1000e8cd, relocs, 0);
        CHECK(std::memcmp(same, win, sizeof same) == 0);  // delta 0: nichts zu tun
    }

    // Windows 10/11: QPC 10 MHz, 10 ms, TSC 3,39 GHz
    CHECK(re::tsc_rate(33'930'000, 10'000'000, 100'000) == 3'393'000'000u);
    // Windows XP mit TSC als QPC: Frequenz über 2^31 (hier stürzt das Original ab)
    CHECK(re::tsc_rate(32'000'000, 3'200'000'000ull, 32'000'000) == 3'200'000'000u);
    // PM-Timer (3,579545 MHz)
    uint32_t pm = re::tsc_rate(32'145'000, 3'579'545, 35'795);
    CHECK(pm > 3'214'000'000u && pm < 3'215'000'000u);
    // 5 GHz: begrenzt statt Überlauf
    CHECK(re::tsc_rate(50'000'000, 10'000'000, 100'000) == 0xFFFFFFFFu);
    // nicht messbar
    CHECK(re::tsc_rate(1, 10'000'000, 0) == 0);
    // Rest-Multiplikation läuft über, double-Zweig
    CHECK(re::tsc_rate(0xFFFFFFFFull, 0xFFFFFFFFFFull, 0x1FFFFFFFFull) == 0xFFFFFFFFu);

    // Pool-Allokator: anlegen, teilen, in jeder Reihenfolge verschmelzen
    {
        alignas(4) static uint8_t mem[4096 + 3];
        namespace h = re::heap;
        h::Pool* pool = h::init(mem + 1, 4096, "Test");  // unausgerichteter Start wird ausgerichtet
        CHECK(pool && reinterpret_cast<uintptr_t>(pool) % 4 == 0 && std::strcmp(pool->name, "Test") == 0);
        const uint32_t whole = pool->total - 0x68;
        CHECK(pool->free == &pool->first && pool->first.size == whole);
        CHECK(h::alloc(pool, 0, 0) == nullptr);
        CHECK(h::alloc(pool, whole + 1, 0) == nullptr);
        void* a = h::alloc(pool, 10, 2);  // auf 12 gerundet, Kennung 2
        void* blk = h::alloc(pool, 100, 0);
        void* c = h::alloc(pool, 200, 0);
        CHECK(a && blk && c && static_cast<uint8_t*>(blk) == static_cast<uint8_t*>(a) + 12 + 0x10);
        CHECK(h::at(a, static_cast<uint32_t>(-0x10))->size == (12u | 2 | 1));
        CHECK(h::at(a, static_cast<uint32_t>(-0x10))->next == pool);
        CHECK(h::free(static_cast<uint8_t*>(blk) + 1) == 0 && h::free(nullptr) == 0);
        CHECK(h::free(blk) == 1);                     // Mitte: neuer Freiblock
        CHECK(h::alloc(pool, 100, 0) == blk);         // First Fit nimmt ihn wieder
        CHECK(h::free(blk) == 1 && h::free(a) == 1);  // a verschmilzt mit b
        CHECK(h::free(c) == 1);                       // c verschmilzt mit a+b und dem Rest
        CHECK(pool->free && pool->free->size == whole && pool->free->next == nullptr);
        void* d = h::alloc(pool, whole, 0);  // passt genau, kein Teilen
        CHECK(d && pool->free == nullptr && h::alloc(pool, 4, 0) == nullptr);
        CHECK(h::free(d) == 1 && pool->free->size == whole);
    }

    // Mausfix: Windows-Cursor im Fenster auf den Cursorbereich des Spiels
    {
        auto p = re::cursor_to_game(320, 240, 640, 480, 0, 0, 640, 480);
        CHECK(p.x == 320 && p.y == 240);
        p = re::cursor_to_game(640, 480, 1280, 960, 10, 20, 640, 480);  // doppelt so großes Fenster
        CHECK(p.x == 330 && p.y == 260);
        p = re::cursor_to_game(151, 150, 960, 720, 0, 0, 640, 480);  // factor 1.5, through the pixel centre (RST-5601)
        CHECK(p.x == 101);
        CHECK(p.y == 100);
        p = re::cursor_to_game(-5, 9999, 640, 480, 0, 0, 640, 480);  // außerhalb: begrenzt
        CHECK(p.x == 0 && p.y == 479);
        p = re::cursor_to_game(5, 5, 0, 0, 0, 0, 0, 0);  // Größe 0 ohne Division durch 0
        CHECK(p.x == 0 && p.y == 0);
    }

    // Menü 4:3 mit Rand auf breiterem Bildschirm (d3d::letterbox)
    {
        // Überabtastfaktor (#4022): ganzzahlig Client / Modus, ab 2, höchstens 4
        CHECK(d3d::super_factor_for(3440, 1440, 1146, 480) == 3);
        CHECK(d3d::super_factor_for(3440, 1440, 1720, 720) == 2);
        CHECK(d3d::super_factor_for(3440, 1440, 1280, 720) == 2);
        CHECK(d3d::super_factor_for(1920, 1080, 1920, 1080) == 1);
        CHECK(d3d::super_factor_for(1920, 1080, 1280, 720) == 1);
        CHECK(d3d::super_factor_for(3840, 2160, 640, 480) == 4);
        CHECK(d3d::super_factor_for(0, 1080, 640, 480) == 1);
        auto lb = d3d::letterbox(1920, 1080, 640, 480);
        CHECK(lb.x == 240 && lb.y == 0 && lb.w == 1440 && lb.h == 1080);
        lb = d3d::letterbox(1280, 1024, 640, 480);  // 5:4: volle Breite, Rand oben und unten
        CHECK(lb.x == 0 && lb.y == 32 && lb.w == 1280 && lb.h == 960);
        lb = d3d::letterbox(1024, 768, 640, 480);  // gleiches Verhältnis: ganzer Bildschirm
        CHECK(lb.x == 0 && lb.y == 0 && lb.w == 1024 && lb.h == 768);
        lb = d3d::letterbox(800, 600, 0, 0);  // ungültige Quelle: ganzer Bildschirm
        CHECK(lb.x == 0 && lb.y == 0 && lb.w == 800 && lb.h == 600);
    }
    // Unscharfe Ränder (#3321, d3d::blur): gleichmäßiges Bild wird gleichmäßig und halb so hell, 565 und XRGB
    {
        const d3d::blur::Format x8(0xff0000, 0xff00, 0xff, 32), r565(0xf800, 0x7e0, 0x1f, 16);
        static uint32_t src32[120][160];
        for (auto& row : src32)
            for (auto& p : row) p = 0x00c86440;  // 200, 100, 64
        d3d::blur::Grid g;
        d3d::blur::downsample(reinterpret_cast<const uint8_t*>(src32), 160, 120, 160 * 4, x8, g);
        CHECK(g.rgb[0][0][0] == 200 && g.rgb[23][31][1] == 100 && g.rgb[12][16][2] == 64);
        static uint32_t dst32[36][64];
        d3d::blur::upsample_dark(g, reinterpret_cast<uint8_t*>(dst32), 64, 36, 64 * 4, x8);
        CHECK(dst32[0][0] == 0x00643220 && dst32[35][63] == 0x00643220);  // 100, 50, 32
        static uint16_t dst16[10][10];
        d3d::blur::upsample_dark(g, reinterpret_cast<uint8_t*>(dst16), 10, 10, 10 * 2, r565);
        const uint32_t p = dst16[5][5];
        CHECK(r565.r.get(p) / 8 == 100 / 8 && r565.g.get(p) / 4 == 50 / 4 && r565.b.get(p) / 8 == 32 / 8);
    }
    // Fenster und randlos (#3311, d3d::fit, Regeln re-playbook Abschnitt 5)
    {
        auto f = d3d::fit(2560, 1440, 640, 480);  // Faktor 3 genau
        CHECK(f.x == 320 && f.y == 0 && f.w == 1920 && f.h == 1440);
        f = d3d::fit(1920, 1080, 640, 480);  // 2,25: abrunden auf 2
        CHECK(f.x == 320 && f.y == 60 && f.w == 1280 && f.h == 960);
        f = d3d::fit(2400, 1350, 640, 480);  // 2,8125: aufrunden auf 3 ragt 6,7 % über die Höhe, also 3
        CHECK(f.w == 1920 && f.h == 1440 && f.y == -45);
        f = d3d::fit(1000, 900, 640, 480);  // 1,5625: abrunden auf 1 wäre unter 75 %, also gebrochen
        CHECK(f.w == 1000 && f.h == 750);
        f = d3d::fit(1280, 720, 1280, 720);  // gleiche Größe: Faktor 1
        CHECK(f.x == 0 && f.y == 0 && f.w == 1280 && f.h == 720);
        f = d3d::fit(1280, 720, 2560, 1440);  // verkleinert, gebrochen
        CHECK(f.w == 1280 && f.h == 720);
    }

    // Prüfsumme der Spielstände: Summe aller Bytes
    {
        const uint8_t data[] = {1, 2, 3, 250};
        CHECK(re::byte_sum(data, 4) == 256);
        CHECK(re::byte_sum(data, 0) == 0);
        CHECK(re::byte_sum(data, -1) == 0);
    }

    // Ringliste: sortiertes Einfügen (gleiche Schlüssel dahinter), Umhängen, Herausnehmen
    {
        namespace l = re::list;
        struct Item {
            l::Node n;
            uint32_t key;
        };
        l::Node la, lb;
        Item x[4] = {{{}, 5}, {{}, 2}, {{}, 5}, {{}, 9}};
        CHECK(l::init(&la) && l::empty(&la) && !l::first(&la) && l::count(&la) == 0 && l::init(nullptr) == 0);
        for (auto& i : x) l::insert_sorted(&la, &i.n);
        CHECK(l::count(&la) == 4 && l::first(&la) == &x[1].n && l::last(&la) == &x[3].n);
        CHECK(l::next(&la, &x[0].n) == &x[2].n && l::next(&la, &x[3].n) == nullptr);  // 5 vor der späteren 5
        CHECK(l::next_wrap(&la, &x[3].n) == &x[1].n && l::prev(&la, &x[1].n) == nullptr);
        l::init(&lb);
        CHECK(l::append_all(&lb, &la) == &lb && l::empty(&la) && l::count(&lb) == 4 && l::last(&lb) == &x[3].n);
        CHECK(l::remove(&x[0].n) && x[0].n.next == &x[0].n && l::count(&lb) == 3);
        CHECK(l::take_first(&lb) == &x[1].n && l::first(&lb) == &x[2].n && lb.next->prev == &lb);
        l::insert_after(&lb, &x[0].n);
        CHECK(l::first(&lb) == &x[0].n && l::prev(&lb, &x[2].n) == &x[0].n);
        CHECK(l::append_all(&lb, &la) == &lb && l::count(&lb) == 3);  // leere Quelle: nichts
    }

    // Bewegungsbegrenzung (0x536d60, 0x536eb0): Betrag kürzen, Achsen klemmen, Beschleunigung nullen
    {
        namespace m = re::motion;
        alignas(4) uint8_t owner[0x70] = {}, n[0x120] = {};
        auto f = [&](int off) -> float& { return m::field<float>(n, off); };
        CHECK(m::clamp_velocity(nullptr) == 0 && m::clamp_velocity(n) == 0);  // ohne Eigentümer +0xe4
        m::field<void*>(n, 0xe4) = owner;
        m::field<uint32_t>(n, 0x98) = 0x08 | 0x10 | 0x40 | 0x100;
        f(0x34) = 3;
        f(0x38) = 4;
        f(0x3c) = -9;
        f(0x40) = 1;
        f(0x48) = 1;
        f(0x70) = 2.5f;
        f(0x74) = 2;
        CHECK(m::clamp_velocity(n) == 1);
        CHECK(f(0x34) == 1.5f && f(0x38) == 2.0f && f(0x40) == 0 && f(0x3c) == -2 && f(0x48) == 0);
        f(0x58) = 5;
        f(0x64) = 1;
        f(0x78) = 1;
        f(0x5c) = 7;
        f(0x68) = 1;
        f(0x60) = -0.5f;
        f(0x6c) = 1;
        f(0x80) = 1;
        CHECK(m::clamp_spin(n) == 1 && f(0x58) == 1 && f(0x64) == 0 && f(0x5c) == 7 && f(0x68) == 1 && f(0x6c) == 1);
        m::field<uint32_t>(owner, 0x68) = 0x20;  // Eigentümer angehalten: nichts ändern, trotzdem 1
        f(0x34) = 30;
        CHECK(m::clamp_velocity(n) == 1 && f(0x34) == 30);
    }

    // Punkt mal Matrix (0x53c760): Zeilenvektor, Verschiebung in m[12..14], Ausgabe darf die Eingabe sein
    {
        float m[16] = {0, 1, 0, 0, -1, 0, 0, 0, 0, 0, 2, 0, 10, 20, 30, 1};
        float v[3] = {1, 2, 3};
        re::motion::vec3_transform(m, v, v);
        CHECK(v[0] == 8 && v[1] == 21 && v[2] == 36);
    }

    // stta-image.bin (#3175): nur Rümpfe ersetzter Funktionen im Abschnitt löschen, Rest bleibt
    {
        uint8_t file[0x40];
        std::memset(file, 0x11, sizeof file);
        const re::Body bodies[] = {
            {0x1000, 0x1000, 0x1003},  // ersetzt: Datei 0x10..0x13
            {0x1008, 0x1008, 0x100b},  // nicht ersetzt
            {0x1000, 0x1012, 0x1015},  // zweiter Bereich derselben Funktion: Datei 0x22..0x25
            {0x1030, 0x1030, 0x1031},  // außerhalb des Abschnitts (0x1000 + 0x20)
        };
        size_t n = re::wipe_bodies(file, sizeof file, 0x1000, 0x10, 0x20, bodies,
                                   [](uint32_t e) { return e == 0x1000 || e == 0x1030; });
        CHECK(n == 8);
        CHECK(file[0x0f] == 0x11 && file[0x10] == 0xcc && file[0x13] == 0xcc && file[0x14] == 0x11);
        CHECK(file[0x18] == 0x11 && file[0x21] == 0x11 && file[0x22] == 0xcc && file[0x25] == 0xcc);
        CHECK(file[0x26] == 0x11 && file[0x30] == 0x11 && file[0x31] == 0x11);
    }

    // Startweg von stta.exe (#3175): Image, sobald stta-image.bin da ist; STTA_IMAGE=0, Off und Poison erzwingen Hooks
    {
        using launcher::use_image;
        CHECK(use_image(true, "", false) && !use_image(false, "", false));
        CHECK(use_image(false, "1", false) && !use_image(true, "0", false));
        CHECK(!use_image(true, "", true) && !use_image(true, "1", true));
        CHECK(use_image(true, "10", false) && !use_image(false, "10", false));
    }
}

int main() {
    limit_test_memory();  // Handbuch 18
#ifdef _DEBUG
    // Nie ein Dialog auf dem Desktop (Handbuch 18 und 26): Meldungen der Debug-Laufzeit gehen nach stderr.
    for (const int kind : {_CRT_WARN, _CRT_ERROR, _CRT_ASSERT}) {
        _CrtSetReportMode(kind, _CRTDBG_MODE_FILE);
        _CrtSetReportFile(kind, _CRTDBG_FILE_STDERR);
    }
#endif
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    const long long leaked = re::leaked_bytes(run_all);
    if (leaked > 0) {
        std::printf("FEHLER Speicherleck, %lld Byte\n", leaked);
        ++g_fail;
    }
    std::printf(g_fail ? "%d Fehler\n" : "alle Tests ok\n", g_fail);
    return g_fail ? 1 : 0;
}
