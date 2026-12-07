// CRT-Funktionen der Exe aus 0x556000 bis 0x55bfff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Enthalten: Argument- und Umgebungsblock, x87-Steuerwort, 12-Byte-Gleitkomma (Rundung, Umwandlung, Multiplikation,
// Ziffern), Zeitzone und Sommerzeit, strtol, calloc, chsize, Umgebung (getenv, setenv), toupper, strnicmp, strlwr,
// Gleitkomma-Ausnahmen, Import-Thunk DirectInputCreateEx.
// realloc 0x559692 seit Welle X (#3174) in crt_rest_4.cpp.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);
auto* const crt_strcpy_555b80 = re::orig<char* __cdecl(char*, const char*)>(0x555b80);
auto* const crt_memmove_5517a0 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x5517a0);
auto* const crt_memmove_54dd80 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x54dd80);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const crt_fn_554064 = re::orig<char* __cdecl()>(0x554064);
auto* const crt_add_carry_558197 = re::orig<int __cdecl(uint32_t, uint32_t, uint32_t*)>(0x558197);
auto* const crt_fn_556aaf = re::orig<int __cdecl(const uint32_t*, int)>(0x556aaf);
auto* const crt_zero3_556bf5 = re::orig<int __cdecl(uint32_t*)>(0x556bf5);
auto* const crt_copy3_556bda = re::orig<const uint32_t* __cdecl(uint32_t*, const uint32_t*)>(0x556bda);
auto* const crt_is_zero3_556c01 = re::orig<int __cdecl(const uint32_t*)>(0x556c01);
auto* const crt_shr96_556c1c = re::orig<int __cdecl(uint32_t*, int)>(0x556c1c);
auto* const fn_55768d = re::orig<int __cdecl(void*, const char**, const char*, int, int, int, int)>(0x55768d);
auto* const crt_dbl_to_ext_556f76 = re::orig<uint32_t* __cdecl(uint32_t*, const uint32_t*)>(0x556f76);
auto* const crt_fn_557454 = re::orig<void __cdecl(int, int, int, int, int, int, int, int, int, int, int)>(0x557454);
auto* const crt_isctype_54e73f = re::orig<int __cdecl(int, int)>(0x54e73f);
auto* const crt_fn_557c3f = re::orig<int __cdecl(uint8_t, uint32_t, uint8_t)>(0x557c3f);
auto* const crt_fldcw_mask_558e7d = re::orig<int __cdecl(int, int)>(0x558e7d);
auto* const crt_fn_558e37 = re::orig<int __cdecl(int)>(0x558e37);
auto* const crt_fn_554a7b = re::orig<void* __cdecl(size_t)>(0x554a7b);
auto* const crt_fn_55551e = re::orig<void* __cdecl(size_t)>(0x55551e);
auto* const crt_call_new_handler_5546c4 = re::orig<int __cdecl(size_t)>(0x5546c4);
auto* const fn_5513ac = re::orig<long __cdecl(unsigned, long, int)>(0x5513ac);
auto* const crt_write_5515f1 = re::orig<int __cdecl(unsigned, const void*, unsigned)>(0x5515f1);
auto* const crt_setmode_558fc2 = re::orig<int __cdecl(unsigned, int)>(0x558fc2);
auto* const crt_get_osfhandle_555e71 = re::orig<int __cdecl(unsigned)>(0x555e71);
auto* const crt_shl1_96_558216 = re::orig<uint32_t* __cdecl(uint32_t*)>(0x558216);
auto* const crt_shr1_96_558244 = re::orig<uint32_t* __cdecl(uint32_t*)>(0x558244);
auto* const crt_add12_5581b8 = re::orig<int __cdecl(uint32_t*, const uint32_t*)>(0x5581b8);
auto* const mbsnbicoll_559038 = re::orig<int __cdecl(const unsigned char*, const unsigned char*, size_t)>(0x559038);
auto* const crt_fstsw_558e60 = re::orig<int __cdecl()>(0x558e60);
auto* const crt_fnstsw_fnclex_558e6e = re::orig<int __cdecl()>(0x558e6e);
// Zeichenabbildung über das Gebietsschema: (lcid, flags 0x100 klein / 0x200 groß, src, srclen, dst, dstlen, cp, err)
auto* const fn_55323b = re::orig<int __cdecl(int, int, const char*, int, char*, int, int, int)>(0x55323b);
auto* const crt_mbschr_556493 = re::orig<char* __cdecl(const char*, int)>(0x556493);
auto* const crt_fn_5595d3 = re::orig<int __cdecl(const unsigned char*, size_t)>(0x5595d3);
auto* const crt_realloc_559692 = re::orig<void* __cdecl(void*, size_t)>(0x559692);
auto* const crt_amsg_exit_54ec30 = re::orig<void __cdecl(int)>(0x54ec30);
auto* const fn_54e2c2 = re::orig<int __cdecl(int)>(0x54e2c2);
auto* const crt_atol_54e7b4 = re::orig<long __cdecl(const char*)>(0x54e7b4);

int& g_dos_error_5ca9ac = re::global<int>(0x5ca9ac);
int& g_dos_error_5ca9b0 = re::global<int>(0x5ca9b0);
int& g_codepage_5caa58 = re::global<int>(0x5caa58);
int& g_mb_active_5caa48 = re::global<int>(0x5caa48);
int& g_mb_cur_max_5ad9ec = re::global<int>(0x5ad9ec);
uint8_t*& g_lead_table_5ad7e0 =
    re::global<uint8_t*>(0x5ad7e0);  // 2 Byte je Zeichen, Bit 0x80 im zweiten = Führungsbyte
uintptr_t* const g_osfile_table = reinterpret_cast<uintptr_t*>(0x86b1e0);
unsigned& g_osfile_count = re::global<unsigned>(0x86b2e0);

// Umgebung
char*& g_env_block_5ca9a0 = re::global<char*>(0x5ca9a0);  // Kopie des Umgebungsblocks (0x554064), nach Gebrauch frei
char**& g_environ_5ca9d4 = re::global<char**>(0x5ca9d4);
char**& g_environ_initial_5ca9d8 = re::global<char**>(0x5ca9d8);  // gleich g_environ: erst kopieren (0x55962b)
wchar_t**& g_wenviron_5ca9dc = re::global<wchar_t**>(0x5ca9dc);
int& g_env_flag_86b2e4 = re::global<int>(0x86b2e4);  // 0: getenv liefert immer 0

// Heap
int& g_heap_mode_86afa4 = re::global<int>(0x86afa4);
unsigned& g_sbh_threshold_86af9c = re::global<unsigned>(0x86af9c);
HANDLE& g_crt_heap_86afa0 = re::global<HANDLE>(0x86afa0);
unsigned& g_heap_limit_5affac = re::global<unsigned>(0x5affac);
int& g_new_mode_5cab90 = re::global<int>(0x5cab90);  // ungleich 0: bei Fehlschlag den new-Handler rufen

// Zeitzone
int& g_tz_once_5caca0 = re::global<int>(0x5caca0);
int& g_timezone_5b0268 = re::global<int>(0x5b0268);
int& g_daylight_5b026c = re::global<int>(0x5b026c);
int& g_timezone_bias_5b0270 = re::global<int>(0x5b0270);
char*& g_tzname0_5b02f4 = re::global<char*>(0x5b02f4);
char*& g_tzname1_5b02f8 = re::global<char*>(0x5b02f8);
int& g_tzinfo_from_api_5cabe8 = re::global<int>(0x5cabe8);
TIME_ZONE_INFORMATION& g_tzinfo_5cabf0 = re::global<TIME_ZONE_INFORMATION>(0x5cabf0);
char*& g_tz_saved_5cac9c = re::global<char*>(0x5cac9c);
int& g_dst_start_year_5b0300 = re::global<int>(0x5b0300);
int& g_dst_start_yday_5b0304 = re::global<int>(0x5b0304);
int& g_dst_start_ms_5b0308 = re::global<int>(0x5b0308);
int& g_dst_end_year_5b0310 = re::global<int>(0x5b0310);
int& g_dst_end_yday_5b0314 = re::global<int>(0x5b0314);
int& g_dst_end_ms_5b0318 = re::global<int>(0x5b0318);

// Ziffern der Gleitkommaausgabe: 0x5cabb8 (short Exponent, char Vorzeichen, char Anzahl, Ziffern ab +4),
// 0x5cabd8 (int Vorzeichen, int Exponent, int Ergebnis, char* Ziffern)
uint8_t& g_fos_5cabb8 = re::global<uint8_t>(0x5cabb8);
uint8_t& g_strflt_5cabd8 = re::global<uint8_t>(0x5cabd8);
int& g_fp_flag_5b0468 = re::global<int>(0x5b0468);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
template <class T = int>
const T& at(const void* p, int offset) {
    return *reinterpret_cast<const T*>(static_cast<const uint8_t*>(p) + offset);
}

uint8_t osfile_flags(unsigned fd) {
    return *reinterpret_cast<uint8_t*>(g_osfile_table[static_cast<int>(fd) >> 5] + 4 + (fd & 0x1f) * 8);
}

// Klassenbits der 16-Bit-Zeichentabelle (Zeiger in 0x5ad7e0, Index Zeichen)
uint32_t ctype16(int c) {
    return *reinterpret_cast<const uint16_t*>(g_lead_table_5ad7e0 + c * 2);
}

// Doppelt kopieren wie das Original über FLD/FSTP (signalisierende NaN wird dabei still, Statuswort wie im Original).
void fld_fstp_copy(double* dst, const double* src) {
    __asm {
        mov eax, src
        fld qword ptr [eax]
        mov eax, dst
        fstp qword ptr [eax]
    }
}
}  // namespace

