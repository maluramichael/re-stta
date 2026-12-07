// CRT-Funktionen der Exe aus 0x550000 bis 0x553fff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Enthalten: strchr, Kopieren mit Doppelbyte-Zeichen, memmove, Fehlerabbildung, Tabellensuche, x87-Hilfen.
// 0x55392e, 0x551446 und 0x553eb0 (Locale-Init und Startcode) stehen seit Welle X (#3174) in crt_rest_0.cpp und
// crt_rest_1.cpp. 0x55230e, 0x552070, 0x552315, 0x552cb6 und 0x552ebc seit Welle 21 als naked asm
// am Dateiende.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);

int& g_dos_error_5ca9ac = re::global<int>(0x5ca9ac);
int& g_dos_error_5ca9b0 = re::global<int>(0x5ca9b0);
int& g_codepage_5caa58 = re::global<int>(0x5caa58);
int& g_codepage_is_system_5caa7c = re::global<int>(0x5caa7c);
int& g_buffers_allocated_5cabb0 = re::global<int>(0x5cabb0);
int& g_mb_codepage_flag = re::global<int>(0x86afbc);  // ungleich 0: Doppelbyte-Zeichensatz
uint8_t& g_ctype_table_86b0c0 =
    re::global<uint8_t>(0x86b0c0);  // Zeichenklassen, Index Zeichen + 1, Bit 2 = Führungsbyte

// Tabelle der Fehlerabbildung: 8-Byte-Einträge (Code, Wert) von 0x5ada60 bis 0x5adbc8.
int* const g_error_map_begin = reinterpret_cast<int*>(0x5ada60);
int* const g_error_map_end = reinterpret_cast<int*>(0x5adbc8);

// Tabelle mit 12-Byte-Einträgen, erstes Feld ist der Schlüssel; Anzahl in 0x5aded8.
int* const g_keyed_table_5ade58 = reinterpret_cast<int*>(0x5ade58);
int& g_keyed_table_count_5aded8 = re::global<int>(0x5aded8);

bool is_lead_byte(uint8_t c) {
    return ((&g_ctype_table_86b0c0)[c + 1] & 4) != 0;
}
}  // namespace

// Zeichen in einer Zeichenkette suchen (Zeichen als Byte verglichen, das Ende zählt als Zeichen).
// FUNCTION: STTA 0x5509b0
char* __cdecl crt_strchr_5509b0(const char* s, int c) {
    const char ch = static_cast<char>(c);
    for (;; ++s) {
        if (*s == ch) return const_cast<char*>(s);
        if (*s == '\0') return nullptr;
    }
}
RE_HOOK(0x5509b0, crt_strchr_5509b0, "33 c0 8a 44 24 08 53 8b d8");

// Schreibt zwei Dezimalziffern von value (Quotient und Rest durch 10, vorzeichenbehaftet) und gibt den Zeiger dahinter
// zurück.
// FUNCTION: STTA 0x551162
char* __cdecl crt_put_two_digits_551162(char* out, int value) {
    out[0] = static_cast<char>(value / 10 + '0');
    out[1] = static_cast<char>(value % 10 + '0');
    return out + 2;
}
RE_HOOK(0x551162, crt_put_two_digits_551162, "8b 44 24 08 56 6a 0a 99 59");

// Obere 32 Bit eines double: Exponentenbits, bleiben alle gesetzt (NaN/Inf), kommt der ganze Wert zurück.
// Naked: die Aufrufer 0x54e1c0/0x54e390 springen danach in 0x54e1dd/0x54e3ad, die zuerst per JZ das ZF aus
// dem CMP hier auswerten (ZF = 1 bei NaN/Inf). Ein C++-Körper garantiert dieses Flag nicht.
// FUNCTION: STTA 0x552158
__declspec(naked) uint32_t __cdecl crt_fn_552158(uint32_t, uint32_t) {
    __asm {
        mov eax, dword ptr [esp + 8]
        and eax, 0x7ff00000
        cmp eax, 0x7ff00000
        jz all_set
        ret
    all_set:
        mov eax, dword ptr [esp + 8]
        ret
    }
}
RE_HOOK(0x552158, crt_fn_552158, "8b 44 24 08 25 00 00 f0 7f");

// Rechenwerk-Steuerwort laden: Rundungsbits (0x300) des Arguments, alle Ausnahmen maskiert (0x7f).
// FUNCTION: STTA 0x5520e5
__declspec(naked) void __cdecl crt_fpu_set_control_5520e5(unsigned) {
    __asm {
        mov edx, dword ptr [esp + 4]
        and edx, 0x300
        or edx, 0x7f
        mov word ptr [esp + 6], dx
        fldcw word ptr [esp + 6]
        ret
    }
}
RE_HOOK(0x5520e5, crt_fpu_set_control_5520e5, "8b 54 24 04 81 e2 00 03 00 00");

// Register-Konvention: EAX = Statuswort-Bits, ST0 wird verändert. Ergebnis 7, wenn Bit 0x80000 gesetzt, sonst 1 (ST0 +=
// Konstante).
// FUNCTION: STTA 0x5520fc
__declspec(naked) int crt_fn_5520fc() {
    __asm {
        test eax, 0x80000
        jz add_constant
        mov eax, 7
        ret
    add_constant:
        fadd qword ptr ds:[0x0055cb20]
        mov eax, 1
        ret
    }
}
RE_HOOK(0x5520fc, crt_fn_5520fc, "a9 00 00 08 00 74 06");

// Rest von a - floor(a / b) * b mit den x87-Befehlen des Originals, 1 wenn größer als die Konstante bei 0x55c390.
// FUNCTION: STTA 0x550c12
__declspec(naked) int __cdecl crt_fn_550c12() {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x18
        fld qword ptr ds:[0x0055cae0]
        fstp qword ptr [ebp - 8]
        fld qword ptr ds:[0x0055cad8]
        fstp qword ptr [ebp - 0x10]
        fld qword ptr [ebp - 0x10]
        fdiv qword ptr [ebp - 8]
        fmul qword ptr [ebp - 8]
        fsubr qword ptr [ebp - 0x10]
        fstp qword ptr [ebp - 0x18]
        fld qword ptr [ebp - 0x18]
        fcomp qword ptr ds:[0x0055c390]
        fnstsw ax
        sahf
        jbe not_greater
        push 1
        pop eax
        leave
        ret
    not_greater:
        xor eax, eax
        leave
        ret
    }
}
RE_HOOK(0x550c12, crt_fn_550c12, "55 8b ec 83 ec 18 dd 05 e0 ca 55 00");

// Länge einer Zeichenkette, höchstens n (gibt n zurück, wenn bei n Zeichen noch kein Ende kommt). Liest wie das
// Original p[n].
// FUNCTION: STTA 0x55345f
int __cdecl crt_strnlen_55345f(const char* s, unsigned n) {
    const char* p = s;
    unsigned c = n - 1;
    if (n != 0) {
        while (*p != '\0') {
            ++p;
            const unsigned e = c;
            --c;
            if (e == 0) break;
        }
    }
    if (*p == '\0') return static_cast<int>(p - s);
    return static_cast<int>(n);
}
RE_HOOK(0x55345f, crt_strnlen_55345f, "8b 54 24 08 8b 44 24 04 85 d2");

// Windows-Codepage (932, 936, 949, 950) auf die Sprachkennung abbilden, sonst 0.
// FUNCTION: STTA 0x5538fb
int __cdecl crt_codepage_to_langid_5538fb(int codepage) {
    switch (codepage) {
        case 0x3a4:
            return 0x411;
        case 0x3a8:
            return 0x804;
        case 0x3b5:
            return 0x412;
        case 0x3b6:
            return 0x404;
        default:
            return 0;
    }
}
RE_HOOK(0x5538fb, crt_codepage_to_langid_5538fb, "8b 44 24 04 2d a4 03 00 00");

