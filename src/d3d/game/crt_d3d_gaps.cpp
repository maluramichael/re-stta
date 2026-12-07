// CRT-Code der D3D.dll ohne Ghidra-Funktion (Lücken in .text, #3175), nachgebaut aus der Disassembly
// (objdump -d D3D_orig.dll). Gefunden über work/d3d_gap_live.py: Einsprünge, auf die .rdata/.data zeigen.
// Initialisierer-Tabellen in .data: 0x1002500c 0x1001ad91, 0x10025010 0x1001be58 (Ghidra), 0x10025014 0x10022e18;
// Terminatoren 0x10025020 0x1001ae36, 0x1002502c 0x10022e29. Ohne diese Nachbauten bricht der Start im Image mit
// gelöschtem D3D-.text (STTA_WIPE_TEXT=d3d) bei 0x1001ad91 ab.
#include "../hook.h"

#include <cstdint>

namespace {

int& g_nstream_100d3660() {
    return d3d::global<int>(0x100d3660);
}
void**& g_piob_100d2648() {
    return d3d::global<void**>(0x100d2648);
}
uint8_t& g_exit_close_100caba4() {
    return d3d::global<uint8_t>(0x100caba4);
}  // != 0: beim Ende alle Dateien schließen
LPTOP_LEVEL_EXCEPTION_FILTER& g_prev_filter_100caff8() {
    return d3d::global<LPTOP_LEVEL_EXCEPTION_FILTER>(0x100caff8);
}
uint8_t* iob_1002a9a8() {
    return &d3d::global<uint8_t>(0x1002a9a8);
}  // _iob[20], je 0x20 Byte
uint8_t** pioinfo_100d3680() {
    return &d3d::global<uint8_t*>(0x100d3680);
}  // __pioinfo[], Blöcke zu 32 x 8 Byte

auto crt_calloc_1001752b() {
    return d3d::orig<void* __cdecl(int, int)>(0x1001752b);
}
auto crt_amsg_exit_10018660() {
    return d3d::orig<void __cdecl(int)>(0x10018660);
}
auto crt_flsall_100188f2() {
    return d3d::orig<int __cdecl(int)>(0x100188f2);
}
auto crt_fclose_1001834e() {
    return d3d::orig<int __cdecl(void*)>(0x1001834e);
}
auto crt_free_10018a43() {
    return d3d::orig<void __cdecl(void*)>(0x10018a43);
}

}  // namespace

// __initstdio: Tabelle der Stream-Zeiger anlegen (Anzahl 0 -> 512, mindestens 20), die ersten 20 auf _iob setzen.
// stdin/stdout/stderr ohne gültiges Handle bekommen _file = -1.
// FUNCTION: D3D 0x1001ad91
void __cdecl crt_init_stdio_1001ad91() {
    int& n = g_nstream_100d3660();
    if (n == 0)
        n = 0x200;
    else if (n < 0x14)
        n = 0x14;
    g_piob_100d2648() = static_cast<void**>(crt_calloc_1001752b()(n, 4));
    if (!g_piob_100d2648()) {
        n = 0x14;
        g_piob_100d2648() = static_cast<void**>(crt_calloc_1001752b()(n, 4));
        if (!g_piob_100d2648()) crt_amsg_exit_10018660()(0x1a);
    }
    for (int i = 0; i < 0x14; ++i) g_piob_100d2648()[i] = iob_1002a9a8() + i * 0x20;
    for (int i = 0; i < 3; ++i) {
        const intptr_t h = *reinterpret_cast<intptr_t*>(pioinfo_100d3680()[i >> 5] + (i & 0x1f) * 8);
        if (h == -1 || h == 0) *reinterpret_cast<int*>(iob_1002a9a8() + i * 0x20 + 0x10) = -1;
    }
}
D3D_HOOK(0x1001ad91, crt_init_stdio_1001ad91, "a1 60 36 0d 10 56 6a 14");

