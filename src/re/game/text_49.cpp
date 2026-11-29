// Nachbauten aus dem Adressbereich 0x490000 bis 0x49ffff (Eingabe-Weiterleitungen, Listen-Umhängen, kleine Felder).
// Beleg: work/w4_1.txt (Disassembly), ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7ed4_get = re::orig<int __cdecl()>(0x4eff40);
auto* const global_5b7ed8_get = re::orig<int __cdecl()>(0x4eff50);
auto* const global_5b7ee0_get = re::orig<int __cdecl()>(0x4eff70);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const unit_type_entry = re::orig<int __cdecl(int)>(0x49b770);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
template <class T = int>
T& at(int p, int offset) {
    return at<T>(reinterpret_cast<void*>(p), offset);
}

auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_prev = re::orig<void* __cdecl(void*, void*)>(0x53bfb0);
auto* const list_last = re::orig<void* __cdecl(void*)>(0x53c160);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const stack64_pop_53c8d0 = re::orig<int __cdecl(void*)>(0x53c8d0);
auto* const strcmpi_54e130 = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const global_5b7edc_get = re::orig<int __cdecl()>(0x4eff60);
auto* const send_122_49ab00 = re::orig<int __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<int __cdecl(int)>(0x49ad60);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);

// Flag-Bit in +0x7c: x == 1 löscht, x == 0 setzt, sonst nichts. Rückgabe wie EAX im Original.
int flag7c_update(void* p, int x, uint32_t mask) {
    if (x != 0 && x != 1) return x;
    uint32_t f = at<uint32_t>(p, 0x7c);
    if (x == 1) {
        if (f & mask) {
            f &= ~mask;
            at<uint32_t>(p, 0x7c) = f;
        }
    } else if (!(f & mask)) {
        f |= mask;
        at<uint32_t>(p, 0x7c) = f;
    }
    return static_cast<int>(f);
}

// Knoten der Liste l suchen, dessen Feld +off gleich x ist.
void* list_find_int(void* l, int off, int x) {
    void* n = list_first(l);
    while (n && at<int>(n, off) != x) n = list_next(l, n);
    return n;
}
}  // namespace

// Bildzeit mal Rate auf den Zähler (+0x10) addieren, 1 wenn er das Limit (+0xc) überschreitet (NaN: 0).
// FUNCTION: STTA 0x490d90
__declspec(naked) int __cdecl timer_accum_over_490d90(void* t) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0xc]
        mov eax, 0x533f10
        call eax
        fmul dword ptr [esi + 0x14]
        fadd dword ptr [esi + 0x10]
        fst dword ptr [esi + 0x10]
        fcomp dword ptr [esi + 0xc]
        pop esi
        fnstsw ax
        test ah, 0x41
        jnz lo
        mov eax, 1
        ret
    lo:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x490d90, timer_accum_over_490d90, "56 8b 74 24 0c");

// FUNCTION: STTA 0x4918e0
int __cdecl dispatch_a13_4918e0(int a, int b) {
    const int h = global_5b7ed4_get();
    if (h) return input_dispatch(h, 0xa13, a, b);
    return b;
}
RE_HOOK(0x4918e0, dispatch_a13_4918e0, "e8 5b e6 05 00 85 c0 74 19");

// FUNCTION: STTA 0x491910
int __cdecl dispatch_a14_491910(int a) {
    const int h = global_5b7ed4_get();
    return h ? input_dispatch(h, 0xa14, a, 0) : 0;
}
RE_HOOK(0x491910, dispatch_a14_491910, "e8 2b e6 05 00 85 c0 74 15");

// Zweites Argument wird als Zeiger auf den Stapelplatz übergeben.
// FUNCTION: STTA 0x491930
int __cdecl dispatch_a15_491930(int a, int b) {
    const int h = global_5b7ed4_get();
    return h ? input_dispatch(h, 0xa15, a, reinterpret_cast<int>(&b)) : 0;
}
RE_HOOK(0x491930, dispatch_a15_491930, "e8 0b e6 05 00 85 c0 74 18");

