// CRT-Funktionen der Exe aus 0x54d000 bis 0x54ffff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Ausgelassen: 0x54d7bc (Initialisierung der Gleitkomma-Zeiger), 0x54e710 (Stapelprüfung), 0x54f222 (initterm),
// weitere Auslassungen der Welle 15 am Beginn ihres Abschnitts.
#include "re.h"

#include <windows.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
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

void* __cdecl crt_malloc(size_t size);  // malloc der Exe-CRT, Nachbau am Dateiende (Welle 22)

// Startwert des Zufallsgenerators setzen
// FUNCTION: STTA 0x54e0b5
void __cdecl crt_srand(unsigned seed) {
    g_rand_seed = static_cast<int>(seed);
}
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

// ---- Welle 15: Pfade, Streams, Zeichenklassen, qsort, Datei-Deskriptoren (Paket w15_11)
// 0x54d7a4, 0x54ec55, 0x54ecb7, 0x54ed2b, 0x54f13a, 0x54f167 und 0x54f189 (Startcode, Programmende, Kern von
// malloc und free) stehen seit Welle X (#3174) in crt_rest_0.cpp. Die Kerne von acos und asin (0x54e1dd, 0x54e3ad)
// stehen seit Welle 21 als naked asm am Dateiende.

int __cdecl crt_isctype_54e73f(int c, int mask);
void* __cdecl crt_openfile_54f362(const char* name, const char* mode, int shflag, void* stream);
int __cdecl crt_flsbuf_54f54a(int ch, void* f);
char* __cdecl crt_getcwd_54eeb8(char* buf, int size);

namespace {
auto* const crt_strlen_550920 = re::orig<size_t __cdecl(const char*)>(0x550920);
auto* const crt_spawn_ext_550a6c = re::orig<int __cdecl(const char*, const char* const*, const char* const*)>(0x550a6c);
auto* const crt_localtime_55118a = re::orig<int* __cdecl(const int*)>(0x55118a);
auto* const crt_asctime_5510b4 = re::orig<char* __cdecl(const int*)>(0x5510b4);
auto* const crt_fn_551e0b = re::orig<const uint8_t* __cdecl(const char*, size_t, int, int)>(0x551e0b);
auto* const crt_fn_552158 = re::orig<uint32_t __cdecl(uint32_t, uint32_t)>(0x552158);
auto* const fn_55323b = re::orig<int __cdecl(int, unsigned, const uint8_t*, int, uint8_t*, int, int, int)>(0x55323b);
auto* const crt_getstringtype_553554 =
    re::orig<int __cdecl(unsigned, const uint8_t*, int, uint16_t*, int, int, int)>(0x553554);
auto* const crt_fill_buffer_551ad5 = re::orig<int __cdecl(void*)>(0x551ad5);
auto* const crt_stream_alloc_buffer_5536d4 = re::orig<void* __cdecl(void*)>(0x5536d4);
auto* const crt_mbs_strncpy_553af8 = re::orig<char* __cdecl(char*, const char*, unsigned)>(0x553af8);
auto* const crt_write_5515f1 = re::orig<int __cdecl(unsigned, const void*, unsigned)>(0x5515f1);
auto* const fn_5513ac = re::orig<int __cdecl(unsigned, long, int)>(0x5513ac);
auto* const crt_strcpy_555b80 = re::orig<char* __cdecl(char*, const char*)>(0x555b80);
auto* const crt_mbctoupper_555c70 = re::orig<int __cdecl(int)>(0x555c70);
auto* const crt_map_oserr_551da4 = re::orig<void __cdecl(unsigned)>(0x551da4);
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);  // free der Exe-CRT
auto* const crt_get_osfhandle_555e71 = re::orig<int __cdecl(unsigned)>(0x555e71);
auto* const crt_free_osfhnd_555df7 = re::orig<int __cdecl(unsigned)>(0x555df7);
auto* const crt_sopen_555eae = re::orig<int __cdecl(const char*, int, int, int)>(0x555eae);
auto* const crt_fn_556167 = re::orig<int __cdecl(unsigned)>(0x556167);

int& g_mb_cur_max_5ad9ec = re::global<int>(0x5ad9ec);
uint8_t*& g_lead_table_5ad7e0 =
    re::global<uint8_t*>(0x5ad7e0);  // 2 Byte je Zeichen, Bit 0x80 im zweiten = Führungsbyte
int& g_mb_active_5caa48 = re::global<int>(0x5caa48);
int& g_dos_error_5ca9ac = re::global<int>(0x5ca9ac);
int& g_dos_error_5ca9b0 = re::global<int>(0x5ca9b0);
int& g_commode_5cabb4 = re::global<int>(0x5cabb4);  // Startwert der Stream-Flags beim Öffnen
int& g_buffers_allocated_5cabb0 = re::global<int>(0x5cabb0);
int* const g_osfile_table = reinterpret_cast<int*>(0x86b1e0);
unsigned& g_osfile_count = re::global<unsigned>(0x86b2e0);
uint8_t* const g_badioinfo_5ada58 = &re::global<uint8_t>(0x5ada58);  // Ersatzeintrag für Deskriptor -1
uint8_t* const g_stream_5affd0 = &re::global<uint8_t>(0x5affd0);     // zweiter Eintrag der Stream-Tabelle
uint8_t* const g_stream_5afff0 = &re::global<uint8_t>(0x5afff0);     // dritter Eintrag der Stream-Tabelle

// Zeichenklasse wie im Original: bei mehr als einem Byte je Zeichen über 0x54e73f, sonst unteres Byte der Tabelle.
int ctype_test(int c, int mask) {
    if (g_mb_cur_max_5ad9ec > 1) return crt_isctype_54e73f(c, mask);
    return g_lead_table_5ad7e0[c * 2] & mask;
}

uint8_t* osfile_entry(unsigned fd) {
    return reinterpret_cast<uint8_t*>(g_osfile_table[static_cast<int>(fd) >> 5]) + (fd & 0x1f) * 8;
}

using CmpFn = int(__cdecl*)(const void*, const void*);
}  // namespace

int __cdecl crt_fflush(void* f);  // Nachbau am Dateiende (Welle 22)

int __cdecl crt_output_54f65f(void* stream, const char* fmt, va_list ap);  // printf-Kern, Nachbau am Dateiende
int __cdecl crt_input_54fe69(void* stream, const char* fmt, va_list ap);   // scanf-Kern, Nachbau am Dateiende
void crt_acos_core_54e1dd();  // Kern von acos, Register-Konvention, Nachbau am Dateiende
void crt_asin_core_54e3ad();  // Kern von asin, Register-Konvention, Nachbau am Dateiende

// Pfad aus Laufwerk, Verzeichnis, Name und Endung zusammensetzen (Trenner und Punkt nur bei Bedarf)
// FUNCTION: STTA 0x54d460
void __cdecl crt_makepath_54d460(char* out, const char* drive, const char* dir, const char* fname, const char* ext) {
    char* p = out;
    if (drive != nullptr && *drive != 0) {
        *p++ = *drive;
        *p++ = ':';
    }
    if (dir != nullptr && *dir != 0) {
        const char* s = dir;
        do {
            *p++ = *s++;
        } while (*s != 0);
        const uint8_t* last = crt_prev_char_54f23c(reinterpret_cast<uint8_t*>(const_cast<char*>(dir)),
                                                   reinterpret_cast<uint8_t*>(const_cast<char*>(s)));
        if (*last != '/' && *last != '\\') *p++ = '\\';
    }
    if (fname != nullptr) {
        for (const char* s = fname; *s != 0; ++s) *p++ = *s;
    }
    if (ext == nullptr) {
        *p = 0;
        return;
    }
    if (*ext != 0 && *ext != '.') *p++ = '.';
    char c;
    do {
        c = *ext++;
        *p++ = c;
    } while (c != 0);
}
RE_HOOK(0x54d460, crt_makepath_54d460, "55 8b ec 8b 45 0c 56");

// Datei öffnen: freien Stream holen, dann Modus auswerten und öffnen (0 bei Fehler)
// FUNCTION: STTA 0x54d654
void* __cdecl crt_fsopen_54d654(const char* name, const char* mode, int shflag) {
    void* stream = crt_stream_alloc_54f4d2();
    if (stream == nullptr) return nullptr;
    return crt_openfile_54f362(name, mode, shflag, stream);
}
RE_HOOK(0x54d654, crt_fsopen_54d654, "e8 79 1e 00 00 85 c0");

// sscanf: Zeichenkette als Lese-Stream (Flags 0x49, Zähler = Länge) an den scanf-Kern
// FUNCTION: STTA 0x54d6d9
int __cdecl crt_sscanf_54d6d9(const char* buf, const char* fmt, ...) {
    uint8_t str[0x20] = {};
    at(str, 0xc) = 0x49;
    at<const char*>(str, 8) = buf;
    at<const char*>(str, 0) = buf;
    at(str, 4) = static_cast<int>(crt_strlen_550920(buf));
    va_list ap;
    va_start(ap, fmt);
    const int r = crt_input_54fe69(str, fmt, ap);
    va_end(ap);
    return r;
}
RE_HOOK(0x54d6d9, crt_sscanf_54d6d9, "55 8b ec 83 ec 20 8b 45 08");

// Programm starten mit Argumentliste auf dem Stapel (Zeiger auf das zweite Argument), Umgebung 0
// FUNCTION: STTA 0x54d790
int __cdecl fn_54d790(const char* path, ...) {
    va_list ap;
    va_start(ap, path);
    const int r = crt_spawn_ext_550a6c(path, reinterpret_cast<const char* const*>(ap), nullptr);
    va_end(ap);
    return r;
}
RE_HOOK(0x54d790, fn_54d790, "8d 44 24 08 6a 00 50");

// ctime: localtime, dann asctime; 0, wenn localtime scheitert
// FUNCTION: STTA 0x54d7f4
char* __cdecl crt_ctime_54d7f4(const int* t) {
    const int* tm = crt_localtime_55118a(t);
    if (tm == nullptr) return nullptr;
    return crt_asctime_5510b4(tm);
}
RE_HOOK(0x54d7f4, crt_ctime_54d7f4, "ff 74 24 04 e8 8d 39 00 00");

// _snprintf: Schreib-Stream auf den Puffer (Flags 0x42, Zähler = count), Abschluss 0 nur, wenn noch Platz ist
// FUNCTION: STTA 0x54dcfe
int __cdecl crt_snprintf_54dcfe(char* buf, int count, const char* fmt, ...) {
    uint8_t str[0x20] = {};
    at<char*>(str, 8) = buf;
    at<char*>(str, 0) = buf;
    at(str, 0xc) = 0x42;
    at(str, 4) = count;
    va_list ap;
    va_start(ap, fmt);
    const int r = crt_output_54f65f(str, fmt, ap);
    va_end(ap);
    if (--at(str, 4) < 0) {
        crt_flsbuf_54f54a(0, str);
    } else {
        *at<char*>(str, 0) = 0;
    }
    return r;
}
RE_HOOK(0x54dcfe, crt_snprintf_54dcfe, "55 8b ec 83 ec 20 8b 45 08");

// atof: Leerraum (Klasse 8) überspringen, Umwandlung über 0x551e0b, Ergebnis-double bei +0x10 in ST0
// FUNCTION: STTA 0x54e0dd
double __cdecl crt_atof_54e0dd(const char* s) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
    while (ctype_test(*p, 8) != 0) ++p;
    const char* q = reinterpret_cast<const char*>(p);
    const uint8_t* r = crt_fn_551e0b(q, crt_strlen_550920(q), 0, 0);
    return *reinterpret_cast<const double*>(r + 0x10);
}
RE_HOOK(0x54e0dd, crt_atof_54e0dd, "56 8b 74 24 08 83 3d ec d9 5a 00 01");

// acos: Argument und Ergebnis in ST0, Kern 0x54e1dd erwartet EAX und ZF von 0x552158, darum 1:1 aus dem Maschinencode
// FUNCTION: STTA 0x54e1c0
__declspec(naked) double crt_acos_54e1c0() {
    __asm {
        sub esp, 8
        fst qword ptr [esp]
        call dword ptr [crt_fn_552158]
        call crt_acos_core_54e1dd
        add esp, 8
        ret
    }
}
RE_HOOK(0x54e1c0, crt_acos_54e1c0, "83 ec 08 dd 14 24 e8 8d 3f 00 00");

