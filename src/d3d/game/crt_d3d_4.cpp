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

void __cdecl crt_ld12_mul_pow10_10021954(uint8_t* ld, int pow, int keep_low);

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

// ---- Naked Rümpfe 1:1 aus der Disassembly (erzeugt, Befehl für Befehl gegen die DLL geprüft).
// Absolute Adressen X der Original-DLL gehen über die Zellen va_X (X + delta) bzw. iat_X (Inhalt der IAT):
// Speicheroperanden als push r / mov r, va_X / Befehl mit [r] / pop r, Laden eines 32-Bit-Registers als
// mov r, va_X / mov r, [r], Aufrufe als call [va_X], Direktwerte als push va_X bzw. mov r, va_X.
// Alle übrigen Befehle sind bytegleich mit dem Original.

namespace {

uint32_t va_100175e0;
uint32_t va_100197b0;
uint32_t va_1001a912;
uint32_t va_1001ab7a;
uint32_t va_1001befe;
uint32_t va_1001c7d1;
uint32_t va_1001cecd;
uint32_t va_1001d1a0;
uint32_t va_1001dc4d;
uint32_t va_1001e954;
uint32_t va_1001e9e9;
uint32_t va_1001eada;
uint32_t va_1001ff0b;
uint32_t va_1001ff34;
uint32_t va_1001ff8e;
uint32_t va_10020435;
uint32_t va_10020456;
uint32_t va_100204b4;
uint32_t va_100204e2;
uint32_t va_10020fd8;
uint32_t va_1002128b;
uint32_t va_100214a2;
uint32_t va_100214c8;
uint32_t va_100214cb;
uint32_t va_100214d9;
uint32_t va_100214e8;
uint32_t va_1002150b;
uint32_t va_10021561;
uint32_t va_10021734;
uint32_t va_10021954;
uint32_t va_100219d0;
uint32_t va_10023358;
uint32_t va_10023830;
uint32_t va_10023838;
uint32_t va_10023840;
uint32_t va_10023848;
uint32_t va_1002b380;
uint32_t va_1002b390;
uint32_t va_1002b638;
uint32_t va_1002b63c;
uint32_t va_1002b648;
uint32_t va_1002b660;
uint32_t va_1002b7c0;
uint32_t va_100cab64;
uint32_t va_100cab68;
uint32_t va_100cab6c;
uint32_t va_100cad28;
uint32_t va_100cae4c;
uint32_t va_100d3680;
uint32_t va_100d3780;
uint32_t iat_10023038;  // CloseHandle
uint32_t iat_10023058;  // GetLastError
uint32_t iat_10023060;  // CreateFileA
uint32_t iat_10023098;  // SetEndOfFile
uint32_t iat_1002309c;  // RaiseException
uint32_t iat_10023104;  // GetFileType

void fill_cells_dc4() {
    const intptr_t d = d3d::delta();
    va_100175e0 = static_cast<uint32_t>(0x100175e0 + d);
    va_100197b0 = static_cast<uint32_t>(0x100197b0 + d);
    va_1001a912 = static_cast<uint32_t>(0x1001a912 + d);
    va_1001ab7a = static_cast<uint32_t>(0x1001ab7a + d);
    va_1001befe = static_cast<uint32_t>(0x1001befe + d);
    va_1001c7d1 = static_cast<uint32_t>(0x1001c7d1 + d);
    va_1001cecd = static_cast<uint32_t>(0x1001cecd + d);
    va_1001d1a0 = static_cast<uint32_t>(0x1001d1a0 + d);
    va_1001dc4d = static_cast<uint32_t>(0x1001dc4d + d);
    va_1001e954 = static_cast<uint32_t>(0x1001e954 + d);
    va_1001e9e9 = static_cast<uint32_t>(0x1001e9e9 + d);
    va_1001eada = static_cast<uint32_t>(0x1001eada + d);
    va_1001ff0b = static_cast<uint32_t>(0x1001ff0b + d);
    va_1001ff34 = static_cast<uint32_t>(0x1001ff34 + d);
    va_1001ff8e = static_cast<uint32_t>(0x1001ff8e + d);
    va_10020435 = static_cast<uint32_t>(0x10020435 + d);
    va_10020456 = static_cast<uint32_t>(0x10020456 + d);
    va_100204b4 = static_cast<uint32_t>(0x100204b4 + d);
    va_100204e2 = static_cast<uint32_t>(0x100204e2 + d);
    va_10020fd8 = static_cast<uint32_t>(0x10020fd8 + d);
    va_1002128b = static_cast<uint32_t>(0x1002128b + d);
    va_100214a2 = static_cast<uint32_t>(0x100214a2 + d);
    // Fragment (3 Byte, wird nicht gepatcht): die Zelle zeigt direkt auf den Nachbau.
    va_100214c8 = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&crt_fp_error_hook_100214c8));
    va_100214cb = static_cast<uint32_t>(0x100214cb + d);
    va_100214d9 = static_cast<uint32_t>(0x100214d9 + d);
    va_100214e8 = static_cast<uint32_t>(0x100214e8 + d);
    va_1002150b = static_cast<uint32_t>(0x1002150b + d);
    va_10021561 = static_cast<uint32_t>(0x10021561 + d);
    va_10021734 = static_cast<uint32_t>(0x10021734 + d);
    va_10021954 = static_cast<uint32_t>(0x10021954 + d);
    va_100219d0 = static_cast<uint32_t>(0x100219d0 + d);
    va_10023358 = static_cast<uint32_t>(0x10023358 + d);
    va_10023830 = static_cast<uint32_t>(0x10023830 + d);
    va_10023838 = static_cast<uint32_t>(0x10023838 + d);
    va_10023840 = static_cast<uint32_t>(0x10023840 + d);
    va_10023848 = static_cast<uint32_t>(0x10023848 + d);
    va_1002b380 = static_cast<uint32_t>(0x1002b380 + d);
    va_1002b390 = static_cast<uint32_t>(0x1002b390 + d);
    va_1002b638 = static_cast<uint32_t>(0x1002b638 + d);
    va_1002b63c = static_cast<uint32_t>(0x1002b63c + d);
    va_1002b648 = static_cast<uint32_t>(0x1002b648 + d);
    va_1002b660 = static_cast<uint32_t>(0x1002b660 + d);
    va_1002b7c0 = static_cast<uint32_t>(0x1002b7c0 + d);
    va_100cab64 = static_cast<uint32_t>(0x100cab64 + d);
    va_100cab68 = static_cast<uint32_t>(0x100cab68 + d);
    va_100cab6c = static_cast<uint32_t>(0x100cab6c + d);
    va_100cad28 = static_cast<uint32_t>(0x100cad28 + d);
    va_100cae4c = static_cast<uint32_t>(0x100cae4c + d);
    va_100d3680 = static_cast<uint32_t>(0x100d3680 + d);
    va_100d3780 = static_cast<uint32_t>(0x100d3780 + d);
    iat_10023038 = *reinterpret_cast<const uint32_t*>(0x10023038 + d);
    iat_10023058 = *reinterpret_cast<const uint32_t*>(0x10023058 + d);
    iat_10023060 = *reinterpret_cast<const uint32_t*>(0x10023060 + d);
    iat_10023098 = *reinterpret_cast<const uint32_t*>(0x10023098 + d);
    iat_1002309c = *reinterpret_cast<const uint32_t*>(0x1002309c + d);
    iat_10023104 = *reinterpret_cast<const uint32_t*>(0x10023104 + d);
}
D3D_INIT(fill_cells_dc4);

}  // namespace

// Fehlerart info[0] in Ausnahmeursache umsetzen (1/5 -> 8, 2 -> 4, 3 -> 0x11, 4 -> 0x12, 8 -> 0x10, 7 setzt info[0] =
// 1), maskierte Ausnahme über 0x1002128b behandeln, sonst über 0x10020fd8 auslösen; danach Steuerwort zurück
// (0x100214e8) und errno über 0x100214a2; ist die Art nicht 8 und 0x1002b638 == 0, zuerst 0x100214c8(info), dessen
// Ergebnis ungleich 0 stattdessen zurückgeht.
// FUNCTION: D3D 0x1001fe3b
__declspec(naked) int __cdecl crt_fp_error_dispatch_1001fe3b(int, int*, const uint16_t*) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x58
        mov eax, dword ptr [ebp + 0x10]
        push ebx
        push esi
        mov esi, dword ptr [ebp + 0xc]
        movzx ecx, word ptr [eax]
        mov eax, dword ptr [esi]
        push edi
        dec eax
        mov dword ptr [ebp + 0x10], ecx
        jz L_1001fe80
        dec eax
        jz L_1001fe7c
        dec eax
        jz L_1001fe78
        dec eax
        jz L_1001fe74
        dec eax
        jz L_1001fe80
        dec eax
        dec eax
        jz L_1001fe6c
        dec eax
        jnz L_1001fed6
        push 0x10
        jmp L_1001fe82
    L_1001fe6c:
        mov dword ptr [esi], 0x1
        jmp L_1001fed6
    L_1001fe74:
        push 0x12
        jmp L_1001fe82
    L_1001fe78:
        push 0x11
        jmp L_1001fe82
    L_1001fe7c:
        push 0x4
        jmp L_1001fe82
    L_1001fe80:
        push 0x8
    L_1001fe82:
        pop ebx
        lea edi, dword ptr [esi + 0x18]
        push ecx
        push edi
        push ebx
        call dword ptr [va_1002128b]
        add esp, 0xc
        test eax, eax
        jnz L_1001fed6
        mov eax, dword ptr [ebp + 0x8]
        cmp eax, 0x10
        jz L_1001fead
        cmp eax, 0x16
        jz L_1001fead
        cmp eax, 0x1d
        jz L_1001fead
        and dword ptr [ebp - 0x20], 0xfffffffe
        jmp L_1001febf
    L_1001fead:
        mov ecx, dword ptr [ebp - 0x20]
        fld qword ptr [esi + 0x10]
        and ecx, 0xffffffe3
        fstp qword ptr [ebp - 0x30]
        or ecx, 0x3
        mov dword ptr [ebp - 0x20], ecx
    L_1001febf:
        lea ecx, dword ptr [esi + 0x8]
        push edi
        push ecx
        push eax
        lea eax, dword ptr [ebp + 0x10]
        push ebx
        push eax
        lea eax, dword ptr [ebp - 0x58]
        push eax
        call dword ptr [va_10020fd8]
        add esp, 0x18
    L_1001fed6:
        push 0xffff
        push dword ptr [ebp + 0x10]
        call dword ptr [va_100214e8]
        cmp dword ptr [esi], 0x8
        pop ecx
        pop ecx
        jz L_1001fefe
        push eax
        mov eax, va_1002b638
        cmp dword ptr [eax], 0x0
        pop eax
        jnz L_1001fefe
        push esi
        call dword ptr [va_100214c8]
        test eax, eax
        pop ecx
        jnz L_1001ff06
    L_1001fefe:
        push dword ptr [esi]
        call dword ptr [va_100214a2]
        pop ecx
    L_1001ff06:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x1001fe3b, crt_fp_error_dispatch_1001fe3b, "55 8b ec 83 ec 58");

