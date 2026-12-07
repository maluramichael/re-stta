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
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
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
int __cdecl dispatch_113_49ade0(int a, int b) {
    return input_dispatch(global_5b7ec4_get(), 0x113, a, b);
}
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
    if (strcmpi_crt(&re::global<const char>(0x5643d8), s) == 0) return 1;
    return strcmpi_crt(&re::global<const char>(0x5643d0), s) != 0 ? -1 : 0;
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
void* __cdecl list_find_5b3c04_493c70(int x) {
    return list_find_int(reinterpret_cast<void*>(0x5b3c04), 8, x);
}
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

// Erstes Element des ersten Listenknotens der i-ten Liste (156 Byte je Eintrag ab +0x84 im Ergebnis von send_122),
// sonst -1.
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
        if (strcmpi_crt(reinterpret_cast<const char*>(at(e, 0)), s) == 0) return i;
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
        const int x7_g_56bad0 = re::global<int>(0x56bad0);
        re::global<int>(0x5cee14) = x7_g_56bad0;
        re::global<int>(0x5cee0c) = x7_g_56bad0;
        return x7_g_56bad0;
    }
    const float f = frame_seconds_avg();
    re::global<float>(0x5cee14) = f;
    re::global<float>(0x5cee0c) = f;
    return 0;
}
RE_HOOK(0x49ea60, store_frame_time_49ea60, "a1 88 74 5b 00 85 c0 74 13");

// FUNCTION: STTA 0x49eb90
int __cdecl flag7c_bit8_update_49eb90(void* p, int x) {
    return flag7c_update(p, x, 8);
}
RE_HOOK(0x49eb90, flag7c_bit8_update_49eb90, "8b 44 24 08 83 f8 01 75 11");

// FUNCTION: STTA 0x49ebc0
int __cdecl flag7c_bit10_update_49ebc0(void* p, int x) {
    return flag7c_update(p, x, 0x10);
}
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

// Eine Zeile aus src nach dst (höchstens n Zeichen, dann 0-terminiert) kopieren, Ende bei '\n' oder '\0'. Rückgabe:
// Zeiger hinter dem gelesenen Zeichen (hinter '\n', bei '\0' darauf); 0, wenn src sofort mit '\0' endet.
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

// Knoten der Liste (global_5b7edc +0x2c, +8, +4) mit Feld +0x10 == key: Bit 2 in +0x28 setzen, +0x24 = val. Rückgabe:
// Knoten oder 0.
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

// ---- Funktionen von 101 bis 160 Byte (Paket w7_1) ----------------------------------------------------------------
#include <cstring>

namespace {
inline void* x7_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v)));
}
auto* const heap_alloc_zero = re::orig<void* __cdecl(int, int)>(0x5323e0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const message_deliver = re::orig<int __cdecl(int, int, int, int, int)>(0x537db0);
float& g_volume_min = re::global<float>(0x55c324);
int& g_main_heap = re::global<int>(0x869d3c);
int& x7_g_5b3180 = re::global<int>(0x5b3180);
int& x7_g_5b7488 = re::global<int>(0x5b7488);
int& x7_g_56bad0 = re::global<int>(0x56bad0);
int& x7_g_5b46d0 = re::global<int>(0x5b46d0);
}  // namespace

// Knoten aus der Freiliste 0x5b3178 holen, mit Werten füllen und ans Ende der Liste `list` hängen. Bit 0 in flags:
// Zähler *counter wird erhöht, Bits 0 und 1: Werte a2/counter in +0x14/+0x18 merken.
// FUNCTION: STTA 0x491fa0
void* __cdecl node_acquire_491fa0(void* list, int a2, int* counter, int a4, uint32_t flags) {
    void* n = list_first(x7_ptr(0x5b3178));
    if (!n) return nullptr;
    at<int>(n, 0x14) = 0;
    at<void*>(n, 8) = list;
    if (flags & 1) {
        at<int>(n, 0x14) = a2;
        at<int*>(n, 0x18) = counter;
        if (counter) ++*counter;
    }
    if (flags & 2) {
        at<int>(n, 0x14) = a2;
        at<int*>(n, 0x18) = counter;
    }
    list_remove(n);
    list_push_back(list, n);
    at<uint32_t>(n, 0xc) = flags;
    at<int>(n, 0x10) = a4;
    ++at<int>(at<void*>(n, 8), 8);
    --x7_g_5b3180;
    return n;
}
RE_HOOK(0x491fa0, node_acquire_491fa0, "56 68 78 31 5b 00");

// Gegenstück zu node_acquire_491fa0: Knoten zurück in die Freiliste, Zähler im Besitzer senken, Referenz (+0x18)
// freigeben.
// FUNCTION: STTA 0x492030
void __cdecl node_release_492030(void* n) {
    if (!n) return;
    list_remove(n);
    list_push_back(x7_ptr(0x5b3178), n);
    ++x7_g_5b3180;
    --at<int>(at<void*>(n, 8), 8);
    if (at<uint8_t>(n, 0xc) & 1) {
        int* c = at<int*>(n, 0x18);
        if (c) {
            --*c;
            c = at<int*>(n, 0x18);
            if (*c == 0) {
                heap_free(x7_ptr(c[2]));
                heap_free(at<void*>(n, 0x18));
                at<void*>(n, 0x18) = nullptr;
            }
        }
    }
}
RE_HOOK(0x492030, node_release_492030, "56 8b 74 24 08 85 f6");

// Text in Slot idx (< 10, Stride 0x108 ab 0x5b3194) ablegen und über eine Methode des Objekts 0x5b3190 weitergeben.
// FUNCTION: STTA 0x493aa0
int __cdecl text_slot_set_493aa0(uint32_t idx, const char* s) {
    if (idx >= 10) return static_cast<int>(idx);
    uint8_t* slot = static_cast<uint8_t*>(x7_ptr(0x5b3194)) + idx * 0x108;
    *reinterpret_cast<uint32_t*>(slot) = idx;
    std::memcpy(slot + 4, s, std::strlen(s) + 1);
    void* obj = *static_cast<void**>(x7_ptr(0x5b3190));
    void* vt = at<void*>(at<void*>(obj, 0x74), 8);
    return at<int(__cdecl*)(void*, const char*, void*, int)>(vt, 0x7c)(obj, s, slot + 0x104, 1);
}
RE_HOOK(0x493aa0, text_slot_set_493aa0, "8b 44 24 04 83 f8 0a 73 5d");

// Slot-Tabelle ab 0x5b3194 (10 Slots à 0x108) leeren und die Parameter in die Globals 0x5b3be4 ff. übernehmen.
// FUNCTION: STTA 0x493b70
int __cdecl text_slots_init_493b70(int a1, int a2, const int* a3, int a4, int a5, int a6, int a7, int a8) {
    for (uint8_t* e = static_cast<uint8_t*>(x7_ptr(0x5b3194)); e < static_cast<uint8_t*>(x7_ptr(0x5b3be4));
         e += 0x108) {
        at<int>(e, 0x104) = 0;
        at<int>(e, 0) = -1;
        at<uint8_t>(e, 4) = 0;
    }
    re::global<int>(0x5b3c00) = a8;
    re::global<int>(0x5b3bfc) = a7;
    re::global<int>(0x5b3bf4) = a5;
    re::global<int>(0x5b3bf8) = a6;
    re::global<int>(0x5b3bf0) = a4;
    re::global<int>(0x5b3be4) = a3[0];
    re::global<int>(0x5b3be8) = a3[1];
    re::global<int>(0x5b3bec) = a3[2];
    re::global<int>(0x5b3190) = a2;
    re::global<int>(0x5b3c14) = a1;
    list_init(x7_ptr(0x5b3c0c));
    return list_init(x7_ptr(0x5b3c04));
}
RE_HOOK(0x493b70, text_slots_init_493b70, "b8 94 31 5b 00 33 c9");

// Icon-Eintrag (0x18 Byte) für name anlegen, wenn die Nachricht 0x11b an global_5b7ec4 das Bit aus mask meldet (+0x14);
// in die Liste +0x6c des Objekts [[global_5b7ed8+0x2c]+8] hängen.
// FUNCTION: STTA 0x496d70
void* __cdecl icon_add_496d70(const char* name, uint32_t mask) {
    void* g = x7_ptr(global_5b7ed8_get());
    void* base = at<void*>(at<void*>(g, 0x2c), 8);
    int d = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (!(mask & at<uint32_t>(x7_ptr(d), 0x14))) return nullptr;
    void* n = heap_alloc_zero(g_main_heap, 0x18);
    if (!n) {
        bt_log(static_cast<const char*>(x7_ptr(0x56b5c0)), name);
        return nullptr;
    }
    at<const char*>(n, 8) = name;
    at<int>(n, 0xc) = 0;
    at<uint32_t>(n, 0x10) = 0xbf800000u;
    list_push_back(static_cast<uint8_t*>(base) + 0x6c, n);
    return n;
}
RE_HOOK(0x496d70, icon_add_496d70, "56 57 e8 d9 91 05 00");

// Eintrag per Nachricht 0x128 anlegen, 0x30 Byte aus src nach +8 kopieren und in die Liste owner+8 einfügen:
// `pos` Plätze vom Ende (Einfügen vor diesem Knoten, bei zu kurzer Liste gar nicht).
// FUNCTION: STTA 0x49aec0
void* __cdecl list_entry_insert_49aec0(void* owner, const void* src, int pos) {
    void* node = x7_ptr(input_dispatch(global_5b7ec4_get(), 0x128, 0, 0));
    if (!node) return nullptr;
    std::memcpy(static_cast<uint8_t*>(node) + 8, src, 0x30);
    void* head = static_cast<uint8_t*>(owner) + 8;
    void* n = list_last(head);
    int i = 0;
    if (!n) return node;
    while (i != pos) {
        ++i;
        n = list_prev(head, n);
        if (!n) return node;
    }
    list_push_front(n, node);
    return node;
}
RE_HOOK(0x49aec0, list_entry_insert_49aec0, "53 55 56 57 6a 00 6a 00");

// Wert a2 für Schlüssel a3 in die Liste owner+0x2c eintragen (Knoten +8 Schlüssel, +0xc Anzahl, +0x10 Werte, max. 15).
// FUNCTION: STTA 0x49b340
int __cdecl keyed_list_add_49b340(void* owner, int value, int key) {
    void* list = static_cast<uint8_t*>(owner) + 0x2c;
    void* n = list_first(list);
    while (n) {
        if (at<int>(n, 8) == key) {
            uint32_t c = at<uint32_t>(n, 0xc);
            if (c < 0xf) {
                at<int>(n, 0x10 + c * 4) = value;
                ++at<int>(n, 0xc);
                return 1;
            }
            return 0;
        }
        n = list_next(list, n);
    }
    n = heap_alloc_zero(at<int>(owner, 0), 0x4c);
    if (n) {
        at<int>(n, 8) = key;
        at<int>(n, 0x10) = value;
        at<int>(n, 0xc) = 1;
        list_push_front(list, n);
    }
    return 1;
}
RE_HOOK(0x49b340, keyed_list_add_49b340, "53 56 57 8b 7c 24 10 8d 77 2c");

// Gegenstück: Wert a2 aus dem Knoten zu Schlüssel a3 entfernen (Rest nachrücken). 1, wenn gefunden.
// FUNCTION: STTA 0x49b3d0
int __cdecl keyed_list_remove_49b3d0(void* owner, int value, int key) {
    void* list = static_cast<uint8_t*>(owner) + 0x2c;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 8) != key) continue;
        uint32_t c = at<uint32_t>(n, 0xc);
        uint32_t i = 0;
        for (; i < c; ++i) {
            if (at<int>(n, 0x10 + i * 4) != value) continue;
            if (i < at<uint32_t>(n, 0xc) - 1U) {
                do {
                    at<int>(n, 0x10 + i * 4) = at<int>(n, 0x14 + i * 4);
                    ++i;
                } while (i < at<uint32_t>(n, 0xc) - 1U);
            }
            at<int>(n, 0xc + at<uint32_t>(n, 0xc) * 4) = 0;
            --at<int>(n, 0xc);
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x49b3d0, keyed_list_remove_49b3d0, "8b 44 24 04 53 55 56 57");

// Nachricht (a3, a4, a5) per message_deliver an alle Objekte (+0xcc) im Knoten zu Schlüssel a2, außer excl.
// FUNCTION: STTA 0x49b460
int __cdecl keyed_list_broadcast_49b460(void* owner, int key, int a3, int a4, int a5, int excl) {
    void* list = static_cast<uint8_t*>(owner) + 0x2c;
    void* n = list_first(list);
    while (n && at<int>(n, 8) != key) n = list_next(list, n);
    if (!n) return 0;
    for (uint32_t i = 0; i < at<uint32_t>(n, 0xc); ++i) {
        int o = at<int>(n, 0x10 + i * 4);
        if (o != 0 && o != excl) {
            int h = at<int>(x7_ptr(o), 0xcc);
            if (h != 0) message_deliver(h, 0, a3, a4, a5);
        }
    }
    return 1;
}
RE_HOOK(0x49b460, keyed_list_broadcast_49b460, "8b 44 24 04 53 55 56 57 8d 78 2c");

// Für alle Einträge der Tabelle (Anzahl +0, Stride 0xc ab +0x28) mit Wert +4 == key das Objekt zum Handle +0 suchen
// und ihm die Nachrichten 0x344 und 0x342 schicken. Rückgabe: Anzahl.
// FUNCTION: STTA 0x49b700
unsigned __cdecl handles_notify_49b700(void* t, int key) {
    for (uint32_t i = 0; i < at<uint32_t>(t, 0); ++i) {
        uint8_t* e = static_cast<uint8_t*>(t) + 0x28 + i * 0xc;
        if (at<int>(e, 4) == key) {
            int o = send_11a_49ad60(at<int>(e, 0));
            if (o != 0) {
                input_dispatch(at<int>(x7_ptr(o), 0xcc), 0x344, 0, 0);
                input_dispatch(at<int>(x7_ptr(o), 0xcc), 0x342, 0, 0);
            }
        }
    }
    return at<uint32_t>(t, 0);
}
RE_HOOK(0x49b700, handles_notify_49b700, "53 55 8b 6c 24 0c 33 db");

// Position und Richtung (je 3 Werte) aus dem Objekt [[p+0x2c]+8] -> *s holen; ist +4 gesetzt, Nachricht 0x1b an p
// (mit gesetztem Sperr-Global 0x5b7488 und Wert a2 in 0x56bad0). Rückgabe: Feld +4.
// FUNCTION: STTA 0x49e9e0
int __cdecl obj_pos_dir_get_49e9e0(void* p, int a2, int* pos, int* dir) {
    void* s = at<void*>(at<void*>(p, 0x2c), 8);
    void* o = at<void*>(s, 0);
    pos[0] = at<int>(o, 0x1c);
    pos[1] = at<int>(o, 0x20);
    pos[2] = at<int>(o, 0x24);
    o = at<void*>(s, 0);
    dir[0] = at<int>(o, 0x54);
    dir[1] = at<int>(o, 0x58);
    dir[2] = at<int>(o, 0x5c);
    if (at<int>(s, 4) != 0) {
        x7_g_5b7488 = 1;
        x7_g_56bad0 = a2;
        input_dispatch(static_cast<int>(reinterpret_cast<uintptr_t>(p)), 0x1b, 0, 0);
        x7_g_5b7488 = 0;
    }
    return at<int>(s, 4);
}
RE_HOOK(0x49e9e0, obj_pos_dir_get_49e9e0, "8b 44 24 04 56 57 8b 48 2c");

// Von hinten nach vorn durch die Ebenen-Tabelle ab 0x5b4708 (Stride 0x20, Anzahl 0x5b46d0) suchen und den Wert +0x18
// der ersten Ebene zurückgeben, vor der (oder auf der) der Punkt pt liegt; sonst def.
// FUNCTION: STTA 0x49ed00
int __cdecl plane_table_find_49ed00(int def, const float* pt) {
    for (int i = x7_g_5b46d0 - 1; i >= 0; --i) {
        const uint8_t* e = static_cast<const uint8_t*>(x7_ptr(0x5b4708)) + i * 0x20;
        double dx = static_cast<double>(pt[0]) - at<float>(const_cast<uint8_t*>(e), 0);
        double dy = static_cast<double>(pt[1]) - at<float>(const_cast<uint8_t*>(e), 4);
        double v = dy * at<float>(const_cast<uint8_t*>(e), 0x10) + dx * at<float>(const_cast<uint8_t*>(e), 0xc);
        double w = v * at<float>(const_cast<uint8_t*>(e), 0x1c);
        if (!(w >= g_volume_min)) return at<int>(const_cast<uint8_t*>(e), 0x18);
        if (!(v != g_volume_min)) return at<int>(const_cast<uint8_t*>(e), 0x18);
    }
    return def;
}
RE_HOOK(0x49ed00, plane_table_find_49ed00, "a1 d0 46 5b 00 56 8d 50 ff");

// ---- Funktionen von 21 bis 250 Byte (Paket w8_3) -----------------------------------------------------------------
namespace {
auto* const highest_bit = re::orig<int __cdecl(uint32_t)>(0x49b7b0);
auto* const list_delete_if_496e40 = re::orig<int __cdecl(void*)>(0x496e40);
auto* const list_is_empty = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const ref_block_new_537910 = re::orig<void* __cdecl(void*, int)>(0x537910);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const memcpy_backward_545550 = re::orig<void* __cdecl(void*, const void*, int)>(0x545550);

int& g_5b3188 = re::global<int>(0x5b3188);
float& g_float_one = re::global<float>(0x55c30c);
float& x7_const_55c308 = re::global<float>(0x55c308);
float& g_float_55c474 = re::global<float>(0x55c474);
float& g_float_55c6f8 = re::global<float>(0x55c6f8);
float& g_float_55c7b4 = re::global<float>(0x55c7b4);
float& g_float_55c7b8 = re::global<float>(0x55c7b8);
float& g_float_55c7bc = re::global<float>(0x55c7bc);
float& g_5b463c = re::global<float>(0x5b463c);
float& g_5b4640 = re::global<float>(0x5b4640);
float& g_5b4648 = re::global<float>(0x5b4648);
float& g_5cee0c = re::global<float>(0x5cee0c);
float& x7_g_5cee10 = re::global<float>(0x5cee10);
float& g_5cee18 = re::global<float>(0x5cee18);

float bits_to_float(uint32_t b) {
    float f;
    memcpy(&f, &b, 4);
    return f;
}

// Gemeinsamer Zeitschritt von 0x49bdf0 und 0x49ea90: liegt t zwischen lo und hi: dt = t * Konstante 0x55c308 und
// inv = 1 / dt; t >= lo: feste Werte (dt_bits, inv_bits); t < 0x55c474: alles 0, Ergebnis 0; sonst dt = t, inv = 1 / t.
// Danach t -= dt. Vergleiche wie die x87-Flags im Original (NaN zählt als "kleiner").
int time_step(float& t, float& dt, float& inv, float lo, float hi, uint32_t dt_bits, uint32_t inv_bits) {
    int r = 1;
    if (!(lo >= t) && !(t >= hi)) {
        dt = t * x7_const_55c308;
        inv = g_float_one / dt;
    } else if (!(t >= lo)) {
        if (!(t >= g_float_55c474)) {
            t = 0.0f;
            dt = 0.0f;
            inv = 0.0f;
            r = 0;
        } else {
            inv = g_float_one / t;
            dt = t;
        }
    } else {
        dt = bits_to_float(dt_bits);
        inv = bits_to_float(inv_bits);
    }
    t = t - dt;
    return r;
}
}  // namespace

// Eintrag der Tabelle ab 0x56b61c, Index = höchstes gesetztes Bit von a (bei 0: Index -1).
// FUNCTION: STTA 0x49b7d0
int __cdecl bit_table_entry_49b7d0(uint32_t a) {
    return re::global<int>(0x56b61c + static_cast<uint32_t>(highest_bit(a)) * 4);
}
RE_HOOK(0x49b7d0, bit_table_entry_49b7d0, "8b 44 24 04 50 e8 d6 ff ff ff");

// Knoten mit Kennung x (list_find_5b7ed8_496e00): Bit 0 in +0xc löschen.
// FUNCTION: STTA 0x496e70
void* __cdecl list_entry_clear_flag1_496e70(int x) {
    void* p = list_find_5b7ed8_496e00(x);
    if (p) at<uint32_t>(p, 0xc) &= 0xfffffffeu;
    return p;
}
RE_HOOK(0x496e70, list_entry_clear_flag1_496e70, "8b 44 24 04 50 e8 86 ff ff ff");

// FUNCTION: STTA 0x496e90
void* __cdecl list_entry_set_flag1_496e90(int x) {
    void* p = list_find_5b7ed8_496e00(x);
    if (p) at<uint32_t>(p, 0xc) |= 1u;
    return p;
}
RE_HOOK(0x496e90, list_entry_set_flag1_496e90, "8b 44 24 04 50 e8 66 ff ff ff");

// FUNCTION: STTA 0x496ef0
int __cdecl list_entry_delete_496ef0(int x) {
    void* p = list_find_5b7ed8_496e00(x);
    return p ? list_delete_if_496e40(p) : 0;
}
RE_HOOK(0x496ef0, list_entry_delete_496ef0, "8b 44 24 04 50 e8 06 ff ff ff");

// Knoten: +0x14 = 3.0f, Bit 3 in +0xc setzen.
// FUNCTION: STTA 0x496fb0
void* __cdecl list_entry_set_flag8_496fb0(int x) {
    void* p = list_find_5b7ed8_496e00(x);
    if (p) {
        at<uint32_t>(p, 0x14) = 0x40400000;
        at<uint32_t>(p, 0xc) |= 8u;
    }
    return p;
}
RE_HOOK(0x496fb0, list_entry_set_flag8_496fb0, "8b 44 24 04 50 e8 46 fe ff ff");

// Liste a initialisieren, danach 0x78 Byte ab a+8 aus src kopieren (ohne src: nullen). Rückgabe: list_init bzw. der
// Zeiger vom Nullen.
// FUNCTION: STTA 0x497390
int __cdecl list_init_copy_78_497390(void* a, const uint32_t* src) {
    const int r = list_init(a);
    uint32_t* dst = reinterpret_cast<uint32_t*>(static_cast<uint8_t*>(a) + 8);
    if (src) {
        for (int i = 0; i < 0x1e; ++i) dst[i] = src[i];
        return r;
    }
    return reinterpret_cast<int>(fill_bytes_backward_5455a0(dst, 0, 0x78));
}
RE_HOOK(0x497390, list_init_copy_78_497390, "56 57 8b 7c 24 0c 57 e8 94 4b 0a 00");

// Nachricht 0x12a an global_5b7ec4 schicken, dann entry_pop_last_49afd0(a) wiederholen, bis es dieses Ergebnis liefert.
// FUNCTION: STTA 0x49b020
int __cdecl dispatch_12a_pop_until_49b020(void* a) {
    const int want = input_dispatch(global_5b7ec4_get(), 0x12a, 0, 0);
    while (entry_pop_last_49afd0(a) != want) {
    }
    return want;
}
RE_HOOK(0x49b020, dispatch_12a_pop_until_49b020, "56 57 6a 00 6a 00 68 2a 01 00 00");

// Wie first_of_list_i_49b550(b) bestimmen; bei Fehler (< 0) 0, sonst c-mal Nachricht 0x23d an a und 1.
// FUNCTION: STTA 0x49b590
int __cdecl dispatch_23d_repeat_49b590(int a, int b, int c) {
    const int e = first_of_list_i_49b550(b);
    if (e < 0) return 0;
    for (int n = c; n > 0; --n) input_dispatch(a, 0x23d, e, 0);
    return 1;
}
RE_HOOK(0x49b590, dispatch_23d_repeat_49b590, "8b 44 24 08 57 50 e8 b5 ff ff ff");

// Alle Knoten der Liste b nach a umhängen (list_move_back_1c_497360), danach 0x78 Byte ab b+8 nullen.
// FUNCTION: STTA 0x4973d0
int __cdecl list_move_all_1c_4973d0(void* a, void* b) {
    if (a && b) {
        void* n;
        while ((n = list_first(b)) != nullptr) list_move_back_1c_497360(a, n);
        return reinterpret_cast<int>(fill_bytes_backward_5455a0(static_cast<uint8_t*>(b) + 8, 0, 0x78));
    }
    return 0;
}
RE_HOOK(0x4973d0, list_move_all_1c_4973d0, "56 57 8b 7c 24 0c 85 ff 74 39");

// Abstand zum Quadrat zwischen c und b+0x20 kleiner als (c+0xc)^2 (NaN zählt dazu): Nachricht 0x284 an b+0xcc.
// Rückgabe immer 1. x87 wie im Original, weil der Abstand mit voller Genauigkeit aus ST0 kommt.
// FUNCTION: STTA 0x49b500
__declspec(naked) int __cdecl dispatch_284_if_near_49b500(int, void*, void*) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov edi, dword ptr [esp + 0x10]
        lea eax, [edi + 0x20]
        push eax
        push esi
        mov eax, 0x53c960
        call eax
        fld dword ptr [esi + 0xc]
        fld st(0)
        fmul st(0), st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        add esp, 8
        fnstsw ax
        test ah, 1
        fstp st(0)
        jz done
        mov ecx, dword ptr [edi + 0xcc]
        push 0
        push esi
        push 0x284
        push ecx
        mov eax, 0x5381c0
        call eax
        add esp, 0x10
    done:
        pop edi
        mov eax, 1
        pop esi
        ret
    }
}
RE_HOOK(0x49b500, dispatch_284_if_near_49b500, "56 8b 74 24 10 57 8b 7c 24 10");

// Richtung (+0x54, +0x58, +0x5c): out = (z / |xy|) * (x, y), out.z = sqrt(1 - z^2). x87 und Zwischenwerte als float wie
// im Original.
// FUNCTION: STTA 0x49c140
__declspec(naked) void __cdecl unit_vec_from_dir_49c140(void*, float*) {
    __asm {
        push esi
        mov esi, dword ptr [esp + 8]
        push edi
        fld dword ptr [esi + 0x58]
        fld dword ptr [esi + 0x54]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fstp dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0xc]
        fstp st(0)
        fstp st(0)
        push eax
        mov edx, 0x53c9f0
        call edx
        fdivr dword ptr [esi + 0x5c]
        mov edi, dword ptr [esp + 0x14]
        fld st(0)
        fmul dword ptr [esi + 0x54]
        fstp dword ptr [edi]
        fmul dword ptr [esi + 0x58]
        fstp dword ptr [edi + 4]
        fld dword ptr [esi + 0x5c]
        fld st(0)
        fmul st(0), st(1)
        fsubr dword ptr ds:[0x55c30c]
        fstp dword ptr [esp]
        fstp st(0)
        mov edx, 0x53c9f0
        call edx
        fstp dword ptr [edi + 8]
        add esp, 4
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x49c140, unit_vec_from_dir_49c140, "56 8b 74 24 08 57 d9 46 58 d9 46 54");

// Neuer Eintrag (20 Byte) mit Rückruf 0x492170: Referenzblock und sortierter Eintrag, +0xc = Handle, +0x10 = a, +8 = 0,
// list_init. Bei Fehler wird alles wieder freigegeben, Rückgabe 0.
// FUNCTION: STTA 0x4920a0
void* __cdecl callback_entry_new_4920a0(int a, int b) {
    void* p = heap_alloc_zero(g_5b3188, 0x14);
    if (!p) return nullptr;
    void* q = ref_block_new_537910(p, 0x14);
    if (!q) {
        heap_free(p);
        return nullptr;
    }
    void* r = sorted_entry_add_38_535c60(reinterpret_cast<void*>(a), 0x492170, b, q);
    at<void*>(p, 0xc) = r;
    if (r) {
        at<int>(p, 8) = 0;
        at<int>(p, 0x10) = a;
        list_init(p);
        return p;
    }
    if (--at<int>(q, 0) == 0) {
        heap_free(at<void*>(q, 8));
        heap_free(q);
    }
    return nullptr;
}
RE_HOOK(0x4920a0, callback_entry_new_4920a0, "a1 88 31 5b 00 53 56 57 6a 14 50");

// Länge von (+0x34, +0x38, +0x3c) um +0x40 * +0x18 * (Global 0x5cee10) verkürzen (nicht unter 0; ist Länge^2 <= 0,
// bleibt der Wert), Ergebnis mal die Richtung (+0x54, +0x58, +0x5c). x87 wie im Original (float-Zwischenwert für
// Länge^2).
// FUNCTION: STTA 0x49c690
__declspec(naked) void __cdecl vec3_decay_length_49c690(void*) {
    __asm {
        push ecx
        push esi
        mov esi, dword ptr [esp + 0xc]
        mov eax, dword ptr ds:[0x5cee10]
        fld dword ptr [esi + 0x3c]
        fld dword ptr [esi + 0x38]
        fld dword ptr [esi + 0x34]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        mov dword ptr [esp + 4], eax
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp + 0xc]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fld dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz small_len
        mov ecx, dword ptr [esp + 0xc]
        push ecx
        mov edx, 0x53c9f0
        call edx
        fld dword ptr [esi + 0x40]
        fmul dword ptr [esi + 0x18]
        add esp, 4
        fmul dword ptr [esp + 4]
        fsubp st(1), st(0)
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz store
        fstp st(0)
        fld dword ptr ds:[0x55c324]
        jmp store
    small_len:
        fld dword ptr [esp + 0xc]
    store:
        fld st(0)
        fmul dword ptr [esi + 0x54]
        fstp dword ptr [esi + 0x34]
        fld st(0)
        fmul dword ptr [esi + 0x58]
        fstp dword ptr [esi + 0x38]
        fmul dword ptr [esi + 0x5c]
        fstp dword ptr [esi + 0x3c]
        pop esi
        pop ecx
        ret
    }
}
RE_HOOK(0x49c690, vec3_decay_length_49c690, "51 56 8b 74 24 0c a1 10 ee 5c 00");

// Drei Gruppen zu je 16 Listen (Abstand 0x18, Gruppen um 8 versetzt) ab a+0xb4 leeren. Rückgabe: Ergebnis des letzten
// list_free_all.
// FUNCTION: STTA 0x49b220
int __cdecl lists_free_all_3x16_49b220(void* a) {
    int r = 0;
    uint8_t* base = static_cast<uint8_t*>(a) + 0xcc;
    for (int g = 0; g < 3; ++g) {
        for (int k = -1; k < 15; ++k) r = list_free_all(base + k * 0x18);
        base += 8;
    }
    return r;
}
RE_HOOK(0x49b220, lists_free_all_3x16_49b220, "8b 44 24 04 56 57 bf 03 00 00 00");

