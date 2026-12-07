// CRT-Funktionen der D3D.dll aus 0x10017000 bis 0x10018c00 (davor bis 0x100173e0 die letzten Treiberfunktionen),
// nachgebaut aus der Disassembly, Beleg ghidra/dump.py <adresse> --modul D3D.
// Vorlage für Funktionen mit Gegenstück in der Exe: src/re/game/crt_54.cpp, crt_55a.cpp, crt_55c.cpp (eigener Code).
// Startcode, Exit, Heap-Kern, _chkstk und Kern von pow stehen seit #3175 in crt_d3d_5.cpp bis crt_d3d_7.cpp und
// crt_d3d_entry.cpp.
#include <cstdarg>
#include <cstdint>

#include "../hook.h"

namespace {

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

inline uint32_t u32(const void* p) {
    return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p));
}
inline uint8_t* ptr8(uint32_t v) {
    return reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(v));
}

// Listenfunktionen des Treibers (Namen wie in src/d3d).
auto list_first_10015fd0() {
    return d3d::orig<uint32_t __cdecl(uint32_t*)>(0x10015fd0);
}
auto list_next_10015ea0() {
    return d3d::orig<uint32_t __cdecl(uint32_t, uint32_t*)>(0x10015ea0);
}
auto list_unlink_10015f00() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015f00);
}
auto list_is_empty_10015ff0() {
    return d3d::orig<int __cdecl(uint32_t*)>(0x10015ff0);
}
auto list_push_back_10015ec0() {
    return d3d::orig<int __cdecl(uint32_t*, uint32_t*)>(0x10015ec0);
}
auto pool_release_node_10016d00() {
    return d3d::orig<int __cdecl(uint32_t, uint32_t)>(0x10016d00);
}

// CRT der Original-DLL, noch nicht nachgebaut (Zweck aus dem Exe-Gegenstück, Signatur aus PUSH und ADD ESP).
auto crt_output_10018f9e() {
    return d3d::orig<int __cdecl(void*, const char*, va_list)>(0x10018f9e);
}
auto crt_input_1001ae4a() {
    return d3d::orig<int __cdecl(void*, const char*, va_list)>(0x1001ae4a);
}
auto crt_strlen_1001b900() {
    return d3d::orig<uint32_t __cdecl(const char*)>(0x1001b900);
}
auto crt_mbsdec_1001ba4c() {
    return d3d::orig<uint8_t* __cdecl(const char*, const char*)>(0x1001ba4c);
}
auto crt_mbs_strncpy_1001be74() {
    return d3d::orig<char* __cdecl(char*, const char*, uint32_t)>(0x1001be74);
}
auto crt_map_oserr_1001befe() {
    return d3d::orig<void __cdecl(DWORD)>(0x1001befe);
}
auto crt_isatty_1001ad6b() {
    return d3d::orig<int __cdecl(int)>(0x1001ad6b);
}
auto crt_getbuf_1001ad27() {
    return d3d::orig<void __cdecl(void*)>(0x1001ad27);
}
auto crt_write_1001ab7a() {
    return d3d::orig<int __cdecl(int, const char*, uint32_t)>(0x1001ab7a);
}
auto crt_lseek_1001a912() {
    return d3d::orig<int __cdecl(int, long, int)>(0x1001a912);
}
auto crt_read_1001c7d1() {
    return d3d::orig<int __cdecl(int, char*, uint32_t)>(0x1001c7d1);
}
auto crt_isctype_1001c9c7() {
    return d3d::orig<int __cdecl(int, int)>(0x1001c9c7);
}
auto crt_memmove_1001ca40() {
    return d3d::orig<void* __cdecl(void*, const void*, uint32_t)>(0x1001ca40);
}
auto crt_ftell_1001cd75() {
    return d3d::orig<long __cdecl(void*)>(0x1001cd75);
}
auto crt_close_1001cecd() {
    return d3d::orig<int __cdecl(int)>(0x1001cecd);
}
auto crt_freebuf_1001cf80() {
    return d3d::orig<void __cdecl(void*)>(0x1001cf80);
}
auto crt_openfile_1001cfab() {
    return d3d::orig<void* __cdecl(const char*, const char*, int, void*)>(0x1001cfab);
}
auto crt_getstream_1001d11b() {
    return d3d::orig<void* __cdecl()>(0x1001d11b);
}
auto crt_strcpy_1001d1a0() {
    return d3d::orig<char* __cdecl(char*, const char*)>(0x1001d1a0);
}
auto crt_commit_1001d9c6() {
    return d3d::orig<int __cdecl(int)>(0x1001d9c6);
}
auto crt_set_temp_buffer_1001da1d() {
    return d3d::orig<int __cdecl(void*)>(0x1001da1d);
}
auto crt_release_temp_buffer_1001daaa() {
    return d3d::orig<void __cdecl(int, void*)>(0x1001daaa);
}
auto crt_tolower_1001dc4d() {
    return d3d::orig<int __cdecl(int)>(0x1001dc4d);
}
auto crt_heap_alloc_100189cf() {
    return d3d::orig<void* __cdecl(uint32_t)>(0x100189cf);
}
auto fn_10018a43() {
    return d3d::orig<void __cdecl(void*)>(0x10018a43);
}
auto crt_call_new_handler_10019808() {
    return d3d::orig<int __cdecl(uint32_t)>(0x10019808);
}

// Globals der CRT der Original-DLL.
uint32_t& g_100bdab8() {
    return d3d::global<uint32_t>(0x100bdab8);
}
char* g_format_buffer_100bd69c() {
    return &d3d::global<char>(0x100bd69c);
}  // 0x400 Byte
int& g_errno_100cab64() {
    return d3d::global<int>(0x100cab64);
}
int& g_doserrno_100cab68() {
    return d3d::global<int>(0x100cab68);
}
int& g_new_mode_100cab54() {
    return d3d::global<int>(0x100cab54);
}
int& g_mb_cur_max_1002b14c() {
    return d3d::global<int>(0x1002b14c);
}
uint8_t*& g_lead_table_1002af40() {
    return d3d::global<uint8_t*>(0x1002af40);
}  // zwei Byte je Zeichen
char& g_decimal_point_1002b150() {
    return d3d::global<char>(0x1002b150);
}
uint8_t* g_mbctype_100d2541() {
    return &d3d::global<uint8_t>(0x100d2541);
}  // Bit 2 = Lead-Byte
int& g_nstream_100d3660() {
    return d3d::global<int>(0x100d3660);
}
void**& g_piob_100d2648() {
    return d3d::global<void**>(0x100d2648);
}
uint8_t** g_osfile_blocks_100d3680() {
    return &d3d::global<uint8_t*>(0x100d3680);
}  // je 32 Deskriptoren 8 Byte
uint8_t* g_badioinfo_1002a9a0() {
    return &d3d::global<uint8_t>(0x1002a9a0);
}
void* g_stream_1002a9c8() {
    return &d3d::global<uint8_t>(0x1002a9c8);
}
void* g_stream_1002a9e8() {
    return &d3d::global<uint8_t>(0x1002a9e8);
}

