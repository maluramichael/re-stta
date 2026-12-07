// CRT-Funktionen der D3D.dll aus 0x1001d1b0 bis 0x1001fe3b, nachgebaut aus der Disassembly, Beleg ghidra/dump.py
// <adresse> --modul D3D. Enthalten: strcat, Meldung bei Laufzeitfehler, raise, commit, Datei-Puffer (stbuf/ftbuf),
// x87-Steuerwort, tolower, 12-Byte-Gleitkomma (Rundung, Umwandlung in double/float, Ziffern, fltout), memmove,
// wctomb/mbtowc, 64-Bit-Arithmetik, strtol, Handle-Tabelle der Deskriptoren, ungetc, strnlen, Pentium-FDIV-Prüfung.
// Nicht nachgebaut: Startcode aus _CRT_INIT 0x1001850b (0x1001d290 Umgebung, 0x1001d349 und 0x1001d3e2
// Kommandozeile, 0x1001d596 Umgebungsblock), 0x1001ef5c (SEH über FS:[0] und _alloca 0x100175e0).
#include <windows.h>

#include <cstddef>
#include <cstdint>

#include "../hook.h"

namespace {

template <class T = uint32_t>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}

// Originalfunktionen der DLL-CRT außerhalb dieser Datei.
auto crt_malloc_10018991() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x10018991);
}
auto crt_strncpy_100179f0() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x100179f0);
}
auto crt_strcpy_1001d1a0() {
    return d3d::orig<char* __cdecl(char*, const char*)>(0x1001d1a0);
}
auto crt_strlen_1001b900() {
    return d3d::orig<size_t __cdecl(const char*)>(0x1001b900);
}
auto crt_amsg_exit_10018660() {
    return d3d::orig<void __cdecl(int)>(0x10018660);
}
auto crt_exit_1001bf92() {
    return d3d::orig<void __cdecl(int)>(0x1001bf92);
}
auto crt_flush_1001888d() {
    return d3d::orig<int __cdecl(void*)>(0x1001888d);
}
auto crt_getbuf_1001ad27() {
    return d3d::orig<void __cdecl(void*)>(0x1001ad27);
}
auto crt_isatty_1001ad6b() {
    return d3d::orig<int __cdecl(int)>(0x1001ad6b);
}
auto crt_isctype_1001c9c7() {
    return d3d::orig<int __cdecl(int, int)>(0x1001c9c7);
}
auto crt_toupper_10020d3a() {
    return d3d::orig<int __cdecl(int)>(0x10020d3a);
}
// Zeichenabbildung über das Gebietsschema: (lcid, flags, src, srclen, dst, dstlen, codepage, err)
auto crt_lcmap_string_1001ed0d() {
    return d3d::orig<int __cdecl(int, int, const uint8_t*, int, uint8_t*, int, int, int)>(0x1001ed0d);
}
// Text in 12-Byte-Gleitkomma lesen: (ld, end, str, 0, 0, 0, 0)
auto crt_fn_100205d6() {
    return d3d::orig<int __cdecl(void*, const char**, const char*, int, int, int, int)>(0x100205d6);
}
// Addition mit Übertragsmeldung: (a, b, out), Rückgabe 1 bei Überlauf
auto crt_add_carry_10020435() {
    return d3d::orig<int __cdecl(uint32_t, uint32_t, uint32_t*)>(0x10020435);
}
// 10-Byte-Gleitkomma (als Wert in einem 12-Byte-Feld) in Ziffern zerlegen: (ld, 0x11, 0, Ziel)
struct Ld12Arg {
    uint32_t w[3];
};
auto crt_fn_10020aa7() {
    return d3d::orig<int __cdecl(Ld12Arg, int, int, void*)>(0x10020aa7);
}
auto crt_messagebox_100203ac() {
    return d3d::orig<int __cdecl(const char*, const char*, unsigned)>(0x100203ac);
}

// Zustand der DLL-CRT
int& g_errno_100cab64() {
    return d3d::global<int>(0x100cab64);
}
DWORD& g_doserrno_100cab68() {
    return d3d::global<DWORD>(0x100cab68);
}
int& g_buffers_allocated_100cab5c() {
    return d3d::global<int>(0x100cab5c);
}
int& g_error_mode_100cab1c() {
    return d3d::global<int>(0x100cab1c);
}  // 1: Meldungen nach stderr
int& g_app_type_100cab20() {
    return d3d::global<int>(0x100cab20);
}  // 1: Konsole (auch SetStdHandle)
using VoidFn = void(__cdecl*)();
VoidFn& g_msg_callback_100cacb8() {
    return d3d::global<VoidFn>(0x100cacb8);
}
// Laufzeitfehler: 8-Byte-Einträge (Nummer, Text) von 0x1002b160 bis 0x1002b1f0 (dort beginnt g_fmt_double_1002b1f0).
uint32_t* g_rterr_table_1002b160() {
    return &d3d::global<uint32_t>(0x1002b160);
}
const char* g_str_program_unknown_1002376c() {
    return &d3d::global<const char>(0x1002376c);
}  // "<program name unknown>"
const char* g_str_dots_10023768() {
    return &d3d::global<const char>(0x10023768);
}  // "..."
const char* g_str_runtime_error_1002374c() {
    return &d3d::global<const char>(0x1002374c);
}  // "Runtime Error!..."
const char* g_str_newlines_10023748() {
    return &d3d::global<const char>(0x10023748);
}
const char* g_str_msvcrt_caption_10023720() {
    return &d3d::global<const char>(0x10023720);
}  // "Microsoft Visual C++ ..."

// Signale: Handler je Signal, Tabelle der Ausnahmen (12-Byte-Einträge, Anzahl in 0x1002b428), Gleitkomma-Code.
uintptr_t& g_sig_handler_2_100cacbc() {
    return d3d::global<uintptr_t>(0x100cacbc);
}
uintptr_t& g_sig_handler_21_100cacc0() {
    return d3d::global<uintptr_t>(0x100cacc0);
}
uintptr_t& g_sig_handler_22_100cacc4() {
    return d3d::global<uintptr_t>(0x100cacc4);
}
uintptr_t& g_sig_handler_15_100cacc8() {
    return d3d::global<uintptr_t>(0x100cacc8);
}
int* g_xcpt_table_1002b3a8() {
    return &d3d::global<int>(0x1002b3a8);
}
int& g_xcpt_count_1002b428() {
    return d3d::global<int>(0x1002b428);
}
int& g_xcpt_fpe_first_1002b420() {
    return d3d::global<int>(0x1002b420);
}
int& g_xcpt_fpe_count_1002b424() {
    return d3d::global<int>(0x1002b424);
}
int& g_fpecode_1002b42c() {
    return d3d::global<int>(0x1002b42c);
}
void*& g_xcpt_pointers_100cad60() {
    return d3d::global<void*>(0x100cad60);
}