// Neuen benannten Eintrag (0x70 Byte, Name ab +8, Feldblock von m << 5 Byte, gefüllt mit n << 5 Byte aus src) anlegen
// und hinten in die Liste a+0x238 hängen; *a ist der Heap. Rückgabe 1, bei Speichermangel 0.
// FUNCTION: STTA 0x499cd0
int __cdecl named_array_add_499cd0(void* a, const char* name, int n, int m, const void* src, int tag) {
    const int heap = at<int>(a, 0);
    void* e = heap_alloc_zero(heap, 0x70);
    if (!e) return 0;
    void* buf = heap_alloc_zero(heap, m << 5);
    if (!buf) {
        heap_free(e);
        return 0;
    }
    memcpy(static_cast<uint8_t*>(e) + 8, name, strlen(name) + 1);
    at<int>(e, 0x68) = n;
    at<int>(e, 0x6c) = m;
    at<int>(e, 0x4c) = tag;
    at<void*>(e, 0x48) = buf;
    at<int>(e, 0x64) = 0;
    at<uint32_t>(e, 0x5c) = 0x3f800000;
    at<int>(e, 0x50) = 0;
    at<uint32_t>(e, 0x54) = 0xbf800000;
    at<int>(e, 0x58) = 0;
    at<int>(e, 0x60) = 0;
    memcpy_backward_545550(buf, src, n << 5);
    list_push_back(static_cast<uint8_t*>(a) + 0x238, e);
    return 1;
}
RE_HOOK(0x499cd0, named_array_add_499cd0, "53 55 8b 6c 24 0c 6a 70 8b 45 00");

// Zeitschritt auf 0x5b463c (dt nach 0x5b4640, 1/dt nach 0x5b4648), Grenzen 0x55c6f8 und 0x55c7b4. Rückgabe 0, wenn die
// Zeit unter 0x55c474 fiel und alles auf 0 gesetzt wurde.
// FUNCTION: STTA 0x49bdf0
int __cdecl time_step_5b463c_49bdf0() {
    return time_step(g_5b463c, g_5b4640, g_5b4648, g_float_55c6f8, g_float_55c7b4, 0x3d088889, 0x41efffff);
}
RE_HOOK(0x49bdf0, time_step_5b463c_49bdf0, "d9 05 f8 c6 55 00 d8 1d 3c 46 5b 00");

// Wie 0x49bdf0 für 0x5cee0c (dt nach 0x5cee10, 1/dt nach 0x5cee18), Grenzen 0x55c7bc und 0x55c7b8.
// FUNCTION: STTA 0x49ea90
int __cdecl time_step_5cee0c_49ea90() {
    return time_step(g_5cee0c, x7_g_5cee10, g_5cee18, g_float_55c7bc, g_float_55c7b8, 0x3d888889, 0x416fffff);
}
RE_HOOK(0x49ea90, time_step_5cee0c_49ea90, "d9 05 bc c7 55 00 d8 1d 0c ee 5c 00");

// Alle 214 Typ-Einträge (je 0x9c Byte ab a->+0xa0) leeren: Name loggen, die Listen +0x8c und +0x84 über
// list_move_back_14_497300(a, erster Knoten) abräumen, den Eintrag nullen. Rückgabe 1.
// Das Format hat zwei Platzhalter, das Original übergibt als zweites Argument zufällig den Index.
// FUNCTION: STTA 0x495890
int __cdecl unit_lists_clear_495890(void* a) {
    uint32_t off = 0;
    for (int i = 0; off < 0x8268; ++i, off += 0x9c) {
        const int e = unit_type_entry(i);
        bt_log(reinterpret_cast<const char*>(0x56b418), at<int>(e, 0), i);
        while (!list_is_empty(reinterpret_cast<void*>(at<int>(a, 0xa0) + off + 0x8c)))
            list_move_back_14_497300(a, list_first(reinterpret_cast<void*>(at<int>(a, 0xa0) + off + 0x8c)));
        while (!list_is_empty(reinterpret_cast<void*>(at<int>(a, 0xa0) + off + 0x84)))
            list_move_back_14_497300(a, list_first(reinterpret_cast<void*>(at<int>(a, 0xa0) + off + 0x84)));
        fill_bytes_backward_5455a0(reinterpret_cast<void*>(at<int>(a, 0xa0) + off), 0, 0x9c);
    }
    return 1;
}
RE_HOOK(0x495890, unit_lists_clear_495890, "53 56 57 8b 7c 24 10 33 db 33 f6");

// ---- Funktionen bis 300 Byte (Paket w9_0) ------------------------------------------------------------------------
namespace {
auto* const object_remove_by_key_5391e0 = re::orig<int __cdecl(int)>(0x5391e0);
auto* const timer_delete = re::orig<int __cdecl(void*)>(0x537560);
auto* const entry_release_535be0 = re::orig<void __cdecl(void*)>(0x535be0);
auto* const list_count_at8_49b060 = re::orig<int __cdecl(void*)>(0x49b060);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const matrix4_identity_53c600 = re::orig<void* __cdecl(void*)>(0x53c600);
auto* const matrix_stack_reset_53c850 = re::orig<void* __cdecl(void*)>(0x53c850);
auto* const matrix_stack_push_mul_53c870 = re::orig<void* __cdecl(void*, const void*)>(0x53c870);
auto* const heap_alloc = re::orig<void* __cdecl(int, int)>(0x532310);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);     // Rückgabe in ST0
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

int& g_5b3170 = re::global<int>(0x5b3170);

// Tabelleneintrag (Kennung, Callback, 4, Größe, 0, Byte) über 0x537960 eintragen.
int table_entry_call(int id, uint32_t callback, int size, uint8_t flag) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = 4;
    e.w[3] = size;
    e.w[4] = 0;
    e.w[5] = flag;
    return table_entry_set_537960(e);
}
}  // namespace

// FUNCTION: STTA 0x49ae30
int __cdecl dispatch_12a_pop_until_49ae30(void* a) {
    return dispatch_12a_pop_until_49b020(a);
}
RE_HOOK(0x49ae30, dispatch_12a_pop_until_49ae30, "8b 44 24 04 50 e8 e6 01 00 00");

// Schlüssel +0x10 (+0xa00) aus den Objektlisten entfernen, Timer (+0x20) löschen, wenn Bit 2 in +0x28 gesetzt ist.
// FUNCTION: STTA 0x494530
void __cdecl object_remove_and_timer_delete_494530(void* p) {
    object_remove_by_key_5391e0(at<int>(p, 0x10) + 0xa00);
    if ((at<uint8_t>(p, 0x28) & 2) && at<int>(p, 0x20)) {
        timer_delete(at<void*>(p, 0x20));
        at<int>(p, 0x20) = 0;
    }
}
RE_HOOK(0x494530, object_remove_and_timer_delete_494530, "56 8b 74 24 08 8b 46 10");

// Liste leeren (jeden ersten Knoten freigeben), danach den Eintrag in +0xc freigeben.
// FUNCTION: STTA 0x492130
void __cdecl list_release_all_492130(void* p) {
    while (!list_is_empty(p)) node_release_492030(list_first(p));
    entry_release_535be0(at<void*>(p, 0xc));
}
RE_HOOK(0x492130, list_release_all_492130, "56 8b 74 24 08 56 e8 65 a0 0a 00");

// Letzten Knoten der Liste bei p+8 holen, ans Vorderende der Liste bei p+8 setzen. Rückgabe: der Knoten oder 0.
// FUNCTION: STTA 0x49b080
void* __cdecl list_rotate_last_to_front_49b080(void* p) {
    void* n = nullptr;
    if (list_count_at8_49b060(p)) {
        n = reinterpret_cast<void*>(list_last_or_dispatch_12a_49ae40(p));
        list_remove(n);
        dispatch_12a_pop_until_49b020(p);
        list_push_front(static_cast<uint8_t*>(p) + 8, n);
    }
    return n;
}
RE_HOOK(0x49b080, list_rotate_last_to_front_49b080, "56 57 8b 7c 24 0c 33 f6 57");

// Tabelleneinträge (Kennung, Callback, Größe), Rückgabe: Eintrag gesetzt (Ergebnis == 1).
// FUNCTION: STTA 0x4936a0
int __cdecl table_entry_set_e1_4936a0() {
    return table_entry_call(0xe1, 0x493700, 0xc, 0) == 1;
}
RE_HOOK(0x4936a0, table_entry_set_e1_4936a0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4944d0
int __cdecl table_entry_set_e9_4944d0() {
    return table_entry_call(0xe9, 0x494750, 0x14, 0) == 1;
}
RE_HOOK(0x4944d0, table_entry_set_e9_4944d0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x495e40
int __cdecl table_entry_set_d6_495e40() {
    return table_entry_call(0xd6, 0x4966e0, 0x90, 0) == 1;
}
RE_HOOK(0x495e40, table_entry_set_d6_495e40, "83 ec 34 56 57 83 ec 34 33 c0");

// Rückgabe: Ergebnis von 0x537960 unverändert.
// FUNCTION: STTA 0x494c90
int __cdecl table_entry_set_eb_494c90() {
    return table_entry_call(0xeb, 0x494d30, 0x6c, 0);
}
RE_HOOK(0x494c90, table_entry_set_eb_494c90, "83 ec 34 56 57 b8 34 00 00 00");

// Rückgabe: Ergebnis != 0. Das Byte hinter dem Eintrag kommt aus Global 0x5b188c.
// FUNCTION: STTA 0x490780
int __cdecl table_entry_set_82_490780() {
    return table_entry_call(0x82, 0x4907e0, 0x48, re::global<uint8_t>(0x5b188c)) != 0;
}
RE_HOOK(0x490780, table_entry_set_82_490780, "83 ec 34 a0 8c 18 5b 00 56 57");

// Zählt die Einträge der Tabelle bei global_5b7e90+0x94 (Offset 0x1f4 bis 0x244, Schritt 4), deren Objekt Bits aus
// include (und keine aus exclude) in +0x18 hat und auf Nachricht 0x21c 0 antwortet.
// FUNCTION: STTA 0x497ba0
int __cdecl unit_count_flag_filter_497ba0(int, uint32_t exclude, uint32_t include) {
    int n = 0;
    for (uint32_t off = 0x1f4; off < 0x248; off += 4) {
        const int e = at<int>(global_5b7e90_field_94_4f0290(), off);
        if (!e) continue;
        const int u = send_11a_49ad60(at<int>(e, 0x40));
        if (!u) continue;
        const uint32_t f = at<uint32_t>(u, 0x18);
        if (!(include & f) || (exclude & f)) continue;
        if (input_dispatch(at<int>(u, 0xcc), 0x21c, 0, 0) == 0) ++n;
    }
    return n;
}
RE_HOOK(0x497ba0, unit_count_flag_filter_497ba0, "53 8b 5c 24 0c 55 56 57 8b 7c 24 1c");

// Knoten mit Schlüssel a in der Liste (global_5b7edc+0x2c)->+8 + 4 suchen, Bit 2 in +0x28 setzen und einen Timer
// mit b Sekunden (b * 1000 ms) in +0x20 ablegen. Rückgabe: Timer oder 0.
// FUNCTION: STTA 0x494b70
void* __cdecl timer_set_for_key_494b70(int a, int b) {
    const int ctx = global_5b7edc_get();
    void* list = x7_ptr(at<int>(at<int>(ctx, 0x2c), 8) + 4);
    void* n = list_first(list);
    while (n && at<int>(n, 0x10) != a) n = list_next(list, n);
    if (!n) return nullptr;
    at<uint32_t>(n, 0x28) |= 2;
    void* t = timer_ms_add_e0_537530(ctx, b * 1000, nullptr, 0);
    at<void*>(n, 0x20) = t;
    return t;
}
RE_HOOK(0x494b70, timer_set_for_key_494b70, "53 55 56 57 e8 e7 b3 05 00");

// Prüft, ob in den Plätzen 0x36 bis 0x38 (ab +0x23c) ein Objekt vom Typ 0x78 oder 0x79 liegt.
// FUNCTION: STTA 0x496f30
int __cdecl slot_has_type_78_79_496f30(void* p) {
    const int base = global_5b7e90_field_94_4f0290();
    if (!base || (at<uint8_t>(p, 0x60) & 2)) return 0;
    if (dispatch_f15_493a60() <= 0) return 0;
    int off = 0x23c;
    for (int i = 0x36; i <= 0x38; ++i, off += 4) {
        const int e = at<int>(base, off);
        if (!e || (at<uint8_t>(e, 0x44) & 2)) continue;
        const int u = send_11a_49ad60(at<int>(e, 0x40));
        if (!u) continue;
        const int t = at<int>(u, 0x1c);
        if (t == 0x79 || t == 0x78) return 1;
    }
    return 0;
}
RE_HOOK(0x496f30, slot_has_type_78_79_496f30, "56 57 e8 59 93 05 00 8b f0");

// Knotenpool anlegen: Matrixstapel zurücksetzen, count Knoten (je 0x1c Byte) aus dem Heap heap in die Freiliste
// bei 0x5b3178. Rückgabe 1, bei Fehler 0.
// FUNCTION: STTA 0x491e80
int __cdecl node_pool_init_491e80(int heap, int count) {
    float m[16];
    matrix4_identity_53c600(m);
    matrix_stack_reset_53c850(x7_ptr(0x5d0760));
    matrix_stack_reset_53c850(x7_ptr(0x5cee40));
    matrix_stack_push_mul_53c870(x7_ptr(0x5d0760), m);
    matrix_stack_push_mul_53c870(x7_ptr(0x5cee40), m);
    x7_g_5b3180 = 0;
    list_init(x7_ptr(0x5b3178));
    if (heap == 0 || count == 0) {
        re::global<int>(0x5b3184) = 0;
        return 0;
    }
    re::global<void*>(0x5b3184) = heap_alloc(heap, count * 0x1c);
    if (!re::global<void*>(0x5b3184)) return 0;
    int off = 0;
    for (int i = count; i != 0; --i) {
        list_push_back(x7_ptr(0x5b3178), static_cast<uint8_t*>(re::global<void*>(0x5b3184)) + off);
        off += 0x1c;
    }
    x7_g_5b3180 = count;
    g_5b3170 = count;
    g_5b3188 = heap;
    return 1;
}
RE_HOOK(0x491e80, node_pool_init_491e80, "83 ec 40 8d 44 24 00 55 56 57 50");

// Schusswinkel: v (x, y, z) auf Länge g_float_one bringen (wenn z != 0), dann mit dem Vektor aus 0x5b3be4/8
// (normiert, z = 0) drehen und nach p+0x34 / p+0x38 schreiben. Kein XY-Anteil: bt_fatal.
// Zwischenwerte in double (x87 rechnet in erweiterter Genauigkeit).
// FUNCTION: STTA 0x4942c0
void __cdecl cast_vector_set_4942c0(void* p, const float* v) {
    float l0 = v[0];
    float l1 = v[1];
    const float vz = v[2];
    if (vz > g_volume_min || vz < g_volume_min) {
        const float sum = static_cast<float>(static_cast<double>(l1) * l1 + static_cast<double>(l0) * l0);
        const double len = sqrt_guarded_53c9f0(sum);
        if (!(len > g_volume_min || len < g_volume_min)) return;
        const double r = static_cast<double>(g_float_one) / len;
        l0 = static_cast<float>(r * l0);
        l1 = static_cast<float>(r * l1);
    }
    float c[3] = {re::global<float>(0x5b3be4), re::global<float>(0x5b3be8), 0.0f};
    const double n = vec3_normalize_53ca50(c);
    if (!(n > g_volume_min || n < g_volume_min)) bt_fatal(reinterpret_cast<const char*>(0x56b15c));
    at<float>(p, 0x34) = static_cast<float>(static_cast<double>(c[1]) * l0 - static_cast<double>(c[0]) * l1);
    at<float>(p, 0x38) = static_cast<float>(-(static_cast<double>(c[0]) * l0) - static_cast<double>(c[1]) * l1);
}
RE_HOOK(0x4942c0, cast_vector_set_4942c0, "83 ec 14 8b 44 24 1c d9 40 08");

// Sammelt die Einheiten vom Typ 0x22 der Liste "Computer" (Nachricht 0x124, Liste +0xc) in p (max. 0x20 Einträge zu
// je 12 Byte ab +0x28, Zähler p[0], Summe p[1], Anzahl je Wert 1..8 in p[2..9]) und schreibt Log.
// Rückgabe wie EAX: 8.
// FUNCTION: STTA 0x49b5e0
int __cdecl bug_holes_collect_49b5e0(void* p) {
    uint32_t* q = static_cast<uint32_t*>(p);
    q[0] = 0;
    q[1] = 0;
    for (int i = 0; i < 8; ++i) q[2 + i] = 0;
    const int comp = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    void* list = x7_ptr(comp + 0xc);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 0x1c) != 0x22) continue;
        const uint32_t w = static_cast<uint32_t>(input_dispatch(at<int>(n, 0xcc), 0x34e, 0, 0));
        if (q[0] < 0x20) {
            at<int>(p, q[0] * 12 + 0x28) = at<int>(n, 0x10);
            at<uint32_t>(p, q[0] * 12 + 0x2c) = w;
            at<int>(p, (q[0] + 4) * 12) = 0;
            if (w <= 8) ++q[1 + w];
            ++q[1];
            ++q[0];
            const uint32_t c = q[0];
            bt_log(reinterpret_cast<const char*>(0x56b930), c, at<int>(p, c * 12 + 0x1c), at<int>(p, c * 12 + 0x20));
        } else {
            bt_log(reinterpret_cast<const char*>(0x56b900));
        }
    }
    uint32_t i = 0;
    do {
        ++i;
        bt_log(reinterpret_cast<const char*>(0x56b8cc), i, q[1 + i]);
    } while (i < 8);
    return static_cast<int>(i);
}
RE_HOOK(0x49b5e0, bug_holes_collect_49b5e0, "53 55 56 8b 74 24 10 33 c0 57");

// ---- Funktionen bis 400 Byte (Paket w10_3, Bereich 0x49) ---------------------------------------------------------
namespace {
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
uint8_t& g_5b3c04 = re::global<uint8_t>(0x5b3c04);
uint8_t& g_5b3c0c = re::global<uint8_t>(0x5b3c0c);
int& g_5b3c14 = re::global<int>(0x5b3c14);
int& g_5b3bf4 = re::global<int>(0x5b3bf4);
int& g_5b3bf8 = re::global<int>(0x5b3bf8);
int& g_5b3bfc = re::global<int>(0x5b3bfc);
int& g_5b3c00 = re::global<int>(0x5b3c00);
}  // namespace

// Knoten mit Schlüssel +0x10 == key aus der Liste (global_5b7edc -> +0x2c -> +8, +4) suchen, entfernen, löschen.
// FUNCTION: STTA 0x494b10
int __cdecl list_remove_by_key_494b10(int key) {
    void* list = reinterpret_cast<void*>(at(at(global_5b7edc_get(), 0x2c), 8) + 4);
    void* n = list_first(list);
    while (n) {
        if (at<int>(n, 0x10) == key) {
            object_remove_and_timer_delete_494530(n);
            return list_delete(n);
        }
        n = list_next(list, n);
    }
    return 0;
}
RE_HOOK(0x494b10, list_remove_by_key_494b10, "53 56 57 e8 48 b4 05 00 8b 40 2c");

// Alle Knoten mit Bit 2 in +0x28 und +0x24 == key entfernen (nach jedem Löschen von vorn neu beginnen).
// FUNCTION: STTA 0x494c30
int __cdecl list_remove_all_by_owner_494c30(int key) {
    void* list = reinterpret_cast<void*>(at(at(global_5b7edc_get(), 0x2c), 8) + 4);
    void* n = list_first(list);
    while (n) {
        if ((at<uint8_t>(n, 0x28) & 4) && at<int>(n, 0x24) == key) {
            object_remove_and_timer_delete_494530(n);
            list_delete(n);
            n = list_first(list);
        } else {
            n = list_next(list, n);
        }
    }
    return 0;
}
RE_HOOK(0x494c30, list_remove_all_by_owner_494c30, "56 57 e8 29 b3 05 00 8b 40 2c");

// Eintrag aus dem Pool (g_5b3c0c) nehmen oder neu anlegen (0x3c Byte), füllen, an g_5b3c04 anhängen und +0x24 setzen.
// Flags in a3: 0x10/0x20/0x40/0x80 nehmen die Felder +0x1c/+0x20/+0x28/+0x2c aus den Globals statt aus a6..a9, Bit 1
// und Bit 2 bestimmen den Faktor in +0x24.
// FUNCTION: STTA 0x493ca0
void* __cdecl entry_create_493ca0(int a1, int a2, uint32_t a3, int a4, int a5, int a6, int a7, int a8, int a9,
                                  const int* a10) {
    void* e = list_take_first(&g_5b3c0c);
    if (!e) {
        e = heap_alloc(g_5b3c14, 0x3c);
        if (!e) return nullptr;
    }
    at<uint32_t>(e, 0x10) = a3;
    at<int>(e, 0x1c) = (a3 & 0x10) ? g_5b3bf4 : a6;
    at<int>(e, 0x20) = (at<uint8_t>(e, 0x10) & 0x20) ? g_5b3bf8 : a7;
    at<int>(e, 0x28) = (at<uint8_t>(e, 0x10) & 0x40) ? g_5b3bfc : a8;
    at<int>(e, 0x2c) = (at<uint8_t>(e, 0x10) & 0x80) ? g_5b3c00 : a9;
    at<int>(e, 0xc) = a1;
    at<int>(e, 0x14) = a4;
    at<int>(e, 0x18) = a5;
    at<int>(e, 0x30) = 0;
    if (a10) {
        at<int>(e, 0x34) = a10[0];
        at<int>(e, 0x38) = a10[1];
    } else {
        at<int>(e, 0x34) = 0;
        at<uint32_t>(e, 0x38) = 0xbf800000u;
    }
    at<int>(e, 8) = a2;
    list_push_back(&g_5b3c04, e);
    double range = g_float_one;
    if (a3 & 1) range = static_cast<double>(at<float>(e, 0x20)) - at<float>(e, 0x1c);
    if (a3 & 2) {
        const double a = at<float>(e, 0x28);
        const double b = at<float>(e, 0x2c);
        at<float>(e, 0x24) = static_cast<float>(static_cast<double>(g_float_one) / ((b * b - a * a) * range));
    } else {
        at<float>(e, 0x24) = static_cast<float>(static_cast<double>(g_float_one) / (g_float_one * range));
    }
    return e;
}
RE_HOOK(0x493ca0, entry_create_493ca0, "56 68 0c 3c 5b 00 e8 55 84 0a 00");

// Statuscode (-1 bis 0x10) für das Objekt mit Schlüssel key aus Slot-Flags, Eingabeabfrage 0x415 und Typfeldern.
// FUNCTION: STTA 0x496be0
int __cdecl status_code_by_key_496be0(int key) {
    const int h = global_5b7e90_field_94_4f0290();
    if (!h) return -1;
    void* slot = reinterpret_cast<void*>(slot_by_field40_164_4b03a0(reinterpret_cast<void*>(h), key));
    if (!slot) return -1;
    uint32_t f = at<uint32_t>(slot, 0x44);
    if (f & 8) return 0xe;
    if (f & 1) return -1;
    if (f & 2) {
        if (!(f & 0x40)) {
            f |= 0x40;
            at<uint32_t>(slot, 0x44) = f;
            void* n = list_find_5b7ed8_496e00(key);
            if (n) at<uint32_t>(n, 0x10) = 0x41f00000u;
        }
        f = at<uint32_t>(slot, 0x44);
        if (f & 0x20) return 0x10;
        return (f & 0x10) ? -1 : 0xf;
    }
    const int d = send_11a_49ad60(key);
    if (d && input_dispatch(at<int>(d, 0xcc), 0x415, 0, 0)) return 0xd;
    switch (at<int>(d, 0x1c)) {  // d == 0 liest wie im Original an Adresse 0x1c (Zugriffsverletzung)
        case 0x74:
        case 0x75:
            return 0xc;
        case 0x78:
        case 0x79:
            return 0xa;
        case 0x7c:
        case 0x7d:
            return 0xb;
        case 0x7e:
        case 0x7f:
        case 0x84:
            return 9;
        default:
            break;
    }
    switch (at<uint32_t>(slot, 0x54)) {
        case 0:
            return 8;
        case 1:
            return 7;
        case 2:
        case 3:
            return 6;
        case 4:
            return 4;
        case 5:
            return 3;
        case 6:
            return 2;
        case 7:
            return 1;
        case 8:
            return 0;
        default:
            return -1;
    }
}
RE_HOOK(0x496be0, status_code_by_key_496be0, "56 57 e8 a9 96 05 00 85 c0");

// Aus den Achsen +0x54 (a), +0x60 (b), +0x6c (c) wird eine Orthonormalbasis hergestellt: a x b normalisiert, sonst
// a x c, sonst Abbruch ("Flight vehicle case ...").
// FUNCTION: STTA 0x49bed0
int __cdecl orthonormalize_axes_49bed0(int unused, void* p) {
    (void)unused;
    const double a0 = at<float>(p, 0x54), a1 = at<float>(p, 0x58), a2 = at<float>(p, 0x5c);
    float n[3];
    n[0] = static_cast<float>(a1 * at<float>(p, 0x68) - static_cast<double>(at<float>(p, 0x64)) * a2);
    n[1] =
        static_cast<float>(static_cast<double>(at<float>(p, 0x60)) * a2 - static_cast<double>(at<float>(p, 0x68)) * a0);
    n[2] = static_cast<float>(static_cast<double>(at<float>(p, 0x64)) * a0 - a1 * at<float>(p, 0x60));
    if (vec3_normalize_53ca50(n) > static_cast<double>(g_volume_min)) {
        const double n0 = n[0], n1 = n[1], n2 = n[2];
        at<float>(p, 0x60) = static_cast<float>(n1 * a2 - n2 * a1);
        at<float>(p, 0x64) = static_cast<float>(n2 * a0 - n0 * a2);
        at<float>(p, 0x68) = static_cast<float>(n0 * a1 - n1 * a0);
        at<float>(p, 0x6c) = n[0];
        at<float>(p, 0x70) = n[1];
        at<float>(p, 0x74) = n[2];
        return at<int>(p, 0x74);
    }
    float m[3];
    m[0] =
        static_cast<float>(static_cast<double>(at<float>(p, 0x70)) * a2 - static_cast<double>(at<float>(p, 0x74)) * a1);
    m[1] =
        static_cast<float>(static_cast<double>(at<float>(p, 0x74)) * a0 - static_cast<double>(at<float>(p, 0x6c)) * a2);
    m[2] = static_cast<float>(a1 * at<float>(p, 0x6c) - static_cast<double>(at<float>(p, 0x70)) * a0);
    if (!(vec3_normalize_53ca50(m) > static_cast<double>(g_volume_min))) {
        bt_fatal(reinterpret_cast<const char*>(0x56ba18));
        return 0;
    }
    const double m0 = m[0], m1 = m[1], m2 = m[2];
    at<float>(p, 0x60) = m[0];
    at<float>(p, 0x64) = m[1];
    at<float>(p, 0x68) = m[2];
    at<float>(p, 0x6c) = static_cast<float>(m2 * a1 - m1 * a2);
    at<float>(p, 0x70) = static_cast<float>(m0 * a2 - m2 * a0);
    at<float>(p, 0x74) = static_cast<float>(m1 * a0 - m0 * a1);
    return at<int>(p, 0x64);
}
RE_HOOK(0x49bed0, orthonormalize_axes_49bed0, "83 ec 18 56 8b 74 24 24 57");

// ---- Funktionen bis 600 Byte (Paket w11_2, Bereich 0x49) ---------------------------------------------------------
namespace {
auto* const tess_node_recycle_53e5b0 = re::orig<int __cdecl(void*)>(0x53e5b0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const grid_object_cells_update_4a6ca0 = re::orig<void __cdecl(void*, void*)>(0x4a6ca0);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
int& g_5b4630 = re::global<int>(0x5b4630);
}  // namespace

// Knoten zurücksetzen (+0xc = -1, Anhang +0x30 freigeben, +8 = 0) und von seiner Liste in die Freiliste 0x5b3c0c
// umhängen.
// FUNCTION: STTA 0x493de0
int __cdecl node_recycle_to_pool_493de0(void* n) {
    at<int>(n, 0xc) = -1;
    tess_node_recycle_53e5b0(at<void*>(n, 0x30));
    at<int>(n, 0x30) = 0;
    at<int>(n, 8) = 0;
    list_remove(n);
    return list_push_back(&g_5b3c0c, n);
}
RE_HOOK(0x493de0, node_recycle_to_pool_493de0, "56 8b 74 24 08 8b 46 30");

// Alle Knoten der Liste l löschen, das Objekt in +8 (falls vorhanden) vorher freigeben. Die ersten zwei Argumente
// werden nicht gelesen.
// FUNCTION: STTA 0x492d90
int __cdecl list_free_objects_492d90(int, int, void* l) {
    void* n = list_first(l);
    while (n) {
        void* o = at<void*>(n, 8);
        if (o) spw_object_free_53f970(o);
        list_delete(n);
        n = list_first(l);
    }
    return 0;
}
RE_HOOK(0x492d90, list_free_objects_492d90, "56 57 8b 7c 24 14 57");

// Position (3 Wörter) in b+0x20 setzen, vorher Nachricht 0x13 an b+0xc8, danach Rasterzellen des Objekts neu eintragen.
// Ohne a, b oder pos: bt_fatal.
// FUNCTION: STTA 0x497c10
void __cdecl entity_position_set_497c10(void* a, void* b, const int* pos) {
    if (pos && a && b) {
        void* ctx = at<void*>(at<void*>(a, 0x2c), 8);
        const int d = at<int>(b, 0xc8);
        if (d) input_dispatch(d, 0x13, reinterpret_cast<int>(pos), 0);
        at<int>(b, 0x20) = pos[0];
        at<int>(b, 0x24) = pos[1];
        at<int>(b, 0x28) = pos[2];
        grid_object_cells_update_4a6ca0(at<void*>(ctx, 0x25c), b);
        return;
    }
    bt_fatal(reinterpret_cast<const char*>(0x56b724));
}
RE_HOOK(0x497c10, entity_position_set_497c10, "56 57 8b 7c 24 14 85 ff");

// Wie 0x497c10, zusätzlich mit Richtung dir als viertem Argument der Nachricht 0x13.
// FUNCTION: STTA 0x497c80
void __cdecl entity_position_dir_set_497c80(void* a, void* b, const int* pos, const int* dir) {
    if (a && b && pos && dir) {
        void* ctx = at<void*>(at<void*>(a, 0x2c), 8);
        const int d = at<int>(b, 0xc8);
        if (d) input_dispatch(d, 0x13, reinterpret_cast<int>(pos), reinterpret_cast<int>(dir));
        at<int>(b, 0x20) = pos[0];
        at<int>(b, 0x24) = pos[1];
        at<int>(b, 0x28) = pos[2];
        grid_object_cells_update_4a6ca0(at<void*>(ctx, 0x25c), b);
        return;
    }
    bt_fatal(reinterpret_cast<const char*>(0x56b744));
}
RE_HOOK(0x497c80, entity_position_dir_set_497c80, "8b 44 24 04 56 85 c0 57");

// Lenkung zum Ziel t (3 Floats): Betrag der Geschwindigkeit (+0x34) plus +0x40 * +0x18, auf +0x44 begrenzt; Richtung
// +0x54 dreht per 0x53c3e0 zum Ziel (nur wenn der Abstand > g_volume_min), neue Geschwindigkeit = Betrag * Richtung,
// danach 0x49bed0. Bitgleich als naked asm (x87).
// FUNCTION: STTA 0x49c040
__declspec(naked) void __cdecl unit_steer_velocity_49c040(int a, void* obj, float* target) {
    __asm {
        sub esp, 0x1c
        push esi
        mov esi, dword ptr [esp + 0x28]
        push ecx
        mov eax, dword ptr ds:[0x5b4640]
        fld dword ptr [esi + 0x3c]
        fld dword ptr [esi + 0x38]
        fld dword ptr [esi + 0x34]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        mov dword ptr [esp + 0x8], eax
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fld dword ptr [esi + 0x40]
        fmul dword ptr [esi + 0x18]
        add esp, 0x4
        faddp st(1), st
        fst dword ptr [esp + 0x28]
        fcomp dword ptr [esi + 0x44]
        fnstsw ax
        test ah, 0x41
        jnz L_0049c099
        mov ecx, dword ptr [esi + 0x44]
        mov dword ptr [esp + 0x28], ecx
L_0049c099:
        mov eax, dword ptr [esp + 0x2c]
        lea edx, [esp + 0x8]
        push edx
        fld dword ptr [eax]
        fsub dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x8]
        fsub dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x14]
        mov eax, 0x53ca50
        call eax
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x41
        jnz L_0049c10e
        fld dword ptr [esp + 0x4]
        fmul dword ptr [esi + 0x84]
        lea eax, [esp + 0x14]
        push edi
        push eax
        push ecx
        lea ecx, [esp + 0x14]
        lea edi, [esi + 0x54]
        fstp dword ptr [esp]
        push ecx
        push edi
        mov eax, 0x53c3e0
        call eax
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esp + 0x30]
        add esp, 0x10
        mov dword ptr [edi], edx
        mov dword ptr [edi + 0x4], eax
        mov dword ptr [edi + 0x8], ecx
        pop edi