// tolower mit Locale: ohne Handle nur A bis Z, sonst über LCMapString (Kleinschreibung 0x100), Doppelbyte-Zeichen
// aus Führungs- und Folgebyte
// FUNCTION: STTA 0x54e2c2
int __cdecl fn_54e2c2(int c) {
    if (g_mb_active_5caa48 == 0) {
        if (c >= 0x41 && c <= 0x5a) return c + 0x20;
        return c;
    }
    if (c < 0x100 && ctype_test(c, 1) == 0) return c;
    uint8_t in[4];
    memcpy(in, &c, sizeof in);
    int n;
    const uint8_t hi = static_cast<uint8_t>(c >> 8);
    if (g_lead_table_5ad7e0[hi * 2 + 1] & 0x80) {
        in[2] = 0;
        in[0] = hi;
        in[1] = static_cast<uint8_t>(c);
        n = 2;
    } else {
        in[1] = 0;
        in[0] = static_cast<uint8_t>(c);
        n = 1;
    }
    uint8_t out[4];
    const int r = fn_55323b(g_mb_active_5caa48, 0x100, in, n, out, 3, 0, 1);
    if (r == 0) return c;
    if (r == 1) return out[0];
    return out[1] << 8 | out[0];
}
RE_HOOK(0x54e2c2, fn_54e2c2, "55 8b ec 51 83 3d 48 aa 5c 00 00");

// asin: wie acos mit Kern 0x54e3ad
// FUNCTION: STTA 0x54e390
__declspec(naked) double crt_asin_54e390() {
    __asm {
        sub esp, 8
        fst qword ptr [esp]
        call dword ptr [crt_fn_552158]
        call crt_asin_core_54e3ad
        add esp, 8
        ret
    }
}
RE_HOOK(0x54e390, crt_asin_54e390, "83 ec 08 dd 14 24 e8 bd 3d 00 00");

// getc: Zeichen aus dem Puffer, bei leerem Puffer über 0x551ad5 nachfüllen
// FUNCTION: STTA 0x54e4e8
int __cdecl fn_54e4e8(void* f) {
    if (--at(f, 4) >= 0) {
        uint8_t* p = at<uint8_t*>(f, 0);
        const int c = *p;
        at<uint8_t*>(f, 0) = p + 1;
        return c;
    }
    return crt_fill_buffer_551ad5(f);
}
RE_HOOK(0x54e4e8, fn_54e4e8, "8b 54 24 04 ff 4a 04");

// Auswahlsortierung für kleine Bereiche (lo bis hi einschließlich): größtes Element nach hinten tauschen
// FUNCTION: STTA 0x54e688
void __cdecl crt_shortsort_54e688(uint8_t* lo, uint8_t* hi, unsigned width, CmpFn cmp) {
    if (hi <= lo) return;
    do {
        uint8_t* max = lo;
        for (uint8_t* p = lo + width; p <= hi; p += width) {
            if (cmp(p, max) > 0) max = p;
        }
        crt_swap_bytes_54e6d6(max, hi, static_cast<int>(width));
        hi -= width;
    } while (hi > lo);
}
RE_HOOK(0x54e688, crt_shortsort_54e688, "55 8b ec 8b 45 08 57");

// qsort: Teilung um das mittlere Element, bis 8 Elemente Auswahlsortierung, eigener Stapel mit 30 Einträgen
// FUNCTION: STTA 0x54e534
void __cdecl fn_54e534(void* base, unsigned num, unsigned width, CmpFn cmp) {
    if (num < 2 || width == 0) return;
    uint8_t* lostk[30];
    uint8_t* histk[30];
    int stkptr = 0;
    uint8_t* lo = static_cast<uint8_t*>(base);
    uint8_t* hi = lo + (num - 1) * width;
    for (;;) {
        const unsigned size = static_cast<unsigned>(hi - lo) / width + 1;
        if (size <= 8) {
            crt_shortsort_54e688(lo, hi, width, cmp);
        } else {
            crt_swap_bytes_54e6d6(lo + (size >> 1) * width, lo, static_cast<int>(width));
            uint8_t* loguy = lo;
            uint8_t* higuy = hi + width;
            for (;;) {
                do {
                    loguy += width;
                } while (loguy <= hi && cmp(loguy, lo) <= 0);
                do {
                    higuy -= width;
                } while (higuy > lo && cmp(higuy, lo) >= 0);
                if (higuy < loguy) break;
                crt_swap_bytes_54e6d6(loguy, higuy, static_cast<int>(width));
            }
            crt_swap_bytes_54e6d6(lo, higuy, static_cast<int>(width));
            if (static_cast<int>(higuy - lo) - 1 >= static_cast<int>(hi - loguy)) {
                if (lo + width < higuy) {
                    lostk[stkptr] = lo;
                    histk[stkptr] = higuy - width;
                    ++stkptr;
                }
                if (loguy < hi) {
                    lo = loguy;
                    continue;
                }
            } else {
                if (loguy < hi) {
                    lostk[stkptr] = loguy;
                    histk[stkptr] = hi;
                    ++stkptr;
                }
                if (lo + width < higuy) {
                    hi = higuy - width;
                    continue;
                }
            }
        }
        --stkptr;
        if (stkptr < 0) return;
        lo = lostk[stkptr];
        hi = histk[stkptr];
    }
}
RE_HOOK(0x54e534, fn_54e534, "55 8b ec 81 ec f8 00 00 00");

// Zeichenklasse (Maske) prüfen: -1 bis 255 aus der Tabelle, sonst über GetStringType (0x553554). Wie im Original
// liegt das Ergebnisfeld direkt vor der Maske: schreibt der Aufruf zwei Wörter, überschreibt das zweite die Maske.
// FUNCTION: STTA 0x54e73f
int __cdecl crt_isctype_54e73f(int c, int mask) {
    if (static_cast<unsigned>(c + 1) <= 0x100) {
        return *reinterpret_cast<const uint16_t*>(g_lead_table_5ad7e0 + c * 2) & mask;
    }
    const uint8_t hi = static_cast<uint8_t>(c >> 8);
    uint8_t buf[4] = {};
    int n;
    if (g_lead_table_5ad7e0[hi * 2 + 1] & 0x80) {
        buf[2] = 0;
        buf[0] = hi;
        buf[1] = static_cast<uint8_t>(c);
        n = 2;
    } else {
        buf[1] = 0;
        buf[0] = static_cast<uint8_t>(c);
        n = 1;
    }
    uint16_t slot[3] = {static_cast<uint16_t>(static_cast<uint32_t>(c) >> 16), static_cast<uint16_t>(mask),
                        static_cast<uint16_t>(static_cast<uint32_t>(mask) >> 16)};
    if (crt_getstringtype_553554(1, buf, n, slot, 0, 0, 1) == 0) return 0;
    return slot[0] & static_cast<int>(slot[1] | static_cast<uint32_t>(slot[2]) << 16);
}
RE_HOOK(0x54e73f, crt_isctype_54e73f, "55 8b ec 51 8b 45 08");

// atol: Leerraum überspringen, Vorzeichen, Dezimalziffern (Klasse 4), Überlauf wie im Original ohne Prüfung
// FUNCTION: STTA 0x54e7b4
int __cdecl crt_atol_54e7b4(const char* s) {
    const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
    while (ctype_test(*p, 8) != 0) ++p;
    int c = *p++;
    const int sign = c;
    if (c == '-' || c == '+') c = *p++;
    uint32_t total = 0;
    while (ctype_test(c, 4) != 0) {
        total = total * 10 + static_cast<uint32_t>(c - '0');
        c = *p++;
    }
    if (sign == '-') total = 0u - total;
    return static_cast<int>(total);
}
RE_HOOK(0x54e7b4, crt_atol_54e7b4, "53 55 56 57 8b 7c 24 14");

// FUNCTION: STTA 0x54e83f
int __cdecl crt_atoi_54e83f(const char* s) {
    return crt_atol_54e7b4(s);
}
RE_HOOK(0x54e83f, crt_atoi_54e83f, "ff 74 24 04 e8 6c ff ff ff");

// ungetc: Zeichen zurück in den Puffer (bei Zeichenketten-Streams nur, wenn es dort schon steht)
// FUNCTION: STTA 0x54e860
int __cdecl crt_ungetc_54e860(int c, void* f) {
    if (c == -1) return -1;
    const int flags = at(f, 0xc);
    if (!(flags & 1) && (!(flags & 0x80) || (flags & 2))) return -1;
    if (at(f, 8) == 0) crt_stream_alloc_buffer_5536d4(f);
    char*& ptr = at<char*>(f, 0);
    if (ptr == at<char*>(f, 8)) {
        if (at(f, 4) != 0) return -1;
        ++ptr;
    }
    if (at<uint8_t>(f, 0xc) & 0x40) {
        --ptr;
        if (*ptr != static_cast<char>(c)) {
            ++ptr;
            return -1;
        }
    } else {
        --ptr;
        *ptr = static_cast<char>(c);
    }
    at(f, 4) += 1;
    at(f, 0xc) = (at(f, 0xc) & ~0x10) | 1;
    return c & 0xff;
}
RE_HOOK(0x54e860, crt_ungetc_54e860, "53 8b 5c 24 08 83 fb ff");

// _splitpath: Laufwerk, Verzeichnis (bis zum letzten / oder \), Name und Endung (ab dem letzten Punkt), je höchstens
// 255 Zeichen; Doppelbyte-Zeichen über die Tabelle 0x86b0c1 (Bit 4) übersprungen
// FUNCTION: STTA 0x54e9f3
void __cdecl crt_splitpath_54e9f3(const char* path, char* drive, char* dir, char* fname, char* ext) {
    const char* p = path;
    const char* dot = nullptr;
    if (crt_strlen_550920(path) >= 1 && path[1] == ':') {
        if (drive != nullptr) {
            crt_mbs_strncpy_553af8(drive, path, 2);
            drive[2] = 0;
        }
        p += 2;
    } else if (drive != nullptr) {
        *drive = 0;
    }
    const char* after_slash = nullptr;
    const char* end = p;
    bool have_dir = false;
    if (*p != 0) {
        const char* q = p;
        do {
            const uint8_t ch = static_cast<uint8_t>(*q);
            if (g_ctype_table[ch] & 4) {
                ++q;
            } else if (ch == '/' || ch == '\\') {
                after_slash = q + 1;
            } else if (ch == '.') {
                dot = q;
            }
            ++q;
        } while (*q != 0);
        end = q;
        if (after_slash != nullptr) {
            if (dir != nullptr) {
                unsigned n = static_cast<unsigned>(after_slash - p);
                if (n >= 0xff) n = 0xff;
                crt_mbs_strncpy_553af8(dir, p, n);
                dir[n] = 0;
            }
            p = after_slash;
            have_dir = true;
        }
    }
    if (!have_dir && dir != nullptr) *dir = 0;
    if (dot != nullptr && dot >= p) {
        if (fname != nullptr) {
            unsigned n = static_cast<unsigned>(dot - p);
            if (n >= 0xff) n = 0xff;
            crt_mbs_strncpy_553af8(fname, p, n);
            fname[n] = 0;
        }
        if (ext != nullptr) {
            unsigned n = static_cast<unsigned>(end - dot);
            if (n >= 0xff) n = 0xff;
            crt_mbs_strncpy_553af8(ext, dot, n);
            ext[n] = 0;
        }
    } else {
        if (fname != nullptr) {
            unsigned n = static_cast<unsigned>(end - p);
            if (n >= 0xff) n = 0xff;
            crt_mbs_strncpy_553af8(fname, p, n);
            fname[n] = 0;
        }
        if (ext != nullptr) *ext = 0;
    }
}
RE_HOOK(0x54e9f3, crt_splitpath_54e9f3, "55 8b ec 51 83 65 fc 00");

// Schreibpuffer eines Streams leeren (nur Schreibmodus mit Puffer); -1 bei Schreibfehler (Flag 0x20)
// FUNCTION: STTA 0x54ede6
int __cdecl fn_54ede6(void* f) {
    int r = 0;
    const int flags = at(f, 0xc);
    if ((flags & 3) == 2 && (flags & 0x108) != 0) {
        char* base = at<char*>(f, 8);
        const int n = static_cast<int>(at<char*>(f, 0) - base);
        if (n > 0) {
            if (crt_write_5515f1(static_cast<unsigned>(at(f, 0x10)), base, static_cast<unsigned>(n)) == n) {
                if (at(f, 0xc) & 0x80) at(f, 0xc) &= ~2;
            } else {
                at(f, 0xc) |= 0x20;
                r = -1;
            }
        }
    }
    at(f, 4) = 0;
    at<char*>(f, 0) = at<char*>(f, 8);
    return r;
}
RE_HOOK(0x54ede6, fn_54ede6, "53 56 8b 74 24 0c 33 db");

// Alle offenen Streams leeren: Modus 1 zählt erfolgreiche, Modus 0 nur Schreib-Streams und meldet -1 bei Fehler
// FUNCTION: STTA 0x54ee4b
int __cdecl crt_flsall_54ee4b(int mode) {
    int count = 0;
    int err = 0;
    for (int i = 0; i < g_stream_count; ++i) {
        void* s = g_stream_table[i];
        if (s == nullptr) continue;
        const int flags = at(s, 0xc);
        if ((flags & 0x83) == 0) continue;
        if (mode == 1) {
            if (crt_fflush(s) != -1) ++count;
        } else if (mode == 0 && (flags & 2)) {
            if (crt_fflush(s) == -1) err = -1;
        }
    }
    return mode == 1 ? count : err;
}
RE_HOOK(0x54ee4b, crt_flsall_54ee4b, "53 56 57 33 f6 33 db");

