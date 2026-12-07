// CRT-Funktionen der D3D.dll aus 0x10018c00 bis 0x1001ae4a, nachgebaut aus der Disassembly, Beleg ghidra/dump.py
// <adresse> --modul D3D. Enthalten: Gleitkomma-Ausgabe (e, f, g), Formatierungskern hinter _vsnprintf/fprintf mit
// seinen Schreibhilfen, memset, Speichermangel-Handler, lseek, write, Puffer anlegen, isatty.
// Heap-Start, -Ende und -Interna sowie die Handle-Tabelle stehen seit #3175 in crt_d3d_5.cpp und crt_d3d_6.cpp.
#include <windows.h>

#include <cstdarg>
#include <cstddef>
#include <cstdint>

#include "../hook.h"

namespace {

template <class T = uint32_t>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

// Originalfunktionen der DLL-CRT (Namen nach dem Gegenstück in der Exe, wo es eines gibt).
auto crt_str_to_double_1001e0aa() {
    return d3d::orig<int __cdecl(uint32_t*, const char*)>(0x1001e0aa);
}
auto crt_str_to_float_1001e0d7() {
    return d3d::orig<int __cdecl(uint32_t*, const char*)>(0x1001e0d7);
}
// Zerlegt einen double (als zwei Doppelworte auf dem Stapel) in Vorzeichen, Exponent, Flag, Ziffern.
auto crt_fltout_1001e17b() {
    return d3d::orig<int* __cdecl(uint32_t, uint32_t)>(0x1001e17b);
}
auto crt_fptostr_1001e104() {
    return d3d::orig<int __cdecl(char*, int, int*)>(0x1001e104);
}
auto crt_strcpy_1001d1a0() {
    return d3d::orig<char* __cdecl(char*, const char*)>(0x1001d1a0);
}
auto crt_strlen_1001b900() {
    return d3d::orig<size_t __cdecl(const char*)>(0x1001b900);
}
auto crt_memmove_1001e2a0() {
    return d3d::orig<void* __cdecl(void*, const void*, size_t)>(0x1001e2a0);
}
auto crt_flsbuf_100177dd() {
    return d3d::orig<int __cdecl(int, void*)>(0x100177dd);
}
auto crt_wctomb_1001e5de() {
    return d3d::orig<int __cdecl(char*, uint16_t)>(0x1001e5de);
}
auto crt_get_osfhandle_1001eada() {
    return d3d::orig<intptr_t __cdecl(unsigned)>(0x1001eada);
}
auto crt_map_oserr_1001befe() {
    return d3d::orig<void __cdecl(DWORD)>(0x1001befe);
}
auto crt_malloc_10018991() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10018991);
}

// Zustand der Gleitkomma-Ausgabe
int*& g_cvt_strflt_100cab40() {
    return d3d::global<int*>(0x100cab40);
}  // Ergebnis von 0x1001e17b aus %g
uint8_t& g_cvt_flag_100cab44() {
    return d3d::global<uint8_t>(0x100cab44);
}  // 1: Ziffern liegen schon vor
int& g_cvt_exp_100cab48() {
    return d3d::global<int>(0x100cab48);
}  // Exponent - 1
uint8_t& g_cvt_rounded_100cab4c() {
    return d3d::global<uint8_t>(0x100cab4c);
}  // Rundung hat den Exponenten erhöht
char& g_decimal_point_1002b150() {
    return d3d::global<char>(0x1002b150);
}
const char* g_exp_template_100233a0() {
    return &d3d::global<const char>(0x100233a0);
}  // "e+000"

using NewHandlerFn = int(__cdecl*)(size_t);
NewHandlerFn& g_new_handler_100cab50() {
    return d3d::global<NewHandlerFn>(0x100cab50);
}
int& g_buffers_allocated_100cab5c() {
    return d3d::global<int>(0x100cab5c);
}
int& g_errno_100cab64() {
    return d3d::global<int>(0x100cab64);
}
DWORD& g_doserrno_100cab68() {
    return d3d::global<DWORD>(0x100cab68);
}