L_0049c10e:
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esi + 0x54]
        mov edx, dword ptr [esp + 0x24]
        push esi
        push edx
        fstp dword ptr [esi + 0x34]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esi + 0x58]
        fstp dword ptr [esi + 0x38]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esi + 0x5c]
        fstp dword ptr [esi + 0x3c]
        mov eax, 0x49bed0
        call eax
        add esp, 0x8
        pop esi
        add esp, 0x1c
        ret
    }
}
RE_HOOK(0x49c040, unit_steer_velocity_49c040, "83 ec 1c 56 8b 74 24 28");

// Abstoßung von Nachbarn: alle Objekte in Reichweite (0x489410, höchstens 20) um obj, deren Abstand nicht 0 ist,
// schieben den Akkumulator acc (x, y) von sich weg; merkt das letzte in 0x5cee1c, liefert die Anzahl. Nachricht 0x30 an
// +0x14 kann ein Objekt überspringen. Bitgleich als naked asm (x87).
// FUNCTION: STTA 0x49ca20
__declspec(naked) int __cdecl steer_repel_accumulate_49ca20(void* obj, float* acc) {
    __asm {
        sub esp, 0x68
        lea ecx, [esp + 0x18]
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x74]
        push ecx
        push 0x14
        xor ebp, ebp
        mov edx, dword ptr [esi + 0x10]
        lea eax, [esi + 0x1c]
        push edx
        push eax
        mov eax, dword ptr ds:[0x5b466c]
        push eax
        mov eax, 0x489410
        call eax
        add esp, 0x14
        test eax, eax
        jbe L_0049cb22
        push ebx
        mov ebx, dword ptr [esp + 0x7c]
        push edi
        lea edi, [esp + 0x28]
        mov dword ptr [esp + 0x7c], eax
L_0049ca5e:
        mov ecx, dword ptr [esi + 0x8]
        mov eax, dword ptr [ecx + 0x14]
        test eax, eax
        jz L_0049ca7f
        mov edx, dword ptr [edi]
        push edx
        push esi
        push 0x30
        push eax
        mov eax, 0x5381c0
        call eax
        add esp, 0x10
        test eax, eax
        jnz L_0049cb06
L_0049ca7f:
        mov eax, dword ptr [edi]
        push ecx
        fld dword ptr [eax + 0x10]
        fsub dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x14]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x18]
        fsub dword ptr [esi + 0x24]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        faddp st(1), st
        fld st(1)
        fmul st, st(2)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fcom dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_0049cb04
        mov eax, dword ptr [edi]
        inc ebp
        fld st(0)
        fsub dword ptr [esi + 0x10]
        fsub dword ptr [eax + 0x1c]
        fmul dword ptr ds:[0x55c308]
        fdivrp st(1), st
        fld st(0)
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [ebx]
        fstp dword ptr [ebx]
        fadd dword ptr [ebx + 0x4]
        fstp dword ptr [ebx + 0x4]
        mov dword ptr ds:[0x5cee1c], eax
        jmp L_0049cb06
L_0049cb04:
        fstp st(0)
L_0049cb06:
        mov eax, dword ptr [esp + 0x7c]
        add edi, 0x4
        dec eax
        mov dword ptr [esp + 0x7c], eax
        jnz L_0049ca5e
        pop edi
        pop ebx
        mov eax, ebp
        pop esi
        pop ebp
        add esp, 0x68
        ret
L_0049cb22:
        mov eax, ebp
        pop esi
        pop ebp
        add esp, 0x68
        ret
    }
}
RE_HOOK(0x49ca20, steer_repel_accumulate_49ca20, "83 ec 68 8d 4c 24 18 55");

// Legt einen Klon (Tabellenvorlage 0x87) des Objekts a an: Felder aus dem Zustand von a in einen 19-Wörter-Block
// kopieren, 0x5379f0 aufrufen, Nachricht 0x15 (msg) senden und Geschwindigkeit/Orientierung (+0x34, +0x28) übernehmen.
// Liefert den Klon oder 0. Das fünfte Argument von 0x5379f0 ist im Original ein nicht gesetzter Stapelplatz, hier 0.
// FUNCTION: STTA 0x49e870
void* __cdecl object_clone_87_49e870(void* a, int msg) {
    uint8_t* st = at<uint8_t*>(at<uint8_t*>(a, 0x2c), 8);
    uint8_t* e = at<uint8_t*>(st, 0);
    int loc[19];
    loc[0] = at<int>(e, 0xc);
    loc[1] = at<int>(e, 0x1c);
    loc[2] = at<int>(e, 0x20);
    loc[3] = at<int>(e, 0x24);
    loc[4] = at<int>(e, 0x10);
    loc[5] = -1;
    loc[6] = at<int>(e, 0x40);
    loc[7] = at<int>(e, 0x44);
    loc[8] = at<int>(e, 0x4c);
    loc[9] = at<int>(e, 0x50);
    loc[10] = at<int>(e, 0x84);
    loc[11] = at<int>(e, 0x88);
    loc[12] = at<int>(e, 0x48);
    loc[13] = at<int>(e, 0x14);
    loc[14] = 0;
    loc[15] = 0;
    loc[16] = at<int>(e, 0x54);
    loc[17] = at<int>(e, 0x58);
    loc[18] = at<int>(e, 0x5c);
    void* obj = table_instance_new_5379f0(0x87, nullptr, 0, reinterpret_cast<int>(loc), 0);
    if (!obj) return nullptr;
    uint8_t* o2 = at<uint8_t*>(at<uint8_t*>(obj, 0x2c), 8);
    at<int>(at<uint8_t*>(o2, 0), 0x9c) = at<int>(at<uint8_t*>(st, 0), 0x9c);
    at<int>(o2, 0x28) = 0;
    at<int>(o2, 0x38) = at<int>(st, 0x38);
    input_dispatch(reinterpret_cast<int>(obj), 0x15, msg, 0);
    uint8_t* src = at<uint8_t*>(st, 0);
    uint8_t* dst = at<uint8_t*>(o2, 0);
    at<int>(dst, 0x34) = at<int>(src, 0x34);
    at<int>(dst, 0x38) = at<int>(src, 0x38);
    at<int>(dst, 0x3c) = at<int>(src, 0x3c);
    src = at<uint8_t*>(st, 0);
    dst = at<uint8_t*>(o2, 0);
    at<int>(dst, 0x28) = at<int>(src, 0x28);
    at<int>(dst, 0x2c) = at<int>(src, 0x2c);
    at<int>(dst, 0x30) = at<int>(src, 0x30);
    at<uint32_t>(at<uint8_t*>(o2, 0), 0x7c) |= 0x18;
    at<int>(o2, 0x58) = at<int>(st, 0x58);
    at<int>(o2, 0x24) = at<int>(st, 0x24);
    return obj;
}
RE_HOOK(0x49e870, object_clone_87_49e870, "83 ec 58 8b 44 24 5c 53");

// Sprite aus der Tabelle 0x56b198 (idx < 8, "sprites/effects/world_destin.ppm" und Nachbarn) laden, einen
// 0x2c-Byte-Eintrag anlegen (Handle von 0x539020, Position p2, Skalierung p3, Versatz p4, bei flag Bit 0 in +0x28) und
// in die Liste des Verwalters 0x5b7edc hängen. Liefert die laufende Nummer (+0x10) oder -1.
// FUNCTION: STTA 0x4948e0
int __cdecl world_icon_add_4948e0(uint32_t idx, const int* p2, const int* p3, const int* p4, int flag) {
    const int mgr = global_5b7edc_get();
    if (!mgr || idx >= 8) return -1;
    uint8_t* disp = static_cast<uint8_t*>(display_get());
    uint8_t* loader = at<uint8_t*>(at<uint8_t*>(disp, 0x74), 8);
    const char* name = reinterpret_cast<const char* const*>(0x56b198)[idx];
    int sprite = 0;
    using LoadFn = int(__cdecl*)(void*, const char*, int*, int);
    reinterpret_cast<LoadFn>(at<int>(loader, 0x7c))(display_get(), name, &sprite, 1);
    if (sprite == 0) {
        bt_log(reinterpret_cast<const char*>(0x56b320), name);
        return -1;
    }
    uint8_t* st = at<uint8_t*>(at<uint8_t*>(mgr, 0x2c), 8);
    uint8_t* node = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x2c));
    if (!node) {
        bt_log(reinterpret_cast<const char*>(0x56b2d0), name);
        return -1;
    }
    at<int>(node, 0x24) = -1;
    at<int>(node, 8) = sprite;
    at<int>(node, 0x10) = at<int>(st, 0);
    at<int>(st, 0) = at<int>(st, 0) + 1;
    const int one[2] = {0x3f800000, 0x3f800000};
    int pos[2];
    if (p2) {
        pos[0] = p2[0];
        pos[1] = p2[1];
    } else {
        pos[0] = 0;
        pos[1] = 0;
    }
    int scale[2];
    if (p3) {
        scale[0] = p3[0];
        scale[1] = p3[1];
    } else {
        scale[0] = 0x3f800000;
        scale[1] = 0x3f800000;
    }
    at<void*>(node, 0xc) =
        list_869d20_add_entry_539020(at<int>(node, 8), at<int>(node, 0x10) + 0xa00, pos, one, scale, scale, 0x3f800000);
    if (p4) {
        at<int>(node, 0x14) = p4[0];
        at<int>(node, 0x18) = p4[1];
        at<int>(node, 0x1c) = p4[2];
    } else {
        at<int>(node, 0x14) = 0;
        at<int>(node, 0x18) = 0;
        at<int>(node, 0x1c) = 0;
    }
    if (flag) at<uint32_t>(node, 0x28) |= 1;
    list_push_back(st + 4, node);
    return at<int>(node, 0x10);
}
RE_HOOK(0x4948e0, world_icon_add_4948e0, "83 ec 1c 53 56 57");

// Richtung h (2 Floats) auf Länge g_float_one bringen und als Vorwärtsachse +0x54/+0x58 setzen (+0x5c = 0), dazu die
// beiden anderen Achsen (+0x60 und +0x6c) bestimmen. Mit Bit 0 in +0x7c einfach (Seitenachse = (y, -x, 0), oben =
// (0,0,1)), sonst über die Methode +0x78 und zwei Kreuzprodukte mit Normalisierung. Bitgleich als naked asm (x87).
// FUNCTION: STTA 0x49c470
__declspec(naked) void __cdecl object_set_heading_49c470(void* obj, float* h) {
    __asm {
        sub esp, 0x24
        push esi
        mov esi, dword ptr [esp + 0x2c]
        push edi
        test byte ptr [esi + 0x7c], 0x1
        jz L_0049c52f
        mov edi, dword ptr [esp + 0x34]
        mov dword ptr [esi + 0x5c], 0x0
        push ecx
        fld dword ptr [edi + 0x4]
        fld dword ptr [edi]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fdivr dword ptr ds:[0x55c30c]
        mov dword ptr [esp + 0x38], 0x0
        lea eax, [esi + 0x6c]
        add esp, 0x4
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x10], 0x0
        add esi, 0x60
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0x3f800000
        fld st(0)
        fmul dword ptr [edi]
        fstp dword ptr [esi - 0xc]
        fmul dword ptr [edi + 0x4]
        fst dword ptr [esi - 0x8]
        pop edi
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x4]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esi - 0xc]
        mov ecx, dword ptr [esp + 0x4]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x8]
        mov edx, dword ptr [esp + 0x8]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esi], edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi + 0x8], ecx
        pop esi
        add esp, 0x24
        ret
L_0049c52f:
        push ebx
        mov ebx, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0x5c], 0x0
        push ecx
        fld dword ptr [ebx + 0x4]
        fld dword ptr [ebx]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fdivr dword ptr ds:[0x55c30c]
        lea edi, [esi + 0x54]
        lea edx, [esp + 0x28]
        push edx
        lea eax, [esi + 0x34]
        push edi
        lea ecx, [esi + 0x1c]
        push eax
        push ecx
        push esi
        fld st(0)
        fmul dword ptr [ebx]
        fstp dword ptr [edi]
        fmul dword ptr [ebx + 0x4]
        fstp dword ptr [esi + 0x58]
        call dword ptr [esi + 0x78]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esi + 0x58]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esi + 0x5c]
        lea edx, [esp + 0x24]
        push edx
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esi + 0x5c]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [edi]
        fsubp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [edi]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esi + 0x58]
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esi + 0x58]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esi + 0x5c]
        lea eax, [esp + 0x34]
        fsubp st(1), st
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esi + 0x5c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [edi]
        fsubp st(1), st
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [edi]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esi + 0x58]
        fsubp st(1), st
        fstp dword ptr [esp + 0x3c]
        push eax
        mov eax, 0x53ca50
        call eax
        mov edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x30]
        lea ecx, [esi + 0x6c]
        add esp, 0x20
        add esi, 0x60
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x14]
        pop ebx
        pop edi
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esi], eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [esi + 0x4], ecx
        fstp st(0)
        mov dword ptr [esi + 0x8], edx
        pop esi
        add esp, 0x24
        ret
    }
}
RE_HOOK(0x49c470, object_set_heading_49c470, "83 ec 24 56 8b 74 24 2c");

// Zeichnet für jeden Eintrag der Liste l+0x10 die Gitter (+0x20 Zeilen, +0x24 Spalten, Vertices in +0x18/+0x1c) über
// die Zeichnermethode +0xf0: Eckpunkt = Vorlage * Skalierung (+0x10) + Versatz (+0x28..), per 0x53c760 transformiert,
// Farbe grau aus 255 - (+0x10 * 255 / +0xc). Bitgleich als naked asm (x87, __ftol).
// FUNCTION: STTA 0x491120
__declspec(naked) void __cdecl effect_grids_draw_491120(void* obj, void* l) {
    __asm {
        sub esp, 0x9c
        mov eax, dword ptr [esp + 0xa0]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x8]
        push edi
        push 0x5cee40
        mov edx, dword ptr [ecx + 0x10]
        mov esi, dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x2c], esi
        mov eax, dword ptr [esi + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24], ecx
        mov eax, 0x53c8f0
        call eax
        mov edx, dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0x30], eax
        lea ebp, [edx + 0x10]
        push ebp
        mov dword ptr [esp + 0x2c], ebp
        mov eax, 0x53c140
        call eax
        mov edi, eax
        xor ebx, ebx
        add esp, 0x8
        cmp edi, ebx
        jz L_004912ef
L_00491179:
        fld dword ptr [edi + 0x10]
        fmul dword ptr ds:[0x55c314]
        fdiv dword ptr [edi + 0xc]
        mov eax, 0x54dd50
        call eax
        mov ecx, 0xff
        mov dword ptr [esp + 0x10], ebx
        sub ecx, eax
        mov eax, ecx
        or eax, 0xffffff00
        shl eax, 0x8
        or eax, ecx
        shl eax, 0x8
        or eax, ecx
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [edi + 0x20]
        cmp eax, ebx
        jbe L_004912db
        xor ebp, ebp
        mov dword ptr [esp + 0x18], ebp
L_004911bb:
        mov eax, dword ptr [edi + 0x24]
        mov dword ptr [esp + 0x14], ebx
        cmp eax, ebx
        jbe L_00491295
        lea esi, [esp + 0x48]
        add ebp, 0x14
L_004911d1:
        mov eax, dword ptr [edi + 0x1c]
        mov edx, dword ptr [edi + 0x18]
        lea ebx, [esi - 0x4]
        mov eax, dword ptr [eax + ebp*1]
        lea ecx, [eax + eax*8]
        mov eax, dword ptr [edx + ecx*4 + 0x1c]
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edx + ecx*4 + 0x20]
        mov dword ptr [esi + 0xc], ecx
        mov edx, dword ptr [edi + 0x1c]
        mov ecx, dword ptr [edi + 0x18]
        mov eax, dword ptr [edx + ebp*1]
        lea eax, [eax + eax*8]
        lea edx, [ecx + eax*4]
        mov eax, ebx
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        lea eax, [esp + 0x30]
        fld dword ptr [edi + 0x10]
        fmul dword ptr [ebx]
        push eax
        push ebx
        push ecx
        fstp dword ptr [ebx]
        fld dword ptr [edi + 0x10]
        fmul dword ptr [esi]
        fstp dword ptr [esi]
        fld dword ptr [edi + 0x10]
        fmul dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        fld dword ptr [ebx]
        fadd dword ptr [edi + 0x28]
        fstp dword ptr [ebx]
        fld dword ptr [esi]
        fadd dword ptr [edi + 0x2c]
        fstp dword ptr [esi]
        fld dword ptr [esi + 0x4]
        fadd dword ptr [edi + 0x30]
        fsub dword ptr ds:[0x55c34c]
        fstp dword ptr [esi + 0x4]
        mov eax, 0x53c760
        call eax
        mov edx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [ebx], edx
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [ebx + 0x4], eax
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [ebx + 0x8], ecx
        add esp, 0xc
        mov dword ptr [esi - 0x8], edx
        mov ecx, dword ptr [edi + 0x24]
        inc eax
        add ebp, 0x4
        add esi, 0x1c
        cmp eax, ecx
        mov dword ptr [esp + 0x14], eax
        jb L_004911d1
        mov ebp, dword ptr [esp + 0x18]
        mov esi, dword ptr [esp + 0x28]
        xor ebx, ebx
L_00491295:
        mov eax, dword ptr [edi + 0x1c]
        push -1
        add eax, ebp
        mov edx, dword ptr [eax]
        lea ecx, [eax + 0x4]
        mov eax, dword ptr [edi + 0x24]
        push ecx
        push edx
        mov edx, dword ptr [esp + 0x2c]
        push 0x1
        lea ecx, [esp + 0x4c]
        push eax
        push ecx
        push esi
        call dword ptr [edx + 0xf0]
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [edi + 0x20]
        add esp, 0x1c
        inc eax
        add ebp, 0x24
        cmp eax, ecx
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x18], ebp
        jb L_004911bb
        mov ebp, dword ptr [esp + 0x24]
L_004912db:
        push edi
        push ebp
        mov eax, 0x53bf90
        call eax
        mov edi, eax
        add esp, 0x8
        cmp edi, ebx
        jnz L_00491179
L_004912ef:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x9c
        ret
    }
}
RE_HOOK(0x491120, effect_grids_draw_491120, "81 ec 9c 00 00 00");

// Zeichnet ein Billboard-Rechteck (4 Eckpunkte, Zeichnermethode +0xd4) für den Eintrag e (+0x14 Position, +0xc Bild) in
// Bildschirmgröße um die Tiefe; nur wenn die Tiefe vor der Kamera liegt. Bitgleich als naked asm (x87, __ftol).
// FUNCTION: STTA 0x494570
__declspec(naked) void __cdecl icon_billboard_draw_494570(void* a, int unused, void* e) {
    __asm {
        sub esp, 0x94
        push esi
        push edi
        mov edi, dword ptr [esp + 0xa0]
        push 0x5cee40
        mov eax, dword ptr [edi + 0x54]
        mov esi, dword ptr [eax + 0x8]
        mov eax, 0x53c8f0
        call eax
        mov edx, dword ptr [esp + 0xac]
        lea ecx, [esp + 0x18]
        add edx, 0x14
        push ecx
        push edx
        push eax
        mov eax, 0x53c760
        call eax
        fld dword ptr [esi + 0x14]
        fchs
        fcomp dword ptr [esp + 0x2c]
        add esp, 0x10
        fnstsw ax
        test ah, 0x41
        jnz L_00494745
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esi + 0x14]
        mov esi, dword ptr [edi + 0x50]
        push ebx
        push ebp
        fchs
        fld st(0)
        fmul dword ptr [esi + 0x18]
        fstp dword ptr [esp + 0x18]
        fmul dword ptr [esi + 0x1c]
        fld dword ptr [esp + 0x1c]
        fdiv dword ptr [esp + 0x18]
        mov eax, 0x54dd50
        call eax
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x20]
        fdiv st(0), st(1)
        mov eax, 0x54dd50
        call eax
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x24]
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x30], eax
        lea eax, [esp + 0x38]
        mov edx, 0x4
        mov cl, 0xff
        fmul st, st(1)
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c568]
        mov edi, dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c3f0]
L_00494637:
        mov ebp, dword ptr [esp + 0x28]
        lea ebx, [eax + 0x4]
        add eax, 0x1c
        dec edx
        mov dword ptr [ebx], ebp
        mov ebp, dword ptr [esp + 0x30]
        mov dword ptr [ebx + 0x4], edi
        mov dword ptr [ebx + 0x8], ebp
        mov byte ptr [eax - 0x1c], cl
        mov byte ptr [eax - 0x1b], cl
        mov byte ptr [eax - 0x1a], cl
        mov byte ptr [eax - 0x19], cl
        jnz L_00494637
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0xb0]
        push -1
        push 0x0
        mov eax, dword ptr [ecx + 0xc]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x48]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esp + 0x18]
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x50], edx
        mov ecx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x54], ecx
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x64]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x64]
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x6c], edx
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x14]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fsub st(0), st(1)
        fstp dword ptr [esp + 0x80]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x10]
        fstp dword ptr [esp + 0x88]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x14]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x98]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esp + 0x9c]
        fadd st(0), st(1)
        fstp dword ptr [esp + 0x9c]
        fstp st(0)
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x10]
        fstp dword ptr [esp + 0xa4]
        mov ecx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0xa8], ecx
        mov edx, dword ptr [esi + 0x74]
        mov ecx, dword ptr [edx + 0x8]
        mov edx, dword ptr [eax + 0x8]
        push edx
        push 0x1
        lea eax, [esp + 0x44]
        push 0x4
        push eax
        push esi
        call dword ptr [ecx + 0xd4]
        add esp, 0x1c
        pop ebp
        pop ebx
L_00494745:
        pop edi
        pop esi
        add esp, 0x94
        ret
    }
}
RE_HOOK(0x494570, icon_billboard_draw_494570, "81 ec 94 00 00 00 56 57");

// Nachricht an einen Objektbaum: bei gesetztem Bit 0 in c+0x80 für p1 die Nachrichten 0x238 (nur Zustand +0x178 == 1),
// 0x213 (Flag 0x2000000), 0x214 (0x4000000, Antwort = neue Position nach +0x20 plus Rasterneueintrag) und 0x215
// (0x8000000) an +0xcc ausliefern, danach rekursiv über die Kinderlisten +0xd8, +0xd0, +0xe8 und +0xe0. Merkt p1 in
// 0x5b4630.
// FUNCTION: STTA 0x497d00
void __cdecl object_message_tree_497d00(uint8_t* p1, int p2, uint8_t* c) {
    if (!(at<uint8_t>(c, 0x80) & 1)) return;
    g_5b4630 = reinterpret_cast<int>(p1);
    int r = 0;
    const int ci = reinterpret_cast<int>(c);
    if (at<int>(p1, 0x178) == 1) {
        const int d = at<int>(p1, 0xcc);
        if (d) r = message_deliver(d, 0, 0x238, ci, p2);
    }
    if (at<uint32_t>(p1, 0x18) & 0x2000000) {
        const int d = at<int>(p1, 0xcc);
        if (!d) return;
        r = message_deliver(d, 0, 0x213, ci, p2);
    }
    if (r != 0) return;
    if (at<int>(p1, 0xcc)) {
        if (at<uint32_t>(p1, 0x18) & 0x4000000) {
            const int* pos = reinterpret_cast<const int*>(message_deliver(at<int>(p1, 0xcc), 0, 0x214, ci, p2));
            if (pos) {
                at<int>(p1, 0x20) = pos[0];
                at<int>(p1, 0x24) = pos[1];
                at<int>(p1, 0x28) = pos[2];
                grid_object_cells_update_4a6ca0(at<void*>(c, 0x25c), p1);
            }
        }
        if (at<uint32_t>(p1, 0x18) & 0x8000000) message_deliver(at<int>(p1, 0xcc), 0, 0x215, ci, p2);
    }
    const int lists[4] = {0xd8, 0xd0, 0xe8, 0xe0};
    for (int off : lists) {
        void* l = p1 + off;
        for (void* n = list_first(l); n; n = list_next(l, n))
            object_message_tree_497d00(static_cast<uint8_t*>(n), p2, c);
    }
}
RE_HOOK(0x497d00, object_message_tree_497d00, "53 55 56 8b 74 24 18");

namespace {
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 = re::orig<int __cdecl(uint32_t, ...)>(0x4a6e40);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
auto* const chain_140_move_front_8_4a6c40 = re::orig<int __cdecl(void*, void*)>(0x4a6c40);
}  // namespace

// Wie list_free_objects_492d90 für die Liste bei a+0x250.
// FUNCTION: STTA 0x492dd0
int __cdecl list_free_objects_at_250_492dd0(int a, int b) {
    return list_free_objects_492d90(a, b, reinterpret_cast<void*>(a + 0x250));
}
RE_HOOK(0x492dd0, list_free_objects_at_250_492dd0, "8b 44 24 04 8b 54 24 08");

// Rasterzellen-Besuch (grid_visit_cells_4a6e40) mit Rückruf 0x4900f0 für Objekt p: Rasterkopf global_5b7ff4, Ausdehnung
// p+0x30, Wert p+0x3c, Basis 0x400000, 200. Rückgabe wie das Original das Ergebnis des Besuchs.
// FUNCTION: STTA 0x4900c0
int __cdecl grid_visit_cells_at_30_4900c0(uint8_t* p) {
    return grid_visit_cells_4a6e40(0x4900f0, p, global_5b7ff4_get(), 0, p + 0x30, at<int>(p, 0x3c), 0x400000, 200);
}
RE_HOOK(0x4900c0, grid_visit_cells_at_30_4900c0, "56 8b 74 24 08 68 c8 00 00 00");

// Rasterzellen-Besuch mit Rückruf 0x495850, Ergebnisfeld (anfangs 0) als Benutzerwert, Werte 100.0f, 0x10000, 0x4000 (b
// und a dahinter). Rückgabe das Ergebnisfeld.
// FUNCTION: STTA 0x495810
int __cdecl grid_visit_cells_collect_495810(int a, int b) {
    int result = 0;
    grid_visit_cells_4a6e40(0x495850, &result, global_5b7ff4_get(), b, a, 0x42c80000, 0x10000, 0x4000);
    return result;
}
RE_HOOK(0x495810, grid_visit_cells_collect_495810, "51 8b 44 24 08 8b 4c 24 0c");

// Zwei Listen leeren: alle Knoten aus 0x5b3c04 an node_recycle_to_pool übergeben, die zehn Einträge der Tabelle
// 0x5b3194 zurücksetzen (soweit belegt), dann die Liste 0x5b3c0c freigeben. Rückgabe wie list_free_all.
// FUNCTION: STTA 0x493c10
int __cdecl pools_and_slots_clear_493c10() {
    for (void* n = list_take_first(&g_5b3c04); n; n = list_take_first(&g_5b3c04)) node_recycle_to_pool_493de0(n);
    for (uint32_t i = 0; i < 10; ++i) {
        if (slot_used_5b3194_493b40(i)) slot_reset_5b3194_493b10(static_cast<int>(i));
    }
    return list_free_all(&g_5b3c0c);
}
RE_HOOK(0x493c10, pools_and_slots_clear_493c10, "68 04 3c 5b 00 e8 e6 84 0a 00");

// Rasterzellen-Besuch mit Rückruf 0x497ac0 für Objekt b (Welt a): Benutzerwert ist ein Vierer (b, c, out, 0), danach
// *out = viertes Feld. Rückgabe das vierte Feld.
// FUNCTION: STTA 0x497a60
int __cdecl grid_visit_cells_497a60(int a, int b, int c, int* out) {
    int local[4] = {b, c, reinterpret_cast<int>(out), 0};
    grid_visit_cells_4a6e40(0x497ac0, local, at<int>(a, 0x25c), b, b + 0x20, at<int>(b, 0x88), at<int>(b, 0x38),
                            at<int>(b, 0x3c));
    *reinterpret_cast<int*>(local[2]) = local[3];
    return local[3];
}
RE_HOOK(0x497a60, grid_visit_cells_497a60, "83 ec 10 8b 44 24 20 8b 4c 24 1c");

// Ausrichtung des Objekts o aus seiner Geschwindigkeit (+0x34) ableiten: normieren, bei Länge ungleich 0
// object_set_heading.
// FUNCTION: STTA 0x49c650
void __cdecl object_heading_from_velocity_49c650(uint8_t* o) {
    float heading[3];
    const float len = vec3_normalize_to_53cac0(reinterpret_cast<const float*>(o + 0x34), heading);
    if (len < g_volume_min || len > g_volume_min) object_set_heading_49c470(o, heading);
}
RE_HOOK(0x49c650, object_heading_from_velocity_49c650, "83 ec 0c 8d 44 24 00 56");

