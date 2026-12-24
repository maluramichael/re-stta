// CRT-Funktionen der D3D.dll aus 0x1001fe3b bis 0x10023000, nachgebaut aus der Disassembly, Beleg ghidra/dump.py
// <adresse> --modul D3D. Enthalten: Gleitkomma-Fehlerbehandlung und x87-Hilfen, 12-Byte-Gleitkomma (Ziffern,
// Multiplikation, Zehnerpotenzen, Textumwandlung in beide Richtungen), sopen, chsize, setmode, mkdir, MessageBox,
// toupper, strlwr, strcmpi, strnicmp, strrchr. Ganzzahllogik als C++, x87-Funktionen und die übrigen größeren Rümpfe
// als naked asm 1:1 (Zellen für absolute Adressen, Init über D3D_INIT, siehe unten). Nicht nachgebaut: 0x10020e08
// (__global_unwind2, SEH über RtlUnwind), 0x10020e4a (__local_unwind2, SEH über fs:[0]), 0x10021a50 (Import-Thunk
// RtlUnwind, in crt_d3d_entry.cpp), 0x10022dd2 (Ausnahmefilter für C++-Ausnahmen 0xe06d7363, SEH, endet mit Sprung nach
// 0x10022d7c).
#include "../hook.h"

#include <cstddef>
#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
template <class... A>
auto crt_ld12_mul_pow10_10021954(A... a) {
    return d3d::orig<void __cdecl(uint8_t*, int, int)>(0x10021954)(a...);
}
}  // namespace

namespace {

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// Originalfunktionen außerhalb dieser Datei (Namen wie in src/d3d bzw. wie die Exe-Nachbauten).
auto crt_map_oserr_1001befe() {
    return d3d::orig<void __cdecl(unsigned long)>(0x1001befe);
}
auto crt_isctype_1001c9c7() {
    return d3d::orig<int __cdecl(int, int)>(0x1001c9c7);
}
auto crt_strcpy_1001d1a0() {
    return d3d::orig<char* __cdecl(char*, const char*)>(0x1001d1a0);
}
// LCMapString-Hülle: (lcid, flags, src, srclen, dst, dstlen, codepage, fehler)
auto crt_lcmap_string_1001ed0d() {
    return d3d::orig<int __cdecl(int, int, const char*, int, char*, int, int, int)>(0x1001ed0d);
}
auto crt_malloc_10018991() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10018991);
}
auto fn_10018a43() {
    return d3d::orig<int __cdecl(void*)>(0x10018a43);
}  // free der DLL-CRT

int& g_errno_100cab64() {
    return d3d::global<int>(0x100cab64);
}
int& g_lc_ctype_handle_100cad30() {
    return d3d::global<int>(0x100cad30);
}
int& g_mb_cur_max_1002b14c() {
    return d3d::global<int>(0x1002b14c);
}
char& g_decimal_point_1002b150() {
    return d3d::global<char>(0x1002b150);
}
uint8_t*& g_lead_table_1002af40() {
    return d3d::global<uint8_t*>(0x1002af40);
}  // 2 Byte je Zeichen
// Handle-Tabelle: Blockzeiger ab 0x100d3680 (32 Einträge zu 8 Byte, +4 Flags), Anzahl 0x100d3780.
uint8_t** g_osfile_blocks_100d3680() {
    return &d3d::global<uint8_t*>(0x100d3680);
}
uint32_t& g_osfile_count_100d3780() {
    return d3d::global<uint32_t>(0x100d3780);
}
// MessageBox-Zugriff (beim ersten Aufruf aus user32.dll geholt)
void*& g_messagebox_100cad54() {
    return d3d::global<void*>(0x100cad54);
}
void*& g_getactivewindow_100cad58() {
    return d3d::global<void*>(0x100cad58);
}
void*& g_getlastactivepopup_100cad5c() {
    return d3d::global<void*>(0x100cad5c);
}

const char* str(uint32_t va) {
    return &d3d::global<const char>(va);
}
constexpr uint32_t kStrUser32 = 0x100237e4;              // "user32.dll"
constexpr uint32_t kStrMessageBoxA = 0x100237d8;         // "MessageBoxA"
constexpr uint32_t kStrGetActiveWindow = 0x100237c8;     // "GetActiveWindow"
constexpr uint32_t kStrGetLastActivePopup = 0x100237b4;  // "GetLastActivePopup"

}  // namespace

// ---- C++-Nachbauten