// FUNCTION: STTA 0x491960
int __cdecl dispatch_a19_491960(int a, int b) {
    const int h = global_5b7ed4_get();
    return h ? input_dispatch(h, 0xa19, a, b) : 0;
}
RE_HOOK(0x491960, dispatch_a19_491960, "e8 db e5 05 00 85 c0 74 18");

// FUNCTION: STTA 0x4919f0
int __cdecl dispatch_a1a_4919f0(int a, int b) {
    const int h = global_5b7ed4_get();
    return h ? input_dispatch(h, 0xa1a, a, b) : 0;
}
RE_HOOK(0x4919f0, dispatch_a1a_4919f0, "e8 4b e5 05 00 85 c0 74 18");

// FUNCTION: STTA 0x493a60
int __cdecl dispatch_f15_493a60() {
    const int h = global_5b7ee0_get();
    return h ? input_dispatch(h, 0xf15, 0, 0) : 0;
}
RE_HOOK(0x493a60, dispatch_f15_493a60, "e8 0b c5 05 00 85 c0 74 13");

// Drei Ints aus *p nach 0x5b3be4..0x5b3bec kopieren.
// FUNCTION: STTA 0x493a80
int __cdecl vec3_store_5b3be4_493a80(void* p) {
    re::global<int>(0x5b3be4) = at(p, 0);
    re::global<int>(0x5b3be8) = at(p, 4);
    return re::global<int>(0x5b3bec) = at(p, 8);
}
RE_HOOK(0x493a80, vec3_store_5b3be4_493a80, "8b 44 24 04 8b 08 89 0d e4 3b 5b 00");

// Eintrag der 264-Byte-Tabelle ab 0x5b3194 zurücksetzen (Rückgabe: Byteoffset).
// FUNCTION: STTA 0x493b10
int __cdecl slot_reset_5b3194_493b10(int i) {
    const int off = i * 0x108;
    re::global<int>(0x5b3298 + off) = 0;
    re::global<int>(0x5b3194 + off) = -1;
    re::global<uint8_t>(0x5b3198 + off) = 0;
    return off;
}
RE_HOOK(0x493b10, slot_reset_5b3194_493b10, "8b 4c 24 04 8b c1 c1 e0 05 03 c1");

// FUNCTION: STTA 0x493b40
int __cdecl slot_used_5b3194_493b40(uint32_t i) {
    if (i < 10) return re::global<int>(0x5b3194 + i * 0x108) != -1;
    return 0;
}
RE_HOOK(0x493b40, slot_used_5b3194_493b40, "8b 44 24 04 83 f8 0a 73 15");

// FUNCTION: STTA 0x496e50
int __cdecl list_free_all_5b7ed8_496e50() {
    const int h = global_5b7ed8_get();
    if (!h) return 0;
    const int e = at(at(h, 0x2c), 8);
    if (!e) return 0;
    return list_free_all(reinterpret_cast<void*>(e + 0x6c));
}
RE_HOOK(0x496e50, list_free_all_5b7ed8_496e50, "e8 fb 90 05 00 85 c0 74 14");

// FUNCTION: STTA 0x496eb0
int __cdecl dispatch_d14_1_496eb0() {
    const int h = global_5b7ed8_get();
    return h ? input_dispatch(h, 0xd14, 1, 0) : 0;
}
RE_HOOK(0x496eb0, dispatch_d14_1_496eb0, "e8 9b 90 05 00 85 c0 74 12");

// FUNCTION: STTA 0x496ed0
int __cdecl dispatch_d14_0_496ed0() {
    const int h = global_5b7ed8_get();
    return h ? input_dispatch(h, 0xd14, 0, 0) : 0;
}
RE_HOOK(0x496ed0, dispatch_d14_0_496ed0, "e8 7b 90 05 00 85 c0 74 12");

// FUNCTION: STTA 0x496f10
int __cdecl dispatch_d15_496f10(int a) {
    const int h = global_5b7ed8_get();
    return h ? input_dispatch(h, 0xd15, a, 0) : 0;
}
RE_HOOK(0x496f10, dispatch_d15_496f10, "e8 3b 90 05 00 85 c0 74 15");

