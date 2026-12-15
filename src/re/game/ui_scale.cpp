// UI-Skalierung im Einsatz wechseln (#4022). Der Spielmodus ist Client-Größe geteilt durch den Faktor, unsere D3D.dll
// legt den Rückpuffer mal Faktor an (docs/anzeige.md). Mitten im Einsatz heißt wechseln: neuen Spielmodus über
// restta_set_mode der D3D.dll setzen (SPPD_Modify wirft im Einsatz alle Texturen weg).
#include "ui_scale.h"
#include "re.h"

#include <windows.h>

#include <algorithm>
#include <cstdio>
#include <cstring>

namespace {
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
// Nachricht an alle Empfänger unter 0x5b1b24 (wie change_resolution_640x480_402e80 nach dem Moduswechsel).
auto* const message_deliver_recursive_nodata_538250 = re::orig<int __cdecl(void*, int, int, int)>(0x538250);

// Sendet 0x723 an das HUD-Objekt (global 0x5b7f08): rects_update_screen_4ad1f0 rechnet die Listenversätze der Leisten
// aus der Anzeigegröße neu (Befehle, Einheitenfeld, Waffenfeld). Nur beim Aufbau und bei 0x723 gesetzt.
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);

struct Size {
    int width, height;
};
}  // namespace

namespace re {

// Neuen Spielmodus für den Faktor f setzen. Rückgabe: Spiel läuft mit dem neuen Modus weiter.
bool ui_scale_apply(int f) {
    HWND window = get_main_window();
    RECT rc;
    if (f < 1 || f > 4 || !window || !GetClientRect(window, &rc)) return false;
    Size size{std::max(640, static_cast<int>(rc.right - rc.left) / f),
              std::max(480, static_cast<int>(rc.bottom - rc.top) / f)};
    SYSTEMTIME t;
    GetLocalTime(&t);
    re::log("UI-Skalierung: Faktor %d, Spielmodus %dx%d (Uhrzeit %02d:%02d:%02d)\n", f, size.width, size.height,
            t.wHour, t.wMinute, t.wSecond);
    using Fn = int(__cdecl*)(void*, int, int);
    HMODULE d3d = GetModuleHandleA("d3d.dll");
    auto* set_mode = d3d ? reinterpret_cast<Fn>(GetProcAddress(d3d, "restta_set_mode")) : nullptr;
    void* const display = display_get();
    const float ow = *reinterpret_cast<float*>(static_cast<uint8_t*>(display) + 0x10);
    const float oh = *reinterpret_cast<float*>(static_cast<uint8_t*>(display) + 0x14);
    const int ok = set_mode ? set_mode(display, size.width, size.height) : 0;
    if (ok == 1) {
        int mx, my, mw = 0, mh = 0;
        bool pr;
        re::input_mouse_state(&mx, &my, &pr, &mw, &mh);
        re::input_set_mouse_area(size.width, size.height);
        re::log("UI-Skalierung: Cursorbereich %dx%d -> %dx%d\n", mw, mh, size.width, size.height);
        const int n =
            re::view_nodes_resize(display, ow, oh, static_cast<float>(size.width), static_cast<float>(size.height));
        re::log("UI-Skalierung: %d Ansichtsknoten umgesetzt\n", n);
        message_deliver_recursive_nodata_538250(re::global<void*>(0x5b1b24), 0xe13, 0, 0);
        dispatch_723_if_marked_4a7270();
    }
    re::log("UI-Skalierung: Moduswechsel %s\n", ok == 1 ? "ok" : "fehlgeschlagen");
    return ok == 1;
}

namespace {
int g_pending = 0;  // vorgemerkter Faktor, gesetzt erst nach dem Schließen des Esc-Menüs (nie mitten im Zeichnen)
int g_wait = 0;     // input_poll-Aufrufe bis zum Setzen

int current_factor() {
    RECT rc;
    HWND window = get_main_window();
    if (!window || !GetClientRect(window, &rc)) return 1;
    return re::ui_scale_current_factor(
        static_cast<int>(rc.right - rc.left),
        static_cast<int>(*reinterpret_cast<float*>(static_cast<uint8_t*>(display_get()) + 0x10)));
}
}  // namespace

const char* ui_scale_label(char* buf, size_t size) {
    const int f = g_pending ? g_pending : current_factor();
    if (f <= 1)
        snprintf(buf, size, "UI Scale: Window");
    else
        snprintf(buf, size, "UI Scale: %dx", f);
    return buf;
}

// Klick auf den Eintrag im Esc-Menü: nächsten Faktor vormerken (gesetzt im nächsten input_poll).
void ui_scale_cycle() {
    RECT rc;
    HWND window = get_main_window();
    if (!window || !GetClientRect(window, &rc)) return;
    g_pending = re::ui_scale_next(g_pending ? g_pending : current_factor(), static_cast<int>(rc.right - rc.left),
                                  static_cast<int>(rc.bottom - rc.top));
    // Wechsel bei laufender Mission: erst das Menü schließen (sonst bekommt der Einsatz die Größenmeldung nicht und
    // verliert die Symbole der Leisten), nach dem Wechsel wieder öffnen.
    g_wait = 15;
    re::input_inject_key(0x01, 1, 3);
}

// Testschalter STTA_RE_SCALE="frame:faktor[;frame:faktor]": im Frame den Faktor wechseln (je Aufruf von input_poll).
void ui_scale_test_tick() {
    struct Step {
        int frame, factor;
    };
    static Step steps[8];
    static int count = 0, frame = 0;
    static bool parsed = false;
    if (!parsed) {
        parsed = true;
        char v[256] = {};
        size_t n = 0;
        getenv_s(&n, v, sizeof v, "STTA_RE_SCALE");
        for (char *ctx = nullptr, *part = strtok_s(v, ";", &ctx); part && count < 8;
             part = strtok_s(nullptr, ";", &ctx))
            if (sscanf_s(part, "%d:%d", &steps[count].frame, &steps[count].factor) == 2) ++count;
    }
    if (g_pending && --g_wait <= 0) {
        const int f = g_pending;
        g_pending = 0;
        if (ui_scale_apply(f)) re::input_inject_key(0x01, 15, 3);  // Menü im neuen Spielmodus neu öffnen
    }
    if (!count) return;
    ++frame;
    for (int i = 0; i < count; ++i)
        if (steps[i].frame == frame) ui_scale_apply(steps[i].factor);
}

}  // namespace re