// Klasse eines double aus seinen Bits: 1 plus unendlich, 2 minus unendlich, 3 QNaN, 4 SNaN, sonst 0.
// FUNCTION: D3D 0x1001ff34
int __cdecl crt_dbl_special_1001ff34(uint32_t lo, uint32_t hi) {
    if (hi == 0x7ff00000u) {
        if (lo == 0) return 1;
    } else if (hi == 0xfff00000u && lo == 0) {
        return 2;
    }
    const uint16_t top = static_cast<uint16_t>((hi >> 16) & 0x7ff8);
    if (top == 0x7ff8) return 3;
    if (top == 0x7ff0 && ((hi & 0x7ffff) != 0 || lo != 0)) return 4;
    return 0;
}
D3D_HOOK(0x1001ff34, crt_dbl_special_1001ff34, "55 8b ec 33 d2 81 7d 0c 00 00 f0 7f");

// MessageBoxA über user32.dll (beim ersten Aufruf geladen), Besitzer ist das letzte aktive Popup des aktiven Fensters.
// Rückgabe 0, wenn user32.dll oder MessageBoxA fehlt.
// FUNCTION: D3D 0x100203ac
int __cdecl crt_messagebox_100203ac(const char* text, const char* caption, unsigned type) {
    HWND owner = nullptr;
    if (g_messagebox_100cad54() == nullptr) {
        const HMODULE user32 = LoadLibraryA(str(kStrUser32));
        if (user32 == nullptr) return 0;
        g_messagebox_100cad54() = reinterpret_cast<void*>(GetProcAddress(user32, str(kStrMessageBoxA)));
        if (g_messagebox_100cad54() == nullptr) return 0;
        g_getactivewindow_100cad58() = reinterpret_cast<void*>(GetProcAddress(user32, str(kStrGetActiveWindow)));
        g_getlastactivepopup_100cad5c() = reinterpret_cast<void*>(GetProcAddress(user32, str(kStrGetLastActivePopup)));
    }
    if (g_getactivewindow_100cad58() != nullptr) {
        owner = reinterpret_cast<HWND(__stdcall*)()>(g_getactivewindow_100cad58())();
        if (owner != nullptr && g_getlastactivepopup_100cad5c() != nullptr) {
            owner = reinterpret_cast<HWND(__stdcall*)(HWND)>(g_getlastactivepopup_100cad5c())(owner);
        }
    }
    using MessageBoxFn = int(__stdcall*)(HWND, const char*, const char*, unsigned);
    return reinterpret_cast<MessageBoxFn>(g_messagebox_100cad54())(owner, text, caption, type);
}
D3D_HOOK(0x100203ac, crt_messagebox_100203ac, "53 33 db 39 1d 54 ad 0c 10");

// Addition mit Übertragsmeldung: Ergebnis nach *out, Rückgabe 1 bei Überlauf.
// FUNCTION: D3D 0x10020435
int __cdecl crt_add_carry_10020435(uint32_t a, uint32_t b, uint32_t* out) {
    const uint32_t sum = a + b;
    const int carry = (sum < a || sum < b) ? 1 : 0;
    *out = sum;
    return carry;
}
D3D_HOOK(0x10020435, crt_add_carry_10020435, "8b 54 24 04 56 8b 74 24 0c");

// 96-Bit-Addition a += b (drei Doppelwörter, niedrigstes zuerst); Rückgabe der Übertrag der obersten Stelle.
// FUNCTION: D3D 0x10020456
int __cdecl crt_add12_10020456(uint32_t* a, const uint32_t* b) {
    if (crt_add_carry_10020435(a[0], b[0], a) != 0) {
        if (crt_add_carry_10020435(a[1], 1, a + 1) != 0) a[2]++;
    }
    if (crt_add_carry_10020435(a[1], b[1], a + 1) != 0) a[2]++;
    return crt_add_carry_10020435(a[2], b[2], a + 2);
}
D3D_HOOK(0x10020456, crt_add12_10020456, "56 8b 74 24 08 57");

// Ein Bit nach links durch alle 96 Bit, Rückgabe der Adresse.
// FUNCTION: D3D 0x100204b4
uint32_t* __cdecl crt_shl1_96_100204b4(uint32_t* p) {
    const uint32_t lo = p[0], mid = p[1], hi = p[2];
    p[0] = lo + lo;
    p[1] = (mid + mid) | (lo >> 31);
    p[2] = (hi << 1) | (mid >> 31);
    return p;
}
D3D_HOOK(0x100204b4, crt_shl1_96_100204b4, "8b 44 24 04 56 57 8b 30");