// Exponent e + 0x3fe in die Bits 4 bis 14 des oberen Worts von x setzen (Vorzeichen und obere Mantissenbits bleiben),
// Ergebnis in ST0.
// FUNCTION: D3D 0x1001ff0b
__declspec(naked) double __cdecl crt_set_exp_1001ff0b(double, int) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [ebp + 0xe]
        fld qword ptr [ebp + 0x8]
        add eax, 0x3fe
        and cx, 0x800f
        fstp qword ptr [ebp - 0x8]
        shl eax, 0x4
        or eax, ecx
        mov word ptr [ebp - 0x2], ax
        fld qword ptr [ebp - 0x8]
        leave
        ret
    }
}
D3D_HOOK(0x1001ff0b, crt_set_exp_1001ff0b, "55 8b ec 51 51 8b 45 10");

// Zerlegt x in Mantisse (Rückgabe in ST0, über 0x1001ff0b) und Exponent (*expo), auch für nicht normalisierte Werte;
// 0.0 ergibt 0 und Exponent 0.
// FUNCTION: D3D 0x1001ff8e
__declspec(naked) double __cdecl crt_decomp_1001ff8e(double, int*) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        fld qword ptr [ebp + 0x8]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        push esi
        fnstsw ax
        sahf
        jnz L_1001ffae
        fldz
        xor esi, esi
        fstp qword ptr [ebp - 0x8]
        jmp L_10020044
    L_1001ffae:
        xor ecx, ecx
        test word ptr [ebp + 0xe], 0x7ff0
        jnz L_1002001d
        test dword ptr [ebp + 0xc], 0xfffff
        jnz L_1001ffc6
        cmp dword ptr [ebp + 0x8], ecx
        jz L_1002001d
    L_1001ffc6:
        fld qword ptr [ebp + 0x8]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        mov esi, 0xfffffc03
        fnstsw ax
        sahf
        jnc L_1001ffde
        push 0x1
        pop eax
        jmp L_1001ffe0
    L_1001ffde:
        xor eax, eax
    L_1001ffe0:
        test byte ptr [ebp + 0xe], 0x10
        jnz L_1001fff9
        shl dword ptr [ebp + 0xc], 0x1
        test byte ptr [ebp + 0xb], 0x80
        jz L_1001fff3
        or dword ptr [ebp + 0xc], 0x1
    L_1001fff3:
        shl dword ptr [ebp + 0x8], 0x1
        dec esi
        jmp L_1001ffe0
    L_1001fff9:
        // and word ptr [ebp + 0xe],0xffef (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x66
        _emit 0x81
        _emit 0x65
        _emit 0x0e
        _emit 0xef
        _emit 0xff
        cmp eax, ecx
        jz L_10020007
        or byte ptr [ebp + 0xf], 0x80
    L_10020007:
        fld qword ptr [ebp + 0x8]
        push ecx
        push ecx
        push ecx
        fstp qword ptr [esp]
        call dword ptr [va_1001ff0b]
        fstp qword ptr [ebp - 0x8]
        add esp, 0xc
        jmp L_10020044
    L_1002001d:
        fld qword ptr [ebp + 0x8]
        push ecx
        push ecx
        push ecx
        fstp qword ptr [esp]
        call dword ptr [va_1001ff0b]
        mov eax, dword ptr [ebp + 0xe]
        add esp, 0xc
        fstp qword ptr [ebp - 0x8]
        shr eax, 0x4
        and ax, 0x7ff
        movsx esi, ax
        sub esi, 0x3fe
    L_10020044:
        mov eax, dword ptr [ebp + 0x10]
        fld qword ptr [ebp - 0x8]
        mov dword ptr [eax], esi
        pop esi
        leave
        ret
    }
}
D3D_HOOK(0x1001ff8e, crt_decomp_1001ff8e, "55 8b ec 51 51 dd 45 08");

// FRNDINT im aktuellen Rundungsmodus, über eine double-Zwischenstelle.
// FUNCTION: D3D 0x1002004f
__declspec(naked) double __cdecl crt_frnd_1002004f(double) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        fld qword ptr [ebp + 0x8]
        frndint
        fstp qword ptr [ebp - 0x8]
        fld qword ptr [ebp - 0x8]
        leave
        ret
    }
}
D3D_HOOK(0x1002004f, crt_frnd_1002004f, "55 8b ec 51 51 dd 45 08");

// Gleitkommaklasse von x: 1 SNaN, 2 QNaN, 4/0x200 minus/plus unendlich, 8/0x100 negativ/positiv normal,
// 0x10/0x80 negativ/positiv nicht normalisiert, 0x20/0x40 minus/plus null.
// FUNCTION: D3D 0x10020061
__declspec(naked) int __cdecl crt_fpclass_10020061(double) {
    __asm {
        push ebp
        mov ebp, esp
        mov eax, dword ptr [ebp + 0xe]
        mov ecx, 0x7ff0
        mov edx, eax
        and edx, ecx
        cmp dx, cx
        jnz L_100200a1
        fld qword ptr [ebp + 0x8]
        push ecx
        push ecx
        fstp qword ptr [esp]
        call dword ptr [va_1001ff34]
        pop ecx
        dec eax
        pop ecx
        jz L_1002009a
        dec eax
        jz L_10020096
        dec eax
        jz L_10020092
        push 0x1
    L_1002008f:
        pop eax
        pop ebp
        ret
    L_10020092:
        push 0x2
        jmp L_1002008f
    L_10020096:
        push 0x4
        jmp L_1002008f
    L_1002009a:
        mov eax, 0x200
        pop ebp
        ret
    L_100200a1:
        and eax, 0x8000
        test dx, dx
        mov ecx, eax
        jnz L_100200cb
        test dword ptr [ebp + 0xc], 0xfffff
        jnz L_100200bc
        cmp dword ptr [ebp + 0x8], 0x0
        jz L_100200cb
    L_100200bc:
        mov eax, ecx
        neg eax
        sbb eax, eax
        and al, 0x90
        add eax, 0x80
        pop ebp
        ret
    L_100200cb:
        fld qword ptr [ebp + 0x8]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        mov eax, ecx
        jnz L_100200e6
        neg eax
        sbb eax, eax
        and al, 0xe0
        add eax, 0x40
        pop ebp
        ret
    L_100200e6:
        neg eax
        sbb eax, eax
        and al, 0x8
        add eax, 0x100
        pop ebp
        ret
    }
}
D3D_HOOK(0x10020061, crt_fpclass_10020061, "55 8b ec 8b 45 0e");