// Schlüsselsuche in der 12-Byte-Tabelle bei 0x5ade58, gibt den Eintrag oder 0 zurück.
// FUNCTION: STTA 0x553cc3
int* __cdecl crt_table_find_553cc3(int key) {
    int* end = g_keyed_table_5ade58 + g_keyed_table_count_5aded8 * 3;
    int* p = g_keyed_table_5ade58;
    if (g_keyed_table_5ade58[0] != key) {
        do {
            p += 3;
            if (p >= end) break;
        } while (*p != key);
    }
    if (p < end && *p == key) return p;
    return nullptr;
}
RE_HOOK(0x553cc3, crt_table_find_553cc3, "8b 54 24 04 8b 0d d8 de 5a 00");

// Puffer für einen Datenstrom (FILE in der Exe-CRT) anlegen: 0x1000 Byte per malloc, sonst der 2-Byte-Puffer im Strom
// selbst. Felder: 0 Zeiger, 4 Restzahl, 8 Puffer, 0xc Flags, 0x14 Notpuffer, 0x18 Puffergröße. Gibt den Pufferzeiger
// zurück.
// FUNCTION: STTA 0x5536d4
void* __cdecl crt_stream_alloc_buffer_5536d4(uint8_t* stream) {
    auto field = [stream](int offset) -> int& { return *reinterpret_cast<int*>(stream + offset); };
    g_buffers_allocated_5cabb0 += 1;
    void* buf = crt_malloc(0x1000);
    field(8) = reinterpret_cast<int>(buf);
    if (buf != nullptr) {
        field(0xc) |= 8;
        field(0x18) = 0x1000;
    } else {
        field(0xc) |= 4;
        field(8) = reinterpret_cast<int>(stream + 0x14);
        field(0x18) = 2;
    }
    field(4) = 0;
    field(0) = field(8);
    return reinterpret_cast<void*>(field(0));
}
RE_HOOK(0x5536d4, crt_stream_alloc_buffer_5536d4, "ff 05 b0 ab 5c 00 68 00 10 00 00");

// Codepage-Auswahl: -2 OEM, -3 ANSI, -4 aktuelle Vorgabe aus 0x5caa58, sonst der Wert selbst.
// FUNCTION: STTA 0x5538b1
int __cdecl crt_resolve_codepage_5538b1(int codepage) {
    g_codepage_is_system_5caa7c = 0;
    if (codepage == -2) {
        g_codepage_is_system_5caa7c = 1;
        return static_cast<int>(GetOEMCP());
    }
    if (codepage == -3) {
        g_codepage_is_system_5caa7c = 1;
        return static_cast<int>(GetACP());
    }
    if (codepage == -4) {
        codepage = g_codepage_5caa58;
        g_codepage_is_system_5caa7c = 1;
    }
    return codepage;
}
RE_HOOK(0x5538b1, crt_resolve_codepage_5538b1, "8b 44 24 04 83 25 7c aa 5c 00 00");

// Fehlercode (Windows) auf den C-Fehlercode abbilden: Tabelle bei 0x5ada60, sonst Bereiche. Rückgabe des Originals ist
// undefiniert.
// FUNCTION: STTA 0x551da4
void __cdecl crt_map_oserr_551da4(unsigned code) {
    g_dos_error_5ca9b0 = static_cast<int>(code);
    int index = 0;
    for (int* entry = g_error_map_begin; entry < g_error_map_end; entry += 2, ++index) {
        if (static_cast<unsigned>(*entry) == code) {
            g_dos_error_5ca9ac = g_error_map_begin[index * 2 + 1];
            return;
        }
    }
    if (code >= 0x13 && code <= 0x24) {
        g_dos_error_5ca9ac = 0xd;
        return;
    }
    if (code < 0xbc) {
        g_dos_error_5ca9ac = 0x16;
        return;
    }
    g_dos_error_5ca9ac = code <= 0xca ? 8 : 0x16;
}
RE_HOOK(0x551da4, crt_map_oserr_551da4, "8b 4c 24 04 33 d2 89 0d b0 a9 5c 00");

// strncpy mit Doppelbyte-Zeichen: Führungsbyte und Folgebyte werden zusammen kopiert, der Rest wird mit 0 aufgefüllt.
// Ohne Doppelbyte-Zeichensatz (0x86afbc == 0) geht alles an strncpy bei 0x54d500. Gibt dest zurück.
// FUNCTION: STTA 0x553af8
char* __cdecl crt_mbs_strncpy_553af8(char* dest, const char* src, unsigned count) {
    if (g_mb_codepage_flag == 0) return strncpy_crt(dest, src, count);

    char* d = dest;
    unsigned left = count;
    if (left != 0) {
        for (;;) {
            const uint8_t c = static_cast<uint8_t>(*src);
            --left;
            *d = static_cast<char>(c);
            if (is_lead_byte(c)) {
                ++d;
                ++src;
                if (left == 0) {
                    d[-1] = 0;
                    break;
                }
                const char trail = *src;
                --left;
                *d = trail;
                ++d;
                ++src;
                if (trail == 0) {
                    d[-2] = 0;
                    break;
                }
            } else {
                ++d;
                ++src;
                if (c == 0) break;
            }
            if (left == 0) break;
        }
    }
    // Rest auffüllen: das Original zählt hier einmal herunter und füllt left Bytes.
    for (; left != 0; --left) *d++ = 0;
    return dest;
}
RE_HOOK(0x553af8, crt_mbs_strncpy_553af8, "55 8b ec 83 3d bc af 86 00 00 57");

// memmove: Vorwärts-, bei überlappendem Ziel hinter der Quelle Rückwärtskopie. Gibt dest zurück.
// FUNCTION: STTA 0x5517a0
void* __cdecl crt_memmove_5517a0(void* dest, const void* src, size_t count) {
    memmove(dest, src, count);
    return dest;
}
RE_HOOK(0x5517a0, crt_memmove_5517a0, "55 8b ec 57 56 8b 75 0c 8b 4d 10");

// ---- Welle 15: scanf-Hilfen, Programmstart mit Endungssuche, Gleitkomma-Ausgabe (e, f, g), asctime, localtime,
// Zeitberechnung, lseek, write (Paket w15_11). Nicht nachgebaut: 0x550c00 und 0x550c50 (Gleitkomma-Initialisierung
// beim Start, 0x550c50 springt am Ende in 0x550c12).

namespace {
auto* const crt_isctype_54e73f = re::orig<int __cdecl(int, int)>(0x54e73f);
auto* const crt_ungetc_54e860 = re::orig<int __cdecl(int, void*)>(0x54e860);
auto* const crt_fill_buffer_551ad5 = re::orig<int __cdecl(void*)>(0x551ad5);
auto* const crt_isspace_556408 = re::orig<int __cdecl(int)>(0x556408);
auto* const crt_strrchr_mb_556506 = re::orig<char* __cdecl(const char*, unsigned)>(0x556506);
auto* const crt_mbschr_556493 = re::orig<char* __cdecl(const char*, int)>(0x556493);
auto* const crt_access_55644f = re::orig<int __cdecl(const char*, int)>(0x55644f);
auto* const crt_strlen_550920 = re::orig<size_t __cdecl(const char*)>(0x550920);
auto* const crt_strcpy_555b80 = re::orig<char* __cdecl(char*, const char*)>(0x555b80);
auto* const crt_strcat_555b90 = re::orig<char* __cdecl(char*, const char*)>(0x555b90);
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);  // free der Exe-CRT
auto* const crt_fn_556745 = re::orig<int __cdecl(void*, void*, void**, void**, const char*)>(0x556745);
auto* const crt_spawn_556566 = re::orig<int __cdecl(int, const char*, void*, void*)>(0x556566);
auto* const fn_54e2c2 = re::orig<int __cdecl(int)>(0x54e2c2);
auto* const crt_fltout_556f12 = re::orig<int* __cdecl(double)>(0x556f12);  // Vorzeichen, Exponent, Flag, Ziffern
auto* const crt_fptostr_556e9b = re::orig<int __cdecl(char*, int, int*)>(0x556e9b);
auto* const crt_memset_5563b0 = re::orig<void* __cdecl(void*, int, size_t)>(0x5563b0);
auto* const crt_memmove_54dd80 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x54dd80);
auto* const crt_fn_557035 = re::orig<void __cdecl()>(0x557035);
auto* const crt_gmtime_557594 = re::orig<int* __cdecl(const int*)>(0x557594);
auto* const crt_fn_5572a8 = re::orig<int __cdecl(int*)>(0x5572a8);
auto* const crt_get_osfhandle_555e71 = re::orig<int __cdecl(unsigned)>(0x555e71);

