// CRT-Funktionen der Exe aus 0x556000 bis 0x55ffff, nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse>.
// Enthalten: 96-Bit-Schiebehilfen und Null-Tests der Gleitkomma-Umwandlung, x87-Status und -Steuerwort, Umrechnung
// Doppel- nach Erweiterungsformat, Zeichenumwandlung (wctomb, mbtowc), mbcs-strrchr, setmode, gmtime, Datumsberechnung
// der Zeitzone, MessageBox-Zugriff, Suche in der Umgebung, Abbruch mit Laufzeitfehler 2, x87-Ausnahmen auslösen.
// 0x558e5d (3-Byte-Fragment) steht in crt_55c_w151.cpp, realloc 0x559692 und __CallSettingFrame@12 0x55bbf0 seit
// Welle X (#3174) in crt_rest_4.cpp.
#include "re.h"

#include <windows.h>

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace {

int& g_dos_error_5ca9ac = re::global<int>(0x5ca9ac);
int& g_codepage_5caa58 = re::global<int>(0x5caa58);
int& g_mb_codepage_flag = re::global<int>(0x86afbc);  // ungleich 0: Doppelbyte-Zeichensatz
uint8_t& g_ctype_table_86b0c0 =
    re::global<uint8_t>(0x86b0c0);  // Zeichenklassen, Index Zeichen + 1, Bit 2 = Führungsbyte
uintptr_t* const g_osfile_table = reinterpret_cast<uintptr_t*>(0x86b1e0);
unsigned& g_osfile_count = re::global<unsigned>(0x86b2e0);

int& g_mb_active_5caa48 = re::global<int>(0x5caa48);
int& g_mb_cur_max_5ad9ec = re::global<int>(0x5ad9ec);
uint8_t*& g_lead_table_5ad7e0 =
    re::global<uint8_t*>(0x5ad7e0);  // 2 Byte je Zeichen, Bit 0x80 im zweiten = Führungsbyte
const uint16_t* const g_ctype16_5ad7ea = &re::global<uint16_t>(0x5ad7ea);
char**& g_environ_5ca9d4 = re::global<char**>(0x5ca9d4);

void*& g_messagebox_5caccc = re::global<void*>(0x5caccc);
void*& g_getactivewindow_5cacd0 = re::global<void*>(0x5cacd0);
void*& g_getlastactivepopup_5cacd4 = re::global<void*>(0x5cacd4);

// struct tm der Exe
int& g_tm_sec_5caca8 = re::global<int>(0x5caca8);
int& g_tm_min_5cacac = re::global<int>(0x5cacac);
int& g_tm_hour_5cacb0 = re::global<int>(0x5cacb0);
int& g_tm_mday_5cacb4 = re::global<int>(0x5cacb4);
int& g_tm_mon_5cacb8 = re::global<int>(0x5cacb8);
int& g_tm_year_5cacbc = re::global<int>(0x5cacbc);
int& g_tm_wday_5cacc0 = re::global<int>(0x5cacc0);
int& g_tm_yday_5cacc4 = re::global<int>(0x5cacc4);
int& g_tm_isdst_5cacc8 = re::global<int>(0x5cacc8);

// Tage vor Monatsbeginn, Schaltjahr und Normaljahr
const int* const g_daytab_leap_5b031c = &re::global<int>(0x5b031c);
const int* const g_daytab_5b0350 = &re::global<int>(0x5b0350);

// Beginn und Ende der Sommerzeit
int& g_dst_start_year_5b0300 = re::global<int>(0x5b0300);
int& g_dst_start_yday_5b0304 = re::global<int>(0x5b0304);
int& g_dst_start_ms_5b0308 = re::global<int>(0x5b0308);
int& g_dst_end_year_5b0310 = re::global<int>(0x5b0310);
int& g_dst_end_yday_5b0314 = re::global<int>(0x5b0314);
int& g_dst_end_ms_5b0318 = re::global<int>(0x5b0318);
int& g_timezone_bias_5b0270 = re::global<int>(0x5b0270);

uint8_t* osfile_flags(unsigned fd) {
    return reinterpret_cast<uint8_t*>(g_osfile_table[static_cast<int>(fd) >> 5] + 4 + (fd & 0x1f) * 8);
}
}  // namespace

int __cdecl mbsnbicoll_559038(const unsigned char* s1, const unsigned char* s2, size_t n);
char* __cdecl crt_strrchr_558170(const char* s, int c);

// ---- 96-Bit-Hilfen (drei Doppelwörter, niedrigstes zuerst)

// FUNCTION: STTA 0x556bf5
int __cdecl crt_zero3_556bf5(uint32_t* p) {
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    return 0;
}
RE_HOOK(0x556bf5, crt_zero3_556bf5, "57 8b 7c 24 08 33 c0 ab");

// FUNCTION: STTA 0x556bda
const uint32_t* __cdecl crt_copy3_556bda(uint32_t* dst, const uint32_t* src) {
    for (int i = 0; i < 3; i++) dst[i] = src[i];
    return src + 3;
}
RE_HOOK(0x556bda, crt_copy3_556bda, "8b 44 24 08 8b 4c 24 04 56");

// FUNCTION: STTA 0x556c01
int __cdecl crt_is_zero3_556c01(const int* p) {
    for (int i = 0; i < 3; i++) {
        if (p[i] != 0) return 0;
    }
    return 1;
}
RE_HOOK(0x556c01, crt_is_zero3_556c01, "8b 44 24 04 33 c9 83 38 00");

// Addition mit Übertragsmeldung: Ergebnis nach *out, Rückgabe 1 bei Überlauf.
// FUNCTION: STTA 0x558197
int __cdecl crt_add_carry_558197(uint32_t a, uint32_t b, uint32_t* out) {
    const uint32_t sum = a + b;
    const int carry = (sum < a || sum < b) ? 1 : 0;
    *out = sum;
    return carry;
}
RE_HOOK(0x558197, crt_add_carry_558197, "8b 54 24 04 56 8b 74 24 0c");

// Ein Bit nach rechts durch alle 96 Bit, Rückgabe der Adresse.
// FUNCTION: STTA 0x558244
uint32_t* __cdecl crt_shr1_96_558244(uint32_t* p) {
    const uint32_t lo = p[0], mid = p[1], hi = p[2];
    p[1] = (mid >> 1) | (hi << 31);
    p[2] = hi >> 1;
    p[0] = (lo >> 1) | (mid << 31);
    return p;
}
RE_HOOK(0x558244, crt_shr1_96_558244, "8b 44 24 04 56 57 8b 50 08");

// FUNCTION: STTA 0x558216
uint32_t* __cdecl crt_shl1_96_558216(uint32_t* p) {
    const uint32_t lo = p[0], mid = p[1], hi = p[2];
    p[0] = lo + lo;
    p[1] = (mid + mid) | (lo >> 31);
    p[2] = (hi << 1) | (mid >> 31);
    return p;
}
RE_HOOK(0x558216, crt_shl1_96_558216, "8b 44 24 04 56 57 8b 30");

// Prüft, ob unterhalb von Bit n (von oben gezählt) alles null ist.
// FUNCTION: STTA 0x556aaf
int __cdecl crt_fn_556aaf(const uint32_t* p, int n) {
    int idx = n / 32;
    const int rem = n % 32;
    const uint32_t mask = ~(0xffffffffu << ((0x1f - rem) & 31));
    if (p[idx] & mask) return 0;
    idx++;
    if (idx < 3) {
        const uint32_t* q = p + idx;
        do {
            if (*q != 0) return 0;
            idx++;
            q++;
        } while (idx < 3);
    }
    return 1;
}
RE_HOOK(0x556aaf, crt_fn_556aaf, "8b 44 24 08 56 6a 20 99 59");