// sopen: Datei öffnen (oflag, Freigabemodus, pmode): Zugriff, Freigabe und Anlegeart aus oflag bzw. shflag,
// Datei-Handle über 0x1001e954 holen, CreateFileA, Typ über GetFileType, Handle über 0x1001e9e9 eintragen, Flags in der
// Handle-Tabelle 0x100d3680; Textdatei mit Lese-/Schreibzugriff: ein Strg-Z am Ende über 0x10021561 abschneiden.
// Rückgabe: Handle oder -1 (errno 0x100cab64, DOS-Fehler 0x100cab68).
// FUNCTION: D3D 0x100200f3
__declspec(naked) int __cdecl fn_100200f3(const char*, int, int, int) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x1c
        mov ecx, dword ptr [ebp + 0xc]
        push ebx
        xor ebx, ebx
        push esi
        test cl, 0x80
        push edi
        mov dword ptr [ebp - 0x1c], 0xc
        mov dword ptr [ebp - 0x18], ebx
        jz L_10020119
        mov dword ptr [ebp - 0x14], ebx
        mov byte ptr [ebp - 0x1], 0x10
        jmp L_10020124
    L_10020119:
        and byte ptr [ebp - 0x1], 0x0
        mov dword ptr [ebp - 0x14], 0x1
    L_10020124:
        mov eax, 0x8000
         // test eax,ecx (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x85
        _emit 0xc8
        jnz L_1002013e
        test ch, 0x40
        jnz L_1002013a
        push ecx
        mov ecx, va_100cae4c
        cmp dword ptr [ecx], eax
        pop ecx
        jz L_1002013e
    L_1002013a:
        or byte ptr [ebp - 0x1], 0x80
    L_1002013e:
        push 0x3
        mov eax, ecx
        pop esi
        and eax, esi
        sub eax, ebx
        jz L_10020176
        dec eax
        jz L_1002016d
        dec eax
        jz L_10020164
    L_1002014f:
        push eax
        mov eax, va_100cab64
        mov dword ptr [eax], 0x16
        pop eax
        push eax
        mov eax, va_100cab68
        mov dword ptr [eax], ebx
        pop eax
        jmp L_10020389
    L_10020164:
        mov dword ptr [ebp - 0xc], 0xc0000000
        jmp L_1002017d
    L_1002016d:
        mov dword ptr [ebp - 0xc], 0x40000000
        jmp L_1002017d
    L_10020176:
        mov dword ptr [ebp - 0xc], 0x80000000
    L_1002017d:
        mov eax, dword ptr [ebp + 0x10]
        cmp eax, 0x10
        jz L_100201ab
        cmp eax, 0x20
        jz L_100201a2
        cmp eax, 0x30
        jz L_10020199
        cmp eax, 0x40
        jnz L_1002014f
        mov dword ptr [ebp - 0x10], esi
        jmp L_100201ae
    L_10020199:
        mov dword ptr [ebp - 0x10], 0x2
        jmp L_100201ae
    L_100201a2:
        mov dword ptr [ebp - 0x10], 0x1
        jmp L_100201ae
    L_100201ab:
        mov dword ptr [ebp - 0x10], ebx
    L_100201ae:
        mov edx, 0x700
        mov eax, 0x400
        and ecx, edx
        mov edi, 0x100
        cmp ecx, eax
        jg L_100201f8
        jz L_100201f3
        cmp ecx, ebx
        jz L_100201f3
        cmp ecx, edi
        jz L_100201ea
        cmp ecx, 0x200
        jz L_10020211
        cmp ecx, 0x300
        jnz L_1002014f
        mov dword ptr [ebp - 0x8], 0x2
        jmp L_10020221
    L_100201ea:
        mov dword ptr [ebp - 0x8], 0x4
        jmp L_10020221
    L_100201f3:
        mov dword ptr [ebp - 0x8], esi
        jmp L_10020221
    L_100201f8:
        cmp ecx, 0x500
        jz L_1002021a
        cmp ecx, 0x600
        jz L_10020211
        cmp ecx, edx
        jz L_1002021a
        jmp L_1002014f
    L_10020211:
        mov dword ptr [ebp - 0x8], 0x5
        jmp L_10020221
    L_1002021a:
        mov dword ptr [ebp - 0x8], 0x1
    L_10020221:
        mov eax, dword ptr [ebp + 0xc]
        mov esi, 0x80
         // test edi,eax (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x85
        _emit 0xc7
        jz L_10020240
        mov ecx, va_100cab6c
        mov ecx, dword ptr [ecx]
        not ecx
        and ecx, dword ptr [ebp + 0x14]
        test cl, 0x80
        jnz L_10020240
        push 0x1
        pop esi
    L_10020240:
        test al, 0x40
        jz L_1002024e
        or esi, 0x4000000
        or byte ptr [ebp - 0xa], 0x1
    L_1002024e:
        test ah, 0x10
        jz L_10020255
        or esi, edi
    L_10020255:
        test al, 0x20
        jz L_10020261
        or esi, 0x8000000
        jmp L_1002026b
    L_10020261:
        test al, 0x10
        jz L_1002026b
        or esi, 0x10000000
    L_1002026b:
        call dword ptr [va_1001e954]
        mov ebx, eax
        or edi, 0xffffffff
        cmp ebx, edi
        jnz L_1002028c
        push eax
        mov eax, va_100cab68
        and dword ptr [eax], 0x0
        pop eax
        push eax
        mov eax, va_100cab64
        mov dword ptr [eax], 0x18
        pop eax
        jmp L_100202ca
    L_1002028c:
        push 0x0
        push esi
        push dword ptr [ebp - 0x8]
        lea eax, dword ptr [ebp - 0x1c]
        push eax
        push dword ptr [ebp - 0x10]
        push dword ptr [ebp - 0xc]
        push dword ptr [ebp + 0x8]
        call dword ptr [iat_10023060]
        mov esi, eax
        cmp esi, edi
        jz L_100202bd
        push esi
        call dword ptr [iat_10023104]
        test eax, eax
        jnz L_100202d1
        push esi
        call dword ptr [iat_10023038]
    L_100202bd:
        call dword ptr [iat_10023058]
        push eax
        call dword ptr [va_1001befe]
        pop ecx
    L_100202ca:
        mov eax, edi
        jmp L_100203a7
    L_100202d1:
        cmp eax, 0x2
        jnz L_100202dc
        or byte ptr [ebp - 0x1], 0x40
        jmp L_100202e5
    L_100202dc:
        cmp eax, 0x3
        jnz L_100202e5
        or byte ptr [ebp - 0x1], 0x8
    L_100202e5:
        push esi
        push ebx
        call dword ptr [va_1001e9e9]
        pop ecx
        mov al, byte ptr [ebp - 0x1]
        pop ecx
        mov esi, ebx
        mov ecx, ebx
        or al, 0x1
        sar ecx, 0x5
        and esi, 0x1f
        mov byte ptr [ebp + 0xb], al
        push eax
        mov eax, va_100d3680
        lea edi, dword ptr [eax + ecx*4]
        pop eax
        shl esi, 0x3
        mov ecx, dword ptr [edi]
        and byte ptr [ebp + 0xb], 0x48
        mov byte ptr [ecx + esi*1 + 0x4], al
        jnz L_1002038e
        test al, 0x80
        jz L_1002038e
        test byte ptr [ebp + 0xc], 0x2
        jz L_1002038e
        push 0x2
        push -0x1
        push ebx
        call dword ptr [va_1001a912]
        add esp, 0xc
        cmp eax, -0x1
        mov dword ptr [ebp - 0x10], eax
        jnz L_10020343
        push eax
        mov eax, va_100cab68
        cmp dword ptr [eax], 0x83
        pop eax
        jz L_1002038e
        jmp L_10020382
    L_10020343:
        and byte ptr [ebp + 0x13], 0x0
        lea eax, dword ptr [ebp + 0x13]
        push 0x1
        push eax
        push ebx
        call dword ptr [va_1001c7d1]
        add esp, 0xc
        test eax, eax
        jnz L_10020370
        cmp byte ptr [ebp + 0x13], 0x1a
        jnz L_10020370
        push dword ptr [ebp - 0x10]
        push ebx
        call dword ptr [va_10021561]
        pop ecx
        cmp eax, -0x1
        pop ecx
        jz L_10020382
    L_10020370:
        push 0x0
        push 0x0
        push ebx
        call dword ptr [va_1001a912]
        add esp, 0xc
        cmp eax, -0x1
        jnz L_1002038e
    L_10020382:
        push ebx
        call dword ptr [va_1001cecd]
        pop ecx
    L_10020389:
        or eax, 0xffffffff
        jmp L_100203a7
    L_1002038e:
        cmp byte ptr [ebp + 0xb], 0x0
        jnz L_100203a5
        test byte ptr [ebp + 0xc], 0x8
        jz L_100203a5
        mov eax, dword ptr [edi]
        or byte ptr [eax + esi*1 + 0x4], 0x20
        lea eax, dword ptr [eax + esi*1 + 0x4]
    L_100203a5:
        mov eax, ebx
    L_100203a7:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x100200f3, fn_100200f3, "55 8b ec 83 ec 1c");