int& g_mb_cur_max_5ad9ec = re::global<int>(0x5ad9ec);
uint8_t*& g_lead_table_5ad7e0 =
    re::global<uint8_t*>(0x5ad7e0);  // 2 Byte je Zeichen, Bit 0x80 im zweiten = Führungsbyte
char& g_decimal_point_5ad9f0 = re::global<char>(0x5ad9f0);
uint8_t& g_cvt_flag_5ca9fc = re::global<uint8_t>(0x5ca9fc);     // 1 während 0x550ff4/0x55101b: Ziffern liegen schon vor
int*& g_cvt_strflt_5ca9f8 = re::global<int*>(0x5ca9f8);         // Ergebnis von 0x556f12 aus 0x550f59
int& g_cvt_exp_5caa00 = re::global<int>(0x5caa00);              // Exponent - 1
uint8_t& g_cvt_rounded_5caa04 = re::global<uint8_t>(0x5caa04);  // Rundung hat den Exponenten erhöht
int& g_spawn_mode_5b0230 = re::global<int>(0x5b0230);
int& g_timezone_5b0268 = re::global<int>(0x5b0268);
int& g_daylight_5b026c = re::global<int>(0x5b026c);
int& g_timezone_bias_5b0270 = re::global<int>(0x5b0270);
const int* const g_daytab_5b0350 = &re::global<int>(0x5b0350);
char* const g_asctime_buf_5caa08 = &re::global<char>(0x5caa08);
const char* const g_day_names_55cee8 = &re::global<const char>(0x55cee8);         // "SunMonTueWedThuFriSat"
const char* const g_month_names_55cf00 = &re::global<const char>(0x55cf00);       // "JanFebMar..."
const char* const g_exp_template_55cb10 = &re::global<const char>(0x55cb10);      // "e+000"
const char* const g_str_55cad0 = &re::global<const char>(0x55cad0);               // Vorsatz vor Namen ohne Pfad
const char* const* const g_exec_ext_5ada30 = &re::global<const char*>(0x5ada30);  // 4 Endungen, von hinten probiert
int* const g_osfile_table = reinterpret_cast<int*>(0x86b1e0);
unsigned& g_osfile_count = re::global<unsigned>(0x86b2e0);

int ctype_test(int c, int mask) {
    if (g_mb_cur_max_5ad9ec > 1) return crt_isctype_54e73f(c, mask);
    return g_lead_table_5ad7e0[c * 2] & mask;
}

uint8_t* osfile_entry(unsigned fd) {
    return reinterpret_cast<uint8_t*>(g_osfile_table[static_cast<int>(fd) >> 5]) + (fd & 0x1f) * 8;
}

int bad_descriptor() {
    g_dos_error_5ca9b0 = 0;
    g_dos_error_5ca9ac = 9;
    return -1;
}
}  // namespace

// scanf-Hilfe: Hexziffer vorbereiten, Nicht-Dezimalziffern werden groß geschrieben und um 7 verschoben
// FUNCTION: STTA 0x55088e
int __cdecl crt_hexdigit_55088e(int c) {
    if (ctype_test(c, 4) == 0) c = (c & ~0x20) - 7;
    return c;
}
RE_HOOK(0x55088e, crt_hexdigit_55088e, "83 3d ec d9 5a 00 01");

// getc wie 0x54e4e8 (Kopie für den scanf-Kern)
// FUNCTION: STTA 0x5508c5
int __cdecl crt_getc_5508c5(void* f) {
    int& cnt = *reinterpret_cast<int*>(static_cast<uint8_t*>(f) + 4);
    uint8_t*& ptr = *reinterpret_cast<uint8_t**>(f);
    if (--cnt >= 0) {
        const int c = *ptr;
        ++ptr;
        return c;
    }
    return crt_fill_buffer_551ad5(f);
}
RE_HOOK(0x5508c5, crt_getc_5508c5, "8b 54 24 04 ff 4a 04");

// scanf-Hilfe: ungetc außer bei -1. Bei -1 lässt das Original EAX unverändert, hier kommt -1 zurück.
// FUNCTION: STTA 0x5508df
int __cdecl crt_ungetc_if_5508df(int c, void* f) {
    if (c != -1) return crt_ungetc_54e860(c, f);
    return c;
}
RE_HOOK(0x5508df, crt_ungetc_if_5508df, "83 7c 24 04 ff 74 0f");

// scanf-Hilfe: Zeichen lesen (Zähler je Zeichen erhöhen), solange 0x556408 sie als Leerraum meldet
// FUNCTION: STTA 0x5508f6
int __cdecl crt_skip_space_5508f6(int* pcount, void* f) {
    int c;
    do {
        ++*pcount;
        c = crt_getc_5508c5(f);
    } while (crt_isspace_556408(c) != 0);
    return c;
}
RE_HOOK(0x5508f6, crt_skip_space_5508f6, "56 8b 74 24 08 57");

// Programm über 0x556745/0x556566 starten, Rückgabe -1 bei Fehler; beide Blöcke aus 0x556745 danach freigeben
// FUNCTION: STTA 0x550bac
int __cdecl crt_spawn_env_550bac(const char* name, void* argv, void* envp) {
    if (crt_fn_556745(argv, envp, &envp, &argv, name) == -1) return -1;
    const int r = crt_spawn_556566(g_spawn_mode_5b0230, name, envp, argv);
    fn_54ed2b(envp);
    fn_54ed2b(argv);
    return r;
}
RE_HOOK(0x550bac, crt_spawn_env_550bac, "55 8b ec ff 75 08");

// Programm starten: ohne Pfadanteil Vorsatz 0x55cad0 davor, ohne Punkt im Namen die vier Endungen aus 0x5ada30
// (letzte zuerst) per 0x55644f probieren. -1 bei Fehler; scheitert das zweite malloc, bleibt der erste Puffer
// wie im Original liegen.
// FUNCTION: STTA 0x550a6c
int __cdecl crt_spawn_ext_550a6c(const char* path, const char* const* argv, const char* const* envp) {
    void* const av = const_cast<char**>(argv);
    void* const ev = const_cast<char**>(envp);
    const char* name = path;
    const char* fname = crt_strrchr_mb_556506(path, '\\');
    const char* fs = crt_strrchr_mb_556506(path, '/');
    if (fs != nullptr) {
        if (fname == nullptr || fs > fname) fname = fs;
    } else if (fname == nullptr) {
        fname = crt_mbschr_556493(path, ':');
        if (fname == nullptr) {
            char* p = static_cast<char*>(crt_malloc(crt_strlen_550920(path) + 3));
            if (p == nullptr) return -1;
            crt_strcpy_555b80(p, g_str_55cad0);
            crt_strcat_555b90(p, path);
            name = p;
            fname = p + 2;
        }
    }
    int result = -1;
    if (crt_strrchr_mb_556506(fname, '.') != nullptr) {
        if (crt_access_55644f(name, 0) != -1) result = crt_spawn_env_550bac(name, av, ev);
    } else {
        char* buf = static_cast<char*>(crt_malloc(crt_strlen_550920(name) + 5));
        if (buf == nullptr) return -1;
        crt_strcpy_555b80(buf, name);
        char* end = buf + crt_strlen_550920(name);
        for (int i = 3; i >= 0; --i) {
            crt_strcpy_555b80(end, g_exec_ext_5ada30[i]);
            if (crt_access_55644f(buf, 0) != -1) {
                result = crt_spawn_env_550bac(buf, av, ev);
                break;
            }
        }
        fn_54ed2b(buf);
    }
    if (name != path) fn_54ed2b(const_cast<char*>(name));
    return result;
}
RE_HOOK(0x550a6c, crt_spawn_ext_550a6c, "55 8b ec 51 51 53 8b 5d 08");

