// Nachbauten aus dem Adressbereich 0x540000 bis 0x54ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Gibt den Block bei +4 und den Block selbst frei (erstes Argument ungenutzt).
// FUNCTION: STTA 0x5407f0
void __cdecl free_block_and_field4_5407f0(int, void* p) {
    if (!p) return;
    heap_free(at<void*>(p, 4));
    heap_free(p);
}
RE_HOOK(0x5407f0, free_block_and_field4_5407f0, "56 8b 74 24 0c 85 f6");

// Setzt 0x5c6b90 auf v und 0x5c6b94 auf v*v, gibt den alten Wert von 0x5c6b90 zurück.
// FUNCTION: STTA 0x540cb0
float __cdecl set_value_and_square_540cb0(float v) {
    float& a = re::global<float>(0x5c6b90);
    float& b = re::global<float>(0x5c6b94);
    const float old = a;
    a = v;
    b = v * v;
    return old;
}
RE_HOOK(0x540cb0, set_value_and_square_540cb0, "d9 05 90 6b 5c 00 d9 44 24 04");

// Füllt n Bytes ab p von hinten nach vorn mit c, nullptr bleibt nullptr. Gibt p zurück.
// FUNCTION: STTA 0x5455a0
void* __cdecl fill_bytes_backward_5455a0(uint8_t* p, uint8_t c, int n) {
    if (!p) return nullptr;
    for (int i = n - 1; i >= 0; --i) p[i] = c;
    return p;
}
RE_HOOK(0x5455a0, fill_bytes_backward_5455a0, "8b 44 24 04 33 c9 85 c0");

namespace {
auto* const list_free_all_53bf50 = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const strncpy_54d500 = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
}  // namespace

// Nullt den Eintrag i der Tabelle bei +0xd8 und gibt die Liste i (Größe 8) der Tabelle bei +0xd4 frei.
// FUNCTION: STTA 0x542210
int __cdecl clear_slot_and_free_list_542210(void* p, int i) {
    if (!p) return 0;
    int* t = at<int*>(p, 0xd8);
    if (!t) return 0;
    if (t[i]) t[i] = 0;
    return list_free_all_53bf50(at<uint8_t*>(p, 0xd4) + i * 8);
}
RE_HOOK(0x542210, clear_slot_and_free_list_542210, "8b 54 24 04 33 c0 85 d2");

// Kopiert höchstens 0x20 Zeichen von s nach +0x148, ohne s wird das Feld auf leer gesetzt.
// FUNCTION: STTA 0x542720
char* __cdecl set_name_field_148_542720(void* p, const char* s) {
    if (s) return strncpy_54d500(static_cast<char*>(p) + 0x148, s, 0x20);
    at<uint8_t>(p, 0x148) = 0;
    return nullptr;
}
RE_HOOK(0x542720, set_name_field_148_542720, "8b 44 24 08 85 c0 74 16");

// ---- Welle 6, Paket 4 (65 bis 100 Byte)
namespace {
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
uint8_t*& g_spw_types = re::global<uint8_t*>(0x869d24);
uint32_t& g_pool_count_5d2900 = re::global<uint32_t>(0x5d2900);

// Anzahl der Felder (Typ-Eintrag 0x60 Byte, Feld +0x1c) des Objekts p; Felder 0x14 Byte ab p->+0xe0.
uint8_t* spw_field_ptr(uint8_t* p, uint32_t idx, int offset) {
    const uint32_t count = at<uint32_t>(g_spw_types, at<int>(p, 0x14) * 0x60 + 0x1c);
    if (idx >= count) return nullptr;
    return at<uint8_t*>(p, 0xe0) + idx * 0x14 + offset;
}
}  // namespace