// 80-Bit-Wert (lo, hi, Exponent mit Vorzeichen) in Dezimalziffern umsetzen: out+0 Zehnerexponent, out+2 Vorzeichen
// (' ' oder '-'), out+3 Ziffernzahl, ab out+4 die Ziffern (höchstens 21 + 1, gerundet). Unendlich und NaN als Text
// "1#INF", "1#IND", "1#QNAN", "1#SNAN" (Rückgabe 0), sonst Rückgabe 1.
// FUNCTION: D3D 0x10020aa7
__declspec(naked) int __cdecl crt_fn_10020aa7(uint32_t, uint32_t, uint32_t, int, int, void*) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x1c
        mov eax, dword ptr [ebp + 0x10]
        push ebx
        mov ebx, dword ptr [ebp + 0x1c]
        push esi
        mov ecx, eax
        mov esi, 0x7fff
        and ecx, 0x8000
        and eax, esi
        test cx, cx
        push edi
        mov byte ptr [ebp - 0x1c], 0xcc
        mov byte ptr [ebp - 0x1b], 0xcc
        mov byte ptr [ebp - 0x1a], 0xcc
        mov byte ptr [ebp - 0x19], 0xcc
        mov byte ptr [ebp - 0x18], 0xcc
        mov byte ptr [ebp - 0x17], 0xcc
        mov byte ptr [ebp - 0x16], 0xcc
        mov byte ptr [ebp - 0x15], 0xcc
        mov byte ptr [ebp - 0x14], 0xcc
        mov byte ptr [ebp - 0x13], 0xcc
        mov byte ptr [ebp - 0x12], 0xfb
        mov byte ptr [ebp - 0x11], 0x3f
        mov dword ptr [ebp - 0x4], 0x1
        mov edx, eax
        jz L_10020b09
        mov byte ptr [ebx + 0x2], 0x2d
        jmp L_10020b0d
    L_10020b09:
        mov byte ptr [ebx + 0x2], 0x20
    L_10020b0d:
        mov edi, dword ptr [ebp + 0xc]
        test dx, dx
        jnz L_10020b33
        test edi, edi
        jnz L_10020b33
        cmp dword ptr [ebp + 0x8], edi
        jnz L_10020b33
    L_10020b1e:
        and word ptr [ebx], 0x0
        mov byte ptr [ebx + 0x2], 0x20
        mov byte ptr [ebx + 0x3], 0x1
        mov byte ptr [ebx + 0x4], 0x30
        jmp L_10020d31
    L_10020b33:
        cmp dx, si
        jnz L_10020bb2
        mov eax, 0x80000000
        mov word ptr [ebx], 0x1
        cmp edi, eax
        jnz L_10020b4c
        cmp dword ptr [ebp + 0x8], 0x0
        jz L_10020b5b
    L_10020b4c:
        test edi, 0x40000000
        jnz L_10020b5b
        push va_10023848
        jmp L_10020ba1
    L_10020b5b:
        test cx, cx
        jz L_10020b75
        cmp edi, 0xc0000000
        jnz L_10020b75
        cmp dword ptr [ebp + 0x8], 0x0
        jnz L_10020b9c
        push va_10023840
        jmp L_10020b84
    L_10020b75:
        cmp edi, eax
        jnz L_10020b9c
        cmp dword ptr [ebp + 0x8], 0x0
        jnz L_10020b9c
        push va_10023838
    L_10020b84:
        lea eax, dword ptr [ebx + 0x4]
        push eax
        call dword ptr [va_1001d1a0]
        pop ecx
        mov byte ptr [ebx + 0x3], 0x5
        pop ecx
    L_10020b93:
        and dword ptr [ebp - 0x4], 0x0
        jmp L_10020d0a
    L_10020b9c:
        push va_10023830
    L_10020ba1:
        lea eax, dword ptr [ebx + 0x4]
        push eax
        call dword ptr [va_1001d1a0]
        pop ecx
        mov byte ptr [ebx + 0x3], 0x6
        pop ecx
        jmp L_10020b93
    L_10020bb2:
        movzx eax, dx
        mov ecx, edi
        mov esi, eax
        shr ecx, 0x18
        imul eax, eax, 0x4d10
        shr esi, 0x8
        and word ptr [ebp - 0x10], 0x0
        push 0x1
        lea ecx, dword ptr [esi + ecx*2]
        mov word ptr [ebp - 0x6], dx
        imul ecx, ecx, 0x4d
        mov dword ptr [ebp - 0xa], edi
        lea esi, dword ptr [ecx + eax*1 - 0x134312f4]
        mov eax, dword ptr [ebp + 0x8]
        sar esi, 0x10
        mov dword ptr [ebp - 0xe], eax
        movsx eax, si
        neg eax
        push eax
        lea eax, dword ptr [ebp - 0x10]
        push eax
        call dword ptr [va_10021954]
        add esp, 0xc
        cmp word ptr [ebp - 0x6], 0x3fff
        jc L_10020c13
        lea eax, dword ptr [ebp - 0x1c]
        inc esi
        push eax
        lea eax, dword ptr [ebp - 0x10]
        push eax
        call dword ptr [va_10021734]
        pop ecx
        pop ecx
    L_10020c13:
        test byte ptr [ebp + 0x18], 0x1
        mov word ptr [ebx], si
        jz L_10020c2d
        mov edi, dword ptr [ebp + 0x14]
        movsx eax, si
        add edi, eax
        test edi, edi
        jg L_10020c30
        jmp L_10020b1e
    L_10020c2d:
        mov edi, dword ptr [ebp + 0x14]
    L_10020c30:
        cmp edi, 0x15
        jle L_10020c38
        push 0x15
        pop edi
    L_10020c38:
        movzx esi, word ptr [ebp - 0x6]
        sub esi, 0x3ffe
        and word ptr [ebp - 0x6], 0x0
        mov dword ptr [ebp + 0x1c], 0x8
    L_10020c4e:
        lea eax, dword ptr [ebp - 0x10]
        push eax
        call dword ptr [va_100204b4]
        dec dword ptr [ebp + 0x1c]
        pop ecx
        jnz L_10020c4e
        test esi, esi
        jge L_10020c78
        neg esi
        and esi, 0xff
        jle L_10020c78
    L_10020c6b:
        lea eax, dword ptr [ebp - 0x10]
        push eax
        call dword ptr [va_100204e2]
        dec esi
        pop ecx
        jnz L_10020c6b
    L_10020c78:
        lea ecx, dword ptr [edi + 0x1]
        lea eax, dword ptr [ebx + 0x4]
        test ecx, ecx
        mov dword ptr [ebp + 0x1c], eax
        jle L_10020cd5
        mov dword ptr [ebp + 0x14], ecx
    L_10020c88:
        lea esi, dword ptr [ebp - 0x10]
        lea edi, dword ptr [ebp + 0x8]
        movsd
        movsd
        lea eax, dword ptr [ebp - 0x10]
        push eax
        movsd
        call dword ptr [va_100204b4]
        lea eax, dword ptr [ebp - 0x10]
        push eax
        call dword ptr [va_100204b4]
        lea eax, dword ptr [ebp + 0x8]
        push eax
        lea eax, dword ptr [ebp - 0x10]
        push eax
        call dword ptr [va_10020456]
        lea eax, dword ptr [ebp - 0x10]
        push eax
        call dword ptr [va_100204b4]
        mov al, byte ptr [ebp - 0x5]
        mov ecx, dword ptr [ebp + 0x1c]
        and byte ptr [ebp - 0x5], 0x0
        add esp, 0x14
        add al, 0x30
        inc dword ptr [ebp + 0x1c]
        dec dword ptr [ebp + 0x14]
        mov byte ptr [ecx], al
        jnz L_10020c88
        mov eax, dword ptr [ebp + 0x1c]
    L_10020cd5:
        mov cl, byte ptr [eax - 0x1]
        dec eax
        dec eax
        cmp cl, 0x35
        lea ecx, dword ptr [ebx + 0x4]
        jl L_10020d12
    L_10020ce2:
        cmp eax, ecx
        jc L_10020cf5
        cmp byte ptr [eax], 0x39
        jnz L_10020cf1
        mov byte ptr [eax], 0x30
        dec eax
        jmp L_10020ce2
    L_10020cf1:
        cmp eax, ecx
        jnc L_10020cf9
    L_10020cf5:
        inc eax
        inc word ptr [ebx]
    L_10020cf9:
        inc byte ptr [eax]
    L_10020cfb:
        sub al, bl
        sub al, 0x3
        mov byte ptr [ebx + 0x3], al
        movsx eax, al
        and byte ptr [eax + ebx*1 + 0x4], 0x0
    L_10020d0a:
        mov eax, dword ptr [ebp - 0x4]
    L_10020d0d:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    L_10020d12:
        cmp eax, ecx
        jc L_10020d22
        cmp byte ptr [eax], 0x30
        jnz L_10020d1e
        dec eax
        jmp L_10020d12
    L_10020d1e:
        cmp eax, ecx
        jnc L_10020cfb
    L_10020d22:
        and word ptr [ebx], 0x0
        mov byte ptr [ebx + 0x2], 0x20
        mov byte ptr [ebx + 0x3], 0x1
        mov byte ptr [ecx], 0x30
    L_10020d31:
        and byte ptr [ebx + 0x5], 0x0
        push 0x1
        pop eax
        jmp L_10020d0d
    }
}
D3D_HOOK(0x10020aa7, crt_fn_10020aa7, "55 8b ec 83 ec 1c");