// Bewegungsbefehl c auf Objekt o anwenden: Bit 0 Position (+0x1c) += c+4, Bit 2 object_set_heading mit c+0x10, Bit 1
// Geschwindigkeit (+0x34) = c[0x1c] * Richtung (+0x54).
// FUNCTION: STTA 0x49cfd0
void __cdecl object_apply_motion_command_49cfd0(uint8_t* o, uint8_t* c) {
    const uint8_t flags = c[0];
    if (flags & 1) {
        at<float>(o, 0x1c) = at<float>(c, 4) + at<float>(o, 0x1c);
        at<float>(o, 0x20) = at<float>(c, 8) + at<float>(o, 0x20);
        at<float>(o, 0x24) = at<float>(c, 0xc) + at<float>(o, 0x24);
    }
    if (flags & 4) object_set_heading_49c470(o, reinterpret_cast<float*>(c + 0x10));
    if (flags & 2) {
        at<float>(o, 0x34) = at<float>(c, 0x1c) * at<float>(o, 0x54);
        at<float>(o, 0x38) = at<float>(c, 0x1c) * at<float>(o, 0x58);
        at<float>(o, 0x3c) = at<float>(c, 0x1c) * at<float>(o, 0x5c);
    }
}
RE_HOOK(0x49cfd0, object_apply_motion_command_49cfd0, "56 8b 74 24 08 57 8b 7c 24 10");

// Objekt o auf das Ziel t (3 Float) zusteuern: Richtung zum Ziel (bei Bit 0 in +0x7c ohne z) normieren, mit der
// Ausrichtung
// (+0x54) per 0x53c3e0 um einen Betrag (0x5cee10 * +0x84) drehen, Geschwindigkeit (+0x34) auf den Wert zwischen +0x44
// und 0 (Beschleunigung +0x40 * +0x18 * 0x5cee10) anpassen und als Betrag mal Richtung speichern. x87 bitgleich, 1:1
// aus dem Maschinencode. Zweck aus dem Rechenmuster geschlossen, nicht belegt.
// FUNCTION: STTA 0x49c720
__declspec(naked) void __cdecl object_steer_toward_49c720(void*, const float*) {
    __asm {
        sub esp, 0x1c
        mov eax, ds:[0x5cee10]
        push esi
        mov esi, [esp + 0x24]
        mov [esp + 4], eax
        mov eax, [esp + 0x28]
        fld dword ptr [eax]
        fsub dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 8]
        fld dword ptr [eax + 4]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [eax + 8]
        fsub dword ptr [esi + 0x24]
        test byte ptr [esi + 0x7c], 1
        fstp dword ptr [esp + 0x10]
        jz L_760
        mov dword ptr [esp + 0x10], 0
    L_760:
        lea ecx, [esp + 8]
        push ecx
        mov eax, 0x53ca50
        call eax
        fstp st(0)
        fld dword ptr [esp + 8]
        fmul dword ptr [esi + 0x84]
        add esp, 4
        lea edx, [esp + 0x14]
        lea eax, [esp + 8]
        push edx
        push ecx
        lea ecx, [esi + 0x54]
        fstp dword ptr [esp]
        push eax
        push ecx
        mov eax, 0x53c3e0
        call eax
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x18]
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x3c]
        fld dword ptr [esi + 0x38]
        fld dword ptr [esi + 0x34]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fstp dword ptr [esp + 0x38]
        mov edx, [esp + 0x38]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        push edx
        mov eax, 0x53c9f0
        call eax
        fld dword ptr [esp + 0x38]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x14
        fnstsw ax
        test ah, 0x41
        jnz L_821
        fcom dword ptr [esi + 0x44]
        fld dword ptr [esi + 0x40]
        fmul dword ptr [esi + 0x18]
        fnstsw ax
        fmul dword ptr [esp + 4]
        test ah, 1
        jz L_80e
        faddp st(1), st(0)
        fcom dword ptr [esi + 0x44]
        fnstsw ax
        test ah, 0x41
        jnz L_850
        fstp st(0)
        fld dword ptr [esi + 0x44]
        jmp L_850
    L_80e:
        fsubp st(1), st(0)
        fcom dword ptr [esi + 0x44]
        fnstsw ax
        test ah, 1
        jz L_850
        fstp st(0)
        fld dword ptr [esi + 0x44]
        jmp L_850
    L_821:
        fld dword ptr [esi + 0x40]
        fmul dword ptr [esi + 0x18]
        fmul dword ptr [esp + 4]
        fsubp st(1), st(0)
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_850
        lea eax, [esp + 0x14]
        push eax
        push esi
        fstp st(0)
        mov eax, 0x49c470
        call eax
        fld dword ptr ds:[0x55c324]
        add esp, 8
    L_850:
        fld st(0)
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esi + 0x34]
        fld st(0)
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esi + 0x38]
        fld dword ptr [esp + 0x1c]
        fmul st(0), st(1)
        fstp dword ptr [esi + 0x3c]
        pop esi
        fstp st(0)
        add esp, 0x1c
        ret
    }
}
RE_HOOK(0x49c720, object_steer_toward_49c720, "83 ec 1c a1 10 ee 5c 00 56");

// Objekt p abbauen: Nachricht 0x217 an die Ziele der vier Kinderlisten (+0xd8, +0xd0, +0xe8, +0xe0), p aus seiner Liste
// lösen, Zusatzliste +0x44 in die Welt umhängen, Nachricht 2 an +0xc8 und +0xcc, die Kinder rekursiv abbauen und p in
// die Freiliste der Welt (+4) hängen (+0x1c = 0xd6). Das letzte Argument der Nachrichten und im Fall leerer Listen das
// vorletzte sind im Original unbeschriebene Stapelplätze, hier 0.
// FUNCTION: STTA 0x4999e0
void __cdecl object_destroy_4999e0(uint8_t* p) {
    uint8_t* const g = reinterpret_cast<uint8_t*>(send_122_49ab00());
    chain_140_move_front_8_4a6c40(at<void*>(g, 0x25c), p);
    if (!p || !g) return;
    const int junk = 0;
    int last = 0;
    static const int offs[4] = {0xd8, 0xd0, 0xe8, 0xe0};
    for (int off : offs) {
        for (void* n = list_first(p + off); n && at<int>(n, 0xcc); n = list_next(p + off, n)) {
            message_deliver(at<int>(n, 0xcc), 0, 0x217, reinterpret_cast<int>(n), junk);
            last = reinterpret_cast<int>(n);
        }
    }
    list_remove(p);
    at<int>(p, 0xf8) = 0;
    list_move_all_1c_4973d0(g, p + 0x44);
    dispatch_12a_pop_until_49ae30(p);
    if (const int d = at<int>(p, 0xc8)) {
        message_deliver(d, 0, 2, last, junk);
        at<int>(p, 0xc8) = 0;
    }
    if (const int d = at<int>(p, 0xcc)) {
        message_deliver(d, 0, 2, last, junk);
        at<int>(p, 0xcc) = 0;
    }
    for (int off : offs) {
        while (void* n = list_first(p + off)) object_destroy_4999e0(static_cast<uint8_t*>(n));
    }
    list_remove(p);
    list_push_back(g + 4, p);
    at<int>(p, 0x1c) = 0xd6;
}
RE_HOOK(0x4999e0, object_destroy_4999e0, "83 ec 10 53 56 57 e8 15 11 00 00");

// ---- Welle 14, Paket w14_4 (Adressen 0x49xxxx): Dateizeilen, PLParser-Zeilen, Pfade, Zeitgeber
// ----------------------------
#include <cstring>

namespace {
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_fscanf = re::orig<int __cdecl(void*, const char*, ...)>(0x54e84a);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const fn_54e4e8 = re::orig<int __cdecl(void*)>(0x54e4e8);
auto* const crt_ungetc_54e860 = re::orig<int __cdecl(int, void*)>(0x54e860);
auto* const crt_isctype_54e73f = re::orig<int __cdecl(int, int)>(0x54e73f);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f28_addr = re::orig<int __cdecl()>(0x4f00d0);
auto* const obj_flag1_copy_3c_to_40_4a42d0 = re::orig<int __cdecl(void*)>(0x4a42d0);
auto* const visit_matching_nodes_4a7090 = re::orig<void __cdecl(void*, void*, int, int)>(0x4a7090);
auto* const color_approach_544dd0 = re::orig<int __cdecl(void*, float, int, const void*, const void*)>(0x544dd0);
auto* const list_append_all_at30_48aef0 = re::orig<void* __cdecl(void*, void*)>(0x48aef0);
auto* const fn_48b3c0 = re::orig<int __cdecl(int, int, int, int, void*, int, int, int*, int)>(0x48b3c0);
auto* const fn_49ed70 = re::orig<int __cdecl(void*)>(0x49ed70);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, int)>(0x545d20);
auto* const lists_init_43fe40 = re::orig<int __cdecl(void*)>(0x43fe40);
auto* const fn_4421c0 = re::orig<int __cdecl(void*)>(0x4421c0);
auto* const fn_443890 = re::orig<int __cdecl(void*)>(0x443890);
auto* const fn_444590 = re::orig<int __cdecl(void*)>(0x444590);
auto* const fn_445840 = re::orig<int __cdecl(void*)>(0x445840);
auto* const list_defaults_init_446930 = re::orig<int __cdecl(void*)>(0x446930);
auto* const fn_450890 = re::orig<int __cdecl(void*)>(0x450890);
auto* const fn_449e10 = re::orig<int __cdecl(void*)>(0x449e10);
auto* const fn_44f5c0 = re::orig<int __cdecl(void*)>(0x44f5c0);
auto* const fn_44a1b0 = re::orig<int __cdecl(void*)>(0x44a1b0);
auto* const fn_44b1d0 = re::orig<int __cdecl(void*)>(0x44b1d0);
auto* const fn_447cb0 = re::orig<int __cdecl(void*)>(0x447cb0);
auto* const fn_44c730 = re::orig<int __cdecl(void*)>(0x44c730);
auto* const list_defaults_init_44d890 = re::orig<int __cdecl(void*)>(0x44d890);
auto* const lists_init_448bd0 = re::orig<int __cdecl(void*)>(0x448bd0);

uint8_t*& g_spw_types = re::global<uint8_t*>(0x869d24);
int& g_5b1ecc = re::global<int>(0x5b1ecc);
int& g_5b318c = re::global<int>(0x5b318c);
uint32_t& g_5b3be4 = re::global<uint32_t>(0x5b3be4);
uint32_t& g_5b3be8 = re::global<uint32_t>(0x5b3be8);
float& g_5b3bec = re::global<float>(0x5b3bec);
float& g_float_55c318 = re::global<float>(0x55c318);
int& g_mb_cur_max_5ad9ec = re::global<int>(0x5ad9ec);
uint8_t*& g_lead_table_5ad7e0 = re::global<uint8_t*>(0x5ad7e0);  // 2 Byte je Zeichen, Bit 3 im ersten Byte: Leerraum

const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}

// Leerraum-Test der Exe-CRT (isspace): bei Mehrbyte-Zeichensatz über 0x54e73f, sonst über die Zeichentabelle.
bool is_space_char(int c) {
    if (g_mb_cur_max_5ad9ec > 1) return crt_isctype_54e73f(c, 8) != 0;
    return (g_lead_table_5ad7e0[c * 2] & 8) != 0;
}
}  // namespace

void __cdecl fn_490dc0(int a, void* p);                      // Nachbau weiter unten (0x490dc0)
int __cdecl fn_49f560(void* e);                              // Nachbau weiter unten (0x49f560, Welle 18)
int __cdecl fn_493e20(int g, void* e, int pos, float* dir);  // Nachbau am Dateiende (0x493e20)

// Gerufen von 0x49b770-Pfaden: Pfad der Pow-Datei zu einem Einheitentyp (Format 0x56b980) in den statischen Puffer
// 0x5b4520 schreiben.
// FUNCTION: STTA 0x49b850
char* __cdecl pow_path_by_unit_type_49b850(int type, const char* b, const char* c) {
    const int entry = unit_type_entry(type);
    char* const buf = reinterpret_cast<char*>(0x5b4520);
    crt_sprintf(buf, str_at(0x56b980), str_at(0x56b974), at(entry, 8), b, c);
    return buf;
}
RE_HOOK(0x49b850, pow_path_by_unit_type_49b850, "8b 44 24 04 50 e8 16 ff ff ff");

// Wie 0x49b850, Format 0x56b960 mit Bit-Tabelleneintrag (0x49b7d0) und laufender Nummer (+0x18 des Typeintrags aus
// global_5b7b3c, plus 1); Puffer 0x5b441c.
// FUNCTION: STTA 0x49b7f0
char* __cdecl pow_path_numbered_49b7f0(int type, uint32_t bit, const char* c, const void* d) {
    const int g = global_5b7b3c_get();
    const int row = g + type * 0x9c;
    const int entry = unit_type_entry(type);
    const int bits = bit_table_entry_49b7d0(bit);
    char* const buf = reinterpret_cast<char*>(0x5b441c);
    crt_sprintf(buf, str_at(0x56b960), str_at(0x56b974), bits, at(entry, 8), at(row, 0x18) + 1, c, d);
    return buf;
}
RE_HOOK(0x49b7f0, pow_path_numbered_49b7f0, "56 57 e8 d9 50 01 00 8b 4c 24 0c");

// Knoten der Liste global_5b7ff4 mit dem Rückruf 0x49c440 besuchen (Paar a, b als Rückrufdaten), c ist das Objekt.
// FUNCTION: STTA 0x49c400
void __cdecl visit_global_5b7ff4_nodes_49c400(int a, int b, int c) {
    const int grid = global_5b7ff4_get();
    if (!grid) return;
    int data[2] = {a, b};
    visit_matching_nodes_4a7090(reinterpret_cast<void*>(0x49c440), data, grid, c);
}
RE_HOOK(0x49c400, visit_global_5b7ff4_nodes_49c400, "83 ec 08 e8 68 3f 05 00");

// Leerraum (10, 9, 32, 13) in einer CRT-Datei überspringen, das erste andere Zeichen zurückstellen; nichts bei
// gesetztem EOF-Bit (0x10).
// FUNCTION: STTA 0x495e00
int __cdecl file_skip_whitespace_495e00(void* f) {
    if (at<uint8_t>(f, 0xc) & 0x10) return 0;
    for (;;) {
        const int c = fn_54e4e8(f);
        if (c != 10 && c != 9 && c != 0x20 && c != 0xd) return crt_ungetc_54e860(c, f);
        if (at<uint8_t>(f, 0xc) & 0x10) return c;
    }
}
RE_HOOK(0x495e00, file_skip_whitespace_495e00, "56 8b 74 24 08 f6 46 0c 10");

// Zeile aus einer CRT-Datei in buf lesen (Ende bei '\n' oder EOF, höchstens size - 1 Zeichen, Rest verworfen). 0 bei
// EOF vor dem ersten Zeichen.
// FUNCTION: STTA 0x497ef0
int __cdecl file_read_line_497ef0(void* f, char* buf, int size) {
    int n = 0;
    int c = fn_54e4e8(f);
    if (c == -1) {
        buf[0] = 0;
        return 0;
    }
    do {
        if (c == 10) break;
        if (n != size - 1) {
            buf[n] = static_cast<char>(c);
            ++n;
        }
        c = fn_54e4e8(f);
    } while (c != -1);
    buf[n] = 0;
    return 1;
}
RE_HOOK(0x497ef0, file_read_line_497ef0, "56 57 8b 7c 24 0c 33 f6 57");

// Zeitgeber in self+0x258 ersetzen: vorhandenen löschen (bei notify vorher 0x492dd0), bei mode 1 oder 2 neuen mit 500
// ms für target eintragen.
// FUNCTION: STTA 0x492270
int __cdecl timer_258_replace_492270(int self, int target, int mode, int notify) {
    if (at(self, 0x258)) {
        if (notify) list_free_objects_at_250_492dd0(self, target);
        timer_delete(reinterpret_cast<void*>(at(self, 0x258)));
    }
    if (mode == 1 || mode == 2) {
        const int t = reinterpret_cast<int>(timer_ms_add_e0_537530(target, 500, nullptr, 1));
        at(self, 0x258) = t;
        return t;
    }
    at(self, 0x258) = 0;
    return 0;
}
RE_HOOK(0x492270, timer_258_replace_492270, "56 8b 74 24 08 57 8b 7c 24 10");

// Ist timer der Zeitgeber +0x258: ihn mit 0x492270 (mode 0, notify 1) entfernen, dann das Objekt in 0x5b318c freigeben
// (0x4a42d0).
// FUNCTION: STTA 0x4922e0
int __cdecl timer_expire_4922e0(int self, int target, int timer) {
    int r = self;
    if (timer == at(self, 0x258)) {
        timer_258_replace_492270(self, target, 0, 1);
        r = g_5b318c;
        if (r) {
            r = obj_flag1_copy_3c_to_40_4a42d0(reinterpret_cast<void*>(r));
            g_5b318c = 0;
        }
    }
    return r;
}
RE_HOOK(0x4922e0, timer_expire_4922e0, "8b 44 24 04 8b 4c 24 0c 3b 88 58 02 00 00");

// In der Liste den Eintrag suchen, dessen Gegenknoten (+0xc oder +0x10 der Kante) das Feld +8 == key hat und Bit 1 in
// +0xc frei lässt; 0x49f560 darauf.
// FUNCTION: STTA 0x49ec20
int __cdecl list_find_by_field8_call_49ec20(void* list, int key) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        void* const e = at<void*>(n, 8);
        void* x = at<void*>(e, 0xc);
        if (x == list) x = at<void*>(e, 0x10);
        if (!(at<uint8_t>(x, 0xc) & 1) && at(x, 8) == key) return fn_49f560(x);
    }
    return 0;
}
RE_HOOK(0x49ec20, list_find_by_field8_call_49ec20, "56 8b 74 24 08 57 56 e8 14 d5 09 00");

// Wie 0x49ec20, aber ohne die Bit-Bedingung beim Suchen; bei record jeden Treffer in die Tabelle 0x5b4720 (Stride 0x20,
// Zähler 0x5b46d0) eintragen, dann nur bei freiem Bit 1 in +0xc 0x49ed70 darauf.
// FUNCTION: STTA 0x49ec80
int __cdecl list_find_by_field8_record_49ec80(void* list, int key, int record) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        void* const e = at<void*>(n, 8);
        void* x = at<void*>(e, 0xc);
        if (x == list) x = at<void*>(e, 0x10);
        if (at(x, 8) == key) {
            if (record) {
                const int i = x7_g_5b46d0;
                *reinterpret_cast<void**>(0x5b4720 + i * 0x20) = x;
                x7_g_5b46d0 = i + 1;
            }
            if (!(at<uint8_t>(x, 0xc) & 1)) return fn_49ed70(x);
        }
    }
    return 0;
}
RE_HOOK(0x49ec80, list_find_by_field8_record_49ec80, "53 55 56 8b 74 24 10 57 56 e8 b2 d4 09 00");

// Zeit seit dem letzten Aufruf (frame_seconds_avg) auf +0x44 (bei Bit 2 in +8) und +0x40 aufaddieren; +0x44 über +0x14:
// 0x490dc0, +0x44 = 0. Rückgabe 1, wenn +0x40 größer als +0x18 ist. Zwischensummen wie im x87 (ungerundet) mit double
// gerechnet.
// FUNCTION: STTA 0x490d30
int __cdecl timer_accumulate_490d30(int a, void* p) {
    const float dt = frame_seconds_avg();
    if (at<uint8_t>(p, 8) & 2) {
        const double s = static_cast<double>(dt) + static_cast<double>(at<float>(p, 0x44));
        at<float>(p, 0x44) = static_cast<float>(s);
        if (s > static_cast<double>(at<float>(p, 0x14))) {
            fn_490dc0(a, p);
            at<float>(p, 0x44) = 0.0f;
        }
    }
    const double s = static_cast<double>(dt) + static_cast<double>(at<float>(p, 0x40));
    at<float>(p, 0x40) = static_cast<float>(s);
    return s > static_cast<double>(at<float>(p, 0x18)) ? 1 : 0;
}
RE_HOOK(0x490d30, timer_accumulate_490d30, "51 56 e8 d9 31 0a 00 8b 74 24 10");

// Flags +0xc um 0x62000000 ergänzen und für jedes Kind (Stride 0x4c ab +0xe4, Anzahl aus der Art-Tabelle g_spw_types)
// 0x544dd0 (mit Kopie vom Elternteil), dann rekursiv.
// FUNCTION: STTA 0x496fe0
void __cdecl obj_set_flags_62_recursive_496fe0(void* o) {
    at<uint32_t>(o, 0xc) |= 0x62000000;
    uint8_t* const list = at<uint8_t*>(g_spw_types, at(o, 0x14) * 0x60 + 0x28);
    const uint32_t n = at<uint32_t>(list, 0);
    uint32_t off = 0;
    for (uint32_t i = 0; i < n; ++i, off += 0x4c) {
        if (at<void*>(at<uint8_t*>(o, 0xe4), off + 0x44)) {
            color_approach_544dd0(at<void*>(at<uint8_t*>(o, 0xe4), off + 0x44), 0.0f, 1, nullptr, nullptr);
            obj_set_flags_62_recursive_496fe0(at<void*>(at<uint8_t*>(o, 0xe4), off + 0x44));
        }
    }
}
RE_HOOK(0x496fe0, obj_set_flags_62_recursive_496fe0, "53 8b 5c 24 08 56 8b 73 0c");

// Objekt aus +0xcc (0x216) angleichen: 0x544dd0 mit Schritt 10.0, Farbe aus +0xc8 (0x26, nur wenn flag und global
// 0x5b1ecc == 0) und Zusatz global_5b7f28 + 0x28, danach 0x496fe0.
// FUNCTION: STTA 0x497250
void __cdecl obj_fade_497250(void* o, int flag) {
    if (g_5b1ecc) flag = 0;
    const int target = input_dispatch(at(o, 0xcc), 0x216, 0, 0);
    const int c8 = at(o, 0xc8);
    if (!c8 || !target) return;
    int color = 0;
    if (flag) color = input_dispatch(c8, 0x26, 0, 0);
    const int g = global_5b7f28_addr();
    const int add = g ? g + 0x28 : 0;
    color_approach_544dd0(reinterpret_cast<void*>(target), 10.0f, 0, reinterpret_cast<const void*>(color),
                          reinterpret_cast<const void*>(add));
    obj_set_flags_62_recursive_496fe0(reinterpret_cast<void*>(target));
}
RE_HOOK(0x497250, obj_fade_497250, "a1 cc 1e 5b 00 53 56 57 85 c0 74 04");

// Pow-Datei (Pfad path) in den Eintrag node laden (0x545d20 mit display_get, Index nach node+8); bei Erfolg Felder
// +0x18 bis +0x24 aus dem Objekt der Art (g_spw_types, +0xe0/+0xe4/+0xb4/+0xb8), sonst +0x20/+0x24 = 0.
// FUNCTION: STTA 0x491080
int __cdecl shockwave_pow_load_491080(const char* path, void* node) {
    int* const idx = &at<int>(node, 8);
    if (!file_load_dispatch_wrapper_545d20(path, display_get(), idx, 0x3f800000)) {
        at(node, 0x20) = 0;
        at(node, 0x24) = 0;
        return 0;
    }
    uint8_t* const t = at<uint8_t*>(at<uint8_t*>(g_spw_types, *idx * 0x60 + 0x28), 0xc);
    at(node, 0x18) = at(t, 0xe0);
    at(node, 0x1c) = at(t, 0xe4);
    at(node, 0x20) = at(t, 0xb4);
    at(node, 0x24) = at(t, 0xb8);
    return 1;
}
RE_HOOK(0x491080, shockwave_pow_load_491080, "56 8b 74 24 0c 57 68 00 00 80 3f");

// Stoßwelle (Pow 0x56ae54 oder bei Bit 0x20 in src+8 Rauchwelle 0x56ae70) anlegen: Knoten aus der Freiliste owner+0x18
// oder neu (0x34 Byte), laden, Zeit scale * src+0x38, +0x14 aus src+0x3c, Ort pos nach +0x28, in die Liste owner+0x10.
// Ohne Laderfolg Knoten freigeben.
// FUNCTION: STTA 0x490fd0
int __cdecl shockwave_spawn_490fd0(void* owner, void* src, float scale, const int* pos) {
    void* node = list_take_first(static_cast<uint8_t*>(owner) + 0x18);
    if (!node) {
        node = heap_alloc(g_main_heap, 0x34);
        if (!node) return 0;
    }
    const char* const path = (at<uint8_t>(src, 8) & 0x20) ? str_at(0x56ae70) : str_at(0x56ae54);
    if (!shockwave_pow_load_491080(path, node)) return heap_free(node);
    at(node, 0x10) = 0;
    at<float>(node, 0xc) = scale * at<float>(src, 0x38);
    at(node, 0x14) = at(src, 0x3c);
    at(node, 0x28) = pos[0];
    at(node, 0x2c) = pos[1];
    at(node, 0x30) = pos[2];
    return list_push_back(static_cast<uint8_t*>(owner) + 0x10, node);
}
RE_HOOK(0x490fd0, shockwave_spawn_490fd0, "53 8b 5c 24 08 56 57 8d 43 18");

// Knotenliste self+0x18 an das Eigentum (+0xc, +0x2c) zurückgeben, danach über 0x48b3c0 mit den Arten p2/p3 neu
// aufbauen; bei Erfolg Ort aus p5 nach +0xc, Bit 7 in +0x7c des Eigentümers löschen, Rückgabe 1.
// FUNCTION: STTA 0x49cef0
int __cdecl node_list_rebuild_49cef0(int* self, int p2, int p3, int p4, int* p5) {
    if (self[8]) {
        list_append_all_at30_48aef0(reinterpret_cast<void*>(at(at(self[0], 0xc), 0x2c)), self + 6);
        self[8] = 0;
    }
    self[1] = 0;
    if (p2 && p3) {
        const int h = self[0];
        const int c = at(h, 0xc);
        if (fn_48b3c0(at(c, 0x28), at(c, 0x2c), p2, p3, self + 6, self[0xe], p4, p5, at(h, 0x10))) {
            if (p5) {
                self[3] = p5[0];
                self[4] = p5[1];
                self[5] = p5[2];
            }
            self[8] = 1;
            self[1] = 1;
            at<uint8_t>(h, 0x7c) &= 0x7f;
            return 1;
        }
    }
    return 0;
}
RE_HOOK(0x49cef0, node_list_rebuild_49cef0, "53 56 8b 74 24 0c 57 8b 46 20");

// Für jeden Knoten der Liste 0x5b3c04, der nicht schon Bit 0x800 und 0x1000 hat: alten Kern (+0x30) freigeben, bei Bit
// 0x8000 in +0xc des Eigentümers oder Bit 0x400 neu über 0x493e20 bauen (Richtung aus 0x5b3be4/8, z = 1 / 0x5b3bec),
// Bit 0x1000 setzen.
// FUNCTION: STTA 0x4943b0
int __cdecl light_nodes_refresh_4943b0(int a) {
    const int g = global_5b7f14_get();
    float dir[3];
    std::memcpy(&dir[0], &g_5b3be4, 4);
    std::memcpy(&dir[1], &g_5b3be8, 4);
    dir[2] = 0.0f;
    vec3_normalize_53ca50(dir);
    dir[2] = static_cast<float>(static_cast<double>(g_float_one) / static_cast<double>(g_5b3bec));
    for (void* n = list_first(&g_5b3c04); n; n = list_next(&g_5b3c04, n)) {
        const uint32_t f = at<uint32_t>(n, 0x10);
        if ((f & 0x800) && (f & 0x1000)) continue;
        if (at(n, 0x30)) {
            tess_node_recycle_53e5b0(at<void*>(n, 0x30));
            at(n, 0x30) = 0;
        }
        if ((at<uint32_t>(at<void*>(n, 8), 0xc) & 0x8000) || (at<uint32_t>(n, 0x10) & 0x400))
            at(n, 0x30) = fn_493e20(g, n, a, dir);
        at<uint32_t>(n, 0x10) |= 0x1000;
    }
    return 0;
}
RE_HOOK(0x4943b0, light_nodes_refresh_4943b0, "83 ec 0c 56 57 e8 c6 bc 05 00");

// Sechzehn Listengruppen bei self+0xb4 bis +0x21c (Stride 0x18) mit den jeweiligen Init-Funktionen leeren; Rückgabe der
// letzten.
// FUNCTION: STTA 0x49b150
int __cdecl lists_init_all_49b150(uint8_t* self) {
    lists_init_43fe40(self + 0xb4);
    fn_4421c0(self + 0xcc);
    fn_443890(self + 0xe4);
    fn_444590(self + 0xfc);
    fn_445840(self + 0x114);
    list_defaults_init_446930(self + 0x12c);
    fn_450890(self + 0x144);
    fn_449e10(self + 0x15c);
    fn_44f5c0(self + 0x174);
    fn_44a1b0(self + 0x18c);
    fn_44b1d0(self + 0x1a4);
    fn_447cb0(self + 0x1bc);
    fn_44c730(self + 0x1d4);
    list_defaults_init_44d890(self + 0x1ec);
    lists_init_448bd0(self + 0x204);
    return lists_init_448bd0(self + 0x21c);
}
RE_HOOK(0x49b150, lists_init_all_49b150, "56 8b 74 24 08 8d 86 b4 00 00 00");

// Nächstes Wort aus s (Leerraum trennt, Anführungszeichen fassen Leerraum ein): Wort in s abschließen, *out =
// Wortanfang (hinter dem öffnenden Anführungszeichen), Rückgabe hinter das Wortende oder 0 (kein Wort,
// Anführungszeichen offen, oder Ende erreicht).
// FUNCTION: STTA 0x492f40
char* __cdecl string_next_token_492f40(char* s, int* out) {
    const int len = static_cast<int>(std::strlen(s));
    bool in_quote = false;
    bool started = false;
    int i = 0;
    *out = 0;
    if (len > 0) {
        do {
            const int c = static_cast<signed char>(s[i]);
            if (in_quote) {
                if (c == '"') {
                    in_quote = false;
                    break;
                }
            } else if (is_space_char(c)) {
                if (started) break;
            } else if (!started) {
                started = true;
                if (c == '"') {
                    in_quote = true;
                    *out = reinterpret_cast<int>(s + i + 1);
                } else {
                    *out = reinterpret_cast<int>(s + i);
                }
            }
            ++i;
        } while (i < len);
    }
    s[i] = 0;
    if (in_quote || !started) {
        *out = 0;
        return nullptr;
    }
    if (i != len) return s + i + 1;
    return nullptr;
}
RE_HOOK(0x492f40, string_next_token_492f40, "83 ec 08 8b 54 24 0c 53 55 56 57");

// PLParser-Zeile "Schlüssel=Wert": bis zum '=' den Schlüssel mit der Tabelle 0x56aef8 (21 Paare Name/Wert) vergleichen.
// out[0] = Wert, out[1] = Zeiger hinter '='. Rückgabe 1 (auch ohne '=': out[0] = -1, ebenso bei Leerraum nach dem
// Schlüssel), 0 bei unbekanntem Schlüssel.
// FUNCTION: STTA 0x492e40
int __cdecl plparse_keyword_492e40(char* s, int* out) {
    const int len = static_cast<int>(std::strlen(s));
    bool started = false;
    for (int i = 0; i < len; ++i) {
        if (is_space_char(static_cast<signed char>(s[i]))) {
            if (started) {
                *out = -1;
                return 1;
            }
        } else {
            started = true;
        }
        if (s[i] == '=') {
            s[i] = 0;
            for (uint32_t e = 0x56aef8; e < 0x56afa0; e += 8) {
                if (strcmpi_crt(s, *reinterpret_cast<const char* const*>(e)) == 0) {
                    out[0] = *reinterpret_cast<const int*>(e + 4);
                    out[1] = reinterpret_cast<int>(s + i + 1);
                    return 1;
                }
            }
            return 0;
        }
    }
    *out = -1;
    return 1;
}
RE_HOOK(0x492e40, plparse_keyword_492e40, "51 53 8b 5c 24 0c 55 56 57 8b fb");