// Setzt den Gleitkommawert idx (+8 im Feld) des Objekts p; 1 bei Erfolg, 0 bei fehlendem p oder idx außerhalb.
// FUNCTION: STTA 0x540280
int __cdecl spw_field_set_float_540280(uint8_t* p, uint32_t idx, float v) {
    if (!p) return 0;
    uint8_t* f = spw_field_ptr(p, idx, 8);
    if (!f) return 0;
    *reinterpret_cast<float*>(f) = v;
    return 1;
}
RE_HOOK(0x540280, spw_field_set_float_540280, "8b 4c 24 04 85 c9 75 03 33 c0 c3");

// Setzt Bits (OR) in Feld +0x10 des Eintrags idx; 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x540350
int __cdecl spw_field_flags_or_540350(uint8_t* p, uint32_t idx, uint32_t bits) {
    if (!p) return 0;
    uint8_t* f = spw_field_ptr(p, idx, 0x10);
    if (!f) return 0;
    *reinterpret_cast<uint32_t*>(f) |= bits;
    return 1;
}
RE_HOOK(0x540350, spw_field_flags_or_540350, "8b 4c 24 04 85 c9 75 03 33 c0 c3");

// Löscht Bits (AND NOT) in Feld +0x10 des Eintrags idx; 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5403a0
int __cdecl spw_field_flags_clear_5403a0(uint8_t* p, uint32_t idx, uint32_t bits) {
    if (!p) return 0;
    uint8_t* f = spw_field_ptr(p, idx, 0x10);
    if (!f) return 0;
    *reinterpret_cast<uint32_t*>(f) &= ~bits;
    return 1;
}
RE_HOOK(0x5403a0, spw_field_flags_clear_5403a0, "8b 4c 24 04 85 c9 75 03 33 c0 c3");

// Knoten der Liste p+0x28 mit Namen (+0x148) gleich name.
// FUNCTION: STTA 0x542750
void* __cdecl list_28_find_by_name_542750(uint8_t* p, const char* name) {
    void* n = list_first(p + 0x28);
    while (n) {
        if (_stricmp(reinterpret_cast<const char*>(static_cast<uint8_t*>(n) + 0x148), name) == 0) return n;
        n = list_next(p + 0x28, n);
    }
    return nullptr;
}
RE_HOOK(0x542750, list_28_find_by_name_542750, "8b 44 24 04 53 56 57 8d 78 28");

// Reserviert n Einträge (je 0x20 Byte, genullt) aus dem festen Pool bei 0x836700 (Zähler 0x5d2900, höchstens 0x1518); 0 wenn voll.
// FUNCTION: STTA 0x543460
void* __cdecl pool_alloc_zeroed_543460(uint32_t n) {
    const uint32_t used = g_pool_count_5d2900;
    const uint32_t total = used + n;
    if (total > 0x1518) return nullptr;
    uint8_t* base = &re::global<uint8_t>(0x836700);
    if (n) memset(base + used * 0x20, 0, n * 0x20);
    g_pool_count_5d2900 = total;
    return base + (total - n) * 0x20;
}
RE_HOOK(0x543460, pool_alloc_zeroed_543460, "a1 00 29 5d 00 8b 54 24 04 56");

// Gibt die Liste p+0x1dfc frei und die beiden Blöcke in 0x8627cc und 0x8627d0.
// FUNCTION: STTA 0x543c20
void __cdecl free_list_and_two_blocks_543c20(uint8_t* p) {
    list_free_all_53bf50(p + 0x1dfc);
    void*& a = re::global<void*>(0x8627cc);
    if (a) {
        heap_free(a);
        a = nullptr;
    }
    void*& b = re::global<void*>(0x8627d0);
    if (b) {
        heap_free(b);
        b = nullptr;
    }
}
RE_HOOK(0x543c20, free_list_and_two_blocks_543c20, "8b 44 24 04 05 fc 1d 00 00 50");