// Handle-Tabelle: 32 Einträge zu 8 Byte je Block (+0 Win32-Handle, +4 Flags), Blockzeiger ab 0x100d3680,
// Anzahl der Deskriptoren in 0x100d3780.
uint8_t** g_osfile_blocks_100d3680() {
    return &d3d::global<uint8_t*>(0x100d3680);
}
uint32_t& g_osfile_count_100d3780() {
    return d3d::global<uint32_t>(0x100d3780);
}
uint8_t*& osfile_block(unsigned fh) {
    return g_osfile_blocks_100d3680()[static_cast<int>(fh) >> 5];
}
int osfile_offset(unsigned fh) {
    return static_cast<int>((fh & 0x1f) << 3);
}

// Formatierungskern
uint8_t*& g_lead_table_1002af40() {
    return d3d::global<uint8_t*>(0x1002af40);
}  // 2 Byte je Zeichen, 0x80 = Führungsbyte
// unteres Halbbyte = Zeichenklasse (Index Zeichen - 0x20), oberes Halbbyte = Folgezustand (Index Klasse * 8 + Zustand)
int8_t* g_printf_table_100233a8() {
    return &d3d::global<int8_t>(0x100233a8);
}
const char*& g_null_str_10028968() {
    return d3d::global<const char*>(0x10028968);
}  // "(null)"
const uint16_t*& g_null_wstr_1002896c() {
    return d3d::global<const uint16_t*>(0x1002896c);
}  // L"(null)"
using FpFormatFn = void(__cdecl*)(void* value, char* buf, int conv, int prec, int caps);
using FpFixupFn = void(__cdecl*)(char* buf);
FpFormatFn& g_fp_format_10028950() {
    return d3d::global<FpFormatFn>(0x10028950);
}
FpFixupFn& g_fp_crop_zeros_10028954() {
    return d3d::global<FpFixupFn>(0x10028954);
}  // bei 'g' ohne '#'
FpFixupFn& g_fp_force_point_1002895c() {
    return d3d::global<FpFixupFn>(0x1002895c);
}  // bei '#' und Genauigkeit 0

// FLD/FSTP wie im Original vor dem Aufruf von 0x1001e17b (ein SNaN wird dabei zum QNaN).
void load_double(const double* pd, uint32_t* dst) {
    __asm {
        mov eax, pd
        fld qword ptr [eax]
        mov eax, dst
        fstp qword ptr [eax]
    }
}

int* fltout(const double* pd) {
    uint32_t d[2];
    load_double(pd, d);
    return crt_fltout_1001e17b()(d[0], d[1]);
}

}  // namespace

void* __cdecl crt_memset_100197b0(void*, int, size_t);  // Nachbau weiter unten

// Gelesenen Zahlentext für scanf zuweisen: flag != 0 als double (8 Byte), sonst als float (4 Byte) nach argument.
// EAX ist am Ende argument.
// FUNCTION: D3D 0x10018c23
char* __cdecl crt_fassign_10018c23(int flag, char* argument, const char* number) {
    if (flag != 0) {
        uint32_t d[2];
        crt_str_to_double_1001e0aa()(d, number);
        reinterpret_cast<uint32_t*>(argument)[0] = d[0];
        reinterpret_cast<uint32_t*>(argument)[1] = d[1];
        return argument;
    }
    uint32_t v;
    crt_str_to_float_1001e0d7()(&v, number);
    *reinterpret_cast<uint32_t*>(argument) = v;
    return argument;
}
D3D_HOOK(0x10018c23, crt_fassign_10018c23, "55 8b ec 51 51 83 7d 08 00");

// Zeichenkette ab s um n Zeichen nach hinten schieben (mit Abschluss). Bei n == 0 lässt das Original EAX
// unverändert, hier kommt 0 zurück.
// FUNCTION: D3D 0x10018f79
char* __cdecl crt_shift_right_10018f79(char* s, int n) {
    if (n == 0) return nullptr;
    return static_cast<char*>(crt_memmove_1001e2a0()(s + n, s, crt_strlen_1001b900()(s) + 1));
}
D3D_HOOK(0x10018f79, crt_shift_right_10018f79, "57 8b 7c 24 0c 85 ff");