// FUNCTION: STTA 0x4972e0
int __cdecl field9c_of_c4_if_flag80000_4972e0(void* p) {
    int r = 0;
    if (at<uint32_t>(p, 0x18) & 0x80000) {
        const int c = at(p, 0xc4);
        if (c) r = at(c, 0x9c);
    }
    return r;
}
RE_HOOK(0x4972e0, field9c_of_c4_if_flag80000_4972e0, "8b 4c 24 04 33 c0 f7 41 18");

// Knoten b aus seiner Liste lösen und hinten in die Liste bei a+0x14 hängen.
// FUNCTION: STTA 0x497300
int __cdecl list_move_back_14_497300(void* a, void* b) {
    if (b && a) {
        list_remove(b);
        return list_push_back(static_cast<uint8_t*>(a) + 0x14, b);
    }
    return 0;
}
RE_HOOK(0x497300, list_move_back_14_497300, "56 8b 74 24 0c 85 f6 57");

// Ersten Knoten der Liste bei p+0x14 abkoppeln und zurückgeben.
// FUNCTION: STTA 0x497330
void* __cdecl list_take_first_14_497330(void* p) {
    void* n = list_first(static_cast<uint8_t*>(p) + 0x14);
    if (n) list_remove(n);
    return n;
}
RE_HOOK(0x497330, list_take_first_14_497330, "8b 44 24 04 56 83 c0 14");

// FUNCTION: STTA 0x497360
int __cdecl list_move_back_1c_497360(void* a, void* b) {
    list_remove(b);
    return list_push_back(static_cast<uint8_t*>(a) + 0x1c, b);
}
RE_HOOK(0x497360, list_move_back_1c_497360, "56 8b 74 24 0c 56");

// FUNCTION: STTA 0x49ab20
int __cdecl field260_of_dispatch_122_49ab20() {
    const int r = input_dispatch(global_5b7ec4_get(), 0x122, 0, 0);
    return r ? at(r, 0x260) : 0;
}
RE_HOOK(0x49ab20, field260_of_dispatch_122_49ab20, "6a 00 6a 00 68 22 01 00 00");

// FUNCTION: STTA 0x49ab50
int __cdecl field264_of_dispatch_122_49ab50() {
    const int r = input_dispatch(global_5b7ec4_get(), 0x122, 0, 0);
    return r ? at(r, 0x264) : 0;
}
RE_HOOK(0x49ab50, field264_of_dispatch_122_49ab50, "6a 00 6a 00 68 22 01 00 00");

// FUNCTION: STTA 0x49ade0
int __cdecl dispatch_113_49ade0(int a, int b) { return input_dispatch(global_5b7ec4_get(), 0x113, a, b); }
RE_HOOK(0x49ade0, dispatch_113_49ade0, "8b 44 24 08 8b 4c 24 04 50 51");

// Gemeinsame Flags (+0xc) zweier Einheitentypen.
// FUNCTION: STTA 0x49b780
int __cdecl unit_type_flags_and_49b780(int a, int b) {
    const int ea = unit_type_entry(a);
    const int eb = unit_type_entry(b);
    return at(eb, 0xc) & at(ea, 0xc);
}
RE_HOOK(0x49b780, unit_type_flags_and_49b780, "8b 44 24 04 56 50");

// Quadrat des Abstands zweier 2D-Punkte (float x, y); Rückgabe in ST0.
// FUNCTION: STTA 0x49cfa0
__declspec(naked) float __cdecl dist2_sq_49cfa0(const float* a, const float* b) {
    __asm {
        mov eax, dword ptr [esp + 8]
        mov ecx, dword ptr [esp + 4]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fld dword ptr [eax + 4]
        fsub dword ptr [ecx + 4]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fstp st(2)
        fstp st(0)
        ret
    }
}
RE_HOOK(0x49cfa0, dist2_sq_49cfa0, "8b 44 24 08 8b 4c 24 04 d9 00 d8 21");

// 1 wenn das Objekt bei +0x9c Flag 0x80000000 (+0xc) trägt, sonst 3.
// FUNCTION: STTA 0x49d6c0
int __cdecl obj9c_flag_one_or_three_49d6c0(void* p) {
    const int o = at(p, 0x9c);
    if (o && (at<uint32_t>(o, 0xc) & 0x80000000u)) return 1;
    return 3;
}
RE_HOOK(0x49d6c0, obj9c_flag_one_or_three_49d6c0, "8b 44 24 04 8b 80 9c 00 00 00");