// Dezimalpunkt einfügen: hinter die führenden Ziffern (oder vor ein 'e' am Anfang), Rest um ein Zeichen verschieben
// FUNCTION: STTA 0x550c79
void __cdecl crt_insert_decpt_550c79(char* s) {
    if (fn_54e2c2(*s) != 'e') {
        do {
            ++s;
        } while (ctype_test(*s, 4) != 0);
    }
    char prev = *s;
    *s = g_decimal_point_5ad9f0;
    char stored;
    do {
        ++s;
        const char next = *s;
        *s = prev;
        stored = *s;
        prev = next;
    } while (stored != 0);
}
RE_HOOK(0x550c79, crt_insert_decpt_550c79, "56 8b 74 24 08 0f be 06");

// Zeichenkette ab s um n Zeichen nach hinten schieben (mit Abschluss). Bei n == 0 lässt das Original EAX
// unverändert, hier kommt 0 zurück.
// FUNCTION: STTA 0x55108f
char* __cdecl crt_shift_right_55108f(char* s, int n) {
    if (n == 0) return nullptr;
    return static_cast<char*>(crt_memmove_54dd80(s + n, s, crt_strlen_550920(s) + 1));
}
RE_HOOK(0x55108f, crt_shift_right_55108f, "57 8b 7c 24 0c 85 ff");

// Ausgabe im e-Format: Ziffern über 0x556f12/0x556e9b (oder schon vorhanden, Flag 0x5ca9fc), Dezimalpunkt hinter die
// erste Ziffer, Exponent aus "e+000" mit bis zu drei Stellen; caps setzt 'E'
// FUNCTION: STTA 0x550d77
char* __cdecl crt_cftoe_550d77(const double* pd, char* buf, int prec, int caps) {
    const int* flt;
    if (g_cvt_flag_5ca9fc != 0) {
        flt = g_cvt_strflt_5ca9f8;
        crt_shift_right_55108f(buf + (flt[0] == '-'), prec > 0);
    } else {
        int* f = crt_fltout_556f12(*pd);
        flt = f;
        crt_fptostr_556e9b(buf + (prec > 0) + (f[0] == '-'), prec + 1, f);
    }
    char* p = buf;
    if (flt[0] == '-') *p++ = '-';
    if (prec > 0) {
        p[0] = p[1];
        ++p;
        *p = g_decimal_point_5ad9f0;
    }
    char* e = crt_strcpy_555b80(p + prec + (g_cvt_flag_5ca9fc == 0), g_exp_template_55cb10);
    if (caps != 0) *e = 'E';
    char* q = e + 1;
    if (*reinterpret_cast<const char*>(flt[3]) != '0') {
        int x = flt[1] - 1;
        if (x < 0) {
            x = -x;
            *q = '-';
        }
        ++q;
        if (x >= 100) {
            *q = static_cast<char>(*q + x / 100);
            x %= 100;
        }
        ++q;
        if (x >= 10) {
            *q = static_cast<char>(*q + x / 10);
            x %= 10;
        }
        q[1] = static_cast<char>(q[1] + x);
    }
    return buf;
}
RE_HOOK(0x550d77, crt_cftoe_550d77, "55 8b ec 80 3d fc a9 5c 00 00");

// Ausgabe im f-Format: Ganzzahlteil (oder "0"), Dezimalpunkt, führende Nullen bei negativem Exponenten
// FUNCTION: STTA 0x550e7b
char* __cdecl crt_cftof_550e7b(const double* pd, char* buf, int prec) {
    const int* flt;
    if (g_cvt_flag_5ca9fc != 0) {
        flt = g_cvt_strflt_5ca9f8;
        if (g_cvt_exp_5caa00 == prec) {
            char* z = buf + (flt[0] == '-') + g_cvt_exp_5caa00;
            z[0] = '0';
            z[1] = 0;
        }
    } else {
        int* f = crt_fltout_556f12(*pd);
        flt = f;
        crt_fptostr_556e9b(buf + (f[0] == '-'), f[1] + prec, f);
    }
    char* p = buf;
    if (flt[0] == '-') {
        *buf = '-';
        p = buf + 1;
    }
    if (flt[1] > 0) {
        p += flt[1];
    } else {
        crt_shift_right_55108f(p, 1);
        *p++ = '0';
    }
    if (prec > 0) {
        crt_shift_right_55108f(p, 1);
        *p++ = g_decimal_point_5ad9f0;
        const int d = flt[1];
        if (d < 0) {
            int n = prec;
            if (g_cvt_flag_5ca9fc != 0 || n >= -d) n = -d;
            crt_shift_right_55108f(p, n);
            crt_memset_5563b0(p, '0', static_cast<size_t>(n));
        }
    }
    return buf;
}
RE_HOOK(0x550e7b, crt_cftof_550e7b, "80 3d fc a9 5c 00 00 53");

// e-Format mit schon umgewandelten Ziffern (Flag 0x5ca9fc für die Dauer des Aufrufs)
// FUNCTION: STTA 0x550ff4
char* __cdecl crt_cftoe_g_550ff4(const double* pd, char* buf, int prec, int caps) {
    g_cvt_flag_5ca9fc = 1;
    char* r = crt_cftoe_550d77(pd, buf, prec, caps);
    g_cvt_flag_5ca9fc = 0;
    return r;
}
RE_HOOK(0x550ff4, crt_cftoe_g_550ff4, "ff 74 24 10 c6 05 fc a9 5c 00 01");

// f-Format mit schon umgewandelten Ziffern
// FUNCTION: STTA 0x55101b
char* __cdecl crt_cftof_g_55101b(const double* pd, char* buf, int prec) {
    g_cvt_flag_5ca9fc = 1;
    char* r = crt_cftof_550e7b(pd, buf, prec);
    g_cvt_flag_5ca9fc = 0;
    return r;
}
RE_HOOK(0x55101b, crt_cftof_g_55101b, "ff 74 24 0c c6 05 fc a9 5c 00 01");

// Ausgabe im g-Format: Ziffern einmal umwandeln, dann e-Format bei Exponent < -4 oder >= prec, sonst f-Format
// (hat die Rundung den Exponenten erhöht, fällt die letzte Ziffer weg)
// FUNCTION: STTA 0x550f59
char* __cdecl crt_cftog_550f59(const double* pd, char* buf, int prec, int caps) {
    int* flt = crt_fltout_556f12(*pd);
    g_cvt_strflt_5ca9f8 = flt;
    g_cvt_exp_5caa00 = flt[1] - 1;
    char* p = buf + (flt[0] == '-');
    crt_fptostr_556e9b(p, prec, flt);
    flt = g_cvt_strflt_5ca9f8;
    const bool rounded = g_cvt_exp_5caa00 < flt[1] - 1;
    g_cvt_rounded_5caa04 = rounded;
    g_cvt_exp_5caa00 = flt[1] - 1;
    if (g_cvt_exp_5caa00 < -4 || g_cvt_exp_5caa00 >= prec) return crt_cftoe_g_550ff4(pd, buf, prec, caps);
    if (rounded) {
        while (*p++ != 0) {
        }
        p[-2] = 0;
    }
    return crt_cftof_g_55101b(pd, buf, prec);
}
RE_HOOK(0x550f59, crt_cftog_550f59, "55 8b ec 53 56 57 8b 7d 08");

// asctime: "Www Mmm dd hh:mm:ss yyyy\n" in den festen Puffer 0x5caa08
// FUNCTION: STTA 0x5510b4
char* __cdecl crt_asctime_5510b4(const int* tm) {
    char* const buf = g_asctime_buf_5caa08;
    const int wd = tm[6] * 3;
    const int mo = tm[4] * 3;
    for (int i = 0; i < 3; ++i) {
        buf[i] = g_day_names_55cee8[wd + i];
        buf[4 + i] = g_month_names_55cf00[mo + i];
    }
    buf[3] = ' ';
    buf[7] = ' ';
    char* p = crt_put_two_digits_551162(buf + 8, tm[3]);
    *p++ = ' ';
    p = crt_put_two_digits_551162(p, tm[2]);
    *p++ = ':';
    p = crt_put_two_digits_551162(p, tm[1]);
    *p++ = ':';
    p = crt_put_two_digits_551162(p, tm[0]);
    *p++ = ' ';
    p = crt_put_two_digits_551162(p, tm[5] / 100 + 19);
    p = crt_put_two_digits_551162(p, tm[5] % 100);
    p[0] = '\n';
    p[1] = 0;
    return buf;
}
RE_HOOK(0x5510b4, crt_asctime_5510b4, "53 55 56 8b 74 24 10");

