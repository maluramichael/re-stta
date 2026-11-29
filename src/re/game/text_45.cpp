// Nachbauten aus dem Adressbereich 0x450000 bis 0x45ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// FUNCTION: STTA 0x452650
int __cdecl obj_mark_flag40_452650(int* p) {
    int q = p[1];
    if (!q) return 0;
    p[0] = 0;
    at<uint32_t>(reinterpret_cast<void*>(q), 0xc) |= 0x40;
    return 1;
}
RE_HOOK(0x452650, obj_mark_flag40_452650, "8b 4c 24 04 8b 41 04");

// Drei Werte (12 Byte) von q nach p+0x14 kopieren.
// FUNCTION: STTA 0x4554b0
int __cdecl copy_vec3_to_14_4554b0(void* p, const int* q) {
    int* d = &at<int>(p, 0x14);
    d[0] = q[0];
    d[1] = q[1];
    d[2] = q[2];
    return 1;
}
RE_HOOK(0x4554b0, copy_vec3_to_14_4554b0, "8b 44 24 04 8b 4c 24 08");

// FUNCTION: STTA 0x4592c0
int __cdecl reset_fields_4592c0(void* p) {
    at<int>(p, 0x24) = 0;
    at<int>(p, 0x2c) = 0;
    at<int>(p, 0) = 0;
    at<uint32_t>(p, 0x3c) = 0x3f800000;  // 1.0f
    at<int>(p, 0x18) = 0;
    return 1;
}
RE_HOOK(0x4592c0, reset_fields_4592c0, "8b 44 24 04 33 c9");

// Wert je Kennung: 0x28 (0xd bis 0xf, 0x12, 0x13, 0x17, 0x1a), 0x14 (0x10, 0x11, 0x14, 0x18, 0x1b), sonst 0.
// FUNCTION: STTA 0x453770
int __cdecl id_value_453770(int id) {
    switch (id) {
        case 0xd: case 0xe: case 0xf: case 0x12: case 0x13: case 0x17: case 0x1a:
            return 0x28;
        case 0x10: case 0x11: case 0x14: case 0x18: case 0x1b:
            return 0x14;
        default:
            return 0;
    }
}
RE_HOOK(0x453770, id_value_453770, "8b 44 24 04 83 c0 f3 83 f8 0e");

// Skalarprodukt (a - c) * b >= Konstante bei 0x55c324 (x87 bitgleich; NaN ergibt 0).
// FUNCTION: STTA 0x45b210
__declspec(naked) int __cdecl dot_ge_45b210(const float* a, const float* b, const float* c) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 0xc]
        mov edx, [esp + 8]
        fld dword ptr [eax + 8]
        fsub dword ptr [ecx + 8]
        fmul dword ptr [edx + 8]
        fld dword ptr [eax + 4]
        fsub dword ptr [ecx + 4]
        fmul dword ptr [edx + 4]
        faddp st(1), st(0)
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fmul dword ptr [edx]
        faddp st(1), st(0)
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 1
        jnz Lzero
        mov eax, 1
        ret
    Lzero:
        xor eax, eax
        ret
    }
}
RE_HOOK(0x45b210, dot_ge_45b210, "8b 44 24 04 8b 4c 24 0c 8b 54 24 08");

// Id aus q+0x10 in die Liste (bis 15 Einträge, Zähler +0x7c, Id-Feld ab +4, Zusatzfeld ab +0x40) aufnehmen.
// 0, wenn die Id schon drin ist, sonst 1 (auch wenn die Liste voll ist).
// FUNCTION: STTA 0x45b4a0
int __cdecl id_list_add_45b4a0(void* p, void* q) {
    int n = at<int>(p, 0x7c);
    int key = at<int>(q, 0x10);
    for (int i = 0; i < n; i++) {
        if (at<int>(p, 4 + i * 4) == key) return 0;
    }
    if (n < 15) {
        at<int>(p, 4 + n * 4) = key;
        at<int>(p, 0x40 + at<int>(p, 0x7c) * 4) = 0;
        at<int>(p, 0x7c) = at<int>(p, 0x7c) + 1;
    }
    return 1;
}
RE_HOOK(0x45b4a0, id_list_add_45b4a0, "8b 44 24 04 53 8b 5c 24 0c");
