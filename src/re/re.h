// Grundgerüst der Nachbauten: Hooks auf Originalfunktionen, Zugriff auf Globals und Originalfunktionen.
//
// Jede nachgebaute Funktion steht in src/re/game/<subsystem>.cpp und wird direkt darunter mit
//   RE_HOOK(0xADRESSE, funktion, "erwartete Bytes am Anfang der Originalfunktion");
// registriert. Beim Laden der DLL springt die Originalfunktion per JMP auf den Nachbau, aber nur, wenn die
// erwarteten Bytes stimmen (sonst bleibt das Original aktiv, Eintrag im stta-re.log).
// Adressen gelten für den Nvidia-Stand (StarshipTroopers.exe SHA256 e0a4c8ad...).
#pragma once
#include <cstdint>
#include <cstdlib>
#include <span>
#include <string_view>
#include <vector>

namespace re {

struct Hook {
    uint32_t addr;
    void* fn;
    const char* name;
    const char* expect;
};

std::vector<Hook>& hooks();
int register_hook(uint32_t addr, void* fn, const char* name, const char* expect);

// Zeiger in einer Datentabelle (Scope-Tabelle, Rückruftabelle), der auf Originalcode zeigt, auf den Nachbau umbiegen.
// Für Stücke, die kein JMP-Hook ersetzen kann (kürzer als 5 Byte, oder die Tabelle zeigt mitten hinein).
// Nur, wenn der Zeiger noch den Originalwert old hat. owner: Name des RE_HOOK, mit dem er per STTA_RE_OFF ausgeht.
struct Redirect {
    uint32_t ref;
    void* fn;
    uint32_t old;
    const char* owner;
};
std::vector<Redirect>& redirects();
int register_redirect(uint32_t ref, void* fn, uint32_t old, const char* owner);

// Hex-Bytes wie "e8 9b 00 00 00" oder "e89b000000" lesen; false bei ungültiger Eingabe.
bool parse_hex(std::string_view text, std::vector<uint8_t>& out);
// true, wenn name in der Komma-Liste steht, die Liste "all" ist oder addr in einem Eintrag "0xVON-0xBIS" liegt (VON
// einschließlich, BIS ausschließlich; zum Halbieren ganzer Adressbereiche).
bool listed(std::string_view list, std::string_view name, uint32_t addr = 0);
// Alle registrierten Hooks prüfen und setzen. disabled: Komma-Liste (Umgebungsvariable STTA_RE_OFF).
// image: eigenes Image aus stta-image.bin, dort sind die Rümpfe gelöscht; der Bytevergleich entfällt (die
// SHA256-Prüfung in re_make_image steht dafür).
int install_all(std::string_view disabled, bool image = false);
// Prüfmodus STTA_RE_POISON=<datei>: Rümpfe ersetzter Funktionen mit 0xCC füllen (Zeilen "eingang von bis", hex,
// wie work/bodies.txt), außer dem JMP am Eingang. Läuft danach noch Originalcode, hält das Spiel dort an.
int poison_bodies(const char* path);

void log(const char* fmt, ...);
void log_open(const char* path);

// Original-Global an fester Adresse.
template <class T>
inline T& global(uint32_t addr) {
    return *reinterpret_cast<T*>(static_cast<uintptr_t>(addr));
}

// Originalfunktion an fester Adresse, z.B. re::orig<int __cdecl(int)>(0x401730)(5).
template <class F>
inline F* orig(uint32_t addr) {
    return reinterpret_cast<F*>(static_cast<uintptr_t>(addr));
}

// Modul, aus dem das Spiel seine Ressourcen lädt (String-Tabelle 1/2, Icon 0x90, Dialoge 0x91 bis 0x94).
// Hook-Betrieb: hInstance der Original-Exe (Global 0x5bc838, gesetzt von set_instance 0x533ac0). Im eigenen Image ist
// hInstance der Wirt (stta.exe), die Ressourcen liegen dann in stta-image.bin, das set_resource_module als
// Datendatei-Modul einträgt. docs/architektur.md, Schritt 4.
void* resource_module();
void set_resource_module(void* module);

// Im Hintergrund-Modus SetFocus und SetWindowPos in der Importtabelle der Exe bei base umbiegen (dllmain.cpp).
void background_imports(uint8_t* base);

// Testmodus STTA_RE_BACKGROUND=1 (tools/run.ps1 setzt ihn): Fenster ohne Aktivierung öffnen und das Spiel immer als
// aktiv behandeln, damit Testläufe dem Benutzer nicht den Fokus nehmen und trotzdem weiterzeichnen.
inline bool background_mode() {
    static const bool on = [] {
        char v[8] = {};
        size_t n = 0;
        return getenv_s(&n, v, sizeof v, "STTA_RE_BACKGROUND") == 0 && v[0] == '1';
    }();
    return on;
}

// UI-Skalierung im Einsatz (src/re/game/ui_scale.cpp, #4022): Faktor wechseln, Testschalter STTA_RE_SCALE.
bool ui_scale_apply(int factor);
// Bildschirmgroße Ansichtsknoten von alt auf neu umsetzen, Anzahl der geänderten.
int view_nodes_resize(void* display, float old_w, float old_h, float new_w, float new_h);
void ui_scale_test_tick();
// Esc-Menü (text_52.cpp): Zeile "UI Scale" mit Wert; Klick wechselt zum nächsten Faktor. Beschriftung nach buf.
const char* ui_scale_label(char* buf, size_t size);
void ui_scale_cycle();
bool input_mouse_state(int* x, int* y, bool* pressed, int* area_w, int* area_h);
void input_set_mouse_area(int w, int h);
// Taste dik in delay_reads Lesevorgängen der Tastatur für count Lesevorgänge drücken.
void input_inject_key(int dik, int delay_reads, int count);

}  // namespace re

#define RE_CAT2(a, b) a##b
#define RE_CAT(a, b) RE_CAT2(a, b)
#define RE_HOOK(addr, fn, expect)                 \
    static const int RE_CAT(re_hook_, __LINE__) = \
        ::re::register_hook(addr, reinterpret_cast<void*>(&(fn)), #fn, (expect))
#define RE_REDIRECT(ref, fn, old, owner)              \
    static const int RE_CAT(re_redirect_, __LINE__) = \
        ::re::register_redirect(ref, reinterpret_cast<void*>(&(fn)), (old), #owner)