// PLParser: Zeilen ab a+0x114 lesen; Befehl 0x14 mit einem Wert f (0 < f < 0x55c318) merkt sich f (der letzte gültige
// zählt) und multipliziert am Ende b+0x84 damit. Bei unbekanntem Befehl Meldung (Format 0x56b06c mit Zeile, a+0xc,
// b+0x10, b+0x1c) und Abbruch der Schleife.
// FUNCTION: STTA 0x493570
void __cdecl plparse_scale_493570(int a, int b) {
    bool found = false;
    float scale = 1.0f;
    char buf[0x100];
    char* line = read_line_492df0(at<char*>(a, 0x114), buf, 0x100);
    if (!line) return;
    do {
        int cmd[2];
        if (plparse_keyword_492e40(buf, cmd) != 1) {
            bt_log(str_at(0x56b06c), buf, a + 0xc, at(b, 0x10), at(b, 0x1c));
            break;
        }
        if (cmd[0] != -1 && cmd[0] == 0x14) {
            int tok = 0;
            string_next_token_492f40(reinterpret_cast<char*>(cmd[1]), &tok);
            if (tok) {
                crt_sscanf_54d6d9(reinterpret_cast<const char*>(tok), str_at(0x569208), &scale);
                if (scale > g_volume_min && scale < g_float_55c318) found = true;
            }
        }
        line = read_line_492df0(line, buf, 0x100);
    } while (line);
    if (found) at<float>(b, 0x84) = scale * at<float>(b, 0x84);
}
RE_HOOK(0x493570, plparse_scale_493570, "81 ec 10 01 00 00 53 55 8b ac 24 1c 01 00 00");

// Datei units/ST_WeaponMods.txt lesen: 48 Zeilen zu 51 Gleitkommawerten ab 0x5cb020, dann je 214 Werte ab 0x5cd9c0 und
// ab 0x5cd660 (nach jedem Wert Leerraum überspringen, auch vor dem zweiten und dritten Abschnitt). 1 bei Erfolg, 0 bei
// Fehler oder fehlender Datei.
// FUNCTION: STTA 0x495d00
int __cdecl weapon_mods_load_495d00() {
    void* const f = crt_fopen(str_at(0x56b4c8), str_at(0x560a78));
    if (!f) return 0;
    int r = 0;
    for (uint32_t row = 0x5cb020; row < 0x5cd660; row += 0xcc) {
        uint32_t p = row;
        for (uint32_t n = 0; n < 0x33; ++n, p += 4) {
            r = crt_fscanf(f, str_at(0x569208), reinterpret_cast<void*>(p));
            file_skip_whitespace_495e00(f);
            if (r != 1) {
                crt_fclose(f);
                return 0;
            }
        }
    }
    file_skip_whitespace_495e00(f);
    for (uint32_t p = 0x5cd9c0; p < 0x5cdd18; p += 4) {
        r = crt_fscanf(f, str_at(0x5610d4), reinterpret_cast<void*>(p));
        file_skip_whitespace_495e00(f);
        if (r != 1) {
            crt_fclose(f);
            return 0;
        }
    }
    file_skip_whitespace_495e00(f);
    for (uint32_t p = 0x5cd660; p < 0x5cd9b8; p += 4) {
        r = crt_fscanf(f, str_at(0x5610d4), reinterpret_cast<void*>(p));
        file_skip_whitespace_495e00(f);
        if (r != 1) {
            crt_fclose(f);
            return 0;
        }
    }
    crt_fclose(f);
    return r;
}
RE_HOOK(0x495d00, weapon_mods_load_495d00, "51 53 55 56 57 68 78 0a 56 00 68 c8 b4 56 00");

// ---- Paket w15_4
namespace {
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const float*, float, float, int, const void*, uint32_t)>(0x538f00);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_atan2 = re::orig<float __cdecl(float, float)>(0x53c590);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, void*, int)>(0x5400b0);
auto* const spw_field_flags_or_540350 = re::orig<int __cdecl(void*, uint32_t, uint32_t)>(0x540350);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const quat_from_vectors_fallback_53c220 =
    re::orig<void __cdecl(const float*, const float*, const float*, float*)>(0x53c220);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const fn_54e534 = re::orig<int __cdecl(void*, int, int, void*)>(0x54e534);  // qsort
auto* const trace_point_move_4a0350 = re::orig<int __cdecl(int, int, void*, int, const float*, float*)>(0x4a0350);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
const float& g_float_55c370 = re::global<const float>(0x55c370);
const float& g_float_55c33c = re::global<const float>(0x55c33c);
const float& g_float_55c338 = re::global<const float>(0x55c338);
const float& g_const_55c32c = re::global<const float>(0x55c32c);
const float& g_float_55c798 = re::global<const float>(0x55c798);  // pi/360
}  // namespace

// Effekt eines Auslösers p (Bitmaske +0xc wählt bis zu 6 Effekttypen aus a+0x28): einen Eintrag an +0x24 mit Größe
// +0x1c in die Liste 0x538f00 hängen (bei Bit 3 in +8 Farbe +0x30), bei Bit 2 in +8 weitere +0x10 - 1 Einträge mit
// zufälliger Größe und Versatz (+0x20), je Typ zufällig gewählt. Bei Bits 5/6 in +8 jeweils Druckwelle 0x490fd0.
// FUNCTION: STTA 0x490dc0
void __cdecl fn_490dc0(int a, void* p) {
    uint8_t* const src = static_cast<uint8_t*>(p);
    uint32_t idx[6];
    uint32_t count = 0;
    uint32_t bits = at<uint32_t>(src, 0xc);
    for (uint32_t i = 0; i < 6; ++i, bits >>= 1) {
        if (bits & 1) idx[count++] = i;
    }
    if (!count) return;
    uint32_t flags = 0x180888;
    const void* col = nullptr;
    if (src[8] & 8) {
        col = src + 0x30;
        flags = 0x180a88;
    }
    float v[7] = {at<float>(src, 0x24), at<float>(src, 0x28), at<float>(src, 0x2c), 0.0f, 0.0f, 0.0f, 1.0f};
    const uint32_t first = count > 1 ? idx[static_cast<uint32_t>(crt_rand_54e0bf()) % count] : idx[0];
    const float size = at<float>(src, 0x1c);
    list_d0_add_entry_538f00(global_5b7f14_get(), at<int>(a, static_cast<int>(0x28 + first * 4)), v, size, size,
                             at<int>(src, 0x34), col, flags);
    if (src[8] & 0x60)
        shockwave_spawn_490fd0(reinterpret_cast<void*>(a), src, 1.0f, reinterpret_cast<const int*>(src + 0x24));
    if (!(src[8] & 4)) return;
    for (uint32_t k = 1; k < at<uint32_t>(src, 0x10); ++k) {
        const uint32_t pick = idx[static_cast<uint32_t>(crt_rand_54e0bf()) % count];
        const float scale = static_cast<float>(crt_rand_54e0bf() % 60) * g_float_55c370 + g_float_55c33c;
        const float sz = scale * at<float>(src, 0x1c);
        float off = static_cast<float>(crt_rand_54e0bf() % 90) * g_float_55c370;
        off = off + g_float_55c33c;
        off = off - x7_const_55c308;
        off = off * at<float>(src, 0x20);
        v[0] = off + at<float>(src, 0x24);
        v[1] = off + at<float>(src, 0x28);
        v[2] = off + at<float>(src, 0x2c);
        list_d0_add_entry_538f00(global_5b7f14_get(), at<int>(a, static_cast<int>(0x28 + pick * 4)), v, sz, sz,
                                 at<int>(src, 0x34), col, flags);
        if (src[8] & 0x60)
            shockwave_spawn_490fd0(reinterpret_cast<void*>(a), src, scale, reinterpret_cast<const int*>(v));
    }
}
RE_HOOK(0x490dc0, fn_490dc0, "83 ec 44 53 55 56 8b 74 24 58");

// Fassexplosion: Eintrag (0x14 Byte) anlegen, Objekt "Export/Pows/DrumExplode.pow" an pos (z minus g_const_55c32c) mit
// zufälliger Drehung um z (halber Winkel 0..359 * pi/360) erzeugen, Feld 0 Bit 3; brennend: +0xc = 2.5, +8 = 1 und Bit
// 25 im Objekt. In die Liste owner+0x20 hängen. Rückgabe 1, 0 ohne Speicher oder Objekt.
// FUNCTION: STTA 0x491300
int __cdecl drum_explode_spawn_491300(uint8_t* owner, const float* pos, int burning) {
    uint8_t* const e = static_cast<uint8_t*>(heap_alloc(g_main_heap, 0x14));
    if (!e) return 0;
    float v[8] = {};
    v[0] = pos[0];
    v[1] = pos[1];
    v[2] = pos[2] - g_const_55c32c;
    const float ang = static_cast<float>(crt_rand_54e0bf() % 360) * g_float_55c798;
    v[3] = 0.0f;
    v[4] = 0.0f;
    v[5] = fpu_sin(ang);
    v[6] = fpu_cos(ang);
    v[7] = 0.5f;
    int h = 0;
    file_load_dispatch_wrapper_545d20(str_at(0x56ae38), display_get(), &h, 0x3f000000);
    void* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, v, 0);
    at<void*>(e, 0x10) = obj;
    if (!obj) {
        heap_free(e);
        return 0;
    }
    spw_field_flags_or_540350(obj, 0, 8);
    at<int>(e, 8) = 0;
    if (burning) {
        at<uint32_t>(e, 0xc) = 0x40200000;
        at<int>(e, 8) = 1;
        at<uint32_t>(at<uint8_t*>(e, 0x10), 0xc) |= 0x2000000;
    }
    list_push_back(owner + 0x20, e);
    return 1;
}
RE_HOOK(0x491300, drum_explode_spawn_491300, "a1 3c 9d 86 00 83 ec 24 56");

// Formation des Progs name (Nachricht 0x12f an to) auf die Einheiten der Gruppe (0x11b, Bit 23 in +0x18, höchstens 24)
// anwenden: Anführer (+0x10 == leader_key oder größtes +0x58) nach vorn und an pos setzen, übrige sortieren (qsort
// 0x492370), Formationsplätze (prog+0x48) mit der Drehung facing in Welt umrechnen, Ziel per 0x4a0350 (sonst Anführer +
// Versatz), Nachricht 0x24b an jede Einheit, höchstens prog+0x68 viele. Rückgabe 1, 0 ohne passende Einheit.
// FUNCTION: STTA 0x492390
int __cdecl formation_apply_492390(int /*unbenutzt*/, int to, int name, int leader_key, const float* pos,
                                   const float* facing) {
    uint8_t* const prog = reinterpret_cast<uint8_t*>(input_dispatch(to, 0x12f, name, 0));
    if (!prog) return 1;
    uint8_t* const group = reinterpret_cast<uint8_t*>(input_dispatch(to, 0x11b, 0, 0));
    void* const list = group + 0xc;
    uint8_t* units[24];
    uint32_t n = 0;
    void* e = list_first(list);
    if (!e) return 0;
    do {
        if (n >= 0x18) break;
        if (at<uint32_t>(e, 0x18) & 0x800000) units[n++] = static_cast<uint8_t*>(e);
        e = list_next(list, e);
    } while (e);
    if (!n) return 0;
    uint8_t* lead = units[0];
    for (uint32_t i = 0; i < n; ++i) {
        uint8_t* const u = units[i];
        if (at<int>(u, 0x10) == leader_key || at<int>(u, 0x58) > at<int>(lead, 0x58)) {
            units[i] = lead;
            lead = u;
            units[0] = lead;
        }
    }
    const float fallback[3] = {0.0f, 0.0f, 1.0f};
    float quat[4];
    float mat[16];
    quat_from_vectors_fallback_53c220(at<float*>(prog, 0x48), facing, fallback, quat);
    quat_to_matrix4_53cb90(mat, quat);
    std::memcpy(units[0] + 0x20, pos, 12);
    if (n > 1) fn_54e534(&units[1], static_cast<int>(n - 1), 4, reinterpret_cast<void*>(0x492370));
    for (uint32_t i = 0; i < n; ++i) {
        if (i == at<uint32_t>(prog, 0x68)) return 1;
        float pa[3];
        float pb[3];
        float pc[3];
        matrix_transform_vec3_53c7d0(mat, reinterpret_cast<float*>(at<uint8_t*>(prog, 0x48) + i * 0x20), pa);
        matrix_transform_vec3_53c7d0(mat, reinterpret_cast<float*>(at<uint8_t*>(prog, 0x48) + i * 0x20 + 0xc), pb);
        uint8_t* const head = units[0];
        const int key = at<int>(at<uint8_t*>(head, 0xc4), 0x10);
        const int r = input_dispatch(at<int>(head, 0xc8), 0x21, 0, 0);
        if (!trace_point_move_4a0350(global_5b7f14_get(), r, head + 0x20, key, pb, pc)) {
            pc[0] = pb[0] + at<float>(units[0], 0x20);
            pc[1] = pb[1] + at<float>(units[0], 0x24);
            pc[2] = pb[2] + at<float>(units[0], 0x28);
        }
        message_deliver(at<int>(units[i], 0xcc), 0, 0x24b, reinterpret_cast<int>(pc), reinterpret_cast<int>(pa));
    }
    return 1;
}
RE_HOOK(0x492390, formation_apply_492390, "81 ec e4 00 00 00");

// Nachrichten der Symbolliste (Daten in obj+0x2c, +8): 1 anlegen (Liste, Knoten 0x491fa0, Bit 0), 2 alle Einträge
// entfernen und Knoten freigeben, 6 Eintrag mit +0x20 == a3 lösen (0x494b10), 16 Billboards der Einträge mit Bit 0
// zeichnen. Danach immer 0x538140, dessen Ergebnis die Rückgabe ist. Original mit Sprungtabelle 0x4948b0/0x4948c4.
// FUNCTION: STTA 0x494750
int __cdecl icon_list_message_494750(uint8_t* obj, int a1, int msg, int a3, int a4) {
    uint8_t* const d = at<uint8_t*>(at<uint8_t*>(obj, 0x2c), 8);
    switch (msg) {
        case 1:
            fill_bytes_backward_5455a0(d, 0, 0x14);
            list_init(d + 4);
            at<void*>(d, 0xc) = node_acquire_491fa0(reinterpret_cast<void*>(global_5b7f1c_get()),
                                                    reinterpret_cast<int>(obj), nullptr, 0, 1);
            at<uint32_t>(d, 0x10) |= 1;
            break;
        case 2: {
            void* const list = d + 4;
            for (void* e = list_first(list); e; e = list_next(list, e)) object_remove_and_timer_delete_494530(e);
            list_free_all(list);
            node_release_492030(at<void*>(d, 0xc));
            break;
        }
        case 6:
            for (void* e = list_first(d + 4); e; e = list_next(d + 4, e)) {
                if (at<int>(e, 0x20) == a3) {
                    at<int>(e, 0x20) = 0;
                    at<uint32_t>(e, 0x28) &= 0xfffffffd;
                    list_remove_by_key_494b10(at<int>(e, 0x10));
                    break;
                }
            }
            break;
        case 0x10:
            if (d[0x10] & 1) {
                const int g = global_5b7e94_get();
                for (void* e = list_first(d + 4); e; e = list_next(d + 4, e)) {
                    if (at<uint8_t>(e, 0x28) & 1)
                        icon_billboard_draw_494570(reinterpret_cast<void*>(g), reinterpret_cast<int>(d), e);
                }
            }
            break;
        default:
            break;
    }
    return message_on_2_release_notify_538140(obj, a1, msg, a3, a4);
}
RE_HOOK(0x494750, icon_list_message_494750, "53 8b 4c 24 10 55 56 57");

// Gebäude einer Einheit p erzeugen (bei Bit 1 in +0x10): Modell aus der Namenstabelle 0x58d840 (Typ +0x1c von p[0])
// laden, Objekt an +0x28 anlegen (p[1]), Eintrag in p[0]+0x30, Objektbits 6, 9 und 27; bei Bit 5 in +0x10 Werte
// +0x128..+0x134 des Objekts auf 0x4f7feff1 und nach p+0x44, +0x54 = 100, +0x40 = 0. Ohne Objekt Protokoll und Bit 1
// löschen.
// FUNCTION: STTA 0x495500
void __cdecl feature_unit_create_495500(int* p) {
    p[1] = 0;
    if (!(p[4] & 2)) return;
    const char* const* const names = reinterpret_cast<const char* const*>(0x58d840);
    int h = 0;
    file_load_dispatch_wrapper_545d20(names[at<int>(p[0], 0x1c)], display_get(), &h, 0x3f800000);
    float v[8] = {at<float>(p, 0x28), at<float>(p, 0x2c), at<float>(p, 0x30), 0.0f, 0.0f, 0.0f, 1.0f, 1.0f};
    p[1] = reinterpret_cast<int>(dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, v, 0));
    if (!p[1]) {
        bt_log(str_at(0x56b360), names[at<int>(p[0], 0x1c)]);
        p[4] &= ~2;
        return;
    }
    uint8_t* const e = static_cast<uint8_t*>(list_take_first_14_497330(reinterpret_cast<void*>(send_122_49ab00())));
    if (e) {
        at<int>(e, 8) = p[1];
        list_push_back(reinterpret_cast<uint8_t*>(p[0]) + 0x30, e);
    }
    at<uint32_t>(p[1], 0xc) |= 0x200;
    at<uint32_t>(p[1], 0xc) |= 0x40;
    at<uint32_t>(p[1], 0xc) |= 0x8000000;
    if (p[4] & 0x20) {
        p[0x15] = 0x42c80000;
        p[0x10] = 0;
        for (int off = 0x128; off < 0x138; off += 4) {
            at<uint32_t>(p[1], off) = 0x4f7feff1;
            at<uint32_t>(p, off - 0xe4) = at<uint32_t>(p[1], off);
        }
    }
}
RE_HOOK(0x495500, feature_unit_create_495500, "83 ec 20 56 8b 74 24 28");

// Bauteil einer Einheit p erzeugen (bei Bit 4 in +0x10): Modell aus der Tabelle 0x58e5a0 laden (Protokoll), mit p[2] um
// z nach -atan2(+0x34, +0x38) gedreht, Objekt an +0x28 nach +0x64 und +0x68, Eintrag vorn in p[0]+0x30, Objektbit 27,
// Feld 0 auf 0 und bei Erfolg Feldeinträge 0x5405b0 (Funktion 0x53f5d0). Ohne Objekt Protokoll und Bit 1 löschen.
// FUNCTION: STTA 0x495660
void __cdecl feature_component_create_495660(int* p) {
    p[0x19] = 0;
    p[0x1a] = 0;
    if (!(p[4] & 0x10)) return;
    const char* const* const names = reinterpret_cast<const char* const*>(0x58e5a0);
    int h = 0;
    file_load_dispatch_wrapper_545d20(names[at<int>(p[0], 0x1c)], display_get(), &h, 0x3f800000);
    bt_log(str_at(0x56b3e0), names[at<int>(p[0], 0x1c)]);
    float v[8];
    v[3] = 0.0f;
    v[4] = 0.0f;
    if (p[2]) {
        const float ang = (fpu_atan2(-at<float>(p, 0x34), at<float>(p, 0x38)) + g_float_55c338) * x7_const_55c308;
        v[5] = fpu_sin(ang);
        v[6] = fpu_cos(ang);
    } else {
        v[5] = 0.0f;
        v[6] = 1.0f;
    }
    v[7] = 1.0f;
    v[0] = at<float>(p, 0x28);
    v[1] = at<float>(p, 0x2c);
    v[2] = at<float>(p, 0x30);
    p[0x19] = reinterpret_cast<int>(dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, v, 0));
    if (!p[0x19]) {
        bt_log(str_at(0x56b3a0), names[at<int>(p[0], 0x1c)]);
        p[4] &= ~2;
        return;
    }
    uint8_t* const e = static_cast<uint8_t*>(list_take_first_14_497330(reinterpret_cast<void*>(send_122_49ab00())));
    if (e) {
        at<int>(e, 8) = p[0x19];
        list_push_front(reinterpret_cast<uint8_t*>(p[0]) + 0x30, e);
    }
    const int obj = p[0x19];
    p[0x1a] = obj;
    at<uint32_t>(obj, 0xc) |= 0x8000000;
    if (spw_field_set_float_scaled_5402d0(reinterpret_cast<void*>(p[0x19]), 0, 0.0f)) {
        spw_entries_set_fields_flags_5405b0(reinterpret_cast<void*>(p[0x19]), 0, 0xffffffff, 0x53f5d0, 0, 1,
                                            0x3f800000);
    }
}
RE_HOOK(0x495660, feature_component_create_495660, "83 ec 24 56 8b 74 24 2c");

// ---- Welle 16, Paket w16_4 (Adressen 0x49xxxx): Formation anlegen, Einheiten-Attribute laden, Route vorausschauend
// ------------
namespace {
auto* const crt_strstr_54d710 = re::orig<char* __cdecl(const char*, const char*)>(0x54d710);
auto* const list_last_48ae80 = re::orig<void* __cdecl(void*)>(0x48ae80);
auto* const list_next_48aea0 = re::orig<void* __cdecl(void*, void*)>(0x48aea0);
auto* const object_steer_arrive_49c880 = re::orig<int __cdecl(void*, const float*, float)>(0x49c880);
auto* const object_follow_route_49d030 = re::orig<int __cdecl(int*, int, void*)>(0x49d030);
auto* const nearest_edge_point_488a30 =
    re::orig<int __cdecl(void*, void*, void*, const float*, const float*, float, float*, float*)>(0x488a30);

// Ende einer Route (0x49d180): Abstand Objekt route[0] (+0x1c) zum Ziel route+0xc (0x49cfa0) mindestens +0x50: Ankunft
// über 0x49c880 mit Bremsweg +0x48. Sonst Nachricht 0x17 an unit und, falls unit+0x14 gesetzt, 0x2c (route[0]) dorthin.
int route_arrive_or_report(int* route, int unit) {
    const float* const target = reinterpret_cast<const float*>(route + 3);
    const float d2 = dist2_sq_49cfa0(reinterpret_cast<const float*>(route[0] + 0x1c), target);
    uint8_t* const o = reinterpret_cast<uint8_t*>(route[0]);
    const float r = at<float>(o, 0x50);
    if (d2 >= r * r) return object_steer_arrive_49c880(o, target, at<float>(o, 0x48));
    input_dispatch(unit, 0x17, 0, 0);
    if (!at<int>(unit, 0x14)) return 0;
    return input_dispatch(at<int>(unit, 0x14), 0x2c, route[0], 0);
}
}  // namespace

// Nachbau weiter unten (0x49fc60, Welle 18).
int __cdecl fn_49fc60(void*, int, int, int, void*, void*, void*, void*, void*, int*, int);

// Formation aus der Auswahl sel (Nachricht 0x132, bis 24 Einheiten): Mittelpunkt ist die Einheit mit +0x10 == leader,
// sonst der Schnitt aller Orte (+0x20). Je Einheit Versatz zum Mittelpunkt an target anlegen, Zielpunkt über 0x4a0350
// prüfen (sonst target), Nachricht 0x1e und Zustellung a5 mit dem Zielpunkt, dann Markierungsobjekt über 0x5400b0
// (Vorlage mgr+0x248, wenn der Punkt in x und y genau getroffen wurde, sonst mgr+0x24c) in die Liste mgr+0x250.
// Rückgabe wie EAX im Original.
// FUNCTION: STTA 0x492a40
int __cdecl unitman_formation_create_492a40(int* mgr, int sel, const float* target, int leader, int a5) {
    int units[24];
    const uint32_t count = static_cast<uint32_t>(input_dispatch(sel, 0x132, reinterpret_cast<int>(units), 0x18));
    if (count == 0) return 0;
    if (!target) return static_cast<int>(count);
    timer_258_replace_492270(reinterpret_cast<int>(mgr), sel, 2, 1);
    float c[3] = {0.0f, 0.0f, 0.0f};
    uint32_t i = 0;
    for (; i < count; ++i) {
        const int u = units[i];
        if (at<int>(u, 0x10) == leader) {
            for (int k = 0; k < 3; ++k) at<uint32_t>(c, 4 * k) = at<uint32_t>(u, 0x20 + 4 * k);
            break;
        }
        c[0] = c[0] + at<float>(u, 0x20);
        c[1] = c[1] + at<float>(u, 0x24);
        c[2] = c[2] + at<float>(u, 0x28);
    }
    if (count == i) {
        const float inv = g_float_one / static_cast<float>(count);
        c[0] = inv * c[0];
        c[1] = inv * c[1];
        c[2] = inv * c[2];
    }
    for (uint32_t k = 0; k < count; ++k) {
        const int u = units[k];
        const float d[3] = {at<float>(u, 0x20) - c[0], at<float>(u, 0x24) - c[1], at<float>(u, 0x28) - c[2]};
        float hit[3];
        const int r = input_dispatch(at<int>(units[0], 0xc8), 0x21, 0, 0);
        const int world = global_5b7f14_get();
        if (!trace_point_move_4a0350(world, r, const_cast<float*>(target), at<int>(at<int>(u, 0xc4), 0x10), d, hit)) {
            for (int j = 0; j < 3; ++j) at<uint32_t>(hit, 4 * j) = at<uint32_t>(const_cast<float*>(target), 4 * j);
        }
        input_dispatch(at<int>(u, 0xc8), 0x1e, 0, 0);
        message_deliver(at<int>(u, 0xcc), 0, a5, reinterpret_cast<int>(hit), 0);
        void* const item = heap_alloc_zero(mgr[0], 0xc);
        if (!item) continue;
        const int fd = input_dispatch(at<int>(u, 0xcc), 0x216, 0, 0);
        if (!fd) continue;
        const float px = d[0] + target[0];
        const float py = d[1] + target[1];
        const float pz = d[2] + target[2];
        float spec[8] = {};
        spec[0] = px;
        spec[1] = py;
        spec[2] = at<float>(u, 0xa4) * x7_const_55c308 + pz;
        for (int j = 0; j < 4; ++j) at<uint32_t>(spec, 12 + 4 * j) = at<uint32_t>(fd, 0x24 + 4 * j);
        spec[7] = 1.0f;
        // FCOMP + TEST AH,0x40: gleich oder ungeordnet.
        const bool same_x = !(px < hit[0]) && !(px > hit[0]);
        const bool same_y = !(py < hit[1]) && !(py > hit[1]);
        const int tmpl = (same_x && same_y) ? mgr[0x92] : mgr[0x93];
        void* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), tmpl, 0, 0, spec, 0);
        if (obj) {
            at<void*>(item, 8) = obj;
            list_push_back(mgr + 0x94, item);
        } else {
            heap_free(item);
            bt_fatal(str_at(0x56aed0));
        }
    }
    return 0;
}
RE_HOOK(0x492a40, unitman_formation_create_492a40, "81 ec b8 00 00 00 8d 44 24 58");

// Datei units/st_db_attr.txt zeilenweise lesen (Zeilen mit dem Text bei 0x563db0 überspringen). Je Zeile mit mindestens
// 29 Werten: Eintrag mgr+0xa0 + id * 0x9c beim ersten Auftreten der id anlegen (id, +0x94, Listen +0x8c/+0x84), je
// weiteren Wert einen Verweis auf den Eintrag dieser id an +0x84 hängen und 30 Werte (Satz ab Stapel +0x3c, Feld 5 =
// -1) nach +0xc kopieren. Danach +0x98 aller 214 Einträge aus der Typtabelle (0x49b770, +4). Rückgabe 1, ohne Datei 0.
// FUNCTION: STTA 0x495990
int __cdecl unit_db_attr_load_495990(uint8_t* mgr) {
    void* const f = crt_fopen(str_at(0x56b4b0), str_at(0x560a74));
    if (!f) return 0;
    auto entry = [mgr](int id) { return at<uint8_t*>(mgr, 0xa0) + id * 0x9c; };
    char line[2048];
    int id = 0;
    int v94 = 0;
    int links[8] = {};
    // Satz wie im Original auf dem Stapel: Felder 0, 1 schreibt sscanf nie (im Original alter Stapelinhalt, hier 0).
    uint32_t rec[30] = {};
    int prev = -1;
    for (;;) {
        int n;
        do {
            n = 0;
            int ch = fn_54e4e8(f);
            while (ch != -1 && ch != 10) {
                line[n++] = static_cast<char>(ch);
                ch = fn_54e4e8(f);
            }
            line[n] = 0;
            crt_sscanf_54d6d9(line, str_at(0x56b4ac), &id);
        } while (crt_strstr_54d710(line, str_at(0x563db0)));
        if (n <= 0) break;
        const uint32_t got = static_cast<uint32_t>(crt_sscanf_54d6d9(
            line, str_at(0x56b428), &id, &rec[2], &rec[3], &rec[4], &rec[6], &rec[7], &rec[8], &rec[9], &rec[10],
            &rec[11], &rec[12], &rec[13], &rec[14], &rec[15], &rec[16], &rec[17], &rec[18], &rec[19], &rec[20],
            &rec[21], &rec[22], &rec[23], &rec[24], &rec[25], &rec[26], &rec[27], &rec[28], &rec[29], &v94, &links[0],
            &links[1], &links[2], &links[3], &links[4], &links[5], &links[6], &links[7]));
        if (got < 0x1d) break;
        rec[5] = 0xffffffff;
        if (id != prev) {
            at<int>(entry(id), 0) = id;
            at<int>(entry(id), 0x94) = v94;
            at<int>(entry(id), 8) = 0;
            at<int>(entry(id), 4) = 0;
            list_init(entry(id) + 0x8c);
            list_init(entry(id) + 0x84);
        }
        for (uint32_t k = 0; k < got - 0x1d; ++k) {
            void* const node = list_take_first_14_497330(mgr);
            at<uint8_t*>(node, 8) = entry(links[k]);
            list_push_back(entry(id) + 0x84, node);
        }
        uint32_t* const dst = reinterpret_cast<uint32_t*>(entry(id) + 0xc);
        for (int k = 0; k < 30; ++k) dst[k] = rec[k];
        prev = id;
    }
    crt_fclose(f);
    for (int i = 0; i <= 0xd5; ++i) at<int>(entry(i), 0x98) = at<int>(unit_type_entry(i), 4);
    return 1;
}
RE_HOOK(0x495990, unit_db_attr_load_495990, "81 ec a4 08 00 00 56 57");

