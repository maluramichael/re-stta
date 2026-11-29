// CRT-Funktionen der Exe aus 0x554000 bis 0x555fff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Enthalten: strcpy, strcat, Rückruf bei Speichermangel, Zugriff auf die Handle-Tabelle der Dateideskriptoren.
// Nicht nachgebaut: Heap-Interna (0x554727 bis 0x555a20, 0x5546df bis 0x55584a), SEH (0x55443e, 0x55451d), Startcode (0x554196).
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace {
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT

using NewHandler = int(__cdecl*)(size_t);
NewHandler& g_new_handler = re::global<NewHandler>(0x5cab94);

// Tabelle der Dateideskriptoren: 64 Zeiger auf je 32 Einträge zu 8 Byte (Handle, Flags, Byte 5).
int* const g_osfile_table = reinterpret_cast<int*>(0x86b1e0);
unsigned& g_osfile_count = re::global<unsigned>(0x86b2e0);
int& g_dos_error_5ca9ac = re::global<int>(0x5ca9ac);  // wird bei ungültigem Deskriptor auf 9 gesetzt
int& g_dos_error_5ca9b0 = re::global<int>(0x5ca9b0);  // wird dabei auf 0 gesetzt
int& g_std_handles_mode_5ada04 = re::global<int>(0x5ada04);  // 1: SetStdHandle für Deskriptor 0 bis 2 nachziehen

uint8_t* osfile_entry(unsigned fh) {
    return reinterpret_cast<uint8_t*>(g_osfile_table[static_cast<int>(fh) >> 5]) + (fh & 0x1f) * 8;
}
int& entry_handle(uint8_t* e) { return *reinterpret_cast<int*>(e); }

int bad_descriptor() {
    g_dos_error_5ca9b0 = 0;
    g_dos_error_5ca9ac = 9;
    return -1;
}

// Nur wenn g_std_handles_mode_5ada04 == 1 und der Deskriptor 0, 1 oder 2 ist: SetStdHandle(-10, -11, -12).
void sync_std_handle(unsigned fh, HANDLE h) {
    if (g_std_handles_mode_5ada04 != 1) return;
    if (fh == 0) {
        SetStdHandle(static_cast<DWORD>(-10), h);
    } else if (fh == 1) {
        SetStdHandle(static_cast<DWORD>(-11), h);
    } else if (fh == 2) {
        SetStdHandle(static_cast<DWORD>(-12), h);
    }
}
}  // namespace

// FUNCTION: STTA 0x555b80
char* __cdecl crt_strcpy_555b80(char* dst, const char* src) {
    char* d = dst;
    while ((*d++ = *src++) != 0) {
    }
    return dst;
}
RE_HOOK(0x555b80, crt_strcpy_555b80, "57 8b 7c 24 08 eb 6a");

// FUNCTION: STTA 0x555b90
char* __cdecl crt_strcat_555b90(char* dst, const char* src) {
    char* d = dst;
    while (*d != 0) ++d;
    while ((*d++ = *src++) != 0) {
    }
    return dst;
}
RE_HOOK(0x555b90, crt_strcat_555b90, "8b 4c 24 04 57 f7 c1 03 00 00 00");

// Ruft den Handler bei Speichermangel (Zeiger in 0x5cab94) auf: 1, wenn er vorhanden ist und etwas ungleich 0 liefert.
// FUNCTION: STTA 0x5546c4
int __cdecl crt_call_new_handler_5546c4(size_t size) {
    if (g_new_handler != nullptr && g_new_handler(size) != 0) return 1;
    return 0;
}
RE_HOOK(0x5546c4, crt_call_new_handler_5546c4, "a1 94 ab 5c 00 85 c0 74 0f");

// Win32-Handle zum Deskriptor, sonst -1 mit Fehlerwerten 0 und 9.
// FUNCTION: STTA 0x555e71
int __cdecl crt_get_osfhandle_555e71(unsigned fh) {
    if (fh < g_osfile_count) {
        uint8_t* e = osfile_entry(fh);
        if (e[4] & 1) return entry_handle(e);
    }
    return bad_descriptor();
}
RE_HOOK(0x555e71, crt_get_osfhandle_555e71, "8b 44 24 04 3b 05 e0 b2 86 00");

// Trägt ein Handle für einen freien Deskriptor (Handle -1) ein.
// FUNCTION: STTA 0x555d80
int __cdecl crt_set_osfhandle_555d80(unsigned fh, HANDLE h) {
    if (fh < g_osfile_count) {
        uint8_t* e = osfile_entry(fh);
        if (entry_handle(e) == -1) {
            sync_std_handle(fh, h);
            entry_handle(e) = reinterpret_cast<int>(h);
            return 0;
        }
    }
    return bad_descriptor();
}
RE_HOOK(0x555d80, crt_set_osfhandle_555d80, "8b 44 24 04 56 3b 05 e0 b2 86 00");

// Gibt den Handle-Eintrag eines offenen Deskriptors frei (Handle -1).
// FUNCTION: STTA 0x555df7
int __cdecl crt_free_osfhnd_555df7(unsigned fh) {
    if (fh < g_osfile_count) {
        uint8_t* e = osfile_entry(fh);
        if ((e[4] & 1) && entry_handle(e) != -1) {
            sync_std_handle(fh, nullptr);
            entry_handle(osfile_entry(fh)) = -1;
            return 0;
        }
    }
    return bad_descriptor();
}
RE_HOOK(0x555df7, crt_free_osfhnd_555df7, "8b 4c 24 04 56 3b 0d e0 b2 86 00");

// Sucht einen freien Deskriptor, legt bei Bedarf einen neuen Block mit 32 Einträgen an. -1, wenn keiner frei ist.
// FUNCTION: STTA 0x555ceb
int __cdecl crt_alloc_osfhnd_555ceb() {
    const int slot_count = 64;
    for (int slot = 0; slot < slot_count; ++slot) {
        uint8_t* block = reinterpret_cast<uint8_t*>(g_osfile_table[slot]);
        if (block == nullptr) {
            block = static_cast<uint8_t*>(crt_malloc(0x100));
            if (block == nullptr) return -1;
            g_osfile_count += 0x20;
            g_osfile_table[slot] = reinterpret_cast<int>(block);
            for (uint8_t* e = block; e < block + 0x100; e += 8) {
                e[4] = 0;
                entry_handle(e) = -1;
                e[5] = 0x0a;
            }
            return slot << 5;
        }
        for (uint8_t* e = block; e < block + 0x100; e += 8) {
            if ((e[4] & 1) == 0) {
                entry_handle(e) = -1;
                return static_cast<int>((e - block) >> 3) + slot * 0x20;
            }
        }
    }
    return -1;
}
RE_HOOK(0x555ceb, crt_alloc_osfhnd_555ceb, "53 56 57 83 cb ff 33 ff 33 f6");