int __cdecl crt_add_bit96_556af8(uint32_t* p, int n);
int __cdecl crt_round96_556b4e(uint32_t* p, int n);
int __cdecl crt_ld12_convert_556ca9(const uint8_t* in, uint32_t* out, const int* fmt);
int __cdecl fn_556e15(const uint8_t* ld, uint32_t* out);
int __cdecl crt_ld12_to_float_556e2b(const uint8_t* ld, uint32_t* out);
int __cdecl crt_ld12_to_digits_558338(uint32_t lo, uint32_t hi, uint32_t expw, int ndigits, int flags, uint8_t* fos);
void __cdecl crt_ld12_mul_5586d1(uint8_t* a, const uint8_t* b);
void __cdecl crt_ld12_mul_pow10_5588f1(uint8_t* ld, int pow, int keep_low);
void __cdecl crt_init_timezone_55704a();
char* __cdecl crt_getenv_558654(const char* name);
int __cdecl crt_wenv_to_env_559077();
int __cdecl crt_setenv_55944c(char* s, int update_os);
char** __cdecl crt_copy_environ_55962b(char** env);
char* __cdecl crt_strdup_559932(const char* s);
int __cdecl crt_toupper_558ef6(int c);
uint32_t* __cdecl crt_raise_fp_exception_55896d(uint32_t* rec, uint32_t* pcw, uint32_t cause, uint32_t op,
                                                const double* op1, double* res);
int __cdecl crt_handle_fp_exception_558c20(unsigned cause, double* val, unsigned cw);
unsigned long __cdecl crt_strtoxl_557c87(const char* str, const char** end, unsigned base, unsigned flags);

// ---- Argument- und Umgebungsblock

// Baut aus argv den Argumentblock (argv[0], NUL, übrige durch Leerzeichen getrennt, doppelt NUL-terminiert) und aus
// envp den Umgebungsblock (vorne die "=X:="-Einträge des Prozesses aus 0x554064). Rückgabe 0 oder -1.
// FUNCTION: STTA 0x556745
int __cdecl crt_fn_556745(char** argv, char** envp, char** argblk, char** envblk) {
    unsigned arg_size = 2;
    for (char** a = argv; *a != nullptr; a++) arg_size += static_cast<unsigned>(std::strlen(*a)) + 1;
    char* const args = static_cast<char*>(crt_malloc(arg_size));
    *argblk = args;
    if (args == nullptr) {
        *envblk = nullptr;
        g_dos_error_5ca9ac = 0xc;
        g_dos_error_5ca9b0 = 8;
        return -1;
    }
    unsigned skip = 0;  // Länge der Einträge vor dem ersten mit "=" beginnenden
    unsigned keep = 0;  // Ende der "=X:="-Einträge
    if (envp == nullptr) {
        *envblk = nullptr;
    } else {
        unsigned env_size = 2;
        for (char** e = envp; *e != nullptr; e++) env_size += static_cast<unsigned>(std::strlen(*e)) + 1;
        if (g_env_block_5ca9a0 == nullptr) {
            g_env_block_5ca9a0 = crt_fn_554064();
            if (g_env_block_5ca9a0 == nullptr) return -1;
        }
        if (*g_env_block_5ca9a0 != 0) {
            const char* p = g_env_block_5ca9a0;
            char c = *p;
            for (;;) {
                if (c == '=') break;
                skip += static_cast<unsigned>(std::strlen(p)) + 1;
                c = g_env_block_5ca9a0[skip];
                p = g_env_block_5ca9a0 + skip;
                if (c == 0) break;
            }
        }
        keep = skip;
        const char* q = g_env_block_5ca9a0 + skip;
        while (q[0] == '=' && q[1] != 0 && q[2] == ':' && q[3] == '=') {
            keep += static_cast<unsigned>(std::strlen(q + 4)) + 5;
            q = g_env_block_5ca9a0 + keep;
        }
        char* const env = static_cast<char*>(crt_malloc(keep - skip + env_size));
        *envblk = env;
        if (env == nullptr) {
            fn_54ed2b(*argblk);
            *argblk = nullptr;
            g_dos_error_5ca9ac = 0xc;
            g_dos_error_5ca9b0 = 8;
            return -1;
        }
    }
    char* out = *argblk;
    char** cur = argv;
    if (*argv != nullptr) {
        crt_strcpy_555b80(out, *argv);
        cur = argv + 1;
        out += std::strlen(*argv) + 1;
    } else {
        out++;
    }
    while (*cur != nullptr) {
        crt_strcpy_555b80(out, *cur);
        const char* const a = *cur;
        cur++;
        out += std::strlen(a);
        *out = ' ';
        out++;
    }
    out[-1] = 0;
    out[0] = 0;
    char* e = *envblk;
    if (envp != nullptr) {
        crt_memmove_5517a0(e, g_env_block_5ca9a0 + skip, keep - skip);
        e += keep - skip;
        for (; *envp != nullptr; envp++) {
            crt_strcpy_555b80(e, *envp);
            e += std::strlen(*envp) + 1;
        }
    }
    if (e != nullptr) {
        if (e == *envblk) {
            *e = 0;
            e++;
        }
        *e = 0;
    }
    fn_54ed2b(g_env_block_5ca9a0);
    g_env_block_5ca9a0 = nullptr;
    return 0;
}
RE_HOOK(0x556745, crt_fn_556745, "55 8b ec 53 8b 5d 08");

// ---- x87-Steuerwort

// Steuerwort setzen: neu = (alt & ~mask) | (value & mask) in der CRT-Darstellung (0x556994/0x556a26), Rückgabe: neu.
// FUNCTION: STTA 0x556949
__declspec(naked) uint32_t __cdecl crt_set_control_word_556949(uint32_t, uint32_t) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push esi
        fstcw word ptr [ebp - 4]
        push dword ptr [ebp - 4]
        mov eax, 0x556994
        call eax
        mov esi, eax
        mov eax, dword ptr [ebp + 0xc]
        not eax
        and esi, eax
        mov eax, dword ptr [ebp + 8]
        and eax, dword ptr [ebp + 0xc]
        or esi, eax
        push esi
        mov eax, 0x556a26
        call eax
        pop ecx
        mov dword ptr [ebp + 0xc], eax
        pop ecx
        fldcw word ptr [ebp + 0xc]
        mov eax, esi
        pop esi
        leave
        ret
    }
}
RE_HOOK(0x556949, crt_set_control_word_556949, "55 8b ec 51 56 9b d9 7d fc");

// Wie 0x556949, aber Bit 0x80000 der Maske bleibt aus.
// FUNCTION: STTA 0x55697e
uint32_t __cdecl crt_set_control_word_masked_55697e(uint32_t value, uint32_t mask) {
    return crt_set_control_word_556949(value, mask & 0xfff7ffff);
}
RE_HOOK(0x55697e, crt_set_control_word_masked_55697e, "8b 44 24 08 25 ff ff f7 ff");

// ---- 96-Bit-Mantisse (p[0] höchstwertig, Bit n von oben gezählt)

// Addiert eine 1 an Bit n mit Übertrag nach oben, Rückgabe: Übertrag aus dem obersten Wort.
// FUNCTION: STTA 0x556af8
int __cdecl crt_add_bit96_556af8(uint32_t* p, int n) {
    int idx = n / 32;
    const int rem = n % 32;
    uint32_t* q = p + idx;
    int carry = crt_add_carry_558197(*q, 1u << ((31 - rem) & 31), q);
    idx--;
    if (idx >= 0) {
        q = p + idx;
        do {
            if (carry == 0) break;
            carry = crt_add_carry_558197(*q, 1, q);
            idx--;
            q--;
        } while (idx >= 0);
    }
    return carry;
}
RE_HOOK(0x556af8, crt_add_bit96_556af8, "8b 44 24 08 53 56 57");

// Rundet auf n Bit (halb auf, mit Prüfung der Bits darunter) und löscht den Rest, Rückgabe: Übertrag.
// FUNCTION: STTA 0x556b4e
int __cdecl crt_round96_556b4e(uint32_t* p, int n) {
    const int prev = n - 1;
    const int bitpos = prev + 1;
    int result = 0;
    const int idx = bitpos / 32;
    const int rem = bitpos % 32;
    uint32_t* const q = p + idx;
    const int sh = 31 - rem;
    if (*q & (1u << (sh & 31))) {
        if (crt_fn_556aaf(p, bitpos + 1) == 0) result = crt_add_bit96_556af8(p, prev);
    }
    *q &= 0xffffffffu << (sh & 31);
    const int next = idx + 1;
    if (next < 3) {
        for (int i = next; i < 3; i++) p[i] = 0;
    }
    return result;
}
RE_HOOK(0x556b4e, crt_round96_556b4e, "55 8b ec 51 51 8b 45 0c");

// 12-Byte-Gleitkommazahl in das Format der Tabelle fmt umwandeln (fmt: max. Exponent, min. Exponent, Mantissenbits,
// Verschiebung, Gesamtbits 0x40/0x20, Bias). Rückgabe 0 normal, 1 Überlauf, 2 Unterlauf/Null.
// FUNCTION: STTA 0x556ca9
int __cdecl crt_ld12_convert_556ca9(const uint8_t* in, uint32_t* out, const int* fmt) {
    const uint32_t top = at<uint16_t>(in, 0xa);
    const uint32_t sign = top & 0x8000;
    uint32_t m[3];
    m[0] = at<uint32_t>(in, 6);
    m[1] = at<uint32_t>(in, 2);
    m[2] = static_cast<uint32_t>(at<uint16_t>(in, 0)) << 16;
    int e = static_cast<int>(top & 0x7fff) - 0x3fff;
    int ex;
    int result;
    if (e == -0x3fff) {
        ex = 0;
        if (crt_is_zero3_556c01(m) != 0) {
            result = 0;
        } else {
            crt_zero3_556bf5(m);
            result = 2;
        }
    } else {
        uint32_t save[3];
        crt_copy3_556bda(save, m);
        if (crt_round96_556b4e(m, fmt[2]) != 0) e++;
        const int maxe = fmt[1];
        if (e < maxe - fmt[2]) {
            crt_zero3_556bf5(m);
            ex = 0;
            result = 2;
        } else if (e <= maxe) {
            crt_copy3_556bda(m, save);
            crt_shr96_556c1c(m, maxe - e);
            crt_round96_556b4e(m, fmt[2]);
            crt_shr96_556c1c(m, fmt[3] + 1);
            ex = 0;
            result = 2;
        } else if (e >= fmt[0]) {
            crt_zero3_556bf5(m);
            m[0] |= 0x80000000u;
            crt_shr96_556c1c(m, fmt[3]);
            ex = fmt[5] + fmt[0];
            result = 1;
        } else {
            m[0] &= 0x7fffffffu;
            ex = fmt[5] + e;
            crt_shr96_556c1c(m, fmt[3]);
            result = 0;
        }
    }
    uint32_t v = static_cast<uint32_t>(ex) << ((31 - fmt[3]) & 31);
    v |= sign ? 0x80000000u : 0;
    v |= m[0];
    if (fmt[4] == 0x40) {
        out[1] = v;
        out[0] = m[1];
    } else if (fmt[4] == 0x20) {
        out[0] = v;
    }
    return result;
}
RE_HOOK(0x556ca9, crt_ld12_convert_556ca9, "55 8b ec 83 ec 18 8b 45 08");