// Eintrag der Deskriptortabelle (Flags bei +4), -1 liefert den Platzhalter 0x1002a9a0.
uint8_t* osfile_entry(int fd) {
    if (fd == -1) return g_badioinfo_1002a9a0();
    return g_osfile_blocks_100d3680()[fd >> 5] + (fd & 0x1f) * 8;
}

using CmpFn = int(__cdecl*)(const void*, const void*);

// Zellen für die naked-Rümpfe: Ghidra-Adresse + delta, gefüllt von fill_cells_dc0 vor dem Setzen der Hooks.
// Jeder Zugriff des Originals auf eine absolute Adresse X geht über va_X: Speicheroperand als
// push r / mov r, va_X / Befehl mit [r] / pop r, Adresse als Direktwert als mov reg, va_X, CALL X als
// call [va_X], Sprung nach X als Sprung auf push [va_X] / ret. Übrige Befehle bytegleich mit dem Original.
uint32_t va_10017d92;
uint32_t va_10028920;
uint32_t va_10028930;
uint32_t va_10028940;
uint32_t va_100cab08;
uint32_t va_1001c467;
uint32_t va_1001c4c5;
uint32_t va_1001c4dc;
uint32_t va_1001c538;
uint32_t va_1001c54e;
uint32_t va_1001c55b;
uint32_t va_1002af10;
uint32_t va_1002af1a;

uint32_t resolve_va(uint32_t a) {
    return u32(&d3d::global<char>(a));
}

void fill_cells_dc0() {
    va_10017d92 = resolve_va(0x10017d92);
    va_10028920 = resolve_va(0x10028920);
    va_10028930 = resolve_va(0x10028930);
    va_10028940 = resolve_va(0x10028940);
    va_100cab08 = resolve_va(0x100cab08);
    va_1001c467 = resolve_va(0x1001c467);
    va_1001c4c5 = resolve_va(0x1001c4c5);
    va_1001c4dc = resolve_va(0x1001c4dc);
    va_1001c538 = resolve_va(0x1001c538);
    va_1001c54e = resolve_va(0x1001c54e);
    va_1001c55b = resolve_va(0x1001c55b);
    va_1002af10 = resolve_va(0x1002af10);
    va_1002af1a = resolve_va(0x1002af1a);
}
D3D_INIT(fill_cells_dc0);

}  // namespace

// ---- Treiberfunktionen am Ende des Codes ----

// Bei allen Einträgen der Liste obj+0x6c Bit 0 im Feld +0x18 setzen; EAX am Ende ist das letzte list_next (0).
// FUNCTION: D3D 0x100171d0
uint32_t __cdecl list_set_flag1_100171d0(uint8_t* obj) {
    uint32_t* list = reinterpret_cast<uint32_t*>(obj + 0x6c);
    uint32_t e = list_first_10015fd0()(list);
    while (e != 0) {
        at<uint32_t>(ptr8(e), 0x18) |= 1;
        e = list_next_10015ea0()(u32(list), reinterpret_cast<uint32_t*>(ptr8(e)));
    }
    return e;
}
D3D_HOOK(0x100171d0, list_set_flag1_100171d0, "8b 44 24 04 56 8d 70 6c");

// Liste leeren: solange sie einen ersten Eintrag hat, 0x10016d00(a, Eintrag) rufen (entfernt ihn dort).
// FUNCTION: D3D 0x10017200
uint32_t __cdecl list_drain_10017200(uint32_t a, uint32_t* list) {
    uint32_t e = list_first_10015fd0()(list);
    while (e != 0) {
        pool_release_node_10016d00()(a, e);
        e = list_first_10015fd0()(list);
    }
    return e;
}
D3D_HOOK(0x10017200, list_drain_10017200, "56 8b 74 24 0c 56");

// Knoten aus der Liste (node+0xc)+0x88 lösen: Eintrag mit [Eintrag+8] == node suchen, Unterliste node+0x10 über
// 0x10017200 leeren, Eintrag und Knoten auslösen, beim Besitzer node+8 Bit 7 von +0x44 löschen, wenn dessen
// Liste +0x6c leer ist, dann Knoten nach a+0x120 und Eintrag nach a+0x108 (freie Listen).
// FUNCTION: D3D 0x10017230
int __cdecl node_detach_10017230(uint8_t* a, uint8_t* node) {
    uint32_t* list = reinterpret_cast<uint32_t*>(at<uint8_t*>(node, 0xc) + 0x88);
    uint32_t e = list_first_10015fd0()(list);
    if (e == 0) return 0;
    while (at<uint8_t*>(ptr8(e), 8) != node) {
        e = list_next_10015ea0()(u32(list), reinterpret_cast<uint32_t*>(ptr8(e)));
        if (e == 0) return 0;
    }
    list_drain_10017200(u32(a), reinterpret_cast<uint32_t*>(node + 0x10));
    list_unlink_10015f00()(reinterpret_cast<uint32_t*>(ptr8(e)));
    list_unlink_10015f00()(reinterpret_cast<uint32_t*>(node));
    if (list_is_empty_10015ff0()(reinterpret_cast<uint32_t*>(at<uint8_t*>(node, 8) + 0x6c)) != 0) {
        at<uint8_t>(at<uint8_t*>(node, 8), 0x44) &= 0x7f;
    }
    at<uint32_t>(node, 8) = 0;
    at<uint32_t>(node, 0xc) = 0;
    list_push_back_10015ec0()(reinterpret_cast<uint32_t*>(a + 0x120), reinterpret_cast<uint32_t*>(node));
    return list_push_back_10015ec0()(reinterpret_cast<uint32_t*>(a + 0x108), reinterpret_cast<uint32_t*>(ptr8(e)));
}
D3D_HOOK(0x10017230, node_detach_10017230, "53 55 8b 6c 24 10 56 57");

// Schnitt zweier Rechtecke {x0, y0, x1, y1}: out = {max x0, max y0, min x1, min y1}, 1 wenn er nicht leer ist.
// NaN wie im Original: max nimmt bei NaN b, min nimmt a, die Abschlussvergleiche gelten bei NaN als "kleiner".
// FUNCTION: D3D 0x100172d0
int __cdecl rect_intersect_100172d0(const float* a, const float* b, float* out) {
    const float y0 = a[1] > b[1] ? a[1] : b[1];
    out[1] = y0;
    const float x0 = a[0] > b[0] ? a[0] : b[0];
    out[0] = x0;
    const float x1 = !(a[2] >= b[2]) ? a[2] : b[2];
    out[2] = x1;
    const float y1 = !(a[3] >= b[3]) ? a[3] : b[3];
    out[3] = y1;
    if (y0 >= y1) return 0;
    if (x0 >= x1) return 0;
    return 1;
}
D3D_HOOK(0x100172d0, rect_intersect_100172d0, "8b 4c 24 04 8b 54 24 08 57");

// FUNCTION: D3D 0x10017380
void __cdecl crt_init_critsec_10017380(CRITICAL_SECTION* cs) {
    InitializeCriticalSection(cs);
}
D3D_HOOK(0x10017380, crt_init_critsec_10017380, "8b 44 24 04 50");

// FUNCTION: D3D 0x100173b0
void __cdecl crt_enter_critsec_100173b0(CRITICAL_SECTION* cs) {
    EnterCriticalSection(cs);
}
D3D_HOOK(0x100173b0, crt_enter_critsec_100173b0, "8b 44 24 04 50");