// _flushall: alle Streams leeren, Zahl der geleerten.
// FUNCTION: D3D 0x100188e9
int __cdecl crt_flushall_100188e9() {
    return crt_flsall_100188f2()(1);
}
D3D_HOOK(0x100188e9, crt_flushall_100188e9, "6a 01 e8 02 00 00 00");

// _fcloseall: Streams ab 3 schließen (Zahl der erfolgreich geschlossenen), ab 20 auch freigeben.
// FUNCTION: D3D 0x1001eb17
int __cdecl crt_fcloseall_1001eb17() {
    int closed = 0;
    for (int i = 3; i < g_nstream_100d3660(); ++i) {
        auto* s = static_cast<uint8_t*>(g_piob_100d2648()[i]);
        if (!s) continue;
        if ((s[0xc] & 0x83) && crt_fclose_1001834e()(s) != -1) ++closed;
        if (i >= 0x14) {
            crt_free_10018a43()(g_piob_100d2648()[i]);
            g_piob_100d2648()[i] = nullptr;
        }
    }
    return closed;
}
D3D_HOOK(0x1001eb17, crt_fcloseall_1001eb17, "56 57 6a 03 33 ff 5e");

// __endstdio (Terminator): leeren, beim Prozessende auch schließen.
// FUNCTION: D3D 0x1001ae36
void __cdecl crt_end_stdio_1001ae36() {
    crt_flushall_100188e9();
    if (g_exit_close_100caba4()) crt_fcloseall_1001eb17();
}
D3D_HOOK(0x1001ae36, crt_end_stdio_1001ae36, "e8 ae da ff ff 80 3d");

// Initialisierer: C++-Filter 0x10022dd2 als Unhandled-Exception-Filter setzen, vorigen merken.
// FUNCTION: D3D 0x10022e18
void __cdecl crt_set_cxx_filter_10022e18() {
    g_prev_filter_100caff8() = SetUnhandledExceptionFilter(d3d::orig<long __stdcall(EXCEPTION_POINTERS*)>(0x10022dd2));
}
D3D_HOOK(0x10022e18, crt_set_cxx_filter_10022e18, "68 d2 2d 02 10 ff 15");

// Terminator: vorigen Filter wiederherstellen.
// FUNCTION: D3D 0x10022e29
void __cdecl crt_restore_filter_10022e29() {
    SetUnhandledExceptionFilter(g_prev_filter_100caff8());
}
D3D_HOOK(0x10022e29, crt_restore_filter_10022e29, "ff 35 f8 af 0c 10 ff 15");

// _cropzeros (Zeiger 0x10028954, von 0x10017428 gesetzt, aus der Gleitkomma-Ausgabe von printf): nach dem
// Dezimalzeichen [0x1002b150] die Nullen vor dem Exponenten bzw. dem Ende streichen, ein dann letztes
// Dezimalzeichen mit; Rest (Exponent) nachrücken. Ohne Dezimalzeichen unverändert.
// FUNCTION: D3D 0x10018bbd
void __cdecl crt_cropzeros_10018bbd(char* s) {
    const char dp = d3d::global<char>(0x1002b150);
    while (*s && *s != dp) ++s;
    if (!*s++) return;
    char* e = s;
    while (*e && *e != 'e' && *e != 'E') ++e;
    char* d = e - 1;
    while (*d == '0') --d;
    if (*d == dp) --d;
    do {
        *++d = *e;
    } while (*e++);
}
D3D_HOOK(0x10018bbd, crt_cropzeros_10018bbd, "8b 44 24 04 8a 15 50 b1 02 10");

// _positive (Zeiger 0x10028960): 1, wenn *x >= 0.0 (auch -0.0), sonst 0; NaN wie im Original (FCOMP, JB) 0.
// FUNCTION: D3D 0x10018c0b
int __cdecl crt_positive_10018c0b(const double* x) {
    return *x >= 0.0 ? 1 : 0;
}
D3D_HOOK(0x10018c0b, crt_positive_10018c0b, "8b 44 24 04 dd 00 dc 1d 58 33 02 10");