// Ein Bit nach rechts durch alle 96 Bit, Rückgabe der Adresse.
// FUNCTION: D3D 0x100204e2
uint32_t* __cdecl crt_shr1_96_100204e2(uint32_t* p) {
    const uint32_t lo = p[0], mid = p[1], hi = p[2];
    p[1] = (mid >> 1) | (hi << 31);
    p[2] = hi >> 1;
    p[0] = (lo >> 1) | (mid << 31);
    return p;
}
D3D_HOOK(0x100204e2, crt_shr1_96_100204e2, "8b 44 24 04 56 57 8b 50 08");

// n Dezimalziffern (Werte 0 bis 9) in einen 12-Byte-Wert: je Ziffer out = out * 10 + Ziffer, dann normalisieren
// (erst in 16-Bit-Schritten, dann bitweise, bis Bit 15 des obersten Worts gesetzt ist); Exponent ab 0x404e nach out+10.
// Der Aufrufer (0x100205d6) liest EAX nicht.
// FUNCTION: D3D 0x1002050f
void __cdecl crt_digits_to_ld12_1002050f(const char* digits, unsigned n, uint32_t* out) {
    int e = 0x404e;
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    if (n != 0) {
        do {
            uint32_t tmp[3] = {out[0], out[1], out[2]};
            crt_shl1_96_100204b4(out);
            crt_shl1_96_100204b4(out);
            crt_add12_10020456(out, tmp);
            crt_shl1_96_100204b4(out);
            tmp[0] = static_cast<uint32_t>(static_cast<int>(static_cast<signed char>(*digits)));
            tmp[1] = 0;
            tmp[2] = 0;
            crt_add12_10020456(out, tmp);
            ++digits;
        } while (--n != 0);
    }
    while (out[2] == 0) {
        out[2] = out[1] >> 16;
        out[1] = (out[0] >> 16) | (out[1] << 16);
        out[0] <<= 16;
        e += 0xfff0;
    }
    while ((out[2] & 0x8000) == 0) {
        crt_shl1_96_100204b4(out);
        e += 0xffff;
    }
    at<uint16_t>(out, 10) = static_cast<uint16_t>(e);
}
D3D_HOOK(0x1002050f, crt_digits_to_ld12_1002050f, "55 8b ec 83 ec 10");

namespace {
// Ziffer laut Zeichenklasse (Maske 4): bei mehr als einem Byte je Zeichen über 0x1001c9c7, sonst Tabelle 0x1002af40.
int is_digit_dc4(signed char ch) {
    const int u = static_cast<uint8_t>(ch);
    return g_mb_cur_max_1002b14c() > 1 ? crt_isctype_1001c9c7()(u, 4) : (g_lead_table_1002af40()[u * 2] & 4);
}
}  // namespace