// FUNCTION: STTA 0x49d6f0
int __cdecl obj9c_has_flag_80000000_49d6f0(void* p) {
    const int o = at(p, 0x9c);
    return o && (at<uint32_t>(o, 0xc) & 0x80000000u) ? 1 : 0;
}
RE_HOOK(0x49d6f0, obj9c_has_flag_80000000_49d6f0, "8b 44 24 04 8b 80 9c 00 00 00");

// Liste, zwei Stapel und Puffer-Global zurücksetzen. Rückgabe 0.
// FUNCTION: STTA 0x491f60
int __cdecl reset_lists_5b3178_491f60() {
    list_init(reinterpret_cast<void*>(0x5b3178));
    stack64_pop_53c8d0(reinterpret_cast<void*>(0x5d0760));
    stack64_pop_53c8d0(reinterpret_cast<void*>(0x5cee40));
    heap_free(re::global<void*>(0x5b3184));
    re::global<int>(0x5b3180) = 0;
    re::global<int>(0x5b3184) = 0;
    return 0;
}
RE_HOOK(0x491f60, reset_lists_5b3178_491f60, "68 78 31 5b 00 e8 c6 9f 0a 00");

// 1 bei "true" (ohne Beachtung der Groß-/Kleinschreibung), -1 bei etwas anderem als "false", sonst 0.
// FUNCTION: STTA 0x493020
int __cdecl parse_bool_493020(const char* s) {
    if (strcmpi_54e130(&re::global<const char>(0x5643d8), s) == 0) return 1;
    return strcmpi_54e130(&re::global<const char>(0x5643d0), s) != 0 ? -1 : 0;
}
RE_HOOK(0x493020, parse_bool_493020, "56 8b 74 24 08 56 68 d8 43 56 00");

// FUNCTION: STTA 0x493a30
int __cdecl dispatch_f13_493a30(int a) {
    const int h = global_5b7ee0_get();
    if (h && input_dispatch(h, 0xf13, a, 0)) return 1;
    return 0;
}
RE_HOOK(0x493a30, dispatch_f13_493a30, "e8 3b c5 05 00 85 c0 74 1f");

// Knoten der Liste 0x5b3c04 suchen, dessen Feld +8 gleich x ist.
// FUNCTION: STTA 0x493c70
void* __cdecl list_find_5b3c04_493c70(int x) { return list_find_int(reinterpret_cast<void*>(0x5b3c04), 8, x); }
RE_HOOK(0x493c70, list_find_5b3c04_493c70, "56 68 04 3c 5b 00 e8 c5 84 0a 00");

// Knoten der Liste (global_5b7edc -> +0x2c -> +8, +4) mit Feld +0x10 == x suchen und Bit 0 in +0x28 setzen.
// FUNCTION: STTA 0x494a90
void* __cdecl list_set_flag1_5b7edc_494a90(int x) {
    const int h = global_5b7edc_get();
    void* n = list_find_int(reinterpret_cast<void*>(at(at(h, 0x2c), 8) + 4), 0x10, x);
    if (n) at<uint32_t>(n, 0x28) |= 1;
    return n;
}
RE_HOOK(0x494a90, list_set_flag1_5b7edc_494a90, "56 57 e8 c9 b4 05 00 8b 40 2c");

// Wie 0x494a90, löscht Bit 0.
// FUNCTION: STTA 0x494ad0
void* __cdecl list_clear_flag1_5b7edc_494ad0(int x) {
    const int h = global_5b7edc_get();
    void* n = list_find_int(reinterpret_cast<void*>(at(at(h, 0x2c), 8) + 4), 0x10, x);
    if (n) at<uint32_t>(n, 0x28) &= 0xfffffffeu;
    return n;
}
RE_HOOK(0x494ad0, list_clear_flag1_5b7edc_494ad0, "56 57 e8 89 b4 05 00 8b 40 2c");