// Um n Bit nach rechts durch alle 96 Bit.
// FUNCTION: STTA 0x556c1c
int __cdecl crt_shr96_556c1c(uint32_t* p, int n) {
    const int words = n / 32;
    const int bits = n % 32;
    const uint32_t mask = ~(0xffffffffu << (bits & 31));
    const int back = 32 - bits;
    uint32_t carry = 0;
    uint32_t* q = p;
    for (int i = 0; i < 3; i++) {
        const uint32_t v = *q;
        const uint32_t kept = v & mask;
        *q = (v >> (bits & 31)) | carry;
        q++;
        carry = kept << (back & 31);
    }
    int result = 0;
    int i = 2;
    int off = 8;
    do {
        uint8_t* base = reinterpret_cast<uint8_t*>(p);
        if (i < words) {
            *reinterpret_cast<uint32_t*>(base + off) = 0;
            result = static_cast<int>(reinterpret_cast<uintptr_t>(p));
        } else {
            const uint32_t v = *reinterpret_cast<uint32_t*>(base + off - words * 4);
            *reinterpret_cast<uint32_t*>(base + off) = v;
            result = static_cast<int>(v);
        }
        i--;
        off -= 4;
    } while (off >= 0);
    return result;
}
RE_HOOK(0x556c1c, crt_shr96_556c1c, "55 8b ec 83 ec 0c 8b 45 0c");

// Doppelt (8 Byte) in Erweiterungsformat (10 Byte) umwandeln, Rückgabe: out.
// FUNCTION: STTA 0x556f76
uint32_t* __cdecl crt_dbl_to_ext_556f76(uint32_t* out, const uint32_t* in) {
    const uint16_t top = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(in) + 6);
    const uint32_t sign = top & 0x8000;
    const uint32_t exp = (top >> 4) & 0x7ff;
    uint32_t mant_hi = in[1] & 0xfffff;
    const uint32_t mant_lo = in[0];
    uint32_t lead = 0x80000000u;
    uint32_t e;
    if (exp == 0) {
        if (mant_hi == 0 && mant_lo == 0) {
            out[1] = 0;
            out[0] = 0;
            *reinterpret_cast<uint16_t*>(out + 2) = 0;
            return out;
        }
        e = exp + 0x3c01;
        lead = 0;
    } else if (exp == 0x7ff) {
        e = 0x7fff;
    } else {
        e = exp + 0x3c00;
    }
    uint32_t hi = (mant_lo >> 21) | (mant_hi << 11) | lead;
    out[1] = hi;
    out[0] = mant_lo << 11;
    while ((hi & 0x80000000u) == 0) {
        const uint32_t lo = out[0];
        hi = (lo >> 31) | (hi + hi);
        out[0] = lo + lo;
        out[1] = hi;
        e += 0xffff;
    }
    *reinterpret_cast<uint16_t*>(out + 2) = static_cast<uint16_t>(sign | e);
    return out;
}
RE_HOOK(0x556f76, crt_dbl_to_ext_556f76, "55 8b ec 51 8b 55 0c");

// ---- x87

// FUNCTION: STTA 0x558e60
__declspec(naked) int __cdecl crt_fstsw_558e60() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        fstsw word ptr [ebp - 2]
        movsx eax, word ptr [ebp - 2]
        leave
        ret
    }
}
RE_HOOK(0x558e60, crt_fstsw_558e60, "55 8b ec 51 9b dd 7d fe");

// FUNCTION: STTA 0x558e6e
__declspec(naked) int __cdecl crt_fnstsw_fnclex_558e6e() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        fnstsw word ptr [ebp - 2]
        fnclex
        movsx eax, word ptr [ebp - 2]
        leave
        ret
    }
}
RE_HOOK(0x558e6e, crt_fnstsw_fnclex_558e6e, "55 8b ec 51 dd 7d fe db e2");

// Steuerwort ändern: neu = (alt & ~mask) | (bits & mask), Rückgabe: altes Steuerwort.
// FUNCTION: STTA 0x558e7d
__declspec(naked) int __cdecl crt_fldcw_mask_558e7d(int bits, int mask) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        fstcw word ptr [ebp - 4]
        mov eax, [ebp + 0xc]
        mov ecx, eax
        and eax, [ebp + 8]
        not ecx
        and ecx, [ebp - 4]
        or ecx, eax
        mov [ebp + 0xc], ecx
        fldcw word ptr [ebp + 0xc]
        movsx eax, word ptr [ebp - 4]
        leave
        ret
    }
}
RE_HOOK(0x558e7d, crt_fldcw_mask_558e7d, "55 8b ec 51 9b d9 7d fc");

// Exponent einsetzen: setzt im Doppelten den Exponentenanteil auf (e + 0x3fe), Vorzeichen und obere Mantisse bleiben.
// FUNCTION: STTA 0x5590e5
double __cdecl crt_fn_5590e5(double x, int e) {
    uint64_t bits;
    std::memcpy(&bits, &x, sizeof bits);
    const uint32_t cx = static_cast<uint32_t>(bits >> 48) & 0x800f;
    const uint32_t top = (static_cast<uint32_t>(e + 0x3fe) << 4) | cx;
    bits = (bits & 0x0000ffffffffffffull) | (static_cast<uint64_t>(top & 0xffff) << 48);
    double r;
    std::memcpy(&r, &bits, sizeof r);
    return r;
}
RE_HOOK(0x5590e5, crt_fn_5590e5, "55 8b ec 51 51 8b 45 10");

// Steuerwort-Bits der CRT in Bits des x87-Steuerworts umsetzen (und zurück in 0x556994).
// FUNCTION: STTA 0x556a26
uint32_t __cdecl crt_fn_556a26(uint32_t v) {
    uint32_t r = (v & 0x10) ? 1 : 0;
    if (v & 8) r |= 4;
    if (v & 4) r |= 8;
    if (v & 2) r |= 0x10;
    if (v & 1) r |= 0x20;
    if (v & 0x80000) r |= 2;
    const uint32_t rc = v & 0x300;
    if (rc != 0) {
        if (rc == 0x100)
            r |= 0x400;
        else if (rc == 0x200)
            r |= 0x800;
        else if (rc == 0x300)
            r |= 0xc00;
    }
    const uint32_t pc = v & 0x30000;
    if (pc == 0)
        r |= 0x300;
    else if (pc == 0x10000)
        r |= 0x200;
    if (v & 0x40000) r |= 0x1000;
    return r;
}
RE_HOOK(0x556a26, crt_fn_556a26, "53 8b 5c 24 08 33 c0 56");

// FUNCTION: STTA 0x556994
uint32_t __cdecl crt_fn_556994(uint32_t v) {
    uint32_t r = (v & 1) ? 0x10 : 0;
    if (v & 4) r |= 8;
    if (v & 8) r |= 4;
    if (v & 0x10) r |= 2;
    if (v & 0x20) r |= 1;
    if (v & 2) r |= 0x80000;
    const uint32_t rc = v & 0xc00;
    if (rc != 0) {
        if (rc == 0x400)
            r |= 0x100;
        else if (rc == 0x800)
            r |= 0x200;
        else if (rc == 0xc00)
            r |= 0x300;
    }
    const uint32_t pc = v & 0x300;
    if (pc == 0)
        r |= 0x20000;
    else if (pc == 0x200)
        r |= 0x10000;
    if (v & 0x1000) r |= 0x40000;
    return r;
}
RE_HOOK(0x556994, crt_fn_556994, "53 8b 5c 24 08 33 c0 55");