// Handle-Tabelle: 32 Einträge zu 8 Byte je Block (+0 Win32-Handle, +4 Flags, +5), Blockzeiger ab 0x100d3680
// (64 Stück bis 0x100d3780), Anzahl der Deskriptoren in 0x100d3780.
uint8_t** g_osfile_blocks_100d3680() {
    return &d3d::global<uint8_t*>(0x100d3680);
}
uint32_t& g_osfile_count_100d3780() {
    return d3d::global<uint32_t>(0x100d3780);
}
uint8_t* osfile_entry(unsigned fh) {
    return g_osfile_blocks_100d3680()[static_cast<int>(fh) >> 5] + (fh & 0x1f) * 8;
}

// Datei-Puffer für stdout/stderr
void** g_stream_buffers_100cacec() {
    return &d3d::global<void*>(0x100cacec);
}
uint8_t* g_stream_1002a9c8() {
    return &d3d::global<uint8_t>(0x1002a9c8);
}
uint8_t* g_stream_1002a9e8() {
    return &d3d::global<uint8_t>(0x1002a9e8);
}

// Gebietsschema
uint8_t*& g_lead_table_1002af40() {
    return d3d::global<uint8_t*>(0x1002af40);
}  // 2 Byte je Zeichen, 0x80 = Führungsbyte
int& g_mb_cur_max_1002b14c() {
    return d3d::global<int>(0x1002b14c);
}
int& g_lc_ctype_handle_100cad30() {
    return d3d::global<int>(0x100cad30);
}  // 0: Gebietsschema "C"
int& g_lc_codepage_100cad40() {
    return d3d::global<int>(0x100cad40);
}
uint16_t ctype16(unsigned c) {
    return reinterpret_cast<const uint16_t*>(g_lead_table_1002af40())[c];
}

// Gleitkomma-Umwandlung: Formattabellen (max. Exponent, min. Exponent, Mantissenbits, Verschiebung, Gesamtbits, Bias)
const int* g_fmt_double_1002b1f0() {
    return &d3d::global<const int>(0x1002b1f0);
}
const int* g_fmt_float_1002b208() {
    return &d3d::global<const int>(0x1002b208);
}
// Ergebnis von fltout: 0x100cad18 Vorzeichen, +4 Exponent, +8 Ergebnis, +0xc Zeiger auf die Ziffern (0x100cacfc)
uint8_t* g_fos_100cacf8() {
    return &d3d::global<uint8_t>(0x100cacf8);
}
int* g_strflt_100cad18() {
    return &d3d::global<int>(0x100cad18);
}
char* g_fos_digits_100cacfc() {
    return &d3d::global<char>(0x100cacfc);
}

// Zellen für die naked-Rümpfe der FDIV-Prüfung (Adresse + delta, gefüllt von fill_cells_dc3 vor dem Setzen der Hooks).
uint32_t va_1002b220;  // Bytetabelle der kritischen Divisor-Muster
uint32_t va_1002b230;  // float-Skalierung 1
uint32_t va_1002b234;  // float-Skalierung 2 (Exponent 1)
uint32_t va_1002b238;  // float-Skalierung für denormalisierte Divisoren

uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

void fill_cells_dc3() {
    va_1002b220 = resolve_va(0x1002b220);
    va_1002b230 = resolve_va(0x1002b230);
    va_1002b234 = resolve_va(0x1002b234);
    va_1002b238 = resolve_va(0x1002b238);
}
D3D_INIT(fill_cells_dc3);

}  // namespace

// ---- Zeichenketten

// FUNCTION: D3D 0x1001d1b0
char* __cdecl crt_strcat_1001d1b0(char* dst, const char* src) {
    char* d = dst;
    while (*d != 0) ++d;
    while ((*d++ = *src++) != 0) {
    }
    return dst;
}
D3D_HOOK(0x1001d1b0, crt_strcat_1001d1b0, "8b 4c 24 04 57 f7 c1 03 00 00 00");

