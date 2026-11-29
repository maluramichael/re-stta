// Nachbauten aus dem Adressbereich 0x500000 bis 0x50ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const heap_alloc_zero = re::orig<void* __cdecl(void* heap, int size)>(0x5323e0);
void*& g_main_heap = re::global<void*>(0x869d3c);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Legt einen 0x18 Byte großen Block aus dem Haupt-Heap an und hängt ihn bei +4 ein, 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x500800
int __cdecl alloc_block_field4_500800(void* p) {
    void* n = heap_alloc_zero(g_main_heap, 0x18);
    at<void*>(p, 4) = n;
    if (!n) return 0;
    at(n, 0) = 0;
    at(p, 0) = 0;
    return 1;
}
RE_HOOK(0x500800, alloc_block_field4_500800, "a1 3c 9d 86 00 6a 18 50");

// Index von v in der Tabelle ab +0x30 (Anzahl bei +0x80), sonst -1 wenn v dem Feld +0x14 entspricht, sonst -2.
// FUNCTION: STTA 0x503740
int __cdecl table30_index_of_503740(void* p, int v) {
    int n = at(p, 0x80);
    int i = 0;
    if (n > 0) {
        const int* t = reinterpret_cast<const int*>(static_cast<uint8_t*>(p) + 0x30);
        do {
            if (*t == v) return i;
            ++i;
            ++t;
        } while (i < n);
    }
    return (at(p, 0x14) == v) - 2;
}
RE_HOOK(0x503740, table30_index_of_503740, "56 8b 74 24 08 33 c0 57");

// 1, wenn v in der Tabelle ab +0x70 (Anzahl bei +0x6c, ohne Vorzeichen) steht.
// FUNCTION: STTA 0x50fda0
int __cdecl table70_contains_50fda0(void* p, int v) {
    uint32_t n = at<uint32_t>(p, 0x6c);
    const int* t = reinterpret_cast<const int*>(static_cast<uint8_t*>(p) + 0x70);
    for (uint32_t i = 0; i < n; ++i) {
        if (t[i] == v) return 1;
    }
    return 0;
}
RE_HOOK(0x50fda0, table70_contains_50fda0, "8b 4c 24 04 33 c0 56 8b 51 6c");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const unit_type_entry_w6 = re::orig<char** __cdecl(int)>(0x49b770);
}  // namespace

// Index (0 bis 0xd5) des Eintrags in der Einheitentabelle, dessen Name gleich name ist; sonst -1.
// FUNCTION: STTA 0x5036e0
int __cdecl unit_type_index_by_name_5036e0(const char* name) {
    for (uint32_t i = 0; i < 0xd6; i++) {
        const char* entry = *unit_type_entry_w6(static_cast<int>(i));
        if (strcmp(entry, name) == 0) return static_cast<int>(i);
    }
    return -1;
}
RE_HOOK(0x5036e0, unit_type_index_by_name_5036e0, "53 55 8b 6c 24 0c 56 57 33 ff");

// Richtung aus dem Vektor v (atan2(-x, y) * k + c) als Sinus und Kosinus in das Objekt +0x1c (+0x2c, +0x30), +0x24/+0x28 auf 0.
// FUNCTION: STTA 0x50bc20
__declspec(naked) void __cdecl set_heading_sin_cos_50bc20(void*, const float*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        push edi
        xor edi, edi
        cmp [esi + 0x1c], edi
        jz done
        mov eax, [esp + 0x10]
        mov ecx, [eax + 4]
        fld dword ptr [eax]
        push ecx
        push ecx
        fchs
        fstp dword ptr [esp]
        mov eax, 0x53c590
        call eax
        mov eax, 0x55c308
        fmul dword ptr [eax]
        mov edx, [esi + 0x1c]
        mov eax, 0x55c338
        fadd dword ptr [eax]
        mov [edx + 0x24], edi
        mov eax, [esi + 0x1c]
        mov [eax + 0x28], edi
        fstp dword ptr [esp + 0x14]
        mov edi, [esp + 0x14]
        push edi
        mov eax, 0x53c9e0
        call eax
        mov ecx, [esi + 0x1c]
        push edi
        fstp dword ptr [ecx + 0x2c]
        mov eax, 0x53c9d0
        call eax
        mov edx, [esi + 0x1c]
        add esp, 0x10
        fstp dword ptr [edx + 0x30]
    done:
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x50bc20, set_heading_sin_cos_50bc20, "56 8b 74 24 08 57 33 ff 39 7e 1c");