// Zahl aus Text als Zustandsautomat (12 Zustände, im Original Sprungtabelle 0x10020a77) lesen: Leerraum, Vorzeichen,
// Ziffern mit Dezimalzeichen 0x1002b150 (höchstens 25 gespeichert), Exponent nach E/e/D/d oder bei sign_exp != 0 nach
// + oder - (höchstens 0x1451). *end = erstes nicht gelesenes Zeichen. Ziffern über 0x1002050f in einen 12-Byte-Wert,
// Exponent (plus exp_add ohne Exponentziffern, minus exp_sub ohne Nachkommastellen) über 0x10021954 anwenden;
// Vorzeichen in Bit 15 des letzten Worts. Rückgabe: 0 gelesen, 1 Unterlauf (Wert 0), 2 Überlauf (0x7fff/0x80000000),
// 4 keine Ziffern (Wert 0). Übernommen aus dem Exe-Nachbau fn_55768d (gleiche Bytes bis auf Adressen); Ghidras
// __thiscall ist falsch, ECX wird vor dem Lesen geschrieben.
// FUNCTION: D3D 0x100205d6
int __cdecl crt_fn_100205d6(void* out, const char** end, const char* text, int round_mode, int exp_add, int exp_sub,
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
    const char* saved = text;
    const char* p = text;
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
            if (c == g_decimal_point_1002b150()) {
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
            if (c == g_decimal_point_1002b150()) {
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
            if (c == g_decimal_point_1002b150()) {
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
            while (is_digit_dc4(c)) {
                if (ndig < 0x19) {
                    ++ndig;
                    *wp++ = static_cast<char>(c - '0');
                } else {
                    ++dexp;
                }
                c = static_cast<signed char>(*p++);
            }
            if (c == g_decimal_point_1002b150()) {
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
            while (is_digit_dc4(c)) {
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
            if (is_digit_dc4(c)) {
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
            while (is_digit_dc4(c)) {
                e = c + e * 10 - '0';
                if (e > 0x1450) {
                    e = 0x1451;
                    break;
                }
                c = static_cast<signed char>(*p++);
            }
            expv = e;
            while (is_digit_dc4(c)) c = static_cast<signed char>(*p++);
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
sign_or_exp:  // 0x100207cb
    if (c == '+' || c == '-') goto sign_exp_state;
exp_char:  // 0x100206b7
    if (c <= 'C' || (c > 'E' && (c <= 'c' || c > 'e'))) goto unread_end;
    state = 6;
    goto next;
sign_exp_state:  // 0x100206de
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
            crt_digits_to_ld12_1002050f(digits, ndig, reinterpret_cast<uint32_t*>(ld));
            int e = exp_sign < 0 ? -expv : expv;
            e += dexp;
            if (!exp_digits) e += exp_add;
            if (!frac) e -= exp_sub;
            if (e > 0x1450) {
                ovf = 1;
            } else if (e < -0x1450) {
                unf = 1;
            } else {
                crt_ld12_mul_pow10_10021954(ld, e, round_mode);
                w0 = at<uint16_t>(ld, 0);
                d2 = at<uint32_t>(ld, 2);
                d6 = at<uint32_t>(ld, 6);
                wa = at<uint16_t>(ld, 10);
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
    at<uint32_t>(out, 6) = d6;
    at<uint32_t>(out, 2) = d2;
    at<uint16_t>(out, 10) = static_cast<uint16_t>(wa | sign);
    at<uint16_t>(out, 0) = w0;
    return result;
}
D3D_HOOK(0x100205d6, crt_fn_100205d6, "55 8b ec 83 ec 5c 53 56 57");

// toupper mit Gebietsschema: ohne Gebietsschema (0x100cad30 == 0) nur a-z; sonst Zeichen, die laut Klassentabelle
// (Maske 2) klein sind, bzw. Doppelbyte-Zeichen über 0x1001ed0d (LCMAP_UPPERCASE) umsetzen.
// Ghidras __thiscall ist falsch: PUSH ECX legt nur die lokale Variable an.
// FUNCTION: D3D 0x10020d3a
int __cdecl crt_toupper_10020d3a(int c) {
    if (g_lc_ctype_handle_100cad30() == 0) {
        if (c >= 'a' && c <= 'z') return c - 0x20;
        return c;
    }
    if (c < 0x100) {
        const int lower =
            g_mb_cur_max_1002b14c() > 1 ? crt_isctype_1001c9c7()(c, 2) : (g_lead_table_1002af40()[c * 2] & 2);
        if (lower == 0) return c;
    }
    uint8_t buf[4];  // im Original der Parameterplatz [ebp+8]
    int n;
    if (g_lead_table_1002af40()[((c >> 8) & 0xff) * 2 + 1] & 0x80) {
        buf[0] = static_cast<uint8_t>(c >> 8);
        buf[1] = static_cast<uint8_t>(c);
        buf[2] = 0;
        n = 2;
    } else {
        buf[0] = static_cast<uint8_t>(c);
        buf[1] = 0;
        n = 1;
    }
    uint8_t res[4];
    const int r = crt_lcmap_string_1001ed0d()(g_lc_ctype_handle_100cad30(), 0x200, reinterpret_cast<const char*>(buf),
                                              n, reinterpret_cast<char*>(res), 3, 0, 1);
    if (r == 0) return c;
    if (r == 1) return res[0];
    return (res[1] << 8) | res[0];
}
D3D_HOOK(0x10020d3a, crt_toupper_10020d3a, "55 8b ec 51 83 3d 30 ad 0c 10 00");

// errno aus dem Fehlerart-Code der Mathematikfunktionen: 1 -> 0x21 (EDOM), 2 und 3 -> 0x22 (ERANGE). Rückgabe der Code.
// FUNCTION: D3D 0x100214a2
int __cdecl crt_set_math_errno_100214a2(int code) {
    if (code == 1) {
        g_errno_100cab64() = 0x21;
    } else if (code > 1 && code <= 3) {
        g_errno_100cab64() = 0x22;
    }
    return code;
}
D3D_HOOK(0x100214a2, crt_set_math_errno_100214a2, "8b 44 24 04 83 f8 01");

// Textmodus eines Handles setzen: 0x8000 binär (Bit 0x80 der Flags löschen), 0x4000 Text (setzen). Rückgabe der alte
// Modus (0x4000 oder 0x8000), -1 mit errno 0x16 bei falschem Modus bzw. 9 bei ungültigem Handle.
// FUNCTION: D3D 0x100219d0
int __cdecl crt_setmode_100219d0(unsigned fd, int mode) {
    if (fd < g_osfile_count_100d3780()) {
        uint8_t* const flags = g_osfile_blocks_100d3680()[static_cast<int>(fd) >> 5] + (fd & 0x1f) * 8 + 4;
        uint8_t f = *flags;
        if (f & 1) {
            const int old = f & 0x80;
            if (mode == 0x8000) {
                f &= 0x7f;
            } else if (mode == 0x4000) {
                f |= 0x80;
            } else {
                g_errno_100cab64() = 0x16;
                return -1;
            }
            *flags = f;
            return old != 0 ? 0x4000 : 0x8000;
        }
    }
    g_errno_100cab64() = 9;
    return -1;
}
D3D_HOOK(0x100219d0, crt_setmode_100219d0, "8b 44 24 04 56 3b 05 80 37 0d 10");

// strlwr mit Gebietsschema: ohne Gebietsschema A-Z an Ort und Stelle; sonst über 0x1001ed0d (LCMAP_LOWERCASE) in einen
// Puffer der DLL-CRT (malloc 0x10018991, free 0x10018a43) und zurückkopieren. Rückgabe s.
// FUNCTION: D3D 0x10022ad0
char* __cdecl fn_10022ad0(char* s) {
    char* buf = nullptr;
    const int lc = g_lc_ctype_handle_100cad30();
    if (lc == 0) {
        for (char* p = s; *p != 0; ++p) {
            const signed char c = static_cast<signed char>(*p);
            if (c >= 'A' && c <= 'Z') *p = static_cast<char>(c + 0x20);
        }
        return s;
    }
    const int n = crt_lcmap_string_1001ed0d()(lc, 0x100, s, -1, nullptr, 0, 0, 1);
    if (n != 0) {
        buf = static_cast<char*>(crt_malloc_10018991()(static_cast<uint32_t>(n)));
        if (buf != nullptr &&
            crt_lcmap_string_1001ed0d()(g_lc_ctype_handle_100cad30(), 0x100, s, -1, buf, n, 0, 1) != 0) {
            crt_strcpy_1001d1a0()(s, buf);
        }
    }
    fn_10018a43()(buf);
    return s;
}
D3D_HOOK(0x10022ad0, fn_10022ad0, "55 8b ec 51 a1 30 ad 0c 10");

// mkdir: CreateDirectoryA, Fehler über 0x1001befe in errno umsetzen. Rückgabe 0 oder -1.
// FUNCTION: D3D 0x10022b6e
int __cdecl crt_mkdir_10022b6e(const char* path) {
    const DWORD err = CreateDirectoryA(path, nullptr) ? 0 : GetLastError();
    if (err != 0) {
        crt_map_oserr_1001befe()(err);
        return -1;
    }
    return 0;
}
D3D_HOOK(0x10022b6e, crt_mkdir_10022b6e, "6a 00 ff 74 24 08");

// 1, wenn p auf ausführbaren Code zeigt (IsBadCodePtr liefert 0), sonst 0.
// FUNCTION: D3D 0x10022e36
int __cdecl crt_is_valid_code_ptr_10022e36(FARPROC p) {
    return IsBadCodePtr(p) ? 0 : 1;
}
D3D_HOOK(0x10022e36, crt_is_valid_code_ptr_10022e36, "56 6a 01 5e ff 74 24 08");

// Leerer Haken der Gleitkomma-Fehlerbehandlung (Aufruf aus 0x1001fe3b mit dem Fehlerblock): immer 0. Nur 3 Byte, für
// einen 5-Byte-Hook ist kein Platz (dahinter beginnt 0x100214cb); der Aufrufer ruft den Nachbau über seine Zelle.
// FUNCTION: D3D 0x100214c8
int __cdecl crt_fp_error_hook_100214c8(int*) {
    return 0;
}
D3D_HOOK(0x100214c8, crt_fp_error_hook_100214c8, "33 c0 c3");