// Aktuelles Verzeichnis (Laufwerk 1 = A:, 0 = aktuelles); ohne Puffer per malloc mit max(Länge, size)
// FUNCTION: STTA 0x54eecb
char* __cdecl crt_getdcwd_54eecb(int drive, char* buf, int size) {
    char path[0x108];
    DWORD len;
    if (drive != 0) {
        if (crt_drive_valid_54ef9c(drive) == 0) {
            g_dos_error_5ca9b0 = 0xf;
            g_dos_error_5ca9ac = 0xd;
            return nullptr;
        }
        char spec[4] = {static_cast<char>(drive + 0x40), ':', '.', 0};
        char* filepart;
        len = GetFullPathNameA(spec, 0x104, path, &filepart);
    } else {
        len = GetCurrentDirectoryA(0x104, path);
    }
    if (len == 0) return nullptr;
    const unsigned need = len + 1;
    if (need > 0x104) return nullptr;
    char* dst = buf;
    if (dst == nullptr) {
        const int sz = static_cast<int>(need) > size ? static_cast<int>(need) : size;
        dst = static_cast<char*>(crt_malloc(static_cast<size_t>(sz)));
        if (dst == nullptr) {
            g_dos_error_5ca9ac = 0xc;
            return nullptr;
        }
    } else if (static_cast<int>(need) > size) {
        g_dos_error_5ca9ac = 0x22;
        return nullptr;
    }
    return crt_strcpy_555b80(dst, path);
}
RE_HOOK(0x54eecb, crt_getdcwd_54eecb, "55 8b ec 81 ec 08 01 00 00");

// FUNCTION: STTA 0x54eeb8
char* __cdecl crt_getcwd_54eeb8(char* buf, int size) {
    return crt_getdcwd_54eecb(0, buf, size);
}
RE_HOOK(0x54eeb8, crt_getcwd_54eeb8, "ff 74 24 08 ff 74 24 08");

// chdir: Verzeichnis wechseln und (außer bei UNC-Pfaden) die Umgebungsvariable "=X:" nachziehen; -1 bei Fehler
// FUNCTION: STTA 0x54efd3
int __cdecl crt_chdir_54efd3(const char* path) {
    char cwd[0x108];
    if (SetCurrentDirectoryA(path) && GetCurrentDirectoryA(0x105, cwd)) {
        const char c = cwd[0];
        if ((c == '\\' || c == '/') && c == cwd[1]) return 0;
        char name[4];
        name[0] = '=';
        name[1] = static_cast<char>(crt_mbctoupper_555c70(static_cast<uint8_t>(c)));
        name[3] = 0;
        name[2] = ':';
        if (SetEnvironmentVariableA(name, cwd)) return 0;
    }
    crt_map_oserr_551da4(GetLastError());
    return -1;
}
RE_HOOK(0x54efd3, crt_chdir_54efd3, "55 8b ec 81 ec 08 01 00 00");

// _fullpath: voller Pfad per GetFullPathNameA, ohne Puffer 0x104 Byte per malloc; leerer Pfad = aktuelles Verzeichnis
// FUNCTION: STTA 0x54f059
char* __cdecl fn_54f059(char* buf, const char* path, unsigned maxlen) {
    if (path == nullptr || *path == 0) return crt_getcwd_54eeb8(buf, static_cast<int>(maxlen));
    char* dst = buf;
    if (dst == nullptr) {
        dst = static_cast<char*>(crt_malloc(0x104));
        if (dst == nullptr) {
            g_dos_error_5ca9ac = 0xc;
            return nullptr;
        }
        maxlen = 0x104;
    }
    char* filepart;
    const DWORD r = GetFullPathNameA(path, maxlen, dst, &filepart);
    if (r >= maxlen) {
        if (buf == nullptr) fn_54ed2b(dst);
        g_dos_error_5ca9ac = 0x22;
        return nullptr;
    }
    if (r == 0) {
        if (buf == nullptr) fn_54ed2b(dst);
        crt_map_oserr_551da4(GetLastError());
        return nullptr;
    }
    return dst;
}
RE_HOOK(0x54f059, fn_54f059, "55 8b ec 53 8b 5d 0c");

// _close: Handle schließen (Standardausgabe und -fehler teilen sich ggf. eins), Eintrag freigeben; -1 bei Fehler
// FUNCTION: STTA 0x54f284
int __cdecl fn_54f284(unsigned fd) {
    if (fd >= g_osfile_count || !(osfile_entry(fd)[4] & 1)) {
        g_dos_error_5ca9b0 = 0;
        g_dos_error_5ca9ac = 9;
        return -1;
    }
    DWORD err = 0;
    if (crt_get_osfhandle_555e71(fd) != -1) {
        bool shared = false;
        if (fd == 1 || fd == 2) {
            const int h2 = crt_get_osfhandle_555e71(2);
            const int h1 = crt_get_osfhandle_555e71(1);
            shared = h1 == h2;
        }
        if (!shared) {
            const int h = crt_get_osfhandle_555e71(fd);
            if (!CloseHandle(reinterpret_cast<HANDLE>(h))) err = GetLastError();
        }
    }
    crt_free_osfhnd_555df7(fd);
    osfile_entry(fd)[4] = 0;
    if (err != 0) {
        crt_map_oserr_551da4(err);
        return -1;
    }
    return 0;
}
RE_HOOK(0x54f284, fn_54f284, "53 55 56 57 8b 7c 24 14");

// Modus-Zeichenkette auswerten (r, w, a, dann + b t c n S R T D) und Datei öffnen; ein ungültiges Zeichen beendet
// die Auswertung. Stream-Felder setzen, 0 bei Fehler.
// FUNCTION: STTA 0x54f362
void* __cdecl crt_openfile_54f362(const char* name, const char* mode, int shflag, void* stream) {
    int streamflag = g_commode_5cabb4;
    unsigned oflag;
    switch (*mode) {
        case 'a':
            oflag = 0x109;
            streamflag |= 2;
            break;
        case 'r':
            oflag = 0;
            streamflag |= 1;
            break;
        case 'w':
            oflag = 0x301;
            streamflag |= 2;
            break;
        default:
            return nullptr;
    }
    bool valid = true;
    bool commit_set = false;
    bool access_set = false;
    for (;;) {
        const char ch = *++mode;
        if (ch == 0 || !valid) break;
        switch (ch) {
            case 'S':
                if (access_set) {
                    valid = false;
                } else {
                    access_set = true;
                    oflag |= 0x20;
                }
                break;
            case 'R':
                if (access_set) {
                    valid = false;
                } else {
                    access_set = true;
                    oflag |= 0x10;
                }
                break;
            case 'D':
                if (oflag & 0x40)
                    valid = false;
                else
                    oflag |= 0x40;
                break;
            case '+':
                if (oflag & 2) {
                    valid = false;
                } else {
                    oflag = (oflag & ~1u) | 2;
                    streamflag = (streamflag & ~3) | 0x80;
                }
                break;
            case 'T':
                if (oflag & 0x1000)
                    valid = false;
                else
                    oflag |= 0x1000;
                break;
            case 'b':
                if (oflag & 0xc000)
                    valid = false;
                else
                    oflag |= 0x8000;
                break;
            case 'c':
                if (commit_set) {
                    valid = false;
                } else {
                    commit_set = true;
                    streamflag |= 0x4000;
                }
                break;
            case 'n':
                if (commit_set) {
                    valid = false;
                } else {
                    commit_set = true;
                    streamflag &= ~0x4000;
                }
                break;
            case 't':
                if (oflag & 0xc000)
                    valid = false;
                else
                    oflag |= 0x4000;
                break;
            default:
                valid = false;
                break;
        }
    }
    const int fd = crt_sopen_555eae(name, static_cast<int>(oflag), shflag, 0x1a4);
    if (fd < 0) return nullptr;
    ++g_buffers_allocated_5cabb0;
    at(stream, 0xc) = streamflag;
    at(stream, 4) = 0;
    at(stream, 0) = 0;
    at(stream, 8) = 0;
    at(stream, 0x1c) = 0;
    at(stream, 0x10) = fd;
    return stream;
}
RE_HOOK(0x54f362, crt_openfile_54f362, "55 8b ec 51 51 53 56");

// _flsbuf: Zeichen in einen vollen Schreibpuffer, Puffer ggf. anlegen, Inhalt schreiben; -1 und Flag 0x20 bei Fehler
// FUNCTION: STTA 0x54f54a
int __cdecl crt_flsbuf_54f54a(int ch, void* f) {
    int flags = at(f, 0xc);
    const int fd = at(f, 0x10);
    if (!(flags & 0x82) || (flags & 0x40)) {
        at(f, 0xc) = flags | 0x20;
        return -1;
    }
    if (flags & 1) {
        at(f, 4) = 0;
        if (!(flags & 0x10)) {
            at(f, 0xc) = flags | 0x20;
            return -1;
        }
        at<char*>(f, 0) = at<char*>(f, 8);
        at(f, 0xc) = flags & ~1;
    }
    flags = at(f, 0xc);
    at(f, 4) = 0;
    int written = 0;
    flags = (flags & ~0x10) | 2;
    at(f, 0xc) = flags;
    if ((flags & 0x10c) == 0) {
        if ((f != g_stream_5affd0 && f != g_stream_5afff0) || crt_fn_556167(static_cast<unsigned>(fd)) == 0) {
            crt_stream_alloc_buffer_5536d4(f);
        }
    }
    int n;
    if (at<uint16_t>(f, 0xc) & 0x108) {
        char* base = at<char*>(f, 8);
        n = static_cast<int>(at<char*>(f, 0) - base);
        at<char*>(f, 0) = base + 1;
        at(f, 4) = at(f, 0x18) - 1;
        if (n > 0) {
            written = crt_write_5515f1(static_cast<unsigned>(fd), base, static_cast<unsigned>(n));
        } else {
            const uint8_t* info = fd == -1 ? g_badioinfo_5ada58 : osfile_entry(static_cast<unsigned>(fd));
            if (info[4] & 0x20) fn_5513ac(static_cast<unsigned>(fd), 0, 2);
        }
        *at<char*>(f, 8) = static_cast<char>(ch);
    } else {
        n = 1;
        const char c = static_cast<char>(ch);
        written = crt_write_5515f1(static_cast<unsigned>(fd), &c, 1);
    }
    if (written != n) {
        at(f, 0xc) |= 0x20;
        return -1;
    }
    return ch & 0xff;
}
RE_HOOK(0x54f54a, crt_flsbuf_54f54a, "55 8b ec 53 56 8b 75 0c");

// printf-Hilfe: ein Zeichen in den Stream, Zähler erhöhen oder bei Fehler auf -1 setzen; EAX = Zeiger auf den Zähler
// FUNCTION: STTA 0x54fda0
int* __cdecl crt_write_char_54fda0(int ch, void* f, int* pnum) {
    int r;
    if (--at(f, 4) >= 0) {
        const uint8_t c = static_cast<uint8_t>(ch);
        *at<uint8_t*>(f, 0) = c;
        ++at<uint8_t*>(f, 0);
        r = c;
    } else {
        r = crt_flsbuf_54f54a(ch, f);
    }
    if (r == -1) {
        *pnum = -1;
    } else {
        ++*pnum;
    }
    return pnum;
}
RE_HOOK(0x54fda0, crt_write_char_54fda0, "55 8b ec 8b 4d 0c ff 49 04");

// printf-Hilfe: Zeichen n-mal schreiben, Abbruch bei Fehler. EAX wie im Original: n (wenn <= 0), sonst der Zeiger
// aus dem letzten Aufruf bei Fehler bzw. 0 am Ende.
// FUNCTION: STTA 0x54fdd5
int __cdecl crt_write_multi_char_54fdd5(int ch, int n, void* f, int* pnum) {
    int old = n--;
    while (old > 0) {
        int* r = crt_write_char_54fda0(ch, f, pnum);
        if (*pnum == -1) return reinterpret_cast<int>(r);
        old = n--;
    }
    return old;
}
RE_HOOK(0x54fdd5, crt_write_multi_char_54fdd5, "56 57 8b 7c 24 10");

// printf-Hilfe: n Zeichen einer Zeichenkette schreiben (Zeichen vorzeichenbehaftet erweitert), EAX wie oben
// FUNCTION: STTA 0x54fe06
int __cdecl crt_write_string_54fe06(const char* s, int n, void* f, int* pnum) {
    int old = n--;
    while (old > 0) {
        const int ch = static_cast<signed char>(*s++);
        int* r = crt_write_char_54fda0(ch, f, pnum);
        if (*pnum == -1) return reinterpret_cast<int>(r);
        old = n--;
    }
    return old;
}
RE_HOOK(0x54fe06, crt_write_string_54fe06, "53 8b 5c 24 0c 8b c3");

// ---- Welle 18: Formatierungskern hinter sprintf, fprintf, _snprintf und _vsnprintf (0x54f65f) ----