// ---- Dateideskriptoren

// Flag 0x40 im Eintrag des Deskriptors (0 bei ungültigem Deskriptor).
// FUNCTION: STTA 0x556167
int __cdecl crt_fn_556167(unsigned fd) {
    if (fd >= g_osfile_count) return 0;
    return *osfile_flags(fd) & 0x40;
}
RE_HOOK(0x556167, crt_fn_556167, "8b 44 24 04 3b 05 e0 b2 86 00");

// Text-/Binärmodus eines Deskriptors setzen (0x8000 binär, 0x4000 Text), Rückgabe: alter Modus.
// FUNCTION: STTA 0x558fc2
int __cdecl crt_setmode_558fc2(unsigned fd, int mode) {
    if (fd < g_osfile_count) {
        uint8_t* fl = osfile_flags(fd);
        const uint8_t f = *fl;
        if (f & 1) {
            uint8_t nf;
            if (mode == 0x8000) {
                nf = f & 0x7f;
            } else if (mode == 0x4000) {
                nf = f | 0x80;
            } else {
                g_dos_error_5ca9ac = 0x16;
                return -1;
            }
            *fl = nf;
            return (f & 0x80) ? 0x4000 : 0x8000;
        }
    }
    g_dos_error_5ca9ac = 9;
    return -1;
}
RE_HOOK(0x558fc2, crt_setmode_558fc2, "8b 44 24 04 56 3b 05 e0 b2 86 00");

// Setzt den Fehlercode: 1 -> 0x21, 2 und 3 -> 0x22; Rückgabe: Argument.
// FUNCTION: STTA 0x558e37
int __cdecl crt_fn_558e37(int kind) {
    if (kind == 1) {
        g_dos_error_5ca9ac = 0x21;
    } else if (kind > 1 && kind <= 3) {
        g_dos_error_5ca9ac = 0x22;
    }
    return kind;
}
RE_HOOK(0x558e37, crt_fn_558e37, "8b 44 24 04 83 f8 01");

// ---- Zeichen

// Zeichenklasse: Treffer in der Klassentabelle (bits) oder in der 16-Bit-Tabelle (mask).
// FUNCTION: STTA 0x557c3f
int __cdecl crt_fn_557c3f(uint8_t c, uint32_t mask, uint8_t bits) {
    if ((&g_ctype_table_86b0c0)[c + 1] & bits) return 1;
    const uint32_t r = mask ? (g_ctype16_5ad7ea[c] & mask) : 0;
    return r != 0 ? 1 : 0;
}
RE_HOOK(0x557c3f, crt_fn_557c3f, "0f b6 44 24 04 8a 4c 24 0c");

// wctomb: schreibt das Zeichen nach p, Rückgabe Byteanzahl oder -1.
// FUNCTION: STTA 0x55618d
int __cdecl crt_wctomb_55618d(char* p, uint16_t wc) {
    if (p == nullptr) return 0;
    if (g_mb_active_5caa48 == 0) {
        if (wc < 0x100) {
            *p = static_cast<char>(wc);
            return 1;
        }
    } else {
        BOOL used = 0;
        const int r = WideCharToMultiByte(static_cast<UINT>(g_codepage_5caa58), 0x220, reinterpret_cast<LPCWSTR>(&wc),
                                          1, p, g_mb_cur_max_5ad9ec, nullptr, &used);
        if (r != 0 && used == 0) return r;
    }
    g_dos_error_5ca9ac = 0x2a;
    return -1;
}
RE_HOOK(0x55618d, crt_wctomb_55618d, "55 8b ec 8b 45 08 85 c0");

// mbtowc: wandelt höchstens n Byte ab src in ein Zeichen nach dst, Rückgabe Byteanzahl, 0 bei Nullzeichen, -1 bei
// Fehler.
// FUNCTION: STTA 0x5562e5
int __cdecl crt_mbtowc_5562e5(uint16_t* dst, const uint8_t* src, uint32_t n) {
    if (src == nullptr || n == 0) return 0;
    const uint8_t c = *src;
    if (c == 0) {
        if (dst) *dst = 0;
        return 0;
    }
    if (g_mb_active_5caa48 == 0) {
        if (dst) *dst = c;
        return 1;
    }
    if (g_lead_table_5ad7e0[c * 2 + 1] & 0x80) {
        const int mx = g_mb_cur_max_5ad9ec;
        if (mx > 1) {
            if (static_cast<int>(n) < mx) {
                g_dos_error_5ca9ac = 0x2a;
                return -1;
            }
            if (MultiByteToWideChar(static_cast<UINT>(g_codepage_5caa58), 9, reinterpret_cast<LPCSTR>(src), mx,
                                    reinterpret_cast<LPWSTR>(dst), dst != nullptr ? 1 : 0) != 0) {
                return g_mb_cur_max_5ad9ec;
            }
        }
        if (n >= static_cast<uint32_t>(g_mb_cur_max_5ad9ec) && src[1] != 0) return g_mb_cur_max_5ad9ec;
    } else {
        if (MultiByteToWideChar(static_cast<UINT>(g_codepage_5caa58), 9, reinterpret_cast<LPCSTR>(src), 1,
                                reinterpret_cast<LPWSTR>(dst), dst != nullptr ? 1 : 0) != 0) {
            return 1;
        }
    }
    g_dos_error_5ca9ac = 0x2a;
    return -1;
}
RE_HOOK(0x5562e5, crt_mbtowc_5562e5, "55 8b ec 53 56 8b 75 0c");

// strrchr mit Doppelbyte-Zeichen; ohne Doppelbyte-Zeichensatz geht es an die einfache Version bei 0x558170.
// FUNCTION: STTA 0x556506
char* __cdecl crt_strrchr_mb_556506(const char* s, unsigned c) {
    if (g_mb_codepage_flag == 0) return crt_strrchr_558170(s, static_cast<int>(c));
    const uint8_t* p = reinterpret_cast<const uint8_t*>(s);
    char* res = nullptr;
    for (;;) {
        uint8_t b = *p;
        unsigned cx = b;
        if ((&g_ctype_table_86b0c0)[cx + 1] & 4) {
            b = p[1];
            p++;
            if (b == 0) {
                if (res == nullptr) res = const_cast<char*>(reinterpret_cast<const char*>(p));
            } else {
                cx = (cx << 8) | b;
                if (c == cx) res = const_cast<char*>(reinterpret_cast<const char*>(p - 1));
            }
        } else if (c == cx) {
            res = const_cast<char*>(reinterpret_cast<const char*>(p));
        }
        p++;
        if (b == 0) break;
    }
    return res;
}
RE_HOOK(0x556506, crt_strrchr_mb_556506, "55 8b ec 33 c0 39 05 bc af 86 00");

// ---- Umgebung