// Füllt den Ausnahmesatz rec (Ursache, Freigabe aus dem Steuerwort, Status, Rundung, Genauigkeit, Operation, Operand,
// Ergebnis) und löst die passende Ausnahme 0xc000008e bis 0xc0000093 aus (RaiseException); danach Steuerwort und
// Ergebnis aus rec. Rückgabe rec.
// FUNCTION: D3D 0x10020fd8
__declspec(naked)
uint32_t* __cdecl crt_raise_fp_exception_10020fd8(uint32_t*, uint32_t*, uint32_t, uint32_t, const double*, double*) {
    __asm {
        push ebp
        mov ebp, esp
        mov ecx, dword ptr [ebp + 0x8]
        xor eax, eax
        push ebx
        push esi
        mov dword ptr [ecx + 0x4], eax
        mov ecx, dword ptr [ebp + 0x8]
        push edi
        push 0x1
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [ebp + 0x8]
        pop ebx
        mov dword ptr [ecx + 0xc], eax
        mov cl, byte ptr [ebp + 0x10]
        test cl, 0x10
        jz L_1002100a
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [ebp + 0x10], 0xc000008f
        or dword ptr [eax + 0x4], ebx
    L_1002100a:
        test cl, 0x2
        jz L_1002101d
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [ebp + 0x10], 0xc0000093
        or dword ptr [eax + 0x4], 0x2
    L_1002101d:
        // test bl,cl (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x84
        _emit 0xcb
        jz L_1002102f
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [ebp + 0x10], 0xc0000091
        or dword ptr [eax + 0x4], 0x4
    L_1002102f:
        test cl, 0x4
        jz L_10021042
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [ebp + 0x10], 0xc000008e
        or dword ptr [eax + 0x4], 0x8
    L_10021042:
        test cl, 0x8
        jz L_10021055
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [ebp + 0x10], 0xc0000090
        or dword ptr [eax + 0x4], 0x10
    L_10021055:
        mov esi, dword ptr [ebp + 0xc]
        mov eax, dword ptr [ebp + 0x8]
        push 0x2
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax + 0x8]
        not ecx
        and ecx, ebx
        and edx, 0xffffffef
        shl ecx, 0x4
        or ecx, edx
        pop edi
        mov dword ptr [eax + 0x8], ecx
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x8]
        not ecx
        mov edx, dword ptr [eax + 0x8]
        and ecx, 0x4
        shl ecx, 0x1
        and edx, 0xfffffff7
        or ecx, edx
        mov dword ptr [eax + 0x8], ecx
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x8]
        not ecx
        mov edx, dword ptr [eax + 0x8]
        shr ecx, 0x1
        and ecx, 0x4
        and edx, 0xfffffffb
        or ecx, edx
        mov dword ptr [eax + 0x8], ecx
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x8]
        not ecx
        mov edx, dword ptr [eax + 0x8]
        shr ecx, 0x3
        and ecx, edi
        and edx, 0xfffffffd
        or ecx, edx
        mov dword ptr [eax + 0x8], ecx
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x8]
        not ecx
        mov edx, dword ptr [eax + 0x8]
        shr ecx, 0x5
        and ecx, ebx
        and edx, 0xfffffffe
        or ecx, edx
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [va_100214cb]
         // test bl,al (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x84
        _emit 0xc3
        jz L_100210de
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0xc], 0x10
    L_100210de:
        test al, 0x4
        jz L_100210e9
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0xc], 0x8
    L_100210e9:
        test al, 0x8
        jz L_100210f4
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0xc], 0x4
    L_100210f4:
        test al, 0x10
        jz L_100210fe
        mov ecx, dword ptr [ebp + 0x8]
        or dword ptr [ecx + 0xc], edi
    L_100210fe:
        test al, 0x20
        jz L_10021108
        mov eax, dword ptr [ebp + 0x8]
        or dword ptr [eax + 0xc], ebx
    L_10021108:
        mov eax, dword ptr [esi]
        mov ecx, 0xc00
        and eax, ecx
        jz L_10021147
        cmp eax, 0x400
        jz L_10021139
        cmp eax, 0x800
        jz L_1002112d
        cmp eax, ecx
        jnz L_1002114d
        mov eax, dword ptr [ebp + 0x8]
        or dword ptr [eax], 0x3
        jmp L_1002114d
    L_1002112d:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax]
        and ecx, 0xfffffffe
        or ecx, edi
        jmp L_10021143
    L_10021139:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax]
        and ecx, 0xfffffffd
        or ecx, ebx
    L_10021143:
        mov dword ptr [eax], ecx
        jmp L_1002114d
    L_10021147:
        mov eax, dword ptr [ebp + 0x8]
        and dword ptr [eax], 0xfffffffc
    L_1002114d:
        mov eax, dword ptr [esi]
        mov ecx, 0x300
        and eax, ecx
        jz L_10021178
        cmp eax, 0x200
        jz L_1002116b
        cmp eax, ecx
        jnz L_10021185
        mov eax, dword ptr [ebp + 0x8]
        and dword ptr [eax], 0xffffffe3
        jmp L_10021185
    L_1002116b:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax]
        and ecx, 0xffffffe7
        or ecx, 0x4
        jmp L_10021183
    L_10021178:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax]
        and ecx, 0xffffffeb
        or ecx, 0x8
    L_10021183:
        mov dword ptr [eax], ecx
    L_10021185:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [ebp + 0x14]
        and ecx, 0xfff
        mov edx, dword ptr [eax]
        shl ecx, 0x5
        and edx, 0xfffe001f
        or ecx, edx
        mov dword ptr [eax], ecx
        mov eax, dword ptr [ebp + 0x8]
        or dword ptr [eax + 0x20], ebx
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        and ecx, 0xffffffe3
        or ecx, edi
        mov dword ptr [eax + 0x20], ecx
        mov eax, dword ptr [ebp + 0x18]
        fld qword ptr [eax]
        mov eax, dword ptr [ebp + 0x8]
        fstp qword ptr [eax + 0x10]
        mov eax, dword ptr [ebp + 0x8]
        or dword ptr [eax + 0x50], ebx
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax + 0x50]
        and ecx, 0xffffffe3
        or ecx, edi
        mov edi, dword ptr [ebp + 0x1c]
        mov dword ptr [eax + 0x50], ecx
        mov eax, dword ptr [ebp + 0x8]
        fld qword ptr [edi]
        fstp qword ptr [eax + 0x40]
        call dword ptr [va_100214d9]
        lea eax, dword ptr [ebp + 0x8]
        push eax
        push ebx
        push 0x0
        push dword ptr [ebp + 0x10]
        call dword ptr [iat_1002309c]
        mov eax, dword ptr [ebp + 0x8]
        test byte ptr [eax + 0x8], 0x10
        jz L_100211ff
        and dword ptr [esi], 0xfffffffe
    L_100211ff:
        test byte ptr [eax + 0x8], 0x8
        jz L_10021208
        and dword ptr [esi], 0xfffffffb
    L_10021208:
        test byte ptr [eax + 0x8], 0x4
        jz L_10021211
        and dword ptr [esi], 0xfffffff7
    L_10021211:
        test byte ptr [eax + 0x8], 0x2
        jz L_1002121a
        and dword ptr [esi], 0xffffffef
    L_1002121a:
        test byte ptr [eax + 0x8], bl
        jz L_10021222
        and dword ptr [esi], 0xffffffdf
    L_10021222:
        mov ecx, dword ptr [eax]
        mov edx, 0xfffff3ff
        and ecx, 0x3
        sub ecx, 0x0
        jz L_10021256
        dec ecx
        jz L_1002124a
        dec ecx
        jz L_10021240
        dec ecx
        jnz L_10021258
        or byte ptr [esi + 0x1], 0xc
        jmp L_10021258
    L_10021240:
        mov ecx, dword ptr [esi]
        and ch, 0xfb
        or ch, 0x8
        jmp L_10021252
    L_1002124a:
        mov ecx, dword ptr [esi]
        and ch, 0xf7
        or ch, 0x4
    L_10021252:
        mov dword ptr [esi], ecx
        jmp L_10021258
    L_10021256:
        and dword ptr [esi], edx
    L_10021258:
        mov ecx, dword ptr [eax]
        shr ecx, 0x2
        and ecx, 0x7
        sub ecx, 0x0
        jz L_10021278
        dec ecx
        jz L_1002126f
        dec ecx
        jnz L_10021281
        and dword ptr [esi], edx
        jmp L_10021281
    L_1002126f:
        mov ecx, dword ptr [esi]
        and ecx, edx
        or ch, 0x2
        jmp L_1002127f
    L_10021278:
        mov ecx, dword ptr [esi]
        and ecx, edx
        or ch, 0x3
    L_1002127f:
        mov dword ptr [esi], ecx
    L_10021281:
        fld qword ptr [eax + 0x40]
        fstp qword ptr [edi]
        pop edi
        pop esi
        pop ebx
        pop ebp
        ret
    }
}
D3D_HOOK(0x10020fd8, crt_raise_fp_exception_10020fd8, "55 8b ec 8b 4d 08");