// Tabelle 0x5b0238: Exponent 0x400 bis -0x3ff, 53 Bit Mantisse (double).
// FUNCTION: STTA 0x556e15
int __cdecl fn_556e15(const uint8_t* ld, uint32_t* out) {
    return crt_ld12_convert_556ca9(ld, out, reinterpret_cast<const int*>(0x5b0238));
}
RE_HOOK(0x556e15, fn_556e15, "68 38 02 5b 00 ff 74 24 0c");

// Tabelle 0x5b0250: Exponent 0x80 bis -0x7f, 24 Bit Mantisse (float).
// FUNCTION: STTA 0x556e2b
int __cdecl crt_ld12_to_float_556e2b(const uint8_t* ld, uint32_t* out) {
    return crt_ld12_convert_556ca9(ld, out, reinterpret_cast<const int*>(0x5b0250));
}
RE_HOOK(0x556e2b, crt_ld12_to_float_556e2b, "68 50 02 5b 00 ff 74 24 0c");

// Text über 0x55768d in 12 Byte lesen und als double nach out schreiben.
// FUNCTION: STTA 0x556e41
int __cdecl crt_str_to_double_556e41(uint32_t* out, const char* str) {
    alignas(4) uint8_t ld[12];
    const char* end = str;
    fn_55768d(ld, &end, str, 0, 0, 0, 0);
    return fn_556e15(ld, out);
}
RE_HOOK(0x556e41, crt_str_to_double_556e41, "55 8b ec 83 ec 0c 33 c0");

// FUNCTION: STTA 0x556e6e
int __cdecl crt_str_to_float_556e6e(uint32_t* out, const char* str) {
    alignas(4) uint8_t ld[12];
    const char* end = str;
    fn_55768d(ld, &end, str, 0, 0, 0, 0);
    return crt_ld12_to_float_556e2b(ld, out);
}
RE_HOOK(0x556e6e, crt_str_to_float_556e6e, "55 8b ec 83 ec 0c 33 c0");

// Kopiert digits Ziffern der Ausgabe (pf+0xc) nach buf+1, rundet an der nächsten Ziffer; Übertrag bis vorne erhöht
// den Exponenten (pf+4), sonst wird die führende '0' entfernt.
// FUNCTION: STTA 0x556e9b
char* __cdecl crt_fptostr_556e9b(char* buf, int digits, uint8_t* pf) {
    const char* mant = at<char*>(pf, 0xc);
    char* const first = buf + 1;
    *buf = '0';
    char* p = first;
    int flag = digits;
    if (digits > 0) {
        flag = 0;
        int n = digits;
        do {
            char c = *mant;
            if (c != 0) {
                mant++;
            } else {
                c = '0';
            }
            *p = c;
            p++;
        } while (--n != 0);
    }
    *p = 0;
    if (flag >= 0 && static_cast<signed char>(*mant) >= '5') {
        for (;;) {
            p--;
            if (*p != '9') break;
            *p = '0';
        }
        (*p)++;
    }
    if (*buf == '1') {
        at<int>(pf, 4)++;
        return p;
    }
    return static_cast<char*>(crt_memmove_54dd80(buf, first, std::strlen(first) + 1));
}
RE_HOOK(0x556e9b, crt_fptostr_556e9b, "55 8b ec 8b 55 10 53");

// double in 17 Dezimalziffern (0x5cabb8) umwandeln und die Kurzform in 0x5cabd8 füllen, Rückgabe 0x5cabd8.
// FUNCTION: STTA 0x556f12
uint8_t* __cdecl crt_fltout_556f12(double x) {
    uint32_t ld[3] = {0, 0, 0};
    crt_dbl_to_ext_556f76(ld, reinterpret_cast<const uint32_t*>(&x));
    at<int>(&g_strflt_5cabd8, 8) = crt_ld12_to_digits_558338(ld[0], ld[1], ld[2], 0x11, 0, &g_fos_5cabb8);
    at<int>(&g_strflt_5cabd8, 0) = static_cast<signed char>(at<char>(&g_fos_5cabb8, 2));
    at<int>(&g_strflt_5cabd8, 4) = at<int16_t>(&g_fos_5cabb8, 0);
    at<uint8_t*>(&g_strflt_5cabd8, 0xc) = &g_fos_5cabb8 + 4;
    return &g_strflt_5cabd8;
}
RE_HOOK(0x556f12, crt_fltout_556f12, "55 8b ec 83 ec 0c 56");

// ---- Zeitzone

// FUNCTION: STTA 0x557035
void __cdecl crt_fn_557035() {
    if (g_tz_once_5caca0 == 0) {
        crt_init_timezone_55704a();
        g_tz_once_5caca0++;
    }
}
RE_HOOK(0x557035, crt_fn_557035, "83 3d a0 ac 5c 00 00");

// Zeitzone aus der Umgebungsvariable "TZ" (0x55cf28) oder aus GetTimeZoneInformation: Abstand in Sekunden (0x5b0268),
// Sommerzeit ja/nein (0x5b026c), deren Verschiebung (0x5b0270), Namen (Zeiger 0x5b02f4/0x5b02f8).
// FUNCTION: STTA 0x55704a
void __cdecl crt_init_timezone_55704a() {
    g_tzinfo_from_api_5cabe8 = 0;
    g_dst_end_year_5b0310 = -1;
    g_dst_start_year_5b0300 = -1;
    const char* tz = crt_getenv_558654(reinterpret_cast<const char*>(0x55cf28));
    if (tz == nullptr) {
        if (GetTimeZoneInformation(&g_tzinfo_5cabf0) == 0xffffffff) return;
        const int std_bias = g_tzinfo_5cabf0.StandardBias;
        g_timezone_5b0268 = g_tzinfo_5cabf0.Bias * 0x3c;
        g_tzinfo_from_api_5cabe8 = 1;
        if (g_tzinfo_5cabf0.StandardDate.wMonth != 0) g_timezone_5b0268 += std_bias * 0x3c;
        if (g_tzinfo_5cabf0.DaylightDate.wMonth != 0 && g_tzinfo_5cabf0.DaylightBias != 0) {
            g_daylight_5b026c = 1;
            g_timezone_bias_5b0270 = (g_tzinfo_5cabf0.DaylightBias - std_bias) * 0x3c;
        } else {
            g_daylight_5b026c = 0;
            g_timezone_bias_5b0270 = 0;
        }
        BOOL used = FALSE;
        int r = WideCharToMultiByte(static_cast<UINT>(g_codepage_5caa58), 0x220, g_tzinfo_5cabf0.StandardName, -1,
                                    g_tzname0_5b02f4, 0x3f, nullptr, &used);
        if (r != 0 && used == 0) {
            g_tzname0_5b02f4[0x3f] = 0;
        } else {
            g_tzname0_5b02f4[0] = 0;
        }
        r = WideCharToMultiByte(static_cast<UINT>(g_codepage_5caa58), 0x220, g_tzinfo_5cabf0.DaylightName, -1,
                                g_tzname1_5b02f8, 0x3f, nullptr, &used);
        if (r != 0 && used == 0) {
            g_tzname1_5b02f8[0x3f] = 0;
        } else {
            g_tzname1_5b02f8[0] = 0;
        }
        return;
    }
    if (*tz == 0) return;
    if (g_tz_saved_5cac9c != nullptr && std::strcmp(tz, g_tz_saved_5cac9c) == 0) return;
    fn_54ed2b(g_tz_saved_5cac9c);
    g_tz_saved_5cac9c = static_cast<char*>(crt_malloc(std::strlen(tz) + 1));
    if (g_tz_saved_5cac9c == nullptr) return;
    crt_strcpy_555b80(g_tz_saved_5cac9c, tz);
    strncpy_crt(g_tzname0_5b02f4, tz, 3);
    g_tzname0_5b02f4[3] = 0;
    const char* s = tz + 3;
    const bool neg = *s == '-';
    if (neg) s++;
    int v = static_cast<int>(crt_atol_54e7b4(s)) * 0xe10;
    g_timezone_5b0268 = v;
    auto is_digit = [](char c) { return static_cast<signed char>(c) >= '0' && static_cast<signed char>(c) <= '9'; };
    while (*s == '+' || is_digit(*s)) s++;
    if (*s == ':') {
        s++;
        v = g_timezone_5b0268 + static_cast<int>(crt_atol_54e7b4(s)) * 0x3c;
        g_timezone_5b0268 = v;
        while (is_digit(*s)) s++;
        if (*s == ':') {
            s++;
            v = g_timezone_5b0268 + static_cast<int>(crt_atol_54e7b4(s));
            g_timezone_5b0268 = v;
            while (is_digit(*s)) s++;
        }
    }
    if (neg) g_timezone_5b0268 = -v;
    g_daylight_5b026c = static_cast<signed char>(*s);
    if (g_daylight_5b026c != 0) {
        strncpy_crt(g_tzname1_5b02f8, s, 3);
        g_tzname1_5b02f8[3] = 0;
    } else {
        g_tzname1_5b02f8[0] = 0;
    }
}
RE_HOOK(0x55704a, crt_init_timezone_55704a, "51 53 55 56 57 33 ed");