// Sucht name (len Zeichen) in der Umgebungstabelle: Index bei Treffer, sonst negierte Anzahl der Einträge.
// FUNCTION: STTA 0x5595d3
int __cdecl crt_fn_5595d3(const unsigned char* name, size_t len) {
    char** const base = g_environ_5ca9d4;
    char** it = base;
    const char* s = *it;
    while (s != nullptr) {
        if (mbsnbicoll_559038(name, reinterpret_cast<const unsigned char*>(s), len) == 0) {
            const char ch = (*it)[len];
            if (ch == '=' || ch == '\0') return static_cast<int>(it - base);
        }
        it++;
        s = *it;
    }
    return -static_cast<int>(it - base);
}
RE_HOOK(0x5595d3, crt_fn_5595d3, "56 8b 35 d4 a9 5c 00 57");

// ---- MessageBox (user32 wird erst beim ersten Aufruf geladen)

// FUNCTION: STTA 0x557e8f
int __cdecl crt_messagebox_557e8f(int text, int caption, int type) {
    using GetWnd = int(__stdcall*)();
    using GetPopup = int(__stdcall*)(int);
    using MsgBox = int(__stdcall*)(int, int, int, int);
    int owner = 0;
    if (g_messagebox_5caccc == nullptr) {
        HMODULE user32 = LoadLibraryA("user32.dll");
        if (user32 == nullptr) return 0;
        g_messagebox_5caccc = reinterpret_cast<void*>(GetProcAddress(user32, "MessageBoxA"));
        if (g_messagebox_5caccc == nullptr) return 0;
        g_getactivewindow_5cacd0 = reinterpret_cast<void*>(GetProcAddress(user32, "GetActiveWindow"));
        g_getlastactivepopup_5cacd4 = reinterpret_cast<void*>(GetProcAddress(user32, "GetLastActivePopup"));
    }
    if (g_getactivewindow_5cacd0 != nullptr) {
        owner = reinterpret_cast<GetWnd>(g_getactivewindow_5cacd0)();
        if (owner != 0 && g_getlastactivepopup_5cacd4 != nullptr) {
            owner = reinterpret_cast<GetPopup>(g_getlastactivepopup_5cacd4)(owner);
        }
    }
    return reinterpret_cast<MsgBox>(g_messagebox_5caccc)(owner, text, caption, type);
}
RE_HOOK(0x557e8f, crt_messagebox_557e8f, "53 33 db 39 1d cc ac 5c 00");

// ---- Zeit

// gmtime: zerlegt die Sekunden seit 1970 in die struct tm der Exe (0x5caca8), Rückgabe: deren Adresse, 0 bei negativer
// Zeit.
// FUNCTION: STTA 0x557594
int* __cdecl crt_gmtime_557594(const int* tp) {
    const int t = *tp;
    if (t < 0) return nullptr;
    const int quad = t / 0x7861f80;
    int r = t + quad * -0x7861f80;
    int year = quad * 4 + 0x46;
    bool leap = false;
    if (r >= 0x1e13380) {
        r -= 0x1e13380;
        year++;
        if (r >= 0x1e13380) {
            r -= 0x1e13380;
            year++;
            if (r >= 0x1e28500) {
                year++;
                r -= 0x1e28500;
            } else {
                leap = true;
            }
        }
    }
    g_tm_year_5cacbc = year;
    const int yday = r / 0x15180;
    g_tm_yday_5cacc4 = yday;
    r += yday * -0x15180;
    const int* tab = leap ? g_daytab_leap_5b031c : g_daytab_5b0350;
    int mon = 1;
    const int* q = tab + 1;
    while (*q < yday) {
        mon++;
        q++;
    }
    mon--;
    g_tm_mon_5cacb8 = mon;
    g_tm_mday_5cacb4 = yday - tab[mon];
    g_tm_wday_5cacc0 = (t / 0x15180 + 4) % 7;
    const int hour = r / 0xe10;
    g_tm_hour_5cacb0 = hour;
    r += hour * -0xe10;
    const int minute = r / 0x3c;
    g_tm_min_5cacac = minute;
    g_tm_sec_5caca8 = r - minute * 0x3c;
    g_tm_isdst_5cacc8 = 0;
    return &g_tm_sec_5caca8;
}
RE_HOOK(0x557594, crt_gmtime_557594, "55 8b 6c 24 08 56 33 f6");

// Rechnet einen Umschaltzeitpunkt der Sommerzeit (Jahr, Monat, Woche/Wochentag oder Tag, Uhrzeit) in Tag im Jahr und
// Millisekunden um. which == 1: Beginn (0x5b0300 bis 0x5b0308), sonst Ende (0x5b0310 bis 0x5b0318).
// FUNCTION: STTA 0x557454
void __cdecl crt_fn_557454(int which, int by_weekday, int year, int month, int week, int dow, int date, int hour,
                           int minute, int sec, int ms) {
    const bool leap_year = (year & 3) == 0;
    int yday;
    if (by_weekday == 1) {
        const int base = leap_year ? g_daytab_leap_5b031c[month - 1] : g_daytab_5b0350[month - 1];
        yday = base + 1;
        const int rem = (year * 0x16d + (yday + ((year - 1) >> 2)) - 0x63db) % 7;
        if (rem > dow)
            yday += week * 7 - rem + dow;
        else
            yday += week * 7 - rem + dow - 7;
        if (week == 5) {
            const int limit = leap_year ? g_daytab_leap_5b031c[month] : g_daytab_5b0350[month];
            if (yday > limit) yday -= 7;
        }
    } else {
        const int base = leap_year ? g_daytab_leap_5b031c[month - 1] : g_daytab_5b0350[month - 1];
        yday = base + date;
    }
    if (which == 1) {
        g_dst_start_yday_5b0304 = yday;
        g_dst_start_year_5b0300 = year;
        g_dst_start_ms_5b0308 = (((hour * 0x3c + minute) * 0x3c) + sec) * 1000 + ms;
    } else {
        g_dst_end_yday_5b0314 = yday;
        int v = (((hour * 0x3c + minute) * 0x3c) + g_timezone_bias_5b0270 + sec) * 1000 + ms;
        g_dst_end_ms_5b0318 = v;
        if (v < 0) {
            g_dst_end_ms_5b0318 = v + 86400000;
            yday--;
            g_dst_end_yday_5b0314 = yday;
        } else if (v >= 86400000) {
            g_dst_end_ms_5b0318 = v - 86400000;
            yday++;
            g_dst_end_yday_5b0314 = yday;
        }
        g_dst_end_year_5b0310 = year;
    }
}
RE_HOOK(0x557454, crt_fn_557454, "55 8b ec 83 7d 0c 01");

// ---- Welle 15 (Paket w15_12): isspace, access, mbschr, Prozess starten.

namespace {
auto* const crt_map_oserr_551da4 = re::orig<void __cdecl(unsigned)>(0x551da4);
auto* const crt_isctype_54e73f = re::orig<int __cdecl(int, int)>(0x54e73f);
auto* const crt_strchr_5509b0 = re::orig<char* __cdecl(const char*, int)>(0x5509b0);
auto* const fn_557f18 = re::orig<void* __cdecl(size_t, size_t)>(0x557f18);
auto* const fn_54ed2b = re::orig<int __cdecl(void*)>(0x54ed2b);
auto* const __exit = re::orig<void __cdecl(int)>(0x54f178);

int& g_dos_error_5ca9b0 = re::global<int>(0x5ca9b0);
}  // namespace