namespace {
auto* const crt_wctomb_55618d = re::orig<int __cdecl(char*, uint16_t)>(0x55618d);

// Gemeinsame Tabelle: unteres Halbbyte = Zeichenklasse (Index Zeichen - 0x20, nur 0x20 bis 0x78),
// oberes Halbbyte (vorzeichenbehaftet) = Folgezustand (Index Klasse * 8 + Zustand). Zur Laufzeit aus der Exe gelesen.
int8_t* const g_printf_table_55ca3c = &re::global<int8_t>(0x55ca3c);
const char*& g_null_str_5ada10 = re::global<const char*>(0x5ada10);           // zeigt auf "(null)"
const uint16_t*& g_null_wstr_5ada14 = re::global<const uint16_t*>(0x5ada14);  // zeigt auf L"(null)"

// Gleitkomma-Zeiger, beim Start von 0x54d7bc gesetzt, darum bei jedem Aufruf frisch gelesen
using FpFormatFn = void(__cdecl*)(void* value, char* buf, int conv, int prec, int caps);
using FpFixupFn = void(__cdecl*)(char* buf);
FpFormatFn& g_fp_format_5ada40 = re::global<FpFormatFn>(0x5ada40);
FpFixupFn& g_fp_crop_zeros_5ada44 = re::global<FpFixupFn>(0x5ada44);   // bei 'g' ohne '#'
FpFixupFn& g_fp_force_point_5ada4c = re::global<FpFixupFn>(0x5ada4c);  // bei '#' und Genauigkeit 0
}  // namespace

// Zustandsautomat über die Tabelle 0x55ca3c, Sprungtabelle 0x54fd80 mit 8 Zuständen: 0 Literal, 1 '%', 2 Flags,
// 3 Breite, 4 '.', 5 Genauigkeit, 6 Größe (I64 h l w), 7 Umwandlung. Rückgabe: Zeichenzähler (-1 nach Schreibfehler).
// Text, Länge (zugleich Basis), Hex-Versatz und Puffer bleiben wie im Original zwischen den Umwandlungen stehen
// (ein '%B' gibt z.B. den vorigen Text erneut aus).
// FUNCTION: STTA 0x54f65f
int __cdecl crt_output_54f65f(void* stream, const char* fmt, va_list ap) {
    uint8_t* args = reinterpret_cast<uint8_t*>(ap);
    const uint8_t* p = reinterpret_cast<const uint8_t*>(fmt);
    char buf[0x200];  // [ebp-0x248], Ziffern rückwärts ab buf + 0x1ff ([ebp-0x49])
    char* const buf_end = buf + 0x1ff;
    uint32_t dbl[2] = {0, 0};  // [ebp-0x48], roh kopiert (kein FLD, SNaN bleibt erhalten)
    char mb[8] = {};           // [ebp-0x38]
    char prefix[2] = {0, 0};   // [ebp-0x16]
    int count = 0;             // [ebp-0x14]
    int state = 0;             // [ebp-0x30]
    uint32_t flags = 0;        // [ebp-0x4]
    int prec = 0;              // [ebp-0x10]
    int width = 0;             // [ebp-0x20]
    int prefixlen = 0;         // [ebp-0x1c]
    int caps = 0;              // [ebp-0x34]
    int suppress = 0;          // [ebp-0x28]
    int wide = 0;              // [ebp-0x24]
    int hexoff = 0;            // [ebp-0x2c]
    int len = 0;               // [ebp-0xc], während der Ganzzahlumwandlung die Basis
    char* text = buf;          // [ebp-0x8]
    uint8_t ch = 0;
    int cls = 0;
    int r = 0;
    int n = 0;
    int old = 0;
    uint32_t w = 0;
    uint64_t v = 0;
    int pad = 0;
    void* ptr = nullptr;
    const char* s = nullptr;
    const uint16_t* ws = nullptr;

    ch = *p++;
    while (ch != 0) {
        if (count < 0) break;
        if (static_cast<int8_t>(ch) >= 0x20 && static_cast<int8_t>(ch) <= 0x78) {
            cls = g_printf_table_55ca3c[static_cast<int8_t>(ch) - 0x20] & 0xf;
        } else {
            cls = 0;
        }
        state = g_printf_table_55ca3c[cls * 8 + state] >> 4;
        switch (state) {
            case 0:
            literal:
                wide = 0;
                if (g_lead_table_5ad7e0[ch * 2 + 1] & 0x80) {
                    crt_write_char_54fda0(static_cast<int8_t>(ch), stream, &count);
                    ch = *p++;  // Folgebyte ohne Prüfung auf 0, wie im Original
                }
                crt_write_char_54fda0(static_cast<int8_t>(ch), stream, &count);
                break;
            case 1:
                prec = -1;
                caps = 0;
                suppress = 0;
                width = 0;
                prefixlen = 0;
                flags = 0;
                wide = 0;
                break;
            case 2:
                if (ch == ' ') {
                    flags |= 2;
                } else if (ch == '#') {
                    flags |= 0x80;
                } else if (ch == '+') {
                    flags |= 1;
                } else if (ch == '-') {
                    flags |= 4;
                } else if (ch == '0') {
                    flags |= 8;
                }
                break;
            case 3:
                if (ch == '*') {
                    width = crt_va_arg4_54fe3e(&args);
                    if (width < 0) {
                        flags |= 4;
                        width = static_cast<int>(0u - static_cast<uint32_t>(width));
                    }
                } else {
                    width = static_cast<int>(static_cast<uint32_t>(width) * 10u +
                                             static_cast<uint32_t>(static_cast<int8_t>(ch)) - 0x30u);
                }
                break;
            case 4:
                prec = 0;
                break;
            case 5:
                if (ch == '*') {
                    prec = crt_va_arg4_54fe3e(&args);
                    if (prec < 0) prec = -1;
                } else {
                    prec = static_cast<int>(static_cast<uint32_t>(prec) * 10u +
                                            static_cast<uint32_t>(static_cast<int8_t>(ch)) - 0x30u);
                }
                break;
            case 6:
                if (ch == 'I') {
                    if (p[0] == '6' && p[1] == '4') {
                        p += 2;
                        flags |= 0x8000;
                    } else {
                        state = 0;
                        goto literal;
                    }
                } else if (ch == 'h') {
                    flags |= 0x20;
                } else if (ch == 'l') {
                    flags |= 0x10;
                } else if (ch == 'w') {
                    flags |= 0x800;
                }
                break;
            case 7:
                if (ch == 'S') {
                    if ((flags & 0x830) == 0) flags |= 0x800;
                    goto conv_s;
                }
                if (ch == 's') goto conv_s;
                if (ch == 'C') {
                    if ((flags & 0x830) == 0) flags |= 0x800;
                    goto conv_c;
                }
                if (ch == 'c') goto conv_c;
                if (ch == 'E' || ch == 'G') {
                    caps = 1;
                    ch = static_cast<uint8_t>(ch + 0x20);
                    goto conv_fp;
                }
                if (ch == 'e' || ch == 'f' || ch == 'g') goto conv_fp;
                if (ch == 'Z') goto conv_z;
                if (ch == 'n') goto conv_n;
                if (ch == 'X') goto conv_upper_hex;
                if (ch == 'x') {
                    hexoff = 0x27;
                    goto conv_hex;
                }
                if (ch == 'p') {
                    prec = 8;
                    goto conv_upper_hex;
                }
                if (ch == 'o') {
                    len = 8;
                    if (flags & 0x80) flags |= 0x200;
                    goto conv_int;
                }
                if (ch == 'd' || ch == 'i') {
                    flags |= 0x40;
                    len = 10;
                    goto conv_int;
                }
                if (ch == 'u') {
                    len = 10;
                    goto conv_int;
                }
                goto output;  // übrige Zeichen der Klasse 8 ('B'): Ausgabe mit dem stehengebliebenen Text

            conv_s:
                n = prec == -1 ? 0x7fffffff : prec;
                text = reinterpret_cast<char*>(static_cast<intptr_t>(crt_va_arg4_54fe3e(&args)));
                if (flags & 0x810) {
                    if (text == nullptr) text = reinterpret_cast<char*>(const_cast<uint16_t*>(g_null_wstr_5ada14));
                    wide = 1;
                    ws = reinterpret_cast<const uint16_t*>(text);
                    for (;;) {
                        old = n--;
                        if (old == 0 || *ws == 0) break;
                        ++ws;
                    }
                    len = static_cast<int>(reinterpret_cast<const char*>(ws) - text) >> 1;
                } else {
                    if (text == nullptr) text = const_cast<char*>(g_null_str_5ada10);
                    s = text;
                    for (;;) {
                        old = n--;
                        if (old == 0 || *s == 0) break;
                        ++s;
                    }
                    len = static_cast<int>(s - text);
                }
                goto output;

            conv_c:
                if (flags & 0x810) {
                    len = crt_wctomb_55618d(buf, static_cast<uint16_t>(crt_va_arg_word_54fe5b(&args)));
                    if (len < 0) suppress = 1;
                } else {
                    buf[0] = static_cast<char>(crt_va_arg4_54fe3e(&args));
                    len = 1;
                }
                text = buf;
                goto output;

            conv_fp:
                flags |= 0x40;
                text = buf;
                if (prec < 0) {
                    prec = 6;
                } else if (prec == 0 && ch == 'g') {
                    prec = 1;
                }
                args += 8;
                dbl[0] = *reinterpret_cast<const uint32_t*>(args - 8);
                dbl[1] = *reinterpret_cast<const uint32_t*>(args - 4);
                g_fp_format_5ada40(dbl, buf, static_cast<int8_t>(ch), prec, caps);
                w = flags & 0x80;
                if (w != 0 && prec == 0) g_fp_force_point_5ada4c(buf);
                if (ch == 'g' && w == 0) g_fp_crop_zeros_5ada44(buf);
                if (buf[0] == '-') {
                    flags |= 0x100;
                    text = buf + 1;
                }
                len = static_cast<int>(crt_strlen_550920(text));
                goto output;

            conv_z:  // Zeiger auf Zählstruktur: int16 Länge bei +0, Puffer bei +4
                s = reinterpret_cast<const char*>(static_cast<intptr_t>(crt_va_arg4_54fe3e(&args)));
                if (s != nullptr && *reinterpret_cast<char* const*>(s + 4) != nullptr) {
                    text = *reinterpret_cast<char* const*>(s + 4);
                    if (flags & 0x800) {
                        // MOVSX, dann SHR (logisch)
                        len = static_cast<int>(
                            static_cast<uint32_t>(static_cast<int32_t>(*reinterpret_cast<const int16_t*>(s))) >> 1);
                        wide = 1;
                    } else {
                        wide = 0;
                        len = *reinterpret_cast<const int16_t*>(s);
                    }
                    goto output;
                }
                text = const_cast<char*>(g_null_str_5ada10);
                len = static_cast<int>(crt_strlen_550920(text));
                goto output;

            conv_n:
                ptr = reinterpret_cast<void*>(static_cast<intptr_t>(crt_va_arg4_54fe3e(&args)));
                if (flags & 0x20) {
                    *static_cast<int16_t*>(ptr) = static_cast<int16_t>(count);
                } else {
                    *static_cast<int*>(ptr) = count;
                }
                suppress = 1;
                break;

            conv_upper_hex:
                hexoff = 7;
            conv_hex:
                len = 16;
                if (flags & 0x80) {
                    prefix[0] = '0';
                    prefix[1] = static_cast<char>(hexoff + 0x51);
                    prefixlen = 2;
                }
            conv_int:
                if (flags & 0x8000) {
                    v = static_cast<uint64_t>(crt_va_arg8_54fe4b(&args));
                } else if (flags & 0x20) {
                    if (flags & 0x40) {
                        v = static_cast<uint64_t>(
                            static_cast<int64_t>(static_cast<int16_t>(crt_va_arg4_54fe3e(&args))));
                    } else {
                        v = static_cast<uint16_t>(crt_va_arg4_54fe3e(&args));
                    }
                } else if (flags & 0x40) {
                    v = static_cast<uint64_t>(static_cast<int64_t>(crt_va_arg4_54fe3e(&args)));
                } else {
                    v = static_cast<uint32_t>(crt_va_arg4_54fe3e(&args));
                }
                // negativ nur bei gesetztem Vorzeichenbit im oberen Doppelwort (TEST/JNC springt immer)
                if ((flags & 0x40) && static_cast<int32_t>(v >> 32) < 0) {
                    v = 0 - v;
                    flags |= 0x100;
                }
                if ((flags & 0x8000) == 0) v &= 0xffffffffu;
                if (prec < 0) {
                    prec = 1;
                } else {
                    flags &= ~8u;
                }
                if (v == 0) prefixlen = 0;
                text = buf_end;
                for (;;) {
                    old = prec--;
                    if (old <= 0 && v == 0) break;
                    r = static_cast<int>(static_cast<uint32_t>(v % static_cast<uint64_t>(static_cast<int64_t>(len)))) +
                        0x30;
                    v = v / static_cast<uint64_t>(static_cast<int64_t>(len));
                    if (r > 0x39) r += hexoff;
                    *text-- = static_cast<char>(r);
                }
                len = static_cast<int>(buf_end - text);
                ++text;
                if ((flags & 0x200) && (len == 0 || *text != '0')) {
                    --text;
                    ++len;
                    *text = '0';
                }

            output:
                if (suppress != 0) break;
                if (flags & 0x40) {
                    if (flags & 0x100) {
                        prefix[0] = '-';
                        prefixlen = 1;
                    } else if (flags & 1) {
                        prefix[0] = '+';
                        prefixlen = 1;
                    } else if (flags & 2) {
                        prefix[0] = ' ';
                        prefixlen = 1;
                    }
                }
                pad = static_cast<int>(static_cast<uint32_t>(width) - static_cast<uint32_t>(prefixlen) -
                                       static_cast<uint32_t>(len));
                if ((flags & 0xc) == 0) crt_write_multi_char_54fdd5(' ', pad, stream, &count);
                crt_write_string_54fe06(prefix, prefixlen, stream, &count);
                if ((flags & 8) && (flags & 4) == 0) crt_write_multi_char_54fdd5('0', pad, stream, &count);
                if (wide != 0 && len > 0) {
                    ws = reinterpret_cast<const uint16_t*>(text);
                    n = len - 1;
                    do {
                        r = crt_wctomb_55618d(mb, *ws++);
                        if (r <= 0) break;
                        crt_write_string_54fe06(mb, r, stream, &count);
                        old = n--;
                    } while (old != 0);
                } else {
                    crt_write_string_54fe06(text, len, stream, &count);
                }
                if (flags & 4) crt_write_multi_char_54fdd5(' ', pad, stream, &count);
                break;
            default:
                break;
        }
        ch = *p++;
    }
    return count;
}
RE_HOOK(0x54f65f, crt_output_54f65f, "55 8b ec 81 ec 48 02 00 00 53 56 57");