// Sommerzeit für die Zeit t (tm-Struktur)? Rechnet bei neuem Jahr die Umschaltpunkte über 0x557454 neu.
// FUNCTION: STTA 0x5572a8
int __cdecl crt_fn_5572a8(const int* t) {
    if (g_daylight_5b026c == 0) return 0;
    const int year = t[5];
    if (year != g_dst_start_year_5b0300 || year != g_dst_end_year_5b0310) {
        if (g_tzinfo_from_api_5cabe8 != 0) {
            const SYSTEMTIME& d = g_tzinfo_5cabf0.DaylightDate;
            if (d.wYear == 0) {
                crt_fn_557454(1, 1, year, d.wMonth, d.wDay, d.wDayOfWeek, 0, d.wHour, d.wMinute, d.wSecond,
                              d.wMilliseconds);
            } else {
                crt_fn_557454(1, 0, year, d.wMonth, 0, 0, d.wDay, d.wHour, d.wMinute, d.wSecond, d.wMilliseconds);
            }
            const SYSTEMTIME& s = g_tzinfo_5cabf0.StandardDate;
            if (s.wYear == 0) {
                crt_fn_557454(0, 1, t[5], s.wMonth, s.wDay, s.wDayOfWeek, 0, s.wHour, s.wMinute, s.wSecond,
                              s.wMilliseconds);
            } else {
                crt_fn_557454(0, 0, t[5], s.wMonth, 0, 0, s.wDay, s.wHour, s.wMinute, s.wSecond, s.wMilliseconds);
            }
        } else {
            crt_fn_557454(1, 1, year, 4, 1, 0, 0, 2, 0, 0, 0);
            crt_fn_557454(0, 1, t[5], 10, 5, 0, 0, 2, 0, 0, 0);
        }
    }
    const int start = g_dst_start_yday_5b0304;
    const int end = g_dst_end_yday_5b0314;
    const int yday = t[7];
    if (start < end) {
        if (yday < start || yday > end) return 0;
        if (yday > start && yday < end) return 1;
    } else {
        if (yday < end || yday > start) return 1;
        if (yday > end && yday < start) return 0;
    }
    const int ms = ((t[2] * 0x3c + t[1]) * 0x3c + t[0]) * 1000;
    if (yday == start) return ms >= g_dst_start_ms_5b0308 ? 1 : 0;
    return ms < g_dst_end_ms_5b0318 ? 1 : 0;
}
RE_HOOK(0x5572a8, crt_fn_5572a8, "53 56 57 33 ff 39 3d 6c 02 5b 00");

// ---- Gleitkomma-Fehler

// Fragment von 3 Byte (XOR EAX,EAX / RET): meldet "keine Behandlung" an crt_fp_error_dispatch_557b5e. Direkt
// dahinter beginnt 0x558e60, für einen 5-Byte-Hook ist kein Platz. Der einzige Aufrufer (0x557b5e) ist nachgebaut und
// ruft diesen Nachbau direkt; RE_HOOK prüft nur die Bytes (Fragment, siehe src/re/hook.cpp).
// FUNCTION: STTA 0x558e5d
int __cdecl crt_return_zero_558e5d(int*) {
    return 0;
}
RE_HOOK(0x558e5d, crt_return_zero_558e5d, "33 c0 c3");

// Fehlerart info[0] in Ausnahmeursache umsetzen, maskierte Ausnahme über 0x558c20 behandeln, sonst über 0x55896d
// auslösen; danach Steuerwort zurück und Fehlercode setzen.
// FUNCTION: STTA 0x557b5e
int __cdecl crt_fp_error_dispatch_557b5e(int op, int* info, const uint16_t* pcw) {
    uint32_t cw = *pcw;
    int cause = 0;
    switch (info[0]) {
        case 1:
        case 5:
            cause = 8;
            break;
        case 2:
            cause = 4;
            break;
        case 3:
            cause = 0x11;
            break;
        case 4:
            cause = 0x12;
            break;
        case 7:
            info[0] = 1;
            break;
        case 8:
            cause = 0x10;
            break;
        default:
            break;
    }
    if (cause != 0) {
        if (crt_handle_fp_exception_558c20(static_cast<unsigned>(cause), reinterpret_cast<double*>(info + 6), cw) ==
            0) {
            alignas(8) uint32_t rec[0x16] = {};
            if (op == 0x10 || op == 0x16 || op == 0x1d) {
                const uint32_t f = rec[0xe];
                fld_fstp_copy(reinterpret_cast<double*>(rec + 0xa), reinterpret_cast<const double*>(info + 4));
                rec[0xe] = (f & 0xffffffe3) | 3;
            } else {
                rec[0xe] &= 0xfffffffe;
            }
            crt_raise_fp_exception_55896d(rec, &cw, static_cast<uint32_t>(cause), static_cast<uint32_t>(op),
                                          reinterpret_cast<const double*>(info + 2),
                                          reinterpret_cast<double*>(info + 6));
        }
    }
    crt_fldcw_mask_558e7d(static_cast<int>(cw), 0xffff);
    if (info[0] != 8 && g_fp_flag_5b0468 == 0) {
        const int r = crt_return_zero_558e5d(info);
        if (r != 0) return r;
    }
    return crt_fn_558e37(info[0]);
}
RE_HOOK(0x557b5e, crt_fp_error_dispatch_557b5e, "55 8b ec 83 ec 58 8b 45 10");

// ---- Zeichen und Zahlen

// Führungsbyte laut Klassentabelle (Bit 4)?
// FUNCTION: STTA 0x557c2e
int __cdecl crt_is_lead_byte_557c2e(int c) {
    return crt_fn_557c3f(static_cast<uint8_t>(c), 0, 4);
}
RE_HOOK(0x557c2e, crt_is_lead_byte_557c2e, "6a 04 6a 00 ff 74 24 0c");

// FUNCTION: STTA 0x557c70
long __cdecl crt_strtol_557c70(const char* str, const char** end, unsigned base) {
    return static_cast<long>(crt_strtoxl_557c87(str, end, base, 0));
}
RE_HOOK(0x557c70, crt_strtol_557c70, "6a 00 ff 74 24 10");

// Zahl lesen: Leerraum, Vorzeichen, Basis 0 erkennt 0x/0, Ziffern und Buchstaben über toupper. flags: 1 vorzeichenlos,
// intern 2 negativ, 4 Überlauf, 8 Ziffer gelesen. Bei Überlauf Fehlercode 0x22 und Grenzwert.
// FUNCTION: STTA 0x557c87
unsigned long __cdecl crt_strtoxl_557c87(const char* str, const char** end, unsigned base, unsigned flags) {
    const uint8_t* const s = reinterpret_cast<const uint8_t*>(str);
    uint32_t acc = 0;
    uint8_t c = *s;
    const uint8_t* q = s + 1;
    for (;;) {
        const int sp = g_mb_cur_max_5ad9ec > 1 ? crt_isctype_54e73f(c, 8) : static_cast<int>(ctype16(c) & 8);
        if (sp == 0) break;
        c = *q;
        q++;
    }
    if (c == '-') {
        flags |= 2;
        c = *q;
        q++;
    } else if (c == '+') {
        c = *q;
        q++;
    }
    if (static_cast<int>(base) < 0 || base == 1 || static_cast<int>(base) > 0x24) {
        if (end != nullptr) *end = str;
        return 0;
    }
    if (base == 0) {
        if (c != '0') {
            base = 10;
        } else if (*q != 'x' && *q != 'X') {
            base = 8;
        } else {
            base = 16;
        }
    }
    if (base == 16 && c == '0' && (*q == 'x' || *q == 'X')) {
        c = q[1];
        q += 2;
    }
    const uint32_t limit = 0xffffffffu / base;
    for (;;) {
        const int uc = c;
        int digit;
        const int isdig = g_mb_cur_max_5ad9ec > 1 ? crt_isctype_54e73f(uc, 4) : static_cast<int>(ctype16(uc) & 4);
        if (isdig != 0) {
            digit = static_cast<signed char>(c) - '0';
        } else {
            const int isal =
                g_mb_cur_max_5ad9ec > 1 ? crt_isctype_54e73f(uc, 0x103) : static_cast<int>(ctype16(uc) & 0x103);
            if (isal == 0) break;
            digit = crt_toupper_558ef6(static_cast<signed char>(c)) - 0x37;
        }
        if (static_cast<uint32_t>(digit) >= base) break;
        flags |= 8;
        if (acc < limit || (acc == limit && static_cast<uint32_t>(digit) <= 0xffffffffu % base)) {
            acc = acc * base + static_cast<uint32_t>(digit);
        } else {
            flags |= 4;
        }
        c = *q;
        q++;
    }
    q--;
    if ((flags & 8) == 0) {
        if (end != nullptr) q = s;
        acc = 0;
    } else if ((flags & 4) != 0 || ((flags & 1) == 0 && (((flags & 2) != 0 && acc > 0x80000000u) ||
                                                         ((flags & 2) == 0 && acc > 0x7fffffffu)))) {
        g_dos_error_5ca9ac = 0x22;
        if (flags & 1) {
            acc = 0xffffffffu;
        } else {
            acc = 0x7fffffffu + ((flags & 2) != 0 ? 1u : 0u);
        }
    }
    if (end != nullptr) *end = reinterpret_cast<const char*>(q);
    if (flags & 2) acc = 0u - acc;
    return acc;
}
RE_HOOK(0x557c87, crt_strtoxl_557c87, "55 8b ec 83 ec 0c 53");

// ---- Heap und Dateien

// calloc: Größe auf 16 Byte runden, Small-Block-Heap je nach Modus (0x86afa4), sonst HeapAlloc mit Nullung.
// FUNCTION: STTA 0x557f18
void* __cdecl fn_557f18(size_t num, size_t size) {
    const uint32_t total = static_cast<uint32_t>(num * size);
    uint32_t sz = total;
    if (sz <= 0xffffffe0u) {
        if (sz == 0) sz = 1;
        sz = (sz + 0xf) & 0xfffffff0u;
    }
    for (;;) {
        if (sz <= 0xffffffe0u) {
            if (g_heap_mode_86afa4 == 3) {
                if (total <= g_sbh_threshold_86af9c) {
                    void* const p = crt_fn_554a7b(total);
                    if (p != nullptr) {
                        std::memset(p, 0, total);
                        return p;
                    }
                }
            } else if (g_heap_mode_86afa4 == 2) {
                if (sz <= g_heap_limit_5affac) {
                    void* const p = crt_fn_55551e(sz >> 4);
                    if (p != nullptr) {
                        std::memset(p, 0, sz);
                        return p;
                    }
                }
            }
            void* const p = HeapAlloc(g_crt_heap_86afa0, 8, sz);
            if (p != nullptr) return p;
        }
        if (g_new_mode_5cab90 == 0) return nullptr;
        if (crt_call_new_handler_5546c4(sz) == 0) return nullptr;
    }
}
RE_HOOK(0x557f18, fn_557f18, "55 8b ec 56 8b 75 08");