// Leerraum-Test: bei mehr als einem Byte je Zeichen über 0x54e73f(c, 8), sonst Bit 3 des ersten Tabellenbytes.
// FUNCTION: STTA 0x556408
int __cdecl crt_isspace_556408(int c) {
    if (g_mb_cur_max_5ad9ec > 1) return crt_isctype_54e73f(c, 8);
    return g_lead_table_5ad7e0[c * 2] & 8;
}
RE_HOOK(0x556408, crt_isspace_556408, "83 3d ec d9 5a 00 01 7e 0e");

// Prüft, ob eine Datei existiert (GetFileAttributesA); mit Bit 2 in mode auch, ob sie beschreibbar ist (sonst Fehler
// 0xd/5). 0 oder -1.
// FUNCTION: STTA 0x55644f
int __cdecl crt_access_55644f(const char* path, int mode) {
    const DWORD attr = GetFileAttributesA(path);
    if (attr == 0xffffffff) {
        crt_map_oserr_551da4(GetLastError());
        return -1;
    }
    if ((attr & 1) != 0 && (mode & 2) != 0) {
        g_dos_error_5ca9ac = 0xd;
        g_dos_error_5ca9b0 = 5;
        return -1;
    }
    return 0;
}
RE_HOOK(0x55644f, crt_access_55644f, "ff 74 24 04 ff 15 64 c0 55 00");

// Sucht ein Ein- oder Doppelbyte-Zeichen (Doppelbyte als Führungsbyte << 8 | Folgebyte); ohne Doppelbyte-Zeichensatz
// über 0x5509b0. Ein Führungsbyte ohne Folgebyte beendet die Suche erfolglos, c == 0 findet das Ende.
// FUNCTION: STTA 0x556493
unsigned char* __cdecl crt_mbschr_556493(unsigned char* s, unsigned c) {
    if (g_mb_codepage_flag == 0)
        return reinterpret_cast<unsigned char*>(crt_strchr_5509b0(reinterpret_cast<char*>(s), static_cast<int>(c)));
    unsigned ch;
    for (;;) {
        ch = *s;
        if (ch == 0) break;
        if ((&g_ctype_table_86b0c0)[ch + 1] & 4) {
            const unsigned next = s[1];
            ++s;
            if (next == 0) return nullptr;
            if (c == ((ch << 8) | next)) return s - 1;
        } else if (c == ch) {
            break;
        }
        ++s;
    }
    return (c == ch) ? s : nullptr;
}
RE_HOOK(0x556493, crt_mbschr_556493, "55 8b ec 83 3d bc af 86 00 00");

// Startet einen Prozess (CreateProcessA) und reicht die Deskriptortabelle über lpReserved2 weiter (Anzahl, je ein
// Flagbyte, je ein Handle). args: durch Nullbytes getrennte Liste, wird zu einer Zeile mit Leerzeichen. mode 0: warten
// und Exitcode, 1/3: Prozesshandle, 2: Programmende (__exit(0)), 4: ohne Konsole, ohne Standardhandles, Rückgabe 0.
// FUNCTION: STTA 0x556566
int __cdecl crt_spawn_556566(int mode, const char* name, char* args, void* env) {
    bool detach = false;
    DWORD creation_flags = 0;
    if (mode != 0 && mode != 1) {
        if (mode < 1 || mode > 4) {
            g_dos_error_5ca9ac = 0x16;
            g_dos_error_5ca9b0 = 0;
            return -1;
        }
        if (mode == 4) detach = true;
    }
    char* const cmdline = args;
    char* p = args;
    while (*p != 0) {
        do {
            ++p;
        } while (*p != 0);
        if (p[1] == 0) break;
        *p = ' ';
        ++p;
    }

    STARTUPINFOA si;
    std::memset(&si, 0, 0x44);
    si.cb = 0x44;
    unsigned n = g_osfile_count;
    while (n != 0 && *osfile_flags(n - 1) == 0) --n;
    si.cbReserved2 = static_cast<WORD>(n * 5 + 4);
    uint8_t* const reserved = static_cast<uint8_t*>(fn_557f18(si.cbReserved2, 1));
    si.lpReserved2 = reserved;
    *reinterpret_cast<unsigned*>(reserved) = n;
    uint8_t* fl = reserved + 4;
    int* hp = reinterpret_cast<int*>(reserved + n + 4);
    for (int i = 0; i < static_cast<int>(n); ++i, ++fl, ++hp) {
        const uint8_t* e = reinterpret_cast<const uint8_t*>(g_osfile_table[i >> 5]) + (i & 0x1f) * 8;
        if ((e[4] & 0x10) == 0) {
            *fl = e[4];
            *hp = *reinterpret_cast<const int*>(e);
        } else {
            *fl = 0;
            *hp = -1;
        }
    }
    if (detach) {
        fl = reserved + 4;
        hp = reinterpret_cast<int*>(reserved + n + 4);
        const int limit = static_cast<int>(n) < 3 ? static_cast<int>(n) : 3;
        for (int i = 0; i < limit; ++i, ++fl, ++hp) {
            *fl = 0;
            *hp = -1;
        }
        creation_flags = 8;
    }

    g_dos_error_5ca9ac = 0;
    g_dos_error_5ca9b0 = 0;
    PROCESS_INFORMATION pi;
    const BOOL ok = CreateProcessA(name, cmdline, nullptr, nullptr, TRUE, creation_flags, env, nullptr, &si, &pi);
    const DWORD err = GetLastError();
    fn_54ed2b(si.lpReserved2);
    if (!ok) {
        crt_map_oserr_551da4(err);
        return -1;
    }
    if (mode == 2) __exit(0);
    int result;
    if (mode == 0) {
        WaitForSingleObject(pi.hProcess, INFINITE);
        DWORD code = reinterpret_cast<DWORD>(args);  // Original: Exitcode landet im Parameter args
        GetExitCodeProcess(pi.hProcess, &code);
        result = static_cast<int>(code);
        CloseHandle(pi.hProcess);
    } else if (mode == 4) {
        CloseHandle(pi.hProcess);
        result = 0;
    } else {
        result = reinterpret_cast<int>(pi.hProcess);
    }
    CloseHandle(pi.hThread);
    return result;
}
RE_HOOK(0x556566, crt_spawn_556566, "55 8b ec 83 ec 60 8b 45 08");

// ---- Welle 17, Paket 7

namespace {
auto* const crt_digits_to_ld12_558271 = re::orig<void __cdecl(const char*, unsigned, uint32_t*)>(0x558271);
auto* const crt_ld12_mul_pow10_5588f1 = re::orig<void __cdecl(uint8_t*, int, int)>(0x5588f1);
char& g_decimal_point_5ad9f0 = re::global<char>(0x5ad9f0);

// Ziffer laut Zeichenklasse (Maske 4): bei mehr als einem Byte je Zeichen über 0x54e73f, sonst Tabelle 0x5ad7e0.
int is_digit_w177(signed char ch) {
    const int u = static_cast<uint8_t>(ch);
    return g_mb_cur_max_5ad9ec > 1 ? crt_isctype_54e73f(u, 4) : (g_lead_table_5ad7e0[u * 2] & 4);
}
}  // namespace