// Route vorausschauend abfahren. Mit check zuerst direkt zum Ziel route+0xc prüfen (0x49fc60, frei und Ergebnis gleich
// dem letzten Knoten der Liste list): dann Routenende (Ankunft oder Meldung). ahead == 0: 0x49d030. Sonst bis zu ahead
// Knoten ab node aus route+0x18 sammeln und vom entferntesten rückwärts den ersten direkt erreichbaren nehmen (beim
// nächsten Knoten Ziel bzw. Kantenpunkt über 0x488a30); liegt er mindestens +0x4c entfernt: dorthin steuern (0x49c720),
// sonst zum folgenden Punkt steuern und weiter prüfen. Kein Knoten erreichbar: Routenende. Rückgabe wie EAX im
// Original.
// FUNCTION: STTA 0x49d180
int __cdecl object_follow_route_ahead_49d180(int* route, int unit, void* list, void* node, int ahead, int check) {
    void* const last = list_last_48ae80(list);
    // Zwischenpuffer wie auf dem Stapel hintereinander; die Ausgabe von 0x49fc60 liegt im Original im Platz von list.
    struct {
        float dist;
        float out_a[3];
        float out_b[3];
        float point[3];
        int items[11];
    } s;
    int blocked = reinterpret_cast<int>(list);  // Platz von list wie im Original vorbelegt
    auto probe = [&](uint8_t* o, const void* target) {
        return fn_49fc60(at<void*>(at<int>(o, 0xc), 0x28), at<int>(o, 0x9c), at<int>(o, 0x10), route[0xe], o + 0x1c,
                         const_cast<void*>(target), o + 0x34, s.out_b, s.out_a, &blocked, 3);
    };
    if (check) {
        const int r = probe(reinterpret_cast<uint8_t*>(route[0]), route + 3);
        if (!blocked && (!last || at<int>(last, 8) == r)) return route_arrive_or_report(route, unit);
    }
    if (ahead == 0) return object_follow_route_49d030(route, unit, node);
    s.items[0] = at<int>(node, 8);
    void* it = list_next_48aea0(route + 6, node);
    int count = 0;
    while (count < ahead) {
        if (!it) break;
        s.items[count + 1] = at<int>(it, 8);
        it = list_next_48aea0(route + 6, it);
        ++count;
    }
    for (int i = count; i > 0; --i) {
        const float* target;
        if (i > 1) {
            uint8_t* const n = reinterpret_cast<uint8_t*>(s.items[i]);
            const int r = probe(reinterpret_cast<uint8_t*>(route[0]), n + 0x10);
            if (blocked || reinterpret_cast<int>(n) != r) continue;
            target = reinterpret_cast<const float*>(n + 0x10);
        } else {
            target = reinterpret_cast<const float*>(route + 3);
            const int r = probe(reinterpret_cast<uint8_t*>(route[0]), route + 3);
            if (blocked || s.items[1] != r) {
                uint8_t* const o = reinterpret_cast<uint8_t*>(route[0]);
                const int n1 = s.items[1];
                const int hit = nearest_edge_point_488a30(
                    at<void*>(at<int>(o, 0xc), 0x28), at<void*>(node, 8), reinterpret_cast<void*>(n1),
                    reinterpret_cast<float*>(o + 0x1c), target, at<float>(o, 0x10), s.point, &s.dist);
                target = hit ? s.point : reinterpret_cast<const float*>(n1 + 0x10);
            }
        }
        const float d2 = dist2_sq_49cfa0(reinterpret_cast<const float*>(route[0] + 0x1c), target);
        uint8_t* const o = reinterpret_cast<uint8_t*>(route[0]);
        const float r = at<float>(o, 0x4c);
        if (d2 >= r * r) {
            // Nachbau ist void deklariert; EAX wie im Original über einen int-Zeiger weitergeben.
            return reinterpret_cast<int(__cdecl*)(void*, const float*)>(&object_steer_toward_49c720)(o, target);
        }
        if (i < count) {
            object_steer_toward_49c720(o, reinterpret_cast<const float*>(s.items[i + 1] + 0x10));
        } else if (it) {
            object_steer_toward_49c720(o, reinterpret_cast<const float*>(at<int>(it, 8) + 0x10));
        } else {
            object_steer_arrive_49c880(o, reinterpret_cast<const float*>(route + 3), at<float>(o, 0x48));
        }
    }
    return route_arrive_or_report(route, unit);
}
RE_HOOK(0x49d180, object_follow_route_ahead_49d180, "8b 44 24 0c 83 ec 54 53 55 56 57");

// ---- Welle 17, Paket w17_3 (Adressen 0x49xxxx): Quads je Listeneintrag, Rasterquads, Rasterquad-Nachrichten,
// Formation, PLParser-Befehle, Bodenquad mit Abstandsblende
// -------------------------------------------------------------------------
namespace {
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int, const float*, const float*, float, float*, float*)>(0x549420);
auto* const tess_object_create_53e340 =
    re::orig<int __cdecl(int, const void*, int, int, float, int, int, int, int, float, int, int, float, float)>(
        0x53e340);
auto* const crt_atoi_54e83f = re::orig<int __cdecl(const char*)>(0x54e83f);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c6a0 = re::global<const float>(0x55c6a0);
const float& g_float_55c61c = re::global<const float>(0x55c61c);
const float& g_float_55c418 = re::global<const float>(0x55c418);
const float& g_float_55c63c = re::global<const float>(0x55c63c);
const float& g_float_55c79c = re::global<const float>(0x55c79c);
const float& g_volume_scale = re::global<const float>(0x55c314);

// __ftol (0x54dd50): abschneiden über 64 Bit, Ergebnis das untere Wort.
int trunc_ftol(float f) {
    return static_cast<int>(static_cast<int64_t>(f));
}

// FILD dword i, FMUL dword k wie im Original (Ganzzahl exakt geladen, eine Rundung nach dem FPU-Steuerwort).
__declspec(naked) float __cdecl fild_mul(int /*i*/, float /*k*/) {
    __asm {
        fild dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        ret
    }
}

// FILD qword {i, 0}, FMUL dword k wie im Original (vorzeichenloser 32-Bit-Wert).
__declspec(naked) float __cdecl fild_u32_mul(uint32_t /*i*/, float /*k*/) {
    __asm {
        push 0
        push dword ptr [esp + 8]
        fild qword ptr [esp]
        fmul dword ptr [esp + 0x10]
        add esp, 8
        ret
    }
}

const float* matrix_top(uint32_t stack) {
    return static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(stack)));
}
void copy_dwords(void* dst, const void* src, int n) {
    for (int k = 0; k < n; ++k) static_cast<uint32_t*>(dst)[k] = static_cast<const uint32_t*>(src)[k];
}
}  // namespace

// Je Eintrag der Liste b+0x18 ein Quad über das Gerät (a+8, +0x10, +0x50 -> ctx, ctx+0x74, +8, Funktion +0xf0): Normale
// aus der Blickrichtung (0, 0, -1 durch 0x5d0760) und der Kante +0xc..+0x24 (normiert über 0x53ca50), Länge r = +0x34 /
// +0x30, Breite mindestens 0x55c30c nach Skalierung 0x55c340, Dicke b+0x70 * 0x55c354, Atlasfeld aus +0x44 (Spalte & 3,
// Zeile / 3), Grau 255 - min(r, 1) * 0x55c63c, Eckpunkte durch 0x5cee40. Ist die Länge der Normalen 0 oder NaN,
// zeichnet das Original den Puffer des vorigen Eintrags erneut (beim ersten Eintrag Stapelreste, hier Nullen). Rückgabe
// 0.
// FUNCTION: STTA 0x490360
int __cdecl fn_490360(void* a, void* b) {
    void* const ctx = at<void*>(at<void*>(at<void*>(a, 8), 0x10), 0x50);
    void* const dev = at<void*>(at<void*>(ctx, 0x74), 8);
    const float fwd[3] = {0.0f, 0.0f, -1.0f};
    const float* const view = matrix_top(0x5d0760);
    const float* const world = matrix_top(0x5cee40);
    float v[3];
    matrix_transform_vec3_53c7d0(view, fwd, v);
    uint8_t* const list = static_cast<uint8_t*>(b) + 0x18;
    // Vier Eckpunkte zu je 7 Dwords {?, Farbe, x, y, z, u, v}, über alle Einträge erhalten wie der Stapelpuffer des
    // Originals.
    float vtx[28] = {};
    for (uint8_t* it = static_cast<uint8_t*>(list_first(list)); it; it = static_cast<uint8_t*>(list_next(list, it))) {
        const float ea = at<float>(it, 0x24) - at<float>(it, 0xc);
        const float eb = at<float>(it, 0x28) - at<float>(it, 0x10);
        const float ec = at<float>(it, 0x2c) - at<float>(it, 0x14);
        float n[3] = {v[2] * eb - v[1] * ec, v[0] * ec - v[2] * ea, v[1] * ea - v[0] * eb};
        const double len = vec3_normalize_53ca50(n);
        // FCOMP + TEST AH,0x40: gleich (oder NaN) überspringt den Aufbau.
        if (len < g_volume_min || len > g_volume_min) {
            copy_dwords(&vtx[2], it + 0x24, 3);
            copy_dwords(&vtx[9], it + 0x24, 3);
            const float r = at<float>(it, 0x34) / at<float>(it, 0x30);
            float t = r * g_float_55c340;
            if (!(t >= g_float_one)) t = g_float_one;  // TEST AH,1: NaN wird 0x55c30c
            const float u = t * g_float_55c4b0;
            const float w0 = u * at<float>(it, 0x18);
            const float w1 = u * at<float>(it, 0x1c);
            const float w2 = u * at<float>(it, 0x20);
            const float q0 = vtx[2] + w0;
            const float q1 = vtx[3] + w1;
            const float q2 = vtx[4] + w2;
            vtx[16] = q0;
            vtx[17] = q1;
            vtx[18] = q2;
            vtx[23] = q0;
            vtx[24] = q1;
            vtx[25] = q2;
            const float wd = t * at<float>(b, 0x70) * g_float_55c354;
            const float d[3] = {wd * n[0], wd * n[1], wd * n[2]};
            for (int k = 0; k < 3; ++k) {
                vtx[2 + k] = vtx[2 + k] + d[k];
                vtx[9 + k] = vtx[9 + k] - d[k];
                vtx[16 + k] = vtx[16 + k] - d[k];
                vtx[23 + k] = vtx[23 + k] + d[k];
            }
            const uint32_t cell = at<uint32_t>(it, 0x44);
            const float uu = fild_u32_mul(cell & 3, g_float_55c6a0) * g_float_55c61c;
            vtx[12] = uu;
            vtx[5] = uu;
            const float uu2 = uu + g_float_55c418;
            vtx[26] = uu2;
            vtx[19] = uu2;
            const float vv = fild_u32_mul(cell / 3, g_float_55c6a0) * g_float_55c61c;
            vtx[27] = vv;
            vtx[6] = vv;
            const float vv2 = vv + g_float_55c418;
            vtx[20] = vv2;
            vtx[13] = vv2;
            float rr = r;
            if (rr > g_float_one) rr = g_float_one;  // TEST AH,0x41: NaN bleibt
            const uint32_t c = 0xffu - static_cast<uint32_t>(trunc_ftol(rr * g_float_55c63c));
            const uint32_t col = ((((c | 0xffffff00u) << 8) | c) << 8) | c;
            for (int k = 0; k < 4; ++k) {
                float tmp[3];
                vec3_transform(world, &vtx[7 * k + 2], tmp);
                copy_dwords(&vtx[7 * k + 2], tmp, 3);
                at<uint32_t>(vtx, (7 * k + 1) * 4) = col;
            }
        }
        reinterpret_cast<int(__cdecl*)(void*, void*, int, int, int, const float*, int)>(at<int>(dev, 0xf0))(
            ctx, vtx, 4, 1, at<int>(b, 0x44), v, -1);
    }
    return 0;
}
RE_HOOK(0x490360, fn_490360, "81 ec dc 00 00 00");

// Drei Quads für den Eintrag e der Rasterquad-Liste (0x491a20), nur wenn die Position e+0x1c (durch 0x5cee40) vor der
// Kamera liegt (z < -cam+0x14, cam = a+0x54, +8): auf das mit der Tiefe skalierte Raster r+0x18/r+0x1c (r = a+0x50)
// eingerastet, halbe Größen e+0x28/+0x2c, e+0x30/+0x34 und e+0x38/+0x3c. Farben: Quad 1 e+8; Quad 2 links Mischung
// e+0xc..e+0x10 mit e+0x44, rechts e+0x10; Quad 3 links e+0x18, rechts Mischung e+0x18..e+0x14, rechte Kante bei e+0x44
// zwischen den Kanten. Zeichnen über r (+0x74, +8, Funktion +0xd4). Rückgabe: Ergebnis des letzten Zeichnens (früher
// Ausstieg: im Original Statuswort-Reste in EAX, hier 0; der einzige Aufrufer wertet sie nicht aus).
// FUNCTION: STTA 0x491450
int __cdecl draw_snapped_quads_491450(void* a, int, uint8_t* e) {
    uint8_t* const cam = at<uint8_t*>(at<void*>(a, 0x54), 8);
    float p[3];
    vec3_transform(matrix_top(0x5cee40), reinterpret_cast<const float*>(e + 0x1c), p);
    if (!(-at<float>(cam, 0x14) > p[2])) return 0;  // TEST AH,0x41: NaN steigt aus
    void* const r = at<void*>(a, 0x50);
    const float f = -(p[2] * at<float>(cam, 0x14));
    const float gx = f * at<float>(r, 0x18);
    const float gy = f * at<float>(r, 0x1c);
    const float x = fild_mul(trunc_ftol(p[0] / gx), gx);
    const float y = fild_mul(trunc_ftol(p[1] / gy), gy);
    const uint32_t zb = at<uint32_t>(p, 8);
    float vtx[28] = {};  // {?, Farbe, x, y, z, u, v} je Eckpunkt
    auto fill = [&]() {
        for (int k = 0; k < 4; ++k) {
            vtx[7 * k + 2] = x;
            vtx[7 * k + 3] = y;
            at<uint32_t>(vtx, (7 * k + 4) * 4) = zb;
            at<uint32_t>(vtx, (7 * k + 5) * 4) = 0;
            at<uint32_t>(vtx, (7 * k + 6) * 4) = 0;
        }
    };
    auto draw = [&]() {
        void* const rr = at<void*>(a, 0x50);
        return reinterpret_cast<int(__cdecl*)(void*, void*, int, int, int, int, int)>(
            at<int>(at<void*>(at<void*>(rr, 0x74), 8), 0xd4))(rr, vtx, 4, 1, 0, 0, -1);
    };
    auto mix = [&](uint8_t from, uint8_t to) {
        const int diff = static_cast<int>(to) - static_cast<int>(from);
        return static_cast<uint8_t>(
            trunc_ftol(static_cast<float>(diff) * at<float>(e, 0x44) + static_cast<float>(from)));
    };

    fill();
    for (int k = 0; k < 4; ++k) at<uint32_t>(vtx, (7 * k + 1) * 4) = at<uint32_t>(e, 8);
    const float da = gx * at<float>(e, 0x28);
    const float db = gy * at<float>(e, 0x2c);
    vtx[2] = x - da;
    vtx[3] = y + db;
    vtx[9] = x - da;
    vtx[10] = y - db;
    vtx[16] = x + da;
    vtx[17] = y - db;
    vtx[23] = x + da;
    vtx[24] = y + db;
    draw();

    const float da2 = gx * at<float>(e, 0x30);
    const float db2 = gy * at<float>(e, 0x34);
    for (int k = 0; k < 4; ++k) {
        const uint8_t lo = e[0xc + k];
        const uint8_t hi = e[0x10 + k];
        const uint8_t c = mix(lo, hi);
        at<uint8_t>(vtx, 4 + k) = c;
        at<uint8_t>(vtx, 0x20 + k) = c;
        at<uint8_t>(vtx, 0x3c + k) = hi;
        at<uint8_t>(vtx, 0x58 + k) = hi;
    }
    fill();
    vtx[2] = x - da2;
    vtx[3] = y + db2;
    vtx[9] = x - da2;
    vtx[10] = y - db2;
    vtx[16] = x + da2;
    vtx[17] = y - db2;
    vtx[23] = x + da2;
    vtx[24] = y + db2;
    draw();

    const float da3 = gx * at<float>(e, 0x38);
    const float db3 = gy * at<float>(e, 0x3c);
    for (int k = 0; k < 4; ++k) {
        const uint8_t c18 = e[0x18 + k];
        const uint8_t c14 = e[0x14 + k];
        at<uint8_t>(vtx, 4 + k) = c18;
        at<uint8_t>(vtx, 0x20 + k) = c18;
        const uint8_t c = mix(c18, c14);
        at<uint8_t>(vtx, 0x3c + k) = c;
        at<uint8_t>(vtx, 0x58 + k) = c;
    }
    fill();
    const float t = at<float>(e, 0x44);
    const float mid = (x - da3) * (g_float_one - t) + (da3 + x) * t;
    vtx[2] = x - da3;
    vtx[3] = y + db3;
    vtx[9] = x - da3;
    vtx[10] = y - db3;
    vtx[16] = mid;
    vtx[17] = y - db3;
    vtx[23] = mid;
    vtx[24] = y + db3;
    return draw();
}
RE_HOOK(0x491450, draw_snapped_quads_491450, "81 ec b4 00 00 00 53");

// Nachrichten der Rasterquad-Liste (Daten d = obj+0x2c, +8): 1 die 0x48 Byte aus p übernehmen, Listen d+0x48 (aktiv)
// und d+0x50 (frei) und Knoten (0x491fa0) anlegen; 2 freigeben; 0x10 alle aktiven Einträge ohne Bit 0 von +0x40
// zeichnen (0x491450); 0xa13 Eintrag (aus der Freiliste oder neu, 0x5c Byte) mit Vorgaben aus d, Position p und a5
// anlegen, an die aktive Liste hängen und 0x491990 melden, Rückgabe der Eintrag (0 ohne p oder Speicher); 0xa14 Eintrag
// p in die Freiliste; 0xa15 bis 0xa1f Felder von p aus *a5 (0xa15 auf [0x55c324, 0x55c30c] begrenzt, 0xa1a a5 selbst).
// Sonst und danach 0x538140, dessen Ergebnis die Rückgabe ist. Original mit Sprungtabelle 0x491e44 (0xa19 bis 0xa1f,
// geprüft).
// FUNCTION: STTA 0x491a20
int __cdecl node_msg_handler_491a20(uint8_t* obj, int a2, uint32_t msg, uint8_t* p, int a5) {
    uint8_t* const d = at<uint8_t*>(at<uint8_t*>(obj, 0x2c), 8);
    const uint32_t* const v = reinterpret_cast<const uint32_t*>(a5);
    switch (msg) {
        case 1:
            copy_dwords(d, p, 0x12);
            list_init(d + 0x48);
            list_init(d + 0x50);
            at<void*>(d, 0x58) = node_acquire_491fa0(reinterpret_cast<void*>(global_5b7f1c_get()),
                                                     reinterpret_cast<int>(obj), nullptr, 0, 1);
            break;
        case 2:
            node_release_492030(at<void*>(d, 0x58));
            list_free_all(d + 0x48);
            list_free_all(d + 0x50);
            break;
        case 0x10: {
            const int g = global_5b7e94_get();
            for (void* it = list_first(d + 0x48); it; it = list_next(d + 0x48, it)) {
                if (!(at<uint8_t>(it, 0x40) & 1)) {
                    draw_snapped_quads_491450(reinterpret_cast<void*>(g), reinterpret_cast<int>(d),
                                              static_cast<uint8_t*>(it));
                }
            }
            break;
        }
        case 0xa13: {
            if (!p) return 0;
            uint8_t* it = static_cast<uint8_t*>(list_first(d + 0x50));
            if (!it) {
                it = static_cast<uint8_t*>(heap_alloc(at<int>(d, 0), 0x5c));
                if (!it) return 0;
            } else {
                list_remove(it);
            }
            at<uint32_t>(it, 8) = at<uint32_t>(d, 0x1c);
            at<uint32_t>(it, 0x10) = at<uint32_t>(d, 0x24);
            at<uint32_t>(it, 0xc) = at<uint32_t>(d, 0x20);
            at<uint32_t>(it, 0x14) = at<uint32_t>(d, 0x28);
            at<uint32_t>(it, 0x18) = at<uint32_t>(d, 0x2c);
            at<uint32_t>(it, 0x38) = at<uint32_t>(d, 4);
            at<uint32_t>(it, 0x3c) = at<uint32_t>(d, 8);
            at<uint32_t>(it, 0x28) = at<uint32_t>(d, 0x14);
            at<uint32_t>(it, 0x2c) = at<uint32_t>(d, 0x18);
            at<uint32_t>(it, 0x30) = at<uint32_t>(d, 0xc);
            at<uint32_t>(it, 0x34) = at<uint32_t>(d, 0x10);
            copy_dwords(it + 0x1c, p, 3);
            at<int>(it, 0x40) = a5;
            at<uint32_t>(it, 0x44) = at<uint32_t>(d, 0x30);
            at<uint32_t>(it, 0x48) = 0;
            copy_dwords(it + 0x4c, d + 0x38, 4);
            list_push_back(d + 0x48, it);
            // Das Original legt {11.0f, 0.7f} in die eigenen Argumentplätze und übergibt deren Adresse und 3.
            const int vals[3] = {0x41300000, 0x3f333333, a5};
            reinterpret_cast<int(__cdecl*)(int, const int*, int)>(&send_a16_a18_491990)(reinterpret_cast<int>(it), vals,
                                                                                        3);
            return reinterpret_cast<int>(it);
        }
        case 0xa14:
            if (p) {
                list_remove(p);
                list_push_front(d + 0x50, p);
            }
            break;
        case 0xa15:
            if (v && p) {
                const float f = *reinterpret_cast<const float*>(v);
                if (!(f >= g_volume_min))
                    at<float>(p, 0x44) = g_volume_min;  // TEST AH,1: NaN wird 0x55c324
                else if (f > g_float_one)
                    at<float>(p, 0x44) = g_float_one;
                else
                    at<float>(p, 0x44) = f;
            }
            break;
        case 0xa16:
            if (v && p) copy_dwords(p + 0x28, v, 2);
            break;
        case 0xa17:
            if (v && p) copy_dwords(p + 0x30, v, 2);
            break;
        case 0xa18:
            if (v && p) copy_dwords(p + 0x38, v, 2);
            break;
        case 0xa19:
            if (v && p) copy_dwords(p + 0x1c, v, 3);
            break;
        case 0xa1a:
            if (p) at<int>(p, 0x48) = a5;
            break;
        case 0xa1b:
            if (v && p) copy_dwords(p + 0x4c, v, 4);
            break;
        case 0xa1c:
            if (p && v) at<uint32_t>(p, 0x18) = v[0];
            break;
        case 0xa1d:
            if (p && v) at<uint32_t>(p, 0x14) = v[0];
            break;
        case 0xa1e:
            if (p && v) at<uint32_t>(p, 0xc) = v[0];
            break;
        case 0xa1f:
            if (p && v) at<uint32_t>(p, 0x10) = v[0];
            break;
        default:
            break;
    }
    return message_on_2_release_notify_538140(obj, a2, static_cast<int>(msg), reinterpret_cast<int>(p), a5);
}
RE_HOOK(0x491a20, node_msg_handler_491a20, "51 8b 44 24 08 53 8b 5c 24 18");

// Formation aufstellen (Gegenstück zu 0x492a40): Vorlage info = Nachricht 0x12f an sel (ohne: 1), Auswahl über 0x132
// (bis 24, ohne: 0), Zeitgeber 0x492270. Leiteinheit nach vorn (+0x10 == leader, sonst größtes +0x58), Drehung von
// info+0x48 auf die Richtung der Leiteinheit (+0xc4, +0x54) um (0, 0, 1), restliche Einheiten sortiert (qsort,
// Vergleich 0x492320). Je Einheit bis info+0x68: Platz und Versatz (info+0x48, je 0x20 Byte) drehen, Zielpunkt über
// 0x4a0350 (sonst Leitposition + Versatz), Nachricht 0x1f mit der Richtung und Zustellung 0x266 mit dem Zielpunkt, dann
// Markierungsobjekt über 0x5400b0 (Vorlage mgr+0x240, wenn x und y genau getroffen, sonst mgr+0x244) in die Liste
// mgr+0x250. Rückgabe 1.
// FUNCTION: STTA 0x492600
int __cdecl unitman_formation_place_492600(int* mgr, int sel, int a3, int leader) {
    const int info = input_dispatch(sel, 0x12f, a3, 0);
    if (!info) return 1;
    int units[24];
    const uint32_t count = static_cast<uint32_t>(input_dispatch(sel, 0x132, reinterpret_cast<int>(units), 0x18));
    if (count == 0) return 0;
    timer_258_replace_492270(reinterpret_cast<int>(mgr), sel, 1, 1);
    int best = units[0];
    for (uint32_t i = 0; i < count; ++i) {
        const int u = units[i];
        if (at<int>(u, 0x10) == leader || at<int>(u, 0x58) > at<int>(best, 0x58)) {
            units[i] = best;
            best = u;
            units[0] = best;
        }
    }
    const float up[3] = {0.0f, 0.0f, 1.0f};
    float q[4];
    float mat[16];
    quat_from_vectors_fallback_53c220(at<const float*>(info, 0x48),
                                      reinterpret_cast<const float*>(at<int>(best, 0xc4) + 0x54), up, q);
    quat_to_matrix4_53cb90(mat, q);
    if (count > 1) fn_54e534(&units[1], static_cast<int>(count - 1), 4, reinterpret_cast<void*>(0x492320));
    for (uint32_t i = 0; i < count; ++i) {
        if (i == at<uint32_t>(info, 0x68)) return 1;
        float dir[3];
        float off[3];
        matrix_transform_vec3_53c7d0(
            mat, reinterpret_cast<const float*>(at<int>(info, 0x48) + static_cast<int>(i) * 0x20), dir);
        matrix_transform_vec3_53c7d0(
            mat, reinterpret_cast<const float*>(at<int>(info, 0x48) + static_cast<int>(i) * 0x20 + 0xc), off);
        const int lead = units[0];
        const int key = at<int>(at<int>(lead, 0xc4), 0x10);
        const int r = input_dispatch(at<int>(lead, 0xc8), 0x21, 0, 0);
        float hit[3];
        const int ok =
            trace_point_move_4a0350(global_5b7f14_get(), r, reinterpret_cast<void*>(lead + 0x20), key, off, hit);
        input_dispatch(at<int>(units[i], 0xc8), 0x1f, reinterpret_cast<int>(dir), 0);
        if (!ok) {
            const int l2 = units[0];
            hit[0] = off[0] + at<float>(l2, 0x20);
            hit[1] = off[1] + at<float>(l2, 0x24);
            hit[2] = off[2] + at<float>(l2, 0x28);
        }
        message_deliver(at<int>(units[i], 0xcc), 0, 0x266, reinterpret_cast<int>(hit), 0);
        uint8_t* const lp = reinterpret_cast<uint8_t*>(units[0]) + 0x20;
        void* const item = heap_alloc_zero(mgr[0], 0xc);
        if (!item) continue;
        if (!input_dispatch(at<int>(units[i], 0xcc), 0x216, 0, 0)) continue;  // item bleibt wie im Original liegen
        const float px = off[0] + at<float>(lp, 0);
        const float py = off[1] + at<float>(lp, 4);
        const float pz = off[2] + at<float>(lp, 8);
        const float up2[3] = {0.0f, 0.0f, 1.0f};
        float spec[8] = {};
        spec[0] = px;
        spec[1] = py;
        spec[2] = at<float>(units[i], 0xa4) * x7_const_55c308 + pz;
        const float down[3] = {0.0f, -1.0f, 0.0f};
        quat_from_vectors_fallback_53c220(down, dir, up2, &spec[3]);
        spec[7] = 1.0f;
        // FCOMP + TEST AH,0x40: gleich oder ungeordnet.
        const bool same_x = !(px < hit[0]) && !(px > hit[0]);
        const bool same_y = !(py < hit[1]) && !(py > hit[1]);
        const int tmpl = (same_x && same_y) ? mgr[0x90] : mgr[0x91];
        void* const o = dynamic_object_create_5400b0(global_5b7f14_get(), tmpl, 0, 0, spec, 0);
        if (o) {
            at<void*>(item, 8) = o;
            list_push_back(mgr + 0x94, item);
        } else {
            heap_free(item);
            bt_fatal(str_at(0x56aed0));
        }
    }
    return 1;
}
RE_HOOK(0x492600, unitman_formation_place_492600, "81 ec 24 01 00 00");

// PLParser: Zeilen ab a+0x114 lesen und Befehle (0x492e40, Sprungtabelle 0x493514 geprüft) auf das Objekt b anwenden:
// 0 Nachricht 0x221 (ohne Wert weiter wie 1), 1 b+0x58 = Zahl, 7/8 Bits in b+0x18 löschen/setzen, 9/10 in b+0x3c, 11/12
// in b+0x38, 13 Nachricht 0x222, 14 Name (0x49b310), 15 zwei Zahlen an 0x223, 17/19 Wahrheitswert an 0x225/0x228, 18
// Zahl an 0x226, 20 Gleitkommawert (nur gelesen). Unbekannter Befehl: Meldung 0x56b06c, Rückgabe deren Ergebnis; sonst
// 0.
// FUNCTION: STTA 0x493060
int __cdecl plparse_commands_493060(int a, int b) {
    float scale = 1.0f;
    int pair[2] = {0, 0};  // im Original nicht vorbelegt
    int tok = 0;
    int cmd[2] = {0, 0};
    char buf[0x100];
    char* line = read_line_492df0(at<char*>(a, 0x114), buf, 0x100);
    if (!line) return 0;
    auto next = [&]() {
        cmd[1] = reinterpret_cast<int>(string_next_token_492f40(reinterpret_cast<char*>(cmd[1]), &tok));
    };
    auto num = [&]() { return crt_atoi_54e83f(reinterpret_cast<const char*>(tok)); };
    do {
        if (plparse_keyword_492e40(buf, cmd) != 1) {
            return bt_log(str_at(0x56b06c), buf, a + 0xc, at(b, 0x10), at(b, 0x1c));
        }
        switch (static_cast<uint32_t>(cmd[0])) {
            case 0:
                next();
                if (tok) {
                    input_dispatch(at<int>(b, 0xcc), 0x221, tok, 0);
                    break;
                }
                [[fallthrough]];
            case 1:
                next();
                if (tok) at<int>(b, 0x58) = num();
                break;
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
            case 0x10:
                next();
                break;
            case 7:
                next();
                if (tok) at<uint32_t>(b, 0x18) &= ~static_cast<uint32_t>(num());
                break;
            case 8:
                next();
                if (tok) at<uint32_t>(b, 0x18) |= static_cast<uint32_t>(num());
                break;
            case 9:
                next();
                if (tok) at<uint32_t>(b, 0x3c) &= ~static_cast<uint32_t>(num());
                break;
            case 0xa:
                next();
                if (tok) at<uint32_t>(b, 0x3c) |= static_cast<uint32_t>(num());
                break;
            case 0xb:
                next();
                if (tok) at<uint32_t>(b, 0x38) &= ~static_cast<uint32_t>(num());
                break;
            case 0xc:
                next();
                if (tok) at<uint32_t>(b, 0x38) |= static_cast<uint32_t>(num());
                break;
            case 0xd:
                next();
                if (tok) {
                    const int n = num();
                    input_dispatch(at<int>(b, 0xcc), 0x222, n, 0);
                }
                break;
            case 0xe:
                next();
                if (tok) strcpy_at_100_49b310(reinterpret_cast<void*>(b), reinterpret_cast<const char*>(tok));
                break;
            case 0xf:
                next();
                if (tok) {
                    crt_sscanf_54d6d9(reinterpret_cast<const char*>(tok), str_at(0x56b0b8), &pair[0], &pair[1]);
                    input_dispatch(at<int>(b, 0xcc), 0x223, pair[0], pair[1]);
                }
                break;
            case 0x11:
                next();
                if (tok) {
                    const int f = parse_bool_493020(reinterpret_cast<const char*>(tok));
                    if (f != -1) input_dispatch(at<int>(b, 0xcc), 0x225, f, 0);
                }
                break;
            case 0x12:
                next();
                if (tok) {
                    const int n = num();
                    input_dispatch(at<int>(b, 0xcc), 0x226, n, 0);
                }
                break;
            case 0x13:
                next();
                if (tok) {
                    const int f = parse_bool_493020(reinterpret_cast<const char*>(tok));
                    if (f != -1) input_dispatch(at<int>(b, 0xcc), 0x228, f, 0);
                }
                break;
            case 0x14:
                next();
                if (tok) crt_sscanf_54d6d9(reinterpret_cast<const char*>(tok), str_at(0x569208), &scale);
                break;
            default:  // -1 und größer 0x14
                break;
        }
        line = read_line_492df0(line, buf, 0x100);
    } while (line);
    return 0;
}
RE_HOOK(0x493060, plparse_commands_493060, "81 ec 18 01 00 00 53");