// Dateigröße ändern: verlängern mit Nullen (Blöcke zu 4 KB im Binärmodus), kürzen über SetEndOfFile.
// FUNCTION: STTA 0x558021
int __cdecl fn_558021(unsigned fd, long size) {
    int result = 0;
    if (fd >= g_osfile_count || (osfile_flags(fd) & 1) == 0) {
        g_dos_error_5ca9ac = 9;
        return -1;
    }
    const long pos = fn_5513ac(fd, 0, 1);
    if (pos == -1) return -1;
    const long endpos = fn_5513ac(fd, 0, 2);
    if (endpos == -1) return -1;
    long diff = size - endpos;
    if (diff > 0) {
        char buf[0x1000];
        std::memset(buf, 0, sizeof buf);
        const int oldmode = crt_setmode_558fc2(fd, 0x8000);
        for (;;) {
            const long n = diff < 0x1000 ? diff : 0x1000;
            const int w = crt_write_5515f1(fd, buf, static_cast<unsigned>(n));
            if (w == -1) {
                if (g_dos_error_5ca9b0 == 5) g_dos_error_5ca9ac = 0xd;
                result = -1;
                break;
            }
            diff -= w;
            if (diff <= 0) break;
        }
        crt_setmode_558fc2(fd, oldmode);
    } else if (diff < 0) {
        fn_5513ac(fd, size, 0);
        const BOOL ok = SetEndOfFile(reinterpret_cast<HANDLE>(static_cast<intptr_t>(crt_get_osfhandle_555e71(fd))));
        result = ok != 0 ? 0 : -1;
        if (result == -1) {
            g_dos_error_5ca9ac = 0xd;
            g_dos_error_5ca9b0 = static_cast<int>(GetLastError());
        }
    }
    fn_5513ac(fd, pos, 0);
    return result;
}
RE_HOOK(0x558021, fn_558021, "55 8b ec b8 00 10 00 00");

// ---- 12-Byte-Gleitkomma (m[0] niedrigstwertig, Exponent im Wort bei +10)

// Dezimalziffern (Werte 0 bis 9) in eine normalisierte 12-Byte-Zahl wandeln.
// FUNCTION: STTA 0x558271
void __cdecl crt_digits_to_ld12_558271(const char* digits, unsigned n, uint32_t* m) {
    uint32_t ex = 0x404e;
    m[0] = 0;
    m[1] = 0;
    m[2] = 0;
    if (n != 0) {
        unsigned count = n;
        do {
            uint32_t tmp[3] = {m[0], m[1], m[2]};
            crt_shl1_96_558216(m);
            crt_shl1_96_558216(m);
            crt_add12_5581b8(m, tmp);
            crt_shl1_96_558216(m);
            tmp[1] = 0;
            tmp[2] = 0;
            tmp[0] = static_cast<uint32_t>(static_cast<int>(static_cast<signed char>(*digits)));
            crt_add12_5581b8(m, tmp);
            digits++;
        } while (--count != 0);
    }
    while (m[2] == 0) {
        m[2] = m[1] >> 16;
        ex += 0xfff0;
        m[1] = (m[0] >> 16) | (m[1] << 16);
        m[0] <<= 16;
    }
    while ((m[2] & 0x8000) == 0) {
        crt_shl1_96_558216(m);
        ex += 0xffff;
    }
    at<uint16_t>(m, 10) = static_cast<uint16_t>(ex);
}
RE_HOOK(0x558271, crt_digits_to_ld12_558271, "55 8b ec 83 ec 10 8b 45 0c");

// 10-Byte-Zahl (lo, hi, Vorzeichen/Exponent) in höchstens 21 Dezimalziffern nach fos (Exponent, Vorzeichen, Anzahl,
// Ziffern). flags Bit 0: ndigits zählt ab dem Komma. Rückgabe 1, bei INF/NAN 0 mit Text "1#...".
// FUNCTION: STTA 0x558338
int __cdecl crt_ld12_to_digits_558338(uint32_t lo, uint32_t hi, uint32_t expw, int ndigits, int flags, uint8_t* fos) {
    alignas(4) const uint8_t tenth[12] = {0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xcc, 0xfb, 0x3f};
    const uint32_t sign = expw & 0x8000;
    const uint32_t ex = expw & 0x7fff;
    fos[2] = sign != 0 ? '-' : ' ';
    auto zero = [fos]() {
        at<int16_t>(fos, 0) = 0;
        fos[2] = ' ';
        fos[3] = 1;
        fos[4] = '0';
        fos[5] = 0;
        return 1;
    };
    if (ex == 0 && hi == 0 && lo == 0) return zero();
    if (ex == 0x7fff) {
        at<int16_t>(fos, 0) = 1;
        const char* text;
        uint8_t len;
        if ((hi == 0x80000000u && lo == 0) || (hi & 0x40000000u) != 0) {
            if (sign != 0 && hi == 0xc0000000u) {
                if (lo != 0) {
                    text = reinterpret_cast<const char*>(0x55cf68);  // "1#QNAN"
                    len = 6;
                } else {
                    text = reinterpret_cast<const char*>(0x55cf78);  // "1#IND"
                    len = 5;
                }
            } else if (hi == 0x80000000u && lo == 0) {
                text = reinterpret_cast<const char*>(0x55cf70);  // "1#INF"
                len = 5;
            } else {
                text = reinterpret_cast<const char*>(0x55cf68);
                len = 6;
            }
        } else {
            text = reinterpret_cast<const char*>(0x55cf80);  // "1#SNAN"
            len = 6;
        }
        crt_strcpy_555b80(reinterpret_cast<char*>(fos + 4), text);
        fos[3] = len;
        return 0;
    }
    alignas(4) uint8_t ld[12];
    at<uint16_t>(ld, 0) = 0;
    at<uint32_t>(ld, 2) = lo;
    at<uint32_t>(ld, 6) = hi;
    at<uint16_t>(ld, 10) = static_cast<uint16_t>(ex);
    // Schätzung des Zehnerexponenten aus dem Zweierexponenten
    const uint32_t est = ((ex >> 8) + (hi >> 24) * 2) * 0x4d + ex * 0x4d10 + 0xecbced0cu;
    int dec = static_cast<int32_t>(est) >> 16;
    crt_ld12_mul_pow10_5588f1(ld, -static_cast<int>(static_cast<int16_t>(dec)), 1);
    if (at<uint16_t>(ld, 10) >= 0x3fff) {
        dec++;
        crt_ld12_mul_5586d1(ld, tenth);
    }
    at<int16_t>(fos, 0) = static_cast<int16_t>(dec);
    int nd = ndigits;
    if (flags & 1) {
        nd = ndigits + static_cast<int16_t>(dec);
        if (nd <= 0) return zero();
    }
    if (nd > 0x15) nd = 0x15;
    int shift = static_cast<int>(at<uint16_t>(ld, 10)) - 0x3ffe;
    at<uint16_t>(ld, 10) = 0;
    for (int i = 0; i < 8; i++) crt_shl1_96_558216(reinterpret_cast<uint32_t*>(ld));
    if (shift < 0) {
        int k = (-shift) & 0xff;
        for (; k != 0; k--) crt_shr1_96_558244(reinterpret_cast<uint32_t*>(ld));
    }
    char* const start = reinterpret_cast<char*>(fos + 4);
    char* p = start;
    int count = nd + 1;
    if (count > 0) {
        do {
            uint32_t tmp[3];
            std::memcpy(tmp, ld, sizeof tmp);
            crt_shl1_96_558216(reinterpret_cast<uint32_t*>(ld));
            crt_shl1_96_558216(reinterpret_cast<uint32_t*>(ld));
            crt_add12_5581b8(reinterpret_cast<uint32_t*>(ld), tmp);
            crt_shl1_96_558216(reinterpret_cast<uint32_t*>(ld));
            const uint8_t d = ld[11];
            ld[11] = 0;
            *p = static_cast<char>(d + '0');
            p++;
        } while (--count != 0);
    }
    char* q = p - 2;
    if (static_cast<signed char>(p[-1]) >= '5') {
        for (;;) {
            if (q < start) {
                q++;
                at<int16_t>(fos, 0)++;
                break;
            }
            if (*q != '9') break;
            *q = '0';
            q--;
        }
        (*q)++;
    } else {
        for (;;) {
            if (q < start) return zero();
            if (*q != '0') break;
            q--;
        }
    }
    const uint8_t n = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(q) - reinterpret_cast<uintptr_t>(fos) - 3);
    fos[3] = n;
    fos[4 + static_cast<signed char>(n)] = 0;
    return 1;
}
RE_HOOK(0x558338, crt_ld12_to_digits_558338, "55 8b ec 83 ec 1c 8b 45 10");

// ---- Umgebung

// FUNCTION: STTA 0x558654
char* __cdecl crt_getenv_558654(const char* name) {
    if (g_env_flag_86b2e4 == 0) return nullptr;
    char** env = g_environ_5ca9d4;
    if (env == nullptr) {
        if (g_wenviron_5ca9dc == nullptr) return nullptr;
        if (crt_wenv_to_env_559077() != 0) return nullptr;
        env = g_environ_5ca9d4;
        if (env == nullptr) return nullptr;
    }
    if (name == nullptr) return nullptr;
    const size_t len = std::strlen(name);
    for (; *env != nullptr; env++) {
        if (std::strlen(*env) > len && (*env)[len] == '=' &&
            mbsnbicoll_559038(reinterpret_cast<const unsigned char*>(*env),
                              reinterpret_cast<const unsigned char*>(name), len) == 0) {
            return *env + len + 1;
        }
    }
    return nullptr;
}
RE_HOOK(0x558654, crt_getenv_558654, "83 3d e4 b2 86 00 00");

