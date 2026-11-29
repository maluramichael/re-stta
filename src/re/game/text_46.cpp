// Nachbauten aus dem Adressbereich 0x460000 bis 0x46ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
float& g_volume_max = re::global<float>(0x55c30c);
}  // namespace

// Erster Knoten der Liste ab +0xe0: Feld +0x98 um g_volume_max verringern.
// FUNCTION: STTA 0x46b940
void* __cdecl first_sub_98_46b940(void* p) {
    void* n = list_first(static_cast<uint8_t*>(p) + 0xe0);
    if (n) at<float>(n, 0x98) = at<float>(n, 0x98) - g_volume_max;
    return n;
}
RE_HOOK(0x46b940, first_sub_98_46b940, "8b 44 24 04 05 e0 00 00 00 50");

// +0x36c += frame_seconds_avg() * +0x370; ab +0x368 wird auf diesen Wert begrenzt, dann 1 (x87 bitgleich).
// FUNCTION: STTA 0x46d090
__declspec(naked) int __cdecl timer_advance_46d090(void* p) {
    __asm {
        push esi
        mov esi, [esp + 8]
        mov eax, 0x533f10
        call eax
        fmul dword ptr [esi + 0x370]
        fadd dword ptr [esi + 0x36c]
        fst dword ptr [esi + 0x36c]
        fcomp dword ptr [esi + 0x368]
        fnstsw ax
        test ah, 1
        jnz Lzero
        mov eax, [esi + 0x368]
        mov [esi + 0x36c], eax
        mov eax, 1
        pop esi
        ret
    Lzero:
        xor eax, eax
        pop esi
        ret
    }
}
RE_HOOK(0x46d090, timer_advance_46d090, "56 8b 74 24 08 e8 76 6e 0c 00");

namespace {
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const list_remove_46 = re::orig<int __cdecl(void*)>(0x53c030);
auto* const send_114_49ae00 = re::orig<int __cdecl(void*)>(0x49ae00);
auto* const input_dispatch_46 = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
float& g_volume_min = re::global<float>(0x55c324);
float& g_5c5e8 = re::global<float>(0x55c5e8);
}  // namespace

// Wert +0x98 des ersten Knotens der Liste ab +0xe0 (sonst g_volume_min); out bekommt dann den Eintrag +0x58 + Index*0x9c
// der Tabelle aus global_5b7b3c.
// FUNCTION: STTA 0x46b8f0
float __cdecl first_value_46b8f0(void* p, int* out) {
    void* n = list_first(static_cast<uint8_t*>(p) + 0xe0);
    if (!n) return g_volume_min;
    if (out) {
        int t = global_5b7b3c_get();
        *out = at<int>(reinterpret_cast<void*>(t), 0x58 + at<int>(n, 0x1c) * 0x9c);
    }
    return at<float>(n, 0x98);
}
RE_HOOK(0x46b8f0, first_value_46b8f0, "8b 44 24 04 56 05 e0 00 00 00");

// Erster Knoten der Liste ab (*pp)+0xe0: ist der Wert +0x98 nicht über der Schwelle (NaN zählt als nicht darüber),
// Knoten aushängen und Nachricht 0x114 senden; dann Nachricht 0x244 an (*pp)+0xcc. Liegt der Wert darüber: nichts.
// FUNCTION: STTA 0x46b970
int __cdecl first_node_expire_46b970(void** pp) {
    void* obj = *pp;
    void* n = list_first(static_cast<uint8_t*>(obj) + 0xe0);
    if (n) {
        if (at<float>(n, 0x98) > g_5c5e8) return 0;
        list_remove_46(n);
        send_114_49ae00(n);
    }
    return input_dispatch_46(at<int>(obj, 0xcc), 0x244, 0, 0);
}
RE_HOOK(0x46b970, first_node_expire_46b970, "56 57 8b 7c 24 0c 8b 07");
