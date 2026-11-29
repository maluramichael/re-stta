// CRT-Funktionen der Exe aus 0x54d000 bis 0x54ffff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Ausgelassen: 0x54d7bc (Initialisierung der Gleitkomma-Zeiger), 0x54e710 (Stapelprüfung), 0x54f222 (initterm).
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT

int& g_rand_seed = re::global<int>(0x5ad760);
int& g_stream_count = re::global<int>(0x86af80);
void**& g_stream_table = re::global<void**>(0x869f74);
int& g_mb_codepage_flag = re::global<int>(0x86afbc);
uint8_t* const g_ctype_table = &re::global<uint8_t>(0x86b0c1);  // Klassenbits je Zeichen, Bit 4 = Lead-Byte

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Startwert des Zufallsgenerators setzen
// FUNCTION: STTA 0x54e0b5
void __cdecl crt_srand(unsigned seed) { g_rand_seed = static_cast<int>(seed); }
RE_HOOK(0x54e0b5, crt_srand, "8b 44 24 04 a3 60 d7 5a 00");

// Linearer Kongruenzgenerator: seed = seed * 0x343fd + 0x269ec3, Ergebnis Bits 16 bis 30
// FUNCTION: STTA 0x54e0bf
int __cdecl crt_rand_54e0bf() {
    const uint32_t next = static_cast<uint32_t>(g_rand_seed) * 0x343fdu + 0x269ec3u;
    g_rand_seed = static_cast<int>(next);
    return static_cast<int>((next >> 16) & 0x7fff);
}
RE_HOOK(0x54e0bf, crt_rand_54e0bf, "a1 60 d7 5a 00 69 c0 fd 43 03 00");

// Rest von __cintrindisp2: EDX = Zeiger auf die Tabelle 0x5ad780, Sprung nach 0x552260 (alle Register unverändert)
// FUNCTION: STTA 0x54e29a
__declspec(naked) void crt_cintrindisp2_stub_54e29a() {
    __asm {
        mov edx, 0x5ad780
        push 0x552260
        ret
    }
}
RE_HOOK(0x54e29a, crt_cintrindisp2_stub_54e29a, "ba 80 d7 5a 00 e9");

// strstr: erstes Vorkommen von sub in s, leeres sub liefert s
// FUNCTION: STTA 0x54d710
char* __cdecl crt_strstr_54d710(char* s, const char* sub) {
    if (*sub == 0) return s;
    for (; *s; ++s) {
        const char* a = s;
        const char* b = sub;
        while (*b && *a == *b) {
            ++a;
            ++b;
        }
        if (*b == 0) return s;
    }
    return nullptr;
}
RE_HOOK(0x54d710, crt_strstr_54d710, "8b 4c 24 08 57 53 56 8a 11");

// strpbrk: erstes Zeichen von s, das in set vorkommt (Bitmenge über 256 Zeichen)
// FUNCTION: STTA 0x54f100
char* __cdecl crt_strpbrk_54f100(const char* s, const char* set) {
    uint8_t bits[32] = {};
    for (; *set; ++set) {
        const uint8_t c = static_cast<uint8_t>(*set);
        bits[c >> 3] |= static_cast<uint8_t>(1u << (c & 7));
    }
    for (; *s; ++s) {
        const uint8_t c = static_cast<uint8_t>(*s);
        if (bits[c >> 3] & (1u << (c & 7))) return const_cast<char*>(s);
    }
    return nullptr;
}
RE_HOOK(0x54f100, crt_strpbrk_54f100, "55 8b ec 56 33 c0 50 50");

// Zeichen vor cur im Mehrbyte-Text ab start; 0, wenn cur nicht hinter start liegt
// FUNCTION: STTA 0x54f23c
uint8_t* __cdecl crt_prev_char_54f23c(uint8_t* start, uint8_t* cur) {
    if (start >= cur) return nullptr;
    if (g_mb_codepage_flag != 0) {
        uint8_t* p = cur - 1;
        if (g_ctype_table[*p] & 4) return cur - 2;
        do {
            --p;
            if (start > p) break;
        } while (g_ctype_table[*p] & 4);
        cur -= (cur - p) & 1;
    }
    return cur - 1;
}
RE_HOOK(0x54f23c, crt_prev_char_54f23c, "8b 44 24 08 39 44 24 04");

// memmove: bei Überlappung (dst hinter src, innerhalb src+n) rückwärts, sonst vorwärts; Rückgabe dst
// FUNCTION: STTA 0x54dd80
void* __cdecl crt_memmove_54dd80(void* dst, const void* src, size_t n) {
    uint8_t* d = static_cast<uint8_t*>(dst);
    const uint8_t* s = static_cast<const uint8_t*>(src);
    if (d > s && d < s + n) {
        while (n--) d[n] = s[n];
    } else {
        for (size_t i = 0; i < n; ++i) d[i] = s[i];
    }
    return dst;
}
RE_HOOK(0x54dd80, crt_memmove_54dd80, "55 8b ec 57 56 8b 75 0c");