// localtime: Zeitzone (0x5b0268) abziehen, Sommerzeit über 0x5572a8 und 0x5b0270. Nahe an den Grenzen des
// Wertebereichs wird von gmtime aus von Hand normalisiert. 0 bei negativer Zeit.
// FUNCTION: STTA 0x55118a
int* __cdecl crt_localtime_55118a(const int* ptime) {
    if (*ptime < 0) return nullptr;
    crt_fn_557035();
    const int t = *ptime;
    int* tm;
    if (t > 0x3f480 && t < 0x7ffc0b7f) {
        int lt = t - g_timezone_5b0268;
        tm = crt_gmtime_557594(&lt);
        if (g_daylight_5b026c != 0 && crt_fn_5572a8(tm) != 0) {
            lt -= g_timezone_bias_5b0270;
            tm = crt_gmtime_557594(&lt);
            tm[8] = 1;
        }
        return tm;
    }
    tm = crt_gmtime_557594(ptime);
    const int dst = crt_fn_5572a8(tm);
    int lt = tm[0];
    if (dst != 0) lt -= g_timezone_bias_5b0270;
    lt -= g_timezone_5b0268;
    int r = lt % 60;
    tm[0] = r;
    if (r < 0) {
        tm[0] = r + 60;
        lt -= 60;
    }
    lt = lt / 60 + tm[1];
    r = lt % 60;
    tm[1] = r;
    if (r < 0) {
        tm[1] = r + 60;
        lt -= 60;
    }
    lt = lt / 60 + tm[2];
    r = lt % 24;
    tm[2] = r;
    if (r < 0) {
        tm[2] = r + 24;
        lt -= 24;
    }
    const int days = lt / 24;
    if (days > 0) {
        tm[6] = (tm[6] + days) % 7;
        tm[3] += days;
        tm[7] += days;
    } else if (days < 0) {
        tm[6] = (tm[6] + days + 7) % 7;
        tm[3] += days;
        if (tm[3] > 0) {
            tm[7] += days;
        } else {
            tm[3] += 31;
            tm[5] -= 1;
            tm[7] = 364;
            tm[4] = 11;
        }
    }
    return tm;
}
RE_HOOK(0x55118a, crt_localtime_55118a, "55 8b ec 56 8b 75 08");

// Ortszeit (Jahr 1970 bis 2038, Monat ab 1) in Sekunden seit 1970: Zeitzone addieren, Sommerzeit bei dst == 1 oder
// bei dst == -1 laut 0x5572a8. -1 außerhalb des Bereichs.
// FUNCTION: STTA 0x5512ea
int __cdecl crt_loctotime_5512ea(int yr, int mo, int dy, int hr, int mn, int sec, int dst) {
    const int y = yr - 0x76c;
    if (y < 0x46 || y > 0x8a) return -1;
    int yday = g_daytab_5b0350[mo - 1] + dy;
    if ((y & 3) == 0 && mo > 2) ++yday;
    crt_fn_557035();
    const uint32_t days =
        static_cast<uint32_t>(y) * 0x16d + static_cast<uint32_t>(yday) + static_cast<uint32_t>((y - 1) >> 2);
    uint32_t t = (days * 24 + static_cast<uint32_t>(hr)) * 60;
    t = (t + static_cast<uint32_t>(mn)) * 60;
    t += static_cast<uint32_t>(g_timezone_5b0268) + static_cast<uint32_t>(sec) + 0x7c558180u;
    int tmv[9] = {};
    tmv[2] = hr;
    tmv[4] = mo - 1;
    tmv[5] = y;
    tmv[7] = yday;
    if (dst == 1 || (dst == -1 && g_daylight_5b026c != 0 && crt_fn_5572a8(tmv) != 0)) {
        t += static_cast<uint32_t>(g_timezone_bias_5b0270);
    }
    return static_cast<int>(t);
}
RE_HOOK(0x5512ea, crt_loctotime_5512ea, "55 8b ec 83 ec 24 53");

// lseek: Dateizeiger per SetFilePointer setzen, Flag 0x02 im Eintrag löschen; -1 bei Fehler
// FUNCTION: STTA 0x5513ac
int __cdecl fn_5513ac(unsigned fd, long off, int origin) {
    if (fd >= g_osfile_count || !(osfile_entry(fd)[4] & 1)) return bad_descriptor();
    const int h = crt_get_osfhandle_555e71(fd);
    if (h == -1) {
        g_dos_error_5ca9ac = 9;
        return -1;
    }
    const DWORD pos = SetFilePointer(reinterpret_cast<HANDLE>(h), off, nullptr, static_cast<DWORD>(origin));
    const DWORD err = pos == 0xffffffff ? GetLastError() : 0;
    if (err != 0) {
        crt_map_oserr_551da4(err);
        return -1;
    }
    osfile_entry(fd)[4] &= 0xfd;
    return static_cast<int>(pos);
}
RE_HOOK(0x5513ac, fn_5513ac, "8b 44 24 04 53 3b 05 e0 b2 86 00");

// write: im Textmodus (Flag 0x80) '\n' als "\r\n" über einen 1-KB-Puffer, Rückgabe ohne die eingefügten '\r';
// bei Anhängen (0x20) vorher ans Ende. Fehler 5 wird zu 9, ein Ctrl-Z am Anfang bei Geräten zählt als Erfolg.
// FUNCTION: STTA 0x5515f1
int __cdecl crt_write_5515f1(unsigned fd, const char* buf, unsigned cnt) {
    if (fd >= g_osfile_count) return bad_descriptor();
    const uint8_t fl = osfile_entry(fd)[4];
    if (!(fl & 1)) return bad_descriptor();
    DWORD total = 0;
    int lfcount = 0;
    DWORD err = 0;
    DWORD written = 0;
    if (cnt == 0) return 0;
    if (fl & 0x20) fn_5513ac(fd, 0, 2);
    if (osfile_entry(fd)[4] & 0x80) {
        const char* p = buf;
        for (;;) {
            char lbuf[0x404];  // Original: 0x400 Byte plus 4 Byte Reserve, ein '\r' am Ende kann darüber schreiben
            char* q = lbuf;
            while (static_cast<unsigned>(p - buf) < cnt) {
                const char c = *p++;
                if (c == '\n') {
                    ++lfcount;
                    *q++ = '\r';
                }
                *q++ = c;
                if (q - lbuf >= 0x400) break;
            }
            const int n = static_cast<int>(q - lbuf);
            HANDLE h = reinterpret_cast<HANDLE>(*reinterpret_cast<int*>(osfile_entry(fd)));
            if (!WriteFile(h, lbuf, static_cast<DWORD>(n), &written, nullptr)) {
                err = GetLastError();
                break;
            }
            total += written;
            if (static_cast<int>(written) < n) break;
            if (static_cast<unsigned>(p - buf) >= cnt) break;
        }
    } else {
        HANDLE h = reinterpret_cast<HANDLE>(*reinterpret_cast<int*>(osfile_entry(fd)));
        if (WriteFile(h, buf, cnt, &written, nullptr)) {
            total = written;
        } else {
            err = GetLastError();
        }
    }
    if (total != 0) return static_cast<int>(total - static_cast<DWORD>(lfcount));
    if (err != 0) {
        if (err == 5) {
            g_dos_error_5ca9ac = 9;
            g_dos_error_5ca9b0 = 5;
            return -1;
        }
        crt_map_oserr_551da4(err);
        return -1;
    }
    if ((osfile_entry(fd)[4] & 0x40) && *buf == 0x1a) return 0;
    g_dos_error_5ca9ac = 0x1c;
    g_dos_error_5ca9b0 = 0;
    return -1;
}
RE_HOOK(0x5515f1, crt_write_5515f1, "55 8b ec 81 ec 14 04 00 00");

// ---- Welle 21 (Paket w21_2): Fehlerprüfung nach x87-Intrinsics, Fehlerbehandlung mit zwei Argumenten, FPREM-Hilfe.
// Alle naked asm 1:1 aus dem Maschinencode; Sprünge in fremden Code als push/ret (Register, Flags und ESP wie beim
// Original-Sprung).