// Maskierte x87-Ausnahmen behandeln: je Ursache (ungenau, Unterlauf, Überlauf, Division durch null, ungültig) das
// Statusbit über 0x1002150b setzen und das Ergebnis *res ersetzen (Überlauf: größter Wert oder unendlich je Rundung,
// Unterlauf: nicht normalisiert über 0x1001ff8e). Rückgabe 1, wenn alle Ursachen behandelt sind.
// FUNCTION: D3D 0x1002128b
__declspec(naked) int __cdecl crt_handle_fp_exception_1002128b(unsigned, double*, unsigned) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0xc
        mov eax, dword ptr [ebp + 0x8]
        push ebx
        push edi
        mov edi, eax
        and edi, 0x1f
        push 0x1
        test al, 0x8
        pop ebx
        jz L_100212b6
        test byte ptr [ebp + 0x10], bl
        jz L_100212b6
        push ebx
        call dword ptr [va_1002150b]
        pop ecx
        and edi, 0xfffffff7
        jmp L_10021480
    L_100212b6:
        test al, 0x4
        jz L_100212d0
        test byte ptr [ebp + 0x10], 0x4
        jz L_100212d0
        push 0x4
        call dword ptr [va_1002150b]
        pop ecx
        and edi, 0xfffffffb
        jmp L_10021480
    L_100212d0:
        // test bl,al (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x84
        _emit 0xc3
        jz L_100213aa
        test byte ptr [ebp + 0x10], 0x8
        jz L_100213aa
        push 0x8
        call dword ptr [va_1002150b]
        pop ecx
        mov eax, 0xc00
        mov ecx, dword ptr [ebp + 0x10]
        and ecx, eax
        jz L_10021382
        cmp ecx, 0x400
        jz L_1002135a
        cmp ecx, 0x800
        jz L_10021332
        cmp ecx, eax
        jnz L_100213a2
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        push eax
        mov eax, va_1002b390
        fld qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        ja L_1002132a
        fchs
    L_1002132a:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        jmp L_100213a0
    L_10021332:
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jbe L_1002134a
        push eax
        mov eax, va_1002b380
        fld qword ptr [eax]
        pop eax
        jmp L_10021352
    L_1002134a:
        push eax
        mov eax, va_1002b390
        fld qword ptr [eax]
        pop eax
        fchs
    L_10021352:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        jmp L_100213a0
    L_1002135a:
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jbe L_10021372
        push eax
        mov eax, va_1002b390
        fld qword ptr [eax]
        pop eax
        jmp L_1002137a
    L_10021372:
        push eax
        mov eax, va_1002b380
        fld qword ptr [eax]
        pop eax
        fchs
    L_1002137a:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        jmp L_100213a0
    L_10021382:
        mov ecx, dword ptr [ebp + 0xc]
        fld qword ptr [ecx]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        push eax
        mov eax, va_1002b380
        fld qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        ja L_1002139a
        fchs
    L_1002139a:
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
    L_100213a0:
        fstp qword ptr [ecx]
    L_100213a2:
        and edi, 0xfffffffe
        jmp L_10021480
    L_100213aa:
        test al, 0x2
        jz L_10021480
        test byte ptr [ebp + 0x10], 0x10
        jz L_10021480
        push esi
        xor esi, esi
        test al, 0x10
        jz L_100213c5
        mov esi, ebx
    L_100213c5:
        mov eax, dword ptr [ebp + 0xc]
        fld qword ptr [eax]
        fstp qword ptr [ebp - 0xc]
        fld qword ptr [ebp - 0xc]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jz L_1002146e
        fld qword ptr [ebp - 0xc]
        lea eax, dword ptr [ebp - 0x4]
        push eax
        push ecx
        push ecx
        fstp qword ptr [esp]
        call dword ptr [va_1001ff8e]
        mov eax, dword ptr [ebp - 0x4]
        add esp, 0xc
        fstp qword ptr [ebp - 0xc]
        lea ecx, dword ptr [eax - 0x600]
        cmp ecx, 0xfffffbce
        jge L_10021410
        fldz
        mov esi, ebx
        fstp qword ptr [ebp - 0xc]
        jmp L_10021464
    L_10021410:
        fld qword ptr [ebp - 0xc]
        push eax
        mov eax, va_10023358
        fcomp qword ptr [eax]
        pop eax
        fnstsw ax
        sahf
        jnc L_10021422
        mov edx, ebx
        jmp L_10021424
    L_10021422:
        xor edx, edx
    L_10021424:
        mov al, byte ptr [ebp - 0x6]
        and eax, 0xf
        or al, 0x10
        mov word ptr [ebp - 0x6], ax
        mov eax, 0xfffffc03
        cmp ecx, eax
        jge L_10021458
        sub eax, ecx
    L_1002143b:
        test byte ptr [ebp - 0xc], bl
        jz L_10021446
        test esi, esi
        jnz L_10021446
        mov esi, ebx
    L_10021446:
        shr dword ptr [ebp - 0xc], 0x1
        test byte ptr [ebp - 0x8], bl
        jz L_10021452
        or byte ptr [ebp - 0x9], 0x80
    L_10021452:
        shr dword ptr [ebp - 0x8], 0x1
        dec eax
        jnz L_1002143b
    L_10021458:
        test edx, edx
        jz L_10021464
        fld qword ptr [ebp - 0xc]
        fchs
        fstp qword ptr [ebp - 0xc]
    L_10021464:
        fld qword ptr [ebp - 0xc]
        mov eax, dword ptr [ebp + 0xc]
        fstp qword ptr [eax]
        jmp L_10021470
    L_1002146e:
        mov esi, ebx
    L_10021470:
        test esi, esi
        pop esi
        jz L_1002147d
        push 0x10
        call dword ptr [va_1002150b]
        pop ecx
    L_1002147d:
        and edi, 0xfffffffd
    L_10021480:
        test byte ptr [ebp + 0x8], 0x10
        jz L_10021497
        test byte ptr [ebp + 0x10], 0x20
        jz L_10021497
        push 0x20
        call dword ptr [va_1002150b]
        pop ecx
        and edi, 0xffffffef
    L_10021497:
        xor eax, eax
        test edi, edi
        pop edi
        pop ebx
        setz al
        leave
        ret
    }
}
D3D_HOOK(0x1002128b, crt_handle_fp_exception_1002128b, "55 8b ec 83 ec 0c");

// x87-Statuswort (FSTSW), vorzeichenerweitert.
// FUNCTION: D3D 0x100214cb
__declspec(naked) int __cdecl crt_fstsw_100214cb() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        fstsw word ptr [ebp - 0x2]
        movsx eax, word ptr [ebp - 0x2]
        leave
        ret
    }
}
D3D_HOOK(0x100214cb, crt_fstsw_100214cb, "55 8b ec 51 9b dd 7d fe");

// x87-Statuswort lesen und Ausnahmen löschen (FNSTSW, FNCLEX).
// FUNCTION: D3D 0x100214d9
__declspec(naked) int __cdecl crt_fnstsw_fnclex_100214d9() {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        fnstsw word ptr [ebp - 0x2]
        fnclex
        movsx eax, word ptr [ebp - 0x2]
        leave
        ret
    }
}
D3D_HOOK(0x100214d9, crt_fnstsw_fnclex_100214d9, "55 8b ec 51 dd 7d fe");

// Steuerwort: Bits unter mask durch bits ersetzen (FLDCW), Rückgabe das alte Steuerwort.
// FUNCTION: D3D 0x100214e8
__declspec(naked) int __cdecl crt_fldcw_mask_100214e8(int, int) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        fstcw word ptr [ebp - 0x4]
        mov eax, dword ptr [ebp + 0xc]
        mov ecx, eax
        and eax, dword ptr [ebp + 0x8]
        not ecx
        and ecx, dword ptr [ebp - 0x4]
        or ecx, eax
        mov dword ptr [ebp + 0xc], ecx
        fldcw word ptr [ebp + 0xc]
        movsx eax, word ptr [ebp - 0x4]
        leave
        ret
    }
}
D3D_HOOK(0x100214e8, crt_fldcw_mask_100214e8, "55 8b ec 51 9b d9 7d fc");

// x87-Ausnahmen wirklich auslösen (je Bit eine Rechnung mit den Konstanten 0x1002b63c, 0x1002b648, 1/0, FLDPI).
// FUNCTION: D3D 0x1002150b
__declspec(naked) void __cdecl crt_fpu_raise_exceptions_1002150b(int) {
    __asm {
        push ebp
        mov ebp, esp
        push ecx
        push ecx
        mov cl, byte ptr [ebp + 0x8]
        test cl, 0x1
        jz L_10021522
        push eax
        mov eax, va_1002b63c
        fld tbyte ptr [eax]
        pop eax
        fistp dword ptr [ebp + 0x8]
        wait
    L_10021522:
        test cl, 0x8
        jz L_10021537
        fstsw ax
        push eax
        mov eax, va_1002b63c
        fld tbyte ptr [eax]
        pop eax
        fstp qword ptr [ebp - 0x8]
        wait
        fstsw ax
    L_10021537:
        test cl, 0x10
        jz L_10021546
        push eax
        mov eax, va_1002b648
        fld tbyte ptr [eax]
        pop eax
        fstp qword ptr [ebp - 0x8]
        wait
    L_10021546:
        test cl, 0x4
        jz L_10021554
        fldz
        fld1
        fdivrp st(1), st
        fstp st
        wait
    L_10021554:
        test cl, 0x20
        jz L_1002155f
        fldpi
        fstp qword ptr [ebp - 0x8]
        wait
    L_1002155f:
        leave
        ret
    }
}
D3D_HOOK(0x1002150b, crt_fpu_raise_exceptions_1002150b, "55 8b ec 51 51 8a 4d 08");

