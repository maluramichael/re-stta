// CRT-Funktionen der Exe aus 0x550000 bis 0x553fff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Enthalten: strchr, Kopieren mit Doppelbyte-Zeichen, memmove, Fehlerabbildung, Tabellensuche, x87-Hilfen.
// Nicht nachgebaut: 0x55230e (Fragment mitten in einer Funktion, nutzt deren EBP), 0x552070 (springt in fremden Code),
// 0x55392e (Locale-Init, löscht die Zeichentabelle), 0x551446 (Startcode, Handle-Tabelle), 0x553eb0 (Startcode,
// Kommandozeile zerlegen), 0x552cb6 (x87-Rest-Hilfe mit FNSTENV, Register-Konvention).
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
uint8_t& g_ctype_table_86b0c0 = re::global<uint8_t>(0x86b0c0);  // Zeichenklassen, Index Zeichen + 1, Bit 2 = Führungsbyte

// Tabelle der Fehlerabbildung: 8-Byte-Einträge (Code, Wert) von 0x5ada60 bis 0x5adbc8.
int* const g_error_map_begin = reinterpret_cast<int*>(0x5ada60);
int* const g_error_map_end = reinterpret_cast<int*>(0x5adbc8);

// Tabelle mit 12-Byte-Einträgen, erstes Feld ist der Schlüssel; Anzahl in 0x5aded8.
int* const g_keyed_table_5ade58 = reinterpret_cast<int*>(0x5ade58);
int& g_keyed_table_count_5aded8 = re::global<int>(0x5aded8);

bool is_lead_byte(uint8_t c) { return ((&g_ctype_table_86b0c0)[c + 1] & 4) != 0; }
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

// Schreibt zwei Dezimalziffern von value (Quotient und Rest durch 10, vorzeichenbehaftet) und gibt den Zeiger dahinter zurück.
// FUNCTION: STTA 0x551162
char* __cdecl crt_put_two_digits_551162(char* out, int value) {
    out[0] = static_cast<char>(value / 10 + '0');
    out[1] = static_cast<char>(value % 10 + '0');
    return out + 2;
}
RE_HOOK(0x551162, crt_put_two_digits_551162, "8b 44 24 08 56 6a 0a 99 59");

// Obere 32 Bit eines double: Exponentenbits, bleiben alle gesetzt (NaN/Inf), kommt der ganze Wert zurück.
// FUNCTION: STTA 0x552158
uint32_t __cdecl crt_fn_552158(uint32_t, uint32_t high) {
    const uint32_t exponent = high & 0x7ff00000;
    return exponent == 0x7ff00000 ? high : exponent;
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

// Register-Konvention: EAX = Statuswort-Bits, ST0 wird verändert. Ergebnis 7, wenn Bit 0x80000 gesetzt, sonst 1 (ST0 += Konstante).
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

// Länge einer Zeichenkette, höchstens n (gibt n zurück, wenn bei n Zeichen noch kein Ende kommt). Liest wie das Original p[n].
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
        case 0x3a4: return 0x411;
        case 0x3a8: return 0x804;
        case 0x3b5: return 0x412;
        case 0x3b6: return 0x404;
        default: return 0;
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

// Puffer für einen Datenstrom (FILE in der Exe-CRT) anlegen: 0x1000 Byte per malloc, sonst der 2-Byte-Puffer im Strom selbst.
// Felder: 0 Zeiger, 4 Restzahl, 8 Puffer, 0xc Flags, 0x14 Notpuffer, 0x18 Puffergröße. Gibt den Pufferzeiger zurück.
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

// Fehlercode (Windows) auf den C-Fehlercode abbilden: Tabelle bei 0x5ada60, sonst Bereiche. Rückgabe des Originals ist undefiniert.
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