// Zahl aus Text als Zustandsautomat (12 Zustände, im Original Sprungtabelle 0x557b2e) lesen: Leerraum, Vorzeichen,
// Ziffern mit Dezimalzeichen 0x5ad9f0 (höchstens 25 gespeichert), Exponent nach E/e/D/d oder bei sign_exp != 0 nach +
// oder - (höchstens 0x1451). *end = erstes nicht gelesenes Zeichen. Ziffern über 0x558271 in einen 12-Byte-Wert,
// Exponent (plus exp_add ohne Exponentziffern, minus exp_sub ohne Nachkommastellen) über 0x5588f1 anwenden; Vorzeichen
// in Bit 15 des letzten Worts. Rückgabe: 0 gelesen, 1 Unterlauf (Wert 0), 2 Überlauf (0x7fff/0x80000000), 4 keine
// Ziffern (Wert 0).
// FUNCTION: STTA 0x55768d
int __cdecl fn_55768d(void* out, const char** end, const char* str, int round_mode, int exp_add, int exp_sub,
                      int sign_exp) {
    char digits[0x1c];
    uint8_t ld[12];
    char* wp = digits;
    int sign = 0;
    int exp_sign = 1;
    unsigned ndig = 0;
    int found = 0;
    int frac = 0;
    int exp_digits = 0;
    int ovf = 0;
    int unf = 0;
    int expv = 0;
    int dexp = 0;
    int result = 0;
    int state = 0;
    const char* saved = str;
    const char* p = str;
    signed char c;
    uint16_t w0 = 0;
    uint32_t d2 = 0;
    uint32_t d6 = 0;
    uint16_t wa = 0;
    while (*p == ' ' || *p == 9 || *p == 10 || *p == 13) ++p;
next:
    c = static_cast<signed char>(*p++);
    switch (state) {
        case 0:
            if (c >= '1' && c <= '9') {
                state = 3;
                goto unread_next;
            }
            if (c == g_decimal_point_5ad9f0) {
                state = 5;
                goto next;
            }
            if (c == '+') {
                sign = 0;
                state = 2;
                goto next;
            }
            if (c == '-') {
                sign = 0x8000;
                state = 2;
                goto next;
            }
            if (c == '0') {
                state = 1;
                goto next;
            }
            goto unread_end;
        case 1:
            found = 1;
            if (c >= '1' && c <= '9') {
                state = 3;
                goto unread_next;
            }
            if (c == g_decimal_point_5ad9f0) {
                state = 4;
                goto next;
            }
            if (c == '+' || c == '-') goto sign_exp_state;
            if (c == '0') {
                state = 1;
                goto next;
            }
            goto exp_char;
        case 2:
            if (c >= '1' && c <= '9') {
                state = 3;
                goto unread_next;
            }
            if (c == g_decimal_point_5ad9f0) {
                state = 5;
                goto next;
            }
            if (c == '0') {
                state = 1;
                goto next;
            }
            p = saved;
            goto done;
        case 3:
            found = 1;
            while (is_digit_w177(c)) {
                if (ndig < 0x19) {
                    ++ndig;
                    *wp++ = static_cast<char>(c - '0');
                } else {
                    ++dexp;
                }
                c = static_cast<signed char>(*p++);
            }
            if (c == g_decimal_point_5ad9f0) {
                state = 4;
                goto next;
            }
            goto sign_or_exp;
        case 4:
            found = 1;
            frac = 1;
            if (ndig == 0) {
                while (c == '0') {
                    --dexp;
                    c = static_cast<signed char>(*p++);
                }
            }
            while (is_digit_w177(c)) {
                if (ndig < 0x19) {
                    ++ndig;
                    *wp++ = static_cast<char>(c - '0');
                    --dexp;
                }
                c = static_cast<signed char>(*p++);
            }
            goto sign_or_exp;
        case 5:
            frac = 1;
            if (is_digit_w177(c)) {
                state = 4;
                goto unread_next;
            }
            p = saved;
            goto done;
        case 6:
            saved = p - 2;
            if (c >= '1' && c <= '9') {
                state = 9;
                goto unread_next;
            }
            if (c == '+') {
                state = 7;
                goto next;
            }
            if (c == '-') {
                exp_sign = -1;
                state = 7;
                goto next;
            }
            if (c == '0') {
                state = 8;
                goto next;
            }
            p = saved;
            goto done;
        case 7:
            if (c >= '1' && c <= '9') {
                state = 9;
                goto unread_next;
            }
            if (c == '0') {
                state = 8;
                goto next;
            }
            p = saved;
            goto done;
        case 8:
            exp_digits = 1;
            while (c == '0') c = static_cast<signed char>(*p++);
            if (c < '1' || c > '9') goto unread_end;
            state = 9;
            goto unread_next;
        case 9: {
            exp_digits = 1;
            int e = 0;
            while (is_digit_w177(c)) {
                e = c + e * 10 - '0';
                if (e > 0x1450) {
                    e = 0x1451;
                    break;
                }
                c = static_cast<signed char>(*p++);
            }
            expv = e;
            while (is_digit_w177(c)) c = static_cast<signed char>(*p++);
            goto unread_end;
        }
        case 10:
            goto done;
        case 11:
            if (sign_exp == 0) {
                state = 10;
                --p;
                goto done;
            }
            saved = p - 1;
            if (c == '+') {
                state = 7;
                goto next;
            }
            if (c == '-') {
                exp_sign = -1;
                state = 7;
                goto next;
            }
            p = saved;
            goto done;
        default:
            goto next;
    }
sign_or_exp:  // 0x557882
    if (c == '+' || c == '-') goto sign_exp_state;
exp_char:  // 0x55776e
    if (c <= 'C' || (c > 'E' && (c <= 'c' || c > 'e'))) goto unread_end;
    state = 6;
    goto next;
sign_exp_state:  // 0x557795
    --p;
    state = 11;
    goto next;
unread_next:
    --p;
    goto next;
unread_end:
    --p;
done:
    *end = p;
    if (!found) {
        result = 4;
    } else {
        char* q = wp;
        if (ndig > 0x18) {
            if (digits[0x17] >= 5) ++digits[0x17];
            ndig = 0x18;
            q = wp - 1;
            ++dexp;
        }
        if (ndig != 0) {
            while (*--q == 0) {
                --ndig;
                ++dexp;
            }
            crt_digits_to_ld12_558271(digits, ndig, reinterpret_cast<uint32_t*>(ld));
            int e = exp_sign < 0 ? -expv : expv;
            e += dexp;
            if (!exp_digits) e += exp_add;
            if (!frac) e -= exp_sub;
            if (e > 0x1450) {
                ovf = 1;
            } else if (e < -0x1450) {
                unf = 1;
            } else {
                crt_ld12_mul_pow10_5588f1(ld, e, round_mode);
                memcpy(&w0, ld, 2);
                memcpy(&d2, ld + 2, 4);
                memcpy(&d6, ld + 6, 4);
                memcpy(&wa, ld + 10, 2);
            }
        }
        if (ovf) {
            w0 = 0;
            d2 = 0;
            wa = 0x7fff;
            d6 = 0x80000000u;
            result = 2;
        } else if (unf) {
            w0 = 0;
            d2 = 0;
            d6 = 0;
            wa = 0;
            result = 1;
        }
    }
    uint8_t* const o = static_cast<uint8_t*>(out);
    memcpy(o + 6, &d6, 4);
    memcpy(o + 2, &d2, 4);
    const uint16_t top = static_cast<uint16_t>(wa | sign);
    memcpy(o + 10, &top, 2);
    memcpy(o, &w0, 2);
    return result;
}
RE_HOOK(0x55768d, fn_55768d, "55 8b ec 83 ec 5c 53 56 57");

// ---- Welle 21, Paket 3: Abbruch mit Laufzeitfehler 2, x87-Ausnahmen auslösen, realloc.

