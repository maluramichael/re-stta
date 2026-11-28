// Logger der Engine: btlog.log neben der Exe, Debug-Meldungen, fatale Fehler.
// Beleg: ghidra/dump.py 0x531e00 0x531e60 0x531f30 0x531f90 0x532000 0x532110 0x532170 0x5321a0 0x5321d0,
// Beschreibung in docs/grundbibliothek.md.
#include "re.h"

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>

namespace {

int& g_log_enabled = re::global<int>(0x5bc1bc);   // 1 = loggen; gesetzt beim Start (0x401b10)
void*& g_log_file = re::global<void*>(0x5bc1c0);  // FILE* der Original-CRT, nur während eines Schreibvorgangs offen
char (&g_log_path)[MAX_PATH] = re::global<char[MAX_PATH]>(0x5bc0b8);

auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_fflush = re::orig<int __cdecl(void*)>(0x54edab);
auto* const crt_fprintf = re::orig<int __cdecl(void*, const char*, ...)>(0x54e502);
auto* const crt_abort = re::orig<void __cdecl()>(0x54ed94);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);

void format(char (&buf)[1024], const char* fmt, va_list ap) {
    // Original: _vsnprintf(buf, 0x400, ...) mit Abschluss im letzten Byte
    _vsnprintf_s(buf, sizeof buf, _TRUNCATE, fmt, ap);
}

}  // namespace

// FUNCTION: STTA 0x531f90
const char* __cdecl log_path() {
    char drive[4], dir[256], fname[256], ext[256];
    GetModuleFileNameA(nullptr, g_log_path, MAX_PATH);
    _splitpath_s(g_log_path, drive, dir, fname, ext);
    _makepath_s(g_log_path, drive, dir, "btlog", "log");
    return g_log_path;
}
RE_HOOK(0x531f90, log_path, "81 ec 04 03 00 00 68 04 01 00 00");

// FUNCTION: STTA 0x532170
void __cdecl log_close() {
    if (!g_log_file) return;
    crt_fflush(g_log_file);
    crt_fclose(g_log_file);
    g_log_file = nullptr;
}
RE_HOOK(0x532170, log_close, "a1 c0 c1 5b 00 85 c0 74 1e");

// FUNCTION: STTA 0x532110
int __cdecl log_open_append() {
    const char* path = log_path();
    if (!g_log_file) {
        g_log_file = crt_fopen(log_path(), "a");
        if (!g_log_file) {
            char text[512];
            std::snprintf(text, sizeof text, "Unable to create logfile [%s]!", path);
            MessageBoxA(nullptr, text, "Log file error!", MB_ICONWARNING);
            return 0;
        }
    }
    return 1;
}
RE_HOOK(0x532110, log_open_append, "56 e8 7a fe ff ff 8b f0");

// ABWEICHUNG: Das Original übergibt den Text als Format an fprintf; hier "%s", damit '%' im Text nichts anrichtet.
// FUNCTION: STTA 0x5321a0
void __cdecl log_write(const char* text) {
    if (log_open_append() != 1) return;
    crt_fprintf(g_log_file, "%s", text);
    log_close();
}
RE_HOOK(0x5321a0, log_write, "e8 6b ff ff ff 83 f8 01 75 19");

// FUNCTION: STTA 0x5321d0
void __cdecl log_printf(const char* fmt, ...) {
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    format(buf, fmt, ap);
    va_end(ap);
    log_write(buf);
}
RE_HOOK(0x5321d0, log_printf, "8b 4c 24 04 81 ec 00 04 00 00");

// Legt btlog.log neu an und schreibt den Kopf. ABWEICHUNG: Das Original übergibt GetUserNameA eine nicht
// initialisierte Puffergröße, darum blieb "User Name:" leer; hier mit richtiger Größe.
// FUNCTION: STTA 0x532000
int __cdecl log_create() {
    const char* path = log_path();
    g_log_file = crt_fopen(path, "w");
    if (!g_log_file) {
        char text[512];
        std::snprintf(text, sizeof text, "Unable to create logfile [%s]!", path);
        MessageBoxA(nullptr, text, "Log file error!", MB_ICONWARNING);
        return 0;
    }
    log_close();
    char user[260] = {}, computer[16] = {}, windir[260] = {};
    DWORD n = sizeof user;
    GetUserNameA(user, &n);
    n = sizeof computer;
    GetComputerNameA(computer, &n);
    GetWindowsDirectoryA(windir, sizeof windir);
    log_printf(">Blue Tongue Software Log for Starship Troopers.\n\n");
    log_printf(">Windows installed in: %s\n", windir);
    log_printf(">Computer Name: %s\n", computer);
    log_printf(">User Name: %s\n", user);
    std::time_t now = std::time(nullptr);
    char when[64];
    ctime_s(when, sizeof when, &now);
    log_printf(">LOG [%s] created %s\n", log_path(), when);
    return 1;
}
RE_HOOK(0x532000, log_create, "81 ec 20 02 00 00 56 e8 84 ff ff ff");

// FUNCTION: STTA 0x531e00
void __cdecl bt_log(const char* fmt, ...) {
    if (g_log_enabled != 1) return;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    format(buf, fmt, ap);
    va_end(ap);
    OutputDebugStringA(buf);
    log_write(buf);
}
RE_HOOK(0x531e00, bt_log, "a1 bc c1 5b 00 81 ec 00 04 00 00 83 f8 01");

// Meldung als MessageBox "Debug Message" und ins Log (nur bei aktivem Log).
// FUNCTION: STTA 0x531e60
void __cdecl bt_message(const char* fmt, ...) {
    if (g_log_enabled != 1) return;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    format(buf, fmt, ap);
    va_end(ap);
    MessageBoxA(get_main_window(), buf, "Debug Message", MB_ICONWARNING);
    log_write(buf);
}
RE_HOOK(0x531e60, bt_message, "a1 bc c1 5b 00 81 ec 00 04 00 00 83 f8 01");

// Loggt, zeigt die Meldung und bricht ab (CRT abort: "abnormal program termination"). Wie im Original nur bei
// aktivem Log, sonst kehrt die Funktion zurück und das Spiel läuft weiter.
// FUNCTION: STTA 0x531f30
void __cdecl bt_fatal(const char* fmt, ...) {
    if (g_log_enabled != 1) return;
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    format(buf, fmt, ap);
    va_end(ap);
    bt_log("%s", buf);
    bt_message("%s", buf);
    crt_abort();
}
RE_HOOK(0x531f30, bt_fatal, "a1 bc c1 5b 00 81 ec 00 04 00 00 83 f8 01");