// Bodenquad des Lichtknotens e (Aufrufer 0x4943b0) zum Punkt pos: Blende nach Abstand zwischen e+0x28 und e+0x2c (Bit 1
// von e+0x10, sonst 1), Höhe über Grund (0x544540) zwischen e+0x1c und e+0x20 (Bit 0; Bit 3 misst nach unten über
// 0x549420) als Faktor e+0x20 - h, Alpha = Faktor * e+0x24 * Blende * 0x55c314. Quad um o+0x18 (o = e+8), Halbkante
// e+0x14 entlang dir (Bit 2: Länge mit -dir.z), um e+0x18 verschoben, Bit 9 auf den Boden projiziert, Bit 8 gedrehte
// Texturkoordinaten (e+0x34/e+0x38 * 0x55c79c um 0x55c308). Tessellationsobjekt über 0x53e340 mit Textur 0x5b3298 +
// e+0xc * 0x108. Rückgabe dessen Ergebnis, 0 ohne Quad.
// FUNCTION: STTA 0x493e20
int __cdecl fn_493e20(int g, void* e, int pos_i, float* dir) {
    const float* const pos = reinterpret_cast<const float*>(pos_i);
    uint8_t* const o = at<uint8_t*>(e, 8);
    const uint32_t ranged = at<uint32_t>(e, 0x10) & 2;
    const float dx = at<float>(o, 0x18) - pos[0];
    const float dy = at<float>(o, 0x1c) - pos[1];
    const float dz = at<float>(o, 0x20) - pos[2];
    float d2 = (dz * dz + dy * dy) + dx * dx;
    float ro2 = 0.0f;
    if (ranged) {
        const float ro = at<float>(e, 0x2c);
        ro2 = ro * ro;
        if (!(ro2 > d2)) return 0;  // TEST AH,0x41: NaN steigt aus
    }
    float fade;
    if (!ranged) {
        fade = 1.0f;
    } else {
        const float ri = at<float>(e, 0x28);
        const float ri2 = ri * ri;
        if (!(d2 >= ri2)) d2 = ri2;  // TEST AH,1
        fade = ro2 - d2;
    }
    float ground[3];
    copy_dwords(ground, o + 0x18, 2);
    ground[2] = 0.0f;  // im Original nicht vorbelegt
    const int found = grid_tri_height_544540(g, ground);
    if (!found) at<uint32_t>(ground, 8) = 0;
    const uint32_t fl = at<uint32_t>(e, 0x10);
    float v;
    if (!(fl & 1)) {
        v = g_float_one;
    } else if (!found) {
        v = g_volume_min;
    } else {
        uint8_t* const o1 = at<uint8_t*>(e, 8);
        float h = at<float>(o1, 0x20) - ground[2];
        if (!(h >= g_volume_min)) h = g_volume_min;  // TEST AH,1: NaN wird 0x55c324
        float w = h;
        if ((fl & 8) && h > g_volume_min) {
            float hit[3];
            if (ray_sphere_tree_trace_549420(g, reinterpret_cast<const float*>(o1 + 0x18),
                                             reinterpret_cast<const float*>(0x56b150), h, hit, &d2)) {
                w = static_cast<float>(sqrt_guarded_53c9f0(d2));
            } else {
                w = h;
            }
        }
        if (!(w >= at<float>(e, 0x1c))) w = at<float>(e, 0x1c);
        if (w > at<float>(e, 0x20)) w = at<float>(e, 0x20);
        v = at<float>(e, 0x20) - w;
    }
    const float alpha = v * at<float>(e, 0x24) * fade;
    if (!(alpha > g_volume_min)) return 0;
    const uint32_t a8 = static_cast<uint32_t>(trunc_ftol(alpha * g_volume_scale)) << 24;
    const uint32_t f3 = at<uint32_t>(e, 0x10);
    const float a14 = at<float>(e, 0x14);
    const float s = (f3 & 4) ? -(dir[2] * a14) : a14;
    const float q1 = a14 * dir[1];
    const float q0 = -(a14 * dir[0]);
    uint8_t* const o2 = at<uint8_t*>(e, 8);
    const float p0 = s * dir[0];
    const float p1 = s * dir[1];
    float cx = p0 * at<float>(e, 0x18) + at<float>(o2, 0x18);
    float cy = p1 * at<float>(e, 0x18) + at<float>(o2, 0x1c);
    const uint32_t cz = at<uint32_t>(o2, 0x20);
    if (f3 & 0x200) {
        const float gz = ground[2] - at<float>(o2, 0x20);
        cx = cx - gz * dir[0];
        cy = cy - gz * dir[1];
    }
    // Vier Eckpunkte zu je 7 Dwords {0, Farbe, x, y, z, u, v}.
    float vtx[28];
    const uint32_t col = a8 | 0xffffffu;
    for (int k = 0; k < 4; ++k) {
        at<uint32_t>(vtx, (7 * k) * 4) = 0;
        at<uint32_t>(vtx, (7 * k + 1) * 4) = col;
        at<uint32_t>(vtx, (7 * k + 4) * 4) = cz;
    }
    vtx[2] = (q1 - p0) + cx;
    vtx[3] = (q0 - p1) + cy;
    vtx[9] = (cx + p0) + q1;
    vtx[10] = (cy + p1) + q0;
    vtx[16] = (cx - q1) + p0;
    vtx[17] = (cy - q0) + p1;
    vtx[23] = cx - (p0 + q1);
    vtx[24] = cy - (p1 + q0);
    if (!(at<uint32_t>(e, 0x10) & 0x100)) {
        vtx[5] = 1.0f;
        vtx[6] = 1.0f;
        vtx[12] = 1.0f;
        vtx[13] = 0.0f;
        vtx[19] = 0.0f;
        vtx[20] = 0.0f;
        vtx[26] = 0.0f;
        vtx[27] = 1.0f;
    } else {
        const float A = at<float>(e, 0x34) * g_float_55c79c;
        const float B = at<float>(e, 0x38) * g_float_55c79c;
        const float nA = -A;
        const float c = x7_const_55c308;
        vtx[5] = (B - A) + c;
        vtx[6] = (nA - B) + c;
        vtx[12] = (B + A) + c;
        vtx[13] = (nA + B) + c;
        vtx[19] = (A - B) + c;
        vtx[20] = (B - nA) + c;
        vtx[26] = c - (B + A);
        vtx[27] = c - (nA + B);
    }
    const int tex = re::global<int>(static_cast<uint32_t>(0x5b3298 + at<int>(e, 0xc) * 0x108));
    return tess_object_create_53e340(g, vtx, 4, tex, 5.0f, 0, 2, -1, 0, 3.0f, 10, 1, 1.0f, 1.0f);
}
RE_HOOK(0x493e20, fn_493e20, "81 ec a0 00 00 00");

// ---- Welle 18, Paket w18_1 (Adressen 0x49xxxx): Einheit anlegen, Kollision gegen Kantenring, Strahltest mit Abgleiten
// ----

// UNIMAN: Einheit aus dem freien Pool (mgr+4) holen und nach desc (Typ, Besitzer, Position, Ziel-Liste +0x20, ...)
// füllen, Listen anlegen, bei Typ-Flag 0x80000 Szenenknoten 0x87/0x88 über 0x5379f0 und Nachricht 0x18, Kinder aus der
// Typliste +0x84 (Nachricht 0x113), Zusatzknoten +0x98, in desc+0x20 einhängen, bei owner 0x493060. Leerer Pool:
// Statistik ins Log, danach liest das Original [0+0x1c] (Absturz wie im Original). naked asm 1:1: das Original reicht
// den nie beschriebenen Stapelplatz [esp+0x6c] als 5. Argument an 0x5379f0 und in die Nachricht 0x18 weiter, das lässt
// sich nur mit gleichem Rahmen nachbilden.
// FUNCTION: STTA 0x497420
__declspec(naked) int __cdecl uniman_create_unit_497420(int /*a1*/, void* /*mgr*/, int* /*desc*/, int /*owner*/) {
    __asm {
        sub esp, 0x3f8
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x408]
        push esi
        push edi
        lea eax, [ebp + 0x4]
        push eax
        mov eax, 0x53c140
        call eax  // list_first
        mov ebx, dword ptr [esp + 0x418]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jnz L_497537
        mov dword ptr [esp + 0x10], 0x0
        mov eax, 0x49ab00
        call eax  // send_122_49ab00
        push 0x56b710  // s_Get_Unit_Type_Data_0056b710
        mov ebp, eax
        mov eax, 0x531e00
        call eax  // bt_log
        push 0x56b6fc  // s_==================_0056b6fc
        mov eax, 0x531e00
        call eax  // bt_log
        mov ecx, 0xd6
        xor eax, eax
        lea edi, [esp + 0xb8]
        rep stosd
        lea eax, [ebp + 0xc]
        push eax
        mov dword ptr [esp + 0x20], eax
        mov eax, 0x53c140
        call eax  // list_first
        mov ebp, eax
        add esp, 0xc
        test ebp, ebp
        jz L_4974dd
    L_497497:
        lea edi, [ebp + 0xc]
        push edi
        mov eax, 0x53c140
        call eax  // list_first
        add esp, 0x4
        test eax, eax
        jz L_4974c9
    L_4974a7:
        mov ecx, dword ptr [eax + 0x1c]
        push eax
        push edi
        mov edx, dword ptr [esp + ecx*0x4 + 0xb8]
        lea ecx, [esp + ecx*0x4 + 0xb8]
        inc edx
        mov dword ptr [ecx], edx
        mov eax, 0x53bf90
        call eax  // list_next
        add esp, 0x8
        test eax, eax
        jnz L_4974a7
    L_4974c9:
        mov edx, dword ptr [esp + 0x14]
        push ebp
        push edx
        mov eax, 0x53bf90
        call eax  // list_next
        mov ebp, eax
        add esp, 0x8
        test ebp, ebp
        jnz L_497497
    L_4974dd:
        xor edi, edi
        lea ebp, [esp + 0xb0]
    L_4974e6:
        mov eax, dword ptr [ebp]
        test eax, eax
        jbe L_497512
        mov ecx, dword ptr [esp + 0x10]
        add ecx, eax
        push ecx
        push eax
        push edi
        mov dword ptr [esp + 0x1c], ecx
        mov eax, 0x49b770
        call eax  // unit_type_entry
        mov eax, dword ptr [eax]
        add esp, 0x4
        push eax
        push 0x56b6e0  // s_Type[%s]_=_%d,_total_=_%d_0056b6e0
        mov eax, 0x531e00
        call eax  // bt_log
        add esp, 0x10
    L_497512:
        inc edi
        add ebp, 0x4
        cmp edi, 0xd6
        jc L_4974e6
        push 0x56b6c8  // s_==End_List==========_0056b6c8
        mov eax, 0x531e00
        call eax  // bt_log
        mov ebp, dword ptr [esp + 0x414]
        add esp, 0x4
        jmp L_497864
    L_497537:
        mov ecx, dword ptr [ebx]
        shl ecx, 0x5
        mov edx, dword ptr [ecx + 0x58e9f0]
        push edx
        push 0x56b6ac  // s_UNIMAN:_Create_unit_[%s]_0056b6ac
        mov eax, 0x531e00
        call eax  // bt_log
        push esi
        mov eax, 0x53c030
        call eax  // list_remove
        push ebp
        mov eax, 0x497380
        call eax  // global_56b618_next
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x154], 0x3f800000
        mov eax, dword ptr [ebx]
        mov dword ptr [esi + 0x1c], eax
        mov edx, dword ptr [ebp + 0xa0]
        lea ecx, [eax + eax*0x4]
        shl ecx, 0x3
        sub ecx, eax
        mov eax, dword ptr [edx + ecx*0x4 + 0x94]
        lea ecx, [esi + 0x20]
        mov dword ptr [esi + 0x18], eax
        lea eax, [ebx + 0x8]
        mov edx, dword ptr [ebx + 0x8]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [ebp + 0xa0]
        lea ecx, [eax + eax*0x4]
        shl ecx, 0x3
        sub ecx, eax
        mov eax, dword ptr [edx + ecx*0x4 + 0x94]
        mov dword ptr [esi + 0x3c], 0x1000000
        and eax, 0x200000
        shl eax, 0x1
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [ebp + 0xa0]
        mov dword ptr [esi + 0x140], 0x0
        lea ecx, [eax + eax*0x4]
        shl ecx, 0x3
        sub ecx, eax
        lea eax, [esi + 0xd8]
        push eax
        lea edi, [edx + ecx*0x4 + 0xc]
        mov eax, 0x53bf30
        call eax  // list_init
        lea ecx, [esi + 0xd0]
        push ecx
        mov eax, 0x53bf30
        call eax  // list_init
        lea edx, [esi + 0x30]
        push edx
        mov eax, 0x53bf30
        call eax  // list_init
        lea eax, [esi + 0xe8]
        push eax
        mov eax, 0x53bf30
        call eax  // list_init
        lea ecx, [esi + 0xe0]
        push ecx
        mov eax, 0x53bf30
        call eax  // list_init
        lea edx, [esi + 0x44]
        push edi
        push edx
        mov eax, 0x497390
        call eax  // list_init_copy_78_497390
        push esi
        mov eax, 0x49ae20
        call eax  // list_init_at8_49ae20
        mov eax, dword ptr [edi + 0x58]
        add esp, 0x30
        mov dword ptr [esi + 0x2c], eax
        xor eax, eax
        mov dword ptr [esi + 0xc8], eax
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0xcc], eax
        mov ecx, dword ptr [ebx + 0x24]
        mov dword ptr [esi + 0xf8], ecx
        mov dword ptr [esi + 0x144], eax
        mov dword ptr [esi + 0x148], eax
        mov dword ptr [esi + 0x14c], eax
        mov dword ptr [esi + 0x150], eax
        test dword ptr [esi + 0x18], 0x80000
        jz L_497852
        lea edx, [ebx + 0x2c]
        mov ecx, dword ptr [ebx + 0x2c]
        mov dword ptr [esp + 0x58], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x5c], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x60], edx
        mov ecx, dword ptr [esi + 0x18]
        test ecx, 0x100000
        jnz L_4976b0
        lea eax, [esp + 0x58]
        push eax
        mov eax, 0x53ca50
        call eax  // vec3_normalize_53ca50
        add esp, 0x4
        xor eax, eax
        fstp st(0)
    L_4976b0:
        mov ecx, dword ptr [edi + 0x54]
        mov dword ptr [esp + 0x30], ecx
        lea ecx, [ebx + 0x8]
        fld dword ptr [esi + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        fstp dword ptr [esp + 0x34]
        mov edx, dword ptr [edi + 0x58]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x1c], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x20], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x24], ecx
        mov edx, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x2c], edx
        mov ecx, dword ptr [edi + 0x50]
        mov dword ptr [esp + 0x4c], ecx
        mov edx, dword ptr [esi + 0xb4]
        mov dword ptr [esp + 0x38], edx
        mov ecx, dword ptr [edi + 0x74]
        mov dword ptr [esp + 0x48], ecx
        mov edx, dword ptr [esi + 0xb8]
        mov dword ptr [esp + 0x3c], edx
        mov ecx, dword ptr [esi + 0xb0]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [esi + 0xac]
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0x50], eax
        mov eax, 0x4f00a0
        call eax  // global_5b7f20_get
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x54], 0x0
        mov eax, dword ptr [esi + 0x18]
        lea edi, [esp + 0x18]
        test eax, 0x100000
        jz L_497756
        mov eax, dword ptr [esp + 0x6c]
        push eax
        push edi
        push 0x0
        push 0x0
        push 0x88
        jmp L_497765
    L_497756:
        mov ecx, dword ptr [esp + 0x6c]
        push ecx
        push edi
        push 0x0
        push 0x0
        push 0x87
    L_497765:
        mov eax, 0x5379f0
        call eax  // FUN_005379f0
        add esp, 0x14
        mov dword ptr [esi + 0xc8], eax
        sub esp, 0xc
        mov ecx, dword ptr [esi + 0xc8]
        mov edx, esp
        mov eax, 0x18
        push 0x0
        push ecx
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x80]
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], eax
        mov eax, 0x537db0
        call eax  // message_deliver
        mov dword ptr [esi + 0xc4], eax
        mov ecx, dword ptr [eax + 0x9c]
        add esp, 0x14
        test ecx, ecx
        jnz L_4977e2
        fld dword ptr [ebx + 0x10]
        mov edx, dword ptr [esi + 0x1c]
        sub esp, 0x8
        shl edx, 0x5
        fstp qword ptr [esp]
        fld dword ptr [ebx + 0xc]
        mov eax, dword ptr [edx + 0x58e9f0]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebx + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        push eax
        push 0x56b668  // s_***_WARNING_:_Unit_type_[%s]_at_(_0056b668
        mov eax, 0x531e00
        call eax  // bt_log
        add esp, 0x20
    L_4977e2:
        mov ecx, dword ptr [esi + 0xc4]
        test ecx, ecx
        jz L_497850
        fld dword ptr [esp + 0x40]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x41
        jnz L_497805
        mov eax, dword ptr [ecx + 0x7c]
        or al, 0x4
        mov dword ptr [ecx + 0x7c], eax
    L_497805:
        mov ecx, dword ptr [esi + 0x18]
        mov edx, dword ptr [esi + 0xc4]
        shr ecx, 0x1e
        and ecx, 0x1
        push ecx
        push edx
        mov eax, 0x49ebc0
        call eax  // flag7c_bit10_update_49ebc0
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi + 0xc4]
        shr eax, 0x1d
        and eax, 0x1
        push eax
        push ecx
        mov eax, 0x49eb90
        call eax  // flag7c_bit8_update_49eb90
        fld dword ptr [esi + 0xbc]
        push 0x0
        mov eax, 0x54dd50
        call eax  // __ftol
        mov edx, dword ptr [esi + 0xc8]
        push eax
        push 0x20
        push edx
        mov eax, 0x5381c0
        call eax  // input_dispatch
        add esp, 0x20
    L_497850:
        xor eax, eax
    L_497852:
        cmp dword ptr [ebx + 0x28], eax
        jnz L_497864
        push 0x56b62c  // s_No_dynamic_object_binding_from_s_0056b62c
        mov eax, 0x531f30
        call eax  // bt_fatal
        add esp, 0x4
    L_497864:
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [ebp + 0xa0]
        lea ecx, [eax + eax*0x4]
        shl ecx, 0x3
        sub ecx, eax
        lea eax, [edx + ecx*0x4 + 0x84]
        push eax
        mov eax, 0x53c1a0
        call eax  // list_is_empty
        add esp, 0x4
        test eax, eax
        jnz L_4979a5
        test byte ptr [esi + 0x18], 0x48
        jnz L_4979a5
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [ebp + 0xa0]
        lea ecx, [eax + eax*0x4]
        shl ecx, 0x3
        sub ecx, eax
        lea eax, [edx + ecx*0x4 + 0x84]
        push eax
        mov eax, 0x53c140
        call eax  // list_first
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4979a5
    L_4978c2:
        mov ecx, dword ptr [edi + 0x8]
        mov eax, dword ptr [ecx + 0x94]
        test al, 0x8
        jz L_4978d7
        lea eax, [esi + 0xd0]
        jmp L_4978e4
    L_4978d7:
        test al, 0x40
        lea eax, [esi + 0xe0]
        jnz L_4978e4
        mov eax, dword ptr [ebx + 0x20]
    L_4978e4:
        mov edx, dword ptr [ebx + 0x4]
        push 0xc
        mov dword ptr [esp + 0x78], edx
        mov ecx, dword ptr [ecx]
        lea edx, [esp + 0x7c]
        push 0x0
        push edx
        mov dword ptr [esp + 0x7c], ecx
        mov dword ptr [esp + 0x9c], eax
        mov dword ptr [esp + 0xa0], esi
        mov dword ptr [esp + 0xa4], 0x1
        mov eax, 0x5455a0
        call eax  // fill_bytes_backward_5455a0
        push 0xc
        lea eax, [esp + 0x94]
        push 0x0
        push eax
        mov eax, 0x5455a0
        call eax  // fill_bytes_backward_5455a0
        add esp, 0xc
        mov edx, dword ptr [esp + 0x424]
        mov ecx, esp
        mov eax, 0x113
        push 0x0
        mov dword ptr [esp + 0xac], 0x0
        mov dword ptr [ecx], eax
        lea eax, [esp + 0x80]
        mov dword ptr [esp + 0xb0], 0x3f800000
        mov dword ptr [esp + 0xb4], 0x0
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x41c]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov eax, 0x537db0
        call eax  // message_deliver
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [ebp + 0xa0]
        push edi
        lea ecx, [eax + eax*0x4]
        shl ecx, 0x3
        sub ecx, eax
        lea eax, [edx + ecx*0x4 + 0x84]
        push eax
        mov eax, 0x53bf90
        call eax  // list_next
        mov edi, eax
        add esp, 0x1c
        test edi, edi
        jnz L_4978c2
    L_4979a5:
        mov eax, dword ptr [esi + 0x1c]
        mov edx, dword ptr [ebp + 0xa0]
        lea ecx, [eax + eax*0x4]
        shl ecx, 0x3
        sub ecx, eax
        mov eax, dword ptr [edx + ecx*0x4 + 0x98]
        test eax, eax
        jz L_497a28
        mov ecx, dword ptr [esp + 0x40c]
        push ebx
        push esi
        push 0x0
        push ecx
        push eax
        mov eax, 0x5379f0
        call eax  // FUN_005379f0
        add esp, 0x14
        mov dword ptr [esi + 0xcc], eax
        test eax, eax
        jz L_4979f4
        mov ecx, dword ptr [esi + 0xc8]
        test ecx, ecx
        jz L_4979f4
        push eax
        push ecx
        mov eax, 0x537f10
        call eax  // node_reparent_537f10
        add esp, 0x8
    L_4979f4:
        mov edi, dword ptr [esp + 0x418]
        test edi, edi
        jz L_497a2f
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_497a2f
        sub esp, 0xc
        mov ecx, 0x12c
        mov edx, esp
        push 0x0
        push eax
        mov dword ptr [edx], ecx
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebx
        mov eax, 0x537db0
        call eax  // message_deliver
        add esp, 0x14
        jmp L_497a2f
    L_497a28:
        mov edi, dword ptr [esp + 0x418]
    L_497a2f:
        mov eax, dword ptr [ebx + 0x20]
        push esi
        push eax
        mov eax, 0x53c0e0
        call eax  // list_push_back
        add esp, 0x8
        test edi, edi
        jz L_497a4a
        push esi
        push edi
        mov eax, 0x493060
        call eax  // FUN_00493060
        add esp, 0x8
    L_497a4a:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3f8
        ret
    }
}
RE_HOOK(0x497420, uniman_create_unit_497420, "81 ec f8 03 00 00 53 55");

