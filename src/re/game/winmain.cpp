// Programmstart: WinMain mit Startschaltern und Hauptschleife, dazu kleine Helfer.
// Beleg: ghidra/dump.py 0x401b10 (WinMain, vom CRT-Start 0x54eb3a aufgerufen) und die einzelnen Adressen,
// Beschreibung in docs/start-und-schleife.md.
#include "re.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstring>

namespace {

// Startschalter und Zustand
int& g_sound_enabled = re::global<int>(0x5baf34);         // "sound %d", Standard 1
int& g_sound_device = re::global<int>(0x5baf2c);          // "sounddevice %d"
int& g_sound_software_only = re::global<int>(0x5baf30);   // "soundsoftwareonly"
int& g_sound_latency = re::global<int>(0x5baf38);         // "soundsetlatency %d"
int& g_no_movies = re::global<int>(0x5b1b28);             // "nomovies"
int& g_log_enabled = re::global<int>(0x5bc1bc);           // "debuglog"
int& g_input_exclusive = re::global<int>(0x5ac65c);       // 0 mit "nonexclusive"
int& g_quit_requested = re::global<int>(0x5bc834);
int& g_cd_check_skip = re::global<int>(0x5b1770);         // != 0: Spiel startet auch ohne CD (Setzer unbekannt)
const char*& g_build_time = re::global<const char*>(0x560b88);  // "20:44:01"
const char*& g_build_date = re::global<const char*>(0x560b84);  // "Oct 29 2001"
const char*& g_build_type = re::global<const char*>(0x560b8c);  // "Final"
char (&g_build_version)[4] = re::global<char[4]>(0x560bb0);     // "1.1"
char (&g_va_buffer)[1024] = re::global<char[1024]>(0x5bc420);

auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const log_create = re::orig<int __cdecl()>(0x532000);
auto* const options_read = re::orig<void __cdecl(void* options)>(0x402f90);        // liest "Options" aus der Registry
auto* const sub_402fe0 = re::orig<void __cdecl(void* options)>(0x402fe0);
auto* const cd_check = re::orig<int __cdecl()>(0x4012b0);                         // Laufwerk "Troopers" vorhanden?
auto* const install_option_cdsound = re::orig<void __cdecl()>(0x4011d0);
auto* const install_option_cdmusic = re::orig<void __cdecl()>(0x401240);
auto* const install_option_cdvideo = re::orig<void __cdecl()>(0x401160);
auto* const engine_init = re::orig<int __cdecl(HINSTANCE)>(0x533910);             // CoInitialize, Pools, Systeme
auto* const sub_534020 = re::orig<void __cdecl(const char* path)>(0x534020);      // bekommt EXPORT/Pows/tset.dat
auto* const sub_534060 = re::orig<void __cdecl(const char* path)>(0x534060);      // bekommt EXPORT/Pows/qtset.dat
auto* const sub_5340a0 = re::orig<void __cdecl(const char* path)>(0x5340a0);      // bekommt EXPORT/Pows/materials.dat
auto* const game_init = re::orig<int __cdecl()>(0x401e70);                        // "STMAIN: Initialising game..."
auto* const sub_52b970 = re::orig<void __cdecl(int index, int value)>(0x52b970);  // mit "cbugeye": (4, 1)
auto* const game_frame = re::orig<void __cdecl()>(0x402240);                      // ein Frame, wenn keine Nachricht anliegt
auto* const game_shutdown = re::orig<void __cdecl()>(0x402100);                   // "STMAIN: Deinitialising game..."
auto* const engine_shutdown = re::orig<void __cdecl()>(0x533aa0);

// "name %d" hinter dem Schalter lesen; 0, wenn keine Zahl folgt.
int switch_value(const char* found, const char* format) {
    int v = 0;
    return sscanf_s(found, format, &v) == 1 ? v : 0;
}

}  // namespace

// FUNCTION: STTA 0x4042a0
const char* __cdecl build_time() {
    return g_build_time;
}
RE_HOOK(0x4042a0, build_time, "a1 88 0b 56 00 c3");

// FUNCTION: STTA 0x404290
const char* __cdecl build_date() {
    return g_build_date;
}
RE_HOOK(0x404290, build_date, "a1 84 0b 56 00 c3");

// FUNCTION: STTA 0x4042b0
const char* __cdecl build_type() {
    return g_build_type;
}
RE_HOOK(0x4042b0, build_type, "a1 8c 0b 56 00 c3");

// Versionstext, unten im Hauptmenü als "Ver: 1.1".
// FUNCTION: STTA 0x4042c0
const char* __cdecl build_version() {
    return g_build_version;
}
RE_HOOK(0x4042c0, build_version, "b8 b0 0b 56 00 c3");

// printf in einen statischen Puffer (1024 Byte), wie Quakes va().
// FUNCTION: STTA 0x533ff0
const char* __cdecl va_format(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    _vsnprintf_s(g_va_buffer, sizeof g_va_buffer, _TRUNCATE, fmt, ap);
    va_end(ap);
    return g_va_buffer;
}
RE_HOOK(0x533ff0, va_format, "8b 4c 24 04 8d 44 24 08 50 51");