// ---- 12-Byte-Gleitkomma: Multiplikation

// a *= b mit Rundung (halb gerade über das untere Wort), Über-/Unterlauf auf Unendlich bzw. Null.
// Teilprodukte wie im Original in einen 12-Byte-Puffer, dessen Übertrag beim letzten Teilprodukt in den Zähler der
// inneren Schleife fällt (frame[12..15], im Original ebp-0x18 direkt hinter dem Puffer ebp-0x24).
// FUNCTION: STTA 0x5586d1
void __cdecl crt_ld12_mul_5586d1(uint8_t* a, const uint8_t* b) {
    alignas(4) uint8_t frame[16] = {};
    int sticky = 0;
    const uint32_t ea0 = at<uint16_t>(a, 10);
    const uint32_t eb0 = at<uint16_t>(b, 10);
    const uint32_t sign = (ea0 ^ eb0) & 0x8000;
    const uint32_t ea = ea0 & 0x7fff;
    const uint32_t eb = eb0 & 0x7fff;
    uint32_t e = eb + ea;
    auto overflow = [a, sign]() {
        at<uint32_t>(a, 4) = 0;
        at<uint32_t>(a, 0) = 0;
        at<uint32_t>(a, 8) = (sign != 0 ? 0x80000000u : 0u) + 0x7fff8000u;
    };
    auto clear = [a]() {
        at<uint32_t>(a, 8) = 0;
        at<uint32_t>(a, 4) = 0;
        at<uint32_t>(a, 0) = 0;
    };
    if (ea >= 0x7fff || eb >= 0x7fff || (e & 0xffff) > 0xbffd) {
        overflow();
        return;
    }
    if ((e & 0xffff) <= 0x3fbf) {
        clear();
        return;
    }
    if (ea == 0) {
        e++;
        if ((at<uint32_t>(a, 8) & 0x7fffffffu) == 0 && at<uint32_t>(a, 4) == 0 && at<uint32_t>(a, 0) == 0) {
            at<uint16_t>(a, 10) = 0;
            return;
        }
    }
    if (eb == 0) {
        e++;
        if ((at<uint32_t>(b, 8) & 0x7fffffffu) == 0 && at<uint32_t>(b, 4) == 0 && at<uint32_t>(b, 0) == 0) {
            clear();
            return;
        }
    }
    for (int i = 0, outer = 5; outer > 0; i++, outer--) {
        uint8_t* const acc = frame + 4 + 2 * i;
        const uint8_t* pa = a + 2 * i;
        const uint8_t* pb = b + 8;
        at<int>(frame, 12) = outer;
        do {
            const uint32_t prod = static_cast<uint32_t>(at<uint16_t>(pa, 0)) * at<uint16_t>(pb, 0);
            uint32_t* const tgt = reinterpret_cast<uint32_t*>(acc - 4);
            if (crt_add_carry_558197(*tgt, prod, tgt) != 0) at<uint16_t>(acc, 0)++;
            pa += 2;
            pb -= 2;
        } while (--at<int>(frame, 12) != 0);
    }
    e += 0xc002;
    bool normalized = false;
    if (static_cast<int16_t>(e) > 0) {
        do {
            if (frame[11] & 0x80) break;
            crt_shl1_96_558216(reinterpret_cast<uint32_t*>(frame));
            e += 0xffff;
        } while (static_cast<int16_t>(e) > 0);
        normalized = static_cast<int16_t>(e) > 0;
    }
    if (!normalized) {
        e += 0xffff;
        if (static_cast<int16_t>(e) < 0) {
            const int cnt = -static_cast<int>(static_cast<int16_t>(e));
            e += static_cast<uint32_t>(cnt);
            int k = cnt;
            do {
                if (frame[0] & 1) sticky++;
                crt_shr1_96_558244(reinterpret_cast<uint32_t*>(frame));
            } while (--k != 0);
            if (sticky != 0) frame[0] |= 1;
        }
    }
    if (at<uint16_t>(frame, 0) > 0x8000 || (at<uint32_t>(frame, 0) & 0x1ffff) == 0x18000) {
        if (at<int32_t>(frame, 2) == -1) {
            at<uint32_t>(frame, 2) = 0;
            if (at<int32_t>(frame, 6) == -1) {
                at<uint32_t>(frame, 6) = 0;
                if (at<uint16_t>(frame, 10) == 0xffff) {
                    e++;
                    at<uint16_t>(frame, 10) = 0x8000;
                } else {
                    at<uint16_t>(frame, 10)++;
                }
            } else {
                at<uint32_t>(frame, 6)++;
            }
        } else {
            at<uint32_t>(frame, 2)++;
        }
    }
    if ((e & 0xffff) >= 0x7fff) {
        overflow();
        return;
    }
    at<uint16_t>(a, 0) = at<uint16_t>(frame, 2);
    at<uint32_t>(a, 2) = at<uint32_t>(frame, 4);
    at<uint32_t>(a, 6) = at<uint32_t>(frame, 8);
    at<uint16_t>(a, 10) = static_cast<uint16_t>(e | sign);
}
RE_HOOK(0x5586d1, crt_ld12_mul_5586d1, "55 8b ec 83 ec 24 53");

// ld *= 10^pow über die Tabellen 0x5b047c (positiv) und 0x5b05dc (negativ), je Achtergruppe 0x54 Byte.
// keep_low == 0: unteres Wort vorher löschen.
// FUNCTION: STTA 0x5588f1
void __cdecl crt_ld12_mul_pow10_5588f1(uint8_t* ld, int pow, int keep_low) {
    uintptr_t table = 0x5b0428;
    if (pow == 0) return;
    if (pow < 0) {
        pow = -pow;
        table = 0x5b0588;
    }
    if (keep_low == 0) at<uint16_t>(ld, 0) = 0;
    while (pow != 0) {
        table += 0x54;
        const int k = pow & 7;
        pow >>= 3;
        if (k != 0) {
            const uint8_t* f = reinterpret_cast<const uint8_t*>(table + k * 12);
            alignas(4) uint8_t tmp[12];
            if (at<uint16_t>(f, 0) >= 0x8000) {
                std::memcpy(tmp, f, sizeof tmp);
                at<uint32_t>(tmp, 2)--;
                f = tmp;
            }
            crt_ld12_mul_5586d1(ld, f);
        }
    }
}
RE_HOOK(0x5588f1, crt_ld12_mul_pow10_5588f1, "55 8b ec 83 ec 0c 53");

// ---- Gleitkomma-Ausnahmen

// Füllt den Ausnahmesatz rec (Ursache, Freigabe aus dem Steuerwort, Status, Rundung, Genauigkeit, Operation, Operand,
// Ergebnis) und löst die passende Ausnahme 0xc000008e bis 0xc0000093 aus; danach Steuerwort und Ergebnis aus rec.
// FUNCTION: STTA 0x55896d
uint32_t* __cdecl crt_raise_fp_exception_55896d(uint32_t* rec, uint32_t* pcw, uint32_t cause, uint32_t op,
                                                const double* op1, double* res) {
    rec[1] = 0;
    rec[2] = 0;
    rec[3] = 0;
    uint32_t code = cause;
    const uint8_t c = static_cast<uint8_t>(cause);
    if (c & 0x10) {
        code = 0xc000008f;
        rec[1] |= 1;
    }
    if (c & 2) {
        code = 0xc0000093;
        rec[1] |= 2;
    }
    if (c & 1) {
        code = 0xc0000091;
        rec[1] |= 4;
    }
    if (c & 4) {
        code = 0xc000008e;
        rec[1] |= 8;
    }
    if (c & 8) {
        code = 0xc0000090;
        rec[1] |= 0x10;
    }
    rec[2] = ((~*pcw & 1) << 4) | (rec[2] & 0xffffffef);
    rec[2] = ((~*pcw & 4) << 1) | (rec[2] & 0xfffffff7);
    rec[2] = ((~*pcw >> 1) & 4) | (rec[2] & 0xfffffffb);
    rec[2] = ((~*pcw >> 3) & 2) | (rec[2] & 0xfffffffd);
    rec[2] = ((~*pcw >> 5) & 1) | (rec[2] & 0xfffffffe);
    const uint8_t st = static_cast<uint8_t>(crt_fstsw_558e60());
    if (st & 1) rec[3] |= 0x10;
    if (st & 4) rec[3] |= 8;
    if (st & 8) rec[3] |= 4;
    if (st & 0x10) rec[3] |= 2;
    if (st & 0x20) rec[3] |= 1;
    switch (*pcw & 0xc00) {
        case 0:
            rec[0] &= 0xfffffffc;
            break;
        case 0x400:
            rec[0] = (rec[0] & 0xfffffffd) | 1;
            break;
        case 0x800:
            rec[0] = (rec[0] & 0xfffffffe) | 2;
            break;
        case 0xc00:
            rec[0] |= 3;
            break;
        default:
            break;
    }
    switch (*pcw & 0x300) {
        case 0:
            rec[0] = (rec[0] & 0xffffffeb) | 8;
            break;
        case 0x200:
            rec[0] = (rec[0] & 0xffffffe7) | 4;
            break;
        case 0x300:
            rec[0] &= 0xffffffe3;
            break;
        default:
            break;
    }
    rec[0] = ((op & 0xfff) << 5) | (rec[0] & 0xfffe001f);
    rec[8] |= 1;
    rec[8] = (rec[8] & 0xffffffe3) | 2;
    fld_fstp_copy(reinterpret_cast<double*>(rec + 4), op1);
    rec[0x14] |= 1;
    rec[0x14] = (rec[0x14] & 0xffffffe3) | 2;
    fld_fstp_copy(reinterpret_cast<double*>(rec + 0x10), res);
    crt_fnstsw_fnclex_558e6e();
    ULONG_PTR arg = reinterpret_cast<ULONG_PTR>(rec);
    RaiseException(code, 0, 1, &arg);
    if (rec[2] & 0x10) *pcw &= 0xfffffffe;
    if (rec[2] & 8) *pcw &= 0xfffffffb;
    if (rec[2] & 4) *pcw &= 0xfffffff7;
    if (rec[2] & 2) *pcw &= 0xffffffef;
    if (rec[2] & 1) *pcw &= 0xffffffdf;
    switch (rec[0] & 3) {
        case 0:
            *pcw &= 0xfffff3ff;
            break;
        case 1:
            *pcw = (*pcw & 0xfffff7ff) | 0x400;
            break;
        case 2:
            *pcw = (*pcw & 0xfffffbff) | 0x800;
            break;
        default:
            *pcw |= 0xc00;
            break;
    }
    // Genauigkeit: das Original löscht hier mit 0xfffff3ff (Rundungsbits), nicht mit 0xfffffcff.
    switch ((rec[0] >> 2) & 7) {
        case 0:
            *pcw = (*pcw & 0xfffff3ff) | 0x300;
            break;
        case 1:
            *pcw = (*pcw & 0xfffff3ff) | 0x200;
            break;
        case 2:
            *pcw &= 0xfffff3ff;
            break;
        default:
            break;
    }
    fld_fstp_copy(res, reinterpret_cast<const double*>(rec + 0x10));
    return rec;
}
RE_HOOK(0x55896d, crt_raise_fp_exception_55896d, "55 8b ec 8b 4d 08 33 c0");