// Kantenring des Knotens e (+0x2c Anzahl, +0x30 Start in den Tabellen +0x14/+0x18 von g_5b46fc) gegen den Bewegungstest
// in den Globals ab 0x5b4678 prüfen (Start 0x5b4688, Weg 0x5b4678, Radius² 0x5b46b4): nächster Treffer nach
// 0x5b46e8/0x5b46f8 und Normale nach 0x5b46b8, 0x5b46c4 = 1, wenn schon der Start trifft, Übergang in den Nachbarknoten
// über 0x49ec20. Setzt Bit 0 in e+0xc, Rückgabe e bzw. Ergebnis von 0x49ec20. x87 naked asm 1:1 (wie 0x4a0350); liest
// wie das Original die nie beschriebenen Stapelplätze [esp+0x5c] und [esp+0x68] (z-Werte nach 0x5b46c0 und 0x5b46f0).
// FUNCTION: STTA 0x49f560
__declspec(naked) int __cdecl fn_49f560(void* /*e*/) {
    __asm {
        sub esp, 0x5c
        push ebx
        mov ebx, dword ptr [esp + 0x64]
        push ebp
        push esi
        mov esi, dword ptr [ebx + 0xc]
        push edi
        or esi, 0x1
        mov dword ptr [ebx + 0xc], esi
        mov ecx, dword ptr ds:[0x5b46fc]
        xor esi, esi
        mov dword ptr ds:[0x5b46c4], esi
        mov eax, dword ptr [ebx + 0x30]
        mov ebp, dword ptr [ecx + 0x14]
        mov edx, dword ptr [ecx + 0x18]
        shl eax, 0x2
        add ebp, eax
        add edx, eax
        mov eax, dword ptr [ebx + 0x2c]
        mov dword ptr [esp + 0x30], edx
        cmp eax, esi
        mov dword ptr [esp + 0x20], esi
        jbe L_49fc4e
        mov ecx, ebp
        lea eax, [eax*0x4 - 0x4]
        sub ecx, edx
        mov edi, edx
        mov dword ptr [esp + 0x34], ecx
        jmp L_49f5c0
    L_49f5b8:
        mov ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x30]
    L_49f5c0:
        mov ecx, dword ptr [ecx + edi*0x1]
        mov esi, dword ptr [eax + ebp*0x1]
        add ecx, 0x10
        add esi, 0x10
        fld dword ptr [ecx]
        fsub dword ptr [esi]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x3c]
        fchs
        fstp dword ptr [esp + 0x58]
        fld dword ptr ds:[0x5b467c]
        fmul dword ptr [esp + 0x58]
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr [esp + 0x40]
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x54], eax
        faddp st(1), st
        fst dword ptr [esp + 0x28]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fb02
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr ds:[0x5b4688]
        fsub dword ptr [esi]
        fstp dword ptr [esp + 0x48]
        fld dword ptr ds:[0x5b468c]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr ds:[0x5b4698]
        fsub dword ptr [esi]
        fld dword ptr ds:[0x5b469c]
        fsub dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x40]
        faddp st(1), st
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x58]
        fxch st(1)
        fmul dword ptr [esp + 0x40]
        faddp st(1), st
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        fld dword ptr ds:[0x5b46b4]
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x70]
        fcom dword ptr [esp + 0x70]
        fnstsw ax
        test ah, 0x1
        jnz L_49f6ce
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        fcomp dword ptr [esp + 0x70]
        fnstsw ax
        test ah, 0x1
        jnz L_49f6ce
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fb00
    L_49f6ce:
        fld dword ptr ds:[0x5b4688]
        fsub dword ptr [ecx]
        fld dword ptr ds:[0x5b468c]
        fsub dword ptr [ecx + 0x4]
        fld dword ptr ds:[0x5b6c94]
        fmul dword ptr [esp + 0x4c]
        fld dword ptr ds:[0x5b6c90]
        fmul dword ptr [esp + 0x48]
        faddp st(1), st
        fstp dword ptr [esp + 0x18]
        fld st(0)
        fmul dword ptr ds:[0x5b6c94]
        fld st(2)
        fmul dword ptr ds:[0x5b6c90]
        faddp st(1), st
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x5b46b4]
        fnstsw ax
        test ah, 0x1
        jnz L_49f752
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x5b46b4]
        fnstsw ax
        test ah, 0x1
        jnz L_49f752
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fafc
    L_49f752:
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x48]
        faddp st(1), st
        fstp dword ptr [esp + 0x2c]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fstp dword ptr [esp + 0x38]
        fstp st(0)
        fstp st(0)
        fcomp dword ptr [esp + 0x70]
        fnstsw ax
        test ah, 0x1
        jz L_49f893
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fcom dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x41
        jnz L_49f811
        fcomp dword ptr [esp + 0x24]
        fnstsw ax
        test ah, 0x1
        jz L_49f813
        mov eax, dword ptr [edi]
        mov ecx, eax
        and ecx, dword ptr ds:[0x56a858]
        test cl, 0x3
        jnz L_49fb52
        mov ecx, dword ptr ds:[0x5b46f4]
        shr eax, 0x16
        and eax, 0xf
        cmp eax, ecx
        ja L_49fb52
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fb02
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jnz L_49fb2a
        jmp L_49fb02
    L_49f811:
        fstp st(0)
    L_49f813:
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr ds:[0x5b46b4]
        fnstsw ax
        test ah, 0x1
        jnz L_49f835
        fld dword ptr [esp + 0x38]
        fcomp dword ptr ds:[0x5b46b4]
        fnstsw ax
        test ah, 0x1
        jz L_49f893
    L_49f835:
        mov eax, dword ptr [edi]
        mov ecx, eax
        and ecx, dword ptr ds:[0x56a858]
        test cl, 0x3
        jnz L_49fb52
        mov ecx, dword ptr ds:[0x5b46f4]
        shr eax, 0x16
        and eax, 0xf
        cmp eax, ecx
        ja L_49fb52
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fb02
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jnz L_49fb30
        jmp L_49fb02
    L_49f893:
        fld dword ptr [esp + 0x28]
        fst dword ptr [esp + 0x70]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49f967
        mov edx, dword ptr [esp + 0x24]
        push edx
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fmul dword ptr ds:[0x5b7480]
        add esp, 0x4
        fsub dword ptr [esp + 0x10]
        fdiv dword ptr [esp + 0x70]
        fst dword ptr [esp + 0x70]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jnz L_49f967
        fld dword ptr [esp + 0x70]
        fcomp dword ptr ds:[0x55c30c]  // g_volume_max
        fnstsw ax
        test ah, 0x41
        jz L_49f967
        fld dword ptr [esp + 0x70]
        fcomp dword ptr ds:[0x5b46f8]
        fnstsw ax
        test ah, 0x1
        jz L_49f967
        fld dword ptr [esp + 0x70]
        fmul dword ptr ds:[0x5b4678]
        fld dword ptr [esp + 0x70]
        fmul dword ptr ds:[0x5b467c]
        fstp dword ptr [esp + 0x64]
        fadd dword ptr ds:[0x5b4688]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x64]
        fadd dword ptr ds:[0x5b468c]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x60]
        fsub dword ptr [esi]
        fld dword ptr [esp + 0x64]
        fsub dword ptr [esi + 0x4]
        fmul dword ptr [esp + 0x40]
        fxch st(1)
        fmul dword ptr [esp + 0x3c]
        faddp st(1), st
        fcom dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jnz L_49f965
        fcomp dword ptr [esp + 0x24]
        fnstsw ax
        test ah, 0x41
        jnz L_49faa3
        jmp L_49f967
    L_49f965:
        fstp st(0)
    L_49f967:
        fld dword ptr ds:[0x5b467c]
        fmul dword ptr [esp + 0x4c]
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr [esp + 0x48]
        faddp st(1), st
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr ds:[0x5b46b4]
        fld dword ptr [esp + 0x70]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x41
        jnz L_49f9db
        fcom dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fb00
        fld dword ptr [esp + 0x70]
        fmul dword ptr [esp + 0x70]
        fxch st(1)
        fmul dword ptr ds:[0x5b6c88]
        fsubp st(1), st
        fst dword ptr [esp + 0x24]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jnz L_49fb02
        mov eax, dword ptr [esp + 0x24]
        push eax
        jmp L_49fa14
    L_49f9db:
        fld dword ptr [esp + 0x70]
        fmul dword ptr [esp + 0x70]
        fld st(1)
        fmul dword ptr ds:[0x5b6c88]
        fsubp st(1), st
        fst dword ptr [esp + 0x24]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jnz L_49fb00
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fa3d
        mov ecx, dword ptr [esp + 0x24]
        push ecx
    L_49fa14:
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fsub dword ptr [esp + 0x74]
        add esp, 0x4
        fmul dword ptr ds:[0x5b46cc]
        fst dword ptr [esp + 0x70]
        fcomp dword ptr ds:[0x5b46f8]
        fnstsw ax
        test ah, 0x1
        jz L_49fb02
        jmp L_49fa73
    L_49fa3d:
        fld dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x24]
        fchs
        fstp dword ptr [esp + 0x70]
        push edx
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fsubr dword ptr [esp + 0x74]
        add esp, 0x4
        fmul dword ptr ds:[0x5b46cc]
        fst dword ptr [esp + 0x70]
        fcomp dword ptr ds:[0x5b46f8]
        fnstsw ax
        test ah, 0x1
        jz L_49fb02
    L_49fa73:
        fld dword ptr [esp + 0x70]
        fmul dword ptr ds:[0x5b4678]
        fld dword ptr [esp + 0x70]
        fmul dword ptr ds:[0x5b467c]
        fstp dword ptr [esp + 0x64]
        fadd dword ptr ds:[0x5b4688]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x64]
        fadd dword ptr ds:[0x5b468c]
        fstp dword ptr [esp + 0x64]
    L_49faa3:
        mov eax, dword ptr [edi]
        mov edx, dword ptr ds:[0x56a858]
        mov ecx, eax
        and ecx, edx
        test cl, 0x3
        jnz L_49fbdc
        mov ecx, dword ptr ds:[0x5b46f4]
        shr eax, 0x16
        and eax, 0xf
        cmp eax, ecx
        ja L_49fbdc
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jz L_49fb02
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]  // g_volume_min
        fnstsw ax
        test ah, 0x1
        jnz L_49fbd3
        jmp L_49fb02
    L_49fafc:
        fstp st(0)
        fstp st(0)
    L_49fb00:
        fstp st(0)
    L_49fb02:
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr [ebx + 0x2c]
        add edi, 0x4
        lea eax, [ecx*0x4 + 0x0]
        inc ecx
        cmp ecx, edx
        mov dword ptr [esp + 0x20], ecx
        jc L_49f5b8
        pop edi
        pop esi
        mov eax, ebx
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_49fb2a:
        mov dword ptr ds:[0x5b6c8c], ebx
    L_49fb30:
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [edx + eax*0x4]
        shr ecx, 0x2
        and ecx, 0xfffff
        push ecx
        push ebx
        mov eax, 0x49ec20
        call eax  // FUN_0049ec20
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    L_49fb52:
        mov eax, dword ptr ds:[0x5b468c]
        mov edx, dword ptr ds:[0x5b4688]
        mov ecx, dword ptr ds:[0x5b4690]
        mov dword ptr ds:[0x5b46ec], eax
        mov eax, dword ptr ds:[0x5b46e4]
        mov dword ptr ds:[0x5b46e8], edx
        mov edx, dword ptr [esp + 0x54]
        inc eax
        mov dword ptr ds:[0x5b46f0], ecx
        mov ecx, dword ptr [esp + 0x5c]
        mov dword ptr ds:[0x5b46e4], eax
        mov eax, dword ptr [esp + 0x58]
        mov dword ptr ds:[0x5b46f8], 0x0
        mov dword ptr ds:[0x5b46c4], 0x1
        mov dword ptr ds:[0x5b46b8], edx
        mov dword ptr ds:[0x5b46bc], eax
        mov dword ptr ds:[0x5b46c0], ecx
        mov edx, dword ptr [esi]
        mov dword ptr ds:[0x5b46d8], edx
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr ds:[0x5b46dc], eax
        mov ecx, dword ptr [esi + 0x8]
        pop edi
        pop esi
        mov eax, ebx
        pop ebp
        mov dword ptr ds:[0x5b46e0], ecx
        pop ebx
        add esp, 0x5c
        ret
    L_49fbd3:
        mov edx, dword ptr [esp + 0x30]
        jmp L_49fb30
    L_49fbdc:
        mov eax, dword ptr [esp + 0x64]
        mov edx, dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x68]
        mov dword ptr ds:[0x5b46ec], eax
        mov eax, dword ptr ds:[0x5b46e4]
        mov dword ptr ds:[0x5b46e8], edx
        mov edx, dword ptr [esp + 0x70]
        inc eax
        mov dword ptr ds:[0x5b46f0], ecx
        mov ecx, dword ptr [esp + 0x58]
        mov dword ptr ds:[0x5b46f8], edx
        mov edx, dword ptr [esp + 0x5c]
        mov dword ptr ds:[0x5b46e4], eax
        mov eax, dword ptr [esp + 0x54]
        mov dword ptr ds:[0x5b46c4], 0x0
        mov dword ptr ds:[0x5b46b8], eax
        mov dword ptr ds:[0x5b46bc], ecx
        mov dword ptr ds:[0x5b46c0], edx
        mov eax, dword ptr [esi]
        mov dword ptr ds:[0x5b46d8], eax
        mov ecx, dword ptr [esi + 0x4]
        mov dword ptr ds:[0x5b46dc], ecx
        mov edx, dword ptr [esi + 0x8]
        mov dword ptr ds:[0x5b46e0], edx
    L_49fc4e:
        pop edi
        pop esi
        mov eax, ebx
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x49f560, fn_49f560, "83 ec 5c 53 8b 5c 24 64");

// Strahltest mit Abgleiten: Start p5, Ziel p6, Radius r in die Globals ab 0x5b4678, Maske a11 über 0x488510, dann bis
// zu fünf Runden Knoten markieren (0x49ed70, 0x488ee0, 0x49ed00); bei Treffer (0x5b46e4) entlang der Normale 0x5b46b8
// abgleiten und Richtung p9 anpassen. Ergebnis p8 (Endpunkt), *hit = 1 bei Treffer in der ersten Runde, Rückgabe
// Endknoten (0x488f40). x87 naked asm 1:1 (wie 0x4a0350).
// FUNCTION: STTA 0x49fc60
__declspec(naked) int __cdecl fn_49fc60(void* /*ctx*/, int /*node*/, int /*radius*/, int /*max_level*/, void* /*p5*/,
                                        void* /*p6*/, void* /*p7*/, void* /*p8*/, void* /*p9*/, int* /*hit*/,
                                        int /*a11*/) {
    __asm {
        sub esp, 0x24
        mov eax, dword ptr [esp + 0x50]
        push ebx
        push ebp
        push esi
        push edi
        push eax
        mov eax, 0x488510
        call eax  // global_56a858_exchange
        mov dword ptr [esp + 0x64], eax
        mov eax, dword ptr [esp + 0x60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_49fc84
        mov dword ptr [eax], ebp
    L_49fc84:
        mov ebx, dword ptr [esp + 0x38]
        mov ecx, dword ptr [esp + 0x48]
        mov esi, dword ptr [esp + 0x4c]
        mov dword ptr ds:[0x5b46d0], ebp  // x7_g_5b46d0
        mov dword ptr ds:[0x5b46fc], ebx
        mov edx, dword ptr [ecx]
        fld dword ptr [esp + 0x40]
        mov dword ptr ds:[0x5b4688], edx
        mov eax, dword ptr [ecx + 0x4]
        fmul dword ptr [esp + 0x40]
        mov dword ptr ds:[0x5b468c], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov edx, esi
        mov dword ptr ds:[0x5b4690], ecx
        mov eax, dword ptr [edx]
        mov dword ptr ds:[0x5b4698], eax
        mov eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr ds:[0x5b469c], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr ds:[0x5b7480], eax
        fstp dword ptr ds:[0x5b46b4]
        fld dword ptr ds:[0x5b4698]
        fsub dword ptr ds:[0x5b4688]
        mov dword ptr ds:[0x5b46a0], edx
        fstp dword ptr ds:[0x5b4678]
        fld dword ptr ds:[0x5b469c]
        fsub dword ptr ds:[0x5b468c]
        fst dword ptr ds:[0x5b467c]
        fmul dword ptr ds:[0x5b467c]
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr ds:[0x5b4678]
        faddp st(1), st
        fstp dword ptr ds:[0x5b6c88]
        fld dword ptr ds:[0x55c30c]  // g_volume_max
        fdiv dword ptr ds:[0x5b6c88]
        mov ecx, dword ptr ds:[0x5b6c88]
        push ecx
        fstp dword ptr ds:[0x5b46cc]
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fstp dword ptr ds:[0x5b747c]
        fld dword ptr ds:[0x5b4678]
        fchs
        fld dword ptr ds:[0x5b467c]
        fdiv dword ptr ds:[0x5b747c]
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr ds:[0x5b46f8], 0x3f800000
        mov dword ptr ds:[0x5b46e4], ebp
        mov dword ptr ds:[0x5b46f4], edx
        mov edi, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x44], ebp
        push edi
        fstp dword ptr ds:[0x5b6c90]
        fdiv dword ptr ds:[0x5b747c]
        fstp dword ptr ds:[0x5b6c94]
        mov eax, dword ptr [esi]
        mov dword ptr ds:[0x5b46e8], eax
        mov ecx, dword ptr [esi + 0x4]
        mov eax, dword ptr [esp + 0x5c]
        mov dword ptr ds:[0x5b46ec], ecx
        mov edx, dword ptr [esi + 0x8]
        mov ecx, dword ptr ds:[0x5b4688]
        mov esi, dword ptr [esp + 0x60]
        mov dword ptr ds:[0x5b46f0], edx
        mov dword ptr [eax], ecx
        mov edx, dword ptr ds:[0x5b468c]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr ds:[0x5b4690]
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [eax + 0x8], ecx
        mov eax, esi
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, 0x49ed70
        call eax  // FUN_0049ed70
        push edi
        push ebx
        mov eax, 0x488ee0
        call eax  // clear_flag1_rec_488ee0
        mov eax, dword ptr ds:[0x5b46e4]
        add esp, 0x10
        cmp eax, ebp
        jz L_49fe10
        mov eax, dword ptr [esp + 0x5c]
        cmp eax, ebp
        jz L_49fe09
        mov dword ptr [eax], 0x1
    L_49fe09:
        push 0x5b46e8
        jmp L_49fe15
    L_49fe10:
        push 0x5b4698
    L_49fe15:
        push edi
        mov eax, 0x49ed00
        call eax  // plane_table_find_49ed00
        mov edi, eax
        mov eax, dword ptr ds:[0x5b46e4]
        add esp, 0x8
        cmp eax, ebp
        jz L_4a02dc
    L_49fe2d:
        mov ecx, dword ptr [esp + 0x40]
        cmp ecx, 0x3
        ja L_4a0329
        mov eax, dword ptr ds:[0x5b46c4]
        inc ecx
        cmp eax, ebp
        mov eax, dword ptr ds:[0x5b46c8]
        mov dword ptr [esp + 0x40], ecx
        jz L_4a00bc
        cmp eax, ebp
        jz L_49fe77
        mov eax, dword ptr ds:[0x5b46a8]
        mov ecx, dword ptr ds:[0x5b46ac]
        mov edx, dword ptr ds:[0x5b46b0]
        mov dword ptr ds:[0x5b46b8], eax
        mov dword ptr ds:[0x5b46bc], ecx
        mov dword ptr ds:[0x5b46c0], edx
    L_49fe77:
        fld dword ptr ds:[0x5b46bc]
        fmul dword ptr ds:[0x5b46bc]
        fld dword ptr ds:[0x5b46b8]
        fmul dword ptr ds:[0x5b46b8]
        push ecx
        faddp st(1), st
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fdivr dword ptr ds:[0x55c30c]  // g_volume_max
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(1)
        fstp dword ptr ds:[0x5b46b8]
        fld dword ptr ds:[0x5b46bc]
        fmul st, st(1)
        fstp dword ptr ds:[0x5b46bc]
        fstp st(0)
        fld dword ptr ds:[0x5b4688]
        fsub dword ptr ds:[0x5b46d8]
        fld dword ptr ds:[0x5b468c]
        fsub dword ptr ds:[0x5b46dc]
        fld dword ptr ds:[0x5b7480]
        fadd dword ptr ds:[0x55c5e8]  // g_5c5e8
        fld dword ptr ds:[0x5b46bc]
        fmul st, st(2)
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(4)
        faddp st(1), st
        fsubp st(1), st
        fstp st(2)
        fstp st(0)
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(1)
        fstp dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x5b46bc]
        fld dword ptr ds:[0x5b4688]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr ds:[0x5b4688]
        fld dword ptr ds:[0x5b468c]
        fadd st, st(1)
        fstp dword ptr ds:[0x5b468c]
        fstp st(0)
        fld dword ptr ds:[0x5b4698]
        fsub dword ptr ds:[0x5b4688]
        fld dword ptr ds:[0x5b469c]
        fsub dword ptr ds:[0x5b468c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr ds:[0x5b46bc]
        fmul dword ptr [esp + 0x24]
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(2)
        faddp st(1), st
        fsubr dword ptr ds:[0x55c5e8]  // g_5c5e8
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(1)
        fstp dword ptr [esp + 0x14]
        fld dword ptr ds:[0x5b46bc]
        fmul st, st(1)
        fstp dword ptr [esp + 0x18]
        fstp st(0)
        fadd dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        fld dword ptr ds:[0x5b4688]
        fadd st, st(1)
        fstp dword ptr ds:[0x5b4698]
        fstp st(0)
        fld dword ptr ds:[0x5b468c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr ds:[0x5b469c]
        fld dword ptr ds:[0x5b46bc]
        fmul dword ptr [esi + 0x4]
        fld dword ptr ds:[0x5b46b8]
        fmul dword ptr [esi]
        faddp st(1), st
        fsubr dword ptr ds:[0x55c7c0]
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(1)
        fstp dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x5b46bc]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        fld dword ptr ds:[0x5b4698]
        fsub dword ptr ds:[0x5b4688]
        fstp dword ptr ds:[0x5b4678]
        fld dword ptr ds:[0x5b469c]
        fsub dword ptr ds:[0x5b468c]
        fst dword ptr ds:[0x5b467c]
        fmul dword ptr ds:[0x5b467c]
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr ds:[0x5b4678]
        faddp st(1), st
        fstp dword ptr ds:[0x5b6c88]
        fld dword ptr ds:[0x55c30c]  // g_volume_max
        fdiv dword ptr ds:[0x5b6c88]
        mov eax, dword ptr ds:[0x5b6c88]
        push eax
        fstp dword ptr ds:[0x5b46cc]
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fstp dword ptr ds:[0x5b747c]
        fld dword ptr ds:[0x5b4678]
        fchs
        fld dword ptr ds:[0x5b467c]
        fdiv dword ptr ds:[0x5b747c]
        mov ecx, dword ptr ds:[0x5b4688]
        mov edx, dword ptr ds:[0x5b468c]
        mov eax, dword ptr ds:[0x5b4690]
        push 0x5b46e8
        push edi
        push ebx
        mov dword ptr ds:[0x5b46f8], 0x3f800000
        mov dword ptr ds:[0x5b46e4], ebp
        mov dword ptr ds:[0x5b46e8], ecx
        mov dword ptr ds:[0x5b46ec], edx
        mov dword ptr ds:[0x5b46f0], eax
        fstp dword ptr ds:[0x5b6c90]
        fdiv dword ptr ds:[0x5b747c]
        fstp dword ptr ds:[0x5b6c94]
        mov eax, 0x488f40
        call eax  // FUN_00488f40
        add esp, 0x14
        cmp eax, ebp
        jz L_4a029f
        mov edi, eax
        jmp L_4a029f
    L_4a00bc:
        cmp eax, ebp
        jz L_4a00e2
        mov ecx, dword ptr ds:[0x5b46a8]
        mov edx, dword ptr ds:[0x5b46ac]
        mov eax, dword ptr ds:[0x5b46b0]
        mov dword ptr ds:[0x5b46b8], ecx
        mov dword ptr ds:[0x5b46bc], edx
        mov dword ptr ds:[0x5b46c0], eax
    L_4a00e2:
        fld dword ptr ds:[0x5b46bc]
        fmul dword ptr ds:[0x5b46bc]
        fld dword ptr ds:[0x5b46b8]
        fmul dword ptr ds:[0x5b46b8]
        push ecx
        faddp st(1), st
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fdivr dword ptr ds:[0x55c30c]  // g_volume_max
        mov ecx, dword ptr ds:[0x5b46e8]
        mov edx, dword ptr ds:[0x5b46ec]
        mov eax, dword ptr ds:[0x5b46f0]
        mov dword ptr ds:[0x5b4688], ecx
        mov dword ptr ds:[0x5b468c], edx
        mov dword ptr ds:[0x5b4690], eax
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(1)
        fstp dword ptr ds:[0x5b46b8]
        fld dword ptr ds:[0x5b46bc]
        fmul st, st(1)
        fstp dword ptr ds:[0x5b46bc]
        fstp st(0)
        fld dword ptr ds:[0x5b4698]
        fsub dword ptr ds:[0x5b46e8]
        fld dword ptr ds:[0x5b469c]
        fsub dword ptr ds:[0x5b46ec]
        fstp dword ptr [esp + 0x24]
        fld dword ptr ds:[0x5b46bc]
        fmul dword ptr [esp + 0x24]
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(2)
        faddp st(1), st
        fsubr dword ptr ds:[0x55c5e8]  // g_5c5e8
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(1)
        fstp dword ptr [esp + 0x14]
        fld dword ptr ds:[0x5b46bc]
        fmul st, st(1)
        fstp dword ptr [esp + 0x18]
        fstp st(0)
        fadd dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        fld dword ptr ds:[0x5b46e8]
        fadd st, st(1)
        fstp dword ptr ds:[0x5b4698]
        fstp st(0)
        fld dword ptr ds:[0x5b46ec]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr ds:[0x5b469c]
        fld dword ptr ds:[0x5b46bc]
        fmul dword ptr [esi + 0x4]
        fld dword ptr ds:[0x5b46b8]
        fmul dword ptr [esi]
        faddp st(1), st
        fsubr dword ptr ds:[0x55c7c0]
        fld dword ptr ds:[0x5b46b8]
        fmul st, st(1)
        fstp dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x5b46bc]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esi]
        fstp dword ptr [esi]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        fld dword ptr ds:[0x5b4698]
        fsub dword ptr ds:[0x5b4688]
        fstp dword ptr ds:[0x5b4678]
        fld dword ptr ds:[0x5b469c]
        fsub dword ptr ds:[0x5b468c]
        fst dword ptr ds:[0x5b467c]
        fmul dword ptr ds:[0x5b467c]
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr ds:[0x5b4678]
        faddp st(1), st
        fstp dword ptr ds:[0x5b6c88]
        fld dword ptr ds:[0x55c30c]  // g_volume_max
        fdiv dword ptr ds:[0x5b6c88]
        mov ecx, dword ptr ds:[0x5b6c88]
        push ecx
        fstp dword ptr ds:[0x5b46cc]
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fstp dword ptr ds:[0x5b747c]
        fld dword ptr ds:[0x5b4678]
        fchs
        fld dword ptr ds:[0x5b467c]
        fdiv dword ptr ds:[0x5b747c]
        add esp, 0x8
        mov dword ptr ds:[0x5b46f8], 0x3f800000
        mov dword ptr ds:[0x5b46e4], ebp
        fstp dword ptr ds:[0x5b6c90]
        fdiv dword ptr ds:[0x5b747c]
        fstp dword ptr ds:[0x5b6c94]
    L_4a029f:
        push edi
        mov eax, 0x49ed70
        call eax  // FUN_0049ed70
        push edi
        push ebx
        mov eax, 0x488ee0
        call eax  // clear_flag1_rec_488ee0
        mov eax, dword ptr ds:[0x5b46e4]
        add esp, 0xc
        cmp eax, ebp
        jz L_4a02bf
        push 0x5b46e8
        jmp L_4a02c4
    L_4a02bf:
        push 0x5b4698
    L_4a02c4:
        push edi
        mov eax, 0x49ed00
        call eax  // plane_table_find_49ed00
        mov edi, eax
        mov eax, dword ptr ds:[0x5b46e4]
        add esp, 0x8
        cmp eax, ebp
        jnz L_49fe2d
    L_4a02dc:
        mov ecx, dword ptr [esp + 0x54]
        mov edx, dword ptr ds:[0x5b4698]
        mov dword ptr [ecx], edx
        mov eax, dword ptr ds:[0x5b469c]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr ds:[0x5b46a0]
        mov dword ptr [ecx + 0x8], edx
    L_4a02f9:
        mov eax, dword ptr [esp + 0x54]
        push eax
        push edi
        push ebx
        mov eax, 0x488f40
        call eax  // FUN_00488f40
        add esp, 0xc
        cmp eax, ebp
        jz L_4a0312
        cmp eax, edi
        jz L_4a0312
        mov edi, eax
    L_4a0312:
        mov ecx, dword ptr [esp + 0x60]
        push ecx
        mov eax, 0x488510
        call eax  // global_56a858_exchange
        add esp, 0x4
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_4a0329:
        cmp eax, ebp
        jz L_4a02dc
        mov edx, dword ptr [esp + 0x54]
        mov eax, dword ptr ds:[0x5b46e8]
        mov dword ptr [edx], eax
        mov ecx, dword ptr ds:[0x5b46ec]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr ds:[0x5b46f0]
        mov dword ptr [edx + 0x8], eax
        jmp L_4a02f9
    }
}
RE_HOOK(0x49fc60, fn_49fc60, "83 ec 24 8b 44 24 50 53");

namespace {
auto* const table_entry_set_b5_439cb0 = re::orig<int __cdecl()>(0x439cb0);
auto* const table_entry_c0_46db40 = re::orig<int __cdecl()>(0x46db40);
auto* const table_entry_c1_46f650 = re::orig<int __cdecl()>(0x46f650);
auto* const table_entry_register_ba_50ddc0 = re::orig<int __cdecl()>(0x50ddc0);
auto* const table_register_bb_5173c0 = re::orig<int __cdecl()>(0x5173c0);
auto* const table_entry_df_solarcollector_474720 = re::orig<int __cdecl()>(0x474720);
auto* const table_entry_e0_472110 = re::orig<int __cdecl()>(0x472110);
auto* const table_entry_e2_46dfe0 = re::orig<int __cdecl()>(0x46dfe0);
auto* const table_entry_e3_nervegas_463b30 = re::orig<int __cdecl()>(0x463b30);
auto* const table_entry_e4_novabomb_464270 = re::orig<int __cdecl()>(0x464270);
auto* const table_register_b8_514520 = re::orig<int __cdecl()>(0x514520);
auto* const table_entry_ea_455450 = re::orig<int __cdecl()>(0x455450);
auto* const table_entry_ec_46a370 = re::orig<int __cdecl()>(0x46a370);
auto* const table_entry_ed_468b30 = re::orig<int __cdecl()>(0x468b30);
auto* const table_entry_ee_45a820 = re::orig<int __cdecl()>(0x45a820);
auto* const table_entry_ef_470370 = re::orig<int __cdecl()>(0x470370);
auto* const table_entry_f0_4770f0 = re::orig<int __cdecl()>(0x4770f0);
auto* const table_entry_c2_474890 = re::orig<int __cdecl()>(0x474890);
auto* const table_entry_set_f5_41e3c0 = re::orig<int __cdecl()>(0x41e3c0);
auto* const table_entry_a3_45ede0 = re::orig<int __cdecl()>(0x45ede0);
auto* const table_entry_set_f6_40e130 = re::orig<int __cdecl()>(0x40e130);
auto* const table_entry_f7_poptarget_473aa0 = re::orig<int __cdecl()>(0x473aa0);
auto* const table_entry_set_85_43fa90 = re::orig<int __cdecl()>(0x43fa90);
auto* const table_entry_set_86_4313e0 = re::orig<int __cdecl()>(0x4313e0);

struct TableEntryInit {
    int id;
    uint32_t callback;
    int size;
};
// Einträge von 0x499db0 vor dem Aufruf von 0x439cb0 (Wort 2 jeweils 4, Wort 4 und Byte ab Wort 5 jeweils 0).
// clang-format off
const TableEntryInit k_entries_499db0_a[] = {
    {0xc8, 0x413930, 0x318},
    {0xc9, 0x416810, 0x304},
    {0xca, 0x410cf0, 0x308},
    {0xcb, 0x40e1c0, 0x314},
    {0xcc, 0x41b920, 0x30c},
    {0xd5, 0x40b930, 0x2fc},
    {0xe5, 0x40a2b0, 0x284},
    {0xcd, 0x418ed0, 0x304},
    {0x8c, 0x440190, 0x314},
    {0x8d, 0x4427b0, 0x19c},
    {0x8e, 0x443c90, 0x178},
    {0x8f, 0x444bf0, 0x190},
    {0x90, 0x445dc0, 0x180},
    {0x91, 0x446f20, 0x250},
    {0x92, 0x44fc80, 0x194},
    {0x93, 0x450da0, 0x18c},
    {0x94, 0x44a700, 0x180},
    {0x95, 0x44b840, 0x1a0},
    {0x96, 0x44cdc0, 0x180},
    {0x97, 0x44dd00, 0x1c0},
    {0x98, 0x448e60, 0x188},
    {0x99, 0x448230, 0x17c},
    {0xd4, 0x45e770, 0x18},
    {0x9a, 0x46c360, 0x14},
    {0x9b, 0x4601e0, 0x10},
    {0x9c, 0x462c80, 0x4c},
    {0x9d, 0x461ef0, 0x168},
    {0x9e, 0x45dcf0, 0x50},
    {0x9f, 0x4651c0, 0x188},
    {0xa0, 0x468f70, 0x174},
    {0xa1, 0x467470, 0x44},
    {0xa2, 0x45f7a0, 0x80},
    {0xa4, 0x46c1e0, 0x78},
    {0xa5, 0x461110, 0x5c},
    {0xa6, 0x45b800, 0x4},
    {0xa7, 0x45b580, 0x80},
    {0xa8, 0x45bb50, 0x30},
    {0xa9, 0x45c2c0, 0x78},
    {0xaa, 0x45cdd0, 0x54},
    {0xab, 0x45d1f0, 0xc},
    {0xac, 0x45c490, 0x4},
    {0xad, 0x456710, 0x3c},
    {0xae, 0x456ad0, 0x78},
    {0xaf, 0x4577f0, 0x60},
    {0xb0, 0x453ec0, 0x60},
    {0xb2, 0x451d10, 0x98},
    {0xb3, 0x4537c0, 0x1b0},
    {0xb4, 0x46ced0, 0x4},
};
// clang-format on
// Einträge von 0x499db0 nach dem Aufruf von 0x439cb0.
// clang-format off
const TableEntryInit k_entries_499db0_b[] = {
    {0xbc, 0x472440, 0x6c},
    {0xbd, 0x475760, 0x14},
    {0xbe, 0x46d730, 0x380},
    {0xbf, 0x471d50, 0x1c},
    {0xd7, 0x478510, 0x8c},
    {0xd8, 0x46b9d0, 0x10},
    {0xd9, 0x4526a0, 0x70},
    {0xdc, 0x463580, 0x10},
    {0xdd, 0x455b60, 0x58},
    {0xda, 0x465cd0, 0x180},
    {0xdb, 0x466ef0, 0x8},
    {0xde, 0x413700, 0xc},
};
// clang-format on
}  // namespace

// 60 Tabelleneinträge über 0x537960 eintragen (dazwischen 0x439cb0), danach 25 weitere Registrierfunktionen. Der
// Eintragspuffer wird wie im Original zwischen den Einträgen nicht geleert, gesetzt werden nur Wort 0 bis 4 und das
// erste Byte ab Wort 5. Rückgabe: Ergebnis der letzten Registrierung (0x4313e0).
// FUNCTION: STTA 0x499db0
int __cdecl fn_499db0() {
    TableEntry e = {};
    auto put = [&e](const TableEntryInit& t) {
        e.w[0] = t.id;
        e.w[1] = static_cast<int>(t.callback);
        e.w[2] = 4;
        e.w[3] = t.size;
        e.w[4] = 0;
        reinterpret_cast<uint8_t*>(&e.w[5])[0] = 0;
        table_entry_set_537960(e);
    };
    for (const TableEntryInit& t : k_entries_499db0_a) put(t);
    table_entry_set_b5_439cb0();
    for (const TableEntryInit& t : k_entries_499db0_b) put(t);
    table_entry_c0_46db40();
    table_entry_c1_46f650();
    table_entry_register_ba_50ddc0();
    table_register_bb_5173c0();
    table_entry_df_solarcollector_474720();
    table_entry_e0_472110();
    table_entry_e2_46dfe0();
    table_entry_e3_nervegas_463b30();
    table_entry_e4_novabomb_464270();
    table_register_b8_514520();
    table_entry_ea_455450();
    table_entry_set_eb_494c90();
    table_entry_ec_46a370();
    table_entry_ed_468b30();
    table_entry_ee_45a820();
    table_entry_ef_470370();
    table_entry_f0_4770f0();
    table_entry_c2_474890();
    table_entry_set_f5_41e3c0();
    table_entry_a3_45ede0();
    table_entry_set_f6_40e130();
    table_entry_f7_poptarget_473aa0();
    table_entry_set_82_490780();
    table_entry_set_85_43fa90();
    return table_entry_set_86_4313e0();
}
RE_HOOK(0x499db0, fn_499db0, "83 ec 34 53 55 56 57 33 c9");