// FUNCTION: D3D 0x100173c0
void __cdecl crt_leave_critsec_100173c0(CRITICAL_SECTION* cs) {
    LeaveCriticalSection(cs);
}
D3D_HOOK(0x100173c0, crt_leave_critsec_100173c0, "8b 44 24 04 50");

// Erst betreten (wie im Original), dann löschen.
// FUNCTION: D3D 0x10017390
void __cdecl crt_delete_critsec_10017390(CRITICAL_SECTION* cs) {
    crt_enter_critsec_100173b0(cs);
    DeleteCriticalSection(cs);
}
D3D_HOOK(0x10017390, crt_delete_critsec_10017390, "56 8b 74 24 08 56");

// FUNCTION: D3D 0x100173d0
uint32_t __cdecl get_dword_100bdab8_100173d0() {
    return g_100bdab8();
}
D3D_HOOK(0x100173d0, get_dword_100bdab8_100173d0, "a1 b8 da 0b 10");

// ---- CRT ----

// _vsnprintf: Zeichenketten-Stream {ptr, cnt, base, flag 0x42} auf dem Stapel, Ausgabe über 0x10018f9e, dann
// abschließende 0 (bei vollem Puffer über _flsbuf, das dann nur -1 liefert). Ergebnis von 0x10018f9e.
// FUNCTION: D3D 0x10017460
int __cdecl crt_vsnprintf_10017460(char* buf, int count, const char* fmt, va_list ap);

// Formatieren in den festen Puffer 0x100bd69c (0x400 Byte), liefert den Puffer.
// FUNCTION: D3D 0x100173e0
char* __cdecl format_static_100173e0(const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    crt_vsnprintf_10017460(g_format_buffer_100bd69c(), 0x400, fmt, ap);
    va_end(ap);
    return g_format_buffer_100bd69c();
}
D3D_HOOK(0x100173e0, format_static_100173e0, "8b 4c 24 04 8d 44 24 08");

int __cdecl crt_flsbuf_100177dd(int ch, void* f);

int __cdecl crt_vsnprintf_10017460(char* buf, int count, const char* fmt, va_list ap) {
    uint32_t file[8] = {};
    file[0] = u32(buf);
    file[1] = static_cast<uint32_t>(count);
    file[2] = u32(buf);
    file[3] = 0x42;
    const int r = crt_output_10018f9e()(file, fmt, ap);
    const int left = static_cast<int>(--file[1]);
    if (left < 0) {
        crt_flsbuf_100177dd(0, file);
    } else {
        *ptr8(file[0]) = 0;
    }
    return r;
}
D3D_HOOK(0x10017460, crt_vsnprintf_10017460, "55 8b ec 83 ec 20");

// sprintf: wie _vsnprintf mit Länge 0x7fffffff.
// FUNCTION: D3D 0x100174b0
int __cdecl crt_sprintf_100174b0(char* buf, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    uint32_t file[8] = {};
    file[0] = u32(buf);
    file[1] = 0x7fffffff;
    file[2] = u32(buf);
    file[3] = 0x42;
    const int r = crt_output_10018f9e()(file, fmt, ap);
    va_end(ap);
    const int left = static_cast<int>(--file[1]);
    if (left < 0) {
        crt_flsbuf_100177dd(0, file);
    } else {
        *ptr8(file[0]) = 0;
    }
    return r;
}
D3D_HOOK(0x100174b0, crt_sprintf_100174b0, "55 8b ec 83 ec 20");