// strcpy: kopiert src samt Endnull nach dst, gibt dst zurück; 0 bei Nullzeiger.
// FUNCTION: STTA 0x5453b0
char* __cdecl strcpy_5453b0(char* dst, const char* src) {
    if (!dst || !src) return nullptr;
    int i = 0;
    while (src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
    return dst;
}
RE_HOOK(0x5453b0, strcpy_5453b0, "8b 4c 24 08 55 8b 6c 24 08 56");

// strncmp: vergleicht höchstens n Zeichen, Differenz als signed char; 0 bei Nullzeiger.
// FUNCTION: STTA 0x545470
int __cdecl strncmp_545470(const char* a, const char* b, uint32_t n) {
    if (!a || !b) return 0;
    uint32_t i = 0;
    if (n != 0) {
        do {
            if (a[i] != b[i] || a[i] == 0) break;
            i++;
        } while (i < n);
    }
    if (i == n) return 0;
    return static_cast<int>(a[i]) - static_cast<int>(b[i]);
}
RE_HOOK(0x545470, strncmp_545470, "55 8b 6c 24 0c 56 57 8b 7c 24 10");

// strcmp: Differenz der signed chars an der ersten Abweichung; 0 bei Nullzeiger.
// FUNCTION: STTA 0x5454f0
int __cdecl strcmp_5454f0(const char* a, const char* b) {
    if (!a || !b) return 0;
    int i = 0;
    while (a[i] == b[i] && a[i] != 0) i++;
    return static_cast<int>(a[i]) - static_cast<int>(b[i]);
}
RE_HOOK(0x5454f0, strcmp_5454f0, "53 8b 5c 24 08 55 56 8b 74 24 14");

// Kopiert n Bytes von hinten nach vorn, gibt dst zurück; 0 bei Nullzeiger.
// FUNCTION: STTA 0x545550
void* __cdecl memcpy_backward_545550(uint8_t* dst, const uint8_t* src, int n) {
    if (!dst || !src) return nullptr;
    for (int i = n - 1; i >= 0; i--) dst[i] = src[i];
    return dst;
}
RE_HOOK(0x545550, memcpy_backward_545550, "8b 54 24 08 56 57 8b 7c 24 0c");

// memcmp: Differenz der unsigned bytes an der ersten Abweichung; 0 bei Nullzeiger oder Gleichheit.
// FUNCTION: STTA 0x5455d0
int __cdecl memcmp_5455d0(const uint8_t* a, const uint8_t* b, uint32_t n) {
    if (!a || !b) return 0;
    uint32_t i = 0;
    if (n != 0) {
        do {
            if (a[i] != b[i]) break;
            i++;
        } while (i < n);
    }
    if (i == n) return 0;
    return static_cast<int>(a[i]) - static_cast<int>(b[i]);
}
RE_HOOK(0x5455d0, memcmp_5455d0, "8b 54 24 08 53 56 8b 74 24 0c");

// Binärsuche key in dem aufsteigend sortierten uint-Feld arr[count]; Rückgabe der Stelle oder -1, *ins = Einfügestelle.
// FUNCTION: STTA 0x545c50
int __cdecl binary_search_uint_545c50(const uint32_t* arr, int count, uint32_t key, int* ins) {
    int hi = count - 1;
    int lo = 0;
    *ins = 0;
    if (hi >= 0) {
        do {
            const int mid = (hi + lo) >> 1;
            const uint32_t v = arr[mid];
            if (key < v) {
                *ins = mid;
                hi = mid - 1;
            } else {
                if (key <= v) return mid;
                lo = mid + 1;
                *ins = lo;
            }
        } while (lo <= hi);
    }
    return -1;
}
RE_HOOK(0x545c50, binary_search_uint_545c50, "8b 44 24 08 53 55 56 57 8b 7c 24 20");

// Bitmaske des Knotens: Blatt (+8) liefert (+8)->+0xb4->+0x40, sonst ODER der Teilbäume +0x20 und +0x24; Ergebnis nach +0.
// FUNCTION: STTA 0x54a430
uint32_t __cdecl tree_mask_collect_54a430(uint32_t* n) {
    if (n[2] != 0) {
        const uint32_t v = at<uint32_t>(at<uint8_t*>(reinterpret_cast<void*>(n[2]), 0xb4), 0x40);
        n[0] = v;
        return v;
    }
    uint32_t r = 0;
    if (n[8] != 0) r = tree_mask_collect_54a430(reinterpret_cast<uint32_t*>(n[8]));
    if (n[9] != 0) r |= tree_mask_collect_54a430(reinterpret_cast<uint32_t*>(n[9]));
    n[0] = r;
    return r;
}
RE_HOOK(0x54a430, tree_mask_collect_54a430, "56 57 8b 7c 24 0c 8b 47 08");

// Im Baum (+0x20, +0x24) zum ersten Blatt (+8) mit Objekt: dort Bits 0 und 1 von +0x20 löschen, +0x24 und +0x28 auf 0 (Unterbaum +0x20 wird vorher rekursiv behandelt).
// FUNCTION: STTA 0x54a4b0
void __cdecl tree_leaf_reset_54a4b0(uint8_t* n) {
    for (;;) {
        if (at<int>(n, 8) != 0) {
            uint8_t* o = at<uint8_t*>(n, 8);
            at<uint32_t>(o, 0x20) &= ~3u;
            at<int>(at<uint8_t*>(n, 8), 0x24) = 0;
            at<int>(at<uint8_t*>(n, 8), 0x28) = 0;
            return;
        }
        if (at<int>(n, 0x20) != 0) tree_leaf_reset_54a4b0(at<uint8_t*>(n, 0x20));
        n = at<uint8_t*>(n, 0x24);
        if (!n) return;
    }
}
RE_HOOK(0x54a4b0, tree_leaf_reset_54a4b0, "56 8b 74 24 08 8b 46 08");

// Abstand des Skalarprodukts a*b minus Tabelle[idx] (Zeiger bei 0x5d28a4) zu eps: 1 wenn > eps, 0 wenn < -eps, sonst -1 (x87 wie im Original).
// FUNCTION: STTA 0x54ad60
__declspec(naked) int __cdecl plane_side_54ad60(const float*, float, const float*, int) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 0xc]
        fld dword ptr [eax + 8]
        fmul dword ptr [ecx + 8]
        fld dword ptr [eax + 4]
        fmul dword ptr [ecx + 4]
        faddp st(1), st(0)
        fld dword ptr [eax]
        fmul dword ptr [ecx]
        mov eax, [esp + 0x10]
        mov ecx, 0x5d28a4
        mov ecx, [ecx]
        faddp st(1), st(0)
        fsub dword ptr [ecx + eax * 4]
        fcom dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jnz not_above
        fstp st(0)
        mov eax, 1
        ret
    not_above:
        fld dword ptr [esp + 8]
        fchs
        fxch st(1)
        fcompp
        fnstsw ax
        test ah, 1
        jz is_inside
        xor eax, eax
        ret
    is_inside:
        or eax, 0xffffffff
        ret
    }
}
RE_HOOK(0x54ad60, plane_side_54ad60, "8b 44 24 04 8b 4c 24 0c d9 40 08");

// Gibt rekursiv den Knotenbaum *pp frei (Kinder bei +0x20 und +0x24), setzt *pp auf 0.
// FUNCTION: STTA 0x54c7d0
void __cdecl tree_free_54c7d0(uint8_t** pp) {
    uint8_t* n = *pp;
    if (!n) return;
    for (;;) {
        if (at<int>(n, 0x20) == 0 && at<int>(n, 0x24) == 0) {
            heap_free(*pp);
            *pp = nullptr;
            return;
        }
        tree_free_54c7d0(reinterpret_cast<uint8_t**>(n + 0x20));
        pp = reinterpret_cast<uint8_t**>(*pp + 0x24);
        n = *pp;
        if (!n) return;
    }
}
RE_HOOK(0x54c7d0, tree_free_54c7d0, "56 8b 74 24 08 8b 06 85 c0");