// Knoten der Liste (global_5b7ed8 -> +0x2c -> +8, +0x6c) mit Feld +8 == x suchen.
// FUNCTION: STTA 0x496e00
void* __cdecl list_find_5b7ed8_496e00(int x) {
    const int h = global_5b7ed8_get();
    return list_find_int(reinterpret_cast<void*>(at(at(h, 0x2c), 8) + 0x6c), 8, x);
}
RE_HOOK(0x496e00, list_find_5b7ed8_496e00, "56 57 e8 49 91 05 00 8b 40 2c");

// FUNCTION: STTA 0x497b60
int __cdecl dispatch_133_497b60(int a, int b, int c) {
    int v[2] = {b, c};
    return input_dispatch(global_5b7ec4_get(), 0x133, a, reinterpret_cast<int>(v));
}
RE_HOOK(0x497b60, dispatch_133_497b60, "83 ec 08 8b 44 24 10 8b 4c 24 14");

// FUNCTION: STTA 0x49abe0
int __cdecl dispatch_125_49abe0(int a, int b, int c, int d) {
    int v[3] = {b, c, d};
    return input_dispatch(global_5b7ec4_get(), 0x125, reinterpret_cast<int>(v), a);
}
RE_HOOK(0x49abe0, dispatch_125_49abe0, "83 ec 0c 8b 44 24 14 8b 4c 24 18");

// Ergebnis von send_11a(a): Nachricht (b, c, d) an dessen Feld +0xcc; 0, wenn es kein Objekt gibt.
// FUNCTION: STTA 0x49ace0
int __cdecl send_11a_forward_49ace0(int a, int b, int c, int d) {
    const int r = send_11a_49ad60(a);
    if (r) return input_dispatch(at(r, 0xcc), b, c, d);
    return r;
}
RE_HOOK(0x49ace0, send_11a_forward_49ace0, "8b 44 24 04 50 e8 76 00 00 00");

// FUNCTION: STTA 0x49ad80
int __cdecl send_11a_dispatch_21c_49ad80(int a) {
    const int r = send_11a_49ad60(a);
    if (r && !input_dispatch(at(r, 0xcc), 0x21c, 0, 0)) return 0;
    return 1;
}
RE_HOOK(0x49ad80, send_11a_dispatch_21c_49ad80, "8b 44 24 04 50 e8 d6 ff ff ff");

// Ist die Liste bei p+8 leer, 0x12a senden. Rückgabe: letzter Knoten bzw. Ergebnis des Sendens.
// FUNCTION: STTA 0x49ae40
int __cdecl list_last_or_dispatch_12a_49ae40(void* p) {
    void* n = list_last(static_cast<uint8_t*>(p) + 8);
    if (n) return reinterpret_cast<int>(n);
    return input_dispatch(global_5b7ec4_get(), 0x12a, 0, 0);
}
RE_HOOK(0x49ae40, list_last_or_dispatch_12a_49ae40, "8b 44 24 04 83 c0 08 50");

// Knoten der Liste bei p+8 von hinten suchen, dessen Feld +8 gleich x ist.
// FUNCTION: STTA 0x49af90
void* __cdecl list_find_last_8_49af90(void* p, int x) {
    void* l = static_cast<uint8_t*>(p) + 8;
    void* n = list_last(l);
    while (n && at<int>(n, 8) != x) n = list_prev(l, n);
    return n;
}
RE_HOOK(0x49af90, list_find_last_8_49af90, "8b 44 24 04 56 57 8d 70 08");

// Setzt Bit 3 in +0x34 von p, wenn p nicht das Ergebnis von dispatch_12a ist.
// FUNCTION: STTA 0x49b110
int __cdecl set_flag8_unless_12a_49b110(void* p) {
    const int r = input_dispatch(global_5b7ec4_get(), 0x12a, 0, 0);
    if (reinterpret_cast<int>(p) != r) {
        at<uint32_t>(p, 0x34) |= 8;
        return 1;
    }
    return 0;
}
RE_HOOK(0x49b110, set_flag8_unless_12a_49b110, "56 33 f6 56 56 68 2a 01 00 00");