// Dateigröße setzen: verlängern durch Schreiben von Nullblöcken (0x1000 Byte, binär über 0x100219d0), kürzen über
// SetEndOfFile; Dateizeiger danach zurück. Rückgabe 0 oder -1 (errno 9 bzw. 0xd).
// FUNCTION: D3D 0x10021561
__declspec(naked) int __cdecl crt_chsize_10021561(int, long) {
    __asm {
        push ebp
        mov ebp, esp
        mov eax, 0x1000
        call dword ptr [va_100175e0]
        push ebx
        mov ebx, dword ptr [ebp + 0x8]
        push esi
        xor esi, esi
        push eax
        mov eax, va_100d3780
        cmp ebx, dword ptr [eax]
        pop eax
        jnc L_10021696
        mov eax, ebx
        mov ecx, ebx
        sar eax, 0x5
        and ecx, 0x1f
        push ecx
        mov ecx, va_100d3680
        mov eax, dword ptr [ecx + eax*4]
        pop ecx
        test byte ptr [eax + ecx*8 + 0x4], 0x1
        jz L_10021696
        push 0x1
        push esi
        push ebx
        call dword ptr [va_1001a912]
        add esp, 0xc
        cmp eax, -0x1
        mov dword ptr [ebp + 0x8], eax
        jz L_100216a0
        push 0x2
        push esi
        push ebx
        call dword ptr [va_1001a912]
        add esp, 0xc
        cmp eax, -0x1
        jz L_100216a0
        push edi
        mov edi, dword ptr [ebp + 0xc]
        sub edi, eax
        test edi, edi
        jle L_10021643
        push 0x1000
        lea eax, dword ptr [ebp - 0x1000]
        push esi
        push eax
        call dword ptr [va_100197b0]
        push 0x8000
        push ebx
        call dword ptr [va_100219d0]
        add esp, 0x14
        mov dword ptr [ebp + 0xc], eax
    L_100215f7:
        mov eax, 0x1000
        cmp edi, eax
        jge L_10021602
        mov eax, edi
    L_10021602:
        push eax
        lea eax, dword ptr [ebp - 0x1000]
        push eax
        push ebx
        call dword ptr [va_1001ab7a]
        add esp, 0xc
        cmp eax, -0x1
        jz L_10021620
        sub edi, eax
        test edi, edi
        jle L_10021636
        jmp L_100215f7
    L_10021620:
        push eax
        mov eax, va_100cab68
        cmp dword ptr [eax], 0x5
        pop eax
        jnz L_10021633
        push eax
        mov eax, va_100cab64
        mov dword ptr [eax], 0xd
        pop eax
    L_10021633:
        or esi, 0xffffffff
    L_10021636:
        push dword ptr [ebp + 0xc]
        push ebx
        call dword ptr [va_100219d0]
        pop ecx
        pop ecx
        jmp L_10021683
    L_10021643:
        jge L_10021683
        push 0x0
        push dword ptr [ebp + 0xc]
        push ebx
        call dword ptr [va_1001a912]
        push ebx
        call dword ptr [va_1001eada]
        add esp, 0x10
        push eax
        call dword ptr [iat_10023098]
        mov esi, eax
        neg esi
        sbb esi, esi
        neg esi
        dec esi
        cmp esi, -0x1
        jnz L_10021683
        push eax
        mov eax, va_100cab64
        mov dword ptr [eax], 0xd
        pop eax
        call dword ptr [iat_10023058]
        push ecx
        mov ecx, va_100cab68
        mov dword ptr [ecx], eax
        pop ecx
    L_10021683:
        push 0x0
        push dword ptr [ebp + 0x8]
        push ebx
        call dword ptr [va_1001a912]
        add esp, 0xc
        mov eax, esi
        pop edi
        jmp L_100216a3
    L_10021696:
        push eax
        mov eax, va_100cab64
        mov dword ptr [eax], 0x9
        pop eax
    L_100216a0:
        or eax, 0xffffffff
    L_100216a3:
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x10021561, crt_chsize_10021561, "55 8b ec b8 00 10 00 00");

// 12-Byte-Gleitkomma a *= b mit Rundung (halb gerade über das untere Wort), Über-/Unterlauf auf unendlich bzw. null.
// FUNCTION: D3D 0x10021734
__declspec(naked) void __cdecl crt_ld12_mul_10021734(uint8_t*, const uint8_t*) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0x24
        push ebx
        mov ebx, dword ptr [ebp + 0xc]
        push esi
        mov esi, dword ptr [ebp + 0x8]
        mov cx, word ptr [ebx + 0xa]
        xor eax, eax
        push edi
        mov dword ptr [ebp - 0x14], eax
        mov dword ptr [ebp - 0x24], eax
        mov dword ptr [ebp - 0x20], eax
        mov dword ptr [ebp - 0x1c], eax
        mov ax, word ptr [esi + 0xa]
        mov edi, ecx
        mov edx, 0x7fff
        xor edi, eax
        and eax, edx
        and ecx, edx
        and edi, 0x8000
        cmp ax, 0x7fff
        lea edx, dword ptr [ecx + eax*1]
        mov dword ptr [ebp + 0x8], edx
        jnc L_10021934
        cmp cx, 0x7fff
        jnc L_10021934
        cmp dx, 0xbffd
        ja L_10021934
        cmp dx, 0x3fbf
        ja L_1002179d
        xor eax, eax
        jmp L_100217d7
    L_1002179d:
        test ax, ax
        mov edx, 0x7fffffff
        jnz L_100217bf
        inc dword ptr [ebp + 0x8]
        test dword ptr [esi + 0x8], edx
        jnz L_100217bf
        xor eax, eax
        cmp dword ptr [esi + 0x4], eax
        jnz L_100217c1
        cmp dword ptr [esi], eax
        jnz L_100217c1
        jmp L_1002192e
    L_100217bf:
        xor eax, eax
    L_100217c1:
        cmp cx, ax
        jnz L_100217e4
        inc dword ptr [ebp + 0x8]
        test dword ptr [ebx + 0x8], edx
        jnz L_100217e4
        cmp dword ptr [ebx + 0x4], eax
        jnz L_100217e4
        cmp dword ptr [ebx], eax
        jnz L_100217e4
    L_100217d7:
        mov dword ptr [esi + 0x8], eax
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi], eax
        jmp L_1002194f
    L_100217e4:
        mov dword ptr [ebp - 0x10], eax
        lea eax, dword ptr [ebp - 0x20]
        mov dword ptr [ebp - 0x4], eax
        mov dword ptr [ebp + 0xc], 0x5
    L_100217f4:
        mov eax, dword ptr [ebp - 0x10]
        add eax, eax
        cmp dword ptr [ebp + 0xc], 0x0
        jle L_10021848
        add eax, esi
        lea ecx, dword ptr [ebx + 0x8]
        mov dword ptr [ebp - 0x8], eax
        mov eax, dword ptr [ebp + 0xc]
        mov dword ptr [ebp - 0xc], ecx
        mov dword ptr [ebp - 0x18], eax
    L_10021810:
        mov eax, dword ptr [ebp - 0x8]
        mov ecx, dword ptr [ebp - 0xc]
        movzx eax, word ptr [eax]
        movzx ecx, word ptr [ecx]
        imul eax, ecx
        mov ecx, dword ptr [ebp - 0x4]
        add ecx, -0x4
        push ecx
        push eax
        push dword ptr [ecx]
        call dword ptr [va_10020435]
        add esp, 0xc
        test eax, eax
        jz L_1002183b
        mov eax, dword ptr [ebp - 0x4]
        inc word ptr [eax]
    L_1002183b:
        add dword ptr [ebp - 0x8], 0x2
        sub dword ptr [ebp - 0xc], 0x2
        dec dword ptr [ebp - 0x18]
        jnz L_10021810
    L_10021848:
        add dword ptr [ebp - 0x4], 0x2
        inc dword ptr [ebp - 0x10]
        dec dword ptr [ebp + 0xc]
        cmp dword ptr [ebp + 0xc], 0x0
        jg L_100217f4
        add dword ptr [ebp + 0x8], 0xc002
        cmp word ptr [ebp + 0x8], 0x0
        jle L_1002188b
    L_10021866:
        test byte ptr [ebp - 0x19], 0x80
        jnz L_10021884
        lea eax, dword ptr [ebp - 0x24]
        push eax
        call dword ptr [va_100204b4]
        add dword ptr [ebp + 0x8], 0xffff
        pop ecx
        cmp word ptr [ebp + 0x8], 0x0
        jg L_10021866
    L_10021884:
        cmp word ptr [ebp + 0x8], 0x0
        jg L_100218c4
    L_1002188b:
        add dword ptr [ebp + 0x8], 0xffff
        cmp word ptr [ebp + 0x8], 0x0
        jge L_100218c4
        movsx eax, word ptr [ebp + 0x8]
        neg eax
        add dword ptr [ebp + 0x8], eax
        mov ebx, eax
    L_100218a4:
        test byte ptr [ebp - 0x24], 0x1
        jz L_100218ad
        inc dword ptr [ebp - 0x14]
    L_100218ad:
        lea eax, dword ptr [ebp - 0x24]
        push eax
        call dword ptr [va_100204e2]
        dec ebx
        pop ecx
        jnz L_100218a4
        cmp dword ptr [ebp - 0x14], 0x0
        jz L_100218c4
        or byte ptr [ebp - 0x24], 0x1
    L_100218c4:
        cmp word ptr [ebp - 0x24], 0x8000
        ja L_100218db
        mov eax, dword ptr [ebp - 0x24]
        and eax, 0x1ffff
        cmp eax, 0x18000
        jnz L_10021910
    L_100218db:
        cmp dword ptr [ebp - 0x22], -0x1
        jnz L_1002190d
        and dword ptr [ebp - 0x22], 0x0
        cmp dword ptr [ebp - 0x1e], -0x1
        jnz L_10021908
        and dword ptr [ebp - 0x1e], 0x0
         // cmp word ptr [ebp + -0x1a],0xffff (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x66
        _emit 0x81
        _emit 0x7d
        _emit 0xe6
        _emit 0xff
        _emit 0xff
        jnz L_10021902
        inc dword ptr [ebp + 0x8]
        mov word ptr [ebp - 0x1a], 0x8000
        jmp L_10021910
    L_10021902:
        inc word ptr [ebp - 0x1a]
        jmp L_10021910
    L_10021908:
        inc dword ptr [ebp - 0x1e]
        jmp L_10021910
    L_1002190d:
        inc dword ptr [ebp - 0x22]
    L_10021910:
        mov eax, dword ptr [ebp + 0x8]
        cmp ax, 0x7fff
        jnc L_10021934
        mov cx, word ptr [ebp - 0x22]
        or eax, edi
        mov word ptr [esi], cx
        mov ecx, dword ptr [ebp - 0x20]
        mov dword ptr [esi + 0x2], ecx
        mov ecx, dword ptr [ebp - 0x1c]
        mov dword ptr [esi + 0x6], ecx
    L_1002192e:
        mov word ptr [esi + 0xa], ax
        jmp L_1002194f
    L_10021934:
        neg di
        sbb edi, edi
        and dword ptr [esi + 0x4], 0x0
        and edi, 0x80000000
        add edi, 0x7fff8000
        and dword ptr [esi], 0x0
        mov dword ptr [esi + 0x8], edi
    L_1002194f:
        pop edi
        pop esi
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x10021734, crt_ld12_mul_10021734, "55 8b ec 83 ec 24");