namespace {
auto* const crt_fp_error_dispatch_557b5e = re::orig<void __cdecl(int, void*, void*)>(0x557b5e);
}  // namespace

// Wie __startOneArgErrorHandling (0x552087), zusätzlich das zweite Argument (EBP+0x18/0x1c) in den Rahmen; danach
// der gemeinsame Körper ab 0x552090 als Kopie. EAX und ST0 kommen vom Aufrufer.
// FUNCTION: STTA 0x552070
__declspec(naked) void crt_two_arg_error_handling_552070() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x20
        mov dword ptr [ebp - 0x20], eax
        mov eax, dword ptr [ebp + 0x18]
        mov dword ptr [ebp - 0x10], eax
        mov eax, dword ptr [ebp + 0x1c]
        mov dword ptr [ebp - 0xc], eax
            // ab hier Kopie des gemeinsamen Körpers 0x552090 bis 0x5520c2 von 0x552087 (Welle 26)
        fstp qword ptr [ebp - 0x8]
        mov dword ptr [ebp - 0x1c], ecx
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0x14]
        mov dword ptr [ebp - 0x18], eax
        mov dword ptr [ebp - 0x14], ecx
        lea eax, dword ptr [ebp + 0x8]
        lea ecx, dword ptr [ebp - 0x20]
        push eax
        push ecx
        push edx
        call dword ptr [crt_fp_error_dispatch_557b5e]
        add esp, 0xc
        fld qword ptr [ebp - 0x8]
        cmp word ptr [ebp + 0x8], 0x27f
        jz L_5520c1
        fldcw word ptr [ebp + 0x8]
    L_5520c1:
        leave
        ret
    }
}
RE_HOOK(0x552070, crt_two_arg_error_handling_552070, "55 8b ec 83 c4 e0");

// Prüft das Ergebnis in ST0 eines x87-Intrinsics im Rahmen (EBP) des Aufrufers: Unter-/Überlauf, Fehlercode aus
// EBP-0x90 oder Genauigkeitsbit, dann Fehlerbehandlung 0x557b5e; zum Schluss Steuerwort aus EBP-0xa4 zurück.
// FUNCTION: STTA 0x552315
__declspec(naked) void crt_fp_check_result_552315() {
    __asm {
        cmp dword ptr ds:[0x5ca97c], 0x0
        jnz L_55236a
        fst qword ptr ds:[0x5caa60]
        mov al, byte ptr [ebp - 0x90]
        or al, al
        jz L_552348
        cmp al, 0xff
        jz L_552372
        cmp al, 0xfe
        jz L_552372
        or al, al
        jz L_55236a
        movsx eax, al
        mov dword ptr [ebp - 0x8e], eax
        jmp L_5523e3
    L_552348:
        mov ax, word ptr [ebp - 0xa4]
        and ax, 0x20
        jnz L_55236a
        fstsw ax
        and ax, 0x20
        jz L_55236a
        mov dword ptr [ebp - 0x8e], 0x8
        jmp L_5523e3
    L_55236a:
        fldcw word ptr [ebp - 0xa4]
        fwait
        ret
    L_552372:
        mov ax, word ptr ds:[0x5caa66]
        and ax, 0x7ff0
        or ax, ax
        jz L_552389
        cmp ax, 0x7ff0
        jz L_5523b7
        jmp L_552348
    L_552389:
        mov dword ptr [ebp - 0x8e], 0x4
        fld qword ptr ds:[0x55cb88]
        fxch st(1)
        fscale
        fstp st(1)
        fld st
        fabs
        fcomp qword ptr ds:[0x55cb78]
        fstsw ax
        sahf
        jnc L_5523e3
        fmul qword ptr ds:[0x55cb98]
        jmp L_5523e3
    L_5523b7:
        mov dword ptr [ebp - 0x8e], 0x3
        fld qword ptr ds:[0x55cb80]
        fxch st(1)
        fscale
        fstp st(1)
        fld st
        fabs
        fcomp qword ptr ds:[0x55cb70]
        fstsw ax
        sahf
        jbe L_5523e3
        fmul qword ptr ds:[0x55cb90]
    L_5523e3:
        push esi
        push edi
        mov ebx, dword ptr [ebp - 0x94]
        inc ebx
        mov dword ptr [ebp - 0x8a], ebx
        cmp byte ptr ds:[0x5caa68], 0x0
        jnz L_552415
        cld
        lea esi, dword ptr [ebp + 0x8]
        lea edi, dword ptr [ebp - 0x86]
        movsd
        movsd
        cmp byte ptr [ebx + 0xc], 0x1
        jz L_552415
        lea esi, dword ptr [ebp + 0x10]
        lea edi, dword ptr [ebp - 0x7e]
        movsd
        movsd
    L_552415:
        fstp qword ptr [ebp - 0x76]
        lea eax, dword ptr [ebp - 0x8e]
        lea ebx, dword ptr [ebp - 0xa4]
        push ebx
        push eax
        mov ebx, dword ptr [ebp - 0x94]
        mov al, byte ptr [ebx + 0xe]
        movsx eax, al
        push eax
        call dword ptr [crt_fp_error_dispatch_557b5e]
        add esp, 0xc
        pop edi
        pop esi
        fld qword ptr [ebp - 0x76]
        jmp L_55236a
    }
}
RE_HOOK(0x552315, crt_fp_check_result_552315, "83 3d 7c a9 5c 00 00 75 4c");

// Merker 0x5caa68 löschen und weiter in 0x552315 (im Original Durchfall, hier Sprung auf die Adresse).
// FUNCTION: STTA 0x55230e
__declspec(naked) void crt_fn_55230e() {
    __asm {
        mov byte ptr ds:[0x5caa68], 0x0
        push 0x552315
        ret
    }
}
RE_HOOK(0x55230e, crt_fn_55230e, "c6 05 68 aa 5c 00 00");

