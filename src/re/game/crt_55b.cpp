// CRT-Funktionen der Exe aus 0x554000 bis 0x555fff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Enthalten: strcpy, strcat, Rückruf bei Speichermangel, Zugriff auf die Handle-Tabelle der Dateideskriptoren.
// Nicht nachgebaut: Heap-Interna (0x5546df bis 0x55584a), SEH (0x55443e, 0x55451d), Startcode (0x554196). 0x555a20
// (Suche in der Signaltabelle für raise) steht in crt_55b_w211.cpp.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT

using NewHandler = int(__cdecl*)(size_t);
NewHandler& g_new_handler = re::global<NewHandler>(0x5cab94);

// Tabelle der Dateideskriptoren: 64 Zeiger auf je 32 Einträge zu 8 Byte (Handle, Flags, Byte 5).
int* const g_osfile_table = reinterpret_cast<int*>(0x86b1e0);
unsigned& g_osfile_count = re::global<unsigned>(0x86b2e0);
int& g_dos_error_5ca9ac = re::global<int>(0x5ca9ac);         // wird bei ungültigem Deskriptor auf 9 gesetzt
int& g_dos_error_5ca9b0 = re::global<int>(0x5ca9b0);         // wird dabei auf 0 gesetzt
int& g_std_handles_mode_5ada04 = re::global<int>(0x5ada04);  // 1: SetStdHandle für Deskriptor 0 bis 2 nachziehen

uint8_t* osfile_entry(unsigned fh) {
    return reinterpret_cast<uint8_t*>(g_osfile_table[static_cast<int>(fh) >> 5]) + (fh & 0x1f) * 8;
}
int& entry_handle(uint8_t* e) {
    return *reinterpret_cast<int*>(e);
}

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

// ---- Welle 15 (Paket w15_12): Meldung bei Laufzeitfehler, raise, commit, mbctoupper, sopen.
// 0x554064 seit Welle 21 am Dateiende. Heap-Init (0x5541c3, 0x55430b) und Heap-Interna (0x5553c0, 0x5554d9,
// 0x55551e) seit Welle X (#3174) in crt_rest_1.cpp bis crt_rest_3.cpp.

namespace {
auto* const crt_map_oserr_551da4 = re::orig<void __cdecl(unsigned)>(0x551da4);
auto* const crt_read_551bae = re::orig<int __cdecl(unsigned, char*, unsigned)>(0x551bae);
auto* const fn_5513ac = re::orig<int __cdecl(unsigned, int, int)>(0x5513ac);
auto* const fn_558021 = re::orig<int __cdecl(unsigned, int)>(0x558021);
auto* const fn_54f284 = re::orig<int __cdecl(unsigned)>(0x54f284);
auto* const fn_555a20 = re::orig<void* __cdecl(int)>(0x555a20);
auto* const fn_55323b = re::orig<int __cdecl(int, int, const void*, int, void*, int, int, int)>(0x55323b);
auto* const __exit = re::orig<void __cdecl(int)>(0x54f178);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const crt_messagebox_557e8f = re::orig<int __cdecl(int, int, int)>(0x557e8f);

int& g_msg_mode_5ca9a8 = re::global<int>(0x5ca9a8);  // 1: Meldungen nach stderr statt MessageBox
using VoidFn = void(__cdecl*)();
VoidFn& g_msg_callback_5cab8c = re::global<VoidFn>(0x5cab8c);
// Tabelle der Laufzeitfehler: 8-Byte-Einträge (Nummer, Text), 18 Stück von 0x5adef8 bis 0x5adf88.
const int* const g_rterr_table_5adef8 = &re::global<int>(0x5adef8);

void*& g_exception_pointers_5caa80 = re::global<void*>(0x5caa80);
int& g_fpe_code_5adedc = re::global<int>(0x5adedc);
int& g_xcpt_first_5aded0 = re::global<int>(0x5aded0);
int& g_xcpt_count_5aded4 = re::global<int>(0x5aded4);
// Tabelle mit 12-Byte-Einträgen ab 0x5ade58 (dritter Eintragswert wird bei raise(8) gelöscht).
int* const g_keyed_table_5ade58 = reinterpret_cast<int*>(0x5ade58);
uintptr_t& g_signal_handler_2_5cab9c = re::global<uintptr_t>(0x5cab9c);
uintptr_t& g_signal_handler_15_5caba8 = re::global<uintptr_t>(0x5caba8);
uintptr_t& g_signal_handler_21_5caba0 = re::global<uintptr_t>(0x5caba0);
uintptr_t& g_signal_handler_22_5caba4 = re::global<uintptr_t>(0x5caba4);

int& g_fmode_5cacd8 = re::global<int>(0x5cacd8);  // 0x8000: Standard ist Binärmodus
int& g_umask_5ca9b4 = re::global<int>(0x5ca9b4);

uint8_t& g_ctype_table_86b0c0 = re::global<uint8_t>(0x86b0c0);        // Zeichenklassen, Index Zeichen + 1
uint8_t* const g_mb_casemap_86afc0 = &re::global<uint8_t>(0x86afc0);  // Groß/Klein-Gegenstück je Zeichen
int& g_mb_lcid_86b1c4 = re::global<int>(0x86b1c4);
int& g_mb_codepage_86afa8 = re::global<int>(0x86afa8);

int invalid_parameter() {
    g_dos_error_5ca9ac = 0x16;
    g_dos_error_5ca9b0 = 0;
    return -1;
}
}  // namespace