// __ftol: ST0 mit Rundungsart "abschneiden" nach EDX:EAX, verbraucht genau ST0, Steuerwort danach wie vorher.
// Register-Konvention, darum 1:1 aus dem Maschinencode.
// FUNCTION: D3D 0x10017504
__declspec(naked) void crt_ftol_10017504() {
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
D3D_HOOK(0x10017504, crt_ftol_10017504, "55 8b ec 83 c4 f4");

// n Bytes zwischen a und b vertauschen; liefert a + n (a bei a == b).
// FUNCTION: D3D 0x100177b1
uint8_t* __cdecl crt_swap_bytes_100177b1(uint8_t* a, uint8_t* b, int n) {
    if (a == b) return a;
    for (; n != 0; --n) {
        const uint8_t t = *a;
        *a++ = *b;
        *b++ = t;
    }
    return a;
}
D3D_HOOK(0x100177b1, crt_swap_bytes_100177b1, "8b 44 24 04 8b 4c 24 08 3b c1");

// Auswahlsortierung für kleine Bereiche (lo bis hi einschließlich): größtes Element nach hinten tauschen.
// FUNCTION: D3D 0x10017763
void __cdecl crt_shortsort_10017763(uint8_t* lo, uint8_t* hi, unsigned width, CmpFn cmp) {
    if (hi <= lo) return;
    do {
        uint8_t* max = lo;
        for (uint8_t* p = lo + width; p <= hi; p += width) {
            if (cmp(p, max) > 0) max = p;
        }
        crt_swap_bytes_100177b1(max, hi, static_cast<int>(width));
        hi -= width;
    } while (hi > lo);
}
D3D_HOOK(0x10017763, crt_shortsort_10017763, "55 8b ec 8b 45 08 57");

// qsort: Teilung um das mittlere Element, bis 8 Elemente Auswahlsortierung, eigener Stapel mit 30 Einträgen.
// FUNCTION: D3D 0x1001760f
void __cdecl crt_qsort_1001760f(void* base, unsigned num, unsigned width, CmpFn cmp) {
    if (num < 2 || width == 0) return;
    uint8_t* lostk[30];
    uint8_t* histk[30];
    int stkptr = 0;
    uint8_t* lo = static_cast<uint8_t*>(base);
    uint8_t* hi = lo + (num - 1) * width;
    for (;;) {
        const unsigned size = static_cast<unsigned>(hi - lo) / width + 1;
        if (size <= 8) {
            crt_shortsort_10017763(lo, hi, width, cmp);
        } else {
            crt_swap_bytes_100177b1(lo + (size >> 1) * width, lo, static_cast<int>(width));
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
                crt_swap_bytes_100177b1(loguy, higuy, static_cast<int>(width));
            }
            crt_swap_bytes_100177b1(lo, higuy, static_cast<int>(width));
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
D3D_HOOK(0x1001760f, crt_qsort_1001760f, "55 8b ec 81 ec f8 00 00 00");

// _flsbuf: Zeichen in einen vollen Schreibpuffer, Puffer ggf. anlegen (stdout 0x1002a9c8 und stderr 0x1002a9e8 nur,
// wenn 0x1001ad6b 0 liefert), Inhalt schreiben; -1 und Flag 0x20 bei Fehler, sonst das Zeichen als Byte.
// FUNCTION: D3D 0x100177dd
int __cdecl crt_flsbuf_100177dd(int ch, void* f) {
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
        if ((f != g_stream_1002a9c8() && f != g_stream_1002a9e8()) || crt_isatty_1001ad6b()(fd) == 0) {
            crt_getbuf_1001ad27()(f);
        }
    }
    int n;
    if (at<uint16_t>(f, 0xc) & 0x108) {
        char* base = at<char*>(f, 8);
        n = static_cast<int>(at<char*>(f, 0) - base);
        at<char*>(f, 0) = base + 1;
        at(f, 4) = at(f, 0x18) - 1;
        if (n > 0) {
            written = crt_write_1001ab7a()(fd, base, static_cast<uint32_t>(n));
        } else if (osfile_entry(fd)[4] & 0x20) {
            crt_lseek_1001a912()(fd, 0, 2);
        }
        *at<char*>(f, 8) = static_cast<char>(ch);
    } else {
        n = 1;
        const char c = static_cast<char>(ch);
        written = crt_write_1001ab7a()(fd, &c, 1);
    }
    if (written != n) {
        at(f, 0xc) |= 0x20;
        return -1;
    }
    return ch & 0xff;
}
D3D_HOOK(0x100177dd, crt_flsbuf_100177dd, "55 8b ec 53 56 8b 75 0c");

// sscanf: Lese-Stream {ptr = s, cnt = strlen(s), base = s, flag 0x49} auf dem Stapel, Eingabe über 0x1001ae4a.
// FUNCTION: D3D 0x100178f2
int __cdecl crt_sscanf_100178f2(const char* s, const char* fmt, ...) {
    uint32_t file[8] = {};
    file[3] = 0x49;
    file[2] = u32(s);
    file[0] = u32(s);
    file[1] = crt_strlen_1001b900()(s);
    va_list ap;
    va_start(ap, fmt);
    const int r = crt_input_1001ae4a()(file, fmt, ap);
    va_end(ap);
    return r;
}
D3D_HOOK(0x100178f2, crt_sscanf_100178f2, "55 8b ec 83 ec 20");

// strncmp: s1 bis zur 0 oder count Zeichen, Vergleich als vorzeichenlose Bytes, Ergebnis -1, 0 oder 1.
// 1:1 aus dem Maschinencode (REPNE SCASB / REPE CMPSB).
// FUNCTION: D3D 0x10017930
__declspec(naked) int __cdecl crt_strncmp_10017930(const char*, const char*, uint32_t) {
    __asm {
        push ebp
        mov ebp, esp
        push edi
        push esi
        push ebx
        mov ecx, dword ptr [ebp + 0x10]
        jecxz L_10017961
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
        ja L_1001795f
        jz L_10017961
        dec ecx
        dec ecx
    L_1001795f:
        not ecx
    L_10017961:
        mov eax, ecx
        pop ebx
        pop esi
        pop edi
        leave
        ret
    }
}
D3D_HOOK(0x10017930, crt_strncmp_10017930, "55 8b ec 57 56 53 8b 4d 10");

// strstr: erstes Vorkommen von sub in s, leeres sub liefert s (ein Zeichen geht im Original über strchr).
// FUNCTION: D3D 0x10017970
char* __cdecl crt_strstr_10017970(char* s, const char* sub) {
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
D3D_HOOK(0x10017970, crt_strstr_10017970, "8b 4c 24 08 57 53 56 8a 11");

// strncpy: höchstens count Zeichen kopieren, nach dem Ende der Quelle bis count mit 0 auffüllen; gibt dest zurück.
// FUNCTION: D3D 0x100179f0
char* __cdecl crt_strncpy_100179f0(char* dest, const char* src, uint32_t count) {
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
D3D_HOOK(0x100179f0, crt_strncpy_100179f0, "8b 4c 24 0c 57 85 c9");

// _makepath: Laufwerk, Verzeichnis (Trenner nur bei Bedarf, letztes Zeichen über 0x1001ba4c), Name, Endung (Punkt
// nur bei Bedarf).
// FUNCTION: D3D 0x10017aee
void __cdecl crt_makepath_10017aee(char* out, const char* drive, const char* dir, const char* fname, const char* ext) {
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
        const uint8_t* last = crt_mbsdec_1001ba4c()(dir, s);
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
D3D_HOOK(0x10017aee, crt_makepath_10017aee, "55 8b ec 8b 45 0c 56");

// _splitpath: Laufwerk, Verzeichnis (bis zum letzten / oder \), Name und Endung (ab dem letzten Punkt), je höchstens
// 255 Zeichen über 0x1001be74; Doppelbyte-Zeichen über die Tabelle 0x100d2541 (Bit 2) übersprungen.
// FUNCTION: D3D 0x10017b7f
void __cdecl crt_splitpath_10017b7f(const char* path, char* drive, char* dir, char* fname, char* ext) {
    const char* p = path;
    const char* dot = nullptr;
    if (crt_strlen_1001b900()(path) >= 1 && path[1] == ':') {
        if (drive != nullptr) {
            crt_mbs_strncpy_1001be74()(drive, path, 2);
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
            const uint8_t c = static_cast<uint8_t>(*q);
            if (g_mbctype_100d2541()[c] & 4) {
                ++q;
            } else if (c == '/' || c == '\\') {
                after_slash = q + 1;
            } else if (c == '.') {
                dot = q;
            }
            ++q;
        } while (*q != 0);
        end = q;
        if (after_slash != nullptr) {
            if (dir != nullptr) {
                uint32_t n = static_cast<uint32_t>(after_slash - p);
                if (n >= 0xff) n = 0xff;
                crt_mbs_strncpy_1001be74()(dir, p, n);
                dir[n] = 0;
            }
            p = after_slash;
            have_dir = true;
        }
    }
    if (!have_dir && dir != nullptr) *dir = 0;
    if (dot != nullptr && dot >= p) {
        if (fname != nullptr) {
            uint32_t n = static_cast<uint32_t>(dot - p);
            if (n >= 0xff) n = 0xff;
            crt_mbs_strncpy_1001be74()(fname, p, n);
            fname[n] = 0;
        }
        if (ext != nullptr) {
            uint32_t n = static_cast<uint32_t>(end - dot);
            if (n >= 0xff) n = 0xff;
            crt_mbs_strncpy_1001be74()(ext, dot, n);
            ext[n] = 0;
        }
    } else {
        if (fname != nullptr) {
            uint32_t n = static_cast<uint32_t>(end - p);
            if (n >= 0xff) n = 0xff;
            crt_mbs_strncpy_1001be74()(fname, p, n);
            fname[n] = 0;
        }
        if (ext != nullptr) *ext = 0;
    }
}
D3D_HOOK(0x10017b7f, crt_splitpath_10017b7f, "55 8b ec 51 83 65 fc 00");

char* __cdecl crt_getcwd_100183f0(char* buf, int size);
void* __cdecl crt_malloc_10018991(uint32_t size);

// _fullpath: voller Pfad per GetFullPathNameA, ohne Puffer 0x104 Byte per malloc; leerer Pfad = aktuelles Verzeichnis.
// FUNCTION: D3D 0x10017cc6
char* __cdecl crt_fullpath_10017cc6(char* buf, const char* path, uint32_t maxlen) {
    if (path == nullptr || *path == 0) return crt_getcwd_100183f0(buf, static_cast<int>(maxlen));
    char* dst = buf;
    if (dst == nullptr) {
        dst = static_cast<char*>(crt_malloc_10018991(0x104));
        if (dst == nullptr) {
            g_errno_100cab64() = 0xc;
            return nullptr;
        }
        maxlen = 0x104;
    }
    char* filepart;
    const DWORD r = GetFullPathNameA(path, maxlen, dst, &filepart);
    if (r >= maxlen) {
        if (buf == nullptr) fn_10018a43()(dst);
        g_errno_100cab64() = 0x22;
        return nullptr;
    }
    if (r == 0) {
        if (buf == nullptr) fn_10018a43()(dst);
        crt_map_oserr_1001befe()(GetLastError());
        return nullptr;
    }
    return dst;
}
D3D_HOOK(0x10017cc6, crt_fullpath_10017cc6, "55 8b ec 53 8b 5d 0c");

// Hülle von pow (_CIpow): ST1 und ST0 als double auf den Stapel, EAX = obere Hälfte, Kern 0x10017d92 (Ergebnis in
// ST0). Register-Konvention, darum 1:1 aus dem Maschinencode, Aufruf des Kerns über die Zelle.
// FUNCTION: D3D 0x10017d70
__declspec(naked) void crt_cipow_10017d70() {
    __asm {
        sub esp, 0x10
        fxch st(1)
        fstp qword ptr [esp]
        fst qword ptr [esp + 0x8]
        mov eax, dword ptr [esp + 0xc]
        call dword ptr [va_10017d92]
        add esp, 0x10
        ret
    }
}
D3D_HOOK(0x10017d70, crt_cipow_10017d70, "83 ec 10 d9 c9 dd 1c 24");

// Helfer von pow: ist ST0 ganzzahlig, CL = 1 (ungerade) bzw. 2 (gerade), ST0 danach halbiert und bleibt stehen;
// sonst CL = 0 und ST0 wird verworfen. Register-Konvention, 1:1 (Faktor 0.5 aus 0x10028920 über die Zelle).
// FUNCTION: D3D 0x10017f65
__declspec(naked) void crt_int_parity_10017f65() {
    __asm {
        fld st(0)
        frndint
        fcomp st(1)
        mov cl, 0x0
        fstsw ax
        sahf
        jnz L_10017f8a
        push edx
        mov edx, va_10028920
        fmul qword ptr [edx]
        pop edx
        inc cl
        fld st(0)
        frndint
        fcompp
        fstsw ax
        sahf
        jnz L_10017f89
        inc cl
    L_10017f89:
        ret
    L_10017f8a:
        fstp st(0)
        ret
    }
}
D3D_HOOK(0x10017f65, crt_int_parity_10017f65, "d9 c0 d9 fc d8 d9");

// _filbuf: Lesepuffer füllen (Puffer ggf. anlegen), erstes Zeichen liefern; Dateiende Flag 0x10, Fehler 0x20, dann -1.
// FUNCTION: D3D 0x10017f8d
int __cdecl crt_filbuf_10017f8d(void* f) {
    int flags = at(f, 0xc);
    if (!(flags & 0x83) || (flags & 0x40)) return -1;
    if (flags & 2) {
        at(f, 0xc) = flags | 0x20;
        return -1;
    }
    flags |= 1;
    at(f, 0xc) = flags;
    if ((flags & 0x10c) == 0) {
        crt_getbuf_1001ad27()(f);
    } else {
        at<uint8_t*>(f, 0) = at<uint8_t*>(f, 8);
    }
    const int r = crt_read_1001c7d1()(at(f, 0x10), at<char*>(f, 8), at<uint32_t>(f, 0x18));
    at(f, 4) = r;
    if (r == 0 || r == -1) {
        at(f, 0xc) |= r != 0 ? 0x20 : 0x10;
        at(f, 4) = 0;
        return -1;
    }
    const int fl = at(f, 0xc);
    if (!(fl & 0x82)) {
        if ((osfile_entry(at(f, 0x10))[4] & 0x82) == 0x82) at(f, 0xc) = fl | 0x2000;
    }
    if (at(f, 0x18) == 0x200 && (at(f, 0xc) & 8) && !(at(f, 0xc) & 0x400)) at(f, 0x18) = 0x1000;
    at(f, 4) = r - 1;
    uint8_t* p = at<uint8_t*>(f, 0);
    const int c = *p;
    at<uint8_t*>(f, 0) = p + 1;
    return c;
}
D3D_HOOK(0x10017f8d, crt_filbuf_10017f8d, "56 8b 74 24 08 8b 46 0c");

// isdigit: bei mehr als einem Byte je Zeichen über 0x1001c9c7(c, 4), sonst Bit 2 des ersten Tabellenbytes.
// FUNCTION: D3D 0x10018066
int __cdecl crt_isdigit_10018066(int c) {
    if (g_mb_cur_max_1002b14c() > 1) return crt_isctype_1001c9c7()(c, 4);
    return g_lead_table_1002af40()[c * 2] & 4;
}
D3D_HOOK(0x10018066, crt_isdigit_10018066, "83 3d 4c b1 02 10 01 7e 0e");

// isspace: wie isdigit mit Maske 8.
// FUNCTION: D3D 0x1001808e
int __cdecl crt_isspace_1001808e(int c) {
    if (g_mb_cur_max_1002b14c() > 1) return crt_isctype_1001c9c7()(c, 8);
    return g_lead_table_1002af40()[c * 2] & 8;
}
D3D_HOOK(0x1001808e, crt_isspace_1001808e, "83 3d 4c b1 02 10 01 7e 0e");

// fread: erst aus dem Puffer kopieren, große Reste in ganzen Puffergrößen direkt lesen, Einzelbytes über _filbuf.
// Dateiende: Flag 0x10, Lesefehler: Flag 0x20; dann Anzahl der vollständig gelesenen Elemente.
// FUNCTION: D3D 0x100180b6
uint32_t __cdecl crt_fread_100180b6(void* buf, uint32_t size, uint32_t count, void* f) {
    const uint32_t total = size * count;
    uint32_t remaining = total;
    if (total == 0) return 0;
    uint8_t* dst = static_cast<uint8_t*>(buf);
    uint32_t bufsiz = (at<uint16_t>(f, 0xc) & 0x10c) != 0 ? at<uint32_t>(f, 0x18) : 0x1000;
    do {
        if ((at<uint16_t>(f, 0xc) & 0x10c) != 0 && at(f, 4) != 0) {
            const uint32_t cnt = at<uint32_t>(f, 4);
            const uint32_t n = remaining < cnt ? remaining : cnt;
            crt_memmove_1001ca40()(dst, at<uint8_t*>(f, 0), n);
            remaining -= n;
            at<uint32_t>(f, 4) -= n;
            at<uint8_t*>(f, 0) += n;
            dst += n;
        } else if (remaining >= bufsiz) {
            const uint32_t n = bufsiz != 0 ? remaining - remaining % bufsiz : remaining;
            const int r = crt_read_1001c7d1()(at(f, 0x10), reinterpret_cast<char*>(dst), n);
            if (r == 0) {
                at(f, 0xc) |= 0x10;
                return (total - remaining) / size;
            }
            if (r == -1) {
                at(f, 0xc) |= 0x20;
                return (total - remaining) / size;
            }
            remaining -= static_cast<uint32_t>(r);
            dst += r;
        } else {
            const int c = crt_filbuf_10017f8d(f);
            if (c == -1) return (total - remaining) / size;
            *dst++ = static_cast<uint8_t>(c);
            --remaining;
            bufsiz = at<uint32_t>(f, 0x18);
        }
    } while (remaining != 0);
    return count;
}
D3D_HOOK(0x100180b6, crt_fread_100180b6, "55 8b ec 51 53 56 57 8b 7d 0c");

// getc: Zeichen aus dem Puffer, bei leerem Puffer über _filbuf.
// FUNCTION: D3D 0x1001819e
int __cdecl crt_getc_1001819e(void* f) {
    if (--at(f, 4) >= 0) {
        uint8_t* p = at<uint8_t*>(f, 0);
        const int c = *p;
        at<uint8_t*>(f, 0) = p + 1;
        return c;
    }
    return crt_filbuf_10017f8d(f);
}
D3D_HOOK(0x1001819e, crt_getc_1001819e, "8b 54 24 04 ff 4a 04");

int __cdecl crt_flush_1001888d(void* f);

// fseek: nur offene Streams (0x83) und Herkunft 0, 1, 2, sonst errno 0x16 und -1. EOF-Flag 0x10 löschen, Herkunft 1
// über ftell in 0 umrechnen, leeren; Lese-/Schreibstream (0x80) verliert die Richtung, sonst Puffergröße 0x200 bei
// eigenem Standardpuffer. 0 bei Erfolg, -1, wenn lseek scheitert.
// FUNCTION: D3D 0x100181b8
int __cdecl crt_fseek_100181b8(void* f, long off, int whence) {
    int flag = at(f, 0xc);
    if ((flag & 0x83) == 0 || (whence != 0 && whence != 1 && whence != 2)) {
        g_errno_100cab64() = 0x16;
        return -1;
    }
    at(f, 0xc) = flag & ~0x10;
    if (whence == 1) {
        off += crt_ftell_1001cd75()(f);
        whence = 0;
    }
    crt_flush_1001888d(f);
    flag = at(f, 0xc);
    if (flag & 0x80) {
        at(f, 0xc) = flag & ~3;
    } else if ((flag & 1) != 0 && (flag & 8) != 0 && (flag & 0x400) == 0) {
        at(f, 0x18) = 0x200;
    }
    return crt_lseek_1001a912()(at(f, 0x10), off, whence) == -1 ? -1 : 0;
}
D3D_HOOK(0x100181b8, crt_fseek_100181b8, "56 8b 74 24 08 57 8b 46 0c");

// fwrite: erst in den Puffer kopieren, große Reste (nach dem Leeren) in ganzen Puffergrößen direkt schreiben,
// Einzelbytes über _flsbuf. Schreibfehler oder kurzes Schreiben: Flag 0x20; dann Anzahl der vollständigen Elemente.
// FUNCTION: D3D 0x10018244
uint32_t __cdecl crt_fwrite_10018244(const void* buf, uint32_t size, uint32_t count, void* f) {
    const uint32_t total = size * count;
    uint32_t remaining = total;
    if (total == 0) return 0;
    const char* src = static_cast<const char*>(buf);
    uint32_t bufsiz = (at<uint16_t>(f, 0xc) & 0x10c) != 0 ? at<uint32_t>(f, 0x18) : 0x1000;
    do {
        const int buffered = at(f, 0xc) & 0x108;
        if (buffered != 0 && at(f, 4) != 0) {
            const uint32_t cnt = at<uint32_t>(f, 4);
            const uint32_t n = remaining < cnt ? remaining : cnt;
            crt_memmove_1001ca40()(at<char*>(f, 0), src, n);
            at<uint32_t>(f, 4) -= n;
            at<char*>(f, 0) += n;
            remaining -= n;
            src += n;
        } else if (remaining >= bufsiz) {
            if (buffered != 0 && crt_flush_1001888d(f) != 0) return (total - remaining) / size;
            const uint32_t n = bufsiz != 0 ? remaining - remaining % bufsiz : remaining;
            const int r = crt_write_1001ab7a()(at(f, 0x10), src, n);
            if (r == -1) {
                at(f, 0xc) |= 0x20;
                return (total - remaining) / size;
            }
            src += r;
            remaining -= static_cast<uint32_t>(r);
            if (static_cast<uint32_t>(r) < n) {
                at(f, 0xc) |= 0x20;
                return (total - remaining) / size;
            }
        } else {
            if (crt_flsbuf_100177dd(static_cast<signed char>(*src), f) == -1) return (total - remaining) / size;
            ++src;
            bufsiz = at<uint32_t>(f, 0x18);
            --remaining;
            if (static_cast<int>(bufsiz) <= 0) bufsiz = 1;
        }
    } while (remaining != 0);
    return count;
}
D3D_HOOK(0x10018244, crt_fwrite_10018244, "55 8b ec 51 53 56 57 8b 7d 0c");

// fclose: Stream mit Flag 0x40 (Zeichenkette) liefert -1; sonst leeren, Puffer freigeben, Deskriptor schließen, Name
// der temporären Datei (+0x1c) freigeben. Flags immer auf 0.
// FUNCTION: D3D 0x1001834e
int __cdecl crt_fclose_1001834e(void* f) {
    int r = -1;
    const int flag = at(f, 0xc);
    if (flag & 0x40) {
        at(f, 0xc) = 0;
        return -1;
    }
    if (flag & 0x83) {
        r = crt_flush_1001888d(f);
        crt_freebuf_1001cf80()(f);
        if (crt_close_1001cecd()(at(f, 0x10)) < 0) {
            r = -1;
        } else if (at<void*>(f, 0x1c) != nullptr) {
            fn_10018a43()(at<void*>(f, 0x1c));
            at<void*>(f, 0x1c) = nullptr;
        }
    }
    at(f, 0xc) = 0;
    return r;
}
D3D_HOOK(0x1001834e, crt_fclose_1001834e, "56 8b 74 24 08 57 83 cf ff");

// _fsopen: freien Stream holen, dann Modus auswerten und öffnen (0 bei Fehler).
// FUNCTION: D3D 0x100183a4
void* __cdecl crt_fsopen_100183a4(const char* name, const char* mode, int shflag) {
    void* stream = crt_getstream_1001d11b()();
    if (stream == nullptr) return nullptr;
    return crt_openfile_1001cfab()(name, mode, shflag, stream);
}
D3D_HOOK(0x100183a4, crt_fsopen_100183a4, "e8 72 4d 00 00 85 c0");

// fopen: _fsopen mit Freigabemodus 0x40.
// FUNCTION: D3D 0x100183c4
void* __cdecl crt_fopen_100183c4(const char* name, const char* mode) {
    return crt_fsopen_100183a4(name, mode, 0x40);
}
D3D_HOOK(0x100183c4, crt_fopen_100183c4, "6a 40 ff 74 24 0c ff 74 24 0c");

void* __cdecl crt_nh_malloc_100189a3(uint32_t size, int nhflag);

// operator new: __nh_malloc(size, 1).
// FUNCTION: D3D 0x100183d7
void* __cdecl crt_operator_new_100183d7(uint32_t size) {
    return crt_nh_malloc_100189a3(size, 1);
}
D3D_HOOK(0x100183d7, crt_operator_new_100183d7, "6a 01 ff 74 24 08");

// operator delete: free.
// FUNCTION: D3D 0x100183e5
void __cdecl crt_operator_delete_100183e5(void* p) {
    fn_10018a43()(p);
}
D3D_HOOK(0x100183e5, crt_operator_delete_100183e5, "ff 74 24 04 e8 55 06 00 00");

char* __cdecl crt_getdcwd_10018403(int drive, char* buf, int size);

// _getcwd: _getdcwd(0, buf, size).
// FUNCTION: D3D 0x100183f0
char* __cdecl crt_getcwd_100183f0(char* buf, int size) {
    return crt_getdcwd_10018403(0, buf, size);
}
D3D_HOOK(0x100183f0, crt_getcwd_100183f0, "ff 74 24 08 ff 74 24 08");

// Gültigkeit eines Laufwerks (1 = A:) per GetDriveTypeA; 0 oder 1 (unbekannt, kein Wurzelverzeichnis) heißt ungültig.
// Laufwerk 0 (aktuelles) gilt als gültig.
// FUNCTION: D3D 0x100184d4
int __cdecl crt_drive_valid_100184d4(int drive) {
    if (drive != 0) {
        char root[4] = {static_cast<char>(drive + 0x40), ':', '\\', 0};
        const UINT type = GetDriveTypeA(root);
        if (type == 0 || type == 1) return 0;
    }
    return 1;
}
D3D_HOOK(0x100184d4, crt_drive_valid_100184d4, "55 8b ec 8b 45 08 85 c0");

// _getdcwd: aktuelles Verzeichnis (Laufwerk 1 = A:, 0 = aktuelles); ohne Puffer per malloc mit max(Länge, size).
// FUNCTION: D3D 0x10018403
char* __cdecl crt_getdcwd_10018403(int drive, char* buf, int size) {
    char path[0x108];
    DWORD len;
    if (drive != 0) {
        if (crt_drive_valid_100184d4(drive) == 0) {
            g_doserrno_100cab68() = 0xf;
            g_errno_100cab64() = 0xd;
            return nullptr;
        }
        char spec[4] = {static_cast<char>(drive + 0x40), ':', '.', 0};
        char* filepart;
        len = GetFullPathNameA(spec, 0x104, path, &filepart);
    } else {
        len = GetCurrentDirectoryA(0x104, path);
    }
    if (len == 0) return nullptr;
    const uint32_t need = len + 1;
    if (need > 0x104) return nullptr;
    char* dst = buf;
    if (dst == nullptr) {
        const int sz = static_cast<int>(need) > size ? static_cast<int>(need) : size;
        dst = static_cast<char*>(crt_malloc_10018991(static_cast<uint32_t>(sz)));
        if (dst == nullptr) {
            g_errno_100cab64() = 0xc;
            return nullptr;
        }
    } else if (static_cast<int>(need) > size) {
        g_errno_100cab64() = 0x22;
        return nullptr;
    }
    return crt_strcpy_1001d1a0()(dst, path);
}
D3D_HOOK(0x10018403, crt_getdcwd_10018403, "55 8b ec 81 ec 08 01 00 00");

// Kern von asin: Argument in ST0 und als double auf dem Stapel des Aufrufers, EAX = obere Hälfte und ZF (NaN/Inf)
// aus 0x1001c538. |x| < 1: atan2(x, sqrt((1 + x) * (1 - x))), |x| = 1: Konstante 0x1002af1a mit Vorzeichen, sonst
// Fehlerpfad über 0x1001c467. Ausgänge 0x1001c54e und 0x1001c55b werden wie im Original angesprungen (über Zellen).
// FUNCTION: D3D 0x100186bd
__declspec(naked) void crt_asin_core_100186bd() {
    __asm {
        push edx
        fstcw word ptr [esp]
        jz L_10018731
        cmp word ptr [esp], 0x27f
        jz L_100186d1
        call dword ptr [va_1001c4c5]
    L_100186d1:
        cmp eax, 0x3ff00000
        jnc L_10018703
        fld1
        fadd st, st(1)
        fld1
        fsub st, st(2)
        fmulp st(1), st
        fsqrt
        fpatan
    L_100186e6:
        push eax
        mov eax, va_100cab08
        cmp dword ptr [eax], 0x0
        pop eax
        jnz X_1001c54e
        mov edx, 0xe
        mov ecx, va_10028930
        jmp X_1001c55b
    L_10018703:
        ja L_1001873f
        mov eax, dword ptr [esp + 0xc]
        mov ecx, eax
        and eax, 0xfffff
        or eax, dword ptr [esp + 0x8]
        jnz L_1001873f
        and ecx, 0x80000000
        fstp st(0)
        push eax
        mov eax, va_1002af1a
        fld tbyte ptr [eax]
        pop eax
        jz L_100186e6
        fchs
        jmp L_100186e6
    L_1001872a:
        call dword ptr [va_1001c4dc]
        jmp L_1001874c
    L_10018731:
        test eax, 0xfffff
        jnz L_1001872a
        cmp dword ptr [esp + 0x8], 0x0
        jnz L_1001872a
    L_1001873f:
        fstp st(0)
        push eax
        mov eax, va_1002af10
        fld tbyte ptr [eax]
        pop eax
        mov eax, 0x1
    L_1001874c:
        push eax
        mov eax, va_100cab08
        cmp dword ptr [eax], 0x0
        pop eax
        jnz X_1001c54e
        mov edx, 0xe
        mov ecx, va_10028930
        call dword ptr [va_1001c467]
        pop edx
        ret
    X_1001c54e:
        push dword ptr [va_1001c54e]
        ret
    X_1001c55b:
        push dword ptr [va_1001c55b]
        ret
    }
}
D3D_HOOK(0x100186bd, crt_asin_core_100186bd, "52 9b d9 3c 24 74 6d");

// asin: Argument und Ergebnis in ST0; Kern 0x100186bd erwartet EAX und ZF von 0x1001c538, darum 1:1.
// FUNCTION: D3D 0x100186a0
__declspec(naked) void crt_asin_100186a0() {
    __asm {
        sub esp, 0x8
        fst qword ptr [esp]
        call dword ptr [va_1001c538]
        call crt_asin_core_100186bd
        add esp, 0x8
        ret
    }
}
D3D_HOOK(0x100186a0, crt_asin_100186a0, "83 ec 08 dd 14 24");

// Kern von acos: wie asin mit FXCH vor FPATAN (atan2(sqrt((1 + x) * (1 - x)), x)), |x| = 1: 0 oder pi.
// FUNCTION: D3D 0x1001878d
__declspec(naked) void crt_acos_core_1001878d() {
    __asm {
        push edx
        fstcw word ptr [esp]
        jz L_10018801
        cmp word ptr [esp], 0x27f
        jz L_100187a1
        call dword ptr [va_1001c4c5]
    L_100187a1:
        cmp eax, 0x3ff00000
        jnc L_100187d5
        fld1
        fadd st, st(1)
        fld1
        fsub st, st(2)
        fmulp st(1), st
        fsqrt
        fxch st(1)
        fpatan
    L_100187b8:
        push eax
        mov eax, va_100cab08
        cmp dword ptr [eax], 0x0
        pop eax
        jnz X_1001c54e
        mov edx, 0xd
        mov ecx, va_10028940
        jmp X_1001c55b
    L_100187d5:
        ja L_1001880f
        mov eax, dword ptr [esp + 0xc]
        mov ecx, eax
        and eax, 0xfffff
        or eax, dword ptr [esp + 0x8]
        jnz L_1001880f
        and ecx, 0x80000000
        fstp st(0)
        jz L_100187f6
        fldpi
        jmp L_100187b8
    L_100187f6:
        fldz
        jmp L_100187b8
    L_100187fa:
        call dword ptr [va_1001c4dc]
        jmp L_1001881c
    L_10018801:
        test eax, 0xfffff
        jnz L_100187fa
        cmp dword ptr [esp + 0x8], 0x0
        jnz L_100187fa
    L_1001880f:
        fstp st(0)
        push eax
        mov eax, va_1002af10
        fld tbyte ptr [eax]
        pop eax
        mov eax, 0x1
    L_1001881c:
        push eax
        mov eax, va_100cab08
        cmp dword ptr [eax], 0x0
        pop eax
        jnz X_1001c54e
        mov edx, 0xd
        mov ecx, va_10028940
        call dword ptr [va_1001c467]
        pop edx
        ret
    X_1001c54e:
        push dword ptr [va_1001c54e]
        ret
    X_1001c55b:
        push dword ptr [va_1001c55b]
        ret
    }
}
D3D_HOOK(0x1001878d, crt_acos_core_1001878d, "52 9b d9 3c 24 74 6d");

// acos: wie asin mit Kern 0x1001878d.
// FUNCTION: D3D 0x10018770
__declspec(naked) void crt_acos_10018770() {
    __asm {
        sub esp, 0x8
        fst qword ptr [esp]
        call dword ptr [va_1001c538]
        call crt_acos_core_1001878d
        add esp, 0x8
        ret
    }
}
D3D_HOOK(0x10018770, crt_acos_10018770, "83 ec 08 dd 14 24");

int __cdecl crt_flsall_100188f2(int mode);

// Schreibpuffer eines Streams leeren (nur Schreibmodus mit Puffer); -1 bei Schreibfehler (Flag 0x20).
// FUNCTION: D3D 0x1001888d
int __cdecl crt_flush_1001888d(void* f) {
    int r = 0;
    const int flags = at(f, 0xc);
    if ((flags & 3) == 2 && (flags & 0x108) != 0) {
        char* base = at<char*>(f, 8);
        const int n = static_cast<int>(at<char*>(f, 0) - base);
        if (n > 0) {
            if (crt_write_1001ab7a()(at(f, 0x10), base, static_cast<uint32_t>(n)) == n) {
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
D3D_HOOK(0x1001888d, crt_flush_1001888d, "53 56 8b 74 24 0c 33 db");

// fflush: Stream 0 leert alle (0x100188f2); sonst leeren, bei Fehler -1; mit Commit-Flag (0x4000) zusätzlich
// _commit, dessen Fehler -1 ergibt.
// FUNCTION: D3D 0x10018852
int __cdecl crt_fflush_10018852(void* f) {
    if (f == nullptr) return crt_flsall_100188f2(0);
    if (crt_flush_1001888d(f) != 0) return -1;
    if (at<uint8_t>(f, 0xd) & 0x40) return crt_commit_1001d9c6()(at(f, 0x10)) != 0 ? -1 : 0;
    return 0;
}
D3D_HOOK(0x10018852, crt_fflush_10018852, "56 8b 74 24 08 85 f6");

// Alle offenen Streams leeren: Modus 1 zählt erfolgreiche, Modus 0 nur Schreib-Streams und meldet -1 bei Fehler.
// FUNCTION: D3D 0x100188f2
int __cdecl crt_flsall_100188f2(int mode) {
    int count = 0;
    int err = 0;
    for (int i = 0; i < g_nstream_100d3660(); ++i) {
        void* s = g_piob_100d2648()[i];
        if (s == nullptr) continue;
        const int flags = at(s, 0xc);
        if ((flags & 0x83) == 0) continue;
        if (mode == 1) {
            if (crt_fflush_10018852(s) != -1) ++count;
        } else if (mode == 0 && (flags & 2)) {
            if (crt_fflush_10018852(s) == -1) err = -1;
        }
    }
    return mode == 1 ? count : err;
}
D3D_HOOK(0x100188f2, crt_flsall_100188f2, "53 56 57 33 f6 33 db");

// fprintf: für die Dauer der Ausgabe einen temporären Puffer setzen (0x1001da1d / 0x1001daaa).
// FUNCTION: D3D 0x1001895f
int __cdecl crt_fprintf_1001895f(void* f, const char* fmt, ...) {
    const int temp = crt_set_temp_buffer_1001da1d()(f);
    va_list ap;
    va_start(ap, fmt);
    const int r = crt_output_10018f9e()(f, fmt, ap);
    va_end(ap);
    crt_release_temp_buffer_1001daaa()(temp, f);
    return r;
}
D3D_HOOK(0x1001895f, crt_fprintf_1001895f, "55 8b ec 56 57 ff 75 08");

// malloc: __nh_malloc mit dem new-Modus 0x100cab54.
// FUNCTION: D3D 0x10018991
void* __cdecl crt_malloc_10018991(uint32_t size) {
    return crt_nh_malloc_100189a3(size, g_new_mode_100cab54());
}
D3D_HOOK(0x10018991, crt_malloc_10018991, "ff 35 54 ab 0c 10 ff 74 24 08");

// malloc-Kern 0x100189cf rufen; bei Fehlschlag und nhflag != 0 den new-Handler, solange er ungleich 0 liefert.
// Über 0xffffffe0: 0.
// FUNCTION: D3D 0x100189a3
void* __cdecl crt_nh_malloc_100189a3(uint32_t size, int nhflag) {
    if (size > 0xffffffe0u) return nullptr;
    for (;;) {
        void* p = crt_heap_alloc_100189cf()(size);
        if (p != nullptr) return p;
        if (nhflag == 0) return nullptr;
        if (crt_call_new_handler_10019808()(size) == 0) return nullptr;
    }
}
D3D_HOOK(0x100189a3, crt_nh_malloc_100189a3, "83 7c 24 04 e0 77 22");

// strpbrk: erstes Zeichen von s, das in set vorkommt (Bitmenge über 256 Zeichen).
// FUNCTION: D3D 0x10018ab0
char* __cdecl crt_strpbrk_10018ab0(const char* s, const char* set) {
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
D3D_HOOK(0x10018ab0, crt_strpbrk_10018ab0, "55 8b ec 56 33 c0 50 50");

// Dezimalpunkt einfügen: hinter die führenden Ziffern (oder vor ein 'e' am Anfang, Vergleich über 0x1001dc4d), Rest
// um ein Zeichen verschieben; Zeichen aus 0x1002b150.
// FUNCTION: D3D 0x10018b63
void __cdecl crt_insert_decpt_10018b63(char* s) {
    if (crt_tolower_1001dc4d()(*s) != 'e') {
        do {
            ++s;
        } while (crt_isdigit_10018066(*s) != 0);
    }
    char prev = *s;
    *s = g_decimal_point_1002b150();
    char stored;
    do {
        ++s;
        const char next = *s;
        *s = prev;
        stored = *s;
        prev = next;
    } while (stored != 0);
}
D3D_HOOK(0x10018b63, crt_insert_decpt_10018b63, "56 8b 74 24 08 0f be 06");