// n Bytes zwischen a und b vertauschen; liefert a + n (a bei a == b)
// FUNCTION: STTA 0x54e6d6
uint8_t* __cdecl crt_swap_bytes_54e6d6(uint8_t* a, uint8_t* b, int n) {
    if (a == b) return a;
    for (; n != 0; --n) {
        const uint8_t t = *a;
        *a++ = *b;
        *b++ = t;
    }
    return a;
}
RE_HOOK(0x54e6d6, crt_swap_bytes_54e6d6, "8b 44 24 04 8b 4c 24 08 3b c1");

// Gültigkeit eines Laufwerks (1 = A:) per GetDriveTypeA; 0 oder 1 (unbekannt, kein Wurzelverzeichnis) heißt ungültig.
// Laufwerk 0 (aktuelles) gilt als gültig.
// FUNCTION: STTA 0x54ef9c
int __cdecl crt_drive_valid_54ef9c(int drive) {
    if (drive != 0) {
        char root[4] = {static_cast<char>(drive + 0x40), ':', '\\', 0};
        const UINT type = GetDriveTypeA(root);
        if (type == 0 || type == 1) return 0;
    }
    return 1;
}
RE_HOOK(0x54ef9c, crt_drive_valid_54ef9c, "55 8b ec 8b 45 08 85 c0");

// Freien Eintrag der Stream-Tabelle (32-Byte-Blöcke) suchen oder anlegen und zurücksetzen; 0, wenn keiner frei ist
// FUNCTION: STTA 0x54f4d2
void* __cdecl crt_stream_alloc_54f4d2() {
    void* p = nullptr;
    for (int i = 0; i < g_stream_count; ++i) {
        void* entry = g_stream_table[i];
        if (entry == nullptr) {
            g_stream_table[i] = crt_malloc(0x20);
            p = g_stream_table[i];
            if (p == nullptr) return nullptr;
            break;
        }
        if ((at<uint8_t>(entry, 0xc) & 0x83) == 0) {
            p = entry;
            break;
        }
    }
    if (p == nullptr) return nullptr;
    at(p, 0x10) = -1;
    at(p, 0x04) = 0;
    at(p, 0x0c) = 0;
    at(p, 0x08) = 0;
    at(p, 0x00) = 0;
    at(p, 0x1c) = 0;
    return p;
}
RE_HOOK(0x54f4d2, crt_stream_alloc_54f4d2, "8b 15 80 af 86 00 53 55 56");

// va_arg: Zeiger um 4 bzw. 8 Byte weiterschieben und den davor liegenden Wert liefern
// FUNCTION: STTA 0x54fe3e
int __cdecl crt_va_arg4_54fe3e(uint8_t** ap) {
    *ap += 4;
    return *reinterpret_cast<int*>(*ap - 4);
}
RE_HOOK(0x54fe3e, crt_va_arg4_54fe3e, "8b 44 24 04 83 00 04 8b 00");

// Wie oben mit 16-Bit-Wert; in EAX bleiben die oberen 16 Bit des neuen Zeigers stehen
// FUNCTION: STTA 0x54fe5b
uint32_t __cdecl crt_va_arg_word_54fe5b(uint8_t** ap) {
    *ap += 4;
    return (reinterpret_cast<uint32_t>(*ap) & 0xffff0000u) | *reinterpret_cast<uint16_t*>(*ap - 4);
}
RE_HOOK(0x54fe5b, crt_va_arg_word_54fe5b, "8b 44 24 04 83 00 04 8b 00");

// FUNCTION: STTA 0x54fe4b
int64_t __cdecl crt_va_arg8_54fe4b(uint8_t** ap) {
    *ap += 8;
    return *reinterpret_cast<int64_t*>(*ap - 8);
}
RE_HOOK(0x54fe4b, crt_va_arg8_54fe4b, "8b 44 24 04 83 00 08 8b 08");