// Länge, höchstens n (n, wenn bei n Zeichen noch kein Ende kommt). Liest wie das Original p[n].
// FUNCTION: D3D 0x1001ef31
int __cdecl crt_strnlen_1001ef31(const char* s, unsigned n) {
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
D3D_HOOK(0x1001ef31, crt_strnlen_1001ef31, "8b 54 24 08 8b 44 24 04 85 d2");

// memmove: rückwärts nur, wenn das Ziel hinter dem Anfang und vor dem Ende der Quelle liegt, Rückgabe Ziel.
// Das Original kopiert in Doppelwörtern über Sprungtabellen; das Ergebnis ist byteweise dasselbe.
// FUNCTION: D3D 0x1001e2a0
void* __cdecl crt_memmove_1001e2a0(void* dst, const void* src, size_t n) {
    uint8_t* d = static_cast<uint8_t*>(dst);
    const uint8_t* s = static_cast<const uint8_t*>(src);
    if (d > s && d < s + n) {
        while (n != 0) {
            --n;
            d[n] = s[n];
        }
    } else {
        for (size_t i = 0; i < n; ++i) d[i] = s[i];
    }
    return dst;
}
D3D_HOOK(0x1001e2a0, crt_memmove_1001e2a0, "55 8b ec 57 56 8b 75 0c");

// ---- Laufzeitfehler und Signale

// Gibt die Meldung zum Laufzeitfehler code aus: im Fehlermodus 1 (oder 0 bei Konsolenanwendung) per WriteFile nach
// stderr, sonst (außer bei 0xfc) als MessageBox mit Programmname (gekürzt auf 60 Zeichen mit "...").
// FUNCTION: D3D 0x1001d701
void __cdecl crt_rterr_message_1001d701(DWORD code) {
    const uint32_t* const table = g_rterr_table_1002b160();
    int index = 0;
    const uint32_t* const table_end = reinterpret_cast<const uint32_t*>(g_fmt_double_1002b1f0());
    for (const uint32_t* e = table; e < table_end; e += 2, ++index) {
        if (code == e[0]) break;
    }
    if (code != table[index * 2]) return;
    const char* const msg = reinterpret_cast<const char*>(table[index * 2 + 1]);
    const int mode = g_error_mode_100cab1c();
    if (mode == 1 || (mode == 0 && g_app_type_100cab20() == 1)) {
        DWORD written;
        WriteFile(GetStdHandle(static_cast<DWORD>(-12)), msg, static_cast<DWORD>(crt_strlen_1001b900()(msg)), &written,
                  nullptr);
        return;
    }
    if (code == 0xfc) return;
    char path[0x104];
    char text[0xa0];
    if (GetModuleFileNameA(nullptr, path, 0x104) == 0) crt_strcpy_1001d1a0()(path, g_str_program_unknown_1002376c());
    char* name = path;
    if (crt_strlen_1001b900()(path) + 1 > 0x3c) {
        name = path + crt_strlen_1001b900()(path) - 0x3b;
        crt_strncpy_100179f0()(name, g_str_dots_10023768(), 3);
    }
    crt_strcpy_1001d1a0()(text, g_str_runtime_error_1002374c());
    crt_strcat_1001d1b0(text, name);
    crt_strcat_1001d1b0(text, g_str_newlines_10023748());
    crt_strcat_1001d1b0(text, msg);
    crt_messagebox_100203ac()(text, g_str_msvcrt_caption_10023720(), 0x12010);
}
D3D_HOOK(0x1001d701, crt_rterr_message_1001d701, "55 8b ec 81 ec a4 01 00 00");

// Kopfzeile der Fehlermeldung, nur bei Ausgabe nach stderr: Meldung 0xfc, Rückruf 0x100cacb8, Meldung 0xff.
// FUNCTION: D3D 0x1001d6c8
void __cdecl crt_rterr_banner_1001d6c8() {
    const int mode = g_error_mode_100cab1c();
    if (mode == 1 || (mode == 0 && g_app_type_100cab20() == 1)) {
        crt_rterr_message_1001d701(0xfc);
        if (g_msg_callback_100cacb8() != nullptr) g_msg_callback_100cacb8()();
        crt_rterr_message_1001d701(0xff);
    }
}
D3D_HOOK(0x1001d6c8, crt_rterr_banner_1001d6c8, "a1 1c ab 0c 10 83 f8 01");

// Eintrag der Ausnahmetabelle (12 Byte, ab 0x1002b3a8) mit zweitem Feld gleich key, sonst 0. Anzahl einmal gelesen.
// FUNCTION: D3D 0x1001d981
int* __cdecl crt_siglookup_1001d981(int key) {
    const int count = g_xcpt_count_1002b428();
    int* const table = g_xcpt_table_1002b3a8();
    int* p = table;
    if (p[1] != key) {
        int* const end = table + count * 3;
        do {
            p += 3;
            if (p >= end) break;
        } while (p[1] != key);
    }
    int* const end = table + count * 3;
    if (p < end && p[1] == key) return p;
    return nullptr;
}
D3D_HOOK(0x1001d981, crt_siglookup_1001d981, "8b 54 24 04 8b 0d 28 b4 02 10");

// raise: Handler 1 ignoriert, 0 beendet mit __exit(3), sonst wird er aufgerufen (für 8 mit dem Gleitkomma-Code,
// Handler bleibt stehen; sonst vorher zurückgesetzt). -1 bei unbekanntem Signal.
// FUNCTION: D3D 0x1001d854
int __cdecl crt_raise_1001d854(int sig) {
    uintptr_t* slot;
    switch (sig) {
        case 2:
            slot = &g_sig_handler_2_100cacbc();
            break;
        case 4:
        case 8:
        case 0xb:
            slot = reinterpret_cast<uintptr_t*>(reinterpret_cast<uint8_t*>(crt_siglookup_1001d981(sig)) + 8);
            break;
        case 0xf:
            slot = &g_sig_handler_15_100cacc8();
            break;
        case 0x15:
            slot = &g_sig_handler_21_100cacc0();
            break;
        case 0x16:
            slot = &g_sig_handler_22_100cacc4();
            break;
        default:
            return -1;
    }
    const uintptr_t handler = *slot;
    if (handler == 1) return 0;
    if (handler == 0) crt_exit_1001bf92()(3);
    void* saved_pointers = nullptr;
    int saved_fpe = sig;
    if (sig == 8 || sig == 0xb || sig == 4) {
        saved_pointers = g_xcpt_pointers_100cad60();
        g_xcpt_pointers_100cad60() = nullptr;
        if (sig == 8) {
            saved_fpe = g_fpecode_1002b42c();
            g_fpecode_1002b42c() = 0x8c;
        }
    }
    if (sig == 8) {
        const int first = g_xcpt_fpe_first_1002b420();
        const int last = g_xcpt_fpe_count_1002b424() + first;
        int* const table = g_xcpt_table_1002b3a8();
        for (int i = first; i < last; ++i) table[i * 3 + 2] = 0;
        reinterpret_cast<void(__cdecl*)(int, int)>(handler)(8, g_fpecode_1002b42c());
    } else {
        *slot = 0;
        reinterpret_cast<void(__cdecl*)(int)>(handler)(sig);
        if (sig != 0xb && sig != 4) return 0;
    }
    g_xcpt_pointers_100cad60() = saved_pointers;
    if (sig == 8) g_fpecode_1002b42c() = saved_fpe;
    return 0;
}
D3D_HOOK(0x1001d854, crt_raise_1001d854, "55 8b ec 56 57 8b 7d 08");

// Abbruch über __amsg_exit mit Laufzeitfehler 2 (Gleitkomma nicht geladen).
// FUNCTION: D3D 0x1001e5d5
void __cdecl crt_fptrap_1001e5d5() {
    crt_amsg_exit_10018660()(2);
}
D3D_HOOK(0x1001e5d5, crt_fptrap_1001e5d5, "6a 02 e8 84 a0 ff ff");

// ---- Dateideskriptoren und Streams

// Win32-Handle zum Deskriptor, sonst -1 mit doserrno 0 und errno 9.
// FUNCTION: D3D 0x1001eada
intptr_t __cdecl crt_get_osfhandle_1001eada(unsigned fh) {
    if (fh < g_osfile_count_100d3780()) {
        uint8_t* const e = osfile_entry(fh);
        if (e[4] & 1) return at<intptr_t>(e, 0);
    }
    g_doserrno_100cab68() = 0;
    g_errno_100cab64() = 9;
    return -1;
}
D3D_HOOK(0x1001eada, crt_get_osfhandle_1001eada, "8b 44 24 04 3b 05 80 37 0d 10");

// Nur bei Konsolenanwendung und Deskriptor 0, 1 oder 2: SetStdHandle(-10, -11, -12).
static void sync_std_handle_dc3(unsigned fh, HANDLE h) {
    if (g_app_type_100cab20() != 1) return;
    if (fh == 0) {
        SetStdHandle(static_cast<DWORD>(-10), h);
    } else if (fh == 1) {
        SetStdHandle(static_cast<DWORD>(-11), h);
    } else if (fh == 2) {
        SetStdHandle(static_cast<DWORD>(-12), h);
    }
}

// Trägt ein Handle für einen freien Deskriptor (Handle -1) ein.
// FUNCTION: D3D 0x1001e9e9
int __cdecl crt_set_osfhnd_1001e9e9(unsigned fh, HANDLE h) {
    if (fh < g_osfile_count_100d3780()) {
        if (at<int>(osfile_entry(fh), 0) == -1) {
            sync_std_handle_dc3(fh, h);
            at<HANDLE>(osfile_entry(fh), 0) = h;
            return 0;
        }
    }
    g_doserrno_100cab68() = 0;
    g_errno_100cab64() = 9;
    return -1;
}
D3D_HOOK(0x1001e9e9, crt_set_osfhnd_1001e9e9, "8b 44 24 04 56 3b 05 80 37 0d 10");

// Gibt den Handle-Eintrag eines offenen Deskriptors frei (Handle -1).
// FUNCTION: D3D 0x1001ea60
int __cdecl crt_free_osfhnd_1001ea60(unsigned fh) {
    if (fh < g_osfile_count_100d3780()) {
        uint8_t* const e = osfile_entry(fh);
        if ((e[4] & 1) && at<int>(e, 0) != -1) {
            sync_std_handle_dc3(fh, nullptr);
            at<int>(osfile_entry(fh), 0) = -1;
            return 0;
        }
    }
    g_doserrno_100cab68() = 0;
    g_errno_100cab64() = 9;
    return -1;
}
D3D_HOOK(0x1001ea60, crt_free_osfhnd_1001ea60, "8b 4c 24 04 56 3b 0d 80 37 0d 10");

// Sucht einen freien Deskriptor (Flags ohne Bit 1), legt bei Bedarf einen neuen Block mit 32 Einträgen an
// (Handle -1, Flags 0, Byte 5 = 0x0a). -1, wenn keiner frei ist oder malloc scheitert.
// FUNCTION: D3D 0x1001e954
int __cdecl crt_alloc_osfhnd_1001e954() {
    uint8_t** const blocks = g_osfile_blocks_100d3680();
    int result = -1;
    for (int slot = 0; slot < 64; ++slot) {
        uint8_t* const block = blocks[slot];
        if (block == nullptr) {
            uint8_t* const p = static_cast<uint8_t*>(crt_malloc_10018991()(0x100));
            if (p == nullptr) return result;
            g_osfile_count_100d3780() += 0x20;
            blocks[slot] = p;
            for (uint8_t* e = p; e < blocks[slot] + 0x100; e += 8) {
                e[4] = 0;
                at<int>(e, 0) = -1;
                e[5] = 0x0a;
            }
            return slot << 5;
        }
        for (uint8_t* e = block; e < block + 0x100; e += 8) {
            if ((e[4] & 1) == 0) {
                at<int>(e, 0) = -1;
                result = static_cast<int>((e - blocks[slot]) >> 3) + slot * 0x20;
                if (result != -1) return result;
                break;
            }
        }
    }
    return result;
}
D3D_HOOK(0x1001e954, crt_alloc_osfhnd_1001e954, "53 56 57 83 cb ff 33 ff 33 f6");

// Schreibt die Puffer des Betriebssystems für einen offenen Deskriptor zurück (FlushFileBuffers).
// FUNCTION: D3D 0x1001d9c6
int __cdecl crt_commit_1001d9c6(unsigned fh) {
    if (fh < g_osfile_count_100d3780() && (osfile_entry(fh)[4] & 1) != 0) {
        const HANDLE h = reinterpret_cast<HANDLE>(crt_get_osfhandle_1001eada(fh));
        const DWORD err = FlushFileBuffers(h) ? 0 : GetLastError();
        if (err == 0) return 0;
        g_doserrno_100cab68() = err;
    }
    g_errno_100cab64() = 9;
    return -1;
}
D3D_HOOK(0x1001d9c6, crt_commit_1001d9c6, "8b 44 24 04 3b 05 80 37 0d 10");

// Vorübergehender Puffer für stdout/stderr vor einer Ausgabe, wenn sie auf ein Terminal gehen: 4 KB aus 0x100cacec
// (bei Bedarf angelegt), sonst 2 Byte im Stream selbst. Rückgabe 1, wenn ein Puffer gesetzt wurde.
// FUNCTION: D3D 0x1001da1d
int __cdecl crt_set_temp_buffer_1001da1d(uint8_t* f) {
    if (crt_isatty_1001ad6b()(at<int>(f, 0x10)) == 0) return 0;
    int idx;
    if (f == g_stream_1002a9c8()) {
        idx = 0;
    } else if (f == g_stream_1002a9e8()) {
        idx = 1;
    } else {
        return 0;
    }
    g_buffers_allocated_100cab5c()++;
    if (at<uint16_t>(f, 0xc) & 0x10c) return 0;
    void** const slot = g_stream_buffers_100cacec() + idx;
    if (*slot == nullptr) {
        *slot = crt_malloc_10018991()(0x1000);
        if (*slot == nullptr) {
            at<uint8_t*>(f, 8) = f + 0x14;
            at<uint8_t*>(f, 0) = f + 0x14;
            at<int>(f, 0x18) = 2;
            at<int>(f, 4) = 2;
            at<uint16_t>(f, 0xc) |= 0x1102;
            return 1;
        }
    }
    void* const buf = *slot;
    at<int>(f, 0x18) = 0x1000;
    at<void*>(f, 8) = buf;
    at<void*>(f, 0) = buf;
    at<int>(f, 4) = 0x1000;
    at<uint16_t>(f, 0xc) |= 0x1102;
    return 1;
}
D3D_HOOK(0x1001da1d, crt_set_temp_buffer_1001da1d, "56 8b 74 24 08 ff 76 10");

// Gegenstück zu 0x1001da1d: leert den vorübergehenden Puffer (Bit 0x1000 der Flags) und nimmt ihn bei flag != 0 weg.
// FUNCTION: D3D 0x1001daaa
void __cdecl crt_release_temp_buffer_1001daaa(int flag, uint8_t* f) {
    if (flag != 0) {
        if (f[0xd] & 0x10) {
            crt_flush_1001888d()(f);
            f[0xd] &= 0xee;
            at<int>(f, 0x18) = 0;
            at<int>(f, 0) = 0;
            at<int>(f, 8) = 0;
        }
    } else if (f[0xd] & 0x10) {
        crt_flush_1001888d()(f);
    }
}
D3D_HOOK(0x1001daaa, crt_release_temp_buffer_1001daaa, "83 7c 24 04 00 56 74 22");

// ungetc: Zeichen zurück in den Puffer (bei Zeichenketten-Streams nur, wenn es dort schon steht).
// FUNCTION: D3D 0x1001ec9f
int __cdecl crt_ungetc_1001ec9f(int c, uint8_t* f) {
    if (c == -1) return -1;
    const int flags = at<int>(f, 0xc);
    if (!(flags & 1) && (!(flags & 0x80) || (flags & 2))) return -1;
    if (at<int>(f, 8) == 0) crt_getbuf_1001ad27()(f);
    char*& ptr = at<char*>(f, 0);
    if (ptr == at<char*>(f, 8)) {
        if (at<int>(f, 4) != 0) return -1;
        ++ptr;
    }
    if (f[0xc] & 0x40) {
        --ptr;
        if (*ptr != static_cast<char>(c)) {
            ++ptr;
            return -1;
        }
    } else {
        --ptr;
        *ptr = static_cast<char>(c);
    }
    at<int>(f, 4) += 1;
    at<int>(f, 0xc) = (at<int>(f, 0xc) & ~0x10) | 1;
    return c & 0xff;
}
D3D_HOOK(0x1001ec9f, crt_ungetc_1001ec9f, "53 8b 5c 24 08 83 fb ff");

// ---- x87-Steuerwort

// x87-Steuerwort in die CRT-Darstellung umsetzen.
// FUNCTION: D3D 0x1001db32
uint32_t __cdecl crt_cw_to_crt_1001db32(uint32_t v) {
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
D3D_HOOK(0x1001db32, crt_cw_to_crt_1001db32, "53 8b 5c 24 08 33 c0 55");

// CRT-Darstellung zurück in das x87-Steuerwort.
// FUNCTION: D3D 0x1001dbc4
uint32_t __cdecl crt_crt_to_cw_1001dbc4(uint32_t v) {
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
D3D_HOOK(0x1001dbc4, crt_crt_to_cw_1001dbc4, "53 8b 5c 24 08 33 c0 56");

// _control87: neu = (alt & ~mask) | (value & mask) in der CRT-Darstellung, setzt das Steuerwort, Rückgabe: neu.
// Das Original liest mit FSTCW (mit WAIT) in ein Doppelwort, dessen obere Hälfte nicht ausgewertet wird.
// FUNCTION: D3D 0x1001dae7
uint32_t __cdecl crt_set_control_word_1001dae7(uint32_t value, uint32_t mask) {
    uint32_t cw = 0;
    __asm { fstcw word ptr cw }
    const uint32_t cur = crt_cw_to_crt_1001db32(cw);
    const uint32_t nv = (cur & ~mask) | (value & mask);
    uint32_t hw = crt_crt_to_cw_1001dbc4(nv);
    __asm { fldcw word ptr hw }
    return nv;
}
D3D_HOOK(0x1001dae7, crt_set_control_word_1001dae7, "55 8b ec 51 56 9b d9 7d fc");

// _controlfp: wie 0x1001dae7, aber Bit 0x80000 der Maske bleibt aus.
// FUNCTION: D3D 0x1001db1c
uint32_t __cdecl crt_set_control_word_masked_1001db1c(uint32_t value, uint32_t mask) {
    return crt_set_control_word_1001dae7(value, mask & 0xfff7ffff);
}
D3D_HOOK(0x1001db1c, crt_set_control_word_masked_1001db1c, "8b 44 24 08 25 ff ff f7 ff");

// ---- Zeichen

// tolower mit Gebietsschema: ohne Gebietsschema nur 'A' bis 'Z'; sonst Großbuchstaben (bzw. Werte ab 0x100) über
// LCMapString mit 0x100, Doppelbyte-Zeichen, wenn das obere Byte ein Führungsbyte ist.
// FUNCTION: D3D 0x1001dc4d
int __cdecl crt_tolower_1001dc4d(int c) {
    if (g_lc_ctype_handle_100cad30() == 0) {
        if (c >= 0x41 && c <= 0x5a) return c + 0x20;
        return c;
    }
    if (c < 0x100) {
        const int upper =
            g_mb_cur_max_1002b14c() > 1 ? crt_isctype_1001c9c7()(c, 1) : (g_lead_table_1002af40()[c * 2] & 1);
        if (upper == 0) return c;
    }
    uint8_t in[4] = {0, 0, 0, static_cast<uint8_t>(static_cast<uint32_t>(c) >> 24)};
    int len;
    const uint8_t hi = static_cast<uint8_t>(c >> 8);
    if (g_lead_table_1002af40()[hi * 2 + 1] & 0x80) {
        in[0] = hi;
        in[1] = static_cast<uint8_t>(c);
        in[2] = 0;
        len = 2;
    } else {
        in[0] = static_cast<uint8_t>(c);
        in[1] = 0;
        in[2] = static_cast<uint8_t>(c >> 16);
        len = 1;
    }
    uint8_t out[4] = {};
    const int r = crt_lcmap_string_1001ed0d()(g_lc_ctype_handle_100cad30(), 0x100, in, len, out, 3, 0, 1);
    if (r == 0) return c;
    if (r == 1) return out[0];
    return (out[1] << 8) | out[0];
}
D3D_HOOK(0x1001dc4d, crt_tolower_1001dc4d, "55 8b ec 51 83 3d 30 ad 0c 10 00");

// wctomb: schreibt das Zeichen nach p, Rückgabe Byteanzahl oder -1 (errno 0x2a).
// FUNCTION: D3D 0x1001e5de
int __cdecl crt_wctomb_1001e5de(char* p, uint16_t wc) {
    if (p == nullptr) return 0;
    if (g_lc_ctype_handle_100cad30() == 0) {
        if (wc <= 0xff) {
            *p = static_cast<char>(wc);
            return 1;
        }
    } else {
        BOOL used = 0;
        const int r =
            WideCharToMultiByte(static_cast<UINT>(g_lc_codepage_100cad40()), 0x220, reinterpret_cast<LPCWSTR>(&wc), 1,
                                p, g_mb_cur_max_1002b14c(), nullptr, &used);
        if (r != 0 && used == 0) return r;
    }
    g_errno_100cab64() = 0x2a;
    return -1;
}
D3D_HOOK(0x1001e5de, crt_wctomb_1001e5de, "55 8b ec 8b 45 08 85 c0");

// mbtowc: höchstens n Byte ab src in ein Zeichen nach dst, Rückgabe Byteanzahl, 0 bei Nullzeichen, -1 bei Fehler.
// FUNCTION: D3D 0x1001eb6f
int __cdecl crt_mbtowc_1001eb6f(uint16_t* dst, const uint8_t* src, uint32_t n) {
    if (src == nullptr || n == 0) return 0;
    const uint8_t c = *src;
    if (c == 0) {
        if (dst) *dst = 0;
        return 0;
    }
    if (g_lc_ctype_handle_100cad30() == 0) {
        if (dst) *dst = c;
        return 1;
    }
    if (g_lead_table_1002af40()[c * 2 + 1] & 0x80) {
        const int mx = g_mb_cur_max_1002b14c();
        if (mx > 1) {
            if (static_cast<int>(n) < mx) {
                g_errno_100cab64() = 0x2a;
                return -1;
            }
            if (MultiByteToWideChar(static_cast<UINT>(g_lc_codepage_100cad40()), 9, reinterpret_cast<LPCSTR>(src), mx,
                                    reinterpret_cast<LPWSTR>(dst), dst != nullptr ? 1 : 0) != 0) {
                return g_mb_cur_max_1002b14c();
            }
        }
        if (n >= static_cast<uint32_t>(g_mb_cur_max_1002b14c()) && src[1] != 0) return g_mb_cur_max_1002b14c();
    } else {
        if (MultiByteToWideChar(static_cast<UINT>(g_lc_codepage_100cad40()), 9, reinterpret_cast<LPCSTR>(src), 1,
                                reinterpret_cast<LPWSTR>(dst), dst != nullptr ? 1 : 0) != 0) {
            return 1;
        }
    }
    g_errno_100cab64() = 0x2a;
    return -1;
}
D3D_HOOK(0x1001eb6f, crt_mbtowc_1001eb6f, "55 8b ec 53 56 8b 75 0c");

// Zahl lesen: Leerraum, Vorzeichen, Basis 0 erkennt 0x/0, Ziffern und Buchstaben über toupper. flags: 1 vorzeichenlos,
// intern 2 negativ, 4 Überlauf, 8 Ziffer gelesen. Bei Überlauf errno 0x22 und Grenzwert.
// FUNCTION: D3D 0x1001e74c
unsigned long __cdecl crt_strtoxl_1001e74c(const char* str, const char** end, unsigned base, unsigned flags) {
    const uint8_t* const s = reinterpret_cast<const uint8_t*>(str);
    uint32_t acc = 0;
    uint8_t c = *s;
    const uint8_t* q = s + 1;
    for (;;) {
        const int sp =
            g_mb_cur_max_1002b14c() > 1 ? crt_isctype_1001c9c7()(c, 8) : (g_lead_table_1002af40()[c * 2] & 8);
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
        const int isdig =
            g_mb_cur_max_1002b14c() > 1 ? crt_isctype_1001c9c7()(uc, 4) : (g_lead_table_1002af40()[uc * 2] & 4);
        if (isdig != 0) {
            digit = static_cast<signed char>(c) - '0';
        } else {
            const int isal = g_mb_cur_max_1002b14c() > 1 ? crt_isctype_1001c9c7()(uc, 0x103) : (ctype16(uc) & 0x103);
            if (isal == 0) break;
            digit = crt_toupper_10020d3a()(static_cast<signed char>(c)) - 0x37;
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
        g_errno_100cab64() = 0x22;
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
D3D_HOOK(0x1001e74c, crt_strtoxl_1001e74c, "55 8b ec 83 ec 0c 53");

// FUNCTION: D3D 0x1001e735
long __cdecl crt_strtol_1001e735(const char* str, const char** end, unsigned base) {
    return static_cast<long>(crt_strtoxl_1001e74c(str, end, base, 0));
}
D3D_HOOK(0x1001e735, crt_strtol_1001e735, "6a 00 ff 74 24 10");

// ---- 96-Bit-Mantisse (drei Doppelwörter, p[0] höchstwertig, Bit n von oben gezählt)

// FUNCTION: D3D 0x1001de5e
int __cdecl crt_zero3_1001de5e(uint32_t* p) {
    p[0] = 0;
    p[1] = 0;
    p[2] = 0;
    return 0;
}
D3D_HOOK(0x1001de5e, crt_zero3_1001de5e, "57 8b 7c 24 08 33 c0 ab");

// Rückgabe wie im Original: Quelle + 12.
// FUNCTION: D3D 0x1001de43
const uint32_t* __cdecl crt_copy3_1001de43(uint32_t* dst, const uint32_t* src) {
    for (int i = 0; i < 3; i++) dst[i] = src[i];
    return src + 3;
}
D3D_HOOK(0x1001de43, crt_copy3_1001de43, "8b 44 24 08 8b 4c 24 04 56");

// FUNCTION: D3D 0x1001de6a
int __cdecl crt_is_zero3_1001de6a(const int* p) {
    for (int i = 0; i < 3; i++) {
        if (p[i] != 0) return 0;
    }
    return 1;
}
D3D_HOOK(0x1001de6a, crt_is_zero3_1001de6a, "8b 44 24 04 33 c9 83 38 00");

// 1, wenn unterhalb von Bit n alles null ist.
// FUNCTION: D3D 0x1001dd18
int __cdecl crt_low_bits_zero96_1001dd18(const uint32_t* p, int n) {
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
D3D_HOOK(0x1001dd18, crt_low_bits_zero96_1001dd18, "8b 44 24 08 56 6a 20 99 59");

// Addiert eine 1 an Bit n mit Übertrag nach oben, Rückgabe: Übertrag aus dem obersten Wort.
// FUNCTION: D3D 0x1001dd61
int __cdecl crt_add_bit96_1001dd61(uint32_t* p, int n) {
    int idx = n / 32;
    const int rem = n % 32;
    uint32_t* q = p + idx;
    int carry = crt_add_carry_10020435()(*q, 1u << ((31 - rem) & 31), q);
    idx--;
    if (idx >= 0) {
        q = p + idx;
        do {
            if (carry == 0) break;
            carry = crt_add_carry_10020435()(*q, 1, q);
            idx--;
            q--;
        } while (idx >= 0);
    }
    return carry;
}
D3D_HOOK(0x1001dd61, crt_add_bit96_1001dd61, "8b 44 24 08 53 56 57");

// Rundet auf n Bit (halb auf, mit Prüfung der Bits darunter) und löscht den Rest, Rückgabe: Übertrag.
// FUNCTION: D3D 0x1001ddb7
int __cdecl crt_round96_1001ddb7(uint32_t* p, int n) {
    const int prev = n - 1;
    const int bitpos = prev + 1;
    int result = 0;
    const int idx = bitpos / 32;
    const int rem = bitpos % 32;
    uint32_t* const q = p + idx;
    const int sh = 31 - rem;
    if (*q & (1u << (sh & 31))) {
        if (crt_low_bits_zero96_1001dd18(p, bitpos + 1) == 0) result = crt_add_bit96_1001dd61(p, prev);
    }
    *q &= 0xffffffffu << (sh & 31);
    const int next = idx + 1;
    if (next < 3) {
        for (int i = next; i < 3; i++) p[i] = 0;
    }
    return result;
}
D3D_HOOK(0x1001ddb7, crt_round96_1001ddb7, "55 8b ec 51 51 8b 45 0c");

// Um n Bit nach rechts durch alle 96 Bit. EAX beim RET ist der zuletzt geschriebene Wert bzw. p (wie im Original).
// FUNCTION: D3D 0x1001de85
int __cdecl crt_shr96_1001de85(uint32_t* p, int n) {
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
            result = static_cast<int>(u32(p));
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
D3D_HOOK(0x1001de85, crt_shr96_1001de85, "55 8b ec 83 ec 0c 8b 45 0c");

// 12-Byte-Gleitkommazahl in das Format der Tabelle fmt umwandeln (fmt: max. Exponent, min. Exponent, Mantissenbits,
// Verschiebung, Gesamtbits 0x40/0x20, Bias). Rückgabe 0 normal, 1 Überlauf, 2 Unterlauf/Null.
// FUNCTION: D3D 0x1001df12
int __cdecl crt_ld12_convert_1001df12(uint8_t* in, uint32_t* out, const int* fmt) {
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
        if (crt_is_zero3_1001de6a(reinterpret_cast<const int*>(m)) != 0) {
            result = 0;
        } else {
            crt_zero3_1001de5e(m);
            result = 2;
        }
    } else {
        uint32_t save[3];
        crt_copy3_1001de43(save, m);
        if (crt_round96_1001ddb7(m, fmt[2]) != 0) e++;
        const int maxe = fmt[1];
        if (e < maxe - fmt[2]) {
            crt_zero3_1001de5e(m);
            ex = 0;
            result = 2;
        } else if (e <= maxe) {
            crt_copy3_1001de43(m, save);
            crt_shr96_1001de85(m, maxe - e);
            crt_round96_1001ddb7(m, fmt[2]);
            crt_shr96_1001de85(m, fmt[3] + 1);
            ex = 0;
            result = 2;
        } else if (e >= fmt[0]) {
            crt_zero3_1001de5e(m);
            m[0] |= 0x80000000u;
            crt_shr96_1001de85(m, fmt[3]);
            ex = fmt[5] + fmt[0];
            result = 1;
        } else {
            m[0] &= 0x7fffffffu;
            ex = fmt[5] + e;
            crt_shr96_1001de85(m, fmt[3]);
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
D3D_HOOK(0x1001df12, crt_ld12_convert_1001df12, "55 8b ec 83 ec 18 8b 45 08");

// Tabelle 0x1002b1f0: double.
// FUNCTION: D3D 0x1001e07e
int __cdecl crt_ld12_to_double_1001e07e(uint8_t* ld, uint32_t* out) {
    return crt_ld12_convert_1001df12(ld, out, g_fmt_double_1002b1f0());
}
D3D_HOOK(0x1001e07e, crt_ld12_to_double_1001e07e, "68 f0 b1 02 10 ff 74 24 0c");

// Tabelle 0x1002b208: float.
// FUNCTION: D3D 0x1001e094
int __cdecl crt_ld12_to_float_1001e094(uint8_t* ld, uint32_t* out) {
    return crt_ld12_convert_1001df12(ld, out, g_fmt_float_1002b208());
}
D3D_HOOK(0x1001e094, crt_ld12_to_float_1001e094, "68 08 b2 02 10 ff 74 24 0c");

// Text über 0x100205d6 in 12 Byte lesen und als double nach out schreiben (das Original nutzt den Parameter str
// selbst als Endzeiger).
// FUNCTION: D3D 0x1001e0aa
int __cdecl crt_str_to_double_1001e0aa(uint32_t* out, const char* str) {
    alignas(4) uint8_t ld[12];
    const char* end = str;
    crt_fn_100205d6()(ld, &end, str, 0, 0, 0, 0);
    return crt_ld12_to_double_1001e07e(ld, out);
}
D3D_HOOK(0x1001e0aa, crt_str_to_double_1001e0aa, "55 8b ec 83 ec 0c 33 c0");

// Wie 0x1001e0aa, Ergebnis als float.
// FUNCTION: D3D 0x1001e0d7
int __cdecl crt_str_to_float_1001e0d7(uint32_t* out, const char* str) {
    alignas(4) uint8_t ld[12];
    const char* end = str;
    crt_fn_100205d6()(ld, &end, str, 0, 0, 0, 0);
    return crt_ld12_to_float_1001e094(ld, out);
}
D3D_HOOK(0x1001e0d7, crt_str_to_float_1001e0d7, "55 8b ec 83 ec 0c 33 c0");

// Doppelt (8 Byte) in Erweiterungsformat (10 Byte) umwandeln, Rückgabe: out.
// FUNCTION: D3D 0x1001e1df
uint32_t* __cdecl crt_dbl_to_ext_1001e1df(uint32_t* out, const uint32_t* in) {
    const uint16_t top = *reinterpret_cast<const uint16_t*>(reinterpret_cast<const uint8_t*>(in) + 6);
    const uint32_t sign = top & 0x8000;
    const uint32_t exp = (top >> 4) & 0x7ff;
    const uint32_t mant_hi = in[1] & 0xfffff;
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
D3D_HOOK(0x1001e1df, crt_dbl_to_ext_1001e1df, "55 8b ec 51 8b 55 0c");

// Zerlegt einen double (als zwei Doppelwörter auf dem Stapel, ohne x87) über 0x10020aa7 mit 17 Ziffern in
// Vorzeichen, Exponent, Ergebnis und Ziffern; Rückgabe: Zeiger auf die Struktur bei 0x100cad18.
// FUNCTION: D3D 0x1001e17b
int* __cdecl crt_fltout_1001e17b(uint32_t lo, uint32_t hi) {
    const uint32_t x[2] = {lo, hi};
    Ld12Arg ext;
    crt_dbl_to_ext_1001e1df(ext.w, x);
    uint8_t* const fos = g_fos_100cacf8();
    int* const strflt = g_strflt_100cad18();
    strflt[2] = crt_fn_10020aa7()(ext, 0x11, 0, fos);
    strflt[0] = static_cast<int8_t>(fos[2]);
    strflt[1] = at<int16_t>(fos, 0);
    at<char*>(strflt, 0xc) = g_fos_digits_100cacfc();
    return strflt;
}
D3D_HOOK(0x1001e17b, crt_fltout_1001e17b, "55 8b ec 83 ec 0c 56");

// Kopiert digits Ziffern der Ausgabe (pf+0xc) nach buf+1, rundet an der nächsten Ziffer; Übertrag bis vorne erhöht
// den Exponenten (pf+4), sonst wird die führende '0' entfernt (memmove). Rückgabe wie EAX im Original.
// FUNCTION: D3D 0x1001e104
char* __cdecl crt_fptostr_1001e104(char* buf, int digits, int* pf) {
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
        pf[1]++;
        return p;
    }
    return static_cast<char*>(crt_memmove_1001e2a0(buf, first, crt_strlen_1001b900()(first) + 1));
}
D3D_HOOK(0x1001e104, crt_fptostr_1001e104, "55 8b ec 8b 55 10 53");

// ---- 64-Bit-Arithmetik (naked asm 1:1 aus dem Maschinencode, ohne absolute Adressen)

// 64-Bit-Division ohne Vorzeichen, Ergebnis EDX:EAX, räumt 16 Byte ab.
// FUNCTION: D3D 0x1001e650
__declspec(naked) unsigned long long __stdcall crt_aulldiv_1001e650(unsigned long long, unsigned long long) {
    __asm {
        push ebx
        push esi
        mov eax, dword ptr [esp + 0x18]
        or eax, eax
        jnz L_1001e672
        mov ecx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x10]
        xor edx, edx
        div ecx
        mov ebx, eax
        mov eax, dword ptr [esp + 0xc]
        div ecx
        mov edx, ebx
        jmp L_1001e6b3
    L_1001e672:
        mov ecx, eax
        mov ebx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0xc]
    L_1001e680:
        shr ecx, 0x1
        rcr ebx, 0x1
        shr edx, 0x1
        rcr eax, 0x1
        or ecx, ecx
        jnz L_1001e680
        div ebx
        mov esi, eax
        mul dword ptr [esp + 0x18]
        mov ecx, eax
        mov eax, dword ptr [esp + 0x14]
        mul esi
        add edx, ecx
        jc L_1001e6ae
        cmp edx, dword ptr [esp + 0x10]
        ja L_1001e6ae
        jc L_1001e6af
        cmp eax, dword ptr [esp + 0xc]
        jbe L_1001e6af
    L_1001e6ae:
        dec esi
    L_1001e6af:
        xor edx, edx
        mov eax, esi
    L_1001e6b3:
        pop esi
        pop ebx
        ret 0x10
    }
}
D3D_HOOK(0x1001e650, crt_aulldiv_1001e650, "53 56 8b 44 24 18");

// 64-Bit-Rest ohne Vorzeichen, Ergebnis EDX:EAX, räumt 16 Byte ab.
// FUNCTION: D3D 0x1001e6c0
__declspec(naked) unsigned long long __stdcall crt_aullrem_1001e6c0(unsigned long long, unsigned long long) {
    __asm {
        push ebx
        mov eax, dword ptr [esp + 0x14]
        or eax, eax
        jnz L_1001e6e1
        mov ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0xc]
        xor edx, edx
        div ecx
        mov eax, dword ptr [esp + 0x8]
        div ecx
        mov eax, edx
        xor edx, edx
        jmp L_1001e731
    L_1001e6e1:
        mov ecx, eax
        mov ebx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0x8]
    L_1001e6ef:
        shr ecx, 0x1
        rcr ebx, 0x1
        shr edx, 0x1
        rcr eax, 0x1
        or ecx, ecx
        jnz L_1001e6ef
        div ebx
        mov ecx, eax
        mul dword ptr [esp + 0x14]
        xchg eax, ecx
        mul dword ptr [esp + 0x10]
        add edx, ecx
        jc L_1001e71a
        cmp edx, dword ptr [esp + 0xc]
        ja L_1001e71a
        jc L_1001e722
        cmp eax, dword ptr [esp + 0x8]
        jbe L_1001e722
    L_1001e71a:
        sub eax, dword ptr [esp + 0x10]
        sbb edx, dword ptr [esp + 0x14]
    L_1001e722:
        sub eax, dword ptr [esp + 0x8]
        sbb edx, dword ptr [esp + 0xc]
        neg edx
        neg eax
        sbb edx, 0x0
    L_1001e731:
        pop ebx
        ret 0x10
    }
}
D3D_HOOK(0x1001e6c0, crt_aullrem_1001e6c0, "53 8b 44 24 14 0b c0");

// 64-Bit-Multiplikation, Ergebnis EDX:EAX, räumt 16 Byte ab.
// FUNCTION: D3D 0x1001ec40
__declspec(naked) long long __stdcall crt_allmul_1001ec40(long long, long long) {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        mov ecx, dword ptr [esp + 0x10]
        or ecx, eax
        mov ecx, dword ptr [esp + 0xc]
        jnz L_1001ec59
        mov eax, dword ptr [esp + 0x4]
        mul ecx
        ret 0x10
    L_1001ec59:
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
D3D_HOOK(0x1001ec40, crt_allmul_1001ec40, "8b 44 24 08 8b 4c 24 10");

// 64-Bit-Linksschieben von EDX:EAX um CL, ab 64 Ergebnis 0 (Registerkonvention).
// FUNCTION: D3D 0x1001ec80
__declspec(naked) void crt_allshl_1001ec80() {
    __asm {
        cmp cl, 0x40
        jnc L_1001ec9a
        cmp cl, 0x20
        jnc L_1001ec90
        shld edx, eax, cl
        shl eax, cl
        ret
    L_1001ec90:
        mov edx, eax
        xor eax, eax
        and cl, 0x1f
        shl edx, cl
        ret
    L_1001ec9a:
        xor eax, eax
        xor edx, edx
        ret
    }
}
D3D_HOOK(0x1001ec80, crt_allshl_1001ec80, "80 f9 40 73 15 80 f9 20");

// ---- Pentium-FDIV-Prüfung (naked asm 1:1, absolute Adressen über die Zellen va_X)

// Teilt ST1 durch ST0 (FDIVP, Ergebnis in ST0) mit der Korrektur für den FDIV-Fehler alter Pentium-Prozessoren:
// Divisoren, deren obere Mantissenbits in der Tabelle 0x1002b220 stehen, werden vorher mit 0x1002b230 (bzw.
// 0x1002b234 bei Exponent 1) skaliert, denormalisierte mit 0x1002b238. Operanden als 10-Byte-Werte auf dem Stapel
// des Aufrufers ([esp+4] Divisor, [esp+0x10] Dividend), [esp+0x1c]/[esp+0x20] sind Ablage für das Steuerwort.
// Aufrufer sind die _adj_fdiv-Hilfen ab 0x1001f1c7 und 0x1001f8a1.
// FUNCTION: D3D 0x1001f0b0
__declspec(naked) void crt_fdiv_check_1001f0b0() {
    __asm {
        fld tbyte ptr [esp + 0x10]
        fld tbyte ptr [esp + 0x4]
    L_1001f0b8:
        mov eax, dword ptr [esp + 0x8]
        add eax, eax
        jnc L_1001f14a
        xor eax, 0x0e000000
        test eax, 0x0e000000
        jz L_1001f0d3
        fdivp st(1), st
        ret
    L_1001f0d3:
        shr eax, 0x1c
        push ecx
        mov ecx, va_1002b220
        cmp byte ptr [ecx + eax], 0x0
        pop ecx
        jnz L_1001f0e2
        fdivp st(1), st
        ret
    L_1001f0e2:
        mov eax, dword ptr [esp + 0xc]
        and eax, 0x7fff
        jz L_1001f154
        cmp eax, 0x7fff
        jz L_1001f154
        fnstcw word ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x1c]
        or eax, 0x33f
        and eax, 0xf3ff
        mov dword ptr [esp + 0x20], eax
        fldcw word ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x18]
        and eax, 0x7fff
        cmp eax, 0x1
        jz L_1001f133
        push ecx
        mov ecx, va_1002b230
        fmul dword ptr [ecx]
        pop ecx
        fxch st(1)
        push ecx
        mov ecx, va_1002b230
        fmul dword ptr [ecx]
        pop ecx
        fxch st(1)
        fldcw word ptr [esp + 0x1c]
        fdivp st(1), st
        ret
    L_1001f133:
        push ecx
        mov ecx, va_1002b234
        fmul dword ptr [ecx]
        pop ecx
        fxch st(1)
        push ecx
        mov ecx, va_1002b234
        fmul dword ptr [ecx]
        pop ecx
        fxch st(1)
        fldcw word ptr [esp + 0x1c]
        fdivp st(1), st
        ret
    L_1001f14a:
        mov eax, dword ptr [esp + 0x4]
        or eax, dword ptr [esp + 0x8]
        jnz L_1001f157
    L_1001f154:
        fdivp st(1), st
        ret
    L_1001f157:
        mov eax, dword ptr [esp + 0xc]
        and eax, 0x7fff
        jnz L_1001f154
        fnstcw word ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x1c]
        or eax, 0x33f
        and eax, 0xf3ff
        mov dword ptr [esp + 0x20], eax
        fldcw word ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x18]
        and eax, 0x7fff
        jz L_1001f198
        cmp eax, 0x7fff
        jz L_1001f1c0
        mov eax, dword ptr [esp + 0x14]
        add eax, eax
        jnc L_1001f1c0
        jmp L_1001f1a0
    L_1001f198:
        mov eax, dword ptr [esp + 0x14]
        add eax, eax
        jc L_1001f1c0
    L_1001f1a0:
        fxch st(1)
        fstp st(0)
        fld st(0)
        push ecx
        mov ecx, va_1002b238
        fmul dword ptr [ecx]
        pop ecx
        fstp tbyte ptr [esp + 0x4]
        fld tbyte ptr [esp + 0x10]
        fxch st(1)
        wait
        fldcw word ptr [esp + 0x1c]
        jmp L_1001f0b8
    L_1001f1c0:
        fldcw word ptr [esp + 0x1c]
        fdivp st(1), st
        ret
    }
}
D3D_HOOK(0x1001f0b0, crt_fdiv_check_1001f0b0, "db 6c 24 10 db 6c 24 04");

// ST1 / ST0 über 0x1001f0b0: legt beide Werte als 10-Byte-Operanden ab (EAX bleibt erhalten), Ergebnis in ST0.
// FUNCTION: D3D 0x1001f8a1
__declspec(naked) void crt_fdiv_st1_st0_1001f8a1() {
    __asm {
        push eax
        sub esp, 0x2c
        fstp tbyte ptr [esp + 0xc]
        fstp tbyte ptr [esp]
        call crt_fdiv_check_1001f0b0
        add esp, 0x2c
        pop eax
        ret
    }
}
D3D_HOOK(0x1001f8a1, crt_fdiv_st1_st0_1001f8a1, "50 83 ec 2c db 7c 24 0c");