namespace {
auto* const crt_amsg_exit_54ec30 = re::orig<void __cdecl(int)>(0x54ec30);
auto* const crt_malloc = re::orig<void* __cdecl(size_t)>(0x54ec79);  // malloc der Exe-CRT
auto* const crt_memmove_5517a0 = re::orig<void* __cdecl(void*, const void*, size_t)>(0x5517a0);
auto* const crt_call_new_handler_5546c4 = re::orig<int __cdecl(size_t)>(0x5546c4);
// Small-Block-Heap (Modus 3): Kopf zum Block suchen, Block freigeben, Block an Ort und Stelle ändern, neu anlegen.
auto* const crt_fn_554727 = re::orig<void* __cdecl(void*)>(0x554727);
auto* const crt_fn_554752 = re::orig<void __cdecl(void*, void*)>(0x554752);
auto* const crt_fn_554f30 = re::orig<int __cdecl(void*, void*, size_t)>(0x554f30);
auto* const crt_fn_554a7b = re::orig<void* __cdecl(size_t)>(0x554a7b);
// Small-Block-Heap (Modus 2): Block suchen (liefert Region und Seite), an Ort und Stelle ändern, neu anlegen,
// freigeben.
auto* const crt_fn_555482 = re::orig<uint8_t* __cdecl(void*, void**, void**)>(0x555482);
auto* const crt_fn_55584a = re::orig<int __cdecl(void*, void*, uint8_t*, unsigned)>(0x55584a);
auto* const crt_fn_55551e = re::orig<void* __cdecl(size_t)>(0x55551e);
auto* const crt_fn_5554d9 = re::orig<void __cdecl(void*, void*, uint8_t*)>(0x5554d9);

int& g_heap_mode_86afa4 = re::global<int>(0x86afa4);
unsigned& g_sbh_threshold_86af9c = re::global<unsigned>(0x86af9c);
HANDLE& g_crt_heap_86afa0 = re::global<HANDLE>(0x86afa0);
unsigned& g_heap_limit_5affac = re::global<unsigned>(0x5affac);
int& g_new_mode_5cab90 = re::global<int>(0x5cab90);  // ungleich 0: bei Fehlschlag den new-Handler rufen

// Größe für HeapAlloc/HeapReAlloc: 0 wird 1, dann auf 16 Byte aufrunden.
unsigned round16_w213(unsigned sz) {
    if (sz == 0) sz = 1;
    return (sz + 0xf) & 0xfffffff0u;
}
}  // namespace

// Abbruch über __amsg_exit (0x54ec30) mit Laufzeitfehler 2.
// FUNCTION: STTA 0x55702c
void __cdecl crt_amsg_exit_2_55702c() {
    crt_amsg_exit_54ec30(2);
}
RE_HOOK(0x55702c, crt_amsg_exit_2_55702c, "6a 02 e8 fd 7b ff ff");

// Löst die x87-Ausnahmen aus, deren Bits in flags gesetzt sind: 1 ungültig (FISTP der Konstante 0x5b046c), 8 Überlauf
// (Konstante 0x5b046c als double), 0x10 Unterlauf (0x5b0478 als double), 4 Division durch null (1/0), 0x20 Genauigkeit
// (Pi als double). Die Reihenfolge und die WAITs bestimmen, wann die Ausnahmen gemeldet werden, darum 1:1 übernommen.
// FUNCTION: STTA 0x558ea0
__declspec(naked) void __cdecl crt_fpu_raise_exceptions_558ea0(int /*flags*/) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        mov cl, byte ptr [ebp + 8]
        test cl, 1
        jz no_invalid
        fld tbyte ptr ds:[0x5b046c]
        fistp dword ptr [ebp + 8]
        wait
    no_invalid:
        test cl, 8
        jz no_overflow
        fstsw ax
        fld tbyte ptr ds:[0x5b046c]
        fstp qword ptr [ebp - 8]
        wait
        fstsw ax
    no_overflow:
        test cl, 0x10
        jz no_underflow
        fld tbyte ptr ds:[0x5b0478]
        fstp qword ptr [ebp - 8]
        wait
    no_underflow:
        test cl, 4
        jz no_zerodiv
        fldz
        fld1
        fdivrp st(1), st
        fstp st(0)
        wait
    no_zerodiv:
        test cl, 0x20
        jz no_precision
        fldpi
        fstp qword ptr [ebp - 8]
        wait
    no_precision:
        leave
        ret
    }
}
RE_HOOK(0x558ea0, crt_fpu_raise_exceptions_558ea0, "55 8b ec 51 51 8a 4d 08");

// ---- Welle 22 (Paket w22_1): 64-Bit-Division und -Schieben, memset, strrchr, strcmp, 96-Bit-Addition, mbsnbicoll.
// Die asm-Funktionen sind naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen; abweichend nur DS-Präfix).

namespace {
auto* const fn_5591cf =
    re::orig<int __cdecl(int, int, const unsigned char*, int, const unsigned char*, int, int)>(0x5591cf);

int& g_mb_lcid_86b1c4 = re::global<int>(0x86b1c4);
int& g_mb_codepage_86afa8 = re::global<int>(0x86afa8);
}  // namespace

// 64-Bit-Division ohne Vorzeichen, Ergebnis EDX:EAX, räumt 16 Byte ab.
// FUNCTION: STTA 0x556200
__declspec(naked) unsigned long long __stdcall __aulldiv(unsigned long long, unsigned long long) {
    __asm {
        push ebx
        push esi
        mov eax, dword ptr [esp + 0x18]
        or eax, eax
        jnz L_556222
        mov ecx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x10]
        xor edx, edx
        div ecx
        mov ebx, eax
        mov eax, dword ptr [esp + 0xc]
        div ecx
        mov edx, ebx
        jmp L_556263
    L_556222:
        mov ecx, eax
        mov ebx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0xc]
    L_556230:
        shr ecx, 0x1
        rcr ebx, 0x1
        shr edx, 0x1
        rcr eax, 0x1
        or ecx, ecx
        jnz L_556230
        div ebx
        mov esi, eax
        mul dword ptr [esp + 0x18]
        mov ecx, eax
        mov eax, dword ptr [esp + 0x14]
        mul esi
        add edx, ecx
        jc L_55625e
        cmp edx, dword ptr [esp + 0x10]
        ja L_55625e
        jc L_55625f
        cmp eax, dword ptr [esp + 0xc]
        jbe L_55625f
    L_55625e:
        dec esi
    L_55625f:
        xor edx, edx
        mov eax, esi
    L_556263:
        pop esi
        pop ebx
        ret 0x10
    }
}
RE_HOOK(0x556200, __aulldiv, "53 56 8b 44 24 18");