// Ausgabe im e-Format: Ziffern über 0x1001e17b/0x1001e104 (oder schon vorhanden, Flag 0x100cab44), Dezimalpunkt
// hinter die erste Ziffer, Exponent aus "e+000" mit bis zu drei Stellen; caps setzt 'E'.
// FUNCTION: D3D 0x10018c61
char* __cdecl crt_cftoe_10018c61(const double* pd, char* buf, int prec, int caps) {
    const int* flt;
    if (g_cvt_flag_100cab44() != 0) {
        flt = g_cvt_strflt_100cab40();
        crt_shift_right_10018f79(buf + (flt[0] == '-'), prec > 0);
    } else {
        int* f = fltout(pd);
        flt = f;
        crt_fptostr_1001e104()(buf + (prec > 0) + (f[0] == '-'), prec + 1, f);
    }
    char* p = buf;
    if (flt[0] == '-') *p++ = '-';
    if (prec > 0) {
        p[0] = p[1];
        ++p;
        *p = g_decimal_point_1002b150();
    }
    char* e = crt_strcpy_1001d1a0()(p + prec + (g_cvt_flag_100cab44() == 0), g_exp_template_100233a0());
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
D3D_HOOK(0x10018c61, crt_cftoe_10018c61, "55 8b ec 80 3d 44 ab 0c 10 00");

// Ausgabe im f-Format: Ganzzahlteil (oder "0"), Dezimalpunkt, führende Nullen bei negativem Exponenten (höchstens
// prec, mit Flag 0x100cab44 alle).
// FUNCTION: D3D 0x10018d65
char* __cdecl crt_cftof_10018d65(const double* pd, char* buf, int prec) {
    const int* flt;
    if (g_cvt_flag_100cab44() != 0) {
        flt = g_cvt_strflt_100cab40();
        const int exp = g_cvt_exp_100cab48();
        if (exp == prec) {
            char* z = buf + (flt[0] == '-') + exp;
            z[0] = '0';
            z[1] = 0;
        }
    } else {
        int* f = fltout(pd);
        flt = f;
        crt_fptostr_1001e104()(buf + (f[0] == '-'), f[1] + prec, f);
    }
    char* p = buf;
    if (flt[0] == '-') {
        *buf = '-';
        p = buf + 1;
    }
    if (flt[1] > 0) {
        p += flt[1];
    } else {
        crt_shift_right_10018f79(p, 1);
        *p++ = '0';
    }
    if (prec > 0) {
        crt_shift_right_10018f79(p, 1);
        *p++ = g_decimal_point_1002b150();
        const int d = flt[1];
        if (d < 0) {
            int n = prec;
            if (g_cvt_flag_100cab44() != 0 || n >= -d) n = -d;
            crt_shift_right_10018f79(p, n);
            crt_memset_100197b0(p, '0', static_cast<size_t>(n));
        }
    }
    return buf;
}
D3D_HOOK(0x10018d65, crt_cftof_10018d65, "80 3d 44 ab 0c 10 00 53");

// e-Format mit schon umgewandelten Ziffern (Flag 0x100cab44 für die Dauer des Aufrufs)
// FUNCTION: D3D 0x10018ede
char* __cdecl crt_cftoe_g_10018ede(const double* pd, char* buf, int prec, int caps) {
    g_cvt_flag_100cab44() = 1;
    char* r = crt_cftoe_10018c61(pd, buf, prec, caps);
    g_cvt_flag_100cab44() = 0;
    return r;
}
D3D_HOOK(0x10018ede, crt_cftoe_g_10018ede, "ff 74 24 10 c6 05 44 ab 0c 10 01");

// f-Format mit schon umgewandelten Ziffern
// FUNCTION: D3D 0x10018f05
char* __cdecl crt_cftof_g_10018f05(const double* pd, char* buf, int prec) {
    g_cvt_flag_100cab44() = 1;
    char* r = crt_cftof_10018d65(pd, buf, prec);
    g_cvt_flag_100cab44() = 0;
    return r;
}
D3D_HOOK(0x10018f05, crt_cftof_g_10018f05, "ff 74 24 0c c6 05 44 ab 0c 10 01");

// %g: Ziffern mit prec Stellen erzeugen, Exponent merken; liegt er unter -4 oder ab prec, e-Format, sonst f-Format
// (hat die Rundung den Exponenten erhöht, fällt die letzte Ziffer weg). EAX = Ergebnis des gewählten Formats.
// FUNCTION: D3D 0x10018e43
char* __cdecl crt_cftog_10018e43(const double* pd, char* buf, int prec, int caps) {
    int* f = fltout(pd);
    g_cvt_strflt_100cab40() = f;
    g_cvt_exp_100cab48() = f[1] - 1;
    char* q = buf + (f[0] == '-');
    crt_fptostr_1001e104()(q, prec, f);
    const int* flt = g_cvt_strflt_100cab40();
    const uint8_t rounded = g_cvt_exp_100cab48() < flt[1] - 1 ? 1 : 0;
    g_cvt_rounded_100cab4c() = rounded;
    const int exp = flt[1] - 1;
    g_cvt_exp_100cab48() = exp;
    if (exp < -4 || exp >= prec) return crt_cftoe_g_10018ede(pd, buf, prec, caps);
    if (rounded != 0) {
        char* s = q;
        while (*s++ != 0) {
        }
        s[-2] = 0;
    }
    return crt_cftof_g_10018f05(pd, buf, prec);
}
D3D_HOOK(0x10018e43, crt_cftog_10018e43, "55 8b ec 53 56 57 8b 7d 08");

// Gleitkommazahl formatieren: 'e'/'E' wissenschaftlich, 'f' Festkomma, sonst %g.
// FUNCTION: D3D 0x10018f28
char* __cdecl crt_cfltcvt_10018f28(const double* arg, char* buf, int fmt, int prec, int caps) {
    if (fmt == 'e' || fmt == 'E') return crt_cftoe_10018c61(arg, buf, prec, caps);
    if (fmt == 'f') return crt_cftof_10018d65(arg, buf, prec);
    return crt_cftog_10018e43(arg, buf, prec, caps);
}
D3D_HOOK(0x10018f28, crt_cfltcvt_10018f28, "55 8b ec 83 7d 10 65");

// va_arg: Zeiger um 4 bzw. 8 Byte weiterschieben und den davor liegenden Wert liefern
// FUNCTION: D3D 0x1001977d
int __cdecl crt_va_arg4_1001977d(uint8_t** ap) {
    *ap += 4;
    return *reinterpret_cast<int*>(*ap - 4);
}
D3D_HOOK(0x1001977d, crt_va_arg4_1001977d, "8b 44 24 04 83 00 04 8b 00");

// FUNCTION: D3D 0x1001978a
int64_t __cdecl crt_va_arg8_1001978a(uint8_t** ap) {
    *ap += 8;
    return *reinterpret_cast<int64_t*>(*ap - 8);
}
D3D_HOOK(0x1001978a, crt_va_arg8_1001978a, "8b 44 24 04 83 00 08 8b 08");

// Wie oben mit 16-Bit-Wert; in EAX bleiben die oberen 16 Bit des neuen Zeigers stehen
// FUNCTION: D3D 0x1001979a
uint32_t __cdecl crt_va_arg_word_1001979a(uint8_t** ap) {
    *ap += 4;
    return (reinterpret_cast<uint32_t>(*ap) & 0xffff0000u) | *reinterpret_cast<uint16_t*>(*ap - 4);
}
D3D_HOOK(0x1001979a, crt_va_arg_word_1001979a, "8b 44 24 04 83 00 04 8b 00");

// printf-Hilfe: ein Zeichen in den Stream (sonst 0x100177dd), Zähler erhöhen oder bei Fehler auf -1 setzen;
// EAX = Zeiger auf den Zähler
// FUNCTION: D3D 0x100196df
int* __cdecl crt_write_char_100196df(int ch, void* f, int* pnum) {
    int r;
    if (--at<int>(f, 4) >= 0) {
        const uint8_t c = static_cast<uint8_t>(ch);
        *at<uint8_t*>(f, 0) = c;
        ++at<uint8_t*>(f, 0);
        r = c;
    } else {
        r = crt_flsbuf_100177dd()(ch, f);
    }
    if (r == -1) {
        *pnum = -1;
    } else {
        ++*pnum;
    }
    return pnum;
}
D3D_HOOK(0x100196df, crt_write_char_100196df, "55 8b ec 8b 4d 0c ff 49 04");

// printf-Hilfe: Zeichen n-mal schreiben, Abbruch bei Fehler. EAX wie im Original: n (wenn <= 0), sonst der Zeiger
// aus dem letzten Aufruf bei Fehler bzw. 0 am Ende.
// FUNCTION: D3D 0x10019714
int __cdecl crt_write_multi_char_10019714(int ch, int n, void* f, int* pnum) {
    int old = n--;
    while (old > 0) {
        int* r = crt_write_char_100196df(ch, f, pnum);
        if (*pnum == -1) return reinterpret_cast<int>(r);
        old = n--;
    }
    return old;
}
D3D_HOOK(0x10019714, crt_write_multi_char_10019714, "56 57 8b 7c 24 10");

// printf-Hilfe: n Zeichen einer Zeichenkette schreiben (Zeichen vorzeichenbehaftet erweitert), EAX wie oben
// FUNCTION: D3D 0x10019745
int __cdecl crt_write_string_10019745(const char* s, int n, void* f, int* pnum) {
    int old = n--;
    while (old > 0) {
        const int ch = static_cast<signed char>(*s++);
        int* r = crt_write_char_100196df(ch, f, pnum);
        if (*pnum == -1) return reinterpret_cast<int>(r);
        old = n--;
    }
    return old;
}
D3D_HOOK(0x10019745, crt_write_string_10019745, "53 8b 5c 24 0c 8b c3");

// Formatierungskern hinter _vsnprintf (0x10017460, 0x100174b0) und fprintf (0x1001895f).
// Zustandsautomat über die Tabelle 0x100233a8, Sprungtabelle 0x100196bf mit 8 Zuständen: 0 Literal, 1 '%', 2 Flags,
// 3 Breite, 4 '.', 5 Genauigkeit, 6 Größe (I64 h l w), 7 Umwandlung. Rückgabe: Zeichenzähler (-1 nach Schreibfehler).
// Text, Länge (zugleich Basis), Hex-Versatz und Puffer bleiben wie im Original zwischen den Umwandlungen stehen
// (ein '%B' gibt z.B. den vorigen Text erneut aus).
// FUNCTION: D3D 0x10018f9e
int __cdecl crt_output_10018f9e(void* stream, const char* fmt, va_list ap) {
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
    const int8_t* const table = g_printf_table_100233a8();

    ch = *p++;
    while (ch != 0) {
        if (count < 0) break;
        if (static_cast<int8_t>(ch) >= 0x20 && static_cast<int8_t>(ch) <= 0x78) {
            cls = table[static_cast<int8_t>(ch) - 0x20] & 0xf;
        } else {
            cls = 0;
        }
        state = table[cls * 8 + state] >> 4;
        switch (state) {
            case 0:
            literal:
                wide = 0;
                if (g_lead_table_1002af40()[ch * 2 + 1] & 0x80) {
                    crt_write_char_100196df(static_cast<int8_t>(ch), stream, &count);
                    ch = *p++;  // Folgebyte ohne Prüfung auf 0, wie im Original
                }
                crt_write_char_100196df(static_cast<int8_t>(ch), stream, &count);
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
                    width = crt_va_arg4_1001977d(&args);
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
                    prec = crt_va_arg4_1001977d(&args);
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
                text = reinterpret_cast<char*>(static_cast<intptr_t>(crt_va_arg4_1001977d(&args)));
                if (flags & 0x810) {
                    if (text == nullptr) text = reinterpret_cast<char*>(const_cast<uint16_t*>(g_null_wstr_1002896c()));
                    wide = 1;
                    ws = reinterpret_cast<const uint16_t*>(text);
                    for (;;) {
                        old = n--;
                        if (old == 0 || *ws == 0) break;
                        ++ws;
                    }
                    len = static_cast<int>(reinterpret_cast<const char*>(ws) - text) >> 1;
                } else {
                    if (text == nullptr) text = const_cast<char*>(g_null_str_10028968());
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
                    len = crt_wctomb_1001e5de()(buf, static_cast<uint16_t>(crt_va_arg_word_1001979a(&args)));
                    if (len < 0) suppress = 1;
                } else {
                    buf[0] = static_cast<char>(crt_va_arg4_1001977d(&args));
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
                g_fp_format_10028950()(dbl, buf, static_cast<int8_t>(ch), prec, caps);
                w = flags & 0x80;
                if (w != 0 && prec == 0) g_fp_force_point_1002895c()(buf);
                if (ch == 'g' && w == 0) g_fp_crop_zeros_10028954()(buf);
                if (buf[0] == '-') {
                    flags |= 0x100;
                    text = buf + 1;
                }
                len = static_cast<int>(crt_strlen_1001b900()(text));
                goto output;

            conv_z:  // Zeiger auf Zählstruktur: int16 Länge bei +0, Puffer bei +4
                s = reinterpret_cast<const char*>(static_cast<intptr_t>(crt_va_arg4_1001977d(&args)));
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
                text = const_cast<char*>(g_null_str_10028968());
                len = static_cast<int>(crt_strlen_1001b900()(text));
                goto output;

            conv_n:
                ptr = reinterpret_cast<void*>(static_cast<intptr_t>(crt_va_arg4_1001977d(&args)));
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
                    v = static_cast<uint64_t>(crt_va_arg8_1001978a(&args));
                } else if (flags & 0x20) {
                    if (flags & 0x40) {
                        v = static_cast<uint64_t>(
                            static_cast<int64_t>(static_cast<int16_t>(crt_va_arg4_1001977d(&args))));
                    } else {
                        v = static_cast<uint16_t>(crt_va_arg4_1001977d(&args));
                    }
                } else if (flags & 0x40) {
                    v = static_cast<uint64_t>(static_cast<int64_t>(crt_va_arg4_1001977d(&args)));
                } else {
                    v = static_cast<uint32_t>(crt_va_arg4_1001977d(&args));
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
                if ((flags & 0xc) == 0) crt_write_multi_char_10019714(' ', pad, stream, &count);
                crt_write_string_10019745(prefix, prefixlen, stream, &count);
                if ((flags & 8) && (flags & 4) == 0) crt_write_multi_char_10019714('0', pad, stream, &count);
                if (wide != 0 && len > 0) {
                    ws = reinterpret_cast<const uint16_t*>(text);
                    n = len - 1;
                    do {
                        r = crt_wctomb_1001e5de()(mb, *ws++);
                        if (r <= 0) break;
                        crt_write_string_10019745(mb, r, stream, &count);
                        old = n--;
                    } while (old != 0);
                } else {
                    crt_write_string_10019745(text, len, stream, &count);
                }
                if (flags & 4) crt_write_multi_char_10019714(' ', pad, stream, &count);
                break;
            default:
                break;
        }
        ch = *p++;
    }
    return count;
}
D3D_HOOK(0x10018f9e, crt_output_10018f9e, "55 8b ec 81 ec 48 02 00 00 53 56 57");

// Speicher mit einem Byte füllen, Rückgabe Ziel. Naked mit den Originalbefehlen (keine absoluten Adressen).
// FUNCTION: D3D 0x100197b0
__declspec(naked) void* __cdecl crt_memset_100197b0(void*, int, size_t) {
    __asm {
        mov edx, dword ptr [esp + 0xc]
        mov ecx, dword ptr [esp + 0x4]
        test edx, edx
        jz L_10019803
        xor eax, eax
        mov al, byte ptr [esp + 0x8]
        push edi
        mov edi, ecx
        cmp edx, 0x4
        jc L_100197f7
        neg ecx
        and ecx, 0x3
        jz L_100197d9
        sub edx, ecx
    L_100197d3:
        mov byte ptr [edi], al
        inc edi
        dec ecx
        jnz L_100197d3
    L_100197d9:
        mov ecx, eax
        shl eax, 0x8
        add eax, ecx
        mov ecx, eax
        shl eax, 0x10
        add eax, ecx
        mov ecx, edx
        and edx, 0x3
        shr ecx, 0x2
        jz L_100197f7
        rep stosd
        test edx, edx
        jz L_100197fd
    L_100197f7:
        mov byte ptr [edi], al
        inc edi
        dec edx
        jnz L_100197f7
    L_100197fd:
        mov eax, dword ptr [esp + 0x8]
        pop edi
        ret
    L_10019803:
        mov eax, dword ptr [esp + 0x4]
        ret
    }
}
D3D_HOOK(0x100197b0, crt_memset_100197b0, "8b 54 24 0c 8b 4c 24 04");

// Ruft den Handler bei Speichermangel (Zeiger in 0x100cab50) auf: 1, wenn er vorhanden ist und etwas ungleich 0
// liefert.
// FUNCTION: D3D 0x10019808
int __cdecl crt_call_new_handler_10019808(size_t size) {
    const NewHandlerFn h = g_new_handler_100cab50();
    if (h != nullptr && h(size) != 0) return 1;
    return 0;
}
D3D_HOOK(0x10019808, crt_call_new_handler_10019808, "a1 50 ab 0c 10 85 c0 74 0f");

// lseek: Dateizeiger des Deskriptors per SetFilePointer setzen, Flag 0x02 (Dateiende gesehen) löschen. Fehler:
// -1 mit errno 9 (ungültiger Deskriptor) bzw. abgebildetem Win32-Fehler (0x1001befe).
// FUNCTION: D3D 0x1001a912
LONG __cdecl crt_lseek_1001a912(unsigned fh, LONG offset, DWORD origin) {
    if (fh < g_osfile_count_100d3780() && (osfile_block(fh)[osfile_offset(fh) + 4] & 1) != 0) {
        const intptr_t h = crt_get_osfhandle_1001eada()(fh);
        if (h == -1) {
            g_errno_100cab64() = 9;
            return -1;
        }
        const DWORD pos = SetFilePointer(reinterpret_cast<HANDLE>(h), offset, nullptr, origin);
        const DWORD err = pos == 0xffffffffu ? GetLastError() : 0;
        if (err != 0) {
            crt_map_oserr_1001befe()(err);
            return -1;
        }
        osfile_block(fh)[osfile_offset(fh) + 4] &= 0xfd;
        return static_cast<LONG>(pos);
    }
    g_doserrno_100cab68() = 0;
    g_errno_100cab64() = 9;
    return -1;
}
D3D_HOOK(0x1001a912, crt_lseek_1001a912, "8b 44 24 04 53 3b 05 80 37 0d 10");

// write: cnt Byte an den Deskriptor. Flag 0x20 (Anhängen): vorher ans Dateiende (0x1001a912). Textmodus (Flag 0x80):
// LF als CR LF über einen Puffer von 0x400 Byte, Rückgabe ohne die eingefügten CR. Fehler: -1 (errno 9 bei
// ERROR_ACCESS_DENIED, sonst 0x1001befe); nichts geschrieben ohne Fehler: 0, wenn das Gerät (Flag 0x40) und das
// erste Byte 0x1a ist, sonst errno 0x1c.
// FUNCTION: D3D 0x1001ab7a
int __cdecl crt_write_1001ab7a(unsigned fh, const char* buf, unsigned cnt) {
    if (fh >= g_osfile_count_100d3780()) goto bad_fh;
    {
        const int off = osfile_offset(fh);
        const uint8_t fl = osfile_block(fh)[off + 4];
        if ((fl & 1) == 0) goto bad_fh;
        DWORD total = 0;  // [ebp-0x8]
        int lf = 0;       // [ebp-0x10]
        DWORD err;        // [ebp+0x8]
        DWORD written;    // [ebp-0xc]
        if (cnt == 0) return 0;
        if (fl & 0x20) crt_lseek_1001a912(fh, 0, 2);
        uint8_t* e = osfile_block(fh) + off;
        if (e[4] & 0x80) {
            const char* p = buf;  // [ebp-0x4]
            err = 0;
            char lbuf[0x404];  // [ebp-0x414], ein LF an der letzten Stelle füllt bis 0x401
            for (;;) {
                char* q = lbuf;
                do {
                    if (static_cast<unsigned>(p - buf) >= cnt) break;
                    const char c = *p++;
                    if (c == '\n') {
                        ++lf;
                        *q++ = '\r';
                    }
                    *q++ = c;
                } while (q - lbuf < 0x400);
                const DWORD n = static_cast<DWORD>(q - lbuf);
                if (!WriteFile(*reinterpret_cast<HANDLE*>(osfile_block(fh) + off), lbuf, n, &written, nullptr)) {
                    err = GetLastError();
                    break;
                }
                total += written;
                if (static_cast<int>(written) < static_cast<int>(n)) break;
                if (static_cast<unsigned>(p - buf) >= cnt) break;
            }
        } else {
            if (WriteFile(*reinterpret_cast<HANDLE*>(e), buf, cnt, &written, nullptr)) {
                err = 0;
                total = written;
            } else {
                err = GetLastError();
            }
        }
        if (total != 0) return static_cast<int>(total - static_cast<DWORD>(lf));
        if (err != 0) {
            if (err == 5) {
                g_errno_100cab64() = 9;
                g_doserrno_100cab68() = 5;
                return -1;
            }
            crt_map_oserr_1001befe()(err);
            return -1;
        }
        if ((osfile_block(fh)[off + 4] & 0x40) && *buf == 0x1a) return 0;
        g_errno_100cab64() = 0x1c;
        g_doserrno_100cab68() = 0;
        return -1;
    }
bad_fh:
    g_doserrno_100cab68() = 0;
    g_errno_100cab64() = 9;
    return -1;
}
D3D_HOOK(0x1001ab7a, crt_write_1001ab7a, "55 8b ec 81 ec 14 04 00 00");

// Puffer für einen Stream anlegen: 0x1000 Byte über malloc der DLL (Flag 0x08), sonst das 2-Byte-Feld +0x14 im
// Stream (Flag 0x04); Zähler 0x100cab5c erhöhen. EAX = Pufferanfang.
// FUNCTION: D3D 0x1001ad27
void* __cdecl crt_getbuf_1001ad27(void* f) {
    ++g_buffers_allocated_100cab5c();
    void* b = crt_malloc_10018991()(0x1000);
    at<void*>(f, 8) = b;
    if (b != nullptr) {
        at<uint32_t>(f, 0xc) |= 8;
        at<uint32_t>(f, 0x18) = 0x1000;
    } else {
        at<uint32_t>(f, 0xc) |= 4;
        at<void*>(f, 8) = static_cast<uint8_t*>(f) + 0x14;
        at<uint32_t>(f, 0x18) = 2;
    }
    void* base = at<void*>(f, 8);
    at<uint32_t>(f, 4) = 0;
    at<void*>(f, 0) = base;
    return base;
}
D3D_HOOK(0x1001ad27, crt_getbuf_1001ad27, "ff 05 5c ab 0c 10 68 00 10 00 00");

// isatty: Flag 0x40 (Gerät) des Deskriptors, 0 bei ungültigem Deskriptor.
// FUNCTION: D3D 0x1001ad6b
int __cdecl crt_isatty_1001ad6b(unsigned fh) {
    if (fh >= g_osfile_count_100d3780()) return 0;
    return osfile_block(fh)[osfile_offset(fh) + 4] & 0x40;
}
D3D_HOOK(0x1001ad6b, crt_isatty_1001ad6b, "8b 44 24 04 3b 05 80 37 0d 10");