// Kern der FPREM-Hilfe: Dividend und Divisor als 80-Bit-Werte im Rahmen von 0x552ebc, EDX = Skalierungsbits.
// Ergebnis in ST0, Divisor in ST1, Statuswort-Bits C0/C1/C3 wie bei FPREM.
// FUNCTION: STTA 0x552cb6
__declspec(naked) void crt_fprem_core_552cb6() {
    __asm {
        push eax
        push ebx
        push ecx
        mov eax, dword ptr [esp + 0x16]
        xor eax, 0x700
        test eax, 0x700
        jnz L_552e50
        shr eax, 0xb
        and eax, 0xf
        cmp byte ptr [eax + 0x5adc1c], 0x0
        jz L_552e50
        mov eax, dword ptr [esp + 0x16]
        and eax, 0x7fff0000
        cmp eax, 0x7fff0000
        jz L_552e50
        mov eax, dword ptr [esp + 0x2e]
        and eax, 0x7fff0000
        jz L_552e50
        cmp eax, 0x7fff0000
        jz L_552e50
        mov eax, dword ptr [esp + 0x2c]
        add eax, eax
        jnz L_552e50
        mov eax, dword ptr [esp + 0x14]
        add eax, eax
        jnz L_552e50
        mov eax, dword ptr [esp + 0x18]
        and eax, 0x7fff
        add eax, 0x3f
        mov ebx, dword ptr [esp + 0x30]
        and ebx, 0x7fff
        sub ebx, eax
        ja L_552d9e
    L_552d40:
        mov eax, dword ptr [esp + 0x18]
        and eax, 0x7fff
        add eax, 0xa
        mov ebx, dword ptr [esp + 0x30]
        and ebx, 0x7fff
        sub ebx, eax
        js L_552e50
        fld tbyte ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x30]
        and ebx, 0x7fff
        mov ecx, ebx
        sub ebx, eax
        and ebx, 0x7
        or ebx, 0x4
        sub ecx, ebx
        mov ebx, eax
        and ebx, 0x8000
        or ecx, ebx
        mov dword ptr [esp + 0x18], ecx
        fld tbyte ptr [esp + 0x10]
        mov dword ptr [esp + 0x18], eax
        fxch st(1)
        fprem
        fstp tbyte ptr [esp + 0x28]
        fstp st
        jmp L_552d40
    L_552d9e:
        test edx, 0x2
        jnz L_552dae
        fld tbyte ptr [esp + 0x10]
        fstp tbyte ptr [esp + 0x1c]
    L_552dae:
        fnstcw word ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x34]
        or eax, 0x33f
        mov dword ptr [esp + 0x38], eax
        fldcw word ptr [esp + 0x38]
        mov eax, dword ptr [esp + 0x18]
        and eax, 0x7fff
        mov ebx, dword ptr [esp + 0x30]
        and ebx, 0x7fff
        sub ebx, eax
        and ebx, 0x3f
        or ebx, 0x20
        add ebx, 0x1
        mov ecx, ebx
        mov eax, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x30]
        and ebx, 0x7fff
        and eax, 0x8000
        or ebx, eax
        mov dword ptr [esp + 0x18], ebx
        fld tbyte ptr [esp + 0x10]
        fabs
        fld tbyte ptr [esp + 0x28]
        fabs
    L_552e08:
        fcom st(1)
        fnstsw ax
        and eax, 0x100
        jnz L_552e15
        fsub st, st(1)
    L_552e15:
        fxch st(1)
        fmul qword ptr ds:[0x5adc4c]
        fxch st(1)
        sub ecx, 0x1
        jnz L_552e08
        mov ebx, dword ptr [esp + 0x30]
        fstp tbyte ptr [esp + 0x28]
        fstp st
        fld tbyte ptr [esp + 0x1c]
        fld tbyte ptr ds:[0x5adc54]
        fprem
        fstp st
        fld tbyte ptr [esp + 0x28]
        fldcw word ptr [esp + 0x34]
        and ebx, 0x8000
        jz L_552e5a
        fchs
        jmp L_552e5a
    L_552e50:
        fld tbyte ptr [esp + 0x10]
        fld tbyte ptr [esp + 0x28]
        fprem
    L_552e5a:
        test edx, 0x3
        jz L_552eb8
        fnstsw word ptr [esp + 0x3c]
        test edx, 0x1
        jz L_552e8d
        fnstcw word ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x34]
        or eax, 0x300
        mov dword ptr [esp + 0x38], eax
        fldcw word ptr [esp + 0x38]
        fmul qword ptr ds:[0x5adc3c]
        fldcw word ptr [esp + 0x34]
    L_552e8d:
        mov eax, dword ptr [esp + 0x3c]
        fxch st(1)
        fstp st
        fld tbyte ptr [esp + 0x1c]
        fxch st(1)
        and eax, 0x4300
        sub esp, 0x1c
        fnstenv [esp]
        and dword ptr [esp + 0x4], 0xbcff
        or dword ptr [esp + 0x4], eax
        fldenv [esp]
        add esp, 0x1c
    L_552eb8:
        pop ecx
        pop ebx
        pop eax
        ret
    }
}
RE_HOOK(0x552cb6, crt_fprem_core_552cb6, "50 53 51 8b 44 24 16");

// FPREM-Ersatz: ST0 Dividend, ST1 Divisor, Ergebnis wie FPREM. Kleine Exponenten werden vorher hochskaliert.
// FUNCTION: STTA 0x552ebc
__declspec(naked) void crt_fprem_552ebc() {
    __asm {
        push edx
        sub esp, 0x30
        fstp tbyte ptr [esp + 0x18]
        fstp tbyte ptr [esp]
        xor edx, edx
        mov eax, dword ptr [esp + 0x6]
        test eax, 0x7fff0000
        jz L_552ede
        call crt_fprem_core_552cb6
        add esp, 0x30
        pop edx
        ret
    L_552ede:
        fld tbyte ptr [esp]
        fld tbyte ptr [esp + 0x18]
        mov eax, dword ptr [esp]
        or eax, dword ptr [esp + 0x4]
        jz L_552f67
        fxch st(1)
        fstp tbyte ptr [esp + 0xc]
        fld tbyte ptr [esp]
        fxch st(1)
        or edx, 0x2
        fnstcw word ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x24]
        or eax, 0x33f
        mov dword ptr [esp + 0x28], eax
        fldcw word ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x20]
        and eax, 0x7fff
        cmp eax, 0x7fbe
        ja L_552f39
        or edx, 0x1
        fmul qword ptr ds:[0x5adc34]
        fstp tbyte ptr [esp + 0x18]
        fmul qword ptr ds:[0x5adc34]
        fstp tbyte ptr [esp]
        jmp L_552f59
    L_552f39:
        fnstcw word ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x24]
        or eax, 0x300
        mov dword ptr [esp + 0x28], eax
        fldcw word ptr [esp + 0x28]
        fstp st
        fmul qword ptr ds:[0x5adc34]
        fstp tbyte ptr [esp]
    L_552f59:
        fldcw word ptr [esp + 0x24]
        call crt_fprem_core_552cb6
        add esp, 0x30
        pop edx
        ret
    L_552f67:
        fprem
        add esp, 0x30
        pop edx
        ret
    }
}
RE_HOOK(0x552ebc, crt_fprem_552ebc, "52 83 ec 30 db 7c 24 18");

// ---- Welle 22 (Paket w22_1): __cfltcvt, x87-Verteiler der Mathe-Intrinsics, 64-Bit-Multiplikation.
// Die asm-Funktionen sind naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix und Call-Kodierung). Die Verteiler arbeiten im EBP-Rahmen des Aufrufers
// (0x2a0 Byte: EBP-0xa4 Steuerwort, EBP-0x94 Tabellenzeiger, EBP-0x90 Fehlercode) mit EDX = Tabelle des Intrinsics
// und den Werten in ST0/ST1.

// Gleitkommazahl formatieren: 'e'/'E' wissenschaftlich, 'f' Festkomma, sonst %g.
// FUNCTION: STTA 0x55103e
char* __cdecl __cfltcvt(const double* arg, char* buf, int fmt, int prec, int caps) {
    if (fmt == 'e' || fmt == 'E') return crt_cftoe_550d77(arg, buf, prec, caps);
    if (fmt == 'f') return crt_cftof_550e7b(arg, buf, prec);
    return crt_cftog_550f59(arg, buf, prec, caps);
}
RE_HOOK(0x55103e, __cfltcvt, "55 8b ec 83 7d 10 65");

// Verteiler für Intrinsics mit einem Argument: Steuerwort setzen, ST0 per FXAM klassifizieren, über die Tabelle
// 0x5adbed den Eintrag der Tabelle in EDX wählen und dorthin springen.
// FUNCTION: STTA 0x551ea0
__declspec(naked) void __trandisp1() {
    __asm {
        cmp byte ptr [edx + 0xe], 0x5
        jnz L_551eb7
        mov bx, word ptr [ebp - 0xa4]
        or bh, 0x2
        and bh, 0xfe
        mov bl, 0x3f
        jmp L_551ebb
    L_551eb7:
        mov bx, 0x133f
    L_551ebb:
        mov word ptr [ebp - 0xa2], bx
        fldcw word ptr [ebp - 0xa2]
        mov ebx, 0x5adbed
        fxam
        mov dword ptr [ebp - 0x94], edx
        fstsw word ptr [ebp - 0xa0]
        mov byte ptr [ebp - 0x90], 0x0
        fwait
        mov cl, byte ptr [ebp - 0x9f]
        shl cl, 0x1
        sar cl, 0x1
        rol cl, 0x1
        mov al, cl
        and al, 0xf
        xlat
        movsx eax, al
        and ecx, 0x404
        mov ebx, edx
        add ebx, eax
        add ebx, 0x10
        jmp dword ptr [ebx]
    }
}
RE_HOOK(0x551ea0, __trandisp1, "80 7a 0e 05 75 11");