// String s samt Nullbyte nach p+0x100 kopieren; Rückgabe: Länge inklusive Nullbyte.
// FUNCTION: STTA 0x49b310
int __cdecl strcpy_at_100_49b310(void* p, const char* s) {
    int n = 0;
    while (s[n]) ++n;
    ++n;
    uint8_t* d = static_cast<uint8_t*>(p) + 0x100;
    for (int i = 0; i < n; ++i) d[i] = static_cast<uint8_t>(s[i]);
    return n;
}
RE_HOOK(0x49b310, strcpy_at_100_49b310, "8b 44 24 04 56 57 8b 7c 24 10");

// Erstes Element des ersten Listenknotens der i-ten Liste (156 Byte je Eintrag ab +0x84 im Ergebnis von send_122), sonst -1.
// FUNCTION: STTA 0x49b550
int __cdecl first_of_list_i_49b550(int i) {
    const int r = send_122_49ab00();
    void* n = list_first(reinterpret_cast<void*>(at(r, 0xa0) + 0x84 + i * 0x9c));
    if (n) {
        const int x = at(n, 8);
        if (x) return at(x, 0);
    }
    return -1;
}
RE_HOOK(0x49b550, first_of_list_i_49b550, "e8 ab f5 ff ff 8b 4c 24 04");

// Index (0 bis 0xd5) des Einheitentyps, dessen Name s entspricht, sonst -1.
// FUNCTION: STTA 0x49b890
int __cdecl unit_type_index_by_name_49b890(const char* s) {
    for (int i = 0; i < 0xd6; ++i) {
        const int e = unit_type_entry(i);
        if (strcmpi_54e130(reinterpret_cast<const char*>(at(e, 0)), s) == 0) return i;
    }
    return -1;
}
RE_HOOK(0x49b890, unit_type_index_by_name_49b890, "56 57 8b 7c 24 0c 33 f6");

// FUNCTION: STTA 0x49b8f0
int __cdecl dispatch_13c_field10_49b8f0(int a, int* out) {
    const int r = input_dispatch(global_5b7ec4_get(), 0x13c, a, 0);
    if (!r) return 0;
    *out = at(r, 0x10);
    return 1;
}
RE_HOOK(0x49b8f0, dispatch_13c_field10_49b8f0, "8b 44 24 04 6a 00 50 68 3c 01 00 00");

// Wert 0x56bad0 (bzw. die mittlere Bildzeit) in 0x5cee14 und 0x5cee0c ablegen.
// FUNCTION: STTA 0x49ea60
int __cdecl store_frame_time_49ea60() {
    if (re::global<int>(0x5b7488)) {
        const int v = re::global<int>(0x56bad0);
        re::global<int>(0x5cee14) = v;
        re::global<int>(0x5cee0c) = v;
        return v;
    }
    const float f = frame_seconds_avg();
    re::global<float>(0x5cee14) = f;
    re::global<float>(0x5cee0c) = f;
    return 0;
}
RE_HOOK(0x49ea60, store_frame_time_49ea60, "a1 88 74 5b 00 85 c0 74 13");

// FUNCTION: STTA 0x49eb90
int __cdecl flag7c_bit8_update_49eb90(void* p, int x) { return flag7c_update(p, x, 8); }
RE_HOOK(0x49eb90, flag7c_bit8_update_49eb90, "8b 44 24 08 83 f8 01 75 11");

// FUNCTION: STTA 0x49ebc0
int __cdecl flag7c_bit10_update_49ebc0(void* p, int x) { return flag7c_update(p, x, 0x10); }
RE_HOOK(0x49ebc0, flag7c_bit10_update_49ebc0, "8b 44 24 08 83 f8 01 75 11");

// Bit 5 in +0x7c kippen, wenn "Bit 5 gelöscht" von (x == 0) abweicht. Rückgabe: neuer Wert.
// FUNCTION: STTA 0x49ebf0
int __cdecl flag7c_bit20_toggle_49ebf0(void* p, int x) {
    uint32_t f = at<uint32_t>(p, 0x7c);
    if (((~f >> 5) & 1) != static_cast<uint32_t>(x == 0)) {
        f ^= 0x20;
        at<uint32_t>(p, 0x7c) = f;
    }
    return static_cast<int>(f);
}
RE_HOOK(0x49ebf0, flag7c_bit20_toggle_49ebf0, "8b 4c 24 04 53 56 8b 74 24 10");