// ld *= 10^pow über die Tabellen 0x1002b600 (positiv) und 0x1002b760 (negativ), je Achtergruppe 0x54 Byte.
// keep_low == 0: unteres Wort vorher löschen.
// FUNCTION: D3D 0x10021954
__declspec(naked) void __cdecl crt_ld12_mul_pow10_10021954(uint8_t*, int, int) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0xc
        push ebx
        mov ebx, va_1002b660
        xor ecx, ecx
        sub ebx, 0x60
        cmp dword ptr [ebp + 0xc], ecx
        jz L_100219cd
        jge L_1002197c
        mov eax, dword ptr [ebp + 0xc]
        mov ebx, va_1002b7c0
        neg eax
        mov dword ptr [ebp + 0xc], eax
        sub ebx, 0x60
    L_1002197c:
        cmp dword ptr [ebp + 0x10], ecx
        jnz L_10021987
        mov eax, dword ptr [ebp + 0x8]
        mov word ptr [eax], cx
    L_10021987:
        cmp dword ptr [ebp + 0xc], ecx
        jz L_100219cd
        push esi
        push edi
    L_1002198e:
        mov eax, dword ptr [ebp + 0xc]
        add ebx, 0x54
        sar dword ptr [ebp + 0xc], 0x3
        and eax, 0x7
        cmp eax, ecx
        jz L_100219c6
        lea eax, dword ptr [eax + eax*2]
        cmp word ptr [ebx + eax*4], 0x8000
        lea esi, dword ptr [ebx + eax*4]
        jc L_100219b9
        lea edi, dword ptr [ebp - 0xc]
        movsd
        movsd
        movsd
        dec dword ptr [ebp - 0xa]
        lea esi, dword ptr [ebp - 0xc]
    L_100219b9:
        push esi
        push dword ptr [ebp + 0x8]
        call dword ptr [va_10021734]
        pop ecx
        pop ecx
        xor ecx, ecx
    L_100219c6:
        cmp dword ptr [ebp + 0xc], ecx
        jnz L_1002198e
        pop edi
        pop esi
    L_100219cd:
        pop ebx
        leave
        ret
    }
}
D3D_HOOK(0x10021954, crt_ld12_mul_pow10_10021954, "55 8b ec 83 ec 0c");

// strcmpi: Vergleich ohne Groß-/Kleinschreibung, ohne Gebietsschema (0x100cad30 == 0) A-Z als a-z, sonst beide Zeichen
// über 0x1001dc4d abbilden und vergleichen.
// FUNCTION: D3D 0x10022ba0
__declspec(naked) int __cdecl fn_10022ba0(const char*, const char*) {
    __asm {
        push ebp
        mov ebp, esp
        push edi
        push esi
        push ebx
        mov esi, dword ptr [ebp + 0xc]
        mov edi, dword ptr [ebp + 0x8]
        mov eax, va_100cad28
        cmp dword ptr [eax + 0x8], 0x0
        jnz L_10022bf3
        mov al, 0xff
        // mov edi,edi (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x8b
        _emit 0xff
    L_10022bbc:
        or al, al
        jz L_10022bee
        mov al, byte ptr [esi]
        inc esi
        mov ah, byte ptr [edi]
        inc edi
             // cmp ah,al (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xc4
        jz L_10022bbc
        sub al, 0x41
        cmp al, 0x1a
        sbb cl, cl
        and cl, 0x20
        add al, cl
        add al, 0x41
         // xchg al,ah (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x86
        _emit 0xe0
        sub al, 0x41
        cmp al, 0x1a
        sbb cl, cl
        and cl, 0x20
        add al, cl
        add al, 0x41
         // cmp al,ah (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xe0
        jz L_10022bbc
        sbb al, al
        sbb al, 0xff
    L_10022bee:
        movsx eax, al
        jmp L_10022c27
    L_10022bf3:
        mov eax, 0xff
        xor ebx, ebx
             // mov edi,edi (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x8b
        _emit 0xff
    L_10022bfc:
        or al, al
        jz L_10022c27
        mov al, byte ptr [esi]
        inc esi
        mov bl, byte ptr [edi]
        inc edi
             // cmp al,bl (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xd8
        jz L_10022bfc
        push eax
        push ebx
        call dword ptr [va_1001dc4d]
        mov ebx, eax
        add esp, 0x4
        call dword ptr [va_1001dc4d]
        add esp, 0x4
         // cmp bl,al (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xc3
        jz L_10022bfc
        sbb eax, eax
        sbb eax, -0x1
    L_10022c27:
        pop ebx
        pop esi
        pop edi
        leave
        ret
    }
}
D3D_HOOK(0x10022ba0, fn_10022ba0, "55 8b ec 57 56 53");

// strnicmp: wie 0x10022ba0, höchstens n Zeichen.
// FUNCTION: D3D 0x10022c30
__declspec(naked) int __cdecl fn_10022c30(const char*, const char*, size_t) {
    __asm {
        push ebp
        mov ebp, esp
        push edi
        push esi
        push ebx
        mov ecx, dword ptr [ebp + 0x10]
        or ecx, ecx
        jz L_10022cd6
        mov esi, dword ptr [ebp + 0x8]
        mov edi, dword ptr [ebp + 0xc]
        mov eax, va_100cad28
        cmp dword ptr [eax + 0x8], 0x0
        jnz L_10022c96
        mov bh, 0x41
        mov bl, 0x5a
        mov dh, 0x20
        // lea ecx,[ecx] (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x8d
        _emit 0x49
        _emit 0x00
    L_10022c5c:
        mov ah, byte ptr [esi]
        or ah, ah
        mov al, byte ptr [edi]
        jz L_10022c85
        or al, al
        jz L_10022c85
        inc esi
        inc edi
             // cmp ah,bh (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xfc
        jc L_10022c74
                 // cmp ah,bl (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xdc
        ja L_10022c74
        add ah, dh
    L_10022c74:
        // cmp al,bh (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xf8
        jc L_10022c7e
            // cmp al,bl (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xd8
        ja L_10022c7e
        add al, dh
    L_10022c7e:
        // cmp ah,al (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xc4
        jnz L_10022c8b
        dec ecx
        jnz L_10022c5c
    L_10022c85:
        xor ecx, ecx
             // cmp ah,al (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x38
        _emit 0xc4
        jz L_10022cd6
    L_10022c8b:
        mov ecx, 0xffffffff
        jc L_10022cd6
        neg ecx
        jmp L_10022cd6
    L_10022c96:
        xor eax, eax
        xor ebx, ebx
             // mov edi,edi (Rohbytes, MASM wählt eine andere Kodierung)
        _emit 0x8b
        _emit 0xff
    L_10022c9c:
        mov al, byte ptr [esi]
        or eax, eax
        mov bl, byte ptr [edi]
        jz L_10022cc7
        or ebx, ebx
        jz L_10022cc7
        inc esi
        inc edi
        push ecx
        push eax
        push ebx
        call dword ptr [va_1001dc4d]
        mov ebx, eax
        add esp, 0x4
        call dword ptr [va_1001dc4d]
        add esp, 0x4
        pop ecx
        cmp eax, ebx
        jnz L_10022ccd
        dec ecx
        jnz L_10022c9c
    L_10022cc7:
        xor ecx, ecx
        cmp eax, ebx
        jz L_10022cd6
    L_10022ccd:
        mov ecx, 0xffffffff
        jc L_10022cd6
        neg ecx
    L_10022cd6:
        mov eax, ecx
        pop ebx
        pop esi
        pop edi
        leave
        ret
    }
}
D3D_HOOK(0x10022c30, fn_10022c30, "55 8b ec 57 56 53");

// Letztes Vorkommen von ch (auch das Endnullbyte) per REPNE SCASB rückwärts.
// FUNCTION: D3D 0x10022d00
__declspec(naked) char* __cdecl crt_strrchr_10022d00(const char*, int) {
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
        jz L_10022d21
        xor eax, eax
        jmp L_10022d23
    L_10022d21:
        mov eax, edi
    L_10022d23:
        cld
        pop edi
        leave
        ret
    }
}
D3D_HOOK(0x10022d00, crt_strrchr_10022d00, "55 8b ec 57 8b 7d 08");