// ---- Welle 19: Einlesekern hinter fscanf und sscanf (0x54fe69) ----

namespace {
auto* const crt_getc_5508c5 = re::orig<int __cdecl(void*)>(0x5508c5);
auto* const crt_ungetc_if_5508df = re::orig<int __cdecl(int, void*)>(0x5508df);
auto* const crt_skip_space_5508f6 = re::orig<int __cdecl(int*, void*)>(0x5508f6);
auto* const crt_isspace_556408 = re::orig<int __cdecl(int)>(0x556408);
auto* const crt_hexdigit_55088e = re::orig<int __cdecl(int)>(0x55088e);
auto* const crt_mbtowc_5562e5 = re::orig<int __cdecl(uint16_t*, const uint8_t*, uint32_t)>(0x5562e5);
auto* const crt_memset_5563b0 = re::orig<void* __cdecl(void*, int, size_t)>(0x5563b0);

char& g_decimal_point_5ad9f0 = re::global<char>(0x5ad9f0);
// Feste Zeichenmengen im Format von %[...] (zur Laufzeit gelesen): " \t-\r]" für %s, "]" (leer) für %c,
// beide umgekehrt ausgewertet
uint8_t* const g_scanset_space_5ada18 = &re::global<uint8_t>(0x5ada18);
uint8_t* const g_scanset_empty_5ada20 = &re::global<uint8_t>(0x5ada20);
// Gleitkomma-Zuweisung (Größe - 1, Ziel, Text), beim Start von 0x54d7bc gesetzt, darum bei jedem Aufruf frisch gelesen
using FpAssignFn = void(__cdecl*)(int size, void* dest, char* text);
FpAssignFn& g_fp_assign_5ada48 = re::global<FpAssignFn>(0x5ada48);
}  // namespace

// Leerraum im Format überspringt Leerraum der Eingabe, Literale müssen passen (Doppelbyte-Zeichen paarweise),
// '%' mit Modifikatoren * Breite N F I64 L h l w, Umwandlungen c s [ e f g d i o u x p n (Groß-/Kleinschreibung
// gleich, 'S'/'C' breit). Rückgabe: Anzahl Zuweisungen, -1 bei Eingabeende ohne Zuweisung und ohne Treffer.
// Wie im Original bleiben Ziel, 64-Bit-Wert und letztes Zeichen über die Umwandlungen hinweg stehen (%I64n speichert
// den 64-Bit-Wert, nicht den Zähler). Breite: Vorzeichen und Ziffern zählen bei Ganzzahlen mit Vorab-Dekrement, sonst
// mit Nach-Dekrement, genau wie in der Disassembly.
// FUNCTION: STTA 0x54fe69
int __cdecl crt_input_54fe69(void* stream, const char* fmt, va_list ap) {
    uint8_t* args = reinterpret_cast<uint8_t*>(ap);            // [ebp+0x10]
    uint8_t* saved_args = args;                                // [ebp-0x44]
    const uint8_t* p = reinterpret_cast<const uint8_t*>(fmt);  // ESI bzw. [ebp+0xc]
    const uint8_t* set = nullptr;                              // EDI beim Zerlegen der Zeichenmenge
    char fbuf[0x160] = {};                                     // [ebp-0x1c4], Text der Gleitkommazahl
    uint8_t bitmap[0x20] = {};                                 // [ebp-0x64]
    uint8_t mb[4] = {};    // [ebp-0x38], mb[3] = [ebp-0x35] (bleibt 0, Startwert der Zeichenmenge)
    uint16_t wc = 0;       // [ebp-0x3e]
    int nread = 0;         // [ebp-0x4], gelesene Zeichen
    int assigned = 0;      // [ebp-0x34]
    uint8_t matched = 0;   // [ebp-0x15]
    int cur = 0;           // [ebp-0x14], im Original vor dem ersten Lesen nicht gesetzt
    void* dest = nullptr;  // [ebp-0x2c], im Original anfangs nicht gesetzt
    uint64_t v64 = 0;      // [ebp-0x28], nur bei I64 auf 0 gesetzt
    uint8_t reverse = 0;   // [ebp-0x18], 0 oder 0xff
    uint8_t negative = 0;  // [ebp-0x17]
    uint8_t suppress = 0;  // [ebp-0xe]
    uint8_t done = 0;      // [ebp-0xf]
    uint8_t wide = 0;      // [ebp-0x16]
    int8_t wchar_mod = 0;  // [ebp-0x5]
    int8_t size = 1;       // [ebp-0xd]
    int digits = 0;        // [ebp-0x1c]
    int width_given = 0;   // [ebp-0x20]
    int width = 0;         // [ebp-0xc]
    int i64 = 0;           // [ebp-0x30]
    uint32_t ival = 0;     // EDI
    int conv = 0;          // ESI bzw. [ebp-0x3c]
    int c = 0;             // EBX
    int c2 = 0;
    int f = 0;
    uint8_t prev = 0;  // DL beim Zerlegen der Zeichenmenge
    uint8_t lo = 0;
    uint8_t hi = 0;
    unsigned k = 0;
    char* q = nullptr;       // ESI beim Gleitkommatext
    uint8_t* out = nullptr;  // ESI beim Schreiben der Zeichenkette
    uintptr_t start = 0;     // [ebp-0x30] beim Schreiben der Zeichenkette
    bool fetch = false;

    if (*p == 0) goto finish;
    for (;;) {
        if (ctype_test(*p, 8) != 0) {
            --nread;
            crt_ungetc_if_5508df(crt_skip_space_5508f6(&nread, stream), stream);
            while (crt_isspace_556408(*++p) != 0) {
            }
        }
        if (*p != '%') {
            // Literal: muss genau passen, bei Führungsbyte auch das Folgebyte
            ++nread;
            c = crt_getc_5508c5(stream);
            f = *p++;
            cur = c;
            if (f != c) {
                --nread;
                crt_ungetc_if_5508df(c, stream);
                goto finish;
            }
            if (g_lead_table_5ad7e0[(c & 0xff) * 2 + 1] & 0x80) {
                ++nread;
                c2 = crt_getc_5508c5(stream);
                f = *p++;
                if (f != c2) {
                    --nread;
                    crt_ungetc_if_5508df(c2, stream);
                    --nread;
                    crt_ungetc_if_5508df(c, stream);
                    goto finish;
                }
                --nread;  // wie im Original: das Folgebyte zählt nicht
            }
            goto next;
        }

        // '%': Modifikatoren
        reverse = 0;
        negative = 0;
        suppress = 0;
        done = 0;
        wide = 0;
        ival = 0;
        wchar_mod = 0;
        digits = 0;
        width_given = 0;
        width = 0;
        size = 1;
        i64 = 0;
        for (;;) {
            c = *++p;
            if (ctype_test(c, 4) != 0) {
                ++width_given;
                width = static_cast<int>(static_cast<uint32_t>(width) * 10u + static_cast<uint32_t>(c) - 0x30u);
            } else if (c == 'N' || c == 'F') {
            } else if (c == '*') {
                ++suppress;
            } else if (c == 'I') {
                if (p[1] == '6' && p[2] == '4') {
                    ++i64;
                    v64 = 0;
                    p += 2;
                } else {
                    ++done;
                }
            } else if (c == 'L') {
                ++size;
            } else if (c == 'h') {
                --size;
                --wchar_mod;
            } else if (c == 'l') {
                ++size;
                ++wchar_mod;
            } else if (c == 'w') {
                ++wchar_mod;
            } else {
                ++done;
            }
            if (done != 0) break;
        }
        if (suppress == 0) {
            saved_args = args;
            args += 4;
            dest = *reinterpret_cast<void**>(args - 4);
        }
        done = 0;
        if (wchar_mod == 0) wchar_mod = (*p == 'S' || *p == 'C') ? 1 : -1;
        conv = *p | 0x20;
        if (conv != 'n') {
            if (conv == 'c' || conv == '{') {
                ++nread;
                cur = crt_getc_5508c5(stream);
            } else {
                cur = crt_skip_space_5508f6(&nread, stream);
            }
        }
        if (width_given != 0 && width == 0) goto unget_finish;

        if (conv == 'o' || conv == 'd' || conv == 'u') goto conv_int;
        if (conv == 'p') {
            size = 1;
            goto conv_int;
        }
        if (conv == 'x') goto conv_x;
        if (conv == 'i') {
            conv = 'd';
            goto conv_x;
        }
        if (conv == 'c') {
            if (width_given == 0) {
                ++width;
                width_given = 1;
            }
            if (wchar_mod > 0) wide = 1;
            set = g_scanset_empty_5ada20;
            reverse = 0xff;
            goto parse_set;
        }
        if (conv == 's') {
            if (wchar_mod > 0) wide = 1;
            set = g_scanset_space_5ada18;
            reverse = 0xff;
            goto parse_set;
        }
        if (conv == '{') {
            if (wchar_mod > 0) wide = 1;
            set = ++p;
            if (*set == '^') {
                ++set;
                reverse = 0xff;
            }
            goto parse_set;
        }
        if (conv == 'e' || conv == 'f' || conv == 'g') goto conv_fp;
        if (conv == 'n') {
            ival = static_cast<uint32_t>(nread);
            if (suppress != 0) goto directive_done;
            goto store;
        }
        // sonst (auch "%%"): Formatzeichen muss dem gelesenen Zeichen entsprechen, Argument zurückgeben
        if (*p != cur) goto unget_finish;
        --matched;
        if (suppress == 0) args = saved_args;
        goto directive_done;

    parse_set:
        crt_memset_5563b0(bitmap, 0, 0x20);
        if (conv == '{' && *set == ']') {
            prev = ']';
            ++set;
            bitmap[0xb] = 0x20;  // ']' gehört zur Menge
        } else {
            prev = mb[3];
        }
        for (;;) {
            f = *set;
            if (f == ']') break;
            ++set;
            if (f == '-' && prev != 0 && *set != ']') {
                c2 = *set++;
                if (prev < static_cast<uint8_t>(c2)) {
                    lo = prev;
                    hi = static_cast<uint8_t>(c2);
                } else {
                    lo = static_cast<uint8_t>(c2);
                    hi = prev;
                }
                if (lo <= hi) {
                    for (k = lo; k <= hi; ++k) bitmap[k >> 3] |= static_cast<uint8_t>(1u << (k & 7));
                }
                prev = 0;
            } else {
                bitmap[f >> 3] |= static_cast<uint8_t>(1u << (f & 7));
                prev = static_cast<uint8_t>(f);
            }
        }
        if (*set == 0) goto finish;  // nie erfüllt, set steht auf ']'
        if (conv == '{') p = set;
        out = static_cast<uint8_t*>(dest);
        --nread;
        start = reinterpret_cast<uintptr_t>(out);
        crt_ungetc_if_5508df(cur, stream);
        for (;;) {
            if (width_given != 0 && width-- == 0) goto set_end;
            ++nread;
            c = crt_getc_5508c5(stream);
            cur = c;
            if (c == -1) break;
            if (((static_cast<int>(static_cast<int8_t>(bitmap[c >> 3])) ^
                  static_cast<int>(static_cast<int8_t>(reverse))) &
                 (1 << (c & 7))) == 0) {
                break;
            }
            if (suppress != 0) {
                ++start;
                continue;
            }
            if (wide != 0) {
                mb[0] = static_cast<uint8_t>(c);
                if (g_lead_table_5ad7e0[(c & 0xff) * 2 + 1] & 0x80) {
                    ++nread;
                    mb[1] = static_cast<uint8_t>(crt_getc_5508c5(stream));
                }
                crt_mbtowc_5562e5(&wc, mb, static_cast<uint32_t>(g_mb_cur_max_5ad9ec));
                *reinterpret_cast<uint16_t*>(out) = wc;
                out += 2;
            } else {
                *out++ = static_cast<uint8_t>(c);
            }
            dest = out;
        }
        --nread;
        crt_ungetc_if_5508df(c, stream);
    set_end:
        if (start == reinterpret_cast<uintptr_t>(out)) goto finish;
        if (suppress != 0) goto directive_done;
        ++assigned;
        if (conv == 'c') goto directive_done;
        if (wide != 0) {
            *static_cast<uint16_t*>(dest) = 0;
        } else {
            *static_cast<uint8_t*>(dest) = 0;
        }
        goto directive_done;

    conv_fp:
        // Text sammeln (Breite höchstens 0x15d), dann über den Zeiger 0x5ada48 umwandeln
        c = cur;
        q = fbuf;
        if (c == '-') {
            fbuf[0] = '-';
            q = fbuf + 1;
        }
        if (c == '-' || c == '+') {
            --width;
            ++nread;
            c = crt_getc_5508c5(stream);
            cur = c;
        }
        if (width_given == 0 || width > 0x15d) width = 0x15d;
        while (ctype_test(c, 4) != 0 && width-- != 0) {
            ++digits;
            *q++ = static_cast<char>(c);
            ++nread;
            c = crt_getc_5508c5(stream);
            cur = c;
        }
        if (static_cast<uint8_t>(g_decimal_point_5ad9f0) == static_cast<uint8_t>(c) && width-- != 0) {
            ++nread;
            c = crt_getc_5508c5(stream);
            *q++ = g_decimal_point_5ad9f0;
            cur = c;
            while (ctype_test(c, 4) != 0 && width-- != 0) {
                ++digits;
                *q++ = static_cast<char>(c);
                ++nread;
                c = crt_getc_5508c5(stream);
                cur = c;
            }
        }
        if (digits != 0 && (c == 'e' || c == 'E') && width-- != 0) {
            *q++ = 'e';
            ++nread;
            c = crt_getc_5508c5(stream);
            cur = c;
            fetch = false;
            if (c == '-') *q++ = static_cast<char>(c);  // auch ohne verbleibende Breite
            if (c == '-' || c == '+') {
                if (width-- == 0) {
                    width = 0;
                } else {
                    fetch = true;
                }
            }
            for (;;) {
                if (fetch) {
                    ++nread;
                    c = crt_getc_5508c5(stream);
                    cur = c;
                }
                fetch = true;
                if (ctype_test(c, 4) == 0 || width-- == 0) break;
                ++digits;
                *q++ = static_cast<char>(c);
            }
        }
        --nread;
        crt_ungetc_if_5508df(c, stream);
        if (digits == 0) goto finish;
        if (suppress != 0) goto directive_done;
        ++assigned;
        *q = 0;
        g_fp_assign_5ada48(static_cast<int>(size) - 1, dest, fbuf);
        goto directive_done;

    conv_x:
        // x und i: Vorzeichen, dann Präfix 0 (oktal bei i) bzw. 0x/0X (hex)
        c = cur;
        if (c == '-') negative = 1;
        if (c == '-' || c == '+') {
            if (--width == 0 && width_given != 0) {
                done = 1;
            } else {
                ++nread;
                c = crt_getc_5508c5(stream);
                cur = c;
            }
        }
        if (c != '0') goto number;
        ++nread;
        c = crt_getc_5508c5(stream);
        cur = c;
        if (static_cast<uint8_t>(c) == 'x' || static_cast<uint8_t>(c) == 'X') {
            ++nread;
            c = crt_getc_5508c5(stream);
            cur = c;
            conv = 'x';
            goto number;
        }
        digits = 1;
        if (conv != 'x') {
            conv = 'o';
            goto number;
        }
        --nread;
        crt_ungetc_if_5508df(c, stream);
        c = '0';
        cur = c;
        goto number;

    conv_int:
        c = cur;
        if (c == '-') negative = 1;
        if (c == '-' || c == '+') {
            if (--width == 0 && width_given != 0) {
                done = 1;
            } else {
                ++nread;
                c = crt_getc_5508c5(stream);
                cur = c;
            }
        }

    number:
        if (i64 != 0) {
            if (done == 0) {
                for (;;) {
                    if (conv == 'x') {  // 'p' zählt hier dezimal, wie im Original
                        if (ctype_test(c, 0x80) == 0) break;
                        v64 <<= 4;
                        c = crt_hexdigit_55088e(c);
                        cur = c;
                    } else {
                        if (ctype_test(c, 4) == 0) break;
                        if (conv == 'o') {
                            if (c >= '8') break;
                            v64 <<= 3;
                        } else {
                            v64 *= 10;
                        }
                    }
                    ++digits;
                    v64 += static_cast<uint64_t>(static_cast<int64_t>(c - 0x30));
                    if (width_given != 0 && --width == 0) goto int64_end;
                    ++nread;
                    c = crt_getc_5508c5(stream);
                    cur = c;
                }
                --nread;
                crt_ungetc_if_5508df(c, stream);
            }
        int64_end:
            if (negative != 0) v64 = 0 - v64;
        } else {
            if (done == 0) {
                for (;;) {
                    if (conv == 'x' || conv == 'p') {
                        if (ctype_test(c, 0x80) == 0) break;
                        ival <<= 4;
                        c = crt_hexdigit_55088e(c);
                        cur = c;
                    } else {
                        if (ctype_test(c, 4) == 0) break;
                        if (conv == 'o') {
                            if (c >= '8') break;
                            ival <<= 3;
                        } else {
                            ival *= 10;
                        }
                    }
                    ++digits;
                    ival = ival + static_cast<uint32_t>(c) - 0x30u;
                    if (width_given != 0 && --width == 0) goto int32_end;
                    ++nread;
                    c = crt_getc_5508c5(stream);
                    cur = c;
                }
                --nread;
                crt_ungetc_if_5508df(c, stream);
            }
        int32_end:
            if (negative != 0) ival = 0u - ival;
        }
        if (conv == 'F') digits = 0;  // nie erfüllt, conv ist klein geschrieben
        if (digits == 0) goto finish;
        if (suppress != 0) goto directive_done;
        ++assigned;

    store:
        if (i64 != 0) {
            static_cast<uint32_t*>(dest)[0] = static_cast<uint32_t>(v64);
            static_cast<uint32_t*>(dest)[1] = static_cast<uint32_t>(v64 >> 32);
        } else if (size != 0) {
            *static_cast<uint32_t*>(dest) = ival;
        } else {
            *static_cast<uint16_t*>(dest) = static_cast<uint16_t>(ival);
        }

    directive_done:
        ++matched;
        ++p;

    next:
        if (cur == -1 && (*p != '%' || p[1] != 'n')) goto finish_eof;
        if (*p == 0) goto finish;
    }

unget_finish:
    --nread;
    crt_ungetc_if_5508df(cur, stream);
finish:
    if (cur != -1) return assigned;
finish_eof:
    if (assigned == 0 && matched == 0) return -1;
    return assigned;
}
RE_HOOK(0x54fe69, crt_input_54fe69, "55 8b ec 81 ec c4 01 00 00");