namespace {
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
}  // namespace

// Nachricht 0xa16, 0xa17, 0xa18 an global_5b7ed4 mit je demselben Wertepaar {11.0f, 0.7f}. Rückgabe: letztes Ergebnis.
// FUNCTION: STTA 0x491990
int __cdecl send_a16_a18_491990(int a) {
    int p = global_5b7ed4_get();
    if (!p) return 0;
    int v[2] = {0x41300000, 0x3f333333};
    int vp = reinterpret_cast<int>(v);
    input_dispatch(p, 0xa16, a, vp);
    input_dispatch(p, 0xa17, a, vp);
    return input_dispatch(p, 0xa18, a, vp);
}
RE_HOOK(0x491990, send_a16_a18_491990, "83 ec 08 56 e8 a7 e5 05 00");

// Eine Zeile aus src nach dst (höchstens n Zeichen, dann 0-terminiert) kopieren, Ende bei '\n' oder '\0'. Rückgabe: Zeiger hinter dem
// gelesenen Zeichen (hinter '\n', bei '\0' darauf); 0, wenn src sofort mit '\0' endet.
// FUNCTION: STTA 0x492df0
char* __cdecl read_line_492df0(char* src, char* dst, int n) {
    int i = 0;
    if (n > 0) {
        for (;;) {
            int c = static_cast<signed char>(*src);
            src++;
            if (c == 10) break;
            if (c == 0) {
                if (i == 0) return nullptr;
                src--;
                break;
            }
            dst[i] = static_cast<char>(c);
            i++;
            if (i >= n) {
                dst[i] = 0;
                return src;
            }
        }
    }
    dst[i] = 0;
    return src;
}
RE_HOOK(0x492df0, read_line_492df0, "8b 44 24 04 56 8b 74 24 10 33 c9");

// Knoten der Liste (global_5b7edc +0x2c, +8, +4) mit Feld +0x10 == key: Bit 2 in +0x28 setzen, +0x24 = val. Rückgabe: Knoten oder 0.
// FUNCTION: STTA 0x494be0
void* __cdecl list_set_flag4_494be0(int key, int val) {
    int g = global_5b7edc_get();
    void* l = at<uint8_t*>(at<void*>(g, 0x2c), 8) + 4;
    void* n = list_first(l);
    while (n) {
        if (at<int>(n, 0x10) == key) {
            at<uint32_t>(n, 0x28) |= 4;
            at<int>(n, 0x24) = val;
            return n;
        }
        n = list_next(l, n);
    }
    return nullptr;
}
RE_HOOK(0x494be0, list_set_flag4_494be0, "56 57 e8 79 b3 05 00 8b 40 2c");

// Nachricht 0x11b an global_5b7ec4 (liefert ein Objekt); damit Nachricht 0x125 mit {a, b, c} und Objekt+8.
// FUNCTION: STTA 0x49ab80
int __cdecl send_125_49ab80(int a, int b, int c) {
    int p = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!p) return 0;
    int v[3] = {a, b, c};
    return input_dispatch(global_5b7ec4_get(), 0x125, reinterpret_cast<int>(v), at<int>(p, 8));
}
RE_HOOK(0x49ab80, send_125_49ab80, "83 ec 0c 6a 00 6a 00 68 1b 01 00 00");

// Wie send_125, mit Nachricht 0x126.
// FUNCTION: STTA 0x49ac20
int __cdecl send_126_49ac20(int a, int b, int c) {
    int p = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!p) return 0;
    int v[3] = {a, b, c};
    return input_dispatch(global_5b7ec4_get(), 0x126, reinterpret_cast<int>(v), at<int>(p, 8));
}
RE_HOOK(0x49ac20, send_126_49ac20, "83 ec 0c 6a 00 6a 00 68 1b 01 00 00");