// Drei Winkel (Arkustangens-Kette über Matrixelemente, Index über Tabellen bei 0x5ad728 bis 0x5ad730 aus den Bits von
// flags) in out[0..2], out[3] = (float)flags. x87 (FSQRT, FPATAN) bitgleich, darum 1:1 aus dem Maschinencode.
// Zweck (Euler-Winkel aus Matrix) aus dem Rechenmuster geschlossen, nicht belegt.
// FUNCTION: STTA 0x54d260
__declspec(naked) void __cdecl matrix_euler_54d260(float* out, const float* m, unsigned flags) {
    __asm {
        sub esp, 0x14
        mov eax, [esp + 0x20]
        push ebx
        push ebp
        mov ebp, eax
        push esi
        push edi
        shr eax, 1
        mov edi, eax
        and ebp, 1
        shr eax, 1
        mov ebx, eax
        and edi, 1
        shr eax, 1
        and eax, 3
        and ebx, 1
        mov [esp + 0x10], ebp
        movsx ecx, byte ptr [eax + 0x5ad730]
        mov eax, ecx
        movsx edx, byte ptr [ecx + ebx + 0x5ad728]
        sub eax, ebx
        cmp edi, 1
        movsx esi, byte ptr [eax + 0x5ad729]
        jnz L_34a
        mov edi, [esp + 0x2c]
        lea eax, [esi + ecx * 4]
        fld dword ptr [edi + eax * 4]
        lea ebp, [edi + eax * 4]
        lea eax, [edx + ecx * 4]
        fld dword ptr [edi + eax * 4]
        lea eax, [edi + eax * 4]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        mov [esp + 0x2c], eax
        faddp st(1), st(0)
        fsqrt
        fstp st(2)
        fstp st(0)
        _emit 0xdc
        _emit 0x15
        _emit 0x28
        _emit 0xca
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x41
        jnz L_319
        mov eax, [esp + 0x2c]
        lea edx, [ecx + edx * 4]
        fld dword ptr [eax]
        fld dword ptr [ebp]
        fpatan
        lea eax, [ecx + ecx * 4]
        mov ebp, [esp + 0x10]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edi + eax * 4]
        fpatan
        lea eax, [ecx + esi * 4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [edi + edx * 4]
        fld dword ptr [edi + eax * 4]
        fchs
        fpatan
        fstp dword ptr [esp + 0x1c]
        jmp L_3e9
    L_319:
        lea eax, [esi + edx * 4]
        lea edx, [edx + edx * 4]
        mov ebp, [esp + 0x10]
        mov dword ptr [esp + 0x1c], 0
        fld dword ptr [edi + eax * 4]
        fchs
        fld dword ptr [edi + edx * 4]
        fpatan
        lea eax, [ecx + ecx * 4]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edi + eax * 4]
        fpatan
        fstp dword ptr [esp + 0x18]
        jmp L_3e9
    L_34a:
        mov edi, [esp + 0x2c]
        lea eax, [ecx + edx * 4]
        fld dword ptr [edi + eax * 4]
        lea eax, [edi + eax * 4]
        mov [esp + 0x2c], eax
        lea eax, [ecx + ecx * 4]
        fld dword ptr [edi + eax * 4]
        lea eax, [edi + eax * 4]
        fld st(1)
        fmulp st(2), st(0)
        mov [esp + 0x10], eax
        fld st(0)
        fmul st(0), st(1)
        faddp st(2), st(0)
        fxch st(1)
        fsqrt
        fxch st(1)
        fstp st(0)
        _emit 0xdc
        _emit 0x15
        _emit 0x28
        _emit 0xca
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x41
        jnz L_3bd
        lea edx, [edx + esi * 4]
        lea eax, [esi + esi * 4]
        lea ecx, [ecx + esi * 4]
        fld dword ptr [edi + edx * 4]
        fld dword ptr [edi + eax * 4]
        fpatan
        mov edx, [esp + 0x2c]
        mov eax, [esp + 0x10]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edi + ecx * 4]
        fchs
        fxch st(1)
        fpatan
        fstp dword ptr [esp + 0x18]
        fld dword ptr [edx]
        fld dword ptr [eax]
        fpatan
        fstp dword ptr [esp + 0x1c]
        jmp L_3e9
    L_3bd:
        lea eax, [esi + edx * 4]
        lea edx, [edx + edx * 4]
        mov dword ptr [esp + 0x1c], 0
        fld dword ptr [edi + eax * 4]
        fchs
        fld dword ptr [edi + edx * 4]
        fpatan
        lea eax, [ecx + esi * 4]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edi + eax * 4]
        fchs
        fxch st(1)
        fpatan
        fstp dword ptr [esp + 0x18]
    L_3e9:
        cmp ebx, 1
        jnz L_40c
        fld dword ptr [esp + 0x14]
        fchs
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fchs
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fchs
        fstp dword ptr [esp + 0x1c]
    L_40c:
        pop edi
        pop esi
        cmp ebp, 1
        pop ebp
        pop ebx
        jnz L_425
        fld dword ptr [esp + 4]
        mov ecx, [esp + 0xc]
        fstp dword ptr [esp + 0xc]
        mov [esp + 4], ecx
    L_425:
        mov eax, [esp + 0x18]
        mov ecx, [esp + 4]
        fild dword ptr [esp + 0x20]
        mov edx, eax
        fstp dword ptr [esp + 0x10]
        mov [edx], ecx
        mov ecx, [esp + 8]
        mov [edx + 4], ecx
        mov ecx, [esp + 0xc]
        mov [edx + 8], ecx
        mov ecx, [esp + 0x10]
        mov [edx + 0xc], ecx
        add esp, 0x14
        ret
    }
}
RE_HOOK(0x54d260, matrix_euler_54d260, "83 ec 14 8b 44 24 20 53");