// Gibt die Meldung zum Laufzeitfehler code aus: im Modus 1 (oder Modus 0 mit 0x5ada04 == 1) per WriteFile nach
// stderr, sonst (außer bei 0xfc) als MessageBox mit Programmname. Texte aus der Exe (0x55ceb0, 0x58d174, Tabelle).
// FUNCTION: STTA 0x554571
void __cdecl crt_fn_554571(int code) {
    int index = 0;
    for (const int* e = g_rterr_table_5adef8; e < &re::global<int>(0x5adf88); e += 2, ++index) {
        if (code == e[0]) break;
    }
    if (code != g_rterr_table_5adef8[index * 2]) return;
    const char* const msg = reinterpret_cast<const char*>(g_rterr_table_5adef8[index * 2 + 1]);
    const int mode = g_msg_mode_5ca9a8;
    if (mode == 1 || (mode == 0 && g_std_handles_mode_5ada04 == 1)) {
        DWORD written;
        WriteFile(GetStdHandle(static_cast<DWORD>(-12)), msg, static_cast<DWORD>(std::strlen(msg)), &written, nullptr);
        return;
    }
    if (code == 0xfc) return;
    char path[0x104];
    char text[0xa0];
    if (GetModuleFileNameA(nullptr, path, 0x104) == 0) crt_strcpy_555b80(path, reinterpret_cast<const char*>(0x55ced0));
    char* name = path;
    if (std::strlen(path) + 1 > 0x3c) {
        name = path + std::strlen(path) - 0x3b;
        strncpy_crt(name, reinterpret_cast<const char*>(0x55cecc), 3);
    }
    crt_strcpy_555b80(text, reinterpret_cast<const char*>(0x55ceb0));
    crt_strcat_555b90(text, name);
    crt_strcat_555b90(text, reinterpret_cast<const char*>(0x58d174));
    crt_strcat_555b90(text, msg);
    crt_messagebox_557e8f(reinterpret_cast<int>(text), 0x55ce88, 0x12010);
}
RE_HOOK(0x554571, crt_fn_554571, "55 8b ec 81 ec a4 01 00 00");

// Kopfzeile der Fehlermeldung: nur im Modus 1 (oder 0 mit 0x5ada04 == 1) Meldung 0xfc, Rückruf 0x5cab8c, Meldung 0xff.
// FUNCTION: STTA 0x554538
void __cdecl crt_fn_554538() {
    const int mode = g_msg_mode_5ca9a8;
    if (mode == 1 || (mode == 0 && g_std_handles_mode_5ada04 == 1)) {
        crt_fn_554571(0xfc);
        if (g_msg_callback_5cab8c != nullptr) g_msg_callback_5cab8c();
        crt_fn_554571(0xff);
    }
}
RE_HOOK(0x554538, crt_fn_554538, "a1 a8 a9 5c 00 83 f8 01");