// Nachricht 0x124 mit dem Text "Computer" (0x56107c), damit Nachricht 0x126 mit {a, b, c} und Objekt+8.
// FUNCTION: STTA 0x49ac80
int __cdecl send_126_computer_49ac80(int a, int b, int c) {
    int p = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    if (!p) return 0;
    int v[3] = {a, b, c};
    return input_dispatch(global_5b7ec4_get(), 0x126, reinterpret_cast<int>(v), at<int>(p, 8));
}
RE_HOOK(0x49ac80, send_126_computer_49ac80, "83 ec 0c 6a 00 68 7c 10 56 00");

// Nachricht 0x127 mit zwei Blöcken: {p2, p1} (Arg 4) und {p3, p4, p5} (Arg 3).
// FUNCTION: STTA 0x49ad10
int __cdecl send_127_49ad10(int p1, int p2, int p3, int p4, int p5) {
    int v[5] = {p2, p1, p3, p4, p5};
    return input_dispatch(global_5b7ec4_get(), 0x127, reinterpret_cast<int>(&v[2]), reinterpret_cast<int>(&v[0]));
}
RE_HOOK(0x49ad10, send_127_49ad10, "83 ec 14 8b 44 24 20 8b 54 24 28");

// Nachricht 0x128 erzeugt einen Eintrag; die 12 Dwords ab src nach Eintrag+8 kopieren, hinten in die Liste a+8 hängen.
// Rückgabe: der Eintrag oder 0.
// FUNCTION: STTA 0x49ae70
int __cdecl entry_add_back_49ae70(void* a, const uint32_t* src) {
    int p = input_dispatch(global_5b7ec4_get(), 0x128, 0, 0);
    if (!p) return 0;
    uint32_t* d = &at<uint32_t>(p, 8);
    for (int i = 0; i < 12; i++) d[i] = src[i];
    list_push_back(static_cast<uint8_t*>(a) + 8, reinterpret_cast<void*>(p));
    return p;
}
RE_HOOK(0x49ae70, entry_add_back_49ae70, "53 6a 00 6a 00 68 28 01 00 00");

// Letzten Knoten der Liste a+8 suchen, dessen Wert +8 gleich x ist, dafür Nachricht 0x129 senden. 1 bei Fund, sonst 0.
// FUNCTION: STTA 0x49af40
int __cdecl entry_remove_by_value_49af40(void* a, int x) {
    void* l = static_cast<uint8_t*>(a) + 8;
    for (void* n = list_last(l); n; n = list_prev(l, n)) {
        if (at<int>(n, 8) == x) {
            input_dispatch(global_5b7ec4_get(), 0x129, reinterpret_cast<int>(n), 0);
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x49af40, entry_remove_by_value_49af40, "8b 44 24 04 56 57 8d 70 08");

// Letzter Knoten der Liste a+8: Nachricht 0x129, Rückgabe der (neue) letzte Knoten; ohne Knoten Nachricht 0x12a.
// FUNCTION: STTA 0x49afd0
int __cdecl entry_pop_last_49afd0(void* a) {
    void* l = static_cast<uint8_t*>(a) + 8;
    void* n = list_last(l);
    if (n) {
        input_dispatch(global_5b7ec4_get(), 0x129, reinterpret_cast<int>(n), 0);
        return reinterpret_cast<int>(list_last(l));
    }
    return input_dispatch(global_5b7ec4_get(), 0x12a, 0, 0);
}
RE_HOOK(0x49afd0, entry_pop_last_49afd0, "8b 44 24 04 56 8d 70 08 56");

// Wie entry_add_back, aber vorn in die Liste a+8 einhängen.
// FUNCTION: STTA 0x49b0c0
int __cdecl entry_add_front_49b0c0(void* a, const uint32_t* src) {
    int p = input_dispatch(global_5b7ec4_get(), 0x128, 0, 0);
    if (!p) return 0;
    uint32_t* d = &at<uint32_t>(p, 8);
    for (int i = 0; i < 12; i++) d[i] = src[i];
    list_push_front(static_cast<uint8_t*>(a) + 8, reinterpret_cast<void*>(p));
    return p;
}
RE_HOOK(0x49b0c0, entry_add_front_49b0c0, "53 6a 00 6a 00 68 28 01 00 00");