// ---- Welle 21 (Paket w21_2): Kerne von acos und asin, naked asm 1:1 aus dem Maschinencode.
// Der gemeinsame Epilog 0x55216e (Stück von 0x54e3ad ohne eigenen Eingang) steht in beiden Kernen als Kopie (Welle 26),
// der Sprung nach __math_exit 0x55217b als push/ret (Register, Flags und ESP wie beim Original-Sprung). Nicht
// nachgebaut aus diesem Bereich: siehe Welle 15 oben.

namespace {
auto* const crt_fpu_set_control_5520e5 = re::orig<void __cdecl()>(0x5520e5);      // Register-Konvention, nur aus asm
auto* const crt_fn_5520fc = re::orig<void __cdecl()>(0x5520fc);                   // Register-Konvention, nur aus asm
auto* const crt_start_one_arg_error_552087 = re::orig<void __cdecl()>(0x552087);  // ECX Tabelle, EDX Nummer, ST0
}  // namespace

// Kern von acos: Argument in ST0 und auf dem Stapel des Aufrufers, EAX = obere Hälfte aus 0x552158, ZF = NaN/Inf.
// |x| < 1: atan2(sqrt((1 + x) * (1 - x)), x), |x| = 1: 0 oder pi, sonst Fehlerpfad über 0x552087.
// FUNCTION: STTA 0x54e1dd
__declspec(naked) void crt_acos_core_54e1dd() {
    __asm {
        push edx
        fstcw word ptr [esp]
        jz L_54e251
        cmp word ptr [esp], 0x27f
        jz L_54e1f1
        call dword ptr [crt_fpu_set_control_5520e5]
    L_54e1f1:
        cmp eax, 0x3ff00000
        jnc L_54e225
        fld1
        fadd st, st(1)
        fld1
        fsub st, st(2)
        fmulp st(1), st
        fsqrt
        fxch st(1)
        fpatan
    L_54e208:
        cmp dword ptr ds:[0x5ca97c], 0x0
        jnz X_55216e
        mov edx, 0xd
        lea ecx, dword ptr ds:[0x5ad770]
        jmp X_55217b
    L_54e225:
        ja L_54e25f
        mov eax, dword ptr [esp + 0xc]
        mov ecx, eax
        and eax, 0xfffff
        or eax, dword ptr [esp + 0x8]
        jnz L_54e25f
        and ecx, 0x80000000
        fstp st
        jz L_54e246
        fldpi
        jmp L_54e208
    L_54e246:
        fldz
        jmp L_54e208
    L_54e24a:
        call dword ptr [crt_fn_5520fc]
        jmp L_54e26c
    L_54e251:
        test eax, 0xfffff
        jnz L_54e24a
        cmp dword ptr [esp + 0x8], 0x0
        jnz L_54e24a
    L_54e25f:
        fstp st
        fld tbyte ptr ds:[0x5adbd0]
        mov eax, 0x1
    L_54e26c:
        cmp dword ptr ds:[0x5ca97c], 0x0
        jnz X_55216e
        mov edx, 0xd
        lea ecx, dword ptr ds:[0x5ad770]
        call dword ptr [crt_start_one_arg_error_552087]
        pop edx
        ret
    X_55216e:  // gemeinsamer Epilog 0x55216e (Stück von 0x54e3ad): Steuerwort zurück, wenn nicht 0x27f
        cmp word ptr [esp], 0x27f
        jz X_552179
        fldcw word ptr [esp]
    X_552179:
        pop edx
        ret
    X_55217b:
        push 0x55217b
        ret
    }
}
RE_HOOK(0x54e1dd, crt_acos_core_54e1dd, "52 9b d9 3c 24 74 6d");

// Kern von asin wie 0x54e1dd: |x| < 1: atan2(x, sqrt((1 + x) * (1 - x))), |x| = 1: +-Konstante 0x5adbda.
// FUNCTION: STTA 0x54e3ad
__declspec(naked) void crt_asin_core_54e3ad() {
    __asm {
        push edx
        fstcw word ptr [esp]
        jz L_54e421
        cmp word ptr [esp], 0x27f
        jz L_54e3c1
        call dword ptr [crt_fpu_set_control_5520e5]
    L_54e3c1:
        cmp eax, 0x3ff00000
        jnc L_54e3f3
        fld1
        fadd st, st(1)
        fld1
        fsub st, st(2)
        fmulp st(1), st
        fsqrt
        fpatan
    L_54e3d6:
        cmp dword ptr ds:[0x5ca97c], 0x0
        jnz X_55216e
        mov edx, 0xe
        lea ecx, dword ptr ds:[0x5ad7d0]
        jmp X_55217b
    L_54e3f3:
        ja L_54e42f
        mov eax, dword ptr [esp + 0xc]
        mov ecx, eax
        and eax, 0xfffff
        or eax, dword ptr [esp + 0x8]
        jnz L_54e42f
        and ecx, 0x80000000
        fstp st
        fld tbyte ptr ds:[0x5adbda]
        jz L_54e3d6
        fchs
        jmp L_54e3d6
    L_54e41a:
        call dword ptr [crt_fn_5520fc]
        jmp L_54e43c
    L_54e421:
        test eax, 0xfffff
        jnz L_54e41a
        cmp dword ptr [esp + 0x8], 0x0
        jnz L_54e41a
    L_54e42f:
        fstp st
        fld tbyte ptr ds:[0x5adbd0]
        mov eax, 0x1
    L_54e43c:
        cmp dword ptr ds:[0x5ca97c], 0x0
        jnz X_55216e
        mov edx, 0xe
        lea ecx, dword ptr ds:[0x5ad7d0]
        call dword ptr [crt_start_one_arg_error_552087]
        pop edx
        ret
    X_55216e:  // gemeinsamer Epilog 0x55216e (Stück von 0x54e3ad): Steuerwort zurück, wenn nicht 0x27f
        cmp word ptr [esp], 0x27f
        jz X_552179
        fldcw word ptr [esp]
    X_552179:
        pop edx
        ret
    X_55217b:
        push 0x55217b
        ret
    }
}
RE_HOOK(0x54e3ad, crt_asin_core_54e3ad, "52 9b d9 3c 24 74 6d");