// FUNCTION: STTA 0x533f70
int __cdecl app_quit_requested() {
    return g_quit_requested;
}
RE_HOOK(0x533f70, app_quit_requested, "a1 34 c8 5b 00 c3");

// FUNCTION: STTA 0x402fd0
void* __cdecl options_get() {
    return &re::global<uint8_t>(0x5b18b0);
}
RE_HOOK(0x402fd0, options_get, "b8 b0 18 5b 00 c3");

// FUNCTION: STTA 0x532d80
void __cdecl input_set_exclusive(int exclusive) {
    g_input_exclusive = exclusive;
}
RE_HOOK(0x532d80, input_set_exclusive, "8b 44 24 04 a3 5c c6 5a 00 c3");

// WinMain des Spiels (vom CRT-Start aufgerufen). ABWEICHUNG: In der Build-Zeile übergibt das Original die
// Adresse der Funktion 0x4042c0 statt ihres Ergebnisses an %s; hier die Version. Sichtbar wäre das nie, weil das
// Log zu diesem Zeitpunkt noch aus ist ("debuglog" wird erst danach ausgewertet).
// FUNCTION: STTA 0x401b10
int __stdcall game_winmain(HINSTANCE instance, HINSTANCE, LPSTR cmdline, int) {
    // ABWEICHUNG (#3311): DPI-bewusst vor dem ersten Fenster, sonst zieht Windows bei 125/150 % das Fenster unscharf
    // hoch und meldet Größen in Teilen der echten (re-playbook Abschnitt 4). Per GetProcAddress, XP kennt es nicht.
    if (auto* aware = reinterpret_cast<BOOL(WINAPI*)()>(GetProcAddress(GetModuleHandleA("user32.dll"), "SetProcessDPIAware")))
        aware();
    log_create();
    bt_log(va_format("> Build: %s-%s-%s: [%s]\n", build_type(), build_date(), build_time(), build_version()));
    bt_log("\n");
    bt_log("WinMain: Starting...\n");
    bt_log("CommandLine: [%s]\n", cmdline);
    bt_log("STMAIN: Initialising engine...\n");
    bt_log("STMAIN: Retrieving game options...\n");
    options_read(options_get());
    sub_402fe0(options_get());

    g_sound_enabled = 1;
    if (const char* s = std::strstr(cmdline, "sound")) {
        int v = 0;
        if (sscanf_s(s, "sound %d", &v) == 1) g_sound_enabled = v != 0;
    }
    if (const char* s = std::strstr(cmdline, "sounddevice")) g_sound_device = switch_value(s, "sounddevice %d");
    if (std::strstr(cmdline, "soundsoftwareonly")) g_sound_software_only = 1;
    if (const char* s = std::strstr(cmdline, "soundsetlatency")) g_sound_latency = switch_value(s, "soundsetlatency %d");
    if (std::strstr(cmdline, "nonexclusive")) input_set_exclusive(0);
    if (std::strstr(cmdline, "nomovies")) g_no_movies = 1;
    if (std::strstr(cmdline, "debuglog")) g_log_enabled = 1;
    if (re::background_mode()) g_sound_enabled = 0;  // ABWEICHUNG nur im Testmodus: kein Ton (wie "sound 0")

    // ABWEICHUNG (#3247): Ohne CD bricht das Original hier mit cd_missing_message ab. Der Nachbau startet immer:
    // Liegt die CD "Troopers" ein, gelten die Install-Optionen (Daten von CD) wie im Original, sonst schaltet
    // g_cd_check_skip sie ab und alles kommt aus dem Spielordner (auch CDTexture in 0x4010f0).
    if (!cd_check()) g_cd_check_skip = 1;
    install_option_cdsound();
    install_option_cdmusic();
    install_option_cdvideo();
    if (engine_init(instance) != 1) return 0;

    // Pfade leben bis zum Ende von WinMain, wie im Original (lokale Puffer im WinMain-Rahmen).
    char materials[260], tset[260], qtset[260];
    std::snprintf(materials, sizeof materials, "EXPORT/Pows/%s", "materials.dat");
    std::snprintf(tset, sizeof tset, "EXPORT/Pows/%s", "tset.dat");
    std::snprintf(qtset, sizeof qtset, "EXPORT/Pows/%s", "qtset.dat");
    sub_534020(tset);
    sub_534060(qtset);
    sub_5340a0(materials);
    if (game_init() != 1) return 0;
    if (std::strstr(cmdline, "cbugeye")) sub_52b970(4, 1);

    MSG msg{};
    while (!app_quit_requested()) {
        if (!PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            game_frame();
            continue;
        }
        if (msg.message == WM_QUIT) break;
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    bt_log("WinMain: Finishing...\n");
    game_shutdown();
    engine_shutdown();
    return static_cast<int>(msg.wParam);
}
RE_HOOK(0x401b10, game_winmain, "81 ec 2c 03 00 00 53 56 57 e8 e2 04 13 00");