// 64-Bit-Rest ohne Vorzeichen, Ergebnis EDX:EAX, räumt 16 Byte ab.
// FUNCTION: STTA 0x556270
__declspec(naked) unsigned long long __stdcall __aullrem(unsigned long long, unsigned long long) {
    __asm {
        push ebx
        mov eax, dword ptr [esp + 0x14]
        or eax, eax
        jnz L_556291
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0xc]
        xor edx, edx
        div ecx
        mov eax, dword ptr [esp + 0x8]
        div ecx
        mov eax, edx
        xor edx, edx
        jmp L_5562e1
    L_556291:
        mov ecx, eax
        mov ebx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0x8]
    L_55629f:
        shr ecx, 0x1
        rcr ebx, 0x1
        shr edx, 0x1
        rcr eax, 0x1
        or ecx, ecx
        jnz L_55629f
        div ebx
        mov ecx, eax
        mul dword ptr [esp + 0x14]
        xchg eax, ecx
        mul dword ptr [esp + 0x10]
        add edx, ecx
        jc L_5562ca
        cmp edx, dword ptr [esp + 0xc]
        ja L_5562ca
        jc L_5562d2
        cmp eax, dword ptr [esp + 0x8]
        jbe L_5562d2
    L_5562ca:
        sub eax, dword ptr [esp + 0x10]
        sbb edx, dword ptr [esp + 0x14]
    L_5562d2:
        sub eax, dword ptr [esp + 0x8]
        sbb edx, dword ptr [esp + 0xc]
        neg edx
        neg eax
        sbb edx, 0x0
    L_5562e1:
        pop ebx
        ret 0x10
    }
}
RE_HOOK(0x556270, __aullrem, "53 8b 44 24 14 0b c0");

// Speicher mit einem Byte füllen, Rückgabe Ziel.
// FUNCTION: STTA 0x5563b0
__declspec(naked) void* __cdecl crt_memset_5563b0(void*, int, size_t) {
    __asm {
        mov edx, dword ptr [esp + 0xc]
        mov ecx, dword ptr [esp + 0x4]
        test edx, edx
        jz L_556403
        xor eax, eax
        mov al, byte ptr [esp + 0x8]
        push edi
        mov edi, ecx
        cmp edx, 0x4
        jc L_5563f7
        neg ecx
        and ecx, 0x3
        jz L_5563d9
        sub edx, ecx
    L_5563d3:
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jnz L_5563d3
    L_5563d9:
        mov ecx, eax
        shl eax, 0x8
        add eax, ecx
        mov ecx, eax
        shl eax, 0x10
        add eax, ecx
        mov ecx, edx
        and edx, 0x3
        shr ecx, 0x2
        jz L_5563f7
        rep stosd
        test edx, edx
        jz L_5563fd
    L_5563f7:
        mov byte ptr [edi], al
        inc edi
        dec edx
        jnz L_5563f7
    L_5563fd:
        mov eax, dword ptr [esp + 0x8]
        pop edi
        ret
    L_556403:
        mov eax, dword ptr [esp + 0x4]
        ret
    }
}
RE_HOOK(0x5563b0, crt_memset_5563b0, "8b 54 24 0c 8b 4c 24 04");

// 64-Bit-Linksschieben von EDX:EAX um CL, ab 64 Ergebnis 0.
// FUNCTION: STTA 0x556430
__declspec(naked) void __allshl() {
    __asm {
        cmp cl, 0x40
        jnc L_55644a
        cmp cl, 0x20
        jnc L_556440
        shld edx, eax, cl
        shl eax, cl
        ret
    L_556440:
        mov edx, eax
        xor eax, eax
        and cl, 0x1f
        shl edx, cl
        ret
    L_55644a:
        xor eax, eax
        xor edx, edx
        ret
    }
}
RE_HOOK(0x556430, __allshl, "80 f9 40 73 15 80 f9 20");

// Letztes Vorkommen eines Zeichens (Endnull zählt mit), rückwärts per REPNE SCASB mit gesetztem Richtungsflag.
// FUNCTION: STTA 0x558170
__declspec(naked) char* __cdecl crt_strrchr_558170(const char*, int) {
    __asm {
        push ebp
        mov ebp, esp
        push edi
        mov edi, dword ptr [ebp + 0x8]
        xor eax, eax
        or ecx, 0xffffffff
        repne scasb
        inc ecx
        neg ecx
        dec edi
        mov al, byte ptr [ebp + 0xc]
        std
        repne scasb
        inc edi
        cmp byte ptr [edi], al
        jz L_558191
        xor eax, eax
        jmp L_558193
    L_558191:
        mov eax, edi
    L_558193:
        cld
        pop edi
        leave
        ret
    }
}
RE_HOOK(0x558170, crt_strrchr_558170, "55 8b ec 57 8b 7d 08");

// 96-Bit-Addition b auf a (drei Wörter, niederwertiges zuerst), Rückgabe Übertrag aus dem obersten Wort.
// FUNCTION: STTA 0x5581b8
int __cdecl crt_add12_5581b8(uint32_t* a, const uint32_t* b) {
    if (crt_add_carry_558197(a[0], b[0], &a[0]) != 0) {
        if (crt_add_carry_558197(a[1], 1, &a[1]) != 0) a[2]++;
    }
    if (crt_add_carry_558197(a[1], b[1], &a[1]) != 0) a[2]++;
    return crt_add_carry_558197(a[2], b[2], &a[2]);
}
RE_HOOK(0x5581b8, crt_add12_5581b8, "56 8b 74 24 08 57");

// Zeichenketten byteweise ohne Vorzeichen vergleichen: 0, -1 oder 1.
// FUNCTION: STTA 0x5585d0
__declspec(naked) int __cdecl _strcmp(const char*, const char*) {
    __asm {
        mov edx, dword ptr [esp + 0x4]
        mov ecx, dword ptr [esp + 0x8]
        test edx, 0x3
        jnz L_55861c
    L_5585e0:
        mov eax, dword ptr [edx]
        cmp al, byte ptr [ecx]
        jnz L_558614
        or al, al
        jz L_558610
        cmp ah, byte ptr [ecx + 0x1]
        jnz L_558614
        or ah, ah
        jz L_558610
        shr eax, 0x10
        cmp al, byte ptr [ecx + 0x2]
        jnz L_558614
        or al, al
        jz L_558610
        cmp ah, byte ptr [ecx + 0x3]
        jnz L_558614
        add ecx, 0x4
        add edx, 0x4
        or ah, ah
        jnz L_5585e0
        mov edi, edi
    L_558610:
        xor eax, eax
        ret
    L_558614:
        sbb eax, eax
        shl eax, 0x1
        inc eax
        ret
    L_55861c:
        test edx, 0x1
        jz L_558638
        mov al, byte ptr [edx]
        inc edx
        cmp al, byte ptr [ecx]
        jnz L_558614
        inc ecx
        or al, al
        jz L_558610
        test edx, 0x2
        jz L_5585e0
    L_558638:
        mov ax, word ptr [edx]
        add edx, 0x2
        cmp al, byte ptr [ecx]
        jnz L_558614
        or al, al
        jz L_558610
        cmp ah, byte ptr [ecx + 0x1]
        jnz L_558614
        or ah, ah
        jz L_558610
        add ecx, 0x2
        jmp L_5585e0
    }
}
RE_HOOK(0x5585d0, _strcmp, "8b 54 24 04 8b 4c 24 08");

// Vergleich ohne Groß-/Kleinschreibung der ersten n Bytes über 0x5591cf (Locale 0x86b1c4, Flag 1, Codepage 0x86afa8):
// n = 0 ergibt 0, Fehler 0x7fffffff, sonst Ergebnis - 2.
// FUNCTION: STTA 0x559038
int __cdecl mbsnbicoll_559038(const unsigned char* s1, const unsigned char* s2, size_t n) {
    if (n == 0) return 0;
    const int r =
        fn_5591cf(g_mb_lcid_86b1c4, 1, s1, static_cast<int>(n), s2, static_cast<int>(n), g_mb_codepage_86afa8);
    if (r == 0) return 0x7fffffff;
    return r - 2;
}
RE_HOOK(0x559038, mbsnbicoll_559038, "55 8b ec 83 7d 10 00");