// ---- Welle 22 (Paket w22_0): Datei-Streams, malloc-Hülle, sprintf/fprintf/fscanf-Hüllen, Zeichenketten, __ftol.
// Nicht nachgebaut: 0x54f178 (__exit), 0x54ed94 (abort), 0x54ec30 (__amsg_exit): Programmende/Abbruch.

namespace {
auto* const fn_54ecb7 = re::orig<void* __cdecl(size_t)>(0x54ecb7);  // malloc-Kern mit Small-Block-Heap
auto* const crt_call_new_handler_5546c4 = re::orig<int __cdecl(size_t)>(0x5546c4);
auto* const crt_set_temp_buffer_55348a = re::orig<int __cdecl(void*)>(0x55348a);
auto* const crt_release_temp_buffer_553517 = re::orig<int __cdecl(int, void*)>(0x553517);
auto* const crt_commit_555a65 = re::orig<int __cdecl(unsigned)>(0x555a65);
auto* const crt_memmove_5517a0 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x5517a0);
auto* const crt_read_551bae = re::orig<int __cdecl(unsigned, char*, unsigned)>(0x551bae);
auto* const crt_loctotime_5512ea = re::orig<int __cdecl(int, int, int, int, int, int, int)>(0x5512ea);

int& g_new_mode_5cab90 = re::global<int>(0x5cab90);   // ungleich 0: bei Fehlschlag den new-Handler rufen
int& g_dst_cache_5ca988 = re::global<int>(0x5ca988);  // Sommerzeit-Ergebnis zur zwischengespeicherten UTC-Zeit
SYSTEMTIME& g_systime_cache_5ca990 = re::global<SYSTEMTIME>(0x5ca990);  // UTC-Zeit der letzten Zeitzonenabfrage
}  // namespace

// Puffer eines Streams freigeben, wenn er offen ist (Flags 0x83) und einen eigenen Puffer hat (0x8); Flags 0x8 und
// 0x400 löschen, Zeiger und Zähler auf 0. EAX bleibt sonst das Flagwort.
// FUNCTION: STTA 0x54f337
int __cdecl __freebuf(void* f) {
    const int flag = at(f, 0xc);
    if ((flag & 0x83) == 0 || (flag & 8) == 0) return flag;
    fn_54ed2b(at<void*>(f, 8));
    at<uint16_t>(f, 0xc) &= 0xfbf7;
    at<void*>(f, 0) = nullptr;
    at<void*>(f, 8) = nullptr;
    at(f, 4) = 0;
    return 0;
}
RE_HOOK(0x54f337, __freebuf, "56 8b 74 24 08 8b 46 0c");

// malloc-Kern rufen; bei Fehlschlag und nhflag != 0 den new-Handler, solange er ungleich 0 liefert. Über 0xffffffe0: 0.
// FUNCTION: STTA 0x54ec8b
void* __cdecl __nh_malloc(size_t size, int nhflag) {
    if (size > 0xffffffe0u) return nullptr;
    for (;;) {
        void* p = fn_54ecb7(size);
        if (p != nullptr) return p;
        if (nhflag == 0) return nullptr;
        if (crt_call_new_handler_5546c4(size) == 0) return nullptr;
    }
}
RE_HOOK(0x54ec8b, __nh_malloc, "83 7c 24 04 e0 77 22");

// FUNCTION: STTA 0x54ec79
void* __cdecl crt_malloc(size_t size) {
    return __nh_malloc(size, g_new_mode_5cab90);
}
RE_HOOK(0x54ec79, crt_malloc, "ff 35 90 ab 5c 00 ff 74 24 08");

// fclose: Stream mit Flag 0x40 (Zeichenkette) liefert -1; sonst leeren, Puffer freigeben, Deskriptor schließen, Name
// der temporären Datei (+0x1c) freigeben. Flags immer auf 0.
// FUNCTION: STTA 0x54d5fe
int __cdecl crt_fclose(void* f) {
    int r = -1;
    const int flag = at(f, 0xc);
    if (flag & 0x40) {
        at(f, 0xc) = 0;
        return -1;
    }
    if (flag & 0x83) {
        r = fn_54ede6(f);
        __freebuf(f);
        if (fn_54f284(at<unsigned>(f, 0x10)) < 0) {
            r = -1;
        } else if (at<void*>(f, 0x1c) != nullptr) {
            fn_54ed2b(at<void*>(f, 0x1c));
            at<void*>(f, 0x1c) = nullptr;
        }
    }
    at(f, 0xc) = 0;
    return r;
}
RE_HOOK(0x54d5fe, crt_fclose, "56 8b 74 24 08 57 83 cf ff");

// fopen: _fsopen mit Freigabemodus 0x40
// FUNCTION: STTA 0x54d674
void* __cdecl crt_fopen(const char* name, const char* mode) {
    return crt_fsopen_54d654(name, mode, 0x40);
}
RE_HOOK(0x54d674, crt_fopen, "6a 40 ff 74 24 0c ff 74 24 0c");

// sprintf: Schreib-Stream auf den Puffer (Flags 0x42, Zähler 0x7fffffff), Abschluss 0 nur, wenn noch Platz ist
// FUNCTION: STTA 0x54d687
int __cdecl crt_sprintf(char* buf, const char* fmt, ...) {
    uint8_t str[0x20] = {};
    at<char*>(str, 8) = buf;
    at<char*>(str, 0) = buf;
    at(str, 0xc) = 0x42;
    at(str, 4) = 0x7fffffff;
    va_list ap;
    va_start(ap, fmt);
    const int r = crt_output_54f65f(str, fmt, ap);
    va_end(ap);
    if (--at(str, 4) < 0) {
        crt_flsbuf_54f54a(0, str);
    } else {
        *at<char*>(str, 0) = 0;
    }
    return r;
}
RE_HOOK(0x54d687, crt_sprintf, "55 8b ec 83 ec 20 8b 45 08");

// time: Ortszeit in Sekunden über 0x5512ea. Die Sommerzeit-Angabe (-1 unbekannt, 1 aktiv, 0 sonst) wird nur neu
// bestimmt, wenn sich die UTC-Zeit bis auf die Minute geändert hat. Ergebnis auch nach *t, wenn t != 0.
// FUNCTION: STTA 0x54d80d
int __cdecl crt_time(int* t) {
    SYSTEMTIME local;
    SYSTEMTIME utc;
    GetLocalTime(&local);
    GetSystemTime(&utc);
    SYSTEMTIME& c = g_systime_cache_5ca990;
    int dst;
    if (utc.wMinute == c.wMinute && utc.wHour == c.wHour && utc.wDay == c.wDay && utc.wMonth == c.wMonth &&
        utc.wYear == c.wYear) {
        dst = g_dst_cache_5ca988;
    } else {
        TIME_ZONE_INFORMATION tz;
        const DWORD r = GetTimeZoneInformation(&tz);
        if (r == 0xffffffff) {
            dst = -1;
        } else if (r == 2 && tz.DaylightDate.wMonth != 0 && tz.DaylightBias != 0) {
            dst = 1;
        } else {
            dst = 0;
        }
        c = utc;
        g_dst_cache_5ca988 = dst;
    }
    const int v =
        crt_loctotime_5512ea(local.wYear, local.wMonth, local.wDay, local.wHour, local.wMinute, local.wSecond, dst);
    if (t != nullptr) *t = v;
    return v;
}
RE_HOOK(0x54d80d, crt_time, "55 8b ec 81 ec cc 00 00 00");

// ftell: Position des Deskriptors (lseek 0, 1) minus ungelesene bzw. plus ungeschriebene Bytes im Puffer; im
// Textmodus (Deskriptor-Bit 0x80) zählt jedes '\n' im Puffer doppelt. Ohne Lese-/Schreibflag und ohne 0x80: errno 0x16.
// FUNCTION: STTA 0x54d975
long __cdecl crt_ftell(void* f) {
    const unsigned fd = at<unsigned>(f, 0x10);
    if (at(f, 4) < 0) at(f, 4) = 0;
    int pos = fn_5513ac(fd, 0, 1);
    if (pos < 0) return -1;
    const int flag = at(f, 0xc);
    if ((flag & 0x108) == 0) return pos - at(f, 4);
    const uint8_t* const ptr = at<uint8_t*>(f, 0);
    const uint8_t* const base = at<uint8_t*>(f, 8);
    int offset = static_cast<int>(ptr - base);
    if ((flag & 3) != 0) {
        if (osfile_entry(fd)[4] & 0x80) {
            for (const uint8_t* p = base; p < ptr; ++p) {
                if (*p == '\n') ++offset;
            }
        }
    } else if ((flag & 0x80) == 0) {
        g_dos_error_5ca9ac = 0x16;
        return -1;
    }
    if (pos == 0) return offset;
    if (at<uint8_t>(f, 0xc) & 1) {
        const int cnt = at(f, 4);
        if (cnt == 0) {
            offset = 0;
        } else {
            int n = static_cast<int>(ptr - base) + cnt;
            if (osfile_entry(fd)[4] & 0x80) {
                if (fn_5513ac(fd, 0, 2) == pos) {
                    const uint8_t* p = at<uint8_t*>(f, 8);
                    const uint8_t* const end = p + n;
                    for (; p < end; ++p) {
                        if (*p == '\n') ++n;
                    }
                    if (at<uint8_t>(f, 0xd) & 0x20) ++n;
                } else {
                    fn_5513ac(fd, pos, 0);
                    unsigned v = 0x200;
                    const int fl = at(f, 0xc);
                    if (static_cast<unsigned>(n) > 0x200 || (fl & 8) == 0 || (fl & 0x400) != 0) {
                        v = at<unsigned>(f, 0x18);
                    }
                    n = static_cast<int>(v);
                    if (osfile_entry(fd)[4] & 4) ++n;
                }
            }
            pos -= n;
        }
    }
    return offset + pos;
}
RE_HOOK(0x54d975, crt_ftell, "55 8b ec 83 ec 0c 53 56 57");

// fseek: nur offene Streams (0x83) und Herkunft 0, 1, 2, sonst errno 0x16 und -1. EOF-Flag 0x10 löschen, Herkunft 1
// über ftell in 0 umrechnen, leeren; Lese-/Schreibstream (0x80) verliert die Richtung, sonst Puffergröße 0x200 bei
// eigenem Standardpuffer. 0 bei Erfolg, -1, wenn lseek scheitert.
// FUNCTION: STTA 0x54d8e9
int __cdecl crt_fseek(void* f, long off, int whence) {
    int flag = at(f, 0xc);
    if ((flag & 0x83) == 0 || (whence != 0 && whence != 1 && whence != 2)) {
        g_dos_error_5ca9ac = 0x16;
        return -1;
    }
    at(f, 0xc) = flag & ~0x10;
    if (whence == 1) {
        off += crt_ftell(f);
        whence = 0;
    }
    fn_54ede6(f);
    flag = at(f, 0xc);
    if (flag & 0x80) {
        at(f, 0xc) = flag & ~3;
    } else if ((flag & 1) != 0 && (flag & 8) != 0 && (flag & 0x400) == 0) {
        at(f, 0x18) = 0x200;
    }
    return fn_5513ac(at<unsigned>(f, 0x10), off, whence) == -1 ? -1 : 0;
}
RE_HOOK(0x54d8e9, crt_fseek, "56 8b 74 24 08 57 8b 46 0c");