// Löst Signal sig aus: Handler 1 ignoriert, 0 beendet mit __exit(3), sonst wird er aufgerufen (für 8 mit dem
// Gleitkomma-Code aus 0x5adedc, Handler bleibt dann stehen; sonst wird er vorher zurückgesetzt). -1 bei unbekanntem
// sig.
// FUNCTION: STTA 0x5558f3
int __cdecl crt_raise_5558f3(int sig) {
    uintptr_t* slot;
    switch (sig) {
        case 2:
            slot = &g_signal_handler_2_5cab9c;
            break;
        case 4:
        case 8:
        case 0xb:
            slot = reinterpret_cast<uintptr_t*>(static_cast<uint8_t*>(fn_555a20(sig)) + 8);
            break;
        case 0xf:
            slot = &g_signal_handler_15_5caba8;
            break;
        case 0x15:
            slot = &g_signal_handler_21_5caba0;
            break;
        case 0x16:
            slot = &g_signal_handler_22_5caba4;
            break;
        default:
            return -1;
    }
    const uintptr_t handler = *slot;
    if (handler == 1) return 0;
    if (handler == 0) __exit(3);
    void* saved_pointers = nullptr;
    int saved_fpe = sig;
    if (sig == 8 || sig == 0xb || sig == 4) {
        saved_pointers = g_exception_pointers_5caa80;
        g_exception_pointers_5caa80 = nullptr;
        if (sig == 8) {
            saved_fpe = g_fpe_code_5adedc;
            g_fpe_code_5adedc = 0x8c;
        }
    }
    if (sig == 8) {
        const int first = g_xcpt_first_5aded0;
        const int last = g_xcpt_count_5aded4 + first;
        for (int i = first; i < last; ++i) g_keyed_table_5ade58[i * 3 + 2] = 0;
        reinterpret_cast<void(__cdecl*)(int, int)>(handler)(8, g_fpe_code_5adedc);
    } else {
        *slot = 0;
        reinterpret_cast<void(__cdecl*)(int)>(handler)(sig);
        if (sig != 0xb && sig != 4) return 0;
    }
    g_exception_pointers_5caa80 = saved_pointers;
    if (sig == 8) g_fpe_code_5adedc = saved_fpe;
    return 0;
}
RE_HOOK(0x5558f3, crt_raise_5558f3, "55 8b ec 56 57 8b 7d 08");

// Schreibt die Puffer des Betriebssystems für einen offenen Deskriptor zurück (FlushFileBuffers).
// FUNCTION: STTA 0x555a65
int __cdecl crt_commit_555a65(unsigned fh) {
    if (fh < g_osfile_count && (osfile_entry(fh)[4] & 1) != 0) {
        const HANDLE h = reinterpret_cast<HANDLE>(crt_get_osfhandle_555e71(fh));
        const DWORD err = FlushFileBuffers(h) ? 0 : GetLastError();
        if (err == 0) return 0;
        g_dos_error_5ca9b0 = static_cast<int>(err);
    }
    g_dos_error_5ca9ac = 9;
    return -1;
}
RE_HOOK(0x555a65, crt_commit_555a65, "8b 44 24 04 3b 05 e0 b2 86 00");

// Großbuchstabe zu einem Ein- oder Doppelbyte-Zeichen: bis 0xff über Bit 0x20 und Tabelle 0x86afc0, sonst über
// 0x55323b mit Abbildung 0x200 (Großschreibung), wenn das obere Byte ein Führungsbyte ist.
// FUNCTION: STTA 0x555c70
unsigned __cdecl crt_mbctoupper_555c70(unsigned c) {
    if (c <= 0xff) {
        if (((&g_ctype_table_86b0c0)[c + 1] & 0x20) == 0x20) return g_mb_casemap_86afc0[c];
        return c;
    }
    uint8_t in[2] = {static_cast<uint8_t>(c >> 8), static_cast<uint8_t>(c)};
    if (((&g_ctype_table_86b0c0)[in[0] + 1] & 4) == 0) return c;
    uint8_t out[4];
    if (fn_55323b(g_mb_lcid_86b1c4, 0x200, in, 2, out, 2, g_mb_codepage_86afa8, 1) == 0) return c;
    return (static_cast<unsigned>(out[0]) << 8) + out[1];
}
RE_HOOK(0x555c70, crt_mbctoupper_555c70, "55 8b ec 51 53 8b 5d 08");