// Maskierte Gleitkomma-Ausnahmen behandeln: Ersatzwert je Rundungsart bei Überlauf, Entnormalisieren bei Unterlauf,
// Statusbits über 0x558ea0 setzen. Rückgabe 1, wenn alle Ursachen behandelt sind. Originalbefehle (x87-Vergleiche
// mit NaN-Verhalten und Statuswort bleiben gleich).
// FUNCTION: STTA 0x558c20
__declspec(naked) int __cdecl crt_handle_fp_exception_558c20(unsigned, double*, unsigned) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0xc
        mov eax, dword ptr [ebp + 8]
        push ebx
        push edi
        mov edi, eax
        and edi, 0x1f
        push 1
        test al, 8
        pop ebx
        jz Lc4b
        test byte ptr [ebp + 0x10], bl
        jz Lc4b
        push ebx
        mov eax, 0x558ea0
        call eax
        pop ecx
        and edi, 0xfffffff7
        jmp Le15
    Lc4b:
        test al, 4
        jz Lc65
        test byte ptr [ebp + 0x10], 4
        jz Lc65
        push 4
        mov eax, 0x558ea0
        call eax
        pop ecx
        and edi, 0xfffffffb
        jmp Le15
    Lc65:
        test bl, al
        jz Ld3f
        test byte ptr [ebp + 0x10], 8
        jz Ld3f
        push 8
        mov eax, 0x558ea0
        call eax
        pop ecx
        mov eax, 0xc00
        mov ecx, dword ptr [ebp + 0x10]
        and ecx, eax
        jz Ld17
        cmp ecx, 0x400
        jz Lcef
        cmp ecx, 0x800
        jz Lcc7
        cmp ecx, eax
        jnz Ld37
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        fcomp qword ptr ds:[0x0055c590]
        fld qword ptr ds:[0x005b0758]
        fnstsw ax
        sahf
        ja Lcbf
        fchs
    Lcbf:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        jmp Ld35
    Lcc7:
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        fcomp qword ptr ds:[0x0055c590]
        fnstsw ax
        sahf
        jbe Lcdf
        fld qword ptr ds:[0x005b0748]
        jmp Lce7
    Lcdf:
        fld qword ptr ds:[0x005b0758]
        fchs
    Lce7:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        jmp Ld35
    Lcef:
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        fcomp qword ptr ds:[0x0055c590]
        fnstsw ax
        sahf
        jbe Ld07
        fld qword ptr ds:[0x005b0758]
        jmp Ld0f
    Ld07:
        fld qword ptr ds:[0x005b0748]
        fchs
    Ld0f:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        jmp Ld35
    Ld17:
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        fcomp qword ptr ds:[0x0055c590]
        fld qword ptr ds:[0x005b0748]
        fnstsw ax
        sahf
        ja Ld2f
        fchs
    Ld2f:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
    Ld35:
        fstp qword ptr [ecx]
    Ld37:
        and edi, 0xfffffffe
        jmp Le15
    Ld3f:
        test al, 2
        jz Le15
        test byte ptr [ebp + 0x10], 0x10
        jz Le15
        push esi
        xor esi, esi
        test al, 0x10
        jz Ld5a
        mov esi, ebx
    Ld5a:
        mov eax, dword ptr [ebp + 0xc]
        fld qword ptr [eax]
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        fcomp qword ptr ds:[0x0055c590]
        fnstsw ax
        sahf
        jz Le03
        fld qword ptr [ebp - 0xc]
        lea eax, [ebp - 4]
        push eax
        push ecx
        push ecx
        fstp qword ptr [esp]
        mov eax, 0x55910e
        call eax
        mov eax, dword ptr [ebp - 4]
        add esp, 0xc
        fstp qword ptr [ebp - 0xc]
        lea ecx, [eax - 0x600]
        cmp ecx, 0xfffffbce
        jge Lda5
        fldz
        mov esi, ebx
        fstp qword ptr [ebp - 0xc]
        jmp Ldf9
    Lda5:
        fld qword ptr [ebp - 0xc]
        fcomp qword ptr ds:[0x0055c590]
        fnstsw ax
        sahf
        jnc Ldb7
        mov edx, ebx
        jmp Ldb9
    Ldb7:
        xor edx, edx
    Ldb9:
        mov al, byte ptr [ebp - 6]
        and eax, 0xf
        or al, 0x10
        mov word ptr [ebp - 6], ax
        mov eax, 0xfffffc03
        cmp ecx, eax
        jge Lded
        sub eax, ecx
    Ldd0:
        test byte ptr [ebp - 0xc], bl
        jz Lddb
        test esi, esi
        jnz Lddb
        mov esi, ebx
    Lddb:
        shr dword ptr [ebp - 0xc], 1
        test byte ptr [ebp - 8], bl
        jz Lde7
        or byte ptr [ebp - 9], 0x80
    Lde7:
        shr dword ptr [ebp - 8], 1
        dec eax
        jnz Ldd0
    Lded:
        test edx, edx
        jz Ldf9
        fld qword ptr [ebp - 0xc]
        fchs
        fstp qword ptr [ebp - 0xc]
    Ldf9:
        fld qword ptr [ebp - 0xc]
        mov eax, dword ptr [ebp + 0xc]
        fstp qword ptr [eax]
        jmp Le05
    Le03:
        mov esi, ebx
    Le05:
        test esi, esi
        pop esi
        jz Le12
        push 0x10
        mov eax, 0x558ea0
        call eax
        pop ecx
    Le12:
        and edi, 0xfffffffd
    Le15:
        test byte ptr [ebp + 8], 0x10
        jz Le2c
        test byte ptr [ebp + 0x10], 0x20
        jz Le2c
        push 0x20
        mov eax, 0x558ea0
        call eax
        pop ecx
        and edi, 0xffffffef
    Le2c:
        xor eax, eax
        test edi, edi
        pop edi
        pop ebx
        setz al
        leave
        ret
    }
}
RE_HOOK(0x558c20, crt_handle_fp_exception_558c20, "55 8b ec 83 ec 0c 8b 45 08");

// ---- Zeichen

// toupper: ohne Gebietsschema a bis z, sonst über LCMapString (0x200) mit Doppelbyte-Zeichen.
// FUNCTION: STTA 0x558ef6
int __cdecl crt_toupper_558ef6(int c) {
    if (g_mb_active_5caa48 == 0) {
        if (c >= 0x61 && c <= 0x7a) return c - 0x20;
        return c;
    }
    if (c < 0x100) {
        const int low = g_mb_cur_max_5ad9ec > 1 ? crt_isctype_54e73f(c, 2) : (g_lead_table_5ad7e0[c * 2] & 2);
        if (low == 0) return c;
    }
    uint8_t buf[4];
    std::memcpy(buf, &c, sizeof buf);
    const uint8_t hi = static_cast<uint8_t>(c >> 8);
    int len;
    if (g_lead_table_5ad7e0[hi * 2 + 1] & 0x80) {
        buf[2] = 0;
        buf[0] = hi;
        buf[1] = static_cast<uint8_t>(c);
        len = 2;
    } else {
        buf[1] = 0;
        buf[0] = static_cast<uint8_t>(c);
        len = 1;
    }
    uint8_t out[4] = {};
    const int r = fn_55323b(g_mb_active_5caa48, 0x200, reinterpret_cast<const char*>(buf), len,
                            reinterpret_cast<char*>(out), 3, 0, 1);
    if (r == 0) return c;
    if (r == 1) return out[0];
    return (out[1] << 8) | out[0];
}
RE_HOOK(0x558ef6, crt_toupper_558ef6, "55 8b ec 51 83 3d 48 aa 5c 00 00");

// ---- Umgebung

// Breite Umgebung (0x5ca9dc) Eintrag für Eintrag umwandeln (Codepage 1) und über 0x55944c eintragen.
// FUNCTION: STTA 0x559077
int __cdecl crt_wenv_to_env_559077() {
    wchar_t** it = g_wenviron_5ca9dc;
    while (*it != nullptr) {
        const int n = WideCharToMultiByte(1, 0, *it, -1, nullptr, 0, nullptr, nullptr);
        if (n == 0) return -1;
        char* const buf = static_cast<char*>(crt_malloc(static_cast<size_t>(n)));
        if (buf == nullptr) return -1;
        if (WideCharToMultiByte(1, 0, *it, -1, buf, n, nullptr, nullptr) == 0) return -1;
        crt_setenv_55944c(buf, 0);
        it++;
    }
    return 0;
}
RE_HOOK(0x559077, crt_wenv_to_env_559077, "51 53 55 56 8b 35 dc a9 5c 00");

