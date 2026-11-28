// INI-Leser für Abschnitte mit Schlüsseln line0, line1, ... (localedata, weitere Aufrufer 0x51e130, 0x52b5d0).
// Beleg: ghidra/dump.py 0x403820, Beschreibung in docs/grundbibliothek.md.
#include "re.h"

#include <windows.h>

#include <cstdio>

namespace {
int& g_ini_max = re::global<int>(0x5b1b2c);      // letzter Parameter; -1 = ohne Abbruch bei leeren Werten
int& g_ini_empty = re::global<int>(0x5b1bac);    // Zähler leerer Werte
int& g_ini_line = re::global<int>(0x5b1ba8);     // aktuelle Zeilennummer
}  // namespace

using IniLineCallback = int __cdecl(const char* value, void* ctx, void* user);

// Ruft cb(wert, ctx, user) für line0, line1, ... bis cb 0 liefert. Ist max nicht -1, endet das Lesen auch nach
// mehr als 10 leeren Werten (fehlende Schlüssel liefern "").
// FUNCTION: STTA 0x403820
void __cdecl ini_read_section(const char* path, const char* section, IniLineCallback* cb, void* ctx, void* user,
                              int max) {
    char key[260];
    char value[1000];
    g_ini_max = max;
    g_ini_empty = 0;
    g_ini_line = 0;
    for (;;) {
        std::snprintf(key, sizeof key, "line%d", g_ini_line);
        DWORD n = GetPrivateProfileStringA(section, key, "", value, sizeof value, path);
        if (n == 0 && g_ini_max != -1 && ++g_ini_empty > 10) return;
        if (!cb(value, ctx, user)) return;
        ++g_ini_line;
    }
}
RE_HOOK(0x403820, ini_read_section, "8b 44 24 18 81 ec ec 04 00 00 a3 2c 1b 5b 00");
