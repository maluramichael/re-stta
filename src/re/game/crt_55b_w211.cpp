// CRT-Funktionen der Exe aus 0x554000 bis 0x555fff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Enthalten (Welle 21, Paket 3): Suche nach dem zweiten Feld in der 12-Byte-Tabelle bei 0x5ade58 (für raise).
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
// Tabelle mit 12-Byte-Einträgen, Anzahl in 0x5aded8.
int* const g_keyed_table_5ade58 = reinterpret_cast<int*>(0x5ade58);
int& g_keyed_table_count_5aded8 = re::global<int>(0x5aded8);
}  // namespace

// Eintrag der 12-Byte-Tabelle bei 0x5ade58 suchen, dessen zweites Feld gleich key ist; gibt den Eintrag oder 0 zurück.
// Die Anzahl wird nur einmal am Anfang gelesen.
// FUNCTION: STTA 0x555a20
int* __cdecl fn_555a20(int key) {
    const int count = g_keyed_table_count_5aded8;
    int* p = g_keyed_table_5ade58;
    if (p[1] != key) {
        int* const end = g_keyed_table_5ade58 + count * 3;
        do {
            p += 3;
            if (p >= end) break;
        } while (p[1] != key);
    }
    int* const end = g_keyed_table_5ade58 + count * 3;
    if (p < end && p[1] == key) return p;
    return nullptr;
}
RE_HOOK(0x555a20, fn_555a20, "8b 54 24 04 8b 0d d8 de 5a 00");