// Wie __trandisp1 für zwei Argumente: ST0 und ST1 klassifizieren, Index aus beiden Klassen.
// FUNCTION: STTA 0x551f07
__declspec(naked) void __trandisp2() {
    __asm {
        cmp byte ptr [edx + 0xe], 0x5
        jnz L_551f1e
        mov bx, word ptr [ebp - 0xa4]
        or bh, 0x2
        and bh, 0xfe
        mov bl, 0x3f
        jmp L_551f22
    L_551f1e:
        mov bx, 0x133f
    L_551f22:
        mov word ptr [ebp - 0xa2], bx
        fldcw word ptr [ebp - 0xa2]
        mov ebx, 0x5adbed
        fxam
        mov dword ptr [ebp - 0x94], edx
        fstsw word ptr [ebp - 0xa0]
        mov byte ptr [ebp - 0x90], 0x0
        fxch st(1)
        mov cl, byte ptr [ebp - 0x9f]
        fxam
        fstsw word ptr [ebp - 0xa0]
        fxch st(1)
        mov ch, byte ptr [ebp - 0x9f]
        shl ch, 0x1
        sar ch, 0x1
        rol ch, 0x1
        mov al, ch
        and al, 0xf
        xlat
        mov ah, al
        shl cl, 0x1
        sar cl, 0x1
        rol cl, 0x1
        mov al, cl
        and al, 0xf
        xlat
        shl ah, 0x1
        shl ah, 0x1
        or al, ah
        movsx eax, al
        and ecx, 0x404
        mov ebx, edx
        add ebx, eax
        add ebx, 0x10
        jmp dword ptr [ebx]
    }
}
RE_HOOK(0x551f07, __trandisp2, "80 7a 0e 05 75 11");

// Fehlerbehandlung mit einem Argument: EAX Fehlertyp, ECX Name, EDX Nummer, ST0 Ergebnis, Steuerwort auf dem
// Stapel; ruft 0x557b5e, lädt das Ergebnis zurück und stellt das Steuerwort wieder her.
// FUNCTION: STTA 0x552087
__declspec(naked) void crt_start_one_arg_error_552087() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0x20
        mov dword ptr [ebp - 0x20], eax
        fstp qword ptr [ebp - 0x8]
        mov dword ptr [ebp - 0x1c], ecx
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0x14]
        mov dword ptr [ebp - 0x18], eax
        mov dword ptr [ebp - 0x14], ecx
        lea eax, dword ptr [ebp + 0x8]
        lea ecx, dword ptr [ebp - 0x20]
        push eax
        push ecx
        push edx
        call dword ptr [crt_fp_error_dispatch_557b5e]
        add esp, 0xc
        fld qword ptr [ebp - 0x8]
        cmp word ptr [ebp + 0x8], 0x27f
        jz L_5520c1
        fldcw word ptr [ebp + 0x8]
    L_5520c1:
        leave
        ret
    }
}
RE_HOOK(0x552087, crt_start_one_arg_error_552087, "55 8b ec 83 c4 e0");

// Ende eines Mathe-Intrinsics: gesichertes Steuerwort auf dem Stapel, bei Genauigkeitsfehler (0x20)
// Fehlerbehandlung, sonst Steuerwort zurück; nimmt das Steuerwort vom Stapel.
// FUNCTION: STTA 0x55217b
__declspec(naked) void __math_exit() {
    __asm {
        mov ax, word ptr [esp]
        cmp ax, 0x27f
        jz L_5521a3
        and ax, 0x20
        jz L_5521a0
        fstsw ax
        and ax, 0x20
        jz L_5521a0
        mov eax, 0x8
        call crt_start_one_arg_error_552087
        pop edx
        ret
    L_5521a0:
        fldcw word ptr [esp]
    L_5521a3:
        pop edx
        ret
    }
}
RE_HOOK(0x55217b, __math_exit, "66 8b 04 24 66 3d 7f 02");

// double vom Stapel nach ST0 laden; Unendlich und NaN als 80-Bit-Wert mit gleicher Mantisse (ohne Signal
// bei signalisierendem NaN).
// FUNCTION: STTA 0x552471
__declspec(naked) void __fload() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0xc
        push ebx
        mov ax, word ptr [ebp + 0xe]
        mov bx, ax
        and ax, 0x7ff0
        cmp ax, 0x7ff0
        jnz L_5524a7
        or bx, 0x7fff
        mov word ptr [ebp - 0x2], bx
        mov eax, dword ptr [ebp + 0xc]
        mov ebx, dword ptr [ebp + 0x8]
        shld eax, ebx, 0xb
        mov dword ptr [ebp - 0x6], eax
        mov dword ptr [ebp - 0xa], ebx
        fld tbyte ptr [ebp - 0xa]
        jmp L_5524aa
    L_5524a7:
        fld qword ptr [ebp + 0x8]
    L_5524aa:
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x552471, __fload, "55 8b ec 83 c4 f4");

// Intrinsic mit zwei Argumenten in ST0/ST1: Rahmen anlegen, Argumente sichern (wenn 0x5b0468 = 0), verteilen,
// Ergebnis prüfen.
// FUNCTION: STTA 0x552260
__declspec(naked) void __cintrindisp2() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, 0xfffffd60
        push ebx
        fstcw word ptr [ebp - 0xa4]
        fwait
        cmp dword ptr ds:[0x5b0468], 0x0
        jz L_55228f
    L_55227b:
        call __trandisp2
        mov byte ptr ds:[0x5caa68], 0x1
        call crt_fp_check_result_552315
        pop ebx
        leave
        ret
    L_55228f:
        fxch st(1)
        fst qword ptr [ebp - 0x86]
        fxch st(1)
        fst qword ptr [ebp - 0x7e]
        jmp L_55227b
    }
}
RE_HOOK(0x552260, __cintrindisp2, "55 8b ec 81 c4 60 fd ff ff");

// Intrinsic mit einem Argument in ST0: wie __cintrindisp2.
// FUNCTION: STTA 0x55229e
__declspec(naked) void __cintrindisp1() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, 0xfffffd60
        push ebx
        fstcw word ptr [ebp - 0xa4]
        cmp dword ptr ds:[0x5b0468], 0x0
        jz L_5522cc
    L_5522b8:
        call __trandisp1
        mov byte ptr ds:[0x5caa68], 0x1
        call crt_fp_check_result_552315
        pop ebx
        leave
        ret
    L_5522cc:
        fst qword ptr [ebp - 0x86]
        jmp L_5522b8
    }
}
RE_HOOK(0x55229e, __cintrindisp1, "55 8b ec 81 c4 60 fd ff ff");

// Mathe-Funktion mit zwei double-Argumenten auf dem Stapel: laden, verteilen, Ergebnis prüfen (ST0).
// FUNCTION: STTA 0x5522d4
__declspec(naked) void __ctrandisp2() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, 0xfffffd60
        push ebx
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call __fload
        add esp, 0x8
        push dword ptr [ebp + 0x14]
        push dword ptr [ebp + 0x10]
        call __fload
        add esp, 0x8
        fstcw word ptr [ebp - 0xa4]
        call __trandisp2
        call crt_fn_55230e
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x5522d4, __ctrandisp2, "55 8b ec 81 c4 60 fd ff ff");

// Mathe-Funktion mit einem double-Argument auf dem Stapel: laden, verteilen, Ergebnis prüfen (ST0).
// FUNCTION: STTA 0x552445
__declspec(naked) void __ctrandisp1() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, 0xfffffd60
        push ebx
        push dword ptr [ebp + 0xc]
        push dword ptr [ebp + 0x8]
        call __fload
        add esp, 0x8
        fstcw word ptr [ebp - 0xa4]
        call __trandisp1
        call crt_fn_55230e
        pop ebx
        leave
        ret
    }
}
RE_HOOK(0x552445, __ctrandisp1, "55 8b ec 81 c4 60 fd ff ff");

// 64-Bit-Multiplikation, Ergebnis EDX:EAX, räumt 16 Byte ab.
// FUNCTION: STTA 0x5536a0
__declspec(naked) long long __stdcall __allmul(long long, long long) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        mov ecx, dword ptr [esp + 0x10]
        or ecx, eax
        mov ecx, dword ptr [esp + 0xc]
        jnz L_5536b9
        mov eax, dword ptr [esp + 0x4]
        mul ecx
        ret 0x10
    L_5536b9:
        push ebx
        mul ecx
        mov ebx, eax
        mov eax, dword ptr [esp + 0x8]
        mul dword ptr [esp + 0x14]
        add ebx, eax
        mov eax, dword ptr [esp + 0x8]
        mul ecx
        add edx, ebx
        pop ebx
        ret 0x10
    }
}
RE_HOOK(0x5536a0, __allmul, "8b 44 24 08 8b 4c 24 10");