// Zerlegt x in Mantisse (Rückgabe in ST0, über 0x5590e5) und Exponent (*expo), auch für nicht normalisierte Werte.
// Originalbefehle wegen x87-Vergleich und Rückgabe in ST0.
// FUNCTION: STTA 0x55910e
__declspec(naked) double __cdecl crt_split_exponent_55910e(double, int*) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        fld qword ptr [ebp + 8]
        fcomp qword ptr ds:[0x0055c590]
        push esi
        fnstsw ax
        sahf
        jnz L12e
        fldz
        xor esi, esi
        fstp qword ptr [ebp - 8]
        jmp L1c4
    L12e:
        xor ecx, ecx
        test word ptr [ebp + 0xe], 0x7ff0
        jnz L19d
        test dword ptr [ebp + 0xc], 0xfffff
        jnz L146
        cmp dword ptr [ebp + 8], ecx
        jz L19d
    L146:
        fld qword ptr [ebp + 8]
        fcomp qword ptr ds:[0x0055c590]
        mov esi, 0xfffffc03
        fnstsw ax
        sahf
        jnc L15e
        push 1
        pop eax
        jmp L160
    L15e:
        xor eax, eax
    L160:
        test byte ptr [ebp + 0xe], 0x10
        jnz L179
        shl dword ptr [ebp + 0xc], 1
        test byte ptr [ebp + 0xb], 0x80
        jz L173
        or dword ptr [ebp + 0xc], 1
    L173:
        shl dword ptr [ebp + 8], 1
        dec esi
        jmp L160
    L179:
        and word ptr [ebp + 0xe], 0xffef
        cmp eax, ecx
        jz L187
        or byte ptr [ebp + 0xf], 0x80
    L187:
        fld qword ptr [ebp + 8]
        push ecx
        push ecx
        push ecx
        fstp qword ptr [esp]
        mov eax, 0x5590e5
        call eax
        fstp qword ptr [ebp - 8]
        add esp, 0xc
        jmp L1c4
    L19d:
        fld qword ptr [ebp + 8]
        push ecx
        push ecx
        push ecx
        fstp qword ptr [esp]
        mov eax, 0x5590e5
        call eax
        mov eax, dword ptr [ebp + 0xe]
        add esp, 0xc
        fstp qword ptr [ebp - 8]
        shr eax, 4
        and ax, 0x7ff
        movsx esi, ax
        sub esi, 0x3fe
    L1c4:
        mov eax, dword ptr [ebp + 0x10]
        fld qword ptr [ebp - 8]
        mov dword ptr [eax], esi
        pop esi
        leave
        ret
    }
}
RE_HOOK(0x55910e, crt_split_exponent_55910e, "55 8b ec 51 51 dd 45 08");

// "NAME=WERT" in die Umgebung eintragen, "NAME=" entfernt. update_os: auch SetEnvironmentVariableA.
// Rückgabe 0 oder -1.
// FUNCTION: STTA 0x55944c
int __cdecl crt_setenv_55944c(char* s, int update_os) {
    if (s == nullptr) return -1;
    char* const eq = crt_mbschr_556493(s, '=');
    if (eq == nullptr || eq == s) return -1;
    const bool remove = eq[1] == 0;
    char** env = g_environ_5ca9d4;
    if (env == g_environ_initial_5ca9d8) {
        env = crt_copy_environ_55962b(env);
        g_environ_5ca9d4 = env;
    }
    if (env == nullptr) {
        if (update_os != 0 && g_wenviron_5ca9dc != nullptr) {
            if (crt_wenv_to_env_559077() != 0) return -1;
        } else {
            if (remove) return 0;
            g_environ_5ca9d4 = static_cast<char**>(crt_malloc(4));
            if (g_environ_5ca9d4 == nullptr) return -1;
            *g_environ_5ca9d4 = nullptr;
            if (g_wenviron_5ca9dc == nullptr) {
                g_wenviron_5ca9dc = static_cast<wchar_t**>(crt_malloc(4));
                if (g_wenviron_5ca9dc == nullptr) return -1;
                *g_wenviron_5ca9dc = nullptr;
            }
        }
    }
    const size_t len = static_cast<size_t>(eq - s);
    char** const base = g_environ_5ca9d4;
    int idx = crt_fn_5595d3(reinterpret_cast<const unsigned char*>(s), len);
    if (idx >= 0 && *base != nullptr) {
        if (remove) {
            char** it = base + idx;
            fn_54ed2b(*it);
            while (*it != nullptr) {
                *it = it[1];
                idx++;
                it++;
            }
            char** const r = static_cast<char**>(crt_realloc_559692(base, static_cast<size_t>(idx) << 2));
            if (r != nullptr) g_environ_5ca9d4 = r;
        } else {
            base[idx] = s;
        }
    } else {
        if (remove) return 0;
        if (idx < 0) idx = -idx;
        char** const r = static_cast<char**>(crt_realloc_559692(base, static_cast<size_t>(idx) * 4 + 8));
        if (r == nullptr) return -1;
        r[idx] = s;
        r[idx + 1] = nullptr;
        g_environ_5ca9d4 = r;
    }
    if (update_os != 0) {
        char* const buf = static_cast<char*>(crt_malloc(std::strlen(s) + 2));
        if (buf != nullptr) {
            crt_strcpy_555b80(buf, s);
            char* v = buf + (eq - s);
            *v = 0;
            v++;
            SetEnvironmentVariableA(buf, remove ? nullptr : v);
            fn_54ed2b(buf);
        }
    }
    return 0;
}
RE_HOOK(0x55944c, crt_setenv_55944c, "55 8b ec 51 51 53 56 57");

// Umgebungstabelle mit kopierten Einträgen duplizieren (bei fehlendem Speicher Abbruch über 0x54ec30 mit 9).
// FUNCTION: STTA 0x55962b
char** __cdecl crt_copy_environ_55962b(char** env) {
    if (env == nullptr) return nullptr;
    int n = 0;
    while (env[n] != nullptr) n++;
    char** const out = static_cast<char**>(crt_malloc(static_cast<size_t>(n) * 4 + 4));
    if (out == nullptr) crt_amsg_exit_54ec30(9);
    char** o = out;
    for (char** p = env; *p != nullptr; p++) {
        *o = crt_strdup_559932(*p);
        o++;
    }
    *o = nullptr;
    return out;
}
RE_HOOK(0x55962b, crt_copy_environ_55962b, "57 8b 7c 24 08 33 c9");

// FUNCTION: STTA 0x559932
char* __cdecl crt_strdup_559932(const char* s) {
    if (s == nullptr) return nullptr;
    char* const p = static_cast<char*>(crt_malloc(std::strlen(s) + 1));
    if (p == nullptr) return nullptr;
    return crt_strcpy_555b80(p, s);
}
RE_HOOK(0x559932, crt_strdup_559932, "56 8b 74 24 08 85 f6");

// ---- Import-Thunk

// Springt über den IAT-Eintrag 0x55c024 nach DINPUT.dll!DirectInputCreateEx.
// FUNCTION: STTA 0x559966
__declspec(naked) HRESULT __stdcall dinput_create_ex(HINSTANCE, DWORD, const void*, void**, void*) {
    __asm { jmp dword ptr ds:[0x0055c024] }
}
RE_HOOK(0x559966, dinput_create_ex, "ff 25 24 c0 55 00");

// ---- Zeichenketten

// Vergleich ohne Groß-/Kleinschreibung über höchstens n Zeichen (ohne Gebietsschema A bis Z, sonst über 0x54e2c2).
// Wie im Original bleiben die oberen Bits der Kleinschreibung im nächsten Durchlauf stehen.
// FUNCTION: STTA 0x55ba20
int __cdecl fn_55ba20(const char* s1, const char* s2, int n) {
    if (n == 0) return 0;
    const uint8_t* p = reinterpret_cast<const uint8_t*>(s1);
    const uint8_t* q = reinterpret_cast<const uint8_t*>(s2);
    uint32_t cnt = static_cast<uint32_t>(n);
    if (g_mb_active_5caa48 == 0) {
        uint8_t a;
        uint8_t b;
        for (;;) {
            a = *p;
            b = *q;
            if (a == 0 || b == 0) break;
            p++;
            q++;
            if (a >= 'A' && a <= 'Z') a = static_cast<uint8_t>(a + 0x20);
            if (b >= 'A' && b <= 'Z') b = static_cast<uint8_t>(b + 0x20);
            if (a != b) return a < b ? -1 : 1;
            if (--cnt == 0) break;
        }
        if (a == b) return 0;
        return a < b ? -1 : 1;
    }
    uint32_t a = 0;
    uint32_t b = 0;
    for (;;) {
        a = (a & 0xffffff00u) | *p;
        b = (b & 0xffffff00u) | *q;
        if (a == 0 || b == 0) break;
        p++;
        q++;
        b = static_cast<uint32_t>(fn_54e2c2(static_cast<int>(b)));
        a = static_cast<uint32_t>(fn_54e2c2(static_cast<int>(a)));
        if (a != b) return a < b ? -1 : 1;
        if (--cnt == 0) break;
    }
    if (a == b) return 0;
    return a < b ? -1 : 1;
}
RE_HOOK(0x55ba20, fn_55ba20, "55 8b ec 57 56 53 8b 4d 10");

// Kleinschreibung an Ort und Stelle (ohne Gebietsschema A bis Z, sonst LCMapString 0x100 über einen Puffer).
// FUNCTION: STTA 0x55bacd
char* __cdecl fn_55bacd(char* s) {
    if (g_mb_active_5caa48 == 0) {
        if (*s != 0) {
            char* p = s;
            do {
                const char c = *p;
                if (static_cast<signed char>(c) >= 'A' && static_cast<signed char>(c) <= 'Z')
                    *p = static_cast<char>(c + 0x20);
                p++;
            } while (*p != 0);
        }
        return s;
    }
    char* buf = nullptr;
    const int n = fn_55323b(g_mb_active_5caa48, 0x100, s, -1, nullptr, 0, 0, 1);
    if (n != 0) {
        buf = static_cast<char*>(crt_malloc(static_cast<size_t>(n)));
        if (buf != nullptr && fn_55323b(g_mb_active_5caa48, 0x100, s, -1, buf, n, 0, 1) != 0) {
            crt_strcpy_555b80(s, buf);
        }
    }
    fn_54ed2b(buf);
    return s;
}
RE_HOOK(0x55bacd, fn_55bacd, "55 8b ec 51 a1 48 aa 5c 00");