// fwrite: erst in den freien Puffer kopieren, große Reste in ganzen Puffergrößen direkt schreiben, Einzelbytes über
// _flsbuf. Bei Fehler Flag 0x20 und Anzahl der vollständig geschriebenen Elemente.
// FUNCTION: STTA 0x54dacd
size_t __cdecl crt_fwrite(const void* buf, size_t size, size_t count, void* f) {
    const unsigned total = size * count;
    unsigned remaining = total;
    if (total == 0) return 0;
    const uint8_t* src = static_cast<const uint8_t*>(buf);
    unsigned bufsiz = (at<uint16_t>(f, 0xc) & 0x10c) != 0 ? at<unsigned>(f, 0x18) : 0x1000;
    do {
        const int bufmode = at(f, 0xc) & 0x108;
        if (bufmode != 0 && at(f, 4) != 0) {
            const unsigned cnt = at<unsigned>(f, 4);
            const unsigned n = remaining < cnt ? remaining : cnt;
            crt_memmove_5517a0(at<uint8_t*>(f, 0), src, n);
            at<unsigned>(f, 4) -= n;
            at<uint8_t*>(f, 0) += n;
            remaining -= n;
            src += n;
        } else if (remaining >= bufsiz) {
            if (bufmode != 0 && fn_54ede6(f) != 0) return (total - remaining) / size;
            const unsigned n = bufsiz != 0 ? remaining - remaining % bufsiz : remaining;
            const int w = crt_write_5515f1(at<unsigned>(f, 0x10), src, n);
            if (w == -1) {
                at(f, 0xc) |= 0x20;
                return (total - remaining) / size;
            }
            src += w;
            remaining -= static_cast<unsigned>(w);
            if (static_cast<unsigned>(w) < n) {
                at(f, 0xc) |= 0x20;
                return (total - remaining) / size;
            }
        } else {
            if (crt_flsbuf_54f54a(static_cast<int8_t>(*src), f) == -1) return (total - remaining) / size;
            ++src;
            --remaining;
            bufsiz = at<unsigned>(f, 0x18);
            if (static_cast<int>(bufsiz) <= 0) bufsiz = 1;
        }
    } while (remaining != 0);
    return count;
}
RE_HOOK(0x54dacd, crt_fwrite, "55 8b ec 51 53 56 57 8b 7d 0c");

// fread: erst aus dem Puffer kopieren, große Reste in ganzen Puffergrößen direkt lesen, Einzelbytes über _filbuf.
// Dateiende: Flag 0x10, Lesefehler: Flag 0x20; dann Anzahl der vollständig gelesenen Elemente.
// FUNCTION: STTA 0x54dbd7
size_t __cdecl crt_fread(void* buf, size_t size, size_t count, void* f) {
    const unsigned total = size * count;
    unsigned remaining = total;
    if (total == 0) return 0;
    uint8_t* dst = static_cast<uint8_t*>(buf);
    unsigned bufsiz = (at<uint16_t>(f, 0xc) & 0x10c) != 0 ? at<unsigned>(f, 0x18) : 0x1000;
    do {
        if ((at<uint16_t>(f, 0xc) & 0x10c) != 0 && at(f, 4) != 0) {
            const unsigned cnt = at<unsigned>(f, 4);
            const unsigned n = remaining < cnt ? remaining : cnt;
            crt_memmove_5517a0(dst, at<uint8_t*>(f, 0), n);
            remaining -= n;
            at<unsigned>(f, 4) -= n;
            at<uint8_t*>(f, 0) += n;
            dst += n;
        } else if (remaining >= bufsiz) {
            const unsigned n = bufsiz != 0 ? remaining - remaining % bufsiz : remaining;
            const int r = crt_read_551bae(at<unsigned>(f, 0x10), reinterpret_cast<char*>(dst), n);
            if (r == 0) {
                at(f, 0xc) |= 0x10;
                return (total - remaining) / size;
            }
            if (r == -1) {
                at(f, 0xc) |= 0x20;
                return (total - remaining) / size;
            }
            remaining -= static_cast<unsigned>(r);
            dst += r;
        } else {
            const int c = crt_fill_buffer_551ad5(f);
            if (c == -1) return (total - remaining) / size;
            *dst++ = static_cast<uint8_t>(c);
            --remaining;
            bufsiz = at<unsigned>(f, 0x18);
        }
    } while (remaining != 0);
    return count;
}
RE_HOOK(0x54dbd7, crt_fread, "55 8b ec 51 53 56 57 8b 7d 0c");

// chmod: Bit 0x80 im Modus (Schreibrecht) löscht das Schreibschutz-Attribut, sonst wird es gesetzt. 0 oder -1 mit
// errno aus GetLastError.
// FUNCTION: STTA 0x54dcbf
int __cdecl crt_chmod(const char* path, int mode) {
    DWORD a = GetFileAttributesA(path);
    if (a != 0xffffffff) {
        if (mode & 0x80) {
            a &= ~1u;
        } else {
            a |= 1;
        }
        if (SetFileAttributesA(path, a)) return 0;
    }
    crt_map_oserr_551da4(GetLastError());
    return -1;
}
RE_HOOK(0x54dcbf, crt_chmod, "ff 74 24 04 ff 15 64 c0 55 00");

// _vsnprintf: wie 0x54dcfe mit fertiger Argumentliste
// FUNCTION: STTA 0x54e45b
int __cdecl crt_vsnprintf(char* buf, int count, const char* fmt, va_list ap) {
    uint8_t str[0x20] = {};
    at<char*>(str, 8) = buf;
    at<char*>(str, 0) = buf;
    at(str, 4) = count;
    at(str, 0xc) = 0x42;
    const int r = crt_output_54f65f(str, fmt, ap);
    if (--at(str, 4) < 0) {
        crt_flsbuf_54f54a(0, str);
    } else {
        *at<char*>(str, 0) = 0;
    }
    return r;
}
RE_HOOK(0x54e45b, crt_vsnprintf, "55 8b ec 83 ec 20 8b 45 08");

// fprintf: für die Dauer der Ausgabe einen temporären Puffer setzen (0x55348a / 0x553517)
// FUNCTION: STTA 0x54e502
int __cdecl crt_fprintf(void* f, const char* fmt, ...) {
    const int temp = crt_set_temp_buffer_55348a(f);
    va_list ap;
    va_start(ap, fmt);
    const int r = crt_output_54f65f(f, fmt, ap);
    va_end(ap);
    crt_release_temp_buffer_553517(temp, f);
    return r;
}
RE_HOOK(0x54e502, crt_fprintf, "55 8b ec 56 57 ff 75 08");

// fscanf: Argumente an den scanf-Kern
// FUNCTION: STTA 0x54e84a
int __cdecl crt_fscanf(void* f, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    const int r = crt_input_54fe69(f, fmt, ap);
    va_end(ap);
    return r;
}
RE_HOOK(0x54e84a, crt_fscanf, "8d 44 24 0c 50 ff 74 24 0c");

// fflush: Stream 0 leert alle (0x54ee4b); sonst leeren, bei Fehler -1; mit Commit-Flag (0x4000) zusätzlich
// _commit, dessen Fehler -1 ergibt.
// FUNCTION: STTA 0x54edab
int __cdecl crt_fflush(void* f) {
    if (f == nullptr) return crt_flsall_54ee4b(0);
    if (fn_54ede6(f) != 0) return -1;
    if (at<uint8_t>(f, 0xd) & 0x40) return crt_commit_555a65(at<unsigned>(f, 0x10)) != 0 ? -1 : 0;
    return 0;
}
RE_HOOK(0x54edab, crt_fflush, "56 8b 74 24 08 85 f6");

// strncpy: höchstens count Zeichen kopieren, nach dem Ende der Quelle bis count mit 0 auffüllen; gibt dest zurück
// FUNCTION: STTA 0x54d500
char* __cdecl strncpy_crt(char* dest, const char* src, size_t count) {
    char* d = dest;
    while (count != 0) {
        const char c = *src++;
        *d++ = c;
        --count;
        if (c == 0) {
            for (; count != 0; --count) *d++ = 0;
            break;
        }
    }
    return dest;
}
RE_HOOK(0x54d500, strncpy_crt, "8b 4c 24 0c 57 85 c9");

// strncat: höchstens count Zeichen anhängen, Abschluss-0 immer (bei count 0 bleibt dest unverändert); gibt dest zurück
// FUNCTION: STTA 0x54e8d0
char* __cdecl strncat_crt(char* dest, const char* src, size_t count) {
    if (count == 0) return dest;
    char* d = dest;
    while (*d != 0) ++d;
    for (; count != 0; --count) {
        const char c = *src++;
        if (c == 0) break;
        *d++ = c;
    }
    *d = 0;
    return dest;
}
RE_HOOK(0x54e8d0, strncat_crt, "8b 4c 24 0c 57 85 c9");

// __ftol: ST0 mit Rundungsart "abschneiden" nach EDX:EAX, verbraucht genau ST0, Steuerwort danach wie vorher.
// Register-Konvention, darum 1:1 aus dem Maschinencode.
// FUNCTION: STTA 0x54dd50
__declspec(naked) void __ftol() {
    __asm {
        push ebp
        mov ebp, esp
        add esp, -0xc
        fstcw word ptr [ebp - 0x2]
        wait
        mov ax, word ptr [ebp - 0x2]
        or ah, 0xc
        mov word ptr [ebp - 0x4], ax
        fldcw word ptr [ebp - 0x4]
        fistp qword ptr [ebp - 0xc]
        fldcw word ptr [ebp - 0x2]
        mov eax, dword ptr [ebp - 0xc]
        mov edx, dword ptr [ebp - 0x8]
        leave
        ret
    }
}
RE_HOOK(0x54dd50, __ftol, "55 8b ec 83 c4 f4");

// strncmp: s1 bis zur 0 oder count Zeichen, Vergleich als vorzeichenlose Bytes, Ergebnis -1, 0 oder 1.
// 1:1 aus dem Maschinencode (REPNE SCASB / REPE CMPSB).
// FUNCTION: STTA 0x54e4b0
__declspec(naked) int __cdecl strncmp_54e4b0(const char*, const char*, size_t) {
    __asm {
        push ebp
        mov ebp, esp
        push edi
        push esi
        push ebx
        mov ecx, dword ptr [ebp + 0x10]
        jecxz L_54e4e1
        mov ebx, ecx
        mov edi, dword ptr [ebp + 0x8]
        mov esi, edi
        xor eax, eax
        repne scasb
        neg ecx
        add ecx, ebx
        mov edi, esi
        mov esi, dword ptr [ebp + 0xc]
        repe cmpsb
        mov al, byte ptr [esi - 0x1]
        xor ecx, ecx
        cmp al, byte ptr [edi - 0x1]
        ja L_54e4df
        jz L_54e4e1
        dec ecx
        dec ecx
    L_54e4df:
        not ecx
    L_54e4e1:
        mov eax, ecx
        pop ebx
        pop esi
        pop edi
        leave
        ret
    }
}
RE_HOOK(0x54e4b0, strncmp_54e4b0, "55 8b ec 57 56 53 8b 4d 10");

// _strcmpi: ohne Locale (0x5caa48 == 0) A bis Z klein, sonst über tolower 0x54e2c2. 1:1 aus dem Maschinencode, weil
// der Locale-Zweig die oberen Bits von EAX/EBX aus dem letzten tolower-Ergebnis weiterreicht und das zweite tolower
// das schon früher gepushte Argument nutzt.
// FUNCTION: STTA 0x54e130
__declspec(naked) int __cdecl strcmpi_crt(const char*, const char*) {
    __asm {
        push ebp
        mov ebp, esp
        push edi
        push esi
        push ebx
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 0x8]
        lea eax, dword ptr ds:[0x5caa40]
        cmp dword ptr [eax + 0x8], 0x0
        jnz L_54e183
        mov al, 0xff
        mov edi, edi
    L_54e14c:
        or al, al
        jz L_54e17e
        mov al, byte ptr [esi]
        inc esi
        mov ah, byte ptr [edi]
        inc edi
        _emit 0x38  // cmp ah, al in der Originalkodierung 38 c4
        _emit 0xc4
        jz L_54e14c
        sub al, 0x41
        cmp al, 0x1a
        sbb cl, cl
        and cl, 0x20
        add al, cl
        add al, 0x41
        _emit 0x86  // xchg al, ah in der Originalkodierung 86 e0
        _emit 0xe0
        sub al, 0x41
        cmp al, 0x1a
        sbb cl, cl
        and cl, 0x20
        add al, cl
        add al, 0x41
        _emit 0x38  // cmp al, ah in der Originalkodierung 38 e0
        _emit 0xe0
        jz L_54e14c
        sbb al, al
        sbb al, 0xff
    L_54e17e:
        movsx eax, al
        jmp L_54e1b7
    L_54e183:
        mov eax, 0xff
        xor ebx, ebx
        mov edi, edi
    L_54e18c:
        or al, al
        jz L_54e1b7
        mov al, byte ptr [esi]
        inc esi
        mov bl, byte ptr [edi]
        inc edi
        _emit 0x38  // cmp al, bl in der Originalkodierung 38 d8
        _emit 0xd8
        jz L_54e18c
        push eax
        push ebx
        call fn_54e2c2
        mov ebx, eax
        add esp, 0x4
        call fn_54e2c2
        add esp, 0x4
        _emit 0x38  // cmp bl, al in der Originalkodierung 38 c3
        _emit 0xc3
        jz L_54e18c
        sbb eax, eax
        sbb eax, -0x1
    L_54e1b7:
        pop ebx
        pop esi
        pop edi
        leave
        ret
    }
}
RE_HOOK(0x54e130, strcmpi_crt, "55 8b ec 57 56 53 8b 75 0c");