// Öffnet eine Datei (CreateFileA) und trägt sie als Deskriptor ein. Textmodus mit Lese/Schreibzugriff: ein 0x1a am
// Dateiende wird abgeschnitten (0x558021). -1 bei Fehler (0x16 ungültige Parameter, 0x18 kein Deskriptor frei).
// FUNCTION: STTA 0x555eae
int __cdecl crt_sopen_555eae(const char* path, unsigned oflag, int shflag, int pmode) {
    SECURITY_ATTRIBUTES sa;
    sa.nLength = 0xc;
    sa.lpSecurityDescriptor = nullptr;
    uint8_t fileflags;
    if (oflag & 0x80) {
        sa.bInheritHandle = FALSE;
        fileflags = 0x10;
    } else {
        fileflags = 0;
        sa.bInheritHandle = TRUE;
    }
    if ((oflag & 0x8000) == 0 && ((oflag & 0x4000) != 0 || g_fmode_5cacd8 != 0x8000)) fileflags |= 0x80;

    DWORD access;
    switch (oflag & 3) {
        case 0:
            access = 0x80000000;
            break;
        case 1:
            access = 0x40000000;
            break;
        case 2:
            access = 0xc0000000;
            break;
        default:
            return invalid_parameter();
    }
    DWORD share;
    switch (shflag) {
        case 0x10:
            share = 0;
            break;
        case 0x20:
            share = 1;
            break;
        case 0x30:
            share = 2;
            break;
        case 0x40:
            share = 3;
            break;
        default:
            return invalid_parameter();
    }
    DWORD disposition;
    switch (oflag & 0x700) {
        case 0:
        case 0x400:
            disposition = 3;
            break;
        case 0x100:
            disposition = 4;
            break;
        case 0x200:
        case 0x600:
            disposition = 5;
            break;
        case 0x300:
            disposition = 2;
            break;
        case 0x500:
        case 0x700:
            disposition = 1;
            break;
        default:
            return invalid_parameter();
    }
    DWORD attr = 0x80;
    if ((oflag & 0x100) != 0 && ((~g_umask_5ca9b4 & pmode) & 0x80) == 0) attr = 1;
    if (oflag & 0x40) {
        attr |= 0x4000000;
        access |= 0x10000;
    }
    if (oflag & 0x1000) attr |= 0x100;
    if (oflag & 0x20) {
        attr |= 0x8000000;
    } else if (oflag & 0x10) {
        attr |= 0x10000000;
    }

    const int fh = crt_alloc_osfhnd_555ceb();
    if (fh == -1) {
        g_dos_error_5ca9b0 = 0;
        g_dos_error_5ca9ac = 0x18;
        return -1;
    }
    const HANDLE h = CreateFileA(path, access, share, &sa, disposition, attr, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        crt_map_oserr_551da4(GetLastError());
        return -1;
    }
    const DWORD type = GetFileType(h);
    if (type == 0) {
        CloseHandle(h);
        crt_map_oserr_551da4(GetLastError());
        return -1;
    }
    if (type == 2) {
        fileflags |= 0x40;
    } else if (type == 3) {
        fileflags |= 8;
    }
    crt_set_osfhandle_555d80(static_cast<unsigned>(fh), h);
    const uint8_t fl = fileflags | 1;
    const uint8_t device = fl & 0x48;
    osfile_entry(static_cast<unsigned>(fh))[4] = fl;
    if (device == 0 && (fl & 0x80) != 0 && (oflag & 2) != 0) {
        const int pos = fn_5513ac(static_cast<unsigned>(fh), -1, 2);
        if (pos == -1) {
            if (g_dos_error_5ca9b0 != 0x83) {
                fn_54f284(static_cast<unsigned>(fh));
                return -1;
            }
        } else {
            char last = 0;
            const int r = crt_read_551bae(static_cast<unsigned>(fh), &last, 1);
            if ((r == 0 && last == 0x1a && fn_558021(static_cast<unsigned>(fh), pos) == -1) ||
                fn_5513ac(static_cast<unsigned>(fh), 0, 0) == -1) {
                fn_54f284(static_cast<unsigned>(fh));
                return -1;
            }
        }
    }
    if (device == 0 && (oflag & 8) != 0) osfile_entry(static_cast<unsigned>(fh))[4] |= 0x20;
    return fh;
}
RE_HOOK(0x555eae, crt_sopen_555eae, "55 8b ec 83 ec 1c 8b 4d 0c");

// ---- Welle 21 (Paket w21_2): Umgebungsblock. Heap-Interna, Heap-Init und SEH aus diesem Bereich stehen seit
// Welle X (#3174) in crt_rest_1.cpp bis crt_rest_4.cpp.

namespace {
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);  // free der Exe-CRT
auto* const crt_memmove_5517a0 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x5517a0);

int& g_env_strings_mode_5cab88 = re::global<int>(0x5cab88);  // 0 unbekannt, 1 Unicode-Block, 2 ANSI-Block

template <class F>
F* iat_fn(uint32_t slot) {
    return *reinterpret_cast<F**>(static_cast<uintptr_t>(slot));
}
using GetEnvW = wchar_t* WINAPI();
using GetEnvA = char* WINAPI();
using FreeEnvW = BOOL WINAPI(wchar_t*);
using FreeEnvA = BOOL WINAPI(char*);
}  // namespace

// Umgebungsblock als ANSI-Kopie im CRT-Heap. Beim ersten Aufruf wird GetEnvironmentStringsW probiert (Modus 1,
// Umwandlung per WideCharToMultiByte), sonst GetEnvironmentStrings (Modus 2, Kopie); der Modus steht in 0x5cab88.
// Länge jeweils bis hinter die doppelte Null. 0 bei Fehler oder unbekanntem Modus. API über die IAT der Exe.
// FUNCTION: STTA 0x554064
char* __cdecl crt_fn_554064() {
    wchar_t* wenv = nullptr;
    char* aenv = nullptr;
    int mode = g_env_strings_mode_5cab88;
    if (mode == 0) {
        wenv = iat_fn<GetEnvW>(0x55c0bc)();
        if (wenv != nullptr) {
            g_env_strings_mode_5cab88 = 1;
            mode = 1;
        } else {
            aenv = iat_fn<GetEnvA>(0x55c0c0)();
            if (aenv == nullptr) return nullptr;
            g_env_strings_mode_5cab88 = 2;
            mode = 2;
        }
    }
    if (mode == 1) {
        if (wenv == nullptr) {
            wenv = iat_fn<GetEnvW>(0x55c0bc)();
            if (wenv == nullptr) return nullptr;
        }
        const wchar_t* e = wenv;
        if (*e != 0) {
            for (;;) {
                ++e;
                if (*e != 0) continue;
                ++e;
                if (*e == 0) break;
            }
        }
        const int count = static_cast<int>(e - wenv) + 1;
        auto* const to_mb = iat_fn<decltype(WideCharToMultiByte)>(0x55c034);
        char* result = nullptr;
        const int size = to_mb(0, 0, wenv, count, nullptr, 0, nullptr, nullptr);
        if (size != 0) {
            char* buf = static_cast<char*>(crt_malloc(static_cast<size_t>(size)));
            if (buf != nullptr) {
                if (to_mb(0, 0, wenv, count, buf, size, nullptr, nullptr) == 0) {
                    fn_54ed2b(buf);
                    buf = nullptr;
                }
                result = buf;
            }
        }
        iat_fn<FreeEnvW>(0x55c0c4)(wenv);
        return result;
    }
    if (mode != 2) return nullptr;
    if (aenv == nullptr) {
        aenv = iat_fn<GetEnvA>(0x55c0c0)();
        if (aenv == nullptr) return nullptr;
    }
    const char* e = aenv;
    if (*e != 0) {
        for (;;) {
            ++e;
            if (*e != 0) continue;
            ++e;
            if (*e == 0) break;
        }
    }
    const size_t size = static_cast<size_t>(e - aenv) + 1;
    char* copy = static_cast<char*>(crt_malloc(size));
    if (copy != nullptr) crt_memmove_5517a0(copy, aenv, size);
    iat_fn<FreeEnvA>(0x55c0c8)(aenv);
    return copy;
}
RE_HOOK(0x554064, crt_fn_554064, "51 51 a1 88 ab 5c 00");
