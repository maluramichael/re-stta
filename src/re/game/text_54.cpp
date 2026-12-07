// Nachbauten aus dem Adressbereich 0x540000 bis 0x54ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cmath>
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
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
}  // namespace

// Nullt den Eintrag i der Tabelle bei +0xd8 und gibt die Liste i (Größe 8) der Tabelle bei +0xd4 frei.
// FUNCTION: STTA 0x542210
int __cdecl clear_slot_and_free_list_542210(void* p, int i) {
    if (!p) return 0;
    int* t = at<int*>(p, 0xd8);
    if (!t) return 0;
    if (t[i]) t[i] = 0;
    return list_free_all(at<uint8_t*>(p, 0xd4) + i * 8);
}
RE_HOOK(0x542210, clear_slot_and_free_list_542210, "8b 54 24 04 33 c0 85 d2");

// Kopiert höchstens 0x20 Zeichen von s nach +0x148, ohne s wird das Feld auf leer gesetzt.
// FUNCTION: STTA 0x542720
char* __cdecl set_name_field_148_542720(void* p, const char* s) {
    if (s) return strncpy_crt(static_cast<char*>(p) + 0x148, s, 0x20);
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

// Reserviert n Einträge (je 0x20 Byte, genullt) aus dem festen Pool bei 0x836700 (Zähler 0x5d2900, höchstens 0x1518); 0
// wenn voll.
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
    list_free_all(p + 0x1dfc);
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

// Bitmaske des Knotens: Blatt (+8) liefert (+8)->+0xb4->+0x40, sonst ODER der Teilbäume +0x20 und +0x24; Ergebnis nach
// +0.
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

// Im Baum (+0x20, +0x24) zum ersten Blatt (+8) mit Objekt: dort Bits 0 und 1 von +0x20 löschen, +0x24 und +0x28 auf 0
// (Unterbaum +0x20 wird vorher rekursiv behandelt).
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

// Abstand des Skalarprodukts a*b minus Tabelle[idx] (Zeiger bei 0x5d28a4) zu eps: 1 wenn > eps, 0 wenn < -eps, sonst -1
// (x87 wie im Original).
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

// ---- Welle 7, Paket 3 (101 bis 160 Byte)
namespace {
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
}  // namespace

// Durchläuft das 5x5-Raster ab (ctx->0x1dcc + out->8 * 16) mit Zeilenabstand ctx->0x1d9c * 16 Byte und Spaltenabstand
// 16 Byte und schreibt das Maximum (nicht unter 0) nach out+0xc und das Minimum (nicht über 0) nach out+0x10.
// FUNCTION: STTA 0x543570
__declspec(naked) void __cdecl grid5x5_max_min_543570(void* ctx, void* out) {
    __asm {
        sub esp, 8
        mov edx, [esp + 0xc]
        push ebx
        push ebp
        mov ebp, [esp + 0x18]
        mov ecx, [edx + 0x1d9c]
        mov edx, [edx + 0x1dcc]
        mov eax, [ebp + 8]
        push esi
        shl eax, 4
        shl ecx, 4
        push edi
        mov dword ptr [esp + 0x14], 0
        mov dword ptr [esp + 0x10], 0
        add edx, eax
        mov ebx, 5
    Louter:
        mov esi, edx
        mov edi, 5
    Linner:
        fld dword ptr [esi]
        fcom dword ptr [esp + 0x14]
        fnstsw ax
        test ah, 1
        jz L2
        fst dword ptr [esp + 0x14]
    L2:
        fcom dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L3
        fstp dword ptr [esp + 0x10]
        jmp L4
    L3:
        fstp st(0)
    L4:
        add esi, 0x10
        dec edi
        jnz Linner
        add edx, ecx
        dec ebx
        jnz Louter
        mov eax, [esp + 0x10]
        mov ecx, [esp + 0x14]
        pop edi
        mov [ebp + 0xc], eax
        mov [ebp + 0x10], ecx
        pop esi
        pop ebp
        pop ebx
        add esp, 8
        ret
    }
}
RE_HOOK(0x543570, grid5x5_max_min_543570, "83 ec 08 8b 54 24 0c 53 55");

// Setzt out+8 und out+0xc auf 0 und addiert je nach den Flags out+0x10, +0x14, +0x18, +0x1c den Wert ctx->0x1db0
// (Float) dazu; out+8 wird am Ende negiert. Gibt out zurück.
// FUNCTION: STTA 0x543600
void* __cdecl flags_to_offsets_543600(void* ctx, void* out) {
    const uint32_t w = at<uint32_t>(ctx, 0x1db0);
    const float f = at<float>(ctx, 0x1db0);
    at<int>(out, 0xc) = 0;
    at<int>(out, 8) = 0;
    if (at(out, 0x10) != 0 || at(out, 0x1c) != 0) at<uint32_t>(out, 8) = w;
    if (at(out, 0x14) != 0 || at(out, 0x18) != 0) at<float>(out, 8) = f + at<float>(out, 8);
    if (at(out, 0x10) != 0 || at(out, 0x14) != 0) at<uint32_t>(out, 0xc) = w;
    if (at(out, 0x1c) != 0 || at(out, 0x18) != 0) at<float>(out, 0xc) = f + at<float>(out, 0xc);
    at<float>(out, 8) = -at<float>(out, 8);
    return out;
}
RE_HOOK(0x543600, flags_to_offsets_543600, "8b 44 24 08 57 8b 7c 24 08 8b 50 10");

namespace {
// Engt den Bereich a[0] (unten), a[1] (oben) auf b0, b1 ein: unten = max, oben = min. Vergleiche wie die x87-Flags des
// Originals (b0 > a0 nur geordnet, b1 < a1 auch bei NaN).
void range_narrow(float* a, float b0, float b1) {
    uint32_t lo = *reinterpret_cast<uint32_t*>(&a[0]);
    const float a1 = a[1];
    if (!(b0 > a[0])) {
        if (b1 >= a1) return;
    } else {
        lo = *reinterpret_cast<uint32_t*>(&b0);
    }
    a[1] = (b1 >= a1) ? a1 : b1;
    *reinterpret_cast<uint32_t*>(&a[0]) = lo;
}
}  // namespace

// Engt den Bereich a (2 Floats) auf den Bereich b (2 Floats) ein.
// FUNCTION: STTA 0x543740
void __cdecl range_narrow_543740(float* a, const float* b) {
    range_narrow(a, b[0], b[1]);
}
RE_HOOK(0x543740, range_narrow_543740, "51 8b 44 24 0c 8b 08 8b 50 04");

// Wie range_narrow_543740, aber der Bereich b liegt bei b+0xc und b+0x10.
// FUNCTION: STTA 0x5437b0
void __cdecl range_narrow_field_5437b0(float* a, void* b) {
    range_narrow(a, at<float>(b, 0xc), at<float>(b, 0x10));
}
RE_HOOK(0x5437b0, range_narrow_field_5437b0, "51 8b 44 24 0c 8b 48 0c 8b 50 10");

// strncpy mit Prüfung: dst oder src 0 ergibt 0. Kopiert höchstens n Zeichen aus src, füllt den Rest bis n mit 0.
// Gibt dst zurück.
// FUNCTION: STTA 0x545400
char* __cdecl strncpy_nullsafe_545400(char* dst, const char* src, uint32_t n) {
    if (!dst || !src) return nullptr;
    uint32_t i = 0;
    if (n != 0) {
        for (;;) {
            dst[i] = *src;
            if (*src == '\0') break;
            ++i;
            ++src;
            if (i >= n) return dst;
        }
        if (i < n) memset(dst + i, 0, n - i);
    }
    return dst;
}
RE_HOOK(0x545400, strncpy_nullsafe_545400, "8b 44 24 08 53 8b 5c 24 08 56 33 f6");

// Gibt je Eintrag idx (0x10 Byte bei p->0x28 + idx*16: Anzahl bei +0, Feld bei +0xc mit Elementen à 0x7c) die
// Blöcke bei +0x64 und +0x68 jedes Elements frei und nullt die Zeiger.
// FUNCTION: STTA 0x5475a0
void __cdecl entry_buffers_free_5475a0(void* p, int idx) {
    const int off = idx << 4;
    uint8_t* entry = at<uint8_t*>(p, 0x28) + off;
    if (at<uint8_t*>(entry, 0xc) == nullptr) return;
    if (at<uint32_t>(entry, 0) == 0) return;
    uint32_t i = 0;
    uint32_t elem = 0;
    do {
        uint8_t* e = at<uint8_t*>(entry, 0xc) + elem;
        heap_free(at<void*>(e, 0x64));
        at<void*>(e, 0x64) = nullptr;
        heap_free(at<void*>(e, 0x68));
        at<void*>(e, 0x68) = nullptr;
        ++i;
        elem += 0x7c;
        entry = at<uint8_t*>(p, 0x28) + off;
    } while (i < at<uint32_t>(entry, 0));
}
RE_HOOK(0x5475a0, entry_buffers_free_5475a0, "8b 44 24 04 55 8b 6c 24 0c 57");

// Abstand zwischen zwei Kugeln (Mittelpunkt +0xc bis +0x14, Radius +0x18): liegt eine in der anderen, kommt der
// größere Radius zurück, sonst (r1 + Abstand + r2) * Konstante 0x55c308. x87 mit FSQRT wie im Original.
// FUNCTION: STTA 0x54a6c0
__declspec(naked) float __cdecl sphere_pair_extent_54a6c0(const void* a, const void* b) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        fld dword ptr [eax + 0x18]
        fld dword ptr [ecx + 0xc]
        fsub dword ptr [eax + 0xc]
        fld dword ptr [ecx + 0x10]
        fsub dword ptr [eax + 0x10]
        fld dword ptr [ecx + 0x14]
        fsub dword ptr [eax + 0x14]
        mov edx, [ecx + 0x18]
        mov [esp + 4], edx
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st
        fsqrt
        fstp dword ptr [esp + 8]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fcom dword ptr [esp + 4]
        fnstsw ax
        test ah, 1
        jz L1
        fld dword ptr [esp + 4]
        fsub st(0), st(1)
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jnz L2
        fstp st(0)
        fld dword ptr [esp + 4]
        ret
    L1:
        fld st(0)
        fsub dword ptr [esp + 4]
        fcomp dword ptr [esp + 8]
        fnstsw ax
        test ah, 0x41
        jz L3
    L2:
        fadd dword ptr [esp + 8]
        fadd dword ptr [esp + 4]
        fmul dword ptr ds:[0x55c308]
    L3:
        ret
    }
}
RE_HOOK(0x54a6c0, sphere_pair_extent_54a6c0, "8b 44 24 04 8b 4c 24 08 d9 40 18");

// Baum mit Knoten (+8 Objekt, +0xc/+0x10/+0x14 Position, +0x20 erstes Kind, +0x24 nächster Bruder): sucht unter den
// Knoten, deren Objekt (+8) einen Namen bei (obj->0xb4)+0x1c hat, der name ohne Groß/Klein entspricht, den mit
// dem kleinsten quadratischen Abstand zu pos. *best = Knoten, *best_dist2 = Abstand (nur wenn kleiner als der alte
// Wert).
// FUNCTION: STTA 0x54a9a0
__declspec(naked) void __cdecl tree_nearest_by_name1c_54a9a0(void* node, const char* name, const float* pos,
                                                             void** best, float* best_dist2) {
    __asm {
        push ebx
        push ebp
        push esi
        mov esi, [esp + 0x10]
        test esi, esi
        push edi
        jz Lret
        mov ebx, [esp + 0x24]
        mov ebp, [esp + 0x20]
        mov edi, [esp + 0x1c]
    Lloop:
        mov eax, [esi + 8]
        test eax, eax
        jz Lchild
        mov edx, [eax + 0xb4]
        mov ecx, [esp + 0x18]
        add edx, 0x1c
        push ecx
        push edx
        mov eax, 0x54e130
        call eax
        add esp, 8
        test eax, eax
        jnz Lchild
        fld dword ptr [esi + 0x14]
        fsub dword ptr [edi + 8]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [edi + 4]
        fld dword ptr [esi + 0xc]
        fsub dword ptr [edi]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st
        fstp st(3)
        fstp st(0)
        fstp st(0)
        fcom dword ptr [ebx]
        fnstsw ax
        test ah, 1
        jz Lpop
        fstp dword ptr [ebx]
        mov [ebp], esi
        jmp Lchild
    Lpop:
        fstp st(0)
    Lchild:
        mov eax, [esi + 0x20]
        test eax, eax
        jz Lnext
        mov ecx, [esp + 0x18]
        push ebx
        push ebp
        push edi
        push ecx
        push eax
        mov eax, 0x54a9a0
        call eax
        add esp, 0x14
    Lnext:
        mov esi, [esi + 0x24]
        test esi, esi
        jz Lret
        jnz Lloop
    Lret:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x54a9a0, tree_nearest_by_name1c_54a9a0, "53 55 56 8b 74 24 10 85 f6 57");

// Wie der Baum bei 0x54a9a0: ruft für jeden Knoten, dessen Objekt (+8) bei +0xc8 den Wert 0 hat und dessen Name bei
// (obj->0xb4)+0x1c name entspricht, cb(node, arg) auf; Rekursion über Kinder (+0x20) und Brüder (+0x24).
// FUNCTION: STTA 0x54abb0
void __cdecl tree_call_by_name1c_54abb0(void* node, const char* name, void(__cdecl* cb)(void*, void*), void* arg) {
    for (; node; node = at<void*>(node, 0x24)) {
        void* obj = at<void*>(node, 8);
        if (obj && at<int>(obj, 0xc8) == 0 &&
            strcmpi_crt(reinterpret_cast<const char*>(at<uint8_t*>(obj, 0xb4) + 0x1c), name) == 0) {
            cb(node, arg);
        }
        if (at<void*>(node, 0x20)) tree_call_by_name1c_54abb0(at<void*>(node, 0x20), name, cb, arg);
    }
}
RE_HOOK(0x54abb0, tree_call_by_name1c_54abb0, "53 55 56 8b 74 24 10 85 f6 57");

// Wie 0x54a9a0, aber der Name steht direkt im Objekt (obj + 8) statt über obj->0xb4.
// FUNCTION: STTA 0x54ac60
__declspec(naked) void __cdecl tree_nearest_by_name8_54ac60(void* node, const char* name, const float* pos, void** best,
                                                            float* best_dist2) {
    __asm {
        push ebx
        push ebp
        push esi
        mov esi, [esp + 0x10]
        test esi, esi
        push edi
        jz Lret
        mov ebx, [esp + 0x24]
        mov ebp, [esp + 0x20]
        mov edi, [esp + 0x1c]
    Lloop:
        mov eax, [esi + 8]
        test eax, eax
        jz Lchild
        mov ecx, [esp + 0x18]
        add eax, 8
        push ecx
        push eax
        mov eax, 0x54e130
        call eax
        add esp, 8
        test eax, eax
        jnz Lchild
        fld dword ptr [esi + 0x14]
        fsub dword ptr [edi + 8]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [edi + 4]
        fld dword ptr [esi + 0xc]
        fsub dword ptr [edi]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st
        fstp st(3)
        fstp st(0)
        fstp st(0)
        fcom dword ptr [ebx]
        fnstsw ax
        test ah, 1
        jz Lpop
        fstp dword ptr [ebx]
        mov [ebp], esi
        jmp Lchild
    Lpop:
        fstp st(0)
    Lchild:
        mov eax, [esi + 0x20]
        test eax, eax
        jz Lnext
        mov edx, [esp + 0x18]
        push ebx
        push ebp
        push edi
        push edx
        push eax
        mov eax, 0x54ac60
        call eax
        add esp, 0x14
    Lnext:
        mov esi, [esi + 0x24]
        test esi, esi
        jz Lret
        jnz Lloop
    Lret:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x54ac60, tree_nearest_by_name8_54ac60, "53 55 56 8b 74 24 10 85 f6 57");

// ---- Welle 8, Paket 10 (9 bis 229 Byte)
namespace {
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const strncmp_54e4b0 = re::orig<int __cdecl(const char*, const char*, int)>(0x54e4b0);
auto* const scale_55c688 = re::orig<float __cdecl(void*, float)>(0x542200);
float& g_volume_min = re::global<float>(0x55c324);
void*& g_records_869d5c = re::global<void*>(0x869d5c);
uint8_t& g_cells_5d2b80 = re::global<uint8_t>(0x5d2b80);
uint8_t*& g_ctx_5c725c = re::global<uint8_t*>(0x5c725c);
uint8_t*& g_ctx_5c6be0 = re::global<uint8_t*>(0x5c6be0);
float& g_limit_5c6bc8 = re::global<float>(0x5c6bc8);
float& g_offset_x_5c6be8 = re::global<float>(0x5c6be8);
float& g_offset_y_5c6bec = re::global<float>(0x5c6bec);

// Zustand der beiden Baumläufe 0x549740 und 0x549570.
int& g_walk_continue_5c6c40 = re::global<int>(0x5c6c40);
int& g_walk_hit_5c6c2c = re::global<int>(0x5c6c2c);
uint32_t& g_walk_mask_5ad720 = re::global<uint32_t>(0x5ad720);
float*& g_walk_center_5c6c84 = re::global<float*>(0x5c6c84);
float& g_walk_k1_5c6ca0 = re::global<float>(0x5c6ca0);
float& g_walk_k2_5c6c88 = re::global<float>(0x5c6c88);
using WalkCb = int(__cdecl*)(uint32_t, int);
WalkCb& g_walk_cb_5c6cb0 = re::global<WalkCb>(0x5c6cb0);
int& g_walk_arg_5c6cfc = re::global<int>(0x5c6cfc);

uint8_t*& g_walk2_nodes_5c6c9c = re::global<uint8_t*>(0x5c6c9c);
float& g_walk2_cx_5c6ce8 = re::global<float>(0x5c6ce8);
float& g_walk2_cy_5c6cec = re::global<float>(0x5c6cec);
float& g_walk2_cz_5c6cf0 = re::global<float>(0x5c6cf0);
float& g_walk2_k1_5c6c6c = re::global<float>(0x5c6c6c);
float& g_walk2_k2_5c6c74 = re::global<float>(0x5c6c74);
uint8_t*& g_walk2_owner_5c6c50 = re::global<uint8_t*>(0x5c6c50);
using WalkCb2 = int(__cdecl*)(void*, void*, int, int, int);
WalkCb2& g_walk2_cb_5c6c70 = re::global<WalkCb2>(0x5c6c70);
int& g_walk2_arg_a_5c6c24 = re::global<int>(0x5c6c24);
int& g_walk2_arg_b_5c6c10 = re::global<int>(0x5c6c10);
int& g_walk2_arg_c_5c6c14 = re::global<int>(0x5c6c14);
int& g_walk2_hit_5c6ca4 = re::global<int>(0x5c6ca4);

// Kette ab obj+0x18 (Knoten: +0 Nachfolger, +4 Schlüssel zu 4 Byte, +0x14 Verweis auf den nächsten Knoten mit gleichem
// Schlüssel): liefert den ersten Knoten mit Schlüssel key. Ist dessen +0x14 noch leer, werden alle folgenden Knoten
// gleichen Schlüssels über +0x14 verkettet.
uint32_t* chain_find_link(uint8_t* obj, const void* key) {
    uint32_t* p = at<uint32_t*>(obj, 0x18);
    if (!p) return nullptr;
    while (strncmp_545470(reinterpret_cast<const char*>(p + 1), static_cast<const char*>(key), 4) != 0) {
        p = reinterpret_cast<uint32_t*>(*p);
        if (!p) return nullptr;
    }
    if (p[5] == 0) {
        uint32_t* prev = p;
        for (uint32_t* q = reinterpret_cast<uint32_t*>(*p); q; q = reinterpret_cast<uint32_t*>(*q)) {
            if (strncmp_545470(reinterpret_cast<const char*>(q + 1), reinterpret_cast<const char*>(prev + 1), 4) == 0) {
                prev[5] = reinterpret_cast<uintptr_t>(q);
                prev = q;
            }
        }
    }
    return p;
}
}  // namespace

// FUNCTION: STTA 0x54cc50
uint32_t* __cdecl chain_find_by_key_54cc50(int, uint8_t* obj, const void* key) {
    if (!obj) return nullptr;
    return chain_find_link(obj, key);
}
RE_HOOK(0x54cc50, chain_find_by_key_54cc50, "8b 44 24 08 85 c0 75 01");

// Fortsetzung von 0x54cc50 (Einsprung mit obj in EAX, Schlüssel bei [esp+0xc]).
// FUNCTION: STTA 0x54cc59
__declspec(naked) uint32_t* __cdecl chain_find_by_key_eax_54cc59() {
    __asm {
        push dword ptr [esp + 0xc]
        push eax
        call chain_find_link
        add esp, 8
        ret
    }
}
RE_HOOK(0x54cc59, chain_find_by_key_eax_54cc59, "53 56 57 8b 78 18 85 ff");

// FUNCTION: STTA 0x54a480
uint32_t __cdecl tree_mask_collect_field_ec_54a480(uint8_t* p) {
    return tree_mask_collect_54a430(at<uint32_t*>(p, 0xec));
}
RE_HOOK(0x54a480, tree_mask_collect_field_ec_54a480, "8b 44 24 04 8b 88 ec 00 00 00");

// FUNCTION: STTA 0x54a500
void __cdecl tree_leaf_reset_field_ec_54a500(uint8_t* p) {
    if (p) tree_leaf_reset_54a4b0(at<uint8_t*>(p, 0xec));
}
RE_HOOK(0x54a500, tree_leaf_reset_field_ec_54a500, "8b 44 24 04 85 c0 74 0d");

// Skaliert v über 0x542200 und setzt damit das Gleitkommafeld idx des Objekts p (0x540280).
// FUNCTION: STTA 0x5402d0
int __cdecl spw_field_set_float_scaled_5402d0(uint8_t* p, uint32_t idx, float v) {
    const float s = scale_55c688(p, v);
    return spw_field_set_float_540280(p, idx, s);
}
RE_HOOK(0x5402d0, spw_field_set_float_scaled_5402d0, "8b 44 24 0c 56 8b 74 24 08");

// Knoten der Kette ab obj+0x114 (Nachfolger +0, Schlüssel 4 Byte bei +8) mit Schlüssel key.
// FUNCTION: STTA 0x54cc00
uint32_t* __cdecl chain_114_find_by_key_54cc00(uint8_t* obj, const void* key) {
    for (uint32_t* n = at<uint32_t*>(obj, 0x114); n; n = reinterpret_cast<uint32_t*>(*n)) {
        if (strncmp_545470(reinterpret_cast<const char*>(n + 2), static_cast<const char*>(key), 4) == 0) return n;
    }
    return nullptr;
}
RE_HOOK(0x54cc00, chain_114_find_by_key_54cc00, "8b 44 24 04 56 57 8b b0 14 01 00 00");

// Ruft für jedes Feld des Objekts p (Anzahl aus dem Typ-Eintrag +0x1c) 0x542210 auf; 1, wenn alle 1 lieferten.
// FUNCTION: STTA 0x542250
int __cdecl clear_all_slots_542250(uint8_t* p) {
    if (!p) return 0;
    int r = 1;
    const uint32_t count = at<uint32_t>(g_spw_types, at<int>(p, 0x14) * 0x60 + 0x1c);
    for (uint32_t i = 0; i < count; i++) {
        if (!clear_slot_and_free_list_542210(p, static_cast<int>(i))) r = 0;
    }
    return r;
}
RE_HOOK(0x542250, clear_all_slots_542250, "53 55 8b 6c 24 0c 33 c0 56 57");

// Baumsuche: Knoten mit Objekt (+8) liefern das Objekt, wenn dessen 0x14 Byte ab +8 dem Schlüssel entsprechen (sonst
// 0), Knoten ohne Objekt durchsuchen erst +0x20, dann +0x24.
// FUNCTION: STTA 0x54a3b0
void* __cdecl tree_find_by_key_54a3b0(uint8_t* n, const void* key) {
    uint8_t* o = at<uint8_t*>(n, 8);
    if (o) {
        if (strncmp_545470(reinterpret_cast<const char*>(o + 8), static_cast<const char*>(key), 0x14) == 0) return o;
        return nullptr;
    }
    if (at<uint8_t*>(n, 0x20)) {
        void* r = tree_find_by_key_54a3b0(at<uint8_t*>(n, 0x20), key);
        if (r) return r;
    }
    if (at<uint8_t*>(n, 0x24)) {
        void* r = tree_find_by_key_54a3b0(at<uint8_t*>(n, 0x24), key);
        if (r) return r;
    }
    return nullptr;
}
RE_HOOK(0x54a3b0, tree_find_by_key_54a3b0, "56 8b 74 24 08 57 8b 46 08");

// Fügt val sortiert in das uint-Feld arr (count Einträge, höchstens 0xffff) ein, wenn es noch nicht enthalten ist.
// Gibt die neue Anzahl zurück.
// FUNCTION: STTA 0x545be0
uint32_t __cdecl sorted_insert_uint_545be0(uint32_t* arr, uint32_t count, uint32_t val) {
    if (count >= 0x10000) return count;
    if (count == 0) {
        arr[0] = val;
        return 1;
    }
    int ins;
    if (binary_search_uint_545c50(arr, static_cast<int>(count), val, &ins) >= 0) return count;
    for (int k = static_cast<int>(count); k > ins; --k) arr[k] = arr[k - 1];
    arr[ins] = val;
    return count + 1;
}
RE_HOOK(0x545be0, sorted_insert_uint_545be0, "53 56 8b 74 24 10 57");

// Legt einen 0x130 Byte großen Eintrag im Heap an: Name (strcpy) in den ersten 0x100 Byte, Rest genullt,
// +0x128 = 0x130, +0x12c = Heap. 0 bei Fehlschlag.
// FUNCTION: STTA 0x54c820
void* __cdecl alloc_named_record_54c820(const char* name, void* heap) {
    uint8_t* p = static_cast<uint8_t*>(heap_alloc(heap, 0x130));
    if (!p) return nullptr;
    fill_bytes_backward_5455a0(p, 0, 0x100);
    strcpy_5453b0(reinterpret_cast<char*>(p), name);
    for (int off = 0x100; off <= 0x124; off += 4) at<int>(p, off) = 0;
    at<int>(p, 0x128) = 0x130;
    at<void*>(p, 0x12c) = heap;
    return p;
}
RE_HOOK(0x54c820, alloc_named_record_54c820, "53 8b 5c 24 0c 56 57 68 30 01 00 00");

// Setzt in Eintrag e des Objekts p: Feld +4 = a (wenn a unter der Feldzahl des Typs liegt und sich ändert), +0x14/+0x18
// = d/f (wenn d nicht 0), Feld +8 = b (wenn b unter der Feldzahl liegt oder -1 ist und sich ändert). Bei Änderungen
// wird Bit 0x10000000 in p+0xc gesetzt, Bit 0x200000 dort immer gelöscht. 1 bei Erfolg, 0 ohne p oder e.
// FUNCTION: STTA 0x5403f0
int __cdecl spw_entry_set_fields_5403f0(uint8_t* p, uint8_t* e, uint32_t a, uint32_t b, int d, int f) {
    if (!p || !e) return 0;
    at<uint32_t>(p, 0xc) &= 0xffdfffffu;
    uint32_t count = at<uint32_t>(g_spw_types, at<int>(p, 0x14) * 0x60 + 0x1c);
    if (a < count && at<uint32_t>(e, 4) != a) {
        at<uint32_t>(e, 4) = a;
        at<uint32_t>(p, 0xc) |= 0x10000000u;
    }
    if (d != 0) {
        at<int>(e, 0x14) = d;
        at<int>(e, 0x18) = f;
    }
    count = at<uint32_t>(g_spw_types, at<int>(p, 0x14) * 0x60 + 0x1c);
    if ((b < count || b == 0xffffffffu) && at<uint32_t>(e, 8) != b) {
        at<uint32_t>(e, 8) = b;
        at<uint32_t>(p, 0xc) |= 0x10000000u;
    }
    return 1;
}
RE_HOOK(0x5403f0, spw_entry_set_fields_5403f0, "8b 44 24 04 85 c0 0f 84 93 00 00 00");

// Gibt die Tabellen des Typ-Eintrags i frei (Zeiger +0x2c, je Feld Zeiger +0x20 und dessen Einträge), wenn +0x2c
// gesetzt und +0x30 leer ist, und nullt +0x2c. 0 bei i == 700 oder fehlendem Bit 0 in +0x38, sonst 1.
// FUNCTION: STTA 0x548910
int __cdecl spw_type_free_tables_548910(int i) {
    if (i == 0x2bc) return 0;
    uint8_t* rec = g_spw_types + i * 0x60;
    if ((at<uint8_t>(rec, 0x38) & 1) == 0) return 0;
    if (at<int>(rec, 0x2c) != 0 && at<int>(rec, 0x30) == 0) {
        if (at<uint32_t>(rec, 0x1c) != 0) {
            uint32_t j = 0;
            int off = 0;
            do {
                uint32_t k = 0;
                if (at<uint32_t>(at<uint8_t*>(rec, 0x28), 0) != 0) {
                    do {
                        uint8_t* tab = at<uint8_t*>(at<uint8_t*>(rec, 0x2c) + off, 0x20);
                        heap_free(at<void*>(tab + k * 8, 4));
                        k++;
                    } while (k < at<uint32_t>(at<uint8_t*>(rec, 0x28), 0));
                }
                heap_free(at<void*>(at<uint8_t*>(rec, 0x2c) + off, 0x20));
                j++;
                off += 0x24;
            } while (j < at<uint32_t>(rec, 0x1c));
        }
        heap_free(at<void*>(rec, 0x2c));
    }
    at<int>(rec, 0x2c) = 0;
    return 1;
}
RE_HOOK(0x548910, spw_type_free_tables_548910, "8b 44 24 04 56 3d bc 02 00 00");

// Baum (+8 Objekt, +0xc/+0x10/+0x14 Position, +0x20 Kind, +0x24 Bruder): wie 0x54a9a0, aber nur für Knoten, deren
// Objekt bei +0xc8 den Wert 0 hat; Name bei (obj->0xb4)+0x1c, Vergleich ohne Groß/Klein über 0x54e130.
// FUNCTION: STTA 0x54aaa0
__declspec(naked) void __cdecl tree_nearest_by_name1c_c8_54aaa0(void* node, const char* name, const float* pos,
                                                                void** best, float* best_dist2) {
    __asm {
        push ebx
        push ebp
        push esi
        mov esi, [esp + 0x10]
        test esi, esi
        push edi
        jz Lret
        mov ebx, [esp + 0x24]
        mov ebp, [esp + 0x20]
        mov edi, [esp + 0x1c]
    Lloop:
        mov eax, [esi + 8]
        test eax, eax
        jz Lchild
        mov ecx, [eax + 0xc8]
        test ecx, ecx
        jnz Lchild
        mov edx, [eax + 0xb4]
        mov ecx, [esp + 0x18]
        add edx, 0x1c
        push ecx
        push edx
        mov eax, 0x54e130
        call eax
        add esp, 8
        test eax, eax
        jnz Lchild
        fld dword ptr [esi + 0x14]
        fsub dword ptr [edi + 8]
        fld dword ptr [esi + 0x10]
        fsub dword ptr [edi + 4]
        fld dword ptr [esi + 0xc]
        fsub dword ptr [edi]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st
        fstp st(3)
        fstp st(0)
        fstp st(0)
        fcom dword ptr [ebx]
        fnstsw ax
        test ah, 1
        jz Lpop
        fstp dword ptr [ebx]
        mov [ebp], esi
        jmp Lchild
    Lpop:
        fstp st(0)
    Lchild:
        mov eax, [esi + 0x20]
        test eax, eax
        jz Lnext
        mov ecx, [esp + 0x18]
        push ebx
        push ebp
        push edi
        push ecx
        push eax
        mov eax, 0x54aaa0
        call eax
        add esp, 0x14
    Lnext:
        mov esi, [esi + 0x24]
        test esi, esi
        jz Lret
        jnz Lloop
    Lret:
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x54aaa0, tree_nearest_by_name1c_c8_54aaa0, "53 55 56 8b 74 24 10 85 f6 57");

// Initialisiert die Zelle (y * w + x) des Rasters ab 0x5d2b80 (0x74 Byte je Zelle): Randflags in +0x44 (1 oben, 2 unten
// nicht am Rand, 4 rechts nicht am Rand, 8 links), Versatz +8, Konstanten 20.0f bei +0x38/+0x40, zwei Listen bei +0x64
// und +0x6c. Gibt die Zelle zurück.
// FUNCTION: STTA 0x5434c0
uint8_t* __cdecl grid_cell_init_5434c0(uint8_t* ctx, int x, int y, int w, int h) {
    uint8_t* cell = &g_cells_5d2b80 + (y * w + x) * 0x74;
    const uint32_t flags = (1u < static_cast<uint32_t>(w - x) ? 0u : 4u) |
                           (1u < static_cast<uint32_t>(h - y) ? 0u : 2u) | (x != 0 ? 0u : 8u) | (y == 0 ? 1u : 0u);
    at<uint32_t>(cell, 0x44) = flags;
    at<int>(cell, 8) = (at<int>(ctx, 0x1d9c) * y + x) * 4;
    at<int>(cell, 0x3c) = 0;
    at<int>(cell, 0x34) = 0;
    at<uint32_t>(cell, 0x40) = 0x41a00000u;
    at<uint32_t>(cell, 0x38) = 0x41a00000u;
    list_init(cell + 0x64);
    list_init(cell + 0x6c);
    return cell;
}
RE_HOOK(0x5434c0, grid_cell_init_5434c0, "8b 4c 24 0c 8b 54 24 10 8b c1");

// Summiert aus den vier Nachbarn (+0x10 bis +0x1c) die Werte bei +8 und +0xc in n (erst aus +0x10 oder +0x1c bzw. +0x14
// oder +0x18 dazu) und negiert n+8, wenn es nicht über g_volume_min liegt.
// FUNCTION: STTA 0x543680
void __cdecl neighbor_sum_543680(int, uint8_t* n) {
    uint8_t* p10 = at<uint8_t*>(n, 0x10);
    uint8_t* p14 = at<uint8_t*>(n, 0x14);
    uint8_t* p18 = at<uint8_t*>(n, 0x18);
    uint8_t* p1c = at<uint8_t*>(n, 0x1c);
    float& x = at<float>(n, 8);
    float& y = at<float>(n, 0xc);
    at<int>(n, 0xc) = 0;
    at<int>(n, 8) = 0;
    if (p10)
        x = at<float>(p10, 8);
    else if (p1c)
        x = at<float>(p1c, 8);
    if (p14)
        x = at<float>(p14, 8) + x;
    else if (p18)
        x = at<float>(p18, 8) + x;
    if (p10)
        y = at<float>(p10, 0xc);
    else if (p14)
        y = at<float>(p14, 0xc);
    if (p1c)
        y = at<float>(p1c, 0xc) + y;
    else if (p18)
        y = at<float>(p18, 0xc) + y;
    if (!(x > g_volume_min)) x = -x;
}
RE_HOOK(0x543680, neighbor_sum_543680, "8b 4c 24 08 8b 51 10");

// Baumlauf über Knoten (+0 Maske, +8 Handle, +0xc/+0x10/+0x14 Mittelpunkt, +0x18 Radius, +0x20 Kind, +0x24 Bruder):
// Knoten mit gesetzter Maske (0x5ad720) und Mittelpunkt innerhalb der Kugel um 0x5c6c84 rufen bei Handle den Rückruf
// 0x5c6cb0 auf (Ergebnis nach 0x5c6c40, 0x5c6c2c = 1) und beenden den Lauf, sonst Abstieg über die Kinder. Vergleich
// mit NaN beendet.
// FUNCTION: STTA 0x549740
void __cdecl tree_sphere_walk_549740(uint32_t* n) {
    if (!g_walk_continue_5c6c40) return;
    for (;;) {
        if ((g_walk_mask_5ad720 & n[0]) == 0) return;
        const float* c = g_walk_center_5c6c84;
        const float dx = reinterpret_cast<float&>(n[3]) - c[0];
        const float dy = reinterpret_cast<float&>(n[4]) - c[1];
        const float dz = reinterpret_cast<float&>(n[5]) - c[2];
        const float d2 = dz * dz + dy * dy + dx * dx;
        const float r = reinterpret_cast<float&>(n[6]);
        const float lim = (g_walk_k1_5c6ca0 + r) * r + g_walk_k2_5c6c88;
        if (!(lim > d2)) return;
        if (n[2] != 0) {
            g_walk_continue_5c6c40 = g_walk_cb_5c6cb0(n[2], g_walk_arg_5c6cfc);
            g_walk_hit_5c6c2c = 1;
            return;
        }
        if (n[8] != 0) tree_sphere_walk_549740(reinterpret_cast<uint32_t*>(n[8]));
        n = reinterpret_cast<uint32_t*>(n[9]);
        if (!n) return;
        if (!g_walk_continue_5c6c40) return;
    }
}
RE_HOOK(0x549740, tree_sphere_walk_549740, "a1 40 6c 5c 00 56 85 c0");

// Flacht den Baum ab node (+0x10 Quelle, +0x1c Kind, +8 Bruder) in das Feld base ab: je Eintrag 0x7c Byte, laufende
// Nummer aus *counter, Elternzeiger parent bei +0x24; Kinder rekursiv mit dem neuen Eintrag als Eltern.
// FUNCTION: STTA 0x547c60
void __cdecl tree_flatten_547c60(uint8_t* node, uint8_t* base, void* parent, int* counter) {
    if (!node) return;
    for (;;) {
        uint8_t* src = at<uint8_t*>(node, 0x10);
        uint8_t* e = base + *counter * 0x7c;
        at<int>(e, 0) = at<int>(src, 0x24);
        at<int>(e, 4) = *counter;
        *counter += 1;
        at<int>(e, 8) = at<int>(src, 0);
        strcpy_5453b0(reinterpret_cast<char*>(e + 0xc), reinterpret_cast<const char*>(src + 8));
        at<void*>(e, 0x24) = parent;
        at<int>(e, 0x28) = at<int>(src, 0x1c);
        at<int>(e, 0x30) = at<int>(src, 0x20);
        at<int>(e, 0x34) = at<int>(src, 0x28);
        at<int>(e, 0x38) = at<int>(src, 0x2c);
        at<int>(e, 0x3c) = at<int>(src, 0x30);
        at<int>(e, 0x40) = at<int>(src, 0x34);
        memcpy(e + 0x44, src + 0x38, 32);
        if (at<uint8_t*>(node, 0x1c)) tree_flatten_547c60(at<uint8_t*>(node, 0x1c), base, e, counter);
        node = at<uint8_t*>(node, 8);
        if (!node) return;
        parent = e;
    }
}
RE_HOOK(0x547c60, tree_flatten_547c60, "8b 4c 24 04 53 55 8b 6c 24 18");

// Sucht in der Liste p+0xe4 den Eintrag, dessen belegte Zelle (+0x3c Bit 0) zwei 0x14 Byte lange Namen bei +8 und +0x1c
// gleich key und key+0x14 hat, und liefert seinen Index in der Tabelle bei 0x869d5c (0x70 Byte je Eintrag, 500 Stück)
// nach *out. Ohne Fund steht in *out der erste freie Index (oder 500). Rückgabe 1 nur bei Fund mit Index.
// FUNCTION: STTA 0x546140
int __cdecl list_e4_find_slot_546140(uint8_t* p, const char* key, uint32_t* out) {
    uint32_t i = 0;
    uint8_t* list = p + 0xe4;
    uint8_t* n = static_cast<uint8_t*>(list_first(list));
    while (n) {
        if ((at<uint8_t>(n, 0x3c) & 1) != 0 && strncmp_54e4b0(reinterpret_cast<const char*>(n + 8), key, 0x14) == 0 &&
            strncmp_54e4b0(reinterpret_cast<const char*>(n + 0x1c), key + 0x14, 0x14) == 0)
            break;
        n = static_cast<uint8_t*>(list_next(list, n));
    }
    uint8_t* tab = static_cast<uint8_t*>(g_records_869d5c);
    if (!n) {
        uint8_t* b = tab + 0x3c;
        do {
            if ((*b & 1) == 0) {
                *out = i;
                return 0;
            }
            i++;
            b += 0x70;
        } while (i < 500);
        *out = 500;
        return 0;
    }
    do {
        if (n == tab) {
            *out = i;
            return 1;
        }
        i++;
        tab += 0x70;
    } while (i < 500);
    *out = 500;
    return 0;
}
RE_HOOK(0x546140, list_e4_find_slot_546140, "8b 44 24 04 53 55 56");

// Flacht den Knoten node (+0xc Quelle) in den Eintrag out (0x7c Byte) und rekursiv seine cnt Kinder (+0x1c, Bruder +8)
// in die Einträge ab *off (der um cnt * 0x7c wächst); *idx liefert die laufende Nummer, parent kommt nach +0x24.
// FUNCTION: STTA 0x546e30
void __cdecl tree_flatten_children_546e30(uint8_t* node, uint8_t* out, void* parent, uint8_t** off, int* idx) {
    uint8_t* src = at<uint8_t*>(node, 0xc);
    uint32_t cnt = at<uint32_t>(src, 0x20);
    at<uint32_t>(out, 0) = cnt;
    at<int>(out, 4) = *idx;
    *idx += 1;
    at<int>(out, 8) = at<int>(src, 0);
    strcpy_5453b0(reinterpret_cast<char*>(out + 0xc), reinterpret_cast<const char*>(src + 4));
    at<void*>(out, 0x24) = parent;
    at<int>(out, 0x28) = at<int>(src, 0x18);
    at<int>(out, 0x30) = at<int>(src, 0x1c);
    at<int>(out, 0x34) = at<int>(src, 0x24);
    at<int>(out, 0x38) = at<int>(src, 0x28);
    at<int>(out, 0x3c) = at<int>(src, 0x2c);
    at<int>(out, 0x40) = at<int>(src, 0x30);
    memcpy(out + 0x44, src + 0x34, 32);
    if (cnt == 0) {
        at<int>(out, 0x20) = 0;
        return;
    }
    uint8_t* cur = *off;
    at<uint8_t*>(out, 0x20) = cur;
    *off += cnt * 0x7c;
    uint8_t* child = at<uint8_t*>(node, 0x1c);
    do {
        tree_flatten_children_546e30(child, cur, out, off, idx);
        child = at<uint8_t*>(child, 8);
        cur += 0x7c;
    } while (--cnt != 0);
}
RE_HOOK(0x546e30, tree_flatten_children_546e30, "8b 44 24 04 53 8b 5c 24 0c 55 56");

// Läuft über die Liste ctx+0xf0 (cnt Einträge nach *count): Einträge, deren Mittelpunkt (+0x4c/+0x50/+0x54) weiter als
// (radius + Eintrag+0x80) von pos weg liegt, werden aus der Liste genommen, hinter *tail eingehängt (tail wandert auf
// sie) und *count wird verringert. Am Ende steht tail in *tailp.
// FUNCTION: STTA 0x54b7f0
void __cdecl list_f0_move_far_entries_54b7f0(const float* pos, float radius, uint8_t** tailp, int* count) {
    int remaining = *count;
    uint8_t* tail = *tailp;
    uint8_t* e = static_cast<uint8_t*>(list_first(g_ctx_5c725c + 0xf0));
    if (remaining == 0) {
        *tailp = tail;
        return;
    }
    do {
        const float f1 = radius + at<float>(e, 0x80);
        uint8_t* next = static_cast<uint8_t*>(list_next(g_ctx_5c725c + 0xf0, e));
        const float dx = at<float>(e, 0x4c) - pos[0];
        const float dy = at<float>(e, 0x50) - pos[1];
        const float dz = at<float>(e, 0x54) - pos[2];
        const float d2 = dz * dz + dy * dy + dx * dx;
        if (!(f1 * f1 >= d2)) {
            list_remove(e);
            list_push_back(tail, e);
            *count -= 1;
            tail = e;
        }
        e = next;
    } while (--remaining != 0);
    *tailp = tail;
}
RE_HOOK(0x54b7f0, list_f0_move_far_entries_54b7f0, "51 8b 0d 5c 72 5c 00 8b 44 24 14");

// Löst das Objekt p (+0xa4 Partner) von seinem Partner: im Partner und in p werden die Einträge (0x4c Byte je, Tabelle
// bei +0xe4, Anzahl im Typ-Eintrag +0x24) gelöscht, die auf p zeigen bzw. in p alle (+0x40 = -1); +0xa4 wird 0, Bit
// 0x100000 in +0xc gelöscht, p aus seiner Liste genommen und an die Liste (p->0xdc)+0x28 angehängt.
// FUNCTION: STTA 0x541ac0
void __cdecl partner_release_541ac0(uint8_t* p) {
    if (!p) return;
    uint8_t* q = at<uint8_t*>(p, 0xa4);
    if (!q) return;
    uint32_t j = 0;
    if (at<uint32_t>(g_spw_types, at<int>(q, 0x14) * 0x60 + 0x24) != 0) {
        int off = 0;
        do {
            uint8_t* e = at<uint8_t*>(q, 0xe4) + off;
            if (at<uint8_t*>(e, 0x44) == p) {
                at<int>(e, 0x44) = 0;
                at<int>(e, 0x48) = 0;
            }
            j++;
            off += 0x4c;
        } while (j < at<uint32_t>(g_spw_types, at<int>(q, 0x14) * 0x60 + 0x24));
    }
    j = 0;
    if (at<uint32_t>(g_spw_types, at<int>(p, 0x14) * 0x60 + 0x24) != 0) {
        int off = 0;
        do {
            uint8_t* e = at<uint8_t*>(p, 0xe4) + off;
            j++;
            off += 0x4c;
            at<int>(e, 0x44) = 0;
            at<int>(e, 0x48) = 0;
            at<int>(e, 0x40) = -1;
        } while (j < at<uint32_t>(g_spw_types, at<int>(p, 0x14) * 0x60 + 0x24));
    }
    at<int>(p, 0xa4) = 0;
    at<uint32_t>(p, 0xc) &= 0xffefffffu;
    list_remove(p);
    list_push_back(at<uint8_t*>(p, 0xdc) + 0x28, p);
}
RE_HOOK(0x541ac0, partner_release_541ac0, "55 56 8b 74 24 0c 33 ed");

// Baumlauf über ein Feld von Knoten (0x24 Byte, Index): wie 0x549740, aber mit Mittelpunkt 0x5c6ce8/ec/f0 und Rückruf
// 0x5c6c70; Knoten mit Handle-Index (+4 ungleich -1) rufen den Rückruf, sonst Abstieg über +0x1c und Nachfolger +0x20.
// FUNCTION: STTA 0x549570
void __cdecl node_array_sphere_walk_549570(int idx) {
    if (!g_walk_continue_5c6c40) return;
    for (;;) {
        uint8_t* e = g_walk2_nodes_5c6c9c + idx * 0x24;
        const float dx = at<float>(e, 8) - g_walk2_cx_5c6ce8;
        const float dy = at<float>(e, 0xc) - g_walk2_cy_5c6cec;
        const float dz = at<float>(e, 0x10) - g_walk2_cz_5c6cf0;
        const float d2 = dz * dz + dy * dy + dx * dx;
        const float r = at<float>(e, 0x14);
        const float lim = (g_walk2_k1_5c6c6c + r) * r + g_walk2_k2_5c6c74;
        if (!(lim > d2)) return;
        if (at<int>(e, 4) != -1) {
            uint8_t* tab = at<uint8_t*>(g_walk2_owner_5c6c50, 0x2c) + at<int>(e, 4) * 0x24;
            g_walk_continue_5c6c40 =
                g_walk2_cb_5c6c70(e, tab, g_walk2_arg_a_5c6c24, g_walk2_arg_b_5c6c10, g_walk2_arg_c_5c6c14);
            g_walk2_hit_5c6ca4 = 1;
            return;
        }
        if (at<int>(e, 0x1c) != -1) node_array_sphere_walk_549570(at<int>(e, 0x1c));
        idx = at<int>(e, 0x20);
        if (idx == -1) return;
        if (!g_walk_continue_5c6c40) return;
    }
}
RE_HOOK(0x549570, node_array_sphere_walk_549570, "a1 40 6c 5c 00 56 85 c0");

// Prüft, ob der Abstand des Rechtecks (+0x14, +0x18 mit Kantenlänge 2 * ctx->0x1db8 um die Verschiebung 0x5c6be8/ec)
// zum Ursprung höchstens 0x5c6bc8 beträgt (Quadratsumme der Randabstände). 1 oder 0.
// FUNCTION: STTA 0x5440c0
int __cdecl rect_within_limit_5440c0(uint8_t* p) {
    const float r = at<float>(g_ctx_5c6be0, 0x1db8);
    const float px = at<float>(p, 0x14);
    const float py = at<float>(p, 0x18);
    const float a = px - r - g_offset_x_5c6be8;
    const float b = py - r - g_offset_y_5c6bec;
    const float c = r + px - g_offset_x_5c6be8;
    const float d = r + py - g_offset_y_5c6bec;
    float t = g_volume_min;
    if (a > g_volume_min)
        t = a * a;
    else if (!(c >= g_volume_min))
        t = c * c;
    if (b > g_volume_min)
        t = t + b * b;
    else if (!(d >= g_volume_min))
        t = t + d * d;
    return !(t > g_limit_5c6bc8);
}
RE_HOOK(0x5440c0, rect_within_limit_5440c0, "83 ec 18 8b 44 24 1c");

// ---- Welle 9, Paket 1 (0x540000 bis 0x54ffff) ----
namespace {
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
float& g_walk_radius_5c6c18 = re::global<float>(0x5c6c18);
void*& g_walk_obj_5c6cdc = re::global<void*>(0x5c6cdc);
float*& g_walk2_center_5c6c28 = re::global<float*>(0x5c6c28);
float& g_walk2_radius_5c6cd8 = re::global<float>(0x5c6cd8);
float& x7_const_55c308 = re::global<float>(0x55c308);
double& g_k_55ca20 = re::global<double>(0x55ca20);
float*& g_vec_5c6d18 = re::global<float*>(0x5c6d18);
float*& g_vec_5c6d90 = re::global<float*>(0x5c6d90);
int& g_counts_5d2580 = re::global<int>(0x5d2580);  // Feld ab 0x5d2580, Index g_index_5c7dd0
int& g_index_5c7dd0 = re::global<int>(0x5c7dd0);

using NearestFn = void(__cdecl*)(void*, const char*, const float*, void**, float*);
// Gemeinsamer Rumpf von 0x54aa40, 0x54ab50 und 0x54ad00: Baum bei +0xec mit best/dist (Startwert 0x58635fa9)
// durchsuchen.
int nearest_in_tree(uint8_t* p, const char* name, const float* pos, void** out, NearestFn fn) {
    void* best = nullptr;
    float dist;
    const uint32_t bits = 0x58635fa9u;
    std::memcpy(&dist, &bits, 4);
    if (!p) return 0;
    if (at<void*>(p, 0xec)) fn(at<void*>(p, 0xec), name, pos, &best, &dist);
    *out = best;
    return 1;
}
}  // namespace

// Baumsuche 0x54a3b0 auf dem Baum bei p+0xec.
// FUNCTION: STTA 0x54a410
void* __cdecl tree_find_by_key_field_ec_54a410(uint8_t* p, const void* key) {
    return tree_find_by_key_54a3b0(at<uint8_t*>(p, 0xec), key);
}
RE_HOOK(0x54a410, tree_find_by_key_field_ec_54a410, "8b 4c 24 04 8b 44 24 08 50");

// 0x54abb0 auf den Baum bei p+0xec anwenden (wenn vorhanden). 0 ohne p, sonst 1.
// FUNCTION: STTA 0x54ac20
int __cdecl tree_call_by_name1c_field_ec_54ac20(uint8_t* p, const char* name, void(__cdecl* cb)(void*, void*),
                                                void* arg) {
    if (!p) return 0;
    if (at<void*>(p, 0xec)) tree_call_by_name1c_54abb0(at<void*>(p, 0xec), name, cb, arg);
    return 1;
}
RE_HOOK(0x54ac20, tree_call_by_name1c_field_ec_54ac20, "8b 44 24 04 85 c0 75 01 c3");

// Nächster Knoten zu pos im Baum bei p+0xec (0x54a9a0); *out = Knoten (oder 0). 0 ohne p, sonst 1.
// FUNCTION: STTA 0x54aa40
int __cdecl obj_nearest_by_name1c_54aa40(uint8_t* p, const char* name, const float* pos, void** out) {
    return nearest_in_tree(p, name, pos, out, reinterpret_cast<NearestFn>(&tree_nearest_by_name1c_54a9a0));
}
RE_HOOK(0x54aa40, obj_nearest_by_name1c_54aa40, "83 ec 08 8b 44 24 0c");

// Wie 0x54aa40 mit 0x54aaa0 (zusätzlich +0xc8 des Objekts gleich 0).
// FUNCTION: STTA 0x54ab50
int __cdecl obj_nearest_by_name1c_c8_54ab50(uint8_t* p, const char* name, const float* pos, void** out) {
    return nearest_in_tree(p, name, pos, out, reinterpret_cast<NearestFn>(&tree_nearest_by_name1c_c8_54aaa0));
}
RE_HOOK(0x54ab50, obj_nearest_by_name1c_c8_54ab50, "83 ec 08 8b 44 24 0c");

// Wie 0x54aa40 mit 0x54ac60 (Name direkt im Objekt).
// FUNCTION: STTA 0x54ad00
int __cdecl obj_nearest_by_name8_54ad00(uint8_t* p, const char* name, const float* pos, void** out) {
    return nearest_in_tree(p, name, pos, out, reinterpret_cast<NearestFn>(&tree_nearest_by_name8_54ac60));
}
RE_HOOK(0x54ad00, obj_nearest_by_name8_54ad00, "83 ec 08 8b 44 24 0c");

// Eintrag idx des Typs type (nicht 0x2bc, Bit 0 bei +0x38) freigeben: Puffer (0x5475a0), Block +0xc, Felder +0xc und
// +0.
// FUNCTION: STTA 0x548550
void __cdecl spw_entry_release_548550(int type, int idx) {
    if (type == 0x2bc) return;
    uint8_t* const e = g_spw_types + type * 0x60;
    if (!(at<uint8_t>(e, 0x38) & 1)) return;
    const int off = idx * 0x10;
    if (at<int>(at<uint8_t*>(e, 0x28), off) == 0) return;
    entry_buffers_free_5475a0(e, idx);
    heap_free(at<void*>(at<uint8_t*>(e, 0x28), off + 0xc));
    at<int>(at<uint8_t*>(e, 0x28), off + 0xc) = 0;
    at<int>(at<uint8_t*>(e, 0x28), off) = 0;
}
RE_HOOK(0x548550, spw_entry_release_548550, "8b 44 24 04 56 3d bc 02 00 00 57");

// Für alle Einträge der Liste list (Anzahl, Zeiger auf Zeigerfeld) 0x5403f0 aufrufen; Bit 0x200000 in p+0xc löschen.
// 1 bei Erfolg, 0 ohne p oder list.
// FUNCTION: STTA 0x5404a0
int __cdecl spw_list_set_fields_5404a0(uint8_t* p, uint32_t* list, uint32_t a, uint32_t b, int d, int f) {
    if (!p) return 0;
    at<uint32_t>(p, 0xc) &= 0xffdfffffu;
    if (!list) return 0;
    for (uint32_t i = 0; i < list[0]; ++i) {
        uint8_t* e = reinterpret_cast<uint8_t**>(static_cast<uintptr_t>(list[1]))[i];
        if (e) spw_entry_set_fields_5403f0(p, e, a, b, d, f);
    }
    return 1;
}
RE_HOOK(0x5404a0, spw_list_set_fields_5404a0, "53 8b 5c 24 08 57 8b 4b 0c");

// 0x5403f0 für alle Einträge (Größe 0x4c, Zahl aus dem Typ) bei p+0xe4. Bit 0x200000 in p+0xc löschen.
// 1, wenn alle gelangen, 0 sonst oder ohne p/Einträge.
// FUNCTION: STTA 0x540510
int __cdecl spw_entries_set_fields_540510(uint8_t* p, uint32_t a, uint32_t b, int d, int f) {
    if (!p) return 0;
    at<uint32_t>(p, 0xc) &= 0xffdfffffu;
    if (!at<uint8_t*>(p, 0xe4)) return 0;
    int ok = 1;
    for (uint32_t i = 0; i < *at<uint32_t*>(g_spw_types + at<int>(p, 0x14) * 0x60, 0x28); ++i) {
        if (!spw_entry_set_fields_5403f0(p, at<uint8_t*>(p, 0xe4) + i * 0x4c, a, b, d, f)) ok = 0;
    }
    return ok;
}
RE_HOOK(0x540510, spw_entries_set_fields_540510, "51 56 8b 74 24 0c");

// Wie 0x540510 (Argumente idx, a, b, d), setzt danach in der Tabelle +0xe0 (Größe 0x14) bei idx die Bits bits in +0x10
// und den Wert val bei +0xc. idx dient auch als zweites Feld a.
// FUNCTION: STTA 0x5405b0
int __cdecl spw_entries_set_fields_flags_5405b0(uint8_t* p, int idx, uint32_t a, uint32_t b, int d, uint32_t bits,
                                                uint32_t val) {
    if (!p) return 0;
    at<uint32_t>(p, 0xc) &= 0xffdfffffu;
    if (!at<uint8_t*>(p, 0xe4)) return 0;
    int ok = 1;
    for (uint32_t i = 0; i < *at<uint32_t*>(g_spw_types + at<int>(p, 0x14) * 0x60, 0x28); ++i) {
        if (!spw_entry_set_fields_5403f0(p, at<uint8_t*>(p, 0xe4) + i * 0x4c, static_cast<uint32_t>(idx), a, b, d))
            ok = 0;
    }
    at<uint32_t>(at<uint8_t*>(p, 0xe0), idx * 0x14 + 0x10) |= bits;
    at<uint32_t>(at<uint8_t*>(p, 0xe0), idx * 0x14 + 0xc) = val;
    return ok;
}
RE_HOOK(0x5405b0, spw_entries_set_fields_flags_5405b0, "51 56 8b 74 24 0c");

// Startet den Kugellauf 0x549740 über den Baum bei p+0xec: Mittelpunkt center, Radius r (Konstanten r+r und r*r),
// Rückruf cb mit arg. Rückgabe: Treffer (0x5c6c2c), 0 ohne p oder Baum.
// FUNCTION: STTA 0x549800
int __cdecl obj_sphere_walk_549800(uint8_t* p, float* center, float r, WalkCb cb, int arg) {
    g_walk_hit_5c6c2c = 0;
    g_walk_continue_5c6c40 = 1;
    if (!p || !at<uint8_t*>(p, 0xec)) return 0;
    g_walk_k2_5c6c88 = r * r;
    g_walk_arg_5c6cfc = arg;
    g_walk_center_5c6c84 = center;
    g_walk_radius_5c6c18 = r;
    g_walk_obj_5c6cdc = p;
    g_walk_cb_5c6cb0 = cb;
    g_walk_k1_5c6ca0 = r + r;
    tree_sphere_walk_549740(at<uint32_t*>(p, 0xec));
    return g_walk_hit_5c6c2c;
}
RE_HOOK(0x549800, obj_sphere_walk_549800, "8b 4c 24 04 33 c0 85 c9");

// Wie 0x549800, aber über das Knotenfeld des Objekts (+0xb4 -> +0x64: +0x34 Knoten, +0x24 Anzahl, +0x28/+0xc Werte),
// Mittelpunkt center in Objektkoordinaten (0x53c760), Radius r mal +0xac. Abbruch bei Bit 2 in +0x20.
// FUNCTION: STTA 0x549650
int __cdecl obj_sphere_walk2_549650(uint8_t* p, float* center, float r, WalkCb2 cb, int arg) {
    g_walk_continue_5c6c40 = 1;
    g_walk2_hit_5c6ca4 = 0;
    if (!p || (at<uint8_t>(p, 0x20) & 4)) return 0;
    g_walk2_center_5c6c28 = center;
    g_walk2_arg_c_5c6c14 = arg;
    uint8_t* const owner = at<uint8_t*>(at<uint8_t*>(p, 0xb4), 0x64);
    g_walk2_nodes_5c6c9c = at<uint8_t*>(owner, 0x34);
    g_walk2_owner_5c6c50 = owner;
    g_walk2_cb_5c6c70 = cb;
    g_walk2_arg_b_5c6c10 = at<int>(owner, 0x28);
    if (!g_walk2_nodes_5c6c9c) return 0;
    vec3_transform(reinterpret_cast<const float*>(p + 0x6c), center, &g_walk2_cx_5c6ce8);
    const float rr = r * at<float>(p, 0xac);
    g_walk2_radius_5c6cd8 = rr;
    g_walk2_k1_5c6c6c = rr + rr;
    g_walk2_k2_5c6c74 = rr * rr;
    g_walk2_arg_a_5c6c24 = at<int>(owner, 0xc);
    node_array_sphere_walk_549570(at<int>(owner, 0x24) - 1);
    return g_walk2_hit_5c6ca4;
}
RE_HOOK(0x549650, obj_sphere_walk2_549650, "56 8b 74 24 08 33 c0");

// Sammelt die verschiedenen Partner (+0x44 der Einträge, Größe 0x4c, Zahl aus dem Typ) von p (höchstens 21) und gibt
// jeden mit 0x541ac0 frei. 1 bei Erfolg, 0 bei mehr als 21 verschiedenen. Im Original würde der 21. Eintrag den
// Stapel überschreiben, hier hat das Feld 22 Plätze.
// FUNCTION: STTA 0x541ba0
int __cdecl partners_release_all_541ba0(uint8_t* p) {
    int seen[22];
    fill_bytes_backward_5455a0(reinterpret_cast<uint8_t*>(seen), 0, 0x50);
    uint32_t n = 0;
    uint8_t* const t = g_spw_types + at<int>(p, 0x14) * 0x60;
    uint32_t* const cnt = reinterpret_cast<uint32_t*>(t + 0x24);
    if (*cnt != 0) {
        uint8_t* e = at<uint8_t*>(p, 0xe4) + 0x44;
        for (uint32_t i = 0; i < *cnt; ++i, e += 0x4c) {
            const int v = *reinterpret_cast<int*>(e);
            if (v == 0) continue;
            if (n > 0x14) return 0;
            if (n == 0) {
                seen[0] = v;
                n = 1;
                continue;
            }
            bool found = false;
            for (uint32_t j = 0; j < n; ++j) {
                if (seen[j] == v) {
                    found = true;
                    break;
                }
            }
            if (!found) seen[n++] = v;
        }
        for (uint32_t j = 0; j < n; ++j)
            partner_release_541ac0(reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(seen[j])));
    }
    return 1;
}
RE_HOOK(0x541ba0, partners_release_all_541ba0, "83 ec 50 8d 44 24 00 53 55 56 57");

// Für die ersten n Knoten der Liste g_ctx_5c725c+0xf0 (n = Feld 0x5d2580[g_index_5c7dd0]): +0x1c und +0x28 mit der
// Matrix p+0x6c transformieren (nach +0x34 und +0x4c) und +0x80/+0x84/+0x88 aus +0x70/+0x74/+0x7c mal p+0xb0/p+0xac
// (die letzten beiden quadratisch). Rückgabe n.
// FUNCTION: STTA 0x54b720
int __cdecl list_f0_transform_54b720(uint8_t* p) {
    const int n = (&g_counts_5d2580)[g_index_5c7dd0];
    if (n == 0) return 0;
    uint8_t* node = static_cast<uint8_t*>(list_first(g_ctx_5c725c + 0xf0));
    for (int i = n; i != 0; --i) {
        matrix_transform_vec3_53c7d0(reinterpret_cast<const float*>(p + 0x6c),
                                     reinterpret_cast<const float*>(node + 0x1c),
                                     reinterpret_cast<float*>(node + 0x34));
        vec3_transform(reinterpret_cast<const float*>(p + 0x6c), reinterpret_cast<const float*>(node + 0x28),
                       reinterpret_cast<float*>(node + 0x4c));
        at<float>(node, 0x80) = at<float>(node, 0x70) * at<float>(p, 0xb0);
        at<float>(node, 0x84) = at<float>(p, 0xb0) * at<float>(node, 0x74) * at<float>(p, 0xb0);
        at<float>(node, 0x88) = at<float>(node, 0x7c) * at<float>(p, 0xac) * at<float>(p, 0xac);
        node = static_cast<uint8_t*>(list_next(g_ctx_5c725c + 0xf0, node));
    }
    return n;
}
RE_HOOK(0x54b720, list_f0_transform_54b720, "51 a1 d0 7d 5c 00 55 56");

// Test Quader b (min x/y/z, max x/y/z) gegen die Kugel um den Mittelpunkt 0x5c6d18 (Radius aus der Quaderdiagonale mal
// Konstante 0x55ca20): 1, wenn der Quadermittelpunkt in der Kugel liegt, sonst wenn die Projektion auf die Richtung
// 0x5c6d90 positiv ist und der Abstand zur Achse unter dem Radius liegt. NaN zählt wie im Original (Test AH,1 / 0x41).
// FUNCTION: STTA 0x549de0
int __cdecl box_sphere_test_549de0(const float* b) {
    const float t8 = (b[4] + b[1]) * x7_const_55c308;
    const float tc = (b[5] + b[2]) * x7_const_55c308;
    const float sx = (b[0] + b[3]) * x7_const_55c308;
    const float dx = b[3] - b[0];
    const float dy = b[4] - b[1];
    const float dz = b[5] - b[2];
    const float sum = dz * dz + dy * dy + dx * dx;
    const float r = static_cast<float>(static_cast<double>(sum) * g_k_55ca20);
    const float* const c = g_vec_5c6d18;
    const float fx = sx - c[0];
    const float fy = t8 - c[1];
    const float fz = tc - c[2];
    const float d2 = fz * fz + fy * fy + fx * fx;
    if (!(d2 >= r)) return 1;
    const float* const v = g_vec_5c6d90;
    const float proj = fz * v[2] + fy * v[1] + fx * v[0];
    if (!(proj > g_volume_min)) return 0;
    return !((d2 - proj * proj) >= r) ? 1 : 0;
}
RE_HOOK(0x549de0, box_sphere_test_549de0, "83 ec 10 8b 44 24 14 d9 00 d8 40 0c");

// ---- Welle 10, Paket 9
namespace {
auto* const anim_release_spw_block_5346b0 = re::orig<int __cdecl(int)>(0x5346b0);
const float& g_float_one = re::global<const float>(0x55c30c);  // 1.0
uint32_t& g_dim_862794 = re::global<uint32_t>(0x862794);
uint32_t& g_dim_862798 = re::global<uint32_t>(0x862798);
void*& g_tails_5d2240 = re::global<void*>(0x5d2240);  // Feld ab 0x5d2240, Index g_index_5c7dd0
}  // namespace

// Gibt eine Art der Tabelle g_spw_types frei (Index 700 und nicht belegte oder noch benutzte Arten ausgenommen).
// Rückgabe wie im Original das, was zuletzt in EAX stand: g_spw_types, Feld +0x54 oder das Ergebnis von
// anim_release_spw_block.
// FUNCTION: STTA 0x546f10
int __cdecl spw_type_release_546f10(int idx) {
    uint8_t* tbl = g_spw_types;
    uint8_t* p = tbl + idx * 0x60;
    if (idx == 700 || !(at<uint8_t>(p, 0x38) & 1)) return reinterpret_cast<int>(tbl);
    const uint32_t f54 = at<uint32_t>(p, 0x54);
    if (f54 != 0) return static_cast<int>(f54);
    if (at<int>(p, 0x30) != 0) return anim_release_spw_block_5346b0(idx);
    spw_type_free_tables_548910(idx);
    if (at<int>(p, 0x28) != 0) {
        if (at<uint32_t>(p, 0x20) != 0) {
            uint32_t i = 0;
            do {
                spw_entry_release_548550(idx, static_cast<int>(i));
                i++;
            } while (i < at<uint32_t>(p, 0x20));
        }
        heap_free(at<void*>(p, 0x28));
        at<int>(p, 0x28) = 0;
    }
    at<int>(p, 0x20) = 0;
    at<int>(p, 0x1c) = 0;
    if (at<void*>(p, 0x40)) {
        heap_free(at<void*>(p, 0x40));
        at<int>(p, 0x40) = 0;
    }
    at<uint32_t>(g_spw_types, idx * 0x60 + 0x38) &= ~1u;
    return reinterpret_cast<int>(g_spw_types);
}
RE_HOOK(0x546f10, spw_type_release_546f10, "a1 24 9d 86 00 53 8b 5c 24 08");

// Kleinster und größter Wert (Float +4 je 16-Byte-Element der Tabelle +0x1dcc) im 4x4-Block ab Zeile node+8
// (Zeilenbreite +0x1d9c) und, je nach Bit 2 und 4 in node+0x44, den Zusatzzeilen. Ergebnis nach node+0x5c (Maximum) und
// node+0x60 (Minimum).
// FUNCTION: STTA 0x543e20
void __cdecl grid_min_max_543e20(uint8_t* ctx, uint8_t* node) {
    float mn = 1e10f;
    float mx = -1e10f;
    auto upd = [&](float v) {
        if (!(v >= mn)) mn = v;
        if (v > mx) mx = v;
    };
    uint8_t* base = at<uint8_t*>(ctx, 0x1dcc);
    const int w = at<int>(ctx, 0x1d9c);
    int r = at<int>(node, 8);
    for (int k = 0; k < 4; k++) {
        uint8_t* p = base + r * 16 + 4;
        for (int j = 0; j < 4; j++) {
            upd(at<float>(p, 0));
            p += 16;
        }
        r += w;
    }
    const uint32_t flags = at<uint32_t>(node, 0x44);
    if (flags & 2) {
        uint8_t* p = base + (r + 1) * 16 + 4;
        for (int j = 0; j < 3; j++) {
            upd(at<float>(p, 0));
            p += 16;
        }
    }
    if (flags & 4) {
        uint8_t* p = base + (w + at<int>(node, 8) + 4) * 16 + 4;
        for (int j = 0; j < 3; j++) {
            upd(at<float>(p, 0));
            p += w * 16;
        }
    }
    at<float>(node, 0x5c) = mx;
    at<float>(node, 0x60) = mn;
}
RE_HOOK(0x543e20, grid_min_max_543e20, "83 ec 10 8b 44 24 18");

// Siebt die Knoten der Liste g_ctx_5c725c+0xf0 (Anzahl g_counts_5d2580[g_index], Ende g_tails_5d2240[g_index]): Knoten
// mit Maske in m = mask & a[0], deren Kugel (Radius a[6] + Knoten+0x70) den Punkt a+0xc nicht erreicht, gehen ans
// Listenende (list_push_back). Gibt die Masken der gebliebenen Knoten (und m) zurück, ein Eintrag je Aufruf (g_index +
// 1).
// FUNCTION: STTA 0x54b8d0
uint32_t __cdecl prune_nodes_outside_sphere_54b8d0(uint8_t* a, uint32_t mask) {
    int cnt = (&g_counts_5d2580)[g_index_5c7dd0];
    const uint32_t m = mask & at<uint32_t>(a, 0);
    if (cnt == 0 || m == 0) {
        g_index_5c7dd0 += 1;
        (&g_counts_5d2580)[g_index_5c7dd0] = 0;
        return m;
    }
    void* tail = (&g_tails_5d2240)[g_index_5c7dd0];
    const float r1 = at<float>(a, 0x18);
    uint32_t hit = 0;
    g_index_5c7dd0 += 1;
    uint8_t* node = static_cast<uint8_t*>(list_first(g_ctx_5c725c + 0xf0));
    int live = cnt;
    for (int k = cnt; k != 0; --k) {
        const float r2 = static_cast<float>(static_cast<double>(r1) + static_cast<double>(at<float>(node, 0x70)));
        uint8_t* next = static_cast<uint8_t*>(list_next(g_ctx_5c725c + 0xf0, node));
        const uint32_t f = at<uint32_t>(node, 0x18);
        if (m & f) {
            const double dx = static_cast<double>(at<float>(node, 0x28)) - static_cast<double>(at<float>(a, 0xc));
            const double dy = static_cast<double>(at<float>(node, 0x2c)) - static_cast<double>(at<float>(a, 0x10));
            const double dz = static_cast<double>(at<float>(node, 0x30)) - static_cast<double>(at<float>(a, 0x14));
            const double sum = (dz * dz + dy * dy) + dx * dx;
            const double lim = static_cast<double>(r2) * static_cast<double>(r2);
            if (lim >= sum) {
                hit |= f;
            } else {
                list_remove(node);
                list_push_back(tail, node);
                live--;
                tail = node;
            }
        }
        node = next;
    }
    (&g_counts_5d2580)[g_index_5c7dd0] = live;
    (&g_tails_5d2240)[g_index_5c7dd0] = tail;
    return m & hit;
}
RE_HOOK(0x54b8d0, prune_nodes_outside_sphere_54b8d0, "8b 4c 24 04 a1 d0 7d 5c 00 83 ec 10");

// Halbiert ein Raster aus *pw mal *ph Elementen (je 0x20 Byte, ab data): je 2x2 Elemente ein Knoten (0x20 Byte, aus
// pool_alloc_zeroed), der in +0x14, +0x10, +0x18, +0x1c den Zeiger auf das Element der Ecke hält; range_narrow und
// neighbor_sum je Element. *pw und *ph werden auf die halbe (aufgerundete) Größe gesetzt, Rückgabe ist der Knotenblock.
// FUNCTION: STTA 0x543a70
void* __cdecl grid_downsample_543a70(int ctx, uint32_t* pw, uint32_t* ph, uint8_t* data) {
    const uint32_t w = *pw;
    const uint32_t h = *ph;
    const uint32_t nw = (w + 1) >> 1;
    const uint32_t nh = (h + 1) >> 1;
    uint8_t* pool = static_cast<uint8_t*>(pool_alloc_zeroed_543460(nw * nh));
    for (uint32_t y = 0; y < h; y++) {
        uint8_t* v = data;
        for (uint32_t x = 0; x < w; x++, v += 0x20) {
            uint8_t* node = pool + ((x >> 1) + (y >> 1) * nw) * 0x20;
            switch (2 * (y & 1) + (x & 1)) {
                case 0:
                    at<uint8_t*>(node, 0x14) = v;
                    break;
                case 1:
                    at<uint8_t*>(node, 0x10) = v;
                    break;
                case 2:
                    at<uint8_t*>(node, 0x18) = v;
                    break;
                default:
                    at<uint8_t*>(node, 0x1c) = v;
                    break;
            }
            range_narrow_543740(reinterpret_cast<float*>(node), reinterpret_cast<const float*>(v));
            neighbor_sum_543680(ctx, node);
        }
        data += w * 0x20;
    }
    *pw = nw;
    *ph = nh;
    return pool;
}
RE_HOOK(0x543a70, grid_downsample_543a70, "83 ec 20 8b 4c 24 2c 8b 44 24 28");

// Sucht zu den Koordinaten uv (Float, mindestens g_volume_min, höchstens Grenze 0x862794/0x862798 mal Skala +0x1db0)
// die Zelle im Raster (Zeilenbreite +0x1d9c, Skala +0x1dac) und wählt je nach Lage im Quadrat eines der beiden Dreiecke
// (24 Byte je Zelle, Hälfte +0 oder +0xc). Kopiert dessen 3 Werte nach out, 1 bei Treffer, sonst 0.
// FUNCTION: STTA 0x543f60
int __cdecl grid_tri_vec3_543f60(uint8_t* p1, float* uv, uint32_t* out) {
    uint8_t* ctx = at<uint8_t*>(p1, 0xe0);
    if (!(uv[0] >= g_volume_min)) return 0;
    if (!(uv[1] >= g_volume_min)) return 0;
    const double lim = static_cast<double>(at<float>(ctx, 0x1db0));
    if (!(static_cast<double>(g_dim_862794) * lim >= static_cast<double>(uv[0]))) return 0;
    if (!(static_cast<double>(g_dim_862798) * lim >= static_cast<double>(uv[1]))) return 0;
    const double s = static_cast<double>(at<float>(ctx, 0x1dac));
    const double a = s * static_cast<double>(uv[0]);
    const float bf = static_cast<float>(s * static_cast<double>(uv[1]));
    const int x = static_cast<int>(a);
    const int y = static_cast<int>(bf);
    const int idx = (at<int>(ctx, 0x1d9c) - 1) * y + x;
    const double fx = a - static_cast<double>(x);
    const double fy = static_cast<double>(bf) - static_cast<double>(static_cast<uint32_t>(y));
    uint8_t* cell = at<uint8_t*>(ctx, 0x1dd0) + idx * 0x18;
    bool first;
    if ((x ^ y) & 1)
        first = fy >= static_cast<double>(g_float_one) - fx;
    else
        first = fy >= fx;
    const uint32_t* src = reinterpret_cast<const uint32_t*>(first ? cell : cell + 0xc);
    out[0] = src[0];
    out[1] = src[1];
    out[2] = src[2];
    return 1;
}
RE_HOOK(0x543f60, grid_tri_vec3_543f60, "8b 4c 24 08 8b 44 24 04 83 ec 08");

// ---- Welle 11, Paket 7 (0x540000 bis 0x54ffff) ----
namespace {
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
void*& g_event_heap = re::global<void*>(0x869d30);
auto* const list_is_empty = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const list_last = re::orig<void* __cdecl(void*)>(0x53c160);
auto* const euler_xz_to_quat_53d0e0 = re::orig<void __cdecl(const float*, float*)>(0x53d0e0);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const tqs_stack_push_53d780 = re::orig<float* __cdecl(int*, const float*)>(0x53d780);
auto* const tqs_stack_pop_53d750 = re::orig<int __cdecl(int*)>(0x53d750);
auto* const pack_floats_to_rgba_53c640 = re::orig<int __cdecl(const float*, uint32_t*)>(0x53c640);
const float& g_float_55ca14 = re::global<const float>(0x55ca14);
const float& g_float_55ca10 = re::global<const float>(0x55ca10);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c418 = re::global<const float>(0x55c418);
const float& g_float_55c9c8 = re::global<const float>(0x55c9c8);
const float& g_volume_scale = re::global<const float>(0x55c314);
uint32_t (&g_matrix_8628a0)[16] = re::global<uint32_t[16]>(0x8628a0);
uint32_t (&g_matrix_5d28c0)[16] = re::global<uint32_t[16]>(0x5d28c0);
float& g_offset_862850 = re::global<float>(0x862850);
float& g_offset_862854 = re::global<float>(0x862854);
uint32_t& g_ctx_5c7aa0 = re::global<uint32_t>(0x5c7aa0);
uint8_t*& g_ctx_5c6f38 = re::global<uint8_t*>(0x5c6f38);
uint8_t*& g_ctx_5c4f48 = re::global<uint8_t*>(0x5c4f48);
int& g_flag_5ad10c = re::global<int>(0x5ad10c);
uint32_t& g_data_5c69ec = re::global<uint32_t>(0x5c69ec);
uint8_t& g_data_5c69f0 = re::global<uint8_t>(0x5c69f0);
uint32_t& g_data_5be674 = re::global<uint32_t>(0x5be674);
uint32_t& g_index_5c0110 = re::global<uint32_t>(0x5c0110);
uint32_t& g_limit_5c6b8c = re::global<uint32_t>(0x5c6b8c);
}  // namespace

// Gibt alle belegten Arten der Tabelle g_spw_types frei (Index 698 und 700 ausgenommen) und löscht ihr Bit 0 in +0x38.
// Rückgabe wie im Original: g_spw_types.
// FUNCTION: STTA 0x546fc0
int __cdecl spw_types_release_all_546fc0() {
    uint32_t i = 0;
    for (uint32_t off = 0; off < 0x10680; off += 0x60, ++i) {
        if (!(at<uint8_t>(g_spw_types, off + 0x38) & 1)) continue;
        if (off == 0x10620 || off == 0x105c0) continue;
        spw_type_release_546f10(static_cast<int>(i));
        at<uint32_t>(g_spw_types, off + 0x38) &= ~1u;
    }
    return reinterpret_cast<int>(g_spw_types);
}
RE_HOOK(0x546fc0, spw_types_release_all_546fc0, "56 57 33 ff 33 f6 a1 24 9d 86 00 f6");

// Knoten (0x28 Byte) mit der Kugel (Mittelpunkt +0xc, Radius +0x18), die die beiden Kugeln a und b umschließt; trägt
// sich in +0x1c von a und b ein. Gibt den Knoten zurück, 0 bei fehlendem Speicher.
// FUNCTION: STTA 0x54a520
uint8_t* __cdecl bounding_sphere_merge_54a520(void* heap, uint8_t* a, uint8_t* b) {
    uint8_t* n = static_cast<uint8_t*>(heap_alloc_zero(heap, 0x28));
    if (!n) return nullptr;
    const float ra = at<float>(a, 0x18);
    const float rb = at<float>(b, 0x18);
    const float dx = static_cast<float>(static_cast<double>(at<float>(b, 0xc)) - at<float>(a, 0xc));
    const float dy = static_cast<float>(static_cast<double>(at<float>(b, 0x10)) - at<float>(a, 0x10));
    const double dzd = static_cast<double>(at<float>(b, 0x14)) - at<float>(a, 0x14);
    const float dzf = static_cast<float>(dzd);
    const float d =
        static_cast<float>(std::sqrt(dzd * dzf + static_cast<double>(dy) * dy + static_cast<double>(dx) * dx));
    const double D = d;
    enum { General, CopyA, CopyB } mode;
    if (ra >= rb) {
        if (static_cast<double>(ra) - rb > D)
            mode = CopyA;
        else if (!(D < g_volume_min) && !(D > g_volume_min))
            mode = CopyA;
        else
            mode = General;
    } else {
        if (!(static_cast<double>(rb) - ra > D))
            mode = General;
        else
            mode = CopyB;
    }
    at<int>(n, 8) = 0;
    if (mode == General) {
        const double t = (static_cast<double>(rb) - ra) / D;
        const float x1 = static_cast<float>((static_cast<double>(at<float>(b, 0xc)) + at<float>(a, 0xc)) + t * dx);
        const float y1 = static_cast<float>((static_cast<double>(at<float>(a, 0x10)) + at<float>(b, 0x10)) + t * dy);
        const double z1 = t * dzf + (static_cast<double>(at<float>(a, 0x14)) + at<float>(b, 0x14));
        at<float>(n, 0xc) = static_cast<float>(static_cast<double>(x1) * x7_const_55c308);
        at<float>(n, 0x10) = static_cast<float>(static_cast<double>(y1) * x7_const_55c308);
        at<float>(n, 0x14) = static_cast<float>(z1 * x7_const_55c308);
        at<float>(n, 0x18) = static_cast<float>(((D + rb) + ra) * x7_const_55c308);
    } else {
        uint8_t* s = (mode == CopyA) ? a : b;
        at<uint32_t>(n, 0xc) = at<uint32_t>(s, 0xc);
        at<uint32_t>(n, 0x10) = at<uint32_t>(s, 0x10);
        at<uint32_t>(n, 0x14) = at<uint32_t>(s, 0x14);
        at<uint32_t>(n, 0x18) = at<uint32_t>(s, 0x18);
    }
    at<int>(n, 0x1c) = 0;
    at<void*>(n, 0x20) = a;
    at<void*>(n, 0x24) = b;
    at<void*>(a, 0x1c) = n;
    at<void*>(b, 0x1c) = n;
    return n;
}
RE_HOOK(0x54a520, bounding_sphere_merge_54a520, "8b 44 24 04 83 ec 0c 53 56 57 6a 28");

// Legt einen Ereigniseintrag (0x24 Byte, Schlüssel key bei +8) an und fügt ihn in die nach key sortierte Liste idx der
// Tabelle obj+0xd4 ein; pflegt dabei den Zeiger obj+0xd8[idx] (Schwelle obj+0xe0[idx*5+2]). Gibt 1 zurück, 0 bei
// fehlendem Speicher.
// FUNCTION: STTA 0x541fc0
int __cdecl event_insert_sorted_541fc0(uint8_t* obj, float key, uint32_t a, int idx, uint32_t b, const uint32_t* src) {
    uint8_t* n = static_cast<uint8_t*>(heap_alloc(g_event_heap, 0x24));
    if (!n) return 0;
    at<uint32_t>(n, 0x18) = b;
    at<float>(n, 8) = key;
    at<uint32_t>(n, 0xc) = a;
    at<uint8_t*>(n, 0x10) = obj;
    at<int>(n, 0x14) = idx;
    at<uint32_t>(n, 0x1c) = src[0];
    at<uint32_t>(n, 0x20) = src[1];
    uint8_t* list = at<uint8_t*>(obj, 0xd4) + idx * 8;
    void* c = list_first(list);
    while (c) {
        if (at<float>(c, 8) > key) {
            void** tbl = at<void**>(obj, 0xd8);
            if (c == tbl[idx]) {
                const float* arr = at<float*>(obj, 0xe0);
                if (!(arr[idx * 5 + 2] >= key)) tbl[idx] = n;
            }
            list_push_back(c, n);
            return 1;
        }
        c = list_next(list, c);
    }
    void** tbl = at<void**>(obj, 0xd8);
    if (!list_is_empty(list)) {
        void* f = list_first(list);
        if (tbl[idx] == f) {
            void* l = list_last(list);
            const float e = at<float*>(obj, 0xe0)[idx * 5 + 2];
            if (!(at<float>(l, 8) > e) && !(e >= key)) tbl[idx] = n;
        }
    } else {
        tbl[idx] = n;
    }
    list_push_back(list, n);
    return 1;
}
RE_HOOK(0x541fc0, event_insert_sorted_541fc0, "a1 30 9d 86 00 53 55 56 57 6a 24 50");

// Zeichnet für jeden Block des Eintrags (obj+0xb4)->+0x64 + obj+0xb8 * 0x38 die Dreiecke: Eckpunkte (0x1c Byte,
// Position über obj+0x2c und die Matrix 0x5d28c0 umgerechnet) bauen und an die Funktion +0xd4 der Tabelle 0x5c6f38
// übergeben. Rückgabe wie im Original die Zahl der Blöcke (0 ohne Objekt).
// FUNCTION: STTA 0x54b020
uint32_t __cdecl object_draw_batches_54b020(uint8_t* obj, uint32_t arg) {
    if (!obj) return 0;
    memcpy(g_matrix_5d28c0, g_matrix_8628a0, sizeof(g_matrix_5d28c0));
    const float offx = g_offset_862850;
    const float offy = g_offset_862854;
    uint8_t* e = at<uint8_t*>(at<uint8_t*>(obj, 0xb4), 0x64) + at<int>(obj, 0xb8) * 0x38;
    uint32_t outer = 0;
    if (at<uint32_t>(e, 8) == 0) return 0;
    do {
        alignas(4) uint8_t buf[0x54];
        uint8_t* idxarr = at<uint8_t*>(e, 0x2c);
        for (uint32_t j = 0; j < at<uint32_t>(e, 0xc); ++j) {
            uint8_t* v = buf + j * 0x1c;
            at<uint32_t>(v, 0) = 0;
            v[4] = 0xff;
            v[5] = 0xff;
            v[6] = 0xff;
            v[7] = 0xff;
            const uint32_t k = at<uint32_t>(idxarr, outer * 0x24 + 0x14 + j * 4);
            uint8_t* src = at<uint8_t*>(e, 0x28) + k * 0x14;
            float tmp[3] = {at<float>(src, 0), at<float>(src, 4), at<float>(src, 8)};
            vec3_transform(reinterpret_cast<const float*>(obj + 0x2c), tmp, tmp);
            tmp[0] = tmp[0] + offx;
            tmp[1] = tmp[1] + offy;
            vec3_transform(reinterpret_cast<const float*>(&g_matrix_5d28c0[0]), tmp, reinterpret_cast<float*>(v + 8));
            at<uint32_t>(v, 0x14) = at<uint32_t>(src, 0xc);
            at<uint32_t>(v, 0x18) = at<uint32_t>(src, 0x10);
        }
        using DrawFn = int(__cdecl*)(uint32_t, void*, uint32_t, int, uint32_t, int, uint32_t);
        reinterpret_cast<DrawFn>(at<uint32_t>(g_ctx_5c6f38, 0xd4))(
            g_ctx_5c7aa0, buf, at<uint32_t>(e, 0xc) | 0x80000000u, 1, at<uint32_t>(idxarr, outer * 0x24), 0, arg);
        ++outer;
    } while (outer < at<uint32_t>(e, 8));
    return outer;
}
RE_HOOK(0x54b020, object_draw_batches_54b020, "8b 44 24 04 83 ec 78 53 33 db 55 56");

// Füllt zwei Tabellen im Datensatz s: 5x5 Einträge (0x1c Byte) ab +0x145c (Koordinaten, Index, Maske) und 8x5x5
// Float-Paare ab +0x1718 (Spiegelung nach Bit 29 bis 31 von k << 29). Rückgabe wie im Original das Ende der zweiten
// Tabelle.
// FUNCTION: STTA 0x543c70
float* __cdecl grid_tables_init_543c70(uint8_t* s) {
    float* cur = reinterpret_cast<float*>(s + 0x145c);
    for (uint32_t i = 0; i < 5; ++i) {
        const double fi = i;
        const float fv = static_cast<float>(fi * g_float_55ca14);
        const double A = fi - g_float_55c358;
        const int bit = 1 << (i + 5);
        for (uint32_t j = 0; j < 5; ++j) {
            const double fj = j;
            at<int>(cur, 0x14) = at<int>(s, 0x1d9c) * static_cast<int>(i) + static_cast<int>(j);
            at<float>(cur, 0) = static_cast<float>(fj * g_float_55ca10);
            at<float>(cur, 4) = fv;
            at<float>(cur, 8) = static_cast<float>((fj - g_float_55c358) * at<float>(s, 0x1da8));
            at<float>(cur, 0xc) = static_cast<float>(A * at<float>(s, 0x1da8));
            at<int>(cur, 0x10) = 0;
            at<int>(cur, 0x18) = (1 << j) + bit;
            cur += 7;
        }
    }
    float* p = reinterpret_cast<float*>(s + 0x1718);
    const double vmax = g_float_one;
    for (uint32_t k = 0; k < 8; ++k) {
        const uint32_t kk = k << 29;
        for (uint32_t m = 0; m < 5; ++m) {
            const double M = static_cast<double>(m) * g_float_55c418;
            for (uint32_t n = 0; n < 5; ++n) {
                const double N = static_cast<double>(n) * g_float_55c418;
                const float u = static_cast<float>(M);
                double X;
                float Y;
                if (kk & 0x20000000) {
                    const double Np = vmax - N;
                    X = vmax - static_cast<double>(u);
                    Y = static_cast<float>(vmax - Np);
                } else {
                    X = N;
                    Y = u;
                }
                if (kk & 0x80000000u) X = vmax - X;
                if (kk & 0x40000000) Y = static_cast<float>(vmax - static_cast<double>(Y));
                p[0] = static_cast<float>(X);
                p[1] = static_cast<float>(vmax - static_cast<double>(Y));
                p += 2;
            }
        }
    }
    return p;
}
RE_HOOK(0x543c70, grid_tables_init_543c70, "83 ec 1c 53 55 56 8b 74 24 2c 57 33");

// Wie 0x543f60: Rasterzelle zu uv suchen, aber statt der drei Werte wird aus der Ebene des Dreiecks (p0, p1, p2) die
// Höhe uv[2] berechnet. 1 bei Treffer, 0 sonst.
// FUNCTION: STTA 0x544540
int __cdecl grid_tri_height_544540(uint8_t* p1, float* uv) {
    uint8_t* ctx = at<uint8_t*>(p1, 0xe0);
    if (!(uv[0] >= g_volume_min)) return 0;
    if (!(uv[1] >= g_volume_min)) return 0;
    const double lim = at<float>(ctx, 0x1db0);
    if (!(static_cast<double>(g_dim_862794) * lim >= static_cast<double>(uv[0]))) return 0;
    if (!(static_cast<double>(g_dim_862798) * lim >= static_cast<double>(uv[1]))) return 0;
    const double s = at<float>(ctx, 0x1dac);
    const double a = s * static_cast<double>(uv[0]);
    const float bf = static_cast<float>(s * static_cast<double>(uv[1]));
    const int x = static_cast<int>(a);
    const int y = static_cast<int>(static_cast<double>(bf));
    const int width = at<int>(ctx, 0x1d9c);
    const int idx = width * y + x;
    const float xf = static_cast<float>(static_cast<uint32_t>(x));
    const double fa = a - static_cast<double>(xf);
    const float yf = static_cast<float>(static_cast<uint32_t>(y));
    const double by = static_cast<double>(bf) - static_cast<double>(yf);
    const int dy = idx - y;
    uint8_t* tri = at<uint8_t*>(ctx, 0x1dd0);
    const float* arr = at<float*>(ctx, 0x1dcc);
    const double scale = at<float>(ctx, 0x1da8);
    const double vmax = g_float_one;
    const float* p;
    // Beide Zweige unten setzen X, Y und h (special oder nicht); die Anfangswerte sind nur für C4701 da.
    double X = 0.0, Y = 0.0;
    float h = 0.0f;
    bool special = false;
    if ((x ^ y) & 1) {
        if (by >= vmax - fa) {
            special = true;
            p = reinterpret_cast<const float*>(tri + dy * 0x18);
            X = static_cast<double>(static_cast<uint32_t>(x + 1)) * scale;
            Y = static_cast<double>(static_cast<uint32_t>(y + 1)) * scale;
            h = arr[(width + idx + 1) * 4];
        } else {
            p = reinterpret_cast<const float*>(tri + dy * 0x18 + 0xc);
        }
    } else {
        p = reinterpret_cast<const float*>(tri + dy * 0x18 + (by >= fa ? 0 : 0xc));
    }
    if (!special) {
        X = static_cast<double>(xf) * scale;
        Y = static_cast<double>(yf) * scale;
        h = arr[idx * 4];
    }
    double S = X * p[0] + static_cast<double>(h) * p[2];
    S = S + Y * p[1];
    const double Dt = static_cast<double>(p[0]) * uv[0] + static_cast<double>(uv[1]) * p[1];
    uv[2] = static_cast<float>((S - Dt) / p[2]);
    return 1;
}
RE_HOOK(0x544540, grid_tri_height_544540, "8b 4c 24 08 8b 44 24 04 83 ec 10 d9");

// Zeichnet die Dreiecke jedes Knotens der Liste a+0x10 (Knoten: Anzahl +8, Eckpunkte ab +0xc, je 0x1c Byte, drei pro
// Dreieck) über die Funktion +0xdc der Tabelle von b. Rückgabe 0 wie im Original (letztes list_next).
// FUNCTION: STTA 0x54b4b0
int __cdecl batch_draw_triangles_54b4b0(uint8_t* a, uint8_t* b, uint32_t arg) {
    uint8_t* dev = at<uint8_t*>(b, 0x50);
    uint8_t* m = at<uint8_t*>(at<uint8_t*>(b, 0x54), 8) + 0x5c;
    uint8_t* vt = at<uint8_t*>(at<uint8_t*>(dev, 0x74), 8);
    void* list = a + 0x10;
    uint8_t* node = static_cast<uint8_t*>(list_first(list));
    uint8_t* e = at<uint8_t*>(a, 0xc);
    const uint32_t u = at<uint32_t>(e, 0xa0);
    using DrawFn = int(__cdecl*)(void*, int, void*, int, int, uint32_t, int, uint32_t);
    while (node) {
        uint8_t* src = node + 0xc;
        if (at<uint32_t>(node, 8) != 0) {
            uint32_t done = 0;
            do {
                alignas(4) uint8_t buf[0x54];
                uint8_t* v = buf;
                for (int k = 0; k < 3; ++k) {
                    vec3_transform(reinterpret_cast<const float*>(m), reinterpret_cast<const float*>(src + 8),
                                   reinterpret_cast<float*>(v + 8));
                    at<uint32_t>(v, 0x14) = at<uint32_t>(src, 0x14);
                    at<uint32_t>(v, 0x18) = at<uint32_t>(src, 0x18);
                    if (at<uint8_t>(e, 0xc) & 0x80) {
                        at<float>(v, 0x14) = at<float>(e, 0xd4) + at<float>(v, 0x14);
                        at<float>(v, 0x18) = at<float>(e, 0xd8) + at<float>(v, 0x18);
                    }
                    if (at<uint32_t>(e, 0xc) & 0x100) {
                        const uint32_t val = at<uint32_t>(src, 4);
                        const uint32_t sub = at<uint32_t>(e, 0xdc);
                        at<uint32_t>(v, 4) = (val > sub) ? (val - sub) : (val & 0xffffff);
                    } else {
                        at<uint32_t>(v, 4) = at<uint32_t>(src, 4);
                    }
                    at<uint32_t>(v, 0) = at<uint32_t>(src, 0);
                    src += 0x1c;
                    v += 0x1c;
                }
                const int mode = at<int>(e, 0x14);
                const DrawFn fn = reinterpret_cast<DrawFn>(at<uint32_t>(vt, 0xdc));
                if (mode == 1 || mode == 3)
                    fn(dev, 8, buf, 3, 1, u, 0, arg);
                else if (mode == 2)
                    fn(dev, 0xb, buf, 3, 1, u, 0, arg);
                done += 3;
            } while (done < at<uint32_t>(node, 8));
        }
        node = static_cast<uint8_t*>(list_next(list, node));
    }
    return 0;
}
RE_HOOK(0x54b4b0, batch_draw_triangles_54b4b0, "83 ec 68 8b 44 24 70 53 55 56 8b 58");

// Rekursives Zeichnen einer Gelenkhierarchie (Tabelle g_spw_types, Art obj+0x14): Eintrag idx der Liste, Orientierung
// über den TQS-Stapel tqs, Aufruf der Funktion +0xf4 der Tabelle 0x5c4f48; Kinder (node[0]) rekursiv, danach ggf. die
// Unterart +0x44. Gibt den fortgeschriebenen Index zurück.
// FUNCTION: STTA 0x541200
int __cdecl spw_instance_draw_recursive_541200(int idx, uint8_t* obj, int* tqs, uint32_t p4) {
    uint8_t* info = nullptr;
    uint8_t* tp = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28);
    uint8_t* rec = tp + g_index_5c0110 * 16;
    uint8_t* tbl2 = at<uint8_t*>(tp, 0xc);
    const int off = idx * 0x7c;
    uint8_t* node = at<uint8_t*>(rec, 0xc) + off;
    alignas(4) uint32_t buf[8];
    float q[4];
    const float* vec;
    if (idx == 0) {
        vec = reinterpret_cast<const float*>(obj + 0x18);
    } else {
        info = at<uint8_t*>(obj, 0xe4) + at<int>(tbl2 + off, 4) * 0x4c;
        reinterpret_cast<void(__cdecl*)(void*, void*, int, int)>(at<uint32_t>(info, 0x14))(obj, info, 0, 0);
        if (at<int>(obj, 0x110) == at<int>(tbl2 + off, 4)) {
            memcpy(buf, info + 0x1c, 32);
            euler_xz_to_quat_53d0e0(reinterpret_cast<const float*>(obj + 0x114), q);
            quat_mul_53cef0(q, reinterpret_cast<const float*>(info + 0x28), reinterpret_cast<float*>(&buf[3]));
            vec = reinterpret_cast<const float*>(buf);
        } else {
            vec = reinterpret_cast<const float*>(info + 0x1c);
        }
    }
    const uint32_t flags = at<uint32_t>(obj, 0xc);
    float t[4];
    const float* mat;
    if (flags & 0x2000000) {
        if (flags & 0x80000000u) {
            mat = reinterpret_cast<const float*>(obj + 0x128);
        } else {
            for (int k = 0; k < 4; ++k)
                t[k] = static_cast<float>(static_cast<double>(at<float>(obj, 0x138 + k * 4)) *
                                          at<float>(obj, 0x128 + k * 4) * g_float_55c9c8);
            mat = t;
        }
    } else {
        mat = reinterpret_cast<const float*>(at<uint8_t*>(obj, 0xdc) + 0x138);
    }
    uint8_t* top = reinterpret_cast<uint8_t*>(tqs_stack_push_53d780(tqs, vec));
    if (g_flag_5ad10c == 1) {
        if (at<uint8_t>(obj, 0xc) & 8) at<uint32_t>(node, 0x2c) |= 4;
        using Fn = int(__cdecl*)(uint32_t, void*, void*, const float*, uint32_t, uint32_t, void*, uint32_t);
        reinterpret_cast<Fn>(at<uint32_t>(g_ctx_5c4f48, 0xf4))(g_data_5c69ec, node, top + 0x20, mat, p4,
                                                               at<uint32_t>(rec, 4), &g_data_5c69f0, g_data_5be674);
    }
    for (int i = 0; i < at<int>(node, 0); ++i) idx = spw_instance_draw_recursive_541200(idx + 1, obj, tqs, 0xffffffffu);
    if (!(at<uint32_t>(obj, 0xc) & 0x100000) && at<int>(node, 0x28) == 2) {
        uint8_t* sub = at<uint8_t*>(info, 0x44);
        if (sub) {
            const uint32_t e = at<uint32_t>(g_spw_types, at<int>(sub, 0x14) * 0x60 + 0x20) - 1;
            const uint32_t lim = g_limit_5c6b8c;
            g_index_5c0110 = lim;
            if (!(lim < e)) g_index_5c0110 = e;
            spw_instance_draw_recursive_541200(2, sub, tqs, 0xffffffffu);
        }
    }
    tqs_stack_pop_53d750(tqs);
    return idx;
}
RE_HOOK(0x541200, spw_instance_draw_recursive_541200, "83 ec 48 53 8b 5c 24 54 8b 0d 24 9d");

// Farbe *color (0x00RRGGBB) plus die Beiträge der Lichter der Liste g_ctx_5c725c+0xf0 (Anzahl
// g_counts_5d2580[g_index_5c7dd0]) an der Position pos, auf 255 begrenzt, gepackt nach out+4 (pack_floats_to_rgba).
// Ohne Lichter wird *color nach out+4 kopiert.
// FUNCTION: STTA 0x54ba30
int __cdecl vertex_light_color_54ba30(const float* pos, const uint32_t* color, uint8_t* out) {
    uint32_t n = (&g_counts_5d2580)[g_index_5c7dd0];
    if (n == 0) {
        at<uint32_t>(out, 4) = *color;
        return reinterpret_cast<int>(out);
    }
    const uint32_t c = *color;
    float f[4];
    f[0] = static_cast<float>((c >> 16) & 0xff);
    f[1] = static_cast<float>((c >> 8) & 0xff);
    f[2] = static_cast<float>(c & 0xff);
    f[3] = 255.0f;
    uint8_t* node = static_cast<uint8_t*>(list_first(g_ctx_5c725c + 0xf0));
    for (; n != 0; --n) {
        const float dxf = static_cast<float>(static_cast<double>(at<float>(node, 0x4c)) - pos[0]);
        const float dyf = static_cast<float>(static_cast<double>(at<float>(node, 0x50)) - pos[1]);
        const double dzd = static_cast<double>(at<float>(node, 0x54)) - pos[2];
        const float dzf = static_cast<float>(dzd);
        const double sum = dzd * dzf + static_cast<double>(dyf) * dyf + static_cast<double>(dxf) * dxf;
        const float sf = static_cast<float>(sum);
        if (!(sum >= static_cast<double>(at<float>(node, 0x84)))) {
            const double fac = static_cast<double>(g_float_one) - static_cast<double>(sf) * at<float>(node, 0x88);
            const float facf = static_cast<float>(fac);
            if (fac > static_cast<double>(g_volume_min)) {
                double w = facf;
                bool apply = true;
                if (at<int>(node, 0x98) == 3) {
                    const double dot = static_cast<double>(dzf) * at<float>(node, 0x3c) +
                                       static_cast<double>(dyf) * at<float>(node, 0x38) +
                                       static_cast<double>(dxf) * at<float>(node, 0x34);
                    apply = false;
                    if (!(dot >= static_cast<double>(g_volume_min))) {
                        const double dot2 = dot * dot;
                        const double sk = static_cast<double>(sf) * at<float>(node, 0x64);
                        if (dot2 > sk) {
                            w = ((dot2 / static_cast<double>(sf) - at<float>(node, 0x64)) * at<float>(node, 0x6c)) *
                                static_cast<double>(facf);
                            apply = true;
                        }
                    }
                }
                if (apply) {
                    f[2] = static_cast<float>(w * at<float>(node, 0xa8) + f[2]);
                    f[1] = static_cast<float>(w * at<float>(node, 0xa4) + f[1]);
                    f[0] = static_cast<float>(w * at<float>(node, 0xa0) + f[0]);
                }
            }
        }
        node = static_cast<uint8_t*>(list_next(g_ctx_5c725c + 0xf0, node));
    }
    if (f[0] > g_volume_scale) f[0] = 255.0f;
    if (f[1] > g_volume_scale) f[1] = 255.0f;
    if (f[2] > g_volume_scale) f[2] = 255.0f;
    return pack_floats_to_rgba_53c640(f, reinterpret_cast<uint32_t*>(out + 4));
}
RE_HOOK(0x54ba30, vertex_light_color_54ba30, "a1 d0 7d 5c 00 83 ec 1c 8b 4c 24 24");

// ---- Welle 13, Paket 9 (54 bis 788 Byte)
namespace {
auto* const list_move_all_to_front_128_53e490 = re::orig<void* __cdecl(void*, void*)>(0x53e490);
auto* const pooled_block_to_list_53daa0 = re::orig<void* __cdecl(uint8_t*, void*)>(0x53daa0);
void*& g_heap_869f10_w7 = re::global<void*>(0x869f10);
const float& g_float_55c31c = re::global<const float>(0x55c31c);
uint8_t*& g_5c7dc4 = re::global<uint8_t*>(0x5c7dc4);
int& g_dat_5c7dd4 = re::global<int>(0x5c7dd4);
const char& g_str_5ad724 = re::global<const char>(0x5ad724);
uint8_t*& g_dat_5d2560 = re::global<uint8_t*>(0x5d2560);
void*& g_dat_5d28a0 = re::global<void*>(0x5d28a0);
uint8_t*& g_dat_5c6dac = re::global<uint8_t*>(0x5c6dac);

// Wie im Original: Ergebnis von 0x54a6c0 (ST0, ungerundet) gegen best und g_volume_min vergleichen. Liefert 1 und
// schreibt den Wert nach *best, wenn best == g_volume_min (auch bei NaN) oder der Wert kleiner als best ist.
int extent_better(const void* a, const void* b, float* best) {
    const float* vmin = &g_volume_min;
    int take;
    __asm {
        push b
        push a
        mov eax, offset sphere_pair_extent_54a6c0
        call eax
        add esp, 8
        mov ecx, best
        fld dword ptr [ecx]
        mov edx, vmin
        fcomp dword ptr [edx]
        fnstsw ax
        test ah, 0x40
        jnz L_take
        fld dword ptr [ecx]
        _emit 0xd8
        _emit 0xd9  // fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz L_skip
    L_take:
        fstp dword ptr [ecx]
        mov take, 1
        jmp L_done
    L_skip:
        fstp st(0)
        mov take, 0
    L_done:
    }
    return take;
}
}  // namespace

// Wie 0x541fc0, aber der Schlüssel key wird zuerst über 0x542200 skaliert.
// FUNCTION: STTA 0x542160
int __cdecl event_insert_scaled_542160(uint8_t* obj, float key, uint32_t a, int idx, uint32_t b, const uint32_t* src) {
    return event_insert_sorted_541fc0(obj, scale_55c688(obj, key), a, idx, b, src);
}

RE_HOOK(0x542160, event_insert_scaled_542160, "8b 44 24 18 8b 4c 24 14");

// Wie 0x541fc0, aber der Schlüssel ist ein Feld aus der Typtabelle: (Typ des Objekts, +0x14) -> Zeiger +0x2c -> Eintrag
// idx (0x24 Byte) Feld +0x1c, als Zahl ohne Vorzeichen in float gewandelt.
// FUNCTION: STTA 0x5421a0
int __cdecl event_insert_type_field_5421a0(uint8_t* obj, uint32_t a, int idx, uint32_t b, const uint32_t* src) {
    uint8_t* ent = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x2c);
    const uint32_t v = at<uint32_t>(ent, idx * 0x24 + 0x1c);
    return event_insert_sorted_541fc0(obj, static_cast<float>(v), a, idx, b, src);
}

RE_HOOK(0x5421a0, event_insert_type_field_5421a0, "83 ec 08 8b 44 24 1c");

// Farbe an der Gleitkommastelle (x, y) eines Gitters (16 Byte je Zelle, Farbe bei +0xc, Zeilenbreite width): die vier
// Nachbarn (0x53d820) mit den Nachkommaanteilen mischen. 1:1 aus dem Maschinencode (x87, __ftol, FILD qword).
// FUNCTION: STTA 0x544c60
__declspec(naked) uint32_t __cdecl grid_color_bilerp_544c60(const uint8_t* /*grid*/, int /*width*/, float /*x*/,
                                                            float /*y*/) {
    __asm {
        sub esp, 0x8
        fld dword ptr [esp + 0x14]
        push ebx
        push ebp
        push esi
        push edi
        mov eax, 0x54dd50
        call eax
        fld dword ptr [esp + 0x28]
        mov ebp, eax
        mov eax, 0x54dd50
        call eax
        mov edx, dword ptr [esp + 0x20]
        mov ecx, eax
        imul ecx, edx
        mov ebx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x10], eax
        xor eax, eax
        add ecx, ebp
        mov dword ptr [esp + 0x14], eax
        add edx, ecx
        fild qword ptr [esp + 0x10]
        lea esi, [ecx + 0x1]
        mov dword ptr [esp + 0x10], ebp
        shl ecx, 0x4
        mov ecx, dword ptr [ecx + ebx*1 + 0xc]
        mov dword ptr [esp + 0x14], eax
        fsubr dword ptr [esp + 0x28]
        push ecx
        lea edi, [edx + 0x1]
        shl edi, 0x4
        fstp dword ptr [esp]
        fild qword ptr [esp + 0x14]
        mov edi, dword ptr [edi + ebx*1 + 0xc]
        push ecx
        shl edx, 0x4
        fsubr dword ptr [esp + 0x2c]
        mov edx, dword ptr [edx + ebx*1 + 0xc]
        shl esi, 0x4
        fstp dword ptr [esp]
        mov esi, dword ptr [esi + ebx*1 + 0xc]
        push edi
        push edx
        push esi
        push ecx
        mov eax, 0x53d820
        call eax
        add esp, 0x18
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8
        ret
    }
}
RE_HOOK(0x544c60, grid_color_bilerp_544c60, "83 ec 08 d9 44 24 14");

// Strahl (origin, dir) gegen das Dreieck v0, v1, v2: bei Treffer 1, Trefferpunkt nach out_point, Abstandsquadrat nach
// out_dist_sq; sonst 0. Ablauf wie Möller-Trumbore (aus dem Rechenmuster geschlossen). 1:1 aus dem Maschinencode (x87
// mit Zwischenspeicherungen im Argumentbereich).
// FUNCTION: STTA 0x549880
__declspec(naked) int __cdecl ray_triangle_hit_549880(const float* /*origin*/, const float* /*dir*/,
                                                      const float* /*v0*/, const float* /*v1*/, const float* /*v2*/,
                                                      float* /*out_point*/, float* /*out_dist_sq*/) {
    __asm {
        sub esp, 0x24
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [esp + 0x2c]
        push esi
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x8]
        fsub dword ptr [ecx + 0x8]
        mov eax, dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fstp dword ptr [esp + 0x4]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x8]
        fld dword ptr [eax + 0x8]
        fsub dword ptr [ecx + 0x8]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [edx + 0x4]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [edx + 0x8]
        _emit 0xde  // fsubp
        _emit 0xe9
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edx + 0x8]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [edx]
        _emit 0xde  // fsubp
        _emit 0xe9
        fld dword ptr [esp + 0x20]
        fmul dword ptr [edx]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edx + 0x4]
        _emit 0xde  // fsubp
        _emit 0xe9
        _emit 0xd9  // fld st0
        _emit 0xc0
        fmul dword ptr [esp + 0xc]
        _emit 0xd9  // fld st2
        _emit 0xc2
        fmul dword ptr [esp + 0x8]
        _emit 0xde  // faddp
        _emit 0xc1
        _emit 0xd9  // fld st3
        _emit 0xc3
        fmul dword ptr [esp + 0x4]
        _emit 0xde  // faddp
        _emit 0xc1
        fst dword ptr [esp + 0x34]
        _emit 0xd8  // fcomp float ptr [0x0055c5f8]
        _emit 0x1d
        _emit 0xf8
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz L_54992e
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_549925:
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_549927:
        xor eax, eax
        pop esi
        add esp, 0x24
        ret
    L_54992e:
        mov esi, dword ptr [esp + 0x2c]
        fld dword ptr [esi]
        fsub dword ptr [ecx]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [ecx + 0x8]
        fst dword ptr [esp + 0x18]
        _emit 0xd8  // fmul st1
        _emit 0xc9
        fld dword ptr [esp + 0x14]
        _emit 0xd8  // fmul st3
        _emit 0xcb
        _emit 0xde  // faddp
        _emit 0xc1
        fld dword ptr [esp + 0x10]
        _emit 0xd8  // fmul st4
        _emit 0xcc
        _emit 0xde  // faddp
        _emit 0xc1
        fstp dword ptr [esp + 0x38]
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xdd  // fstp st0
        _emit 0xd8
        fld dword ptr [esp + 0x38]
        _emit 0xdc  // fcomp double ptr [0x0055c590]
        _emit 0x1d
        _emit 0x90
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jnz L_549927
        fld dword ptr [esp + 0x38]
        fcomp dword ptr [esp + 0x34]
        fnstsw ax
        test ah, 0x41
        jz L_549927
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x8]
        _emit 0xde  // fsubp
        _emit 0xe9
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x4]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0xc]
        _emit 0xde  // fsubp
        _emit 0xe9
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x8]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x4]
        _emit 0xde  // fsubp
        _emit 0xe9
        _emit 0xd9  // fxch st2
        _emit 0xca
        fmul dword ptr [edx]
        _emit 0xd9  // fxch st2
        _emit 0xca
        fmul dword ptr [edx + 0x8]
        _emit 0xde  // faddp st2,st0
        _emit 0xc2
        fmul dword ptr [edx + 0x4]
        _emit 0xde  // faddp
        _emit 0xc1
        fst dword ptr [esp + 0x3c]
        _emit 0xd8  // fcomp float ptr [0x0055c324]
        _emit 0x1d
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jnz L_549927
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esp + 0x38]
        fcomp dword ptr [esp + 0x34]
        fnstsw ax
        test ah, 0x41
        jz L_549927
        _emit 0xd9  // fld float ptr [0x0055c30c]
        _emit 0x05
        _emit 0x0c
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fdiv dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x40]
        _emit 0xd9  // fld st0
        _emit 0xc0
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x4]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x8]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x18]
        _emit 0xd9  // fld st1
        _emit 0xc1
        fmul dword ptr [esp + 0x1c]
        _emit 0xd8  // fadd st0,st1
        _emit 0xc1
        fstp dword ptr [esp + 0x38]
        _emit 0xdd  // fstp st0
        _emit 0xd8
        fld dword ptr [esp + 0x38]
        fstp dword ptr [eax]
        _emit 0xd9  // fld st0
        _emit 0xc0
        fmul dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x14]
        fst dword ptr [esp + 0x34]
        fstp dword ptr [eax + 0x4]
        fmul dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x18]
        fst dword ptr [eax + 0x8]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [ecx]
        fstp dword ptr [eax]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [ecx + 0x4]
        fstp dword ptr [eax + 0x4]
        fadd dword ptr [ecx + 0x8]
        fst dword ptr [eax + 0x8]
        fld dword ptr [eax]
        fsub dword ptr [esi]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x20]
        fsub dword ptr [esi + 0x8]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [edx]
        _emit 0xd9  // fld st1
        _emit 0xc1
        fmul dword ptr [edx + 0x8]
        _emit 0xde  // faddp
        _emit 0xc1
        fld dword ptr [esp + 0x20]
        fmul dword ptr [edx + 0x4]
        _emit 0xde  // faddp
        _emit 0xc1
        _emit 0xd8  // fcomp float ptr [0x0055c324]
        _emit 0x1d
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jnz L_549925
        _emit 0xd9  // fld st0
        _emit 0xc0
        _emit 0xd8  // fmul st1
        _emit 0xc9
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x44]
        pop esi
        _emit 0xde  // faddp
        _emit 0xc1
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        _emit 0xde  // faddp
        _emit 0xc1
        fstp dword ptr [eax]
        mov eax, 0x1
        _emit 0xdd  // fstp st0
        _emit 0xd8
        add esp, 0x24
        ret
    }
}
RE_HOOK(0x549880, ray_triangle_hit_549880, "83 ec 24 8b 44 24 34");

// Baut aus den Kugeln der Kinder (Liste obj+0xe4, darin Listen +0x68, ohne den Eintrag mit Namen 0x5ad724) eine
// Kugelhierarchie: je Kind ein Knoten (0x28 Byte, aus heap) mit Mittelpunkt (0x53c760) und Radius (+0xac mal Matrixwert
// +0x60), dann werden immer die beiden mit dem kleinsten Abstand (0x54a6c0) über 0x54a520 zusammengefasst, bis einer
// übrig ist (nach *out). Rückgabe 1, bei fehlendem Speicher oder ohne Kinder -1.
// FUNCTION: STTA 0x54a750
int __cdecl bounding_sphere_tree_build_54a750(uint8_t* obj, void* heap, void** out) {
    uint8_t list[8];
    list_init(list);
    void* head = obj + 0xe4;
    g_5c7dc4 = nullptr;
    for (void* outer = list_first(head); outer; outer = list_next(head, outer)) {
        void* sub = static_cast<uint8_t*>(outer) + 0x68;
        void* c = list_first(sub);
        while (c) {
            uint8_t* child = static_cast<uint8_t*>(c);
            uint8_t* shape = at<uint8_t*>(child, 0xb4);
            if (strcmpi_crt(reinterpret_cast<const char*>(shape + 0x1c), &g_str_5ad724) == 0) {
                g_5c7dc4 = child;
            } else {
                uint8_t* n = static_cast<uint8_t*>(heap_alloc_zero(heap, 0x28));
                if (!n) return -1;
                at<void*>(n, 8) = child;
                vec3_transform(reinterpret_cast<const float*>(child + 0x2c),
                               reinterpret_cast<const float*>(shape + 0x54), reinterpret_cast<float*>(n + 0xc));
                at<float>(n, 0x18) = at<float>(child, 0xac) * at<float>(shape, 0x60);
                at<int>(n, 0x1c) = 0;
                at<int>(n, 0x20) = 0;
                at<int>(n, 0x24) = 0;
                ++g_dat_5c7dd4;
                list_push_back(list, n);
            }
            c = list_next(sub, c);
        }
    }
    void* first = list_first(list);
    if (!first) return -1;
    list_remove(first);
    while (!list_is_empty(list)) {
        float best = 0.0f;
        void* best_node = nullptr;
        for (void* n = list_first(list); n; n = list_next(list, n)) {
            if (extent_better(n, first, &best)) best_node = n;
        }
        list_remove(best_node);
        void* merged =
            bounding_sphere_merge_54a520(heap, static_cast<uint8_t*>(first), static_cast<uint8_t*>(best_node));
        if (!merged) return -1;
        list_push_back(list, merged);
        first = list_first(list);
        list_remove(first);
    }
    list_init(first);
    *out = first;
    return 1;
}

RE_HOOK(0x54a750, bounding_sphere_tree_build_54a750, "83 ec 0c 53 55 56");

// Für jeden Knoten der Liste obj+0xbc: ist Bit 0 in +0x18 gesetzt, wird sein Block (+0x10) in den Pool des Kontexts
// 0x5c725c gelegt und über obj_sphere_walk2 (Kugel aus Knoten +0xc, Rückruf 0x54b1c0) abgearbeitet; danach zeichnet
// 0x54b4b0 den Knoten. Rückgabe 0.
// FUNCTION: STTA 0x54b680
int __cdecl object_nodes_collide_draw_54b680(uint8_t* obj, uint32_t arg) {
    g_dat_5d2560 = obj;
    void* list = obj + 0xbc;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        uint8_t* node = static_cast<uint8_t*>(n);
        if (at<uint8_t>(node, 0x18) & 1) {
            void* block = node + 0x10;
            list_move_all_to_front_128_53e490(g_ctx_5c725c, block);
            g_dat_5d28a0 = pooled_block_to_list_53daa0(g_ctx_5c725c, block);
            if (g_dat_5d28a0) {
                uint8_t* shape = at<uint8_t*>(node, 0xc);
                obj_sphere_walk2_549650(obj, reinterpret_cast<float*>(shape + 0xa4), at<float>(shape, 0xb0),
                                        reinterpret_cast<WalkCb2>(0x54b1c0), reinterpret_cast<int>(node));
            }
        }
        batch_draw_triangles_54b4b0(node, g_dat_5c6dac, arg);
    }
    return 0;
}

RE_HOOK(0x54b680, object_nodes_collide_draw_54b680, "53 55 8b 6c 24 0c");

// Liest einen Modelldatensatz aus dem Puffer src nach dst (Kopf +0x30, +0x4c bis +0x58, Maße +0x60 bis +0x6c mal
// 0x55c31c, +0x5c; Daten ab +0x80): legt im Pool 0x869f10 die Tabellen dst[10] (Eckpunkte, 0x14 Byte), dst[12] (12 Byte
// je Eckpunkt), dst[11] (0x24 Byte), dst[13] (0x24 Byte) an, kopiert die Daten hinein und skaliert Positionen und
// Radien. Rückgabe 1, bei fehlendem Speicher 0.
// FUNCTION: STTA 0x546210
int __cdecl model_data_load_546210(uint32_t* dst, uint8_t* src) {
    dst[0] = at<uint32_t>(src, 0x30);
    dst[1] = at<uint32_t>(src, 0x4c);
    dst[2] = at<uint32_t>(src, 0x50);
    dst[3] = at<uint32_t>(src, 0x54);
    dst[4] = at<uint32_t>(src, 0x58);
    const float k = g_float_55c31c;
    reinterpret_cast<float*>(dst)[5] = at<float>(src, 0x60) * k;
    reinterpret_cast<float*>(dst)[6] = at<float>(src, 0x64) * k;
    reinterpret_cast<float*>(dst)[7] = at<float>(src, 0x68) * k;
    reinterpret_cast<float*>(dst)[8] = at<float>(src, 0x6c) * k;
    dst[9] = at<uint32_t>(src, 0x5c);
    dst[10] = reinterpret_cast<uint32_t>(heap_alloc_zero(g_heap_869f10_w7, dst[1] * 0x14));
    dst[12] = reinterpret_cast<uint32_t>(heap_alloc_zero(g_heap_869f10_w7, dst[1] * 0xc));
    dst[11] = reinterpret_cast<uint32_t>(heap_alloc_zero(g_heap_869f10_w7, dst[2] * 0x24));
    dst[13] = reinterpret_cast<uint32_t>(heap_alloc_zero(g_heap_869f10_w7, dst[9] * 0x24));
    if (!dst[10] || !dst[11] || !dst[12] || !dst[13]) return 0;
    const uint32_t stride3 = dst[3] * 4;
    const uint32_t stride4 = dst[4] * 8;
    uint8_t* s = src + 0x80;
    uint8_t* verts = reinterpret_cast<uint8_t*>(dst[10]);
    for (uint32_t i = 0; i < dst[1]; ++i) {
        memcpy_backward_545550(verts + i * 0x14, s, 0xc);
        s += 0xc;
        at<float>(verts, i * 0x14) *= k;
        at<float>(verts, i * 0x14 + 4) *= k;
        at<float>(verts, i * 0x14 + 8) *= k;
        memcpy_backward_545550(verts + i * 0x14 + 0xc, s, stride4);
        s += stride4;
    }
    memcpy_backward_545550(reinterpret_cast<uint8_t*>(dst[12]), s, dst[1] * 0xc);
    s += dst[1] * 0xc;
    uint8_t* faces = reinterpret_cast<uint8_t*>(dst[11]);
    for (uint32_t i = 0; i < dst[2]; ++i) {
        memcpy_backward_545550(faces + i * 0x24, s, 0x14);
        memcpy_backward_545550(faces + i * 0x24 + 0x14, s + 0x14, stride3);
        s += 0x14 + stride3;
    }
    memcpy_backward_545550(reinterpret_cast<uint8_t*>(dst[13]), s, dst[9] * 0x24);
    uint8_t* spheres = reinterpret_cast<uint8_t*>(dst[13]);
    for (uint32_t i = 0; i < dst[9]; ++i) {
        at<float>(spheres, i * 0x24 + 8) *= k;
        at<float>(spheres, i * 0x24 + 0xc) *= k;
        at<float>(spheres, i * 0x24 + 0x10) *= k;
        at<float>(spheres, i * 0x24 + 0x14) *= k;
    }
    return 1;
}

RE_HOOK(0x546210, model_data_load_546210, "56 8b 74 24 08 57");

// Farbe (4 Werte bei obj+0x138) auf eine Zielfarbe zubewegen. Zuerst: hat obj+0xa4 einen Wert und ist copy_from_parent
// gesetzt, wird die Farbe von dort kopiert. Sonst ist das Ziel color (plus add, auf 0 bis 255 begrenzt und über
// 0x55c51c/0x55ca18 gestreckt) oder die Farbe von obj+0xdc; bei step == 0 wird sie sofort gesetzt, sonst wird jeder
// Kanal höchstens um step (bezogen auf den größten Unterschied) verändert und auf 0 bis 255 begrenzt. 1:1 aus dem
// Maschinencode (x87).
// FUNCTION: STTA 0x544dd0
__declspec(naked) int __cdecl color_approach_544dd0(uint8_t* /*obj*/, float /*step*/, int /*copy_from_parent*/,
                                                    const float* /*color*/, const float* /*add*/) {
    __asm {
        mov edx, dword ptr [esp + 0x4]
        sub esp, 0x20
        mov eax, dword ptr [edx + 0xa4]
        push esi
        test eax, eax
        push edi
        jz L_544e0e
        mov eax, dword ptr [esp + 0x34]
        test eax, eax
        jz L_544e0e
        mov eax, 0x138
    L_544df0:
        mov ecx, dword ptr [edx + 0xa4]
        add eax, 0x4
        cmp eax, 0x148
        mov ecx, dword ptr [eax + ecx*1 - 0x4]
        mov dword ptr [eax + edx*1 - 0x4], ecx
        jc L_544df0
        pop edi
        pop esi
        add esp, 0x20
        ret
    L_544e0e:
        mov eax, dword ptr [esp + 0x38]
        test eax, eax
        jz L_544f3b
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x8], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0xc], ecx
        mov ecx, dword ptr [eax + 0x8]
        mov eax, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esp + 0x3c]
        test eax, eax
        jz L_544f61
        fld dword ptr [esp + 0x8]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x8]
        _emit 0xd9  // fld float ptr [0x0055c314]
        _emit 0x05
        _emit 0x14
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fcomp dword ptr [esp + 0x2c]
        fnstsw ax
        test ah, 0x1
        jz L_544e76
        mov dword ptr [esp + 0x2c], 0x437f0000
    L_544e76:
        _emit 0xd9  // fld float ptr [0x0055c314]
        _emit 0x05
        _emit 0x14
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fcomp dword ptr [esp + 0x34]
        fnstsw ax
        test ah, 0x1
        jz L_544e8f
        mov dword ptr [esp + 0x34], 0x437f0000
    L_544e8f:
        _emit 0xd9  // fld float ptr [0x0055c314]
        _emit 0x05
        _emit 0x14
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fcomp
        _emit 0xd9
        fnstsw ax
        test ah, 0x1
        jz L_544ea6
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xd9  // fld float ptr [0x0055c314]
        _emit 0x05
        _emit 0x14
        _emit 0xc3
        _emit 0x55
        _emit 0x00
    L_544ea6:
        _emit 0xd9  // fld float ptr [0x0055c324]
        _emit 0x05
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fcomp dword ptr [esp + 0x2c]
        fnstsw ax
        test ah, 0x41
        jnz L_544ebf
        mov dword ptr [esp + 0x2c], 0x0
    L_544ebf:
        _emit 0xd9  // fld float ptr [0x0055c324]
        _emit 0x05
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fcomp dword ptr [esp + 0x34]
        fnstsw ax
        test ah, 0x41
        jnz L_544ed8
        mov dword ptr [esp + 0x34], 0x0
    L_544ed8:
        _emit 0xd9  // fld float ptr [0x0055c324]
        _emit 0x05
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fcomp
        _emit 0xd9
        fnstsw ax
        test ah, 0x41
        jnz L_544eef
        _emit 0xdd  // fstp st0
        _emit 0xd8
        _emit 0xd9  // fld float ptr [0x0055c324]
        _emit 0x05
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
    L_544eef:
        fld dword ptr [esp + 0x2c]
        _emit 0xd8  // fsub float ptr [0x0055c51c]
        _emit 0x25
        _emit 0x1c
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fmul float ptr [0x0055ca18]
        _emit 0x0d
        _emit 0x18
        _emit 0xca
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fadd float ptr [0x0055c51c]
        _emit 0x05
        _emit 0x1c
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        fstp dword ptr [esp + 0x8]
        fld dword ptr [esp + 0x34]
        _emit 0xd8  // fsub float ptr [0x0055c51c]
        _emit 0x25
        _emit 0x1c
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fmul float ptr [0x0055ca18]
        _emit 0x0d
        _emit 0x18
        _emit 0xca
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fadd float ptr [0x0055c51c]
        _emit 0x05
        _emit 0x1c
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        fstp dword ptr [esp + 0xc]
        _emit 0xd8  // fsub float ptr [0x0055c51c]
        _emit 0x25
        _emit 0x1c
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fmul float ptr [0x0055ca18]
        _emit 0x0d
        _emit 0x18
        _emit 0xca
        _emit 0x55
        _emit 0x00
        _emit 0xd8  // fadd float ptr [0x0055c51c]
        _emit 0x05
        _emit 0x1c
        _emit 0xc5
        _emit 0x55
        _emit 0x00
        fstp dword ptr [esp + 0x10]
        jmp L_544f61
    L_544f3b:
        mov eax, dword ptr [edx + 0xdc]
        add eax, 0x138
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x8], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0xc], ecx
        mov ecx, dword ptr [eax + 0x8]
        mov eax, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], eax
    L_544f61:
        fld dword ptr [esp + 0x30]
        _emit 0xd8  // fcomp float ptr [0x0055c324]
        _emit 0x1d
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x40
        jnz L_54504d
        lea edi, [edx + 0x138]
        or esi, 0xffffffff
        mov dword ptr [esp + 0x2c], 0x0
        xor ecx, ecx
        mov edx, edi
    L_544f8b:
        fld dword ptr [esp + ecx*4 + 0x8]
        fsub dword ptr [edx]
        _emit 0xd8  // fcom float ptr [0x0055c324]
        _emit 0x15
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fst dword ptr [esp + ecx*4 + 0x18]
        fnstsw ax
        test ah, 0x1
        jz L_544fa4
        fchs
    L_544fa4:
        fcom dword ptr [esp + 0x2c]
        fnstsw ax
        test ah, 0x41
        jnz L_544fb7
        fstp dword ptr [esp + 0x2c]
        mov esi, ecx
        jmp L_544fb9
    L_544fb7:
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_544fb9:
        inc ecx
        add edx, 0x4
        cmp ecx, 0x4
        jc L_544f8b
        test esi, esi
        jl L_54506e
        fld dword ptr [esp + 0x2c]
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 0x41
        jnz L_544ff9
        fld dword ptr [esp + 0x30]
        fdiv dword ptr [esp + 0x2c]
        lea eax, [esp + 0x18]
        mov ecx, 0x4
    L_544fea:
        _emit 0xd9  // fld st0
        _emit 0xc0
        fmul dword ptr [eax]
        add eax, 0x4
        dec ecx
        fstp dword ptr [eax - 0x4]
        jnz L_544fea
        _emit 0xdd  // fstp st0
        _emit 0xd8
    L_544ff9:
        lea edx, [esp + 0x18]
        mov ecx, edi
        mov esi, 0x4
    L_545004:
        fld dword ptr [edx]
        fadd dword ptr [ecx]
        fst dword ptr [esp + 0x30]
        fstp dword ptr [ecx]
        fld dword ptr [esp + 0x30]
        _emit 0xd8  // fcomp float ptr [0x0055c324]
        _emit 0x1d
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz L_545027
        mov dword ptr [ecx], 0x0
        jmp L_54503e
    L_545027:
        fld dword ptr [esp + 0x30]
        _emit 0xd8  // fcomp float ptr [0x0055c314]
        _emit 0x1d
        _emit 0x14
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x41
        jnz L_54503e
        mov dword ptr [ecx], 0x437f0000
    L_54503e:
        add edx, 0x4
        add ecx, 0x4
        dec esi
        jnz L_545004
        pop edi
        pop esi
        add esp, 0x20
        ret
    L_54504d:
        mov ecx, dword ptr [esp + 0x8]
        lea eax, [edx + 0x138]
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [eax + 0x8], ecx
        mov dword ptr [eax + 0xc], edx
    L_54506e:
        pop edi
        pop esi
        add esp, 0x20
        ret
    }
}
RE_HOOK(0x544dd0, color_approach_544dd0, "8b 54 24 04 83 ec 20");

// Gitter bei +0x1dcc (16 Byte je Zelle, Breite +0x1d9c, Größe +0x1d94 mal +0x1d98 Blöcke zu 4x4): trägt in Feld +4
// jeder Zelle den Betrag der Abweichung vom Mittel der Nachbarn (mal Konstante 0x55c308) ein, stufenweise mit
// Schrittweite 1, 2, 4 (Diamond-Square-Muster, aus dem Rechenmuster geschlossen). 1:1 aus dem Maschinencode.
// FUNCTION: STTA 0x543140
__declspec(naked) int __cdecl terrain_roughness_543140(uint8_t* /*terrain*/) {
    __asm {
        sub esp, 0x38
        mov eax, dword ptr [esp + 0x3c]
        push ebx
        xor ebx, ebx
        mov ecx, dword ptr [eax + 0x1d98]
        mov dword ptr [esp + 0x20], ebx
        cmp ecx, ebx
        mov dword ptr [esp + 0xc], ebx
        jbe L_54344f
        push ebp
        push esi
        push edi
    L_543163:
        mov edx, dword ptr [eax + 0x1d94]
        xor ecx, ecx
        cmp edx, ecx
        mov dword ptr [esp + 0x28], ecx
        jbe L_54342e
    L_543177:
        mov edx, 0x2
        mov edi, 0x1
        mov dword ptr [esp + 0x20], edx
    L_543185:
        mov eax, 0x4
        mov esi, edi
        sub eax, edi
        mov dword ptr [esp + 0x1c], esi
        cmp edi, eax
        mov dword ptr [esp + 0x44], eax
        jg L_5433ff
    L_54319e:
        mov eax, esi
        lea edx, [esi + ebx*1]
        sub eax, edi
        mov dword ptr [esp + 0x10], 0x0
        add eax, ebx
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x30], eax
        jmp L_5431bd
    L_5431b9:
        mov esi, dword ptr [esp + 0x1c]
    L_5431bd:
        mov eax, dword ptr [esp + 0x4c]
        mov edx, dword ptr [esp + 0x10]
        mov ebp, dword ptr [eax + 0x1d9c]
        mov eax, dword ptr [esp + 0x18]
        add eax, edx
        imul eax, ebp
        lea ebx, [eax + esi*1]
        sub eax, edi
        add eax, esi
        mov esi, dword ptr [esp + 0x10]
        lea edx, [ebx + ecx*1]
        add ebx, edi
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [esp + 0x24]
        imul edx, ebp
        add edx, esi
        add ebx, ecx
        add edx, ecx
        add eax, ecx
        mov dword ptr [esp + 0x40], edx
        mov edx, dword ptr [esp + 0x30]
        imul edx, ebp
        add edx, esi
        mov esi, dword ptr [esp + 0x24]
        add esi, edi
        add edx, ecx
        imul esi, ebp
        mov ebp, dword ptr [esp + 0x10]
        add esi, ebp
        mov ebp, dword ptr [esp + 0x4c]
        shl ebx, 0x4
        mov ebp, dword ptr [ebp + 0x1dcc]
        add esi, ecx
        mov dword ptr [esp + 0x34], ebp
        mov ebp, dword ptr [esp + 0x14]
        shl ebp, 0x4
        mov dword ptr [esp + 0x3c], ebp
        mov ebp, dword ptr [esp + 0x34]
        shl eax, 0x4
        fld dword ptr [ebx + ebp*1]
        fadd dword ptr [eax + ebp*1]
        mov dword ptr [esp + 0x38], eax
        mov eax, dword ptr [esp + 0x3c]
        _emit 0xd8  // fmul float ptr [0x0055c308]
        _emit 0x0d
        _emit 0x08
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fsubr dword ptr [eax + ebp*1]
        _emit 0xd8  // fcom float ptr [0x0055c324]
        _emit 0x15
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz L_543260
        fchs
    L_543260:
        mov eax, dword ptr [esp + 0x14]
        shl eax, 0x4
        shl esi, 0x4
        fstp dword ptr [eax + ebp*1 + 0x4]
        mov eax, dword ptr [esp + 0x4c]
        mov ebp, dword ptr [esp + 0x40]
        shl edx, 0x4
        mov ebx, dword ptr [eax + 0x1dcc]
        mov eax, ebp
        shl eax, 0x4
        fld dword ptr [esi + ebx*1]
        fadd dword ptr [edx + ebx*1]
        _emit 0xd8  // fmul float ptr [0x0055c308]
        _emit 0x0d
        _emit 0x08
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fsubr dword ptr [eax + ebx*1]
        _emit 0xd8  // fcom float ptr [0x0055c324]
        _emit 0x15
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz L_5432a2
        fchs
    L_5432a2:
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x10]
        shl ebp, 0x4
        add eax, edx
        fstp dword ptr [ebx + ebp*1 + 0x4]
        cmp eax, 0x4
        mov dword ptr [esp + 0x10], eax
        jle L_5431b9
        mov eax, dword ptr [esp + 0x44]
        mov ebx, edi
        cmp edi, eax
        mov dword ptr [esp + 0x10], ebx
        jg L_5433e9
        mov esi, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x40], eax
    L_5432da:
        mov ebp, dword ptr [esp + 0x18]
        mov eax, ebx
        xor eax, esi
        test edx, eax
        jz L_543354
        mov edx, dword ptr [esp + 0x4c]
        mov eax, dword ptr [edx + 0x1d9c]
        lea edx, [ebx + ebp*1]
        imul edx, eax
        add edx, esi
        add edx, ecx
        mov dword ptr [esp + 0x14], edx
        lea edx, [ebx + edi*1]
        add edx, ebp
        imul edx, eax
        mov eax, ebx
        mov ebx, dword ptr [esp + 0x4c]
        sub eax, edi
        sub edx, edi
        add eax, ebp
        add edx, esi
        imul eax, dword ptr [ebx + 0x1d9c]
        mov ebx, dword ptr [ebx + 0x1dcc]
        add eax, esi
        add eax, edi
        add edx, ecx
        add eax, ecx
        mov ebp, dword ptr [esp + 0x14]
        shl eax, 0x4
        shl edx, 0x4
        fld dword ptr [eax + ebx*1]
        fadd dword ptr [edx + ebx*1]
        shl ebp, 0x4
        _emit 0xd8  // fmul float ptr [0x0055c308]
        _emit 0x0d
        _emit 0x08
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fsubr dword ptr [ebx + ebp*1]
        _emit 0xd8  // fcom float ptr [0x0055c324]
        _emit 0x15
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz L_5433c2
        jmp L_5433c0
    L_543354:
        mov eax, dword ptr [esp + 0x4c]
        mov edx, dword ptr [eax + 0x1d9c]
        lea eax, [ebx + ebp*1]
        imul eax, edx
        add eax, esi
        add eax, ecx
        mov dword ptr [esp + 0x14], eax
        mov eax, ebx
        sub eax, edi
        add eax, ebp
        imul eax, edx
        lea edx, [ebx + edi*1]
        mov ebx, dword ptr [esp + 0x4c]
        add edx, ebp
        sub eax, edi
        imul edx, dword ptr [ebx + 0x1d9c]
        mov ebx, dword ptr [ebx + 0x1dcc]
        add edx, esi
        add edx, edi
        add eax, esi
        add edx, ecx
        add eax, ecx
        shl edx, 0x4
        mov ebp, dword ptr [esp + 0x14]
        fld dword ptr [edx + ebx*1]
        shl eax, 0x4
        shl ebp, 0x4
        fadd dword ptr [eax + ebx*1]
        _emit 0xd8  // fmul float ptr [0x0055c308]
        _emit 0x0d
        _emit 0x08
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fsubr dword ptr [ebx + ebp*1]
        _emit 0xd8  // fcom float ptr [0x0055c324]
        _emit 0x15
        _emit 0x24
        _emit 0xc3
        _emit 0x55
        _emit 0x00
        fnstsw ax
        test ah, 0x1
        jz L_5433c2
    L_5433c0:
        fchs
    L_5433c2:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x20]
        shl eax, 0x4
        fstp dword ptr [eax + ebx*1 + 0x4]
        mov ebx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x40]
        add ebx, edx
        cmp ebx, eax
        mov dword ptr [esp + 0x10], ebx
        jle L_5432da
        jmp L_5433ed
    L_5433e9:
        mov esi, dword ptr [esp + 0x1c]
    L_5433ed:
        mov ebx, dword ptr [esp + 0x18]
        add esi, edx
        cmp esi, eax
        mov dword ptr [esp + 0x1c], esi
        jle L_54319e
    L_5433ff:
        mov edi, edx
        shl edx, 0x1
        cmp edi, 0x5
        mov dword ptr [esp + 0x20], edx
        jl L_543185
        mov eax, dword ptr [esp + 0x4c]
        mov edx, dword ptr [esp + 0x28]
        inc edx
        add ecx, 0x4
        mov esi, dword ptr [eax + 0x1d94]
        mov dword ptr [esp + 0x28], edx
        cmp edx, esi
        jc L_543177
    L_54342e:
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [eax + 0x1d98]
        inc ecx
        add ebx, 0x4
        cmp ecx, edx
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x18], ebx
        jc L_543163
        pop edi
        pop esi
        pop ebp
    L_54344f:
        pop ebx
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x543140, terrain_roughness_543140, "83 ec 38 8b 44 24 3c");

// ---- Welle 14, Paket 11 (0x540000 bis 0x54ffff, bis 300 Byte) ----
namespace {
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_fseek = re::orig<int __cdecl(void*, long, int)>(0x54d8e9);
auto* const crt_fread = re::orig<size_t __cdecl(void*, size_t, size_t, void*)>(0x54dbd7);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const heap_reset = re::orig<int __cdecl(void*)>(0x5322c0);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_malloc = re::orig<void* __cdecl(int)>(0x531de0);
auto* const heap_init = re::orig<void* __cdecl(void*, uint32_t, const char*)>(0x532210);
auto* const strlen_or_0 = re::orig<int __cdecl(const char*)>(0x5454d0);
auto* const field1c_or_zero_54cc40 = re::orig<int __cdecl(void*, void*)>(0x54cc40);
auto* const global_5c7dd0_dec = re::orig<void __cdecl()>(0x54ba20);
auto* const field190_reset_53c940 = re::orig<void* __cdecl(void*)>(0x53c940);
auto* const matrix_stack_reset_53c850 = re::orig<void* __cdecl(void*)>(0x53c850);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const bt_free_531df0 = re::orig<int __cdecl(void*)>(0x531df0);
auto* const dx_error_string_55a9e0 = re::orig<int __stdcall(int, uint32_t, char*)>(0x55a9e0);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const spw_object_file_load_5344a0 = re::orig<int __cdecl(const char*, int, void*, uint32_t)>(0x5344a0);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, uint32_t)>(0x55ba20);
void* __cdecl fn_543820(int ctx, uint32_t* out_w, uint32_t* out_h);  // nachgebaut weiter unten
int __cdecl fn_5492c0(void* node);                                   // nachgebaut weiter unten
int __cdecl fn_540810(void* obj, void* unused);                      // nachgebaut weiter unten
int __cdecl fn_548fb0(uint32_t obj, uint32_t origin, uint32_t dir, uint32_t a4, uint32_t out_point, uint32_t best,
                      uint32_t out_tri);  // nachgebaut weiter unten

char (&g_buf_5c7ddc)[0x1000] = re::global<char[0x1000]>(0x5c7ddc);
int& g_dat_5c6c00 = re::global<int>(0x5c6c00);
int& g_dat_5c6c04 = re::global<int>(0x5c6c04);
void*& g_dat_869d48 = re::global<void*>(0x869d48);
const char& g_str_56a388 = re::global<const char>(0x56a388);
const char& g_str_5610d4 = re::global<const char>(0x5610d4);
const char& g_str_569208 = re::global<const char>(0x569208);
const char& g_str_560a74 = re::global<const char>(0x560a74);
const char& g_str_5ad18c = re::global<const char>(0x5ad18c);
const char& g_str_5ad300 = re::global<const char>(0x5ad300);
const char& g_str_5ad2f0 = re::global<const char>(0x5ad2f0);
const char& g_str_5ad2a4 = re::global<const char>(0x5ad2a4);
const char& g_str_5ad270 = re::global<const char>(0x5ad270);
const char& g_str_5ad33c = re::global<const char>(0x5ad33c);
const char& g_str_5ad37c = re::global<const char>(0x5ad37c);
const char& g_str_5ad374 = re::global<const char>(0x5ad374);
// Zwischenspeicher der Strahlprobe gegen die Kugelhierarchie (0x549420)
float& g_dat_5c6c48 = re::global<float>(0x5c6c48);
uint32_t& g_dat_5c6ccc = re::global<uint32_t>(0x5c6ccc);
uint8_t*& g_dat_5c6cf8 = re::global<uint8_t*>(0x5c6cf8);
float*& g_dat_5c6c20 = re::global<float*>(0x5c6c20);
float*& g_dat_5c6c64 = re::global<float*>(0x5c6c64);
uint32_t& g_dat_5c6cf4 = re::global<uint32_t>(0x5c6cf4);
int& g_dat_5c6c4c = re::global<int>(0x5c6c4c);
uint32_t& g_dat_5c6d0c = re::global<uint32_t>(0x5c6d0c);
float& g_dat_5c6c58 = re::global<float>(0x5c6c58);
float& g_dat_5c6c5c = re::global<float>(0x5c6c5c);
float& g_dat_5c6c60 = re::global<float>(0x5c6c60);
uint32_t& g_dat_5c6c90 = re::global<uint32_t>(0x5c6c90);
uint32_t& g_dat_5c6c94 = re::global<uint32_t>(0x5c6c94);
uint32_t& g_dat_5c6c98 = re::global<uint32_t>(0x5c6c98);
int& g_dat_5c6d10 = re::global<int>(0x5c6d10);
// Strahlprobe 0x540a30
uint32_t& g_dat_862880 = re::global<uint32_t>(0x862880);
int& g_dat_862808 = re::global<int>(0x862808);
float& g_dat_862810 = re::global<float>(0x862810);
float& g_dat_862814 = re::global<float>(0x862814);
float& g_dat_862818 = re::global<float>(0x862818);
float& g_dat_8628e0 = re::global<float>(0x8628e0);
float& g_dat_8628e4 = re::global<float>(0x8628e4);
float& g_dat_8628e8 = re::global<float>(0x8628e8);
uint32_t& g_dat_862804 = re::global<uint32_t>(0x862804);
uint8_t& g_dat_5c34b0 = re::global<uint8_t>(0x5c34b0);
uint8_t& g_dat_5c4db4 = re::global<uint8_t>(0x5c4db4);
// Dreieckstreffer 0x5491a0
int& g_dat_5c6d08 = re::global<int>(0x5c6d08);
int& g_dat_5c6cb4 = re::global<int>(0x5c6cb4);
int& g_dat_5c6cb8 = re::global<int>(0x5c6cb8);
int& g_dat_5c6cbc = re::global<int>(0x5c6cbc);
uint8_t*& g_dat_5c6cc0 = re::global<uint8_t*>(0x5c6cc0);
uint8_t*& g_dat_5c6d04 = re::global<uint8_t*>(0x5c6d04);
// Ebenenschnitt 0x54adc0
uint32_t& g_dat_5d2234 = re::global<uint32_t>(0x5d2234);
uint8_t*& g_dat_5d28a8 = re::global<uint8_t*>(0x5d28a8);
int& g_dat_5d28ac = re::global<int>(0x5d28ac);
// Strahlprobe 0x54a280
float& g_dat_5c6d78 = re::global<float>(0x5c6d78);
uint8_t*& g_dat_5c6d4c = re::global<uint8_t*>(0x5c6d4c);
uint32_t& g_dat_5c6d98 = re::global<uint32_t>(0x5c6d98);
uint32_t& g_dat_5c6d68 = re::global<uint32_t>(0x5c6d68);
uint8_t*& g_dat_5c6d74 = re::global<uint8_t*>(0x5c6d74);
uint32_t& g_dat_5c6d9c = re::global<uint32_t>(0x5c6d9c);
float& g_dat_5c6d30 = re::global<float>(0x5c6d30);
float& g_dat_5c6d34 = re::global<float>(0x5c6d34);
float& g_dat_5c6d38 = re::global<float>(0x5c6d38);

using SpwVisitCb = int(__cdecl*)(uint8_t*, uint32_t, int);
}  // namespace
int __cdecl bsp_leaf_process_54bc90(void* leaf, uint32_t mask);  // nachgebaut weiter unten (naked)
int __cdecl spw_create_dynamic_object_data_53faa0(uint32_t a1, void* a2, uint32_t type, uint32_t parent, uint32_t a5,
                                                  uint32_t a6, uint32_t a7);  // nachgebaut weiter unten
int __cdecl fn_541430(void* obj_a, uint32_t idx_a, int obj_b, int idx_b, int out,
                      int scale_out);                                                        // nachgebaut weiter unten
int __cdecl fn_5457f0(const char* name, int a2, void* out, uint32_t scale_bits, int share);  // nachgebaut weiter unten
int __cdecl fn_549ee0(void* node, void* rect);                                               // nachgebaut weiter unten

// Schreibt die Fehlermeldung zu err nach 0x5c7ddc (0x1000 Byte) und gibt den Puffer zurück.
// FUNCTION: STTA 0x54ce20
const char* __cdecl dierr_string(int err) {
    dx_error_string_55a9e0(err, 0x1000, g_buf_5c7ddc);
    return g_buf_5c7ddc;
}
RE_HOOK(0x54ce20, dierr_string, "8b 44 24 04 68 dc 7d 5c 00");

// POW-Datei f (+0x110 FILE, +0x124 aktueller Block, +0x12c Heap): lädt die Daten des Blocks (Länge +8, Dateiposition
// +0xc) einmal in einen Puffer (Block +0x10: Zeiger, Länge, Lesezähler) und gibt den Zeiger darauf zurück, 0 bei
// Fehler.
// FUNCTION: STTA 0x54ccd0
uint32_t __cdecl pow_chunk_load_data_54ccd0(uint8_t* f, uint8_t* chunk) {
    void* file = at<void*>(f, 0x110);
    if (!file) return 0;
    if (chunk) at<uint8_t*>(f, 0x124) = chunk;
    uint8_t* c = at<uint8_t*>(f, 0x124);
    if (!c) return 0;
    uint32_t* buf = at<uint32_t*>(c, 0x10);
    if (buf) return buf[0];
    at<void*>(c, 0x10) = heap_alloc(at<void*>(f, 0x12c), 0xc);
    buf = at<uint32_t*>(c, 0x10);
    if (!buf) return 0;
    buf[0] = reinterpret_cast<uintptr_t>(heap_alloc(at<void*>(f, 0x12c), at<int>(c, 8)));
    if (!buf[0]) return 0;
    if (crt_fseek(file, at<int>(c, 0xc), 0) != 0) return 0;
    if (crt_fread(reinterpret_cast<void*>(buf[0]), at<int>(c, 8), 1, file) != 1) return 0;
    buf[1] = at<uint32_t>(c, 8);
    buf[2] = 0;
    return buf[0];
}
RE_HOOK(0x54ccd0, pow_chunk_load_data_54ccd0, "56 8b 74 24 08 8b 86 10 01 00 00");

// FUNCTION: STTA 0x548da0
uint32_t __cdecl pow_chunk_load_data_checked_548da0(uint8_t* f, uint8_t* chunk) {
    if (!chunk) return 0;
    if (!f) return 0;
    return pow_chunk_load_data_54ccd0(f, chunk);
}
RE_HOOK(0x548da0, pow_chunk_load_data_checked_548da0, "8b 54 24 08 33 c0 85 d2");

// Springt in der Datei um die Länge des aktuellen Blocks (+8) vorwärts, gibt 1 zurück.
// FUNCTION: STTA 0x54cb20
int __cdecl pow_skip_chunk_data_54cb20(uint8_t* f) {
    crt_fseek(at<void*>(f, 0x110), at<int>(at<uint8_t*>(f, 0x124), 8), 1);
    return 1;
}
RE_HOOK(0x54cb20, pow_skip_chunk_data_54cb20, "8b 44 24 04 6a 01 8b 88 24 01 00 00");

// Schließt die Datei (+0x110) und setzt den Heap (+0x12c) zurück.
// FUNCTION: STTA 0x54cde0
int __cdecl pow_close_54cde0(uint8_t* f) {
    if (at<void*>(f, 0x110)) crt_fclose(at<void*>(f, 0x110));
    return heap_reset(at<void*>(f, 0x12c));
}
RE_HOOK(0x54cde0, pow_close_54cde0, "56 8b 74 24 08 8b 86 10 01 00 00");

// Schließt die POW-Datei f, gibt den Dateipuffer buf frei und zählt 0x5c6c04 hoch.
// FUNCTION: STTA 0x5456b0
int __cdecl pow_close_and_free_buffer_5456b0(uint8_t* f, void* buf) {
    pow_close_54cde0(f);
    int r = 0;
    if (buf) r = bt_free_531df0(buf);
    ++g_dat_5c6c04;
    return r;
}
RE_HOOK(0x5456b0, pow_close_and_free_buffer_5456b0, "8b 44 24 04 50 e8 26 77 00 00");

// Baut die Kugelhierarchie von obj (0x54a750, Heap 0x869f10) und legt die Wurzel bei obj+0xec ab.
// FUNCTION: STTA 0x54a970
int __cdecl sphere_tree_build_and_store_54a970(uint8_t* obj) {
    void* out = obj;
    int r = bounding_sphere_tree_build_54a750(obj, g_heap_869f10_w7, &out);
    if (r == 1) at<void*>(obj, 0xec) = out;
    return r;
}
RE_HOOK(0x54a970, sphere_tree_build_and_store_54a970, "8b 0d 10 9f 86 00 8d 44 24 04");

// Liest mit dem Format bei 0x56a388 einen Wert aus str nach *out, bei Misserfolg wird *out auf 0 gesetzt.
// FUNCTION: STTA 0x5452f0
int __cdecl scan_value_fmt_56a388_5452f0(const char* str, int* out) {
    if (out && str) {
        if (crt_sscanf_54d6d9(str, &g_str_56a388, out) == 1) return 1;
        *out = 0;
    }
    return 0;
}
RE_HOOK(0x5452f0, scan_value_fmt_56a388_5452f0, "56 8b 74 24 0c 85 f6 74 24");

// FUNCTION: STTA 0x545330
int __cdecl scan_value_fmt_5610d4_545330(const char* str, int* out) {
    if (out && str) {
        if (crt_sscanf_54d6d9(str, &g_str_5610d4, out) == 1) return 1;
        *out = 0;
    }
    return 0;
}
RE_HOOK(0x545330, scan_value_fmt_5610d4_545330, "56 8b 74 24 0c 85 f6 74 24");

// FUNCTION: STTA 0x545370
int __cdecl scan_value_fmt_569208_545370(const char* str, int* out) {
    if (out && str) {
        if (crt_sscanf_54d6d9(str, &g_str_569208, out) == 1) return 1;
        *out = 0;
    }
    return 0;
}
RE_HOOK(0x545370, scan_value_fmt_569208_545370, "56 8b 74 24 0c 85 f6 74 24");

// Mit sel != 0 direkt 0x5344a0, sonst wird zuerst a, bei abweichendem Namen b (ohne Gross/Klein) über 0x5457f0 geladen.
// FUNCTION: STTA 0x545ca0
int __cdecl file_load_dispatch_545ca0(const char* a, const char* b, int sel, void* out, uint32_t val) {
    if (sel) return spw_object_file_load_5344a0(a, sel, out, val);
    uint32_t tmp = val;
    if (b) {
        if (strcmpi_crt(a, b) != 0) fn_5457f0(b, 0, &tmp, val, 0);
    }
    int result = fn_5457f0(a, 0, out, val, 0);
    if (b) strcmpi_crt(a, b);
    return result;
}
RE_HOOK(0x545ca0, file_load_dispatch_545ca0, "8b 44 24 0c 85 c0 74 19");

// FUNCTION: STTA 0x545d20
int __cdecl file_load_dispatch_wrapper_545d20(const char* a, int sel, void* out, uint32_t val) {
    if (sel) return spw_object_file_load_5344a0(a, sel, out, val);
    return file_load_dispatch_545ca0(a, nullptr, 0, out, val);
}
RE_HOOK(0x545d20, file_load_dispatch_wrapper_545d20, "8b 44 24 08 8b 4c 24 10 8b 54 24 0c");

// Verkleinert das Gitter von ctx (0x543820, dann 0x543a70), bis Breite und Höhe höchstens 1 sind; gibt die letzten
// Daten zurück.
// FUNCTION: STTA 0x543bd0
void* __cdecl grid_downsample_until_1x1_543bd0(int ctx) {
    uint32_t w, h;
    void* data = fn_543820(ctx, &w, &h);
    while (w > 1 || h > 1) data = grid_downsample_543a70(ctx, &w, &h, static_cast<uint8_t*>(data));
    return data;
}
RE_HOOK(0x543bd0, grid_downsample_until_1x1_543bd0, "51 56 8b 74 24 0c 8d 44 24 0c");

// Sucht in der Knochenliste (Art-Eintrag +0x28, je 0x7c Byte, Art bei +0x28 gleich 2, Name bei +0xc) von obj und
// rekursiv in den Kindobjekten (obj+0xe4, je 0x4c Byte, Zeiger bei +0x44) nach name; Treffer: *out_obj und *out_idx
// gesetzt, Rückgabe 1.
// FUNCTION: STTA 0x541890
int __cdecl spw_find_named_child_541890(uint8_t* obj, const char* name, uint8_t** out_obj, uint32_t* out_idx) {
    int result = 0;
    uint32_t idx = 0;
    uint8_t* list = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28);
    if (at<uint32_t>(list, 0) != 0) {
        uint32_t off = 0;
        do {
            uint8_t* e = at<uint8_t*>(list, 0xc) + off;
            if (at<int>(e, 0x28) == 2) {
                if (fn_55ba20(reinterpret_cast<const char*>(e + 0xc), name, 0x14) == 0) {
                    *out_obj = obj;
                    *out_idx = idx;
                    return 1;
                }
                uint8_t* child = at<uint8_t*>(at<uint8_t*>(obj, 0xe4), at<int>(e, 4) * 0x4c + 0x44);
                if (child) {
                    result = spw_find_named_child_541890(child, name, out_obj, out_idx);
                    if (result != 0) return result;
                }
            }
            ++idx;
            off += 0x7c;
            list = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28);
        } while (idx < at<uint32_t>(list, 0));
    }
    return result;
}
RE_HOOK(0x541890, spw_find_named_child_541890, "53 55 56 8b 74 24 10");

// Wie 0x541890, ruft bei Treffer 0x541430 mit dem gefundenen Objekt und Index auf.
// FUNCTION: STTA 0x541a60
int __cdecl spw_find_named_child_then_541430_541a60(uint8_t* obj, const char* name, int a, int b) {
    uint8_t* found = nullptr;
    uint32_t idx = 0xffffffff;
    if (spw_find_named_child_541890(obj, name, &found, &idx) == 0) return 0;
    return fn_541430(found, idx, 0, -1, a, b);
}
RE_HOOK(0x541a60, spw_find_named_child_then_541430_541a60, "83 ec 08 8b 54 24 10 8d 44 24 00");

// Wie 0x541890, ruft aber bei jedem Namenstreffer cb(obj, Index, arg) auf (0 bricht mit 0 ab) und durchsucht die Kinder
// weiter.
// FUNCTION: STTA 0x541970
int __cdecl spw_visit_named_children_541970(uint8_t* obj, const char* name, uint8_t** out_obj, uint32_t* out_idx,
                                            SpwVisitCb cb, int arg) {
    int result = 0;
    uint32_t idx = 0;
    uint8_t* list = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28);
    if (at<uint32_t>(list, 0) != 0) {
        uint32_t off = 0;
        do {
            uint8_t* e = at<uint8_t*>(list, 0xc) + off;
            if (at<int>(e, 0x28) == 2) {
                if (fn_55ba20(reinterpret_cast<const char*>(e + 0xc), name, 0x14) == 0) {
                    *out_obj = obj;
                    *out_idx = idx;
                    if (cb(obj, idx, arg) == 0) return 0;
                }
                uint8_t* child = at<uint8_t*>(at<uint8_t*>(obj, 0xe4), at<int>(e, 4) * 0x4c + 0x44);
                if (child) result = spw_find_named_child_541890(child, name, out_obj, out_idx);
            }
            ++idx;
            off += 0x7c;
            list = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28);
        } while (idx < at<uint32_t>(list, 0));
    }
    return result;
}
RE_HOOK(0x541970, spw_visit_named_children_541970, "51 53 55 56 8b 74 24 14");

// Index des ersten Art-Eintrags (0x60 Byte, Name bei +8, Flag +0x38 Bit 0) mit Namen name unter den 700, *out_idx =
// Index (700 = keiner); 1 bei Treffer.
// FUNCTION: STTA 0x5456e0
int __cdecl spw_find_type_by_name_5456e0(const char* name, int* out_idx) {
    int found = 700;
    uint32_t off = 0;
    int i = 0;
    do {
        if (at<uint8_t>(g_spw_types, off + 0x38) & 1) {
            if (fn_55ba20(name, reinterpret_cast<const char*>(g_spw_types + off + 8), 0x14) == 0) {
                found = i;
                break;
            }
        }
        off += 0x60;
        ++i;
    } while (off < 0x10680);
    if (out_idx) *out_idx = found;
    return found != 700;
}
RE_HOOK(0x5456e0, spw_find_type_by_name_5456e0, "a1 24 9d 86 00 53 55 8b 6c 24 0c");

// Strahl (Start pos, Richtung dir, Länge t) gegen die Kugelhierarchie von obj (+0xec): Eingaben in die Globals ab
// 0x5c6c20, Suche 0x5492c0; Treffer in 0x5c6d0c.
// FUNCTION: STTA 0x549420
uint32_t __cdecl ray_sphere_tree_trace_549420(uint8_t* obj, float* pos, float* dir, float t, uint32_t a, uint32_t b) {
    if (!obj) return 0;
    if (!at<int>(obj, 0xec)) return 0;
    g_dat_5c6c48 = t;
    g_dat_5c6ccc = a;
    g_dat_5c6cf8 = obj;
    g_dat_5c6c20 = pos;
    g_dat_5c6c64 = dir;
    g_dat_5c6cf4 = b;
    g_dat_5c6c4c = 0;
    g_dat_5c6d0c = 0;
    g_dat_5c6c58 = t * dir[0];
    g_dat_5c6c5c = t * dir[1];
    g_dat_5c6c60 = t * dir[2];
    g_dat_5c6c58 = g_dat_5c6c58 + pos[0];
    g_dat_5c6c5c = g_dat_5c6c5c + pos[1];
    g_dat_5c6c60 = g_dat_5c6c60 + pos[2];
    fn_5492c0(at<void*>(obj, 0xec));
    uint32_t r = g_dat_5c6d0c;
    g_dat_5c6d0c = 0;
    return r;
}
RE_HOOK(0x549420, ray_sphere_tree_trace_549420, "8b 54 24 04 33 c0 85 d2");

// Wie 0x549420 mit gesetztem Flag 0x5c6d10, kopiert bei Treffer die drei Werte 0x5c6c90 bis 0x5c6c98 nach out.
// FUNCTION: STTA 0x549500
uint32_t __cdecl ray_sphere_tree_trace_out_549500(uint8_t* obj, float* pos, float* dir, float t, uint32_t a, uint32_t b,
                                                  uint32_t* out) {
    g_dat_5c6d10 = 1;
    uint32_t r = ray_sphere_tree_trace_549420(obj, pos, dir, t, a, b);
    if (r != 0) {
        out[0] = g_dat_5c6c90;
        out[1] = g_dat_5c6c94;
        out[2] = g_dat_5c6c98;
    }
    g_dat_5c6d10 = 0;
    return r;
}
RE_HOOK(0x549500, ray_sphere_tree_trace_out_549500, "8b 44 24 18 8b 4c 24 14 8b 54 24 10");

// Index des Eintrags in der Liste obj-Art +0x2c (je 0x24 Byte) mit Namen name (0x14 Byte), 0 wenn keiner.
// FUNCTION: STTA 0x5401a0
uint32_t __cdecl spw_find_trace_by_name_5401a0(uint8_t* obj, const char* name) {
    uint32_t i = 0;
    uint8_t* type = g_spw_types + at<int>(obj, 0x14) * 0x60;
    if (at<uint32_t>(type, 0x1c) != 0) {
        uint32_t off = 0;
        do {
            if (fn_55ba20(reinterpret_cast<const char*>(at<uint8_t*>(type, 0x2c) + off), name, 0x14) == 0) return i;
            ++i;
            off += 0x24;
            type = g_spw_types + at<int>(obj, 0x14) * 0x60;
        } while (i < at<uint32_t>(type, 0x1c));
    }
    return 0;
}
RE_HOOK(0x5401a0, spw_find_trace_by_name_5401a0, "53 8b 5c 24 08 8b 0d 24 9d 86 00");

// Wie 0x5401a0, liefert aber -1 statt 0, wenn keiner gefunden wird.
// FUNCTION: STTA 0x540210
uint32_t __cdecl spw_find_trace_by_name_or_minus1_540210(uint8_t* obj, const char* name) {
    uint32_t i = 0;
    uint8_t* type = g_spw_types + at<int>(obj, 0x14) * 0x60;
    if (at<uint32_t>(type, 0x1c) != 0) {
        uint32_t off = 0;
        do {
            if (fn_55ba20(reinterpret_cast<const char*>(at<uint8_t*>(type, 0x2c) + off), name, 0x14) == 0) return i;
            ++i;
            off += 0x24;
            type = g_spw_types + at<int>(obj, 0x14) * 0x60;
        } while (i < at<uint32_t>(type, 0x1c));
    }
    return 0xffffffff;
}
RE_HOOK(0x540210, spw_find_trace_by_name_or_minus1_540210, "53 8b 5c 24 08 8b 0d 24 9d 86 00");

// Legt ein dynamisches Objekt (0x16c Byte, Heap 0x869d48) an und initialisiert es mit 0x53faa0; Fehler: bt_fatal.
// FUNCTION: STTA 0x5400b0
void* __cdecl dynamic_object_create_5400b0(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f) {
    void* obj = heap_alloc_zero(g_dat_869d48, 0x16c);
    if (!obj) return obj;
    if (spw_create_dynamic_object_data_53faa0(a, obj, b, c, d, e, f) != 0) {
        spw_entries_set_fields_540510(static_cast<uint8_t*>(obj), 0, 0xffffffff, 0x53f5d0, 0);
        return obj;
    }
    bt_fatal(&g_str_5ad18c);
    return obj;
}
RE_HOOK(0x5400b0, dynamic_object_create_5400b0, "a1 48 9d 86 00 56 68 6c 01 00 00");

// Wie 0x5400b0 mit zusätzlichem Argument g (zweites Feld für 0x540510), Fehler nur bt_log.
// FUNCTION: STTA 0x540120
void* __cdecl dynamic_object_create_arg7_540120(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f,
                                                uint32_t g) {
    void* obj = heap_alloc_zero(g_dat_869d48, 0x16c);
    if (!obj) return obj;
    if (spw_create_dynamic_object_data_53faa0(a, obj, b, c, d, e, f) != 0) {
        spw_entries_set_fields_540510(static_cast<uint8_t*>(obj), g, 0xffffffff, 0x53f5d0, 0);
        return obj;
    }
    bt_log(&g_str_5ad18c);
    return obj;
}
RE_HOOK(0x540120, dynamic_object_create_arg7_540120, "a1 48 9d 86 00 56 68 6c 01 00 00");

// Liest den 0x130 Byte langen Kopf der POW-Datei und setzt die Felder +0x100 bis +0x128 von f; 1 bei Erfolg.
// FUNCTION: STTA 0x54c8b0
int __cdecl pow_read_header_54c8b0(uint8_t* f) {
    uint8_t buf[0x130];
    void* file = at<void*>(f, 0x110);
    if (!file) return 0;
    if (crt_fread(buf, 0x130, 1, file) != 1) return 0;
    uint32_t v100 = at<uint32_t>(buf, 0x100);
    uint32_t v104 = at<uint32_t>(buf, 0x104);
    uint32_t v108 = at<uint32_t>(buf, 0x108);
    uint32_t v128 = at<uint32_t>(buf, 0x128);
    at<uint32_t>(f, 0x100) = v100;
    at<uint32_t>(f, 0x114) = 0;
    at<uint32_t>(f, 0x118) = 0;
    at<uint32_t>(f, 0x11c) = 0;
    at<uint32_t>(f, 0x120) = 0;
    at<uint32_t>(f, 0x124) = 0;
    at<uint32_t>(f, 0x104) = v104;
    at<uint32_t>(f, 0x108) = v108;
    at<uint32_t>(f, 0x128) = v128;
    return 1;
}
RE_HOOK(0x54c8b0, pow_read_header_54c8b0, "81 ec 30 01 00 00 56");

// Liest einen 0x20 Byte langen Blockkopf und hängt einen Knoten (0x20 Byte aus dem Heap f+0x12c) an die Kette f+0x114;
// +0x1c des letzten Knotens mit gleichem Namen (4 Byte bei +8) zeigt auf den neuen. Setzt f+0x11c.
// FUNCTION: STTA 0x54c960
uint32_t* __cdecl pow_read_chunk_header_54c960(uint8_t* f) {
    uint32_t hdr[8];
    uint32_t* last_same = nullptr;
    if (crt_fread(hdr, 0x20, 1, at<void*>(f, 0x110)) != 1) return nullptr;
    uint32_t* n = static_cast<uint32_t*>(heap_alloc(at<void*>(f, 0x12c), 0x20));
    if (!n) return nullptr;
    n[0] = 0;
    n[1] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(f));
    strncpy_nullsafe_545400(reinterpret_cast<char*>(n + 2), reinterpret_cast<const char*>(hdr + 2), 4);
    n[3] = hdr[3];
    n[4] = hdr[4];
    n[5] = hdr[5];
    n[6] = 0;
    n[7] = 0;
    uint32_t* cur = at<uint32_t*>(f, 0x114);
    if (!cur) {
        at<uint32_t*>(f, 0x114) = n;
        at<uint32_t*>(f, 0x11c) = n;
        return n;
    }
    if (cur[0] != 0) {
        do {
            if (strncmp_545470(reinterpret_cast<const char*>(cur + 2), reinterpret_cast<const char*>(n + 2), 4) == 0)
                last_same = cur;
            cur = reinterpret_cast<uint32_t*>(cur[0]);
        } while (cur[0] != 0);
    }
    uint32_t* prev = last_same;
    if (strncmp_545470(reinterpret_cast<const char*>(cur + 2), reinterpret_cast<const char*>(n + 2), 4) == 0)
        prev = cur;
    cur[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(n));
    at<uint32_t*>(f, 0x11c) = n;
    if (prev) prev[7] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(n));
    return n;
}
RE_HOOK(0x54c960, pow_read_chunk_header_54c960, "83 ec 24 53 8b 5c 24 2c 56 57");

// Liest einen 0x18 Byte langen Eintragskopf und hängt einen Knoten (0x18 Byte) ans Ende der Kette bei (Block
// f+0x11c)+0x18; setzt f+0x124.
// FUNCTION: STTA 0x54ca60
uint32_t* __cdecl pow_read_sub_entry_54ca60(uint8_t* f) {
    uint32_t hdr[6];
    if (crt_fread(hdr, 0x18, 1, at<void*>(f, 0x110)) != 1) return nullptr;
    uint32_t* n = static_cast<uint32_t*>(heap_alloc(at<void*>(f, 0x12c), 0x18));
    if (!n) return nullptr;
    strncpy_nullsafe_545400(reinterpret_cast<char*>(n + 1), reinterpret_cast<const char*>(hdr + 1), 4);
    n[0] = 0;
    n[2] = hdr[2];
    n[3] = hdr[3];
    n[4] = 0;
    n[5] = 0;
    uint8_t* block = at<uint8_t*>(f, 0x11c);
    uint32_t* head = at<uint32_t*>(block, 0x18);
    if (!head) {
        at<uint32_t*>(block, 0x18) = n;
        at<uint32_t*>(f, 0x124) = n;
        return n;
    }
    while (head[0] != 0) head = reinterpret_cast<uint32_t*>(head[0]);
    head[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(n));
    at<uint32_t*>(f, 0x124) = n;
    return n;
}
RE_HOOK(0x54ca60, pow_read_sub_entry_54ca60, "83 ec 18 8d 4c 24 00 56 57");

// Öffnet die POW-Datei zum Datensatz (0x54c820), liest Kopf, alle Blockköpfe und je Block die Eintragsköpfe samt
// Überspringen der Daten; 0 bei Fehler.
// FUNCTION: STTA 0x54cb50
void* __cdecl pow_open_record_54cb50(const char* path, void* heap) {
    uint8_t* rec = static_cast<uint8_t*>(alloc_named_record_54c820(path, heap));
    if (!rec) return nullptr;
    void* file = crt_fopen(reinterpret_cast<const char*>(rec), &g_str_560a74);
    at<void*>(rec, 0x110) = file;
    if (!file) return nullptr;
    if (pow_read_header_54c8b0(rec) == 0) return nullptr;
    for (uint32_t i = 0; i < at<uint32_t>(rec, 0x104); ++i) {
        pow_read_chunk_header_54c960(rec);
        for (uint32_t j = 0; j < at<uint32_t>(at<uint8_t*>(rec, 0x11c), 0x10); ++j) {
            if (!pow_read_sub_entry_54ca60(rec)) return nullptr;
            pow_skip_chunk_data_54cb20(rec);
        }
    }
    return rec;
}
RE_HOOK(0x54cb50, pow_open_record_54cb50, "8b 44 24 08 8b 4c 24 04 53 56 57");

// Lädt die Datei path in einen Puffer (size Byte, *out_buf) und öffnet sie als POW-Datei; Fehler werden geloggt. Zählt
// 0x5c6c00 hoch.
// FUNCTION: STTA 0x545630
void* __cdecl pow_open_file_545630(const char* path, void** out_buf, int size) {
    void* buf = bt_malloc(size);
    *out_buf = buf;
    if (!buf) bt_log(&g_str_5ad300);
    void* heap = heap_init(*out_buf, size, &g_str_5ad2f0);
    if (!heap) bt_log(&g_str_5ad2a4);
    void* rec = pow_open_record_54cb50(path, heap);
    if (!rec) bt_log(&g_str_5ad270, path);
    ++g_dat_5c6c00;
    return rec;
}
RE_HOOK(0x545630, pow_open_file_545630, "56 8b 74 24 10 57 56");

// Öffnet die POW-Datei path und prüft, ob die Kette ab Schlüssel 0x5ad37c einen Knoten mit Schlüssel 0x5ad374 enthält
// (1) oder nicht (0).
// FUNCTION: STTA 0x545740
int __cdecl pow_file_has_chunk_545740(const char* path) {
    void* buf = nullptr;
    uint8_t* rec = static_cast<uint8_t*>(pow_open_file_545630(path, &buf, 1000000));
    if (!rec) {
        bt_fatal(&g_str_5ad33c, path);
    } else {
        uint8_t* node = reinterpret_cast<uint8_t*>(chain_114_find_by_key_54cc00(rec, &g_str_5ad37c));
        while (node) {
            if (chain_find_by_key_54cc50(static_cast<int>(reinterpret_cast<intptr_t>(rec)), node, &g_str_5ad374)) {
                pow_close_and_free_buffer_5456b0(rec, buf);
                return 1;
            }
            node = reinterpret_cast<uint8_t*>(field1c_or_zero_54cc40(rec, node));
        }
    }
    pow_close_and_free_buffer_5456b0(rec, buf);
    return 0;
}
RE_HOOK(0x545740, pow_file_has_chunk_545740, "51 56 8b 74 24 0c 57 8d 44 24 08");

// Index des ersten Knochens (Art-Eintrag +0x28, je 0x7c Byte, Name bei +0xc) von obj, dessen Name mit den ersten
// min(Länge, 0x14) Zeichen von name beginnt; -1 wenn keiner.
// FUNCTION: STTA 0x542690
uint32_t __cdecl spw_find_bone_by_name_542690(uint8_t* obj, const char* name) {
    if (obj && name) {
        uint32_t len = strlen_or_0(name);
        if (len > 0x14) len = 0x14;
        uint32_t idx = 0;
        uint8_t* list = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28);
        if (at<uint32_t>(list, 0) != 0) {
            uint32_t off = 0;
            do {
                if (fn_55ba20(reinterpret_cast<const char*>(at<uint8_t*>(list, 0xc) + off + 0xc), name, len) == 0)
                    return idx;
                ++idx;
                off += 0x7c;
                list = at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28);
            } while (idx < at<uint32_t>(list, 0));
        }
    }
    return 0xffffffff;
}
RE_HOOK(0x542690, spw_find_bone_by_name_542690, "53 8b 5c 24 08 55 56 85 db 57");

// Sammelt je Knochenliste (Eintrag k, 0x10 Byte) des Art-Eintrags type_idx die Werte (erstes Dword je 0x24 Byte) aller
// Unterlisten sortiert über 0x545be0 und legt die Anzahl in den Eintrag (+4). Arbeitspuffer 0x40000 Byte auf dem Stapel
// wie im Original.
// FUNCTION: STTA 0x545b00
void __cdecl spw_collect_sorted_values_545b00(uint32_t type_idx) {
    uint32_t sorted[0x10000];
    const int toff = static_cast<int>(type_idx) * 0x60;
    if (at<uint32_t>(g_spw_types, toff + 0x20) == 0) return;
    uint32_t k = 0;
    do {
        const int koff = static_cast<int>(k) * 0x10;
        uint32_t count = 0;
        uint8_t* list = at<uint8_t*>(g_spw_types, toff + 0x28);
        if (at<uint32_t>(list, koff) != 0) {
            uint32_t j = 0;
            uint32_t eoff = 0;
            do {
                uint8_t* e = at<uint8_t*>(list, koff + 0xc) + eoff;
                if (at<uint32_t>(e, 0x38) != 0) {
                    uint32_t i = 0;
                    uint32_t soff = 0;
                    do {
                        count = sorted_insert_uint_545be0(sorted, count, at<uint32_t>(at<uint8_t*>(e, 0x68), soff));
                        ++i;
                        soff += 0x24;
                        list = at<uint8_t*>(g_spw_types, toff + 0x28);
                        e = at<uint8_t*>(list, koff + 0xc) + eoff;
                    } while (i < at<uint32_t>(e, 0x38));
                }
                ++j;
                eoff += 0x7c;
                list = at<uint8_t*>(g_spw_types, toff + 0x28);
            } while (j < at<uint32_t>(list, koff));
        }
        list = at<uint8_t*>(g_spw_types, toff + 0x28);
        at<uint32_t>(list, koff + 4) = count;
        ++k;
    } while (k < at<uint32_t>(g_spw_types, toff + 0x20));
}
RE_HOOK(0x545b00, spw_collect_sorted_values_545b00, "b8 0c 00 04 00 e8 06 8c 00 00");

// Farbe (0xffRRGGBB) am Gitterpunkt (x, y) von obj: im Bereich [min, 2*Breite) mal [min, 2*Höhe) des Kontexts obj+0xe0
// per 0x544c60 (Gitter +0x1dcc, Breite +0x1d9c, Skalierung +0x1dac), sonst aus den Floats obj+0x138 und +0x13c (r, g,
// r).
// FUNCTION: STTA 0x544cf0
uint32_t __cdecl grid_color_at_544cf0(uint8_t* obj, float x, float y) {
    uint8_t* ctx = at<uint8_t*>(obj, 0xe0);
    if (ctx && x >= g_volume_min && x < at<float>(ctx, 0x1d8c) + at<float>(ctx, 0x1d8c) && y >= g_volume_min &&
        y < at<float>(ctx, 0x1d90) + at<float>(ctx, 0x1d90)) {
        const float s = at<float>(ctx, 0x1dac);
        const float fx = x * s;
        const float fy = y * s;
        uint32_t c = grid_color_bilerp_544c60(at<uint8_t*>(ctx, 0x1dcc), at<int>(ctx, 0x1d9c), fx, fy);
        return c | 0xff000000u;
    }
    const uint32_t r = static_cast<uint32_t>(static_cast<int>(at<float>(obj, 0x138))) & 0xff;
    const uint32_t g = static_cast<uint32_t>(static_cast<int>(at<float>(obj, 0x13c))) & 0xff;
    return 0xff000000u | (r << 16) | (g << 8) | r;
}
RE_HOOK(0x544cf0, grid_color_at_544cf0, "57 8b 7c 24 08 8b 8f e0 00 00 00");

// Klappt node (Ebenenmaske mask) durch den Baum: Bit k der Maske wählt Ebene k (0x5d28a8, 0xc Byte je Ebene), Ergebnis
// von 0x54ad60 0 bricht ab, 1 löscht das Bit. Dann 0x54b8d0; bei Blatt (+8) ohne Flag 0xc: 0x54bc90 und Zähler
// 0x5d28ac, sonst Abstieg in +0x20 und +0x24.
// FUNCTION: STTA 0x54adc0
void __cdecl bsp_node_walk_54adc0(uint8_t* node, uint32_t mask, uint32_t arg) {
    uint32_t bits = mask;
    uint32_t bit = 1;
    for (uint32_t i = 0; i < g_dat_5d2234; ++i) {
        if (bits & 1) {
            int side = plane_side_54ad60(reinterpret_cast<const float*>(node + 0xc), at<float>(node, 0x18),
                                         reinterpret_cast<const float*>(g_dat_5d28a8 + i * 0xc), static_cast<int>(i));
            if (side == 0) return;
            if (side == 1) mask ^= bit;
        }
        bits >>= 1;
        bit <<= 1;
    }
    uint32_t r = prune_nodes_outside_sphere_54b8d0(node, arg);
    uint8_t* leaf = at<uint8_t*>(node, 8);
    if (!leaf) {
        if (at<uint8_t*>(node, 0x20)) bsp_node_walk_54adc0(at<uint8_t*>(node, 0x20), mask, r);
        if (at<uint8_t*>(node, 0x24)) bsp_node_walk_54adc0(at<uint8_t*>(node, 0x24), mask, r);
    } else if ((at<uint8_t>(leaf, 0x20) & 0xc) == 0) {
        bsp_leaf_process_54bc90(leaf, mask);
        ++g_dat_5d28ac;
        global_5c7dd0_dec();
        return;
    }
    global_5c7dd0_dec();
}
RE_HOOK(0x54adc0, bsp_node_walk_54adc0, "51 8b 44 24 0c 53 55 89 44 24 08");

// Strahl (pos, dir) gegen die Kugel obj+0xc0..+0xcc; liegt der Abstand der Geraden unter dem Radius, werden die
// Eingaben in die Globals ab 0x862804 gelegt, die Matrixstapel 0x5c34b0 und 0x5c4db4 zurückgesetzt und 0x540810
// aufgerufen. Ergebnis 0x862880.
// FUNCTION: STTA 0x540a30
uint32_t __cdecl ray_sphere_cull_then_trace_540a30(uint8_t* obj, float* pos, float* dir, int /*unused*/, uint32_t* p5) {
    float a = at<float>(obj, 0x18) - pos[0];
    float b = at<float>(obj, 0x1c) - pos[1];
    float c = at<float>(obj, 0x20) - pos[2];
    a = a + at<float>(obj, 0xc0);
    b = b + at<float>(obj, 0xc4);
    c = c + at<float>(obj, 0xc8);
    g_dat_862880 = 0;
    const float t = (c * dir[2] + b * dir[1]) + a * dir[0];
    const float r = at<float>(obj, 0xcc);
    const float d = ((c * c + b * b) + a * a) - t * t;
    if (!(d < r * r)) return 0;
    matrix_stack_reset_53c850(&g_dat_5c34b0);
    field190_reset_53c940(&g_dat_5c4db4);
    g_dat_862808 = 0;
    g_dat_862810 = pos[0];
    g_dat_862814 = pos[1];
    g_dat_862818 = pos[2];
    g_dat_8628e0 = dir[0];
    g_dat_8628e4 = dir[1];
    g_dat_8628e8 = dir[2];
    g_dat_862804 = *p5;
    fn_540810(obj, &g_dat_5c34b0);
    return g_dat_862880;
}
RE_HOOK(0x540a30, ray_sphere_cull_then_trace_540a30, "83 ec 0c 53 56 8b 74 24 18 57");

// Ruft 0x548fb0 (Flag 0x5c6d08 gesetzt); bei Treffer wird aus den drei Eckpunkten (Indizes 0x5c6cb4, 0x5c6cb8, 0x5c6cbc
// im Feld 0x5c6cc0, 0x14 Byte je Punkt) die Flächennormale gebildet, mit der Matrix (0x5c6d04 + 0x6c) transformiert und
// normalisiert nach out.
// FUNCTION: STTA 0x5491a0
int __cdecl triangle_hit_normal_5491a0(uint32_t p1, uint32_t p2, uint32_t p3, uint32_t p4, uint32_t p5, uint32_t p6,
                                       float* out, uint32_t p8) {
    g_dat_5c6d08 = 1;
    int r = fn_548fb0(p1, p2, p3, p4, p5, p6, p8);
    if (r == 0) {
        g_dat_5c6d08 = 0;
        return r;
    }
    const float* va = reinterpret_cast<const float*>(g_dat_5c6cc0 + g_dat_5c6cb4 * 0x14);
    const float* vb = reinterpret_cast<const float*>(g_dat_5c6cc0 + g_dat_5c6cb8 * 0x14);
    const float* vc = reinterpret_cast<const float*>(g_dat_5c6cc0 + g_dat_5c6cbc * 0x14);
    const float a0 = vb[0] - va[0];
    const float a1 = vb[1] - va[1];
    const float a2 = vb[2] - va[2];
    const float b0 = vc[0] - va[0];
    const float b1 = vc[1] - va[1];
    const float b2 = vc[2] - va[2];
    float n[3];
    n[0] = b1 * a2 - b2 * a1;
    n[1] = b2 * a0 - b0 * a2;
    n[2] = b0 * a1 - b1 * a0;
    matrix_transform_vec3_53c7d0(reinterpret_cast<const float*>(g_dat_5c6d04 + 0x6c), n, out);
    vec3_normalize_53ca50(out);
    g_dat_5c6d08 = 0;
    return r;
}
RE_HOOK(0x5491a0, triangle_hit_normal_5491a0, "8b 44 24 20 8b 4c 24 18 8b 54 24 14");

// Strahl (pos, dir, Länge t) gegen den Begrenzungskörper obj+0xe0: legt die Eingaben in die Globals ab 0x5c6d18, prüft
// Kasten und Kugel (0x549de0) und ruft dann 0x549ee0. Ergebnis 0x5c6d9c.
// FUNCTION: STTA 0x54a280
uint32_t __cdecl ray_vs_bounds_54a280(uint8_t* obj, float* pos, float* dir, float t, uint32_t a, uint32_t b) {
    uint8_t* ctx = at<uint8_t*>(obj, 0xe0);
    if (!ctx) return 0;
    uint32_t loc[6];
    uint8_t* sub = at<uint8_t*>(ctx, 0x18);
    loc[0] = at<uint32_t>(ctx, 0x1dbc);
    loc[1] = at<uint32_t>(ctx, 0x1dc0);
    loc[2] = at<uint32_t>(sub, 0);
    at<float>(loc, 0xc) = at<float>(sub, 8) + at<float>(ctx, 0x1dbc);     // x-Maximum
    at<float>(loc, 0x10) = at<float>(sub, 0xc) + at<float>(ctx, 0x1dc0);  // y-Maximum
    loc[5] = at<uint32_t>(sub, 4);
    g_dat_5c6d78 = t;
    g_dat_5c6d4c = obj;
    g_dat_5c6d98 = a;
    g_vec_5c6d18 = pos;
    g_vec_5c6d90 = dir;
    g_dat_5c6d68 = b;
    g_dat_5c6d74 = ctx;
    g_dat_5c6d9c = 0;
    g_dat_5c6d30 = t * dir[0];
    g_dat_5c6d34 = t * dir[1];
    g_dat_5c6d38 = t * dir[2];
    g_dat_5c6d30 = g_dat_5c6d30 + pos[0];
    g_dat_5c6d34 = g_dat_5c6d34 + pos[1];
    g_dat_5c6d38 = g_dat_5c6d38 + pos[2];
    if (box_sphere_test_549de0(reinterpret_cast<const float*>(loc)) != 0) fn_549ee0(at<uint8_t*>(ctx, 0x18), loc);
    return g_dat_5c6d9c;
}
RE_HOOK(0x54a280, ray_vs_bounds_54a280, "8b 4c 24 04 83 ec 18 33 c0 56");

// ---- Welle 15, Paket 9
namespace {
auto* const heap_realloc_zero_532600 = re::orig<void* __cdecl(void*, int)>(0x532600);
auto* const pos_quat_to_matrix4_53f580 = re::orig<int __cdecl(const void*, float*)>(0x53f580);
auto* const matrix4_multiply_53c6c0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c6c0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const working_dir_copy_533c60 = re::orig<char* __cdecl(char*, const char*, const char*)>(0x533c60);
auto* const field14_or_zero_54ccc0 = re::orig<int __cdecl(void*, void*)>(0x54ccc0);
auto* const list_count = re::orig<int __cdecl(void*)>(0x53c180);
const float& const_55c55c = re::global<const float>(0x55c55c);
void*& g_main_heap = re::global<void*>(0x869d3c);
uint32_t& g_dat_869d80 = re::global<uint32_t>(0x869d80);      // Feld: Typindex je Kennung (Typ +0)
const char& g_str_5ad254 = re::global<const char>(0x5ad254);  // "tsource/mar%02d%02d128.ppm"
const char& g_str_5ad648 = re::global<const char>(0x5ad648);
const char& g_str_5ad650 = re::global<const char>(0x5ad650);  // "SPW_LoadDynamicObjectType method"
const char& g_str_5ad700 = re::global<const char>(0x5ad700);
const char& g_str_5ad708 = re::global<const char>(0x5ad708);
const char& g_str_5ad710 = re::global<const char>(0x5ad710);
// Knochenmatrizen (64 Byte je Knochen) und bester Treffer von 0x540810.
float& g_bone_matrices_5c1bb0 = re::global<float>(0x5c1bb0);
uint32_t (&g_dat_862860)[3] = re::global<uint32_t[3]>(0x862860);
uint32_t (&g_dat_862870)[3] = re::global<uint32_t[3]>(0x862870);
uint8_t*& g_dat_86287c = re::global<uint8_t*>(0x86287c);
float& g_dat_862884 = re::global<float>(0x862884);
// Objektmittelpunkt für 0x540ce0.
float& g_dat_5c6b80 = re::global<float>(0x5c6b80);
float& g_dat_5c6b84 = re::global<float>(0x5c6b84);
float& g_dat_5c6b88 = re::global<float>(0x5c6b88);
// Kugelsuche von 0x545150 (Callback 0x545110 summiert Farben).
uint32_t& g_dat_5c6ba0 = re::global<uint32_t>(0x5c6ba0);
uint32_t& g_dat_5c6ba4 = re::global<uint32_t>(0x5c6ba4);
uint32_t& g_dat_5c6ba8 = re::global<uint32_t>(0x5c6ba8);
uint32_t& g_dat_5c6bac = re::global<uint32_t>(0x5c6bac);
uint32_t& g_dat_5c6bcc = re::global<uint32_t>(0x5c6bcc);
uint32_t& g_dat_5c6bd0 = re::global<uint32_t>(0x5c6bd0);
uint32_t& g_dat_5c6bd4 = re::global<uint32_t>(0x5c6bd4);
uint32_t& g_dat_5c6bf4 = re::global<uint32_t>(0x5c6bf4);
// Strahltest gegen Modelle (0x548fb0, 0x548dc0).
uint8_t*& g_dat_5c6ca8 = re::global<uint8_t*>(0x5c6ca8);  // Knoten (0x24 Byte)
float (&g_ray_origin_5c6c30)[3] = re::global<float[3]>(0x5c6c30);
float (&g_ray_dir_5c6c78)[3] = re::global<float[3]>(0x5c6c78);
uint8_t*& g_dat_5c6cc8 = re::global<uint8_t*>(0x5c6cc8);
uint32_t& g_dat_5c6c44 = re::global<uint32_t>(0x5c6c44);
uint32_t*& g_dat_5c6c3c = re::global<uint32_t*>(0x5c6c3c);
float& g_dat_5c6cd4 = re::global<float>(0x5c6cd4);
float*& g_dat_5c6cac = re::global<float*>(0x5c6cac);
int& g_dat_5c6d00 = re::global<int>(0x5c6d00);
float*& g_dat_5c6ce0 = re::global<float*>(0x5c6ce0);
uint32_t& g_dat_5c6cd0 = re::global<uint32_t>(0x5c6cd0);
uint32_t& g_dat_5c6c1c = re::global<uint32_t>(0x5c6c1c);
uint32_t& g_dat_5c6cc4 = re::global<uint32_t>(0x5c6cc4);
float& g_dat_5c6c68 = re::global<float>(0x5c6c68);
// Sicht für 0x54aeb0.
float& g_dat_5ad718 = re::global<float>(0x5ad718);
float& g_dat_5ad71c = re::global<float>(0x5ad71c);
uint8_t*& g_dat_5d28a4 = re::global<uint8_t*>(0x5d28a4);
uint8_t*& g_dat_5c6db0 = re::global<uint8_t*>(0x5c6db0);
uint8_t*& g_dat_5c6db4 = re::global<uint8_t*>(0x5c6db4);

using DevQueryFn = int(__cdecl*)(void*);
}  // namespace
int __cdecl spw_bone_set_fill_547630(void* type, uint32_t set, void* f, void* chunk, uint32_t owner,
                                     uint32_t scale_bits);                            // nachgebaut weiter unten (naked)
int __cdecl fn_540eb0(void* obj, uint32_t tqs, uint32_t mask);                        // nachgebaut weiter unten
int __cdecl fn_547d30(void* a1v, void* a2v, void* a3, uint32_t a4, uint32_t a5bits);  // nachgebaut weiter unten

// Sammelt für jeden Namen aus names (names[0] = Anzahl, dann Zeiger) die Knochen der Art von obj (Liste +0x28,
// 0x7c Byte je Knochen, Name bei +0xc, Vergleich 0x55ba20 über 0x14 Zeichen) und legt obj+0xe4 + n*0x4c in einem
// wachsenden Feld ab. Rückgabe: {Anzahl, Feld} vom Heap 0x869d48; ohne obj names selbst, 0 ohne Speicher.
// FUNCTION: STTA 0x540690
uint32_t* __cdecl fn_540690(uint8_t* obj, uint32_t* names) {
    if (!obj) return names;
    uint32_t* r = static_cast<uint32_t*>(heap_alloc_zero(g_dat_869d48, 8));
    if (!r) return nullptr;
    r[0] = 0;
    r[1] = 0;
    if (names[0] == 0) return r;
    const char* const* cursor = reinterpret_cast<const char* const*>(names + 1);
    for (uint32_t i = 0; i < names[0]; ++i, ++cursor) {
        uint8_t* type = g_spw_types + at<int>(obj, 0x14) * 0x60;
        if (at<uint32_t>(type, 0x24) == 0) continue;
        int off = 0;
        int part = 0;
        uint32_t j = 0;
        do {
            const char* bone = reinterpret_cast<const char*>(at<uint8_t*>(at<uint8_t*>(type, 0x28), 0xc) + off + 0xc);
            if (fn_55ba20(*cursor, bone, 0x14) == 0) {
                const uint32_t cnt = ++r[0];
                if (r[1] == 0) {
                    int* a = static_cast<int*>(heap_alloc_zero(g_dat_869d48, 4));
                    r[1] = reinterpret_cast<uint32_t>(a);
                    if (a) *a = at<int>(obj, 0xe4) + part;
                } else {
                    int* a = static_cast<int*>(heap_realloc_zero_532600(reinterpret_cast<void*>(r[1]), cnt * 4));
                    r[1] = reinterpret_cast<uint32_t>(a);
                    if (a) a[r[0] - 1] = at<int>(obj, 0xe4) + part;
                }
            }
            off += 0x7c;
            ++j;
            part += 0x4c;
            type = g_spw_types + at<int>(obj, 0x14) * 0x60;
        } while (j < at<uint32_t>(type, 0x24));
    }
    return r;
}
RE_HOOK(0x540690, fn_540690, "83 ec 08 55 8b 6c 24 10 56");

namespace {
// Strahl (0x862810, Richtung 0x8628e0) gegen die Dreiecke aller Knochen von obj: Knochenmatrizen ab 0x5c1bb0 aus
// obj+0x18 und den Teilen obj+0xe4 (0x4c Byte je Teil, Elternindex über +0x3c), Eckpunkte über die Indizes des Knochens
// (+0x68) aus +0x64 transformiert, Test 0x549880. Der nächste Treffer (Abstand 0x862884 unter 0x862804) landet in
// 0x862860, 0x862804, 0x862880 (obj) und 0x86287c (Knochen). Das zweite Argument bleibt ungenutzt.
// FUNCTION: STTA 0x540810
int __cdecl fn_540810(void* obj_, void*) {
    uint8_t* obj = static_cast<uint8_t*>(obj_);
    float* mats = &g_bone_matrices_5c1bb0;
    g_dat_862808 = 0;
    pos_quat_to_matrix4_53f580(obj + 0x18, mats);
    uint32_t* bones = at<uint32_t*>(g_spw_types + at<int>(obj, 0x14) * 0x60, 0x28);
    if (bones[0] <= 1) return reinterpret_cast<int>(bones);
    struct Vert {
        uint32_t zero;
        uint32_t w;
        float v[3];
        uint32_t pad[2];
    } verts[3];
    float m[16];
    uint32_t i = 1;
    int part = 0x4c;
    int boneoff = 0x7c;
    float* out = mats + 16;
    do {
        pos_quat_to_matrix4_53f580(at<uint8_t*>(obj, 0xe4) + part + 0x1c, m);
        const int parent = *at<int*>(at<uint8_t*>(obj, 0xe4) + part, 0x3c);
        matrix4_multiply_53c6c0(mats + parent * 16, m, out);
        memcpy(m, out, sizeof m);
        uint8_t* b = reinterpret_cast<uint8_t*>(bones[3]) + boneoff;
        for (uint32_t k = 0; k < at<uint32_t>(b, 0x38); ++k) {
            for (uint32_t v = 0; v < at<uint32_t>(b, 0x3c); ++v) {
                verts[v].zero = 0;
                const int vi = at<int>(at<uint8_t*>(b, 0x68), 0x14 + k * 0x24 + v * 4);
                uint8_t* vp = at<uint8_t*>(b, 0x64) + vi * 0x24;
                verts[v].w = at<uint32_t>(vp, 0x18);
                vec3_transform(m, reinterpret_cast<float*>(vp), verts[v].v);
            }
            if (ray_triangle_hit_549880(&g_dat_862810, &g_dat_8628e0, verts[0].v, verts[2].v, verts[1].v,
                                        reinterpret_cast<float*>(g_dat_862870), &g_dat_862884) != 0 &&
                !(g_dat_862884 >= reinterpret_cast<float&>(g_dat_862804))) {
                g_dat_862860[0] = g_dat_862870[0];
                g_dat_862860[1] = g_dat_862870[1];
                g_dat_862860[2] = g_dat_862870[2];
                g_dat_862804 = reinterpret_cast<uint32_t&>(g_dat_862884);
                g_dat_862880 = reinterpret_cast<uint32_t>(obj);
                g_dat_86287c = b;
            }
        }
        ++i;
        part += 0x4c;
        out += 16;
        boneoff += 0x7c;
    } while (i < bones[0]);
    return static_cast<int>(i);
}
}  // namespace
RE_HOOK(0x540810, fn_540810, "81 ec b0 00 00 00 53");

// Sichtprüfung der Objekte in scene+0x28 gegen die Ebenen der Kamera (Gerät 0x5c69ec+0x74, +8: Abfrage +0x8c liefert
// Punkte ab +0x4ec und Normalen ab +0x6c, Abfrage +0x78 die Anzahl bei +0x2c). Objekt sichtbar (Bit 0x8000 und
// 0x540eb0 mit der Maske der geschnittenen Ebenen), wenn es vor allen Ebenen liegt (Abstand + Radius +0xcc >= 0).
// FUNCTION: STTA 0x540ce0
void __cdecl objects_frustum_cull_540ce0(uint8_t* scene, uint32_t arg) {
    uint8_t* dev = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<uint8_t*>(g_data_5c69ec), 0x74), 8);
    if (!dev) return;
    uint8_t buf[0x860];  // wie im Original: Ergebnis +0x78 (0x60 Byte) direkt unter dem Puffer von +0x8c
    uint8_t* const info = buf;
    uint8_t* const planes = buf + 0x60;
    if (at<DevQueryFn>(dev, 0x8c)(planes) != 1) return;
    if (at<DevQueryFn>(dev, 0x78)(info) != 1) return;
    uint8_t* list = scene + 0x28;
    for (uint8_t* o = static_cast<uint8_t*>(list_first(list)); o; o = static_cast<uint8_t*>(list_next(list, o))) {
        if (at<int>(o, 0xa4) != 0 || (at<uint32_t>(o, 0xc) & 0x100000)) continue;
        g_dat_5c6b80 = at<float>(o, 0xc0) + at<float>(o, 0x18);
        g_dat_5c6b84 = at<float>(o, 0xc4) + at<float>(o, 0x1c);
        g_dat_5c6b88 = at<float>(o, 0xc8) + at<float>(o, 0x20);
        const uint32_t n = at<uint32_t>(info, 0x2c);
        uint32_t mask = 0;
        uint32_t i = 0;
        for (; i < n; ++i) {
            const float* pt = reinterpret_cast<const float*>(planes + 0x4ec + i * 0xc);
            const float* nv = reinterpret_cast<const float*>(planes + 0x6c + i * 0xc);
            const float dx = g_dat_5c6b80 - pt[0];
            const float dy = g_dat_5c6b84 - pt[1];
            const float dz = g_dat_5c6b88 - pt[2];
            const float d = ((dz + at<float>(o, 0xbc)) * nv[2] + (dy + at<float>(o, 0xb8)) * nv[1]) +
                            (dx + at<float>(o, 0xb4)) * nv[0];
            if (!(d + at<float>(o, 0xcc) >= g_volume_min)) break;
            if (!(d - at<float>(o, 0xcc) > g_volume_min)) mask |= 1u << (i & 31);
        }
        if (i == n) {
            at<uint32_t>(o, 0xc) |= 0x8000;
            fn_540eb0(o, arg, mask);
        } else {
            at<uint32_t>(o, 0xc) &= ~0x8000u;
        }
    }
}
RE_HOOK(0x540ce0, objects_frustum_cull_540ce0, "a1 ec 69 5c 00 81 ec 6c 08 00 00");

namespace {
// Baut die Zellen des Höhengitters ctx (Breite +0x1d94, Höhe +0x1d98): je Punkt eine Zelle über 0x5434c0 mit Lage
// (Index * +0x1db0 + +0x1db8), Wert aus +0x1dc8, Textur "tsource/mar%02d%02d128.ppm" (Index / 8) über das Gerät
// (+0x1d88 +0x74 +8, Eintrag +0x7c) und Texturkoordinaten (Index & 7) * 0x55c55c. Je 2x2 Zellen ein Viererblock (0x20
// Byte, Plätze laut Sprungtabelle 0x543a60: +0x14, +0x10, +0x18, +0x1c). Rückgabe: Blöcke, Größe nach out_w/out_h.
// FUNCTION: STTA 0x543820
void* __cdecl fn_543820(int ctx_, uint32_t* out_w, uint32_t* out_h) {
    using LoadFn = int(__cdecl*)(void*, const char*, void*, int);
    uint8_t* ctx = reinterpret_cast<uint8_t*>(ctx_);
    const uint32_t hw = (at<uint32_t>(ctx, 0x1d94) + 1) >> 1;
    const uint32_t hh = (at<uint32_t>(ctx, 0x1d98) + 1) >> 1;
    uint8_t* cells = static_cast<uint8_t*>(pool_alloc_zeroed_543460(hh * hw));
    uint8_t* dev = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(ctx, 0x1d88), 0x74), 8);
    char name[0x100];
    for (uint32_t y = 0; y < at<uint32_t>(ctx, 0x1d98); ++y) {
        if (at<uint32_t>(ctx, 0x1d94) == 0) continue;
        const float fy = static_cast<float>(y);
        const float fy7 = static_cast<float>(y & 7) * const_55c55c;
        for (uint32_t x = 0; x < at<uint32_t>(ctx, 0x1d94); ++x) {
            uint8_t* quad = cells + ((y >> 1) * hw + (x >> 1)) * 0x20;
            uint8_t* cell = grid_cell_init_5434c0(ctx, x, y, at<int>(ctx, 0x1d94), at<int>(ctx, 0x1d98));
            at<float>(cell, 0x14) = static_cast<float>(x) * at<float>(ctx, 0x1db0) + at<float>(ctx, 0x1db8);
            at<float>(cell, 0x18) = fy * at<float>(ctx, 0x1db0) + at<float>(ctx, 0x1db8);
            at<uint32_t>(cell, 0x24) = 0;
            at<uint32_t>(cell, 0x1c) = at<uint32_t*>(ctx, 0x1dc8)[y * at<uint32_t>(ctx, 0x1d94) + x];
            crt_sprintf(name, &g_str_5ad254, x >> 3, y >> 3);
            at<LoadFn>(dev, 0x7c)(at<void*>(ctx, 0x1d88), working_dir_copy_533c60(nullptr, nullptr, name), cell + 0x20,
                                  1);
            at<float>(cell, 0x2c) = fy7;
            at<float>(cell, 0x28) = static_cast<float>(x & 7) * const_55c55c;
            grid5x5_max_min_543570(ctx, cell);
            switch ((y & 1) * 2 + (x & 1)) {
                case 0:
                    at<uint8_t*>(quad, 0x14) = cell;
                    break;
                case 1:
                    at<uint8_t*>(quad, 0x10) = cell;
                    break;
                case 2:
                    at<uint8_t*>(quad, 0x18) = cell;
                    break;
                default:
                    at<uint8_t*>(quad, 0x1c) = cell;
                    break;
            }
            range_narrow_field_5437b0(reinterpret_cast<float*>(quad), cell);
            flags_to_offsets_543600(ctx, quad);
        }
    }
    *out_w = hw;
    *out_h = hh;
    return cells;
}
}  // namespace
RE_HOOK(0x543820, fn_543820, "81 ec 4c 01 00 00 55 56");

// Bodenfarbe an pos: liegt pos über dem Gitterdreieck (0x544540, Höhe + radius > pos.z), bilinear aus dem Farbgitter
// (0x544c60). Sonst Mittel der Farben aller Objekte im Radius (0x549800 mit Callback 0x545110, Summen 0x5c6bcc bis
// 0x5c6bd4, Anzahl 0x5c6bac) oder ohne Treffer die Farbe obj+0x138 und *flag = 0. Rückgabe: gepackte Farbe (0x53c640).
// FUNCTION: STTA 0x545150
uint32_t __cdecl terrain_color_at_545150(uint8_t* obj, float* pos, float radius, int* flag) {
    float p[3] = {pos[0], pos[1], pos[2]};
    if (flag) *flag = 1;
    if (grid_tri_height_544540(obj, p) != 0 && p[2] + radius > pos[2]) {
        uint8_t* g = at<uint8_t*>(obj, 0xe0);
        return grid_color_bilerp_544c60(at<uint8_t*>(g, 0x1dcc), at<int>(g, 0x1d9c), pos[0] * at<float>(g, 0x1dac),
                                        pos[1] * at<float>(g, 0x1dac));
    }
    const uint32_t* pu = reinterpret_cast<const uint32_t*>(pos);
    g_dat_5c6ba0 = pu[0];
    g_dat_5c6ba4 = pu[1];
    g_dat_5c6ba8 = pu[2];
    g_dat_5c6bf4 = reinterpret_cast<uint32_t&>(radius);
    g_dat_5c6bac = 0;
    g_dat_5c6bcc = 0;
    g_dat_5c6bd0 = 0;
    g_dat_5c6bd4 = 0;
    obj_sphere_walk_549800(obj, pos, radius, reinterpret_cast<WalkCb>(0x545110), 0);
    uint32_t packed = 0;
    if (g_dat_5c6bac != 0) {
        // FILD (exakt) und FDIVR/FMUL unter 24-Bit-FPU: in double rechnen, einmal auf float runden.
        const float inv = static_cast<float>(static_cast<double>(g_float_one) / static_cast<double>(g_dat_5c6bac));
        float c[4];
        c[0] = static_cast<float>(static_cast<double>(g_dat_5c6bcc) * static_cast<double>(inv));
        c[1] = static_cast<float>(static_cast<double>(g_dat_5c6bd0) * static_cast<double>(inv));
        c[2] = static_cast<float>(static_cast<double>(g_dat_5c6bd4) * static_cast<double>(inv));
        c[3] = 255.0f;
        pack_floats_to_rgba_53c640(c, &packed);
        return packed;
    }
    pack_floats_to_rgba_53c640(reinterpret_cast<const float*>(obj + 0x138), &packed);
    if (flag) *flag = 0;
    return packed;
}
RE_HOOK(0x545150, terrain_color_at_545150, "83 ec 24 53 55 56 8b 74 24 38");

// Lädt die Objektart name aus der Datei path (Blöcke 0x5ad37c/0x5ad648) in einen freien Platz von 0x869d24 (700 Plätze
// zu 0x60 Byte), Maße mit scale * 0x55c31c. Schon geladen: dessen Index. Trägt den Index unter der Kennung (Art +0)
// in 0x869d80 ein. Rückgabe: Index oder 700.
// FUNCTION: STTA 0x547010
uint32_t __cdecl spw_load_dynamic_object_type_547010(uint32_t, const char* name, const char* path, float scale) {
    void* buf = nullptr;
    bt_fatal(&g_str_5ad650);
    uint32_t free_slot = 700;
    uint32_t idx = 0;
    for (uint32_t off = 0; off < 0x10680; off += 0x60, ++idx) {
        if (g_spw_types[off + 0x38] & 1) {
            if (fn_55ba20(name, reinterpret_cast<const char*>(g_spw_types + off + 8), 0x14) == 0) return idx;
        } else {
            free_slot = idx;
        }
    }
    if (free_slot >= 700) return 700;
    uint8_t* f = static_cast<uint8_t*>(pow_open_file_545630(path, &buf, 1000000));
    if (!f) return 700;
    int found = 0;
    uint8_t* data = nullptr;
    for (uint32_t* chunk = chain_114_find_by_key_54cc00(f, &g_str_5ad37c); chunk;
         chunk = reinterpret_cast<uint32_t*>(field1c_or_zero_54cc40(f, chunk))) {
        uint32_t* e =
            chain_find_by_key_54cc50(reinterpret_cast<int>(f), reinterpret_cast<uint8_t*>(chunk), &g_str_5ad648);
        if (!e) continue;
        data = reinterpret_cast<uint8_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(e)));
        if (strcmpi_crt(reinterpret_cast<const char*>(data), name) == 0) {
            found = 1;
            break;
        }
        field14_or_zero_54ccc0(f, e);
    }
    uint32_t r = 700;
    uint8_t* type = nullptr;
    if (found) {
        r = free_slot;
        at<uint32_t>(g_spw_types + r * 0x60, 0x38) |= 1;
        type = g_spw_types + r * 0x60;
        at<uint32_t>(type, 0) = at<uint32_t>(data, 0x14);
        at<uint32_t>(type, 4) = at<uint32_t>(data, 0x18);
        strncpy_nullsafe_545400(reinterpret_cast<char*>(type + 8), reinterpret_cast<const char*>(data), 0x14);
        at<uint32_t>(type, 0x1c) = at<uint32_t>(data, 0x20);
        const uint32_t n = at<uint32_t>(data, 0x24) + 1;
        at<uint32_t>(type, 0x20) = n;
        at<uint32_t>(type, 0x24) = at<uint32_t>(data, 0x1c);
        at<void*>(type, 0x28) = heap_alloc_zero(g_main_heap, static_cast<int>(n << 4));
        at<uint32_t>(type, 0x2c) = 0;
        at<uint32_t>(type, 0x30) = 0;
        at<uint32_t>(type, 0x34) = 0x3f800000;
        at<uint32_t>(type, 0x3c) = 1;
        uint8_t* bb = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x2c));
        at<uint8_t*>(type, 0x40) = bb;
        if (bb) {
            at<uint32_t>(bb, 0) = 4;
            at<uint32_t>(bb, 4) = 0;
            at<uint32_t>(bb, 8) = at<uint32_t>(data, 0x2c);
            at<uint32_t>(bb, 0xc) = at<uint32_t>(data, 0x30);
            at<uint32_t>(bb, 0x10) = at<uint32_t>(data, 0x34);
            at<float>(bb, 8) = scale * at<float>(bb, 8) * g_float_55c31c;
            at<float>(bb, 0xc) = scale * at<float>(bb, 0xc) * g_float_55c31c;
            at<float>(bb, 0x10) = scale * at<float>(bb, 0x10) * g_float_55c31c;
            at<float>(bb, 0x14) = scale * at<float>(data, 0x28) * g_float_55c31c;
        }
        at<float>(type, 0x44) = scale * at<float>(data, 0x28) * g_float_55c31c;
        at<uint32_t>(type, 0x48) = at<uint32_t>(data, 0x2c);
        at<uint32_t>(type, 0x4c) = at<uint32_t>(data, 0x30);
        at<uint32_t>(type, 0x50) = at<uint32_t>(data, 0x34);
        at<uint32_t>(type, 0x54) = 0;
        at<float>(type, 0x48) = scale * at<float>(type, 0x48) * g_float_55c31c;
        at<float>(type, 0x4c) = scale * at<float>(type, 0x4c) * g_float_55c31c;
        at<float>(type, 0x50) = scale * at<float>(type, 0x50) * g_float_55c31c;
    }
    pow_close_and_free_buffer_5456b0(f, buf);
    if (r < 700) (&g_dat_869d80)[at<uint32_t>(type, 0)] = r;
    return r;
}
RE_HOOK(0x547010, spw_load_dynamic_object_type_547010, "83 ec 08 53 55 56 57 33 f6");

// Wie 0x547010 für Blöcke 0x5ad374, ohne Protokollzeile und ohne Feld +0x28 (Werte aus data+0x28/+0x2c/+0x30).
// FUNCTION: STTA 0x5472f0
uint32_t __cdecl spw_load_object_type_5472f0(uint32_t, const char* name, const char* path, float scale) {
    void* buf = nullptr;
    uint32_t free_slot = 700;
    uint32_t idx = 0;
    for (uint32_t off = 0; off < 0x10680; off += 0x60, ++idx) {
        if (g_spw_types[off + 0x38] & 1) {
            if (fn_55ba20(name, reinterpret_cast<const char*>(g_spw_types + off + 8), 0x14) == 0) return idx;
        } else {
            free_slot = idx;
        }
    }
    if (free_slot >= 700) return 700;
    uint8_t* f = static_cast<uint8_t*>(pow_open_file_545630(path, &buf, 1000000));
    if (!f) return 700;
    int found = 0;
    uint8_t* data = nullptr;
    for (uint32_t* chunk = chain_114_find_by_key_54cc00(f, &g_str_5ad37c); chunk;
         chunk = reinterpret_cast<uint32_t*>(field1c_or_zero_54cc40(f, chunk))) {
        uint32_t* e =
            chain_find_by_key_54cc50(reinterpret_cast<int>(f), reinterpret_cast<uint8_t*>(chunk), &g_str_5ad374);
        if (!e) continue;
        data = reinterpret_cast<uint8_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(e)));
        if (strcmpi_crt(reinterpret_cast<const char*>(data), name) == 0) {
            found = 1;
            break;
        }
        field14_or_zero_54ccc0(f, e);
    }
    uint32_t r = 700;
    uint8_t* type = nullptr;
    if (found) {
        r = free_slot;
        at<uint32_t>(g_spw_types + r * 0x60, 0x38) |= 1;
        type = g_spw_types + r * 0x60;
        at<uint32_t>(type, 0) = at<uint32_t>(data, 0x14);
        at<uint32_t>(type, 4) = at<uint32_t>(data, 0x18);
        strncpy_nullsafe_545400(reinterpret_cast<char*>(type + 8), reinterpret_cast<const char*>(data), 0x14);
        at<uint32_t>(type, 0x1c) = at<uint32_t>(data, 0x20);
        at<uint32_t>(type, 0x20) = at<uint32_t>(data, 0x28);
        at<uint32_t>(type, 0x24) = at<uint32_t>(data, 0x1c);
        at<uint32_t>(type, 0x28) = 0;
        at<uint32_t>(type, 0x2c) = 0;
        at<uint32_t>(type, 0x34) = 0x3f800000;
        at<uint32_t>(type, 0x3c) = 1;
        uint8_t* bb = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, 0x2c));
        at<uint8_t*>(type, 0x40) = bb;
        if (bb) {
            at<uint32_t>(bb, 0) = 4;
            at<uint32_t>(bb, 4) = 0;
            at<uint32_t>(bb, 8) = at<uint32_t>(data, 0x30);
            at<uint32_t>(bb, 0xc) = at<uint32_t>(data, 0x34);
            at<uint32_t>(bb, 0x10) = at<uint32_t>(data, 0x38);
            at<float>(bb, 8) = scale * at<float>(bb, 8) * g_float_55c31c;
            at<float>(bb, 0xc) = scale * at<float>(bb, 0xc) * g_float_55c31c;
            at<float>(bb, 0x10) = scale * at<float>(bb, 0x10) * g_float_55c31c;
            at<float>(bb, 0x14) = scale * at<float>(data, 0x2c) * g_float_55c31c;
        }
        at<float>(type, 0x44) = scale * at<float>(data, 0x2c) * g_float_55c31c;
        at<uint32_t>(type, 0x48) = at<uint32_t>(data, 0x30);
        at<uint32_t>(type, 0x4c) = at<uint32_t>(data, 0x34);
        at<uint32_t>(type, 0x50) = at<uint32_t>(data, 0x38);
        at<uint32_t>(type, 0x54) = 0;
        at<float>(type, 0x48) = scale * at<float>(type, 0x48) * g_float_55c31c;
        at<float>(type, 0x4c) = scale * at<float>(type, 0x4c) * g_float_55c31c;
        at<float>(type, 0x50) = scale * at<float>(type, 0x50) * g_float_55c31c;
    }
    pow_close_and_free_buffer_5456b0(f, buf);
    if (r < 700) (&g_dat_869d80)[at<uint32_t>(type, 0)] = r;
    return r;
}
RE_HOOK(0x5472f0, spw_load_object_type_5472f0, "83 ec 08 a1 24 9d 86 00");

// Lädt für die Art idx aus path den Knochensatz (Block 0x5ad648 mit dem Artnamen) mit der Nummer data+0x24 nach
// *out_set: vergrößert das Feld +0x28 (16 Byte je Satz) bei Bedarf, legt Anzahl und 0x7c Byte je Knochen an und füllt
// sie über 0x547630. Rückgabe 1 bei Erfolg (auch wenn der Satz schon da war), sonst 0.
// FUNCTION: STTA 0x5485c0
int __cdecl spw_type_load_bone_set_5485c0(uint32_t a1, int idx, const char* path, int* out_set, uint32_t a5) {
    void* buf = nullptr;
    if (idx == 700) return 0;
    uint8_t* type = g_spw_types + idx * 0x60;
    if (!(type[0x38] & 1)) return 0;
    uint8_t* f = static_cast<uint8_t*>(pow_open_file_545630(path, &buf, 3000000));
    if (!f) return 0;
    for (uint32_t* chunk = chain_114_find_by_key_54cc00(f, &g_str_5ad37c); chunk;
         chunk = reinterpret_cast<uint32_t*>(field1c_or_zero_54cc40(f, chunk))) {
        uint32_t* e =
            chain_find_by_key_54cc50(reinterpret_cast<int>(f), reinterpret_cast<uint8_t*>(chunk), &g_str_5ad648);
        if (!e) continue;
        uint8_t* data =
            reinterpret_cast<uint8_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(e)));
        if (strcmpi_crt(reinterpret_cast<const char*>(data), reinterpret_cast<const char*>(type + 8)) != 0) {
            field14_or_zero_54ccc0(f, e);
            continue;
        }
        *out_set = at<int>(data, 0x24);
        const uint32_t n = static_cast<uint32_t>(*out_set) + 1;
        if (at<uint32_t>(type, 0x20) < n) {
            uint8_t* nb = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, static_cast<int>(n << 4)));
            if (!nb) {
                pow_close_and_free_buffer_5456b0(f, buf);
                return 0;
            }
            memcpy_backward_545550(nb, at<uint8_t*>(type, 0x28), at<int>(type, 0x20) << 4);
            heap_free(at<void*>(type, 0x28));
            at<uint8_t*>(type, 0x28) = nb;
            at<uint32_t>(type, 0x20) = n;
        }
        if (at<uint32_t>(at<uint8_t*>(type, 0x28), *out_set * 16) == 0) {
            at<uint32_t>(at<uint8_t*>(type, 0x28), *out_set * 16) = at<uint32_t>(data, 0x1c);
            at<void*>(at<uint8_t*>(type, 0x28), *out_set * 16 + 0xc) =
                heap_alloc_zero(g_main_heap, at<int>(at<uint8_t*>(type, 0x28), *out_set * 16) * 0x7c);
            if (!at<void*>(at<uint8_t*>(type, 0x28), *out_set * 16 + 0xc)) {
                pow_close_and_free_buffer_5456b0(f, buf);
                return 0;
            }
            if (spw_bone_set_fill_547630(type, at<uint32_t>(data, 0x24), f, chunk, a1, a5) == 0) {
                pow_close_and_free_buffer_5456b0(f, buf);
                return 0;
            }
            at<uint32_t>(at<uint8_t*>(type, 0x28), *out_set * 16 + 8) = 0;
        }
        pow_close_and_free_buffer_5456b0(f, buf);
        return 1;
    }
    pow_close_and_free_buffer_5456b0(f, buf);
    return 0;
}
RE_HOOK(0x5485c0, spw_type_load_bone_set_5485c0, "51 8b 44 24 0c 53 55 56");

// Legt für die Art idx alle Knochensätze an (+0x20 Sätze zu je +0x24 Knochen, 0x7c Byte je Knochen) und füllt sie
// über 0x547d30 aus path (erster Block 0x5ad37c). *out = 0. Rückgabe 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x5487d0
int __cdecl spw_type_load_bones_5487d0(uint32_t a1, int idx, const char* path, uint32_t* out, uint32_t a5) {
    void* buf = nullptr;
    if (idx == 700) return 0;
    uint8_t* type = g_spw_types + idx * 0x60;
    if (!(type[0x38] & 1)) return 0;
    uint8_t* f = static_cast<uint8_t*>(pow_open_file_545630(path, &buf, 3000000));
    if (!f) return 0;
    uint32_t* chunk = chain_114_find_by_key_54cc00(f, &g_str_5ad37c);
    *out = 0;
    at<void*>(type, 0x28) = heap_alloc_zero(g_main_heap, at<int>(type, 0x20) << 4);
    if (!at<void*>(type, 0x28)) {
        pow_close_and_free_buffer_5456b0(f, buf);
        return 0;
    }
    for (uint32_t i = 0; i < at<uint32_t>(type, 0x20); ++i) {
        at<uint32_t>(at<uint8_t*>(type, 0x28), i * 16) = at<uint32_t>(type, 0x24);
        at<void*>(at<uint8_t*>(type, 0x28), i * 16 + 0xc) =
            heap_alloc_zero(g_main_heap, at<int>(at<uint8_t*>(type, 0x28), i * 16) * 0x7c);
        if (!at<void*>(at<uint8_t*>(type, 0x28), i * 16 + 0xc)) {
            pow_close_and_free_buffer_5456b0(f, buf);
            return 0;
        }
    }
    if (fn_547d30(type, f, chunk, a1, a5) == 0) {
        pow_close_and_free_buffer_5456b0(f, buf);
        return 0;
    }
    pow_close_and_free_buffer_5456b0(f, buf);
    return 1;
}
RE_HOOK(0x5487d0, spw_type_load_bones_5487d0, "51 8b 44 24 0c 53 55 56 57");

// Breakpoint-Spur k der Art type: Tabelle (8 Byte je Knochen des Satzes set) nach Spur +0x20; aus den Blöcken 0x5ad700
// ab chunk je Knochen (Kennung data[0] gegen Knochen +8) die Schlüssel (0x20 Byte in der Datei, 0x24 im Speicher: Lage
// mal scale * 0x55c31c, Zeit als float bei +0x1c, Kehrwert des Zeitabstands bei +0x20). Rückgabe 0 nur ohne Speicher.
// FUNCTION: STTA 0x5489c0
int __cdecl spw_breakpoint_load_keys_5489c0(uint8_t* type, int set, uint32_t k, uint8_t* f, uint32_t* chunk,
                                            float scale) {
    const int setoff = set << 4;
    uint32_t* tab =
        static_cast<uint32_t*>(heap_alloc_zero(g_main_heap, at<int>(at<uint8_t*>(type, 0x28), setoff) << 3));
    if (!tab) return 0;
    at<uint32_t*>(at<uint8_t*>(type, 0x2c), k * 0x24 + 0x20) = tab;
    if (!f || !chunk) return 1;
    for (uint32_t* c =
             chain_find_by_key_54cc50(reinterpret_cast<int>(f), reinterpret_cast<uint8_t*>(chunk), &g_str_5ad700);
         c; c = reinterpret_cast<uint32_t*>(field14_or_zero_54ccc0(f, c))) {
        const uint32_t* data =
            reinterpret_cast<const uint32_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(c)));
        if (!data || data[0] == 0) continue;
        uint8_t* entry = at<uint8_t*>(type, 0x28) + setoff;
        const uint32_t cnt = at<uint32_t>(entry, 0);
        uint32_t j = 0;
        for (; j < cnt; ++j) {
            if (at<uint32_t>(at<uint8_t*>(entry, 0xc), j * 0x7c + 8) == data[0]) break;
        }
        if (j >= cnt) continue;
        tab[j * 2] = data[6];
        if (data[6] == 0) continue;
        uint8_t* keys = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, static_cast<int>(data[6] * 0x24)));
        tab[j * 2 + 1] = reinterpret_cast<uint32_t>(keys);
        if (!keys) return 0;
        const uint32_t* src = data + 8;
        for (uint32_t m = 0; m < tab[j * 2]; ++m, src += 8) {
            uint8_t* rec = reinterpret_cast<uint8_t*>(tab[j * 2 + 1]) + m * 0x24;
            at<uint32_t>(rec, 0) = src[0];
            at<uint32_t>(rec, 4) = src[1];
            at<uint32_t>(rec, 8) = src[2];
            at<uint32_t>(rec, 0xc) = src[3];
            at<uint32_t>(rec, 0x10) = src[4];
            at<uint32_t>(rec, 0x14) = src[5];
            at<uint32_t>(rec, 0x18) = src[6];
            at<float>(rec, 0x1c) = static_cast<float>(src[7]);
            at<float>(rec, 0) = scale * at<float>(rec, 0) * g_float_55c31c;
            at<float>(rec, 4) = scale * at<float>(rec, 4) * g_float_55c31c;
            at<float>(rec, 8) = scale * at<float>(rec, 8) * g_float_55c31c;
        }
        uint32_t i = 0;
        if (tab[j * 2] - 1 != 0) {
            for (; i < tab[j * 2] - 1; ++i) {
                uint8_t* rec = reinterpret_cast<uint8_t*>(tab[j * 2 + 1]) + i * 0x24;
                const float d = at<float>(rec, 0x40) - at<float>(rec, 0x1c);
                // FCOM gegen 0.0, C3 gesetzt bei gleich oder NaN: dann 0.0, sonst 1/d.
                at<float>(rec, 0x20) = (d < g_volume_min || d > g_volume_min) ? g_float_one / d : g_volume_min;
            }
        }
        at<uint32_t>(reinterpret_cast<uint8_t*>(tab[j * 2 + 1]) + i * 0x24, 0x20) = 0;
    }
    return 1;
}
RE_HOOK(0x5489c0, spw_breakpoint_load_keys_5489c0, "83 ec 10 8b 44 24 18 53 55 56");

// Lädt die Breakpoint-Spuren der Art idx aus path (Blöcke 0x5ad710/0x5ad708 mit dem Artnamen): Feld +0x2c mit +0x1c
// Spuren zu 0x24 Byte (Name, Nummer, Werte +0x34/+0x38) und die Schlüssel über 0x5489c0. Mit loaded != 0 sofort 1.
// Rückgabe 1, wenn alle +0x1c Spuren geladen wurden.
// FUNCTION: STTA 0x548c10
int __cdecl spw_type_load_breakpoints_548c10(int idx, int loaded, const char* path, float scale) {
    void* buf = nullptr;
    if (idx == 700) return 0;
    uint8_t* type = g_spw_types + idx * 0x60;
    if (!(type[0x38] & 1)) return 0;
    if (loaded != 0) return 1;
    void* tracks = heap_alloc_zero(g_main_heap, at<int>(type, 0x1c) * 0x24);
    if (!tracks) return 0;
    uint32_t remaining = at<uint32_t>(type, 0x1c);
    at<void*>(type, 0x2c) = tracks;
    uint8_t* f = static_cast<uint8_t*>(pow_open_file_545630(path, &buf, 2000000));
    if (f) {
        for (uint32_t* c = chain_114_find_by_key_54cc00(f, &g_str_5ad710); c && remaining != 0;
             c = reinterpret_cast<uint32_t*>(field1c_or_zero_54cc40(f, c))) {
            uint32_t* e =
                chain_find_by_key_54cc50(reinterpret_cast<int>(f), reinterpret_cast<uint8_t*>(c), &g_str_5ad708);
            if (!e) continue;
            uint8_t* data =
                reinterpret_cast<uint8_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(e)));
            if (strcmpi_crt(reinterpret_cast<const char*>(data), reinterpret_cast<const char*>(type + 8)) != 0)
                continue;
            const uint32_t k = at<uint32_t>(data, 0x2c);
            at<uint32_t>(at<uint8_t*>(type, 0x2c), k * 0x24 + 0x14) = k;
            strncpy_nullsafe_545400(reinterpret_cast<char*>(at<uint8_t*>(type, 0x2c) + k * 0x24),
                                    reinterpret_cast<const char*>(data + 0x18), 0x14);
            at<uint32_t>(at<uint8_t*>(type, 0x2c), k * 0x24 + 0x18) = at<uint32_t>(data, 0x34);
            at<uint32_t>(at<uint8_t*>(type, 0x2c), k * 0x24 + 0x1c) = at<uint32_t>(data, 0x38);
            if (spw_breakpoint_load_keys_5489c0(type, 0, k, f, c, scale) != 0) --remaining;
        }
        pow_close_and_free_buffer_5456b0(f, buf);
    }
    return remaining == 0;
}
RE_HOOK(0x548c10, spw_type_load_breakpoints_548c10, "51 8b 44 24 08 57");

// Rekursiver Strahltest gegen den Kugelbaum eines Modells (Knoten 0x24 Byte ab 0x5c6ca8: +4 Blatt oder -1, +8 Mitte,
// +0x14 Radius, +0x1c/+0x20 Kinder). Blätter: Fächer aus der Flächenliste (+0x14 im Feld 0x5c6cc8+0x2c, 0x5c6c44
// Punkte) gegen 0x549880. Der erste Treffer, der näher liegt (0x5c6cd4 * Abstand unter *0x5c6cac), wird übernommen.
// FUNCTION: STTA 0x548dc0
void __cdecl bsp_ray_walk_548dc0(int node) {
    uint8_t* n = g_dat_5c6ca8 + node * 0x24;
    const float dx = at<float>(n, 8) - g_ray_origin_5c6c30[0];
    const float dy = at<float>(n, 0xc) - g_ray_origin_5c6c30[1];
    const float dz = at<float>(n, 0x10) - g_ray_origin_5c6c30[2];
    const float r = at<float>(n, 0x14);
    const float r2 = r * r;
    const float d2 = (dz * dz + dy * dy) + dx * dx;
    if (d2 >= r2) {
        const float t = (g_ray_dir_5c6c78[2] * dz + g_ray_dir_5c6c78[1] * dy) + g_ray_dir_5c6c78[0] * dx;
        if (!(t >= g_volume_min)) return;
        if (d2 - t * t >= r2) return;
    }
    const int leaf = at<int>(n, 4);
    if (leaf == -1) {
        if (at<int>(n, 0x1c) != -1) bsp_ray_walk_548dc0(at<int>(n, 0x1c));
        if (at<int>(n, 0x20) != -1) bsp_ray_walk_548dc0(at<int>(n, 0x20));
        return;
    }
    g_dat_5c6c3c = reinterpret_cast<uint32_t*>(at<uint8_t*>(g_dat_5c6cc8, 0x2c) + leaf * 0x24 + 0x14);
    if (g_dat_5c6c44 <= 2) return;
    float hit[3];
    float dist = d2;  // Das Original nutzt dafür den Argumentplatz, in dem d2 steht.
    for (uint32_t i = 2; i < g_dat_5c6c44; ++i) {
        const uint32_t* l = g_dat_5c6c3c;
        if (ray_triangle_hit_549880(g_ray_origin_5c6c30, g_ray_dir_5c6c78,
                                    reinterpret_cast<const float*>(g_dat_5c6cc0 + l[0] * 0x14),
                                    reinterpret_cast<const float*>(g_dat_5c6cc0 + l[i] * 0x14),
                                    reinterpret_cast<const float*>(g_dat_5c6cc0 + l[i - 1] * 0x14), hit, &dist) != 0 &&
            !(g_dat_5c6cd4 * dist >= *g_dat_5c6cac)) {
            *g_dat_5c6cac = g_dat_5c6cd4 * dist;
            g_dat_5c6d00 = 1;
            g_dat_5c6ce0[0] = hit[0];
            g_dat_5c6ce0[1] = hit[1];
            g_dat_5c6ce0[2] = hit[2];
            if (g_dat_5c6d08 != 0) {
                g_dat_5c6cb4 = static_cast<int>(l[0]);
                g_dat_5c6cb8 = static_cast<int>(l[i]);
                g_dat_5c6cbc = static_cast<int>(l[i - 1]);
            }
            return;
        }
    }
}
RE_HOOK(0x548dc0, bsp_ray_walk_548dc0, "83 ec 10 8b 44 24 14");

namespace {
// Strahl (origin, dir in Weltkoordinaten) gegen das Modell von obj (+0xb4 +0x64, nicht bei obj+0x20 Bit 2): Strahl über
// obj+0x6c ins Modell (0x5c6c30/0x5c6c78), Baumsuche 0x548dc0 ab Knoten +0x24 - 1, Treffer über obj+0x2c zurück nach
// out_point. Mit out_tri die drei Eckpunktwerte aus obj+0xc4. Rückgabe 1 bei Treffer.
// FUNCTION: STTA 0x548fb0
int __cdecl fn_548fb0(uint32_t a1, uint32_t origin, uint32_t dir, uint32_t a4, uint32_t out_point, uint32_t best,
                      uint32_t out_tri) {
    uint8_t* obj = reinterpret_cast<uint8_t*>(a1);
    if (!obj || (obj[0x20] & 4)) return 0;
    g_dat_5c6cd0 = dir;
    g_dat_5c6c1c = origin;
    g_dat_5c6cc4 = a4;
    g_dat_5c6ce0 = reinterpret_cast<float*>(out_point);
    g_dat_5c6cac = reinterpret_cast<float*>(best);
    g_dat_5c6d00 = 0;
    g_dat_5c6d04 = obj;
    g_dat_5c6ca8 = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(obj, 0xb4), 0x64), 0x34);
    if (!g_dat_5c6ca8) return 0;
    vec3_transform(reinterpret_cast<const float*>(obj + 0x6c), reinterpret_cast<const float*>(origin),
                   g_ray_origin_5c6c30);
    matrix_transform_vec3_53c7d0(reinterpret_cast<const float*>(g_dat_5c6d04 + 0x6c),
                                 reinterpret_cast<const float*>(g_dat_5c6cd0), g_ray_dir_5c6c78);
    g_dat_5c6c68 = (g_ray_dir_5c6c78[2] * g_ray_dir_5c6c78[2] + g_ray_dir_5c6c78[1] * g_ray_dir_5c6c78[1]) +
                   g_ray_dir_5c6c78[0] * g_ray_dir_5c6c78[0];
    g_dat_5c6cd4 = g_float_one / g_dat_5c6c68;
    vec3_normalize_53ca50(g_ray_dir_5c6c78);
    g_dat_5c6cc8 = at<uint8_t*>(at<uint8_t*>(g_dat_5c6d04, 0xb4), 0x64);
    g_dat_5c6cc0 = at<uint8_t*>(g_dat_5c6cc8, 0x28);
    g_dat_5c6c44 = at<uint32_t>(g_dat_5c6cc8, 0xc);
    uint32_t* tri = reinterpret_cast<uint32_t*>(out_tri);
    if (tri) g_dat_5c6d08 = 1;
    bsp_ray_walk_548dc0(at<int>(at<uint8_t*>(at<uint8_t*>(obj, 0xb4), 0x64), 0x24) - 1);
    int r = 0;
    if (g_dat_5c6d00 != 0) {
        float p[3];
        vec3_transform(reinterpret_cast<const float*>(g_dat_5c6d04 + 0x2c), g_dat_5c6ce0, p);
        float* outp = reinterpret_cast<float*>(out_point);
        outp[0] = p[0];
        outp[1] = p[1];
        outp[2] = p[2];
        r = 1;
        if (!tri) return 1;
        tri[0] = (*at<uint32_t**>(g_dat_5c6d04, 0xc4))[g_dat_5c6cb4];
        tri[1] = (*at<uint32_t**>(g_dat_5c6d04, 0xc4))[g_dat_5c6cb8];
        tri[2] = (*at<uint32_t**>(g_dat_5c6d04, 0xc4))[g_dat_5c6cbc];
    }
    if (tri) g_dat_5c6d08 = 0;
    return r;
}
}  // namespace
RE_HOOK(0x548fb0, fn_548fb0, "83 ec 0c 53 55 56 8b 74 24 1c");

namespace {
// Strahl (0x5c6c20, Richtung 0x5c6c64) durch den Kugelbaum der Objekte (Knoten: +0 Maske gegen 0x5ad720, +0xc Mitte,
// +0x18 Radius, +8 Objekt, +0x20 Kind, +0x24 Geschwister). Objekte prüft 0x548fb0 bzw. mit 0x5c6d10 0x5491a0; ein
// Treffer setzt 0x5c6d0c (Objekt) und 0x5c6c4c = 1 und beendet den Zweig.
// FUNCTION: STTA 0x5492c0
int __cdecl fn_5492c0(void* node_) {
    uint32_t* node = static_cast<uint32_t*>(node_);
    if (!(node[0] & g_walk_mask_5ad720)) return 0;
    float* o = g_dat_5c6c20;
    float* d = g_dat_5c6c64;
    for (;;) {
        const float dx = at<float>(node, 0xc) - o[0];
        const float dy = at<float>(node, 0x10) - o[1];
        const float dz = at<float>(node, 0x14) - o[2];
        const float r = at<float>(node, 0x18);
        const float r2 = r * r;
        const float d2 = (dz * dz + dy * dy) + dx * dx;
        if (d2 >= r2) {
            const float t = (dz * d[2] + dy * d[1]) + dx * d[0];
            if (!(t >= g_volume_min)) return 0;
            if (d2 - t * t >= r2) return 0;
        }
        if (node[2] != 0) break;
        if (node[8] != 0) {
            fn_5492c0(reinterpret_cast<void*>(node[8]));
            o = g_dat_5c6c20;
            d = g_dat_5c6c64;
        }
        node = reinterpret_cast<uint32_t*>(node[9]);
        if (!node) return 0;
        if (!(g_walk_mask_5ad720 & node[0])) return 0;
    }
    int hit;
    if (g_dat_5c6d10 == 0) {
        hit = fn_548fb0(node[2], reinterpret_cast<uint32_t>(o), reinterpret_cast<uint32_t>(d),
                        reinterpret_cast<uint32_t&>(g_dat_5c6c48), g_dat_5c6ccc, g_dat_5c6cf4, 0);
    } else {
        hit = triangle_hit_normal_5491a0(node[2], reinterpret_cast<uint32_t>(o), reinterpret_cast<uint32_t>(d),
                                         reinterpret_cast<uint32_t&>(g_dat_5c6c48), g_dat_5c6ccc, g_dat_5c6cf4,
                                         reinterpret_cast<float*>(&g_dat_5c6c90), 0);
    }
    if (hit) {
        g_dat_5c6d0c = node[2];
        g_dat_5c6c4c = 1;
    }
    return hit;
}
}  // namespace
RE_HOOK(0x5492c0, fn_5492c0, "51 a1 20 d7 5a 00");

// Strahl (0x5c6d18, Richtung 0x5c6d90) gegen 4x4 Felder des Höhengitters 0x5c6d74 ab Zelle cell (+8 Startindex,
// +0x14/+0x18 Lage): je Feld zwei Dreiecke, Diagonale im Schachbrettmuster wechselnd, Test 0x549880. Nähere Treffer
// (unter *0x5c6d68) landen in *0x5c6d68 und *0x5c6d98. Rückgabe 1, wenn einer übernommen wurde.
// FUNCTION: STTA 0x549af0
int __cdecl grid_patch_ray_hit_549af0(uint8_t* cell) {
    int result = 0;
    float pt[3];
    float dist;
    auto tri = [&](const float* v0, const float* v1, const float* v2) {
        if (ray_triangle_hit_549880(g_vec_5c6d18, g_vec_5c6d90, v0, v1, v2, pt, &dist) == 0) return;
        float* best = reinterpret_cast<float*>(g_dat_5c6d68);
        if (dist >= *best) return;  // TEST AH,1: kleiner oder NaN wird übernommen
        result = 1;
        *best = dist;
        float* out = reinterpret_cast<float*>(g_dat_5c6d98);
        out[0] = pt[0];
        out[1] = pt[1];
        out[2] = pt[2];
    };
    float y = at<float>(cell, 0x18) - at<float>(g_dat_5c6d74, 0x1db8);
    uint32_t idx = at<uint32_t>(cell, 8);
    int flip = 0;
    for (int row = 4; row != 0; --row) {
        float x = at<float>(cell, 0x14) - at<float>(g_dat_5c6d74, 0x1db8);
        for (int col = 4; col != 0; --col) {
            uint8_t* g = g_dat_5c6d74;
            const float s = at<float>(g, 0x1da8);
            const float* h = at<float*>(g, 0x1dcc);  // 16 Byte je Gitterpunkt, Höhe vorn
            const uint32_t w = at<uint32_t>(g, 0x1d9c);
            const float a[3] = {x, y, h[idx * 4]};
            const float b[3] = {x + s, y, h[(idx + 1) * 4]};
            const float c[3] = {x + s, y + s, h[(w + idx + 1) * 4]};
            const float dd[3] = {x, y + s, h[(w + idx) * 4]};
            if (flip) {
                tri(a, dd, b);
                tri(b, dd, c);
            } else {
                tri(a, c, b);
                tri(a, dd, c);
            }
            x = x + at<float>(g_dat_5c6d74, 0x1da8);
            ++idx;
            flip ^= 1;
        }
        flip ^= 1;
        y = y + at<float>(g_dat_5c6d74, 0x1da8);
        idx = idx + at<uint32_t>(g_dat_5c6d74, 0x1d9c) - 4;
    }
    return result;
}
RE_HOOK(0x549af0, grid_patch_ray_hit_549af0, "83 ec 54 8b 4c 24 58");

// Bereitet das Zeichnen vor: Kameradaten über g_ctx_5c6f38 +0x8c in einen Stapelpuffer (Zeiger daraus nach 0x5d28a8,
// 0x5d28a4, 0x5c6db0, 0x5c6db4; 0x5ad71c = 1 / (0x5ad718 - Wert +0x374); Ebenenzahl +0x2c nach 0x5d2234), verschiebt
// alle Einträge der Liste ctx+0xf0 ohne Bit 2 (+0x14) hinter die Kette 0x5d2240, zählt die übrigen und odert deren
// +0x18, läuft den BSP ab node (0x54adc0) mit Maske (1 << Ebenen) - 1 und zeichnet die Stapel von 0x5c7dc4 (0x54b020).
// FUNCTION: STTA 0x54aeb0
void __cdecl bsp_render_walk_54aeb0(uint32_t node) {
    uint8_t info[0x800];
    at<DevQueryFn>(g_ctx_5c6f38, 0x8c)(info);
    g_dat_5d28a8 = info + 0x6c;
    g_dat_5d28a4 = info + 0x66c;
    g_dat_5ad71c = g_float_one / (g_dat_5ad718 - at<float>(info, 0x374));
    const uint32_t n = at<uint32_t>(info, 0x2c);
    g_dat_5d2234 = n;
    g_dat_5c6db0 = info + 0x36c;
    g_dat_5c6db4 = info + 0x4ec;
    uint32_t mask = 1;
    for (uint32_t k = n; k != 0; --k) mask += mask;
    --mask;
    void* head = g_ctx_5c725c + 0xf0;
    g_dat_5d28ac = 0;
    g_index_5c7dd0 = 0;
    g_tails_5d2240 = head;
    g_counts_5d2580 = list_count(head);
    int kept = 0;
    uint32_t bits = 0;
    uint8_t* e = static_cast<uint8_t*>(list_first(g_ctx_5c725c + 0xf0));
    for (uint32_t i = 0; i < static_cast<uint32_t>(g_counts_5d2580); ++i) {
        uint8_t* next = static_cast<uint8_t*>(list_next(g_ctx_5c725c + 0xf0, e));
        if (!(e[0x14] & 4)) {
            list_remove(e);
            list_push_back(g_tails_5d2240, e);
            g_tails_5d2240 = e;
        } else {
            bits |= at<uint32_t>(e, 0x18);
            ++kept;
        }
        e = next;
    }
    g_counts_5d2580 = kept;
    bsp_node_walk_54adc0(reinterpret_cast<uint8_t*>(node), mask, bits);
    if (g_5c7dc4) object_draw_batches_54b020(g_5c7dc4, mask);
}
RE_HOOK(0x54aeb0, bsp_render_walk_54aeb0, "8b 0d 38 6f 5c 00");

// ---- Welle 16, Paket 8
namespace {
auto* const list_append_all = re::orig<void* __cdecl(void*, void*)>(0x53c1b0);
auto* const ceil_to_int_53c1f0 = re::orig<int __cdecl(float)>(0x53c1f0);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
auto* const vec3_dist_sq_53c960 = re::orig<float __cdecl(const float*, const float*)>(0x53c960);
auto* const fn_54e534 = re::orig<int __cdecl(void*, int, int, void*)>(0x54e534);
auto* const level_by_threshold_535860 = re::orig<uint32_t __cdecl(void*, float, uint32_t)>(0x535860);
auto* const crt_splitpath_54e9f3 = re::orig<void __cdecl(const char*, char*, char*, char*, char*)>(0x54e9f3);
auto* const heap_stats_532750 = re::orig<uint32_t* __cdecl(uint32_t*, uint8_t*)>(0x532750);
const float& g_float_55c310 = re::global<const float>(0x55c310);
uint32_t& g_dat_5c6bf0 = re::global<uint32_t>(0x5c6bf0);
void*& g_dat_5be670 = re::global<void*>(0x5be670);
uint32_t& g_dat_5c6c0c = re::global<uint32_t>(0x5c6c0c);
// Nachbartabelle von 0x542e30: je (x, y) zwei Einträge zu 12 Byte (dx, dy, Art als Wort).
int32_t& g_dat_5d2920 = re::global<int32_t>(0x5d2920);
const char& g_str_5ad1cc = re::global<const char>(0x5ad1cc);  // "%s has more than %d locator!! (..."
const char& g_str_5ad490 = re::global<const char>(0x5ad490);  // "Fail to load dynamic object: %s L..."
const char& g_str_5ad450 = re::global<const char>(0x5ad450);  // "Old style animation sharing atte..."
const char& g_str_5ad408 = re::global<const char>(0x5ad408);  // "Fail to load dynamic object: %s a..."
const char& g_str_5ad3e8 = re::global<const char>(0x5ad3e8);  // "DOBJ [%s]: %d procs, %d used"
const char& g_str_5ad3c0 = re::global<const char>(0x5ad3c0);  // "OldLoading function on dobject [..."
const char& g_str_5ad384 = re::global<const char>(0x5ad384);  // "Fail to load dynamic object: %s (..."
const char& g_str_5ad574 = re::global<const char>(0x5ad574);  // Blockkennungen (4 Zeichen) für 0x545d60
const char& g_str_5ad56c = re::global<const char>(0x5ad56c);
const char& g_str_5ad528 = re::global<const char>(0x5ad528);
const char& g_str_5ad520 = re::global<const char>(0x5ad520);
const char& g_str_5ad518 = re::global<const char>(0x5ad518);
const char& g_str_5ad510 = re::global<const char>(0x5ad510);
const char& g_str_5ad530 = re::global<const char>(0x5ad530);  // "Fail to find the terrain: %s (po..."
const char& g_str_5ad4d0 = re::global<const char>(0x5ad4d0);  // "POW_ERROR: The terrain pow file [..."

float u32_as_float(uint32_t u) {
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}
}  // namespace
int __cdecl grid_build_table_normals_5427a0(void* p);  // nachgebaut weiter unten (naked)

// Sammelt die Objekte der Liste scene+0xf0 (Bit 4 in +0x14), deren Kugel (Mitte +0x28, Radius +0x70) die Kugel um pos
// mit Radius r schneidet, nach out (höchstens *count Einträge, *count danach die Anzahl). Ab r >= 0x55c310 über die
// ganze Liste, sonst über die Zellen des Gitters scene+0xe0 (0x5440c0 als Vorprüfung, Bit 8 gegen Doppelte, getroffene
// Objekte wandern über eine Hilfsliste ans Ende von scene+0xf0). Rückgabe nur im Gitterweg sinnvoll (0x53c1b0), der
// Aufrufer liest sie nicht.
// FUNCTION: STTA 0x5441b0
void* __cdecl objects_in_sphere_5441b0(uint8_t* scene, const float* pos, float r, uint8_t** out, uint32_t* count) {
    const float rr = r * r;
    g_offset_x_5c6be8 = pos[0];
    g_offset_y_5c6bec = pos[1];
    g_limit_5c6bc8 = r;
    const float r2 = r + r;
    g_dat_5c6bf0 = reinterpret_cast<const uint32_t*>(pos)[2];
    const uint32_t cap = *count;
    *count = 0;
    void* tmp[2];
    list_init(tmp);
    g_ctx_5c6be0 = at<uint8_t*>(scene, 0xe0);
    auto inside = [&](uint8_t* o) {
        const float dx = pos[0] - at<float>(o, 0x28);
        const float dy = pos[1] - at<float>(o, 0x2c);
        const float dz = pos[2] - at<float>(o, 0x30);
        const float s = dz * dz + dy * dy + dx * dx;
        const float t = (r2 + at<float>(o, 0x70)) * at<float>(o, 0x70) + rr;
        return t > s;  // TEST AH,0x41: gleich oder NaN zählt nicht
    };
    if (r >= g_float_55c310) {
        uint8_t* const list = scene + 0xf0;
        uint8_t* o = static_cast<uint8_t*>(list_first(list));
        while (o) {
            uint8_t* next = static_cast<uint8_t*>(list_next(list, o));
            if ((at<uint8_t>(o, 0x14) & 4) && inside(o)) {
                if (*count >= cap) return nullptr;
                out[*count] = o;
                ++*count;
            }
            o = next;
        }
        return nullptr;
    }
    uint8_t* const ctx = at<uint8_t*>(scene, 0xe0);
    const float s = at<float>(ctx, 0x1db4);
    const float xmax = r + pos[0];
    const float ymin = pos[1] - r;
    const float ymax = r + pos[1];
    const uint32_t ix0 = static_cast<uint32_t>(static_cast<int>((pos[0] - r) * s));  // __ftol
    uint32_t iy = static_cast<uint32_t>(static_cast<int>(ymin * s));
    const uint32_t ix1 = static_cast<uint32_t>(ceil_to_int_53c1f0(xmax * s));
    const uint32_t iy1 = static_cast<uint32_t>(ceil_to_int_53c1f0(ymax * s));
    const uint32_t w = at<uint32_t>(at<uint8_t*>(scene, 0xe0), 0x1d94);
    uint32_t idx = w * iy + ix0;
    const uint32_t skip = w - ix1 + ix0;
    for (; iy < iy1; ++iy) {
        if (ix0 < ix1) {
            uint32_t off = idx * 0x74;
            for (uint32_t ix = ix0; ix < ix1; ++ix, ++idx, off += 0x74) {
                uint8_t* const c = at<uint8_t*>(scene, 0xe0);
                if (iy >= at<uint32_t>(c, 0x1d98) || ix >= at<uint32_t>(c, 0x1d94)) continue;
                uint8_t* const cell = at<uint8_t*>(c, 0x1dd8) + off;
                if (rect_within_limit_5440c0(cell) == 0) continue;
                uint8_t* const cl = cell + 0x64;
                for (uint8_t* nd = static_cast<uint8_t*>(list_first(cl)); nd;
                     nd = static_cast<uint8_t*>(list_next(cl, nd))) {
                    uint8_t* o = at<uint8_t*>(nd, 0x10);
                    const uint32_t fl = at<uint32_t>(o, 0x14);
                    if ((fl & 8) || !(fl & 4)) continue;
                    list_remove(o);
                    list_push_back(tmp, o);
                    at<uint32_t>(at<uint8_t*>(nd, 0x10), 0x14) |= 8;
                    o = at<uint8_t*>(nd, 0x10);
                    if (inside(o)) {
                        if (*count >= cap) goto done;
                        out[*count] = o;
                        ++*count;
                    }
                }
            }
        }
        idx += skip;
    }
done:
    for (uint8_t* o = static_cast<uint8_t*>(list_first(tmp)); o; o = static_cast<uint8_t*>(list_next(tmp, o))) {
        at<uint32_t>(o, 0x14) &= 0xfffffff7u;
    }
    return list_append_all(scene + 0xf0, tmp);
}
RE_HOOK(0x5441b0, objects_in_sphere_5441b0, "83 ec 44 d9 44 24 50");

// Vorbereitung je Objekt vor dem Zeichnen (Aufrufer 0x540ce0, rekursiv für die Kinder obj+0xac mit +0xa8 == -1): bei
// Bit 0x20000000 und ohne Elternteil sucht 0x5441b0 bis zu 100 Objekte um den Mittelpunkt 0x5c6b80 (Radius +0xcc) nach
// 0x5c69f0; je Treffer Abstand (+0x34), bei Bit 0x40000000 Quadrat (+0x58) und Sortierung (0x54e534, Vergleich
// 0x540e90). Danach höchstens 4 übernommen, Stärke +0x5c aus dem Abstand (Art 3 zusätzlich über die Richtung +0x1c,
// Schwelle +0x60, Faktor +0x68). Stufe 0x5c0110 aus dem Abstand zur Kamera 0x862850 (0x535860), dann Zeichnen über
// 0x541200. Mit Bit 0x40 sofort zurück (Rückgabe dann die Flags +0xc wie im Original).
// FUNCTION: STTA 0x540eb0
int __cdecl fn_540eb0(void* obj_, uint32_t tqs, uint32_t mask) {
    uint8_t* const obj = static_cast<uint8_t*>(obj_);
    const uint32_t flags = at<uint32_t>(obj, 0xc);
    if (flags & 0x40) return static_cast<int>(flags);
    uint8_t** const lst = reinterpret_cast<uint8_t**>(&g_data_5c69f0);
    if (!(flags & 0x20000000)) {
        g_data_5be674 = 0;
    } else if (at<int>(obj, 0xa4) == 0) {
        g_data_5be674 = 100;
        objects_in_sphere_5441b0(at<uint8_t*>(obj, 0xdc), &g_dat_5c6b80, at<float>(obj, 0xcc), lst, &g_data_5be674);
        if (g_data_5be674 != 0) {
            const bool sq = (at<uint32_t>(obj, 0xc) & 0x40000000) != 0;
            uint32_t i = 0;
            do {
                uint8_t* const e = lst[i++];
                at<float>(e, 0x34) = g_dat_5c6b80 - at<float>(e, 0x28);
                at<float>(e, 0x38) = g_dat_5c6b84 - at<float>(e, 0x2c);
                at<float>(e, 0x3c) = g_dat_5c6b88 - at<float>(e, 0x30);
                if (sq) {
                    const float z = at<float>(e, 0x3c);
                    const float y = at<float>(e, 0x38);
                    const float x = at<float>(e, 0x34);
                    at<float>(e, 0x58) = x * x + y * y + z * z;
                }
            } while (i < g_data_5be674);
            if (g_data_5be674 > 4 && (at<uint32_t>(obj, 0xc) & 0x40000000)) {
                fn_54e534(lst, static_cast<int>(g_data_5be674), 4, reinterpret_cast<void*>(0x540e90));
            }
            uint32_t kept = 0;
            uint8_t** dst = lst;
            for (uint32_t k = 0; k < g_data_5be674; ++k) {
                float v[3];
                const float dist = vec3_normalize_to_53cac0(reinterpret_cast<const float*>(lst[k] + 0x34), v);
                matrix_transform_vec3_53c7d0(reinterpret_cast<const float*>(g_matrix_8628a0), v,
                                             reinterpret_cast<float*>(lst[k] + 0x34));
                uint8_t* e = lst[k];
                const float cc = at<float>(obj, 0xcc);
                if (dist >= cc) {  // TEST AH,1: kleiner oder NaN ergibt 1.0
                    at<float>(e, 0x5c) = g_float_one - (dist - cc) / (at<float>(e, 0x70) - cc);
                    if (!(at<float>(lst[k], 0x5c) > g_volume_min)) continue;
                } else {
                    at<uint32_t>(e, 0x5c) = 0x3f800000;
                }
                e = lst[k];
                if (at<int>(e, 0x98) == 3) {
                    const float d = v[2] * at<float>(e, 0x24) + v[1] * at<float>(e, 0x20) + v[0] * at<float>(e, 0x1c);
                    if (d > at<float>(e, 0x60)) {
                        ++kept;
                        at<float>(e, 0x5c) = (d - at<float>(e, 0x60)) * at<float>(e, 0x68) * at<float>(e, 0x5c);
                        *dst++ = lst[k];
                    }
                } else {
                    *dst++ = e;
                    ++kept;
                }
                if (dst >= lst + 4) break;
            }
            g_data_5be674 = kept;
        }
    }
    uint8_t* const children = obj + 0xac;
    for (uint8_t* c = static_cast<uint8_t*>(list_first(children)); c && at<int>(c, 0xa8) == -1;
         c = static_cast<uint8_t*>(list_next(children, c))) {
        fn_540eb0(c, tqs, 0xffffffffu);
    }
    if (at<uint32_t>(at<uint8_t*>(obj, 0xdc), 0x68) & 0x200) {
        g_index_5c0110 = 0;
    } else if (!(at<uint32_t>(obj, 0xc) & 0x1000000)) {
        if (at<uint32_t>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x20) < 2) {
            g_index_5c0110 = 0;
        } else {
            const float d = vec3_dist_sq_53c960(&g_offset_862850, reinterpret_cast<const float*>(obj + 0x18));
            const uint32_t lv = level_by_threshold_535860(
                g_dat_5be670, d, at<uint32_t>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x20) - 1);
            g_index_5c0110 = lv;
            g_limit_5c6b8c = lv;
        }
    }
    return spw_instance_draw_recursive_541200(0, obj, reinterpret_cast<int*>(tqs), mask);
}
RE_HOOK(0x540eb0, fn_540eb0, "83 ec 14 55 8b 6c 24 1c");

// Hängt child an parent: sucht in Satz pset der Art von parent die Locatoren (Eintrag 0x7c Byte, +0x28 == 2) mit Namen
// parent_loc und in Satz cset der Art von child die mit Namen child_loc (je 20 Zeichen, 0x55ba20), höchstens 50 je
// Seite (sonst bt_fatal). Für das erste Paar, dessen Platz in parent+0xe4 (0x4c Byte je Platz, +0x44) frei ist, werden
// Platz, child+0xa4 (Elternteil), Bit 0x100000 in child+0xc und der Gegenplatz in child+0xe4 gesetzt. 1, wenn Paare
// gefunden wurden.
// FUNCTION: STTA 0x541c60
int __cdecl spw_attach_by_locator_541c60(uint8_t* parent, uint8_t* child, uint32_t pset, uint32_t cset,
                                         const char* parent_loc, const char* child_loc) {
    if (!parent || !child) return 0;
    uint8_t* const ta = g_spw_types + at<int>(parent, 0x14) * 0x60;
    if (pset > at<uint32_t>(ta, 0x20)) return 0;
    uint8_t* const tb = g_spw_types + at<int>(child, 0x14) * 0x60;
    if (cset > at<uint32_t>(tb, 0x20)) return 0;
    uint8_t* const reca = at<uint8_t*>(ta, 0x28) + pset * 16;
    uint8_t* const recb = at<uint8_t*>(tb, 0x28) + cset * 16;
    if (at<uint32_t>(reca, 0) == 0) return 0;
    uint32_t buf[50 + 50 + 200];  // wie im Original hintereinander: Liste A, Liste B, Paare (a, b)
    uint32_t* const la = buf;
    uint32_t* const lb = buf + 50;
    uint32_t* const pairs = buf + 100;
    uint32_t na = 0;
    for (uint32_t i = 0; i < at<uint32_t>(reca, 0); ++i) {
        if (at<int>(at<uint8_t*>(reca, 0xc), i * 0x7c + 0x28) == 2) {
            la[na++] = i;
            if (na >= 0x32) bt_fatal(&g_str_5ad1cc, g_spw_types + at<int>(parent, 0x14) * 0x60 + 8, na);
        }
    }
    if (na == 0) return 0;
    if (at<uint32_t>(recb, 0) == 0) return 0;
    uint32_t nb = 0;
    for (uint32_t i = 0; i < at<uint32_t>(recb, 0); ++i) {
        if (at<int>(at<uint8_t*>(recb, 0xc), i * 0x7c + 0x28) == 2) {
            lb[nb++] = i;
            if (nb >= 0x32) bt_fatal(&g_str_5ad1cc, g_spw_types + at<int>(child, 0x14) * 0x60 + 8, nb);
        }
    }
    if (nb == 0) return 0;
    uint32_t np = 0;
    for (uint32_t ia = 0; ia < na; ++ia) {
        const uint32_t a = la[ia];
        if (fn_55ba20(reinterpret_cast<const char*>(at<uint8_t*>(reca, 0xc) + a * 0x7c + 0xc), parent_loc, 0x14) != 0) {
            continue;
        }
        for (uint32_t ib = 0; ib < nb; ++ib) {
            const uint32_t b = lb[ib];
            if (fn_55ba20(reinterpret_cast<const char*>(at<uint8_t*>(recb, 0xc) + b * 0x7c + 0xc), child_loc, 0x14) ==
                0) {
                pairs[np * 2] = a;
                pairs[np * 2 + 1] = b;
                ++np;
            }
        }
    }
    if (np == 0) return 0;
    uint8_t* const slots = at<uint8_t*>(parent, 0xe4);
    uint8_t* const loca = at<uint8_t*>(at<uint8_t*>(g_spw_types + at<int>(parent, 0x14) * 0x60, 0x28) + pset * 16, 0xc);
    for (uint32_t i = 0; i < np; ++i) {
        uint8_t* const slot = slots + at<int>(loca, pairs[i * 2] * 0x7c + 4) * 0x4c;
        if (at<void*>(slot, 0x44) != nullptr) continue;
        const uint32_t a = pairs[i * 2];
        const uint32_t b = pairs[i * 2 + 1];
        at<uint32_t>(child, 0xc) |= 0x100000;
        at<uint8_t*>(slot, 0x44) = child;
        at<uint32_t>(slot, 0x40) = a;
        at<uint32_t>(slot, 0x48) = b;
        at<uint8_t*>(child, 0xa4) = parent;
        uint8_t* const locb =
            at<uint8_t*>(at<uint8_t*>(g_spw_types + at<int>(child, 0x14) * 0x60, 0x28) + cset * 16, 0xc);
        at<uint32_t>(at<uint8_t*>(child, 0xe4) + at<int>(locb, b * 0x7c + 4) * 0x4c, 0x40) = a;
        return 1;
    }
    return 1;
}
RE_HOOK(0x541c60, spw_attach_by_locator_541c60, "81 ec 44 03 00 00");

// Baut nach 0x5427a0 für 9 x 9 Zellen (k = 0..80, 0x40 Byte ab p+0x1c, je zwei Einträge zu 0x20 Byte) die Nachbarbezüge
// auf: Versatz und Art aus der Tabelle 0x5d2920, Kennung (+0), Art (+2), Versatz über die Zeilenbreite p+0x1d9c (+4),
// Randbits
// (+0x1c) und bis zu vier Sprungweiten über p+0x1d94 (+0xc, Anzahl +8). Rückgabe wie im Original der Endwert 0x4f.
// FUNCTION: STTA 0x542e30
int __cdecl grid_build_neighbors_542e30(uint8_t* p) {
    grid_build_table_normals_5427a0(p);
    int k = 0;
    int gy = -2;
    int base = -2;
    do {
        for (int gx = -2; gx < 7; ++gx, ++k) {
            int ex = gx;
            if (gx < 0) ex = gx + 4;
            if (gx >= 5) ex -= 4;
            int ey = gy;
            if (base < 0x10) ey = gy + 4;
            if (base >= 0x3d) ey -= 4;
            const int32_t* const tbl = &g_dat_5d2920 + (ey * 5 + ex) * 6;
            for (int j = 0; j < 2; ++j) {
                const int32_t* const rec = tbl + j * 3;
                const int dx = rec[0];
                const int dy = rec[1];
                const int nx = gx + dx;
                const int ny = gy + dy;
                uint8_t fl = 0;
                if (nx < 0) fl = 8;
                if (nx >= 5) fl |= 4;
                if (ny < 0) fl |= 1;
                if (ny >= 5) fl |= 2;
                uint8_t* const e = p + 0x1c + (2 * k + j) * 0x20;
                const uint16_t type = *reinterpret_cast<const uint16_t*>(rec + 2);
                at<uint16_t>(e, 2) = type;
                if (ny < -2 || nx < -2 || ny >= 7 || nx >= 7 || type == 4) {
                    at<uint16_t>(e, 0) = 0;
                    at<int>(e, 4) = 0;
                } else {
                    at<uint16_t>(e, 0) = static_cast<uint16_t>(dx + dy * 9 + base + gx + 4);
                    at<int>(e, 4) = at<int>(p, 0x1d9c) * dy + dx;
                }
                at<uint8_t>(e, 0x1c) = fl;
                int32_t* const slot = reinterpret_cast<int32_t*>(e + 0xc);
                int n = 0;
                if (gx <= 0) {
                    if (base <= 0x10) slot[n++] = -1 - at<int>(p, 0x1d94);
                    if (base >= 0x34) slot[n++] = at<int>(p, 0x1d94) - 1;
                }
                if (gx >= 4) {
                    if (base <= 0x10) slot[n++] = 1 - at<int>(p, 0x1d94);
                    if (base >= 0x34) slot[n++] = at<int>(p, 0x1d94) + 1;
                }
                if (base <= 0x10 && gx >= 0 && gx <= 4) slot[n++] = -at<int>(p, 0x1d94);
                if (base >= 0x34 && gx >= 0 && gx <= 4) slot[n++] = at<int>(p, 0x1d94);
                if (gx <= 0 && base >= 0x10 && base <= 0x34) slot[n++] = -1;
                if (gx >= 4 && base >= 0x10 && base <= 0x34) slot[n++] = 1;
                if (base >= 0x10 && base <= 0x34 && gx >= 0 && gx <= 4) slot[n++] = 0;
                at<int>(e, 8) = n;
            }
        }
        ++gy;
        base += 9;
    } while (base < 0x4f);
    return base;
}
RE_HOOK(0x542e30, grid_build_neighbors_542e30, "83 ec 2c 53 55 56 8b 74 24 3c");

// Lädt das dynamische Objekt name (Grundname per _splitpath): schon vorhanden (0x5456e0) -> 1. Sonst mit Block
// (0x545740) über 0x5472f0/0x5487d0, ohne Block (bt_fatal "OldLoading") über 0x547010/0x5485c0; danach ggf.
// Bruchstellen (0x548c10, im neuen Weg mit Heap-Statistik "DOBJ"), *out = Index, 0x545b00. 0 bei Fehler (Index 700 oder
// Ladefehler).
// FUNCTION: STTA 0x5457f0
int __cdecl fn_5457f0(const char* name, int a2, void* out_, uint32_t scale_bits, int share) {
    int* const out = static_cast<int*>(out_);
    char base[0x400];
    crt_splitpath_54e9f3(name, nullptr, nullptr, base, nullptr);
    if (spw_find_type_by_name_5456e0(base, out) != 0) return 1;
    const float scale = u32_as_float(scale_bits);
    uint32_t idx;
    int loaded;
    if (pow_file_has_chunk_545740(working_dir_copy_533c60(nullptr, nullptr, name)) != 0) {
        idx = spw_load_object_type_5472f0(a2, base, working_dir_copy_533c60(nullptr, nullptr, name), scale);
        if (idx == 700) {
            bt_log(&g_str_5ad384, base);
            return 0;
        }
        if (spw_type_load_bones_5487d0(a2, idx, working_dir_copy_533c60(nullptr, nullptr, name),
                                       reinterpret_cast<uint32_t*>(&loaded), scale_bits) == 0) {
            bt_log(&g_str_5ad490, base);
            return 0;
        }
        if (share) bt_fatal(&g_str_5ad450);
        if (loaded == 0) {
            uint32_t before[9];
            uint32_t after[9];
            std::memmove(before, heap_stats_532750(before, static_cast<uint8_t*>(g_main_heap)), sizeof(before));
            if (spw_type_load_breakpoints_548c10(idx, loaded, working_dir_copy_533c60(nullptr, nullptr, name), scale) ==
                0) {
                bt_log(&g_str_5ad408, base);
                return 0;
            }
            std::memmove(after, heap_stats_532750(after, static_cast<uint8_t*>(g_main_heap)), sizeof(after));
            if (after[2] - before[2] != 0) bt_log(&g_str_5ad3e8, name, after[4] - before[4], after[2] - before[2]);
            at<uint32_t>(g_spw_types, idx * 0x60 + 0x30) = 0;
        }
    } else {
        bt_fatal(&g_str_5ad3c0, name);
        idx = spw_load_dynamic_object_type_547010(a2, base, working_dir_copy_533c60(nullptr, nullptr, name), scale);
        if (idx == 700) {
            bt_log(&g_str_5ad384, base);
            return 0;
        }
        if (spw_type_load_bone_set_5485c0(a2, idx, working_dir_copy_533c60(nullptr, nullptr, name), &loaded,
                                          scale_bits) == 0) {
            bt_log(&g_str_5ad490, base);
            return 0;
        }
        if (share) bt_fatal(&g_str_5ad450);
        if (loaded == 0) {
            if (spw_type_load_breakpoints_548c10(idx, loaded, working_dir_copy_533c60(nullptr, nullptr, name), scale) ==
                0) {
                bt_log(&g_str_5ad408, base);
                return 0;
            }
            at<uint32_t>(g_spw_types, idx * 0x60 + 0x30) = 0;
        }
    }
    *out = static_cast<int>(idx);
    spw_collect_sorted_values_545b00(idx);
    return 1;
}
RE_HOOK(0x5457f0, fn_5457f0, "81 ec 4c 04 00 00 8d 44 24 4c");

// Lädt aus der POW-Datei f die Geländedaten nach out: Kopf (Block 0x5ad574/0x5ad56c, 7 Werte und Anzahl der Einträge),
// Feld out[7] (0x5ad528) und Feld out[8] (0x5ad520, Heap 0x869d48), Einträge 0x5ad518/0x5ad510 (0x128 Byte, Heap
// 0x869f10); je Wert von out[8] wird die Datei des Eintrags über obj+0x74 -> +8 -> +0x7c geladen und der Index in die
// unteren 29 Bit geschrieben ("POW_ERROR" ohne Datei: letzter Index 0x5c6c0c). 1 oder 0 (Fehler). Wie im Original: ohne
// Block 0x5ad518 dient f selbst als Eintragsfeld und wird am Ende freigegeben; ohne Kopf ist die Anzahl im Original
// uninitialisiert (hier 0).
// FUNCTION: STTA 0x545d60
int __cdecl fn_545d60(void* f_, const char* name, int* out_, void* obj_) {
    using LoadFileFn = int(__cdecl*)(void*, const char*, uint32_t*, int);
    uint8_t* const f = static_cast<uint8_t*>(f_);
    uint32_t* const out = reinterpret_cast<uint32_t*>(out_);
    uint8_t* const obj = static_cast<uint8_t*>(obj_);
    const int fi = reinterpret_cast<int>(f);
    int result = 1;
    if (!f) return 1;
    uint32_t* src = out;  // ESI vor der Suche: ohne Treffer wird aus out selbst kopiert
    uint8_t* chunk = reinterpret_cast<uint8_t*>(chain_114_find_by_key_54cc00(f, &g_str_5ad574));
    bool found = false;
    while (chunk) {
        uint32_t* const e = chain_find_by_key_54cc50(fi, chunk, &g_str_5ad56c);
        if (e) {
            src = reinterpret_cast<uint32_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(e)));
            if (src) {
                found = true;
                break;
            }
        }
        chunk = reinterpret_cast<uint8_t*>(field1c_or_zero_54cc40(f, chunk));
    }
    if (!found) {
        bt_log(&g_str_5ad530, name);
        result = 0;
    }
    uint32_t n = 0;
    if (src) {
        for (int i = 0; i < 7; ++i) out[i] = src[4 + i];
        n = src[11];
    }
    uint32_t* e = chain_find_by_key_54cc50(fi, chunk, &g_str_5ad528);
    if (e) {
        uint32_t* const d =
            reinterpret_cast<uint32_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(e)));
        if (d) {
            void* const m = heap_alloc_zero(g_dat_869d48, static_cast<int>(d[0] << 2));
            at<void*>(out, 0x1c) = m;
            if (m) {
                memcpy_backward_545550(static_cast<uint8_t*>(m), reinterpret_cast<const uint8_t*>(d + 1),
                                       static_cast<int>(d[0] << 2));
            } else {
                result = 0;
            }
        }
    }
    uint8_t* faces = nullptr;  // im Original ohne Block uninitialisiert
    e = chain_find_by_key_54cc50(fi, chunk, &g_str_5ad520);
    if (e) {
        faces = reinterpret_cast<uint8_t*>(pow_chunk_load_data_checked_548da0(f, reinterpret_cast<uint8_t*>(e)));
        if (faces) {
            void* const m = heap_alloc_zero(g_dat_869d48, at<int>(faces, 0x14) << 2);
            at<void*>(out, 0x20) = m;
            if (m) {
                memcpy_backward_545550(static_cast<uint8_t*>(m), faces + 0x18, at<int>(faces, 0x14) << 2);
            } else {
                result = 0;
            }
        }
    }
    uint8_t* table = f;
    uint8_t* const ents = reinterpret_cast<uint8_t*>(chain_114_find_by_key_54cc00(f, &g_str_5ad518));
    if (ents) {
        table = static_cast<uint8_t*>(heap_alloc_zero(g_heap_869f10_w7, static_cast<int>(n * 0x128)));
        if (!table) return 0;
        uint32_t cnt = 0;
        uint8_t* it = reinterpret_cast<uint8_t*>(chain_find_by_key_54cc50(fi, ents, &g_str_5ad510));
        if (it) {
            uint8_t* slot = table;
            do {
                uint8_t* const d = reinterpret_cast<uint8_t*>(pow_chunk_load_data_checked_548da0(f, it));
                if (d) {
                    if (cnt >= n) break;
                    at<uint32_t>(slot, 0) = at<uint32_t>(d, 0);
                    memcpy_backward_545550(slot + 4, d + 4, 0x104);
                    memcpy_backward_545550(slot + 0x108, d + 0x44, 0x18);
                    const uint32_t k = at<uint32_t>(d, 0x5c);
                    at<uint32_t>(slot, 0x120) = k;
                    at<void*>(slot, 0x124) = heap_alloc_zero(g_heap_869f10_w7, static_cast<int>(k * 0x108));
                    if (at<uint32_t>(slot, 0x120) == 0) {
                        at<void*>(slot, 0x124) = nullptr;
                    } else {
                        void* const m =
                            heap_alloc_zero(g_heap_869f10_w7, static_cast<int>(at<uint32_t>(slot, 0x120) * 0x108));
                        at<void*>(slot, 0x124) = m;
                        if (!m) return 0;
                        memcpy_backward_545550(static_cast<uint8_t*>(m), d + 0x60, 0x108);
                    }
                    ++cnt;
                    slot += 0x128;
                }
                it = reinterpret_cast<uint8_t*>(field14_or_zero_54ccc0(f, it));
            } while (it);
        }
    }
    uint8_t* const vt = at<uint8_t*>(at<uint8_t*>(obj, 0x74), 8);
    uint32_t idx = 0;
    for (uint32_t i = 0; i < at<uint32_t>(faces, 0x14); ++i) {
        uint32_t* const v = at<uint32_t*>(out, 0x20) + i;
        uint8_t* const ent = at<uint8_t*>(table, static_cast<int>((*v & 0x1fffffff) * 0x128 + 0x124));
        if (ent) {
            char* const path = working_dir_copy_533c60(nullptr, reinterpret_cast<const char*>(f),
                                                       reinterpret_cast<const char*>(ent + 4));
            at<LoadFileFn>(vt, 0x7c)(obj, path, &idx, 1);
            g_dat_5c6c0c = idx;
        } else {
            idx = g_dat_5c6c0c;
            bt_log(&g_str_5ad4d0, name);
        }
        uint32_t* const w = at<uint32_t*>(out, 0x20) + i;
        *w = (*w & 0xe0000000u) | idx;
    }
    for (uint32_t i = 0; i < n; ++i) heap_free(at<void*>(table, static_cast<int>(i * 0x128 + 0x124)));
    heap_free(table);
    return result;
}
RE_HOOK(0x545d60, fn_545d60, "83 ec 18 53 55 8b 6c 24 24");

// Rekursiver Lauf durch den Begrenzungsbaum (Kinder +0x14, +0x10, +0x18, +0x1c; Rechteck rect: x0, y0, ?, x1, y1) für
// den Strahltest von 0x54a280: innere Knoten (+8 >= 0) bilden je Kind den Kasten aus Rechteckkante und Kindmaß (+8
// Breite mit Vorzeichen, +0xc Höhe, +0/+4 Höhenbereich) und steigen bei Treffer (0x549de0) ab; Blätter (+8 < 0 oder
// NaN) prüfen ihre vier Felder (Kantenlänge 0x5c6d74+0x1db0, Höhen +0xc/+0x10) über 0x549af0 und setzen bei Treffer
// 0x5c6d9c = 1. Rückgabe wie im Original das Ergebnis des letzten Aufrufs (der Aufrufer liest sie nicht).
// FUNCTION: STTA 0x549ee0
int __cdecl fn_549ee0(void* node_, void* rect_) {
    uint8_t* const n = static_cast<uint8_t*>(node_);
    const float* const p = static_cast<const float*>(rect_);
    const uint32_t* const pu = static_cast<const uint32_t*>(rect_);
    uint32_t loc[6];
    const float* const box = reinterpret_cast<const float*>(loc);
    int last = 0;
    if (at<float>(n, 8) >= g_volume_min) {
        uint8_t* c = at<uint8_t*>(n, 0x14);
        if (c) {
            const float c8 = at<float>(c, 8);
            at<float>(loc, 0xc) = (c8 > g_volume_min) ? c8 + p[0] : p[0] - c8;
            loc[0] = pu[0];
            loc[1] = pu[1];
            at<float>(loc, 0x10) = at<float>(c, 0xc) + p[1];
            loc[2] = at<uint32_t>(c, 0);
            loc[5] = at<uint32_t>(c, 4);
            last = box_sphere_test_549de0(box);
            if (last) last = fn_549ee0(c, loc);
        }
        c = at<uint8_t*>(n, 0x10);
        if (c) {
            const float c8 = at<float>(c, 8);
            at<float>(loc, 0) = (c8 > g_volume_min) ? p[3] - c8 : c8 + p[3];
            loc[1] = pu[1];
            loc[2] = at<uint32_t>(c, 0);
            loc[3] = pu[3];
            at<float>(loc, 0x10) = at<float>(c, 0xc) + p[1];
            loc[5] = at<uint32_t>(c, 4);
            last = box_sphere_test_549de0(box);
            if (last) last = fn_549ee0(c, loc);
        }
        c = at<uint8_t*>(n, 0x18);
        if (c) {
            const float c8 = at<float>(c, 8);
            at<float>(loc, 0xc) = (c8 > g_volume_min) ? c8 + p[0] : p[0] - c8;
            loc[0] = pu[0];
            at<float>(loc, 4) = p[4] - at<float>(c, 0xc);
            loc[4] = pu[4];
            loc[2] = at<uint32_t>(c, 0);
            loc[5] = at<uint32_t>(c, 4);
            last = box_sphere_test_549de0(box);
            if (last) last = fn_549ee0(c, loc);
        }
        c = at<uint8_t*>(n, 0x1c);
        if (c) {
            const float c8 = at<float>(c, 8);
            at<float>(loc, 0) = (c8 > g_volume_min) ? p[3] - c8 : c8 + p[3];
            at<float>(loc, 4) = p[4] - at<float>(c, 0xc);
            loc[3] = pu[3];
            loc[2] = at<uint32_t>(c, 0);
            loc[4] = pu[4];
            loc[5] = at<uint32_t>(c, 4);
            last = box_sphere_test_549de0(box);
            if (last) last = fn_549ee0(c, loc);
        }
        return last;
    }
    uint8_t* c = at<uint8_t*>(n, 0x14);
    if (c) {
        loc[0] = pu[0];
        loc[1] = pu[1];
        loc[2] = at<uint32_t>(c, 0xc);
        at<float>(loc, 0xc) = p[0] + at<float>(g_dat_5c6d74, 0x1db0);
        at<float>(loc, 0x10) = p[1] + at<float>(g_dat_5c6d74, 0x1db0);
        loc[5] = at<uint32_t>(c, 0x10);
        last = box_sphere_test_549de0(box);
        if (last) {
            last = grid_patch_ray_hit_549af0(c);
            if (last) g_dat_5c6d9c = 1;
        }
    }
    c = at<uint8_t*>(n, 0x10);
    if (c) {
        at<float>(loc, 0) = p[3] - at<float>(g_dat_5c6d74, 0x1db0);
        loc[1] = pu[1];
        loc[2] = at<uint32_t>(c, 0xc);
        loc[3] = pu[3];
        at<float>(loc, 0x10) = p[1] + at<float>(g_dat_5c6d74, 0x1db0);
        loc[5] = at<uint32_t>(c, 0x10);
        last = box_sphere_test_549de0(box);
        if (last) {
            last = grid_patch_ray_hit_549af0(c);
            if (last) g_dat_5c6d9c = 1;
        }
    }
    c = at<uint8_t*>(n, 0x18);
    if (c) {
        loc[0] = pu[0];
        at<float>(loc, 4) = p[4] - at<float>(g_dat_5c6d74, 0x1db0);
        loc[2] = at<uint32_t>(c, 0xc);
        at<float>(loc, 0xc) = p[0] + at<float>(g_dat_5c6d74, 0x1db0);
        loc[4] = pu[4];
        loc[5] = at<uint32_t>(c, 0x10);
        last = box_sphere_test_549de0(box);
        if (last) {
            last = grid_patch_ray_hit_549af0(c);
            if (last) g_dat_5c6d9c = 1;
        }
    }
    c = at<uint8_t*>(n, 0x1c);
    if (c) {
        at<float>(loc, 0) = p[3] - at<float>(g_dat_5c6d74, 0x1db0);
        at<float>(loc, 4) = p[4] - at<float>(g_dat_5c6d74, 0x1db0);
        loc[2] = at<uint32_t>(c, 0xc);
        loc[3] = pu[3];
        loc[4] = pu[4];
        loc[5] = at<uint32_t>(c, 0x10);
        last = box_sphere_test_549de0(box);
        if (last) {
            last = grid_patch_ray_hit_549af0(c);
            if (last) g_dat_5c6d9c = 1;
        }
    }
    return last;
}
RE_HOOK(0x549ee0, fn_549ee0, "83 ec 18 53 8b 5c 24 20");

// ---- Welle 17, Paket 7

namespace {
auto* const matrix_stack_push_mul_53c870 = re::orig<float* __cdecl(uint8_t*, const float*)>(0x53c870);
auto* const matrix_stack_push_mul_rev_53c8a0 = re::orig<float* __cdecl(uint8_t*, const float*)>(0x53c8a0);
auto* const float_stack_mul_push_53c910 = re::orig<float __cdecl(void*, float)>(0x53c910);  // Rückgabe in ST0
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const indexed_float_53c900 = re::orig<float __cdecl(void*)>(0x53c900);
auto* const copy_working_dir_533cd0 = re::orig<int __cdecl()>(0x533cd0);
auto* const set_working_directory = re::orig<void __cdecl(const char*)>(0x533b60);
auto* const workdir_restore = re::orig<void __cdecl()>(0x533d00);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& x7_const_55c5bc = re::global<const float>(0x55c5bc);
// Matrix- und Float-Stapel von 0x541430 (Kette a und Kette b).
uint8_t& g_matrix_stack_5c0118 = re::global<uint8_t>(0x5c0118);
uint8_t& g_float_stack_5c1a1c = re::global<uint8_t>(0x5c1a1c);
uint8_t& g_matrix_stack_5be678 = re::global<uint8_t>(0x5be678);
uint8_t& g_float_stack_5bff7c = re::global<uint8_t>(0x5bff7c);
// Gelände von 0x544720.
uint8_t& g_dat_836700 = re::global<uint8_t>(0x836700);
uint8_t& g_dat_860a00 = re::global<uint8_t>(0x860a00);
void*& g_dat_860a18 = re::global<void*>(0x860a18);
uint32_t& g_dat_862788 = re::global<uint32_t>(0x862788);
float& g_dat_86278c = re::global<float>(0x86278c);
float& g_dat_862790 = re::global<float>(0x862790);
uint32_t& g_dat_86279c = re::global<uint32_t>(0x86279c);
uint32_t& g_dat_8627a0 = re::global<uint32_t>(0x8627a0);
uint32_t& g_dat_8627a4 = re::global<uint32_t>(0x8627a4);
float& g_dat_8627a8 = re::global<float>(0x8627a8);
float& g_dat_8627ac = re::global<float>(0x8627ac);
float& g_dat_8627b0 = re::global<float>(0x8627b0);
float& g_dat_8627b4 = re::global<float>(0x8627b4);
float& g_dat_8627b8 = re::global<float>(0x8627b8);
float& g_dat_8627bc = re::global<float>(0x8627bc);
float& g_dat_8627c0 = re::global<float>(0x8627c0);
float& g_dat_8627c4 = re::global<float>(0x8627c4);
uint32_t& g_dat_8627c8 = re::global<uint32_t>(0x8627c8);
uint32_t& g_dat_8627d4 = re::global<uint32_t>(0x8627d4);
uint8_t*& g_dat_8627d8 = re::global<uint8_t*>(0x8627d8);
uint8_t& g_dat_8627fc = re::global<uint8_t>(0x8627fc);

using BoneCb_w177 = int(__cdecl*)(uint8_t*, uint8_t*, int, int);

uint8_t* bone_table_w177(uint8_t* obj) {
    return at<uint8_t*>(at<uint8_t*>(g_spw_types, at<int>(obj, 0x14) * 0x60 + 0x28), 0xc);
}

// Eine Kette von 0x541430: obj, obj+0xa4, ...; im ersten Objekt ab Gelenk first, in den folgenden ab idx. Je Gelenk
// (Liste über +0x3c) Matrix und Skalierung auf die Stapel legen; Sprung (+0x40) setzt idx und geht zum nächsten Objekt.
void bone_chain_push_w177(uint8_t* obj, int first, int& idx, uint8_t* mstack, uint8_t* fstack, bool rev) {
    int look = first;
    bool head = true;
    for (;;) {
        uint8_t* const types = bone_table_w177(obj);
        uint8_t* node = nullptr;
        if (look != -1) {
            node = at<uint8_t*>(obj, 0xe4) + at<int>(types, look * 0x7c + 4) * 0x4c;
            if (!head && look == 0) memcpy(node + 0x1c, obj + 0x18, 32);
        }
        for (; node; node = at<uint8_t*>(node, 0x3c)) {
            if (at<int>(node, 0) == 0) memcpy(node + 0x1c, obj + 0x18, 32);
            if ((at<uint32_t>(obj, 0xc) & 0x100000) &&
                (at<uint8_t>(bone_table_w177(obj), at<int>(node, 0) * 0x7c + 0x28) & 2) && at<int>(node, 0x40) != -1) {
                idx = at<int>(node, 0x40);
                break;
            }
            const BoneCb_w177 cb = at<BoneCb_w177>(node, 0x14);
            if (cb) cb(obj, node, 0, 0);
            alignas(4) float buf[8];
            float q[4];
            float mat[16];
            const float* src = reinterpret_cast<const float*>(node + 0x1c);
            if (at<int>(obj, 0x110) == at<int>(types, at<int>(node, 0) * 0x7c + 4)) {
                memcpy(buf, node + 0x1c, 32);
                euler_xz_to_quat_53d0e0(reinterpret_cast<const float*>(obj + 0x114), q);
                quat_mul_53cef0(q, reinterpret_cast<const float*>(node + 0x28), &buf[3]);
                src = buf;
            }
            pos_quat_to_matrix4_53f580(src, mat);
            const float scale = src[7];
            if (rev)
                matrix_stack_push_mul_rev_53c8a0(mstack, mat);
            else
                matrix_stack_push_mul_53c870(mstack, mat);
            float_stack_mul_push_53c910(fstack, scale);
        }
        obj = at<uint8_t*>(obj, 0xa4);
        if (!obj) return;
        look = idx;
        head = false;
    }
}
}  // namespace

// Matrix vom Gelenk idx_a des Objekts obj_a bis zur Wurzel (Stapel 0x5c0118/0x5c1a1c, rückwärts multipliziert) und vom
// Gelenk idx_b des Objekts obj_b (Stapel 0x5be678/0x5bff7c) aufbauen und beide Stapelspitzen nach out multiplizieren;
// bei scale_out das Produkt der beiden Skalierungen dorthin. Wie im Original nutzt die Kette b für Elternobjekte den
// fortgeschriebenen Index der Kette a (Stapelplatz von idx_a). Rückgabe 0, wenn beide Objekte 0 sind, sonst 1.
// FUNCTION: STTA 0x541430
int __cdecl fn_541430(void* obj_a, uint32_t idx_a, int obj_b, int idx_b, int out, int scale_out) {
    if (!obj_a && !obj_b) return 0;
    matrix_stack_reset_53c850(&g_matrix_stack_5c0118);
    field190_reset_53c940(&g_float_stack_5c1a1c);
    matrix_stack_reset_53c850(&g_matrix_stack_5be678);
    field190_reset_53c940(&g_float_stack_5bff7c);
    int idx = static_cast<int>(idx_a);
    if (obj_a)
        bone_chain_push_w177(static_cast<uint8_t*>(obj_a), idx, idx, &g_matrix_stack_5c0118, &g_float_stack_5c1a1c,
                             true);
    if (obj_b)
        bone_chain_push_w177(reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(obj_b)), idx_b, idx,
                             &g_matrix_stack_5be678, &g_float_stack_5bff7c, false);
    const float* const top_a = static_cast<const float*>(stack_top_53c8f0(&g_matrix_stack_5c0118));
    const float* const top_b = static_cast<const float*>(stack_top_53c8f0(&g_matrix_stack_5be678));
    matrix4_multiply_53c6c0(top_b, top_a, reinterpret_cast<float*>(static_cast<uintptr_t>(out)));
    if (scale_out) {
        const float sb = indexed_float_53c900(&g_float_stack_5bff7c);
        const float sa = indexed_float_53c900(&g_float_stack_5c1a1c);
        *reinterpret_cast<float*>(static_cast<uintptr_t>(scale_out)) = sa * sb;
    }
    return 1;
}
RE_HOOK(0x541430, fn_541430, "83 ec 7c 33 c0 53");

// Gelände aus der Beschreibung desc anlegen (Block 0x860a00): Speicher 0x836700 und 0x860a00 leeren, Pool und Liste
// 0x8627fc zurücksetzen, Maße desc+4/+8 und Skalen (desc+0xc, +0x10..+0x18 mal 0x55c31c) in die Globals
// 0x862788..0x8627d8, Gitter (4 * Maß + 1 Punkte je Richtung) mit je 16 Byte im Haupt-Heap: Höhe desc+0x1c[k] mal
// 0x55c31c, Farbe aus rgb (Bildgröße w x h, am Rand begrenzt, ohne rgb 0xff6d6f65), Byte 8 = 0xa0 an jedem vierten
// Punkt (und versetzt), Byte 9 = 0xff am Rand, innen aus dem Randabstand (höchstens 0x55c3ec, mindestens 1, ganz innen
// 0). Zweiter Block (24 Byte je Kante). Dann mit Arbeitsverzeichnis dir 0x543bd0, danach 0x542e30, 0x543140, 0x543c70
// und 0x543e20 für jede Zelle (0x74 Byte ab 0x8627d8, +0x58 = 0). Rückgabe: 0x860a00.
// FUNCTION: STTA 0x544720
void* __cdecl fn_544720(uint8_t* desc, uint32_t arg2, const char* dir, const uint8_t* rgb, uint32_t w, uint32_t h) {
    fill_bytes_backward_5455a0(&g_dat_836700, 0, 0x2a300);
    fill_bytes_backward_5455a0(&g_dat_836700, 0, 0x2a300);
    fill_bytes_backward_5455a0(&g_dat_860a00, 0, 0x1e04);
    g_pool_count_5d2900 = 0;
    list_init(&g_dat_8627fc);
    g_dat_862788 = arg2;
    g_dat_8627d8 = &g_cells_5d2b80;
    const uint32_t dim_x = at<uint32_t>(desc, 4);
    g_dim_862794 = dim_x;
    const uint32_t dim_y = at<uint32_t>(desc, 8);
    g_dim_862798 = dim_y;
    g_dat_8627a8 = static_cast<float>(at<uint32_t>(desc, 0xc)) * g_float_55c31c;
    g_dat_8627ac = g_float_one / g_dat_8627a8;
    g_dat_8627b0 = g_dat_8627a8 * g_float_55c3b0;
    g_dat_8627b4 = g_float_one / g_dat_8627b0;
    g_dat_8627b8 = g_dat_8627b0 * x7_const_55c308;
    g_dat_8627bc = static_cast<float>(at<int>(desc, 0x10)) * g_float_55c31c;
    g_dat_8627c0 = static_cast<float>(at<int>(desc, 0x14)) * g_float_55c31c;
    g_dat_8627c4 = static_cast<float>(at<int>(desc, 0x18)) * g_float_55c31c;
    g_dat_86278c = static_cast<float>(at<uint32_t>(desc, 4)) * g_dat_8627b0 * x7_const_55c308;
    g_dat_862790 = static_cast<float>(at<uint32_t>(desc, 8)) * g_dat_8627b0 * x7_const_55c308;
    g_dat_8627d4 = 0x3b800000u;  // 1/256
    g_dat_8627c8 = at<uint32_t>(desc, 0x20);
    const uint32_t gw = dim_x * 4 + 1;
    const uint32_t gh = dim_y * 4 + 1;
    g_dat_86279c = gw;
    g_dat_8627a0 = gh;
    g_dat_8627a4 = gh * gw;
    re::global<void*>(0x8627cc) = heap_alloc_zero(g_main_heap, static_cast<int>(g_dat_8627a4 << 4));
    re::global<void*>(0x8627d0) =
        heap_alloc_zero(g_main_heap, static_cast<int>((g_dat_86279c * 3 * 8 - 0x18) * (g_dat_8627a0 - 1)));
    const float* const heights = at<const float*>(desc, 0x1c);
    uint32_t k = 0;
    for (uint32_t y = 0; y < g_dat_8627a0; ++y) {
        const uint32_t ym = y & 3;
        for (uint32_t x = 0; x < g_dat_86279c; ++x, ++k) {
            uint8_t* const c = static_cast<uint8_t*>(re::global<void*>(0x8627cc)) + k * 16;
            const uint32_t cx = x < w - 1 ? x : w - 1;
            const uint32_t cy = y < h - 1 ? y : h - 1;
            const uint32_t ci = (cy * w + cx) * 3;
            at<float>(c, 0) = heights[k] * g_float_55c31c;
            at<uint32_t>(c, 4) = 0;
            if (rgb)
                at<uint32_t>(c, 0xc) = 0xff000000u | (static_cast<uint32_t>(rgb[ci]) << 16) |
                                       (static_cast<uint32_t>(rgb[ci + 1]) << 8) | rgb[ci + 2];
            else
                at<uint32_t>(c, 0xc) = 0xff6d6f65u;
            const uint32_t xm = x & 3;
            at<uint8_t>(c, 8) = ((xm == 0 && ym == 0) || (xm == 2 && ym == 2)) ? 0xa0 : 0;
            if (y == 0 || y == g_dat_8627a0 - 1 || x == 0 || x == g_dat_86279c - 1)
                at<uint8_t>(c, 9) = 0xff;
            else
                at<uint8_t>(c, 9) = 0;
            if (at<uint8_t>(c, 9) != 0) continue;
            // Abstand zu den vier Rändern (Vergleiche wie im Original, NaN kommt bei ganzen Zahlen nicht vor).
            float fx = static_cast<float>(x);
            float rx = static_cast<float>(g_dat_86279c - 1 - x);
            float fy = static_cast<float>(y);
            float ry = static_cast<float>(g_dat_8627a0 - 1 - y);
            if (fx < g_volume_min) fx = -fx;
            if (rx < g_volume_min) rx = -rx;
            if (fy < g_volume_min) fy = -fy;
            if (ry < g_volume_min) ry = -ry;
            float m1 = fx < rx ? fx : rx;
            float m2 = fy < ry ? fy : ry;
            if (!(m1 < g_float_55c3ec)) m1 = 10.0f;
            if (!(m2 < g_float_55c3ec)) m2 = g_float_55c3ec;
            if (m1 == g_float_55c3ec && m2 == g_float_55c3ec) continue;
            const float d = m2 < m1 ? m2 : m1;
            at<uint8_t>(c, 9) =
                static_cast<uint8_t>(static_cast<int64_t>((g_float_one - d * x7_const_55c5bc) * g_volume_scale));
            if (at<uint8_t>(c, 9) == 0) at<uint8_t>(c, 9) = 1;
        }
    }
    copy_working_dir_533cd0();
    set_working_directory(dir);
    g_dat_860a18 = grid_downsample_until_1x1_543bd0(static_cast<int>(reinterpret_cast<uintptr_t>(&g_dat_860a00)));
    workdir_restore();
    grid_build_neighbors_542e30(&g_dat_860a00);
    terrain_roughness_543140(&g_dat_860a00);
    grid_tables_init_543c70(&g_dat_860a00);
    for (uint32_t i = 0; i < g_dim_862798 * g_dim_862794; ++i) {
        uint8_t* const cell = g_dat_8627d8 + i * 0x74;
        grid_min_max_543e20(&g_dat_860a00, cell);
        at<int>(cell, 0x58) = 0;
    }
    return &g_dat_860a00;
}
RE_HOOK(0x544720, fn_544720, "83 ec 3c 53 55 56 57 33 db");

// ---- Paket w19_4: große Funktionen aus 0x540000 bis 0x54ffff ----
namespace {
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const basis_orthonormal_check_53d470 = re::orig<int __cdecl(const float*)>(0x53d470);
auto* const field10_or_zero_54ce10 = re::orig<int __cdecl(void*)>(0x54ce10);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
using TexLoadFn = int(__cdecl*)(const char*);
TexLoadFn& g_dat_5c6c08 = re::global<TexLoadFn>(0x5c6c08);

float bits_to_float_w194(uint32_t u) {
    float f;
    std::memcpy(&f, &u, 4);
    return f;
}

// (a * b) * c in x87, Ergebnis ungerundet in ST0 (eine Rundung beim Speichern).
__declspec(naked) float __cdecl x87_mul2_w194(float /*a*/, float /*b*/, float /*c*/) {
    __asm {
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        fmul dword ptr [esp + 0xc]
        ret
    }
}

// Wie im Original (0x5482db): out[i] = (mx[i] + mn[i]) * 0x55c308 für i < 3, out[3] = größte Ausdehnung mx[i] - mn[i]
// (erste ungerundet, die beiden anderen als float verglichen, kleiner oder NaN übernimmt) mal 0x55c308.
__declspec(naked) void __cdecl x87_bounds_w194(const float* /*mx*/, const float* /*mn*/, float* /*out*/) {
    __asm {
        push esi
        push edi
        push ebx
        mov esi, [esp + 0x10]
        mov edi, [esp + 0x14]
        mov edx, [esp + 0x18]
        mov ebx, 0x55c308
        fld dword ptr [esi]
        fadd dword ptr [edi]
        fmul dword ptr [ebx]
        fstp dword ptr [edx]
        fld dword ptr [esi + 4]
        fadd dword ptr [edi + 4]
        fmul dword ptr [ebx]
        fstp dword ptr [edx + 4]
        fld dword ptr [esi + 8]
        fadd dword ptr [edi + 8]
        fmul dword ptr [ebx]
        fstp dword ptr [edx + 8]
        sub esp, 4
        fld dword ptr [esi]
        fsub dword ptr [edi]
        fld dword ptr [esi + 4]
        fsub dword ptr [edi + 4]
        fstp dword ptr [esp]
        fcom dword ptr [esp]
        fnstsw ax
        test ah, 1
        jz keep1
        fstp st(0)
        fld dword ptr [esp]
    keep1:
        fld dword ptr [esi + 8]
        fsub dword ptr [edi + 8]
        fstp dword ptr [esp]
        fcom dword ptr [esp]
        fnstsw ax
        test ah, 1
        jz keep2
        fstp st(0)
        fld dword ptr [esp]
    keep2:
        fmul dword ptr [ebx]
        fstp dword ptr [edx + 0xc]
        add esp, 4
        pop ebx
        pop edi
        pop esi
        ret
    }
}

// Eine Zeile (3 Floats) wie im Original: ((m0*m0 + m1*m1) + m2*m2) in x87, als float an sqrt_guarded_53c9f0, Ergebnis
// ungerundet gegen *mx (größer und geordnet: *mx = Wert) und *mn (*mn gleich g_volume_min oder NaN, sonst Wert kleiner
// oder NaN: *mn = Wert).
__declspec(naked) void __cdecl x87_axis_minmax_w194(const float* /*row*/, float* /*mx*/, float* /*mn*/) {
    __asm {
        mov ecx, [esp + 4]
        fld dword ptr [ecx + 4]
        fld dword ptr [ecx + 8]
        fld dword ptr [ecx]
        fld st(0)
        fmul st, st(1)
        fld st(3)
        fmul st, st(4)
        push ecx
        faddp st(1), st
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        add esp, 4
        mov ecx, [esp + 8]
        fcom dword ptr [ecx]
        fnstsw ax
        test ah, 0x41
        jnz skip_max
        fst dword ptr [ecx]
    skip_max:
        mov ecx, [esp + 0xc]
        fld dword ptr [ecx]
        mov eax, 0x55c324
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x40
        jz not_zero
        fstp dword ptr [ecx]
        ret
    not_zero:
        fcom dword ptr [ecx]
        fnstsw ax
        test ah, 1
        jz drop
        fstp dword ptr [ecx]
        ret
    drop:
        fstp st(0)
        ret
    }
}

// Wie im Original: d = mn - mx in x87, Betrag über den Vergleich mit dem float -d, dann gegen 0x55c33c. 1, wenn größer.
__declspec(naked) int __cdecl x87_spread_over_w194(float /*mn*/, float /*mx*/) {
    __asm {
        fld dword ptr [esp + 4]
        fsub dword ptr [esp + 8]
        fld st(0)
        fchs
        fstp dword ptr [esp + 4]
        fcom dword ptr [esp + 4]
        fnstsw ax
        test ah, 0x41
        jz keep
        fstp st(0)
        fld dword ptr [esp + 4]
    keep:
        mov eax, 0x55c33c
        fcomp dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz not_over
        mov eax, 1
        ret
    not_over:
        xor eax, eax
        ret
    }
}
}  // namespace

// Lädt aus der POW-Datei f die Feature-Daten: je Kette 0x5ad640 die Modelle (0x5ad638, Eintrag in der Tabelle 0x869d5c
// über list_e4_find_slot_546140, neu mit Namen, Maßen mal 0x55c31c und Liste p2+0xe4, Daten über
// model_data_load_546210) und die Instanzen (0x5ad630, 0xd0 Byte mit zwei Matrizen, Achsenlängen-Prüfung,
// Textur-Indextabellen) in die Liste +0x68 des Modells; danach die Texturtabelle (0x5ad518/0x5ad510, 0x128 Byte je
// Eintrag) und für alle belegten Modelle der Liste die Texturen über (p3+0x74)->8 +0x7c laden. Rückgabe 1, bei Fehlern
// 0. Die Felder [ESP+0x1c] (Datensatz, dann Anzahl) und [ESP+0x34] (Ladeergebnis) des Originals sind hier mit 0
// vorbelegt, im Original ohne Vorbelegung ([ESP+0x1c] ohne f gelesen).
// FUNCTION: STTA 0x546480
int __cdecl fn_546480(uint8_t* f, uint8_t* p2, uint8_t* p3) {
    uint32_t idx = 0;
    uint8_t* arr = nullptr;
    uint32_t count = 0;
    uint32_t s1c = 0;
    int out = 0;  // [ESP+0x34], bleibt zwischen den Ladeaufrufen stehen
    if (!p3) return 0;
    uint8_t* const o74 = at<uint8_t*>(p3, 0x74);
    if (!o74) return 0;
    uint8_t* const iface = at<uint8_t*>(o74, 8);
    if (!iface) return 0;
    auto rec = [&]() { return static_cast<uint8_t*>(g_records_869d5c) + idx * 0x70; };
    const int fi = static_cast<int>(reinterpret_cast<uintptr_t>(f));
    if (f) {
        uint8_t* outer =
            reinterpret_cast<uint8_t*>(chain_114_find_by_key_54cc00(f, reinterpret_cast<const void*>(0x5ad640)));
        if (!outer) return 0;
        do {
            uint8_t* e = reinterpret_cast<uint8_t*>(
                chain_find_by_key_54cc50(fi, outer, reinterpret_cast<const void*>(0x5ad638)));
            while (e) {
                uint8_t* const r =
                    reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(pow_chunk_load_data_checked_548da0(f, e)));
                if (r) {
                    if (!list_e4_find_slot_546140(p2, reinterpret_cast<const char*>(r), &idx)) {
                        if (idx >= 0x1f4) return 0;
                        strncpy_nullsafe_545400(reinterpret_cast<char*>(rec() + 8), reinterpret_cast<const char*>(r),
                                                0x14);
                        strncpy_nullsafe_545400(reinterpret_cast<char*>(rec() + 0x1c),
                                                reinterpret_cast<const char*>(r + 0x14), 0x14);
                        at<uint32_t>(rec(), 0x30) = at<uint32_t>(r, 0x28);
                        at<uint32_t>(rec(), 0x34) = at<uint32_t>(r, 0x2c);
                        at<uint32_t>(rec(), 0x38) = at<uint32_t>(r, 0x34);
                        at<uint32_t>(rec(), 0x3c) = 1;
                        strncpy_nullsafe_545400(reinterpret_cast<char*>(rec() + 0x44),
                                                reinterpret_cast<const char*>(r + 0x3c), 0x10);
                        at<float>(rec(), 0x54) = at<float>(r, 0x70) * g_float_55c31c;
                        at<float>(rec(), 0x58) = at<float>(r, 0x74) * g_float_55c31c;
                        at<float>(rec(), 0x5c) = at<float>(r, 0x78) * g_float_55c31c;
                        at<float>(rec(), 0x60) = at<float>(r, 0x7c) * g_float_55c31c;
                        at<void*>(rec(), 0x64) = heap_alloc_zero(g_heap_869f10_w7, at<int>(rec(), 0x34) * 0x38);
                        if (!at<void*>(rec(), 0x64)) return 0;
                        list_init(rec() + 0x68);
                        list_push_back(p2 + 0xe4, rec());
                    }
                    uint8_t* const dst = at<uint8_t*>(rec(), 0x64) + at<int>(r, 0x30) * 0x38;
                    if (!model_data_load_546210(reinterpret_cast<uint32_t*>(dst), r)) return 0;
                }
                e = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(field14_or_zero_54ccc0(f, e)));
            }
            e = reinterpret_cast<uint8_t*>(
                chain_find_by_key_54cc50(fi, outer, reinterpret_cast<const void*>(0x5ad630)));
            while (e) {
                s1c = pow_chunk_load_data_checked_548da0(f, e);
                uint8_t* const r = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(s1c));
                if (r) {
                    uint8_t* const b = static_cast<uint8_t*>(heap_alloc_zero(g_heap_869f10_w7, 0xd0));
                    if (!b) return 0;
                    memcpy_backward_545550(b + 8, r, 0x14);
                    at<uint32_t>(b, 0x1c) = at<uint32_t>(r, 0x30);
                    std::memcpy(b + 0x2c, r + 0x34, 0x40);
                    at<float>(b, 0x5c) = at<float>(b, 0x5c) * g_float_55c31c;
                    at<float>(b, 0x60) = at<float>(b, 0x60) * g_float_55c31c;
                    at<float>(b, 0x64) = at<float>(b, 0x64) * g_float_55c31c;
                    std::memcpy(b + 0x6c, r + 0x74, 0x40);
                    at<float>(b, 0x9c) = at<float>(b, 0x9c) * g_float_55c31c;
                    at<float>(b, 0xa0) = at<float>(b, 0xa0) * g_float_55c31c;
                    at<float>(b, 0xa4) = at<float>(b, 0xa4) * g_float_55c31c;
                    at<uint8_t*>(b, 0xb4) = rec();
                    float mx = 0.0f;
                    float mn = 0.0f;
                    for (int k = 0; k < 3; ++k) {
                        x87_axis_minmax_w194(reinterpret_cast<const float*>(b + 0x2c + k * 0x10), &mx, &mn);
                    }
                    if (x87_spread_over_w194(mn, mx)) {
                        uint8_t* const m = at<uint8_t*>(b, 0xb4);
                        bt_message(reinterpret_cast<const char*>(0x5ad5e0), m + 8, m + 0x1c,
                                   static_cast<double>(at<float>(b, 0x5c)), static_cast<double>(at<float>(b, 0x60)),
                                   static_cast<double>(at<float>(b, 0x64)));
                    }
                    if (!(mx < g_volume_min) && !(mx > g_volume_min)) {  // gleich oder NaN
                        at<uint32_t>(b, 0xac) = 0x3f800000;
                        at<uint32_t>(b, 0xb0) = 0x3f800000;
                    } else {
                        const float inv = g_float_one / mx;
                        at<float>(b, 0xac) = mx;
                        at<float>(b, 0xb0) = inv;
                    }
                    if (!basis_orthonormal_check_53d470(reinterpret_cast<const float*>(b + 0x2c))) {
                        bt_message(reinterpret_cast<const char*>(0x5ad57c), b + 8, at<uint32_t>(b, 0x1c));
                    }
                    at<uint32_t>(b, 0xb8) = 0;
                    uint8_t* src = r + 0xb4;
                    list_init(b + 0xbc);
                    at<void*>(b, 0xc4) = heap_alloc_zero(g_heap_869f10_w7, at<int>(r, 0x2c) * 4);
                    if (!at<void*>(b, 0xc4)) return 0;
                    for (uint32_t k = 0; k < at<uint32_t>(r, 0x2c); ++k) {
                        const int n1 = at<int>(at<uint8_t*>(rec(), 0x64) + k * 0x38, 4);
                        at<void**>(b, 0xc4)[k] = heap_alloc_zero(g_heap_869f10_w7, n1 * 4);
                        void* const d = at<void**>(b, 0xc4)[k];
                        if (!d) return 0;
                        memcpy_backward_545550(static_cast<uint8_t*>(d), src,
                                               at<int>(at<uint8_t*>(rec(), 0x64) + k * 0x38, 4) * 4);
                        src += at<int>(at<uint8_t*>(rec(), 0x64) + k * 0x38, 4) * 4;
                    }
                    list_push_back(rec() + 0x68, b);
                    ++count;
                }
                e = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(field14_or_zero_54ccc0(f, e)));
            }
            outer = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(field1c_or_zero_54cc40(f, outer)));
        } while (outer);
        if (!count) return 0;
        uint8_t* const c =
            reinterpret_cast<uint8_t*>(chain_114_find_by_key_54cc00(f, reinterpret_cast<const void*>(0x5ad518)));
        if (c) {
            s1c = static_cast<uint32_t>(field10_or_zero_54ce10(c));
            if (!s1c) return 0;
            arr = static_cast<uint8_t*>(heap_alloc_zero(g_heap_869f10_w7, static_cast<int>(s1c * 0x128)));
            if (!arr) return 0;
            count = 0;
            uint8_t* d = arr + 0x108;
            for (uint8_t* e = reinterpret_cast<uint8_t*>(
                     chain_find_by_key_54cc50(fi, c, reinterpret_cast<const void*>(0x5ad510)));
                 e; e = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(field14_or_zero_54ccc0(f, e)))) {
                uint8_t* const r =
                    reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(pow_chunk_load_data_checked_548da0(f, e)));
                if (!r) continue;
                if (count >= s1c) return 0;
                at<uint32_t>(d, -0x108) = at<uint32_t>(r, 0);
                memcpy_backward_545550(d - 0x104, r + 4, 0x104);
                memcpy_backward_545550(d, r + 0x44, 0x18);
                const uint32_t n = at<uint32_t>(r, 0x5c);
                at<uint32_t>(d, 0x18) = n;
                if (n) {
                    void* const m = heap_alloc_zero(g_heap_869f10_w7, static_cast<int>(n * 0x108));
                    at<void*>(d, 0x1c) = m;
                    if (!m) return 0;
                    memcpy_backward_545550(static_cast<uint8_t*>(m), r + 0x60, 0x108);
                } else {
                    at<void*>(d, 0x1c) = nullptr;
                }
                ++count;
                d += 0x128;
            }
        }
    }
    uint8_t* const list = p2 + 0xe4;
    for (uint8_t* n = static_cast<uint8_t*>(list_first(list)); n; n = static_cast<uint8_t*>(list_next(list, n))) {
        if (!(at<uint8_t>(n, 0x3c) & 1)) continue;
        for (uint32_t j = 0; j < at<uint32_t>(n, 0x34); ++j) {
            for (uint32_t m = 0; m < at<uint32_t>(at<uint8_t*>(n, 0x64) + j * 0x38, 8); ++m) {
                int* const slot =
                    reinterpret_cast<int*>(at<uint8_t*>(at<uint8_t*>(n, 0x64) + j * 0x38, 0x2c) + m * 0x24);
                const int k = *slot;
                if (k == -1) {
                    *slot = 0;
                    continue;
                }
                uint8_t* const tex = at<uint8_t*>(arr, k * 0x128 + 0x124);
                if (!tex) {
                    *slot = 0;
                    continue;
                }
                const uint32_t cnt = at<uint32_t>(arr, k * 0x128 + 0x120);
                uint32_t i = 0;
                while (i < cnt && at<int>(tex, static_cast<int>(i * 0x108)) != 1) ++i;
                if (i >= cnt) i = 0;
                char* const path = working_dir_copy_533c60(nullptr, reinterpret_cast<const char*>(f),
                                                           reinterpret_cast<const char*>(tex + i * 0x108 + 4));
                at<int(__cdecl*)(void*, char*, int*, int)>(iface, 0x7c)(p3, path, &out, 1);
                at<int>(at<uint8_t*>(at<uint8_t*>(n, 0x64) + j * 0x38, 0x2c), static_cast<int>(m * 0x24)) = out;
            }
        }
    }
    for (uint32_t i = 0; i < s1c; ++i) heap_free(at<void*>(arr, static_cast<int>(i * 0x128 + 0x124)));
    if (arr) heap_free(arr);
    return 1;
}
RE_HOOK(0x546480, fn_546480, "55 8b ec 83 e4 f8 83 ec 2c");

// Lädt die Knochen-Knoten der Art a1 aus der POW-Datei f (Aufrufer spw_type_load_bones_5487d0): Texturtabelle
// (0x5ad518/0x5ad510, 0x128 Byte je Eintrag), dann je Gruppe i < a1+0x20 (a1+0x28, 0x10 Byte je Gruppe) die Datensätze
// der Kette a3/0x5ad6f8 mit Gruppe i als Baum (Eltern +0x20), abgeflacht in die Knoten (0x7c Byte, sortiert mit
// 0x54e534 und 0x547610), Eltern- und Bruderzeiger, je Knoten Eckpunkte (0x24 Byte, Position mal a5 mal 0x55c31c,
// Normale normalisiert), Mitte und Ausdehnung, Flächen mit Textur über (a4+0x74)->8 +0x7c oder den Rückruf 0x5c6c08.
// Rückgabe 1, bei Fehlern 0. Die Stapelwerte [ESP+0x10], [ESP+0x18] und [ESP+0x2c] des Originals sind hier mit 0
// vorbelegt (im Original ohne f oder ohne Kette 0x5ad518 uninitialisiert). Typen wie die vorhandenen Aufrufer: a4
// Zeiger, a5 float-Bits.
// FUNCTION: STTA 0x547d30
int __cdecl fn_547d30(void* a1v, void* a2v, void* a3, uint32_t a4, uint32_t a5bits) {
    uint8_t* const a1 = static_cast<uint8_t*>(a1v);
    uint8_t* const f = static_cast<uint8_t*>(a2v);
    uint8_t* const owner = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(a4));
    const float a5 = bits_to_float_w194(a5bits);
    const int fi = static_cast<int>(reinterpret_cast<uintptr_t>(f));
    uint32_t cnt = 0;
    uint8_t* arr = nullptr;
    int out = 0;
    if (f) {
        uint8_t* const iface = owner ? at<uint8_t*>(at<uint8_t*>(owner, 0x74), 8) : nullptr;
        uint8_t* const c =
            reinterpret_cast<uint8_t*>(chain_114_find_by_key_54cc00(f, reinterpret_cast<const void*>(0x5ad518)));
        if (c) {
            cnt = static_cast<uint32_t>(field10_or_zero_54ce10(c));
            if (!cnt) return 0;
            arr = static_cast<uint8_t*>(heap_alloc_zero(g_heap_869f10_w7, static_cast<int>(cnt * 0x128)));
            if (!arr) return 0;
            uint32_t idx = 0;
            uint8_t* d = arr + 0x108;
            for (uint8_t* e = reinterpret_cast<uint8_t*>(
                     chain_find_by_key_54cc50(fi, c, reinterpret_cast<const void*>(0x5ad510)));
                 e; e = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(field14_or_zero_54ccc0(f, e)))) {
                uint8_t* const r =
                    reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(pow_chunk_load_data_checked_548da0(f, e)));
                if (!r) continue;
                if (idx >= cnt) return 0;
                at<uint32_t>(d, -0x108) = at<uint32_t>(r, 0);
                memcpy_backward_545550(d - 0x104, r + 4, 0x104);
                memcpy_backward_545550(d, r + 0x44, 0x18);
                const uint32_t n = at<uint32_t>(r, 0x5c);
                at<uint32_t>(d, 0x18) = n;
                if (n) {
                    void* const m = heap_alloc_zero(g_heap_869f10_w7, static_cast<int>(n * 0x108));
                    at<void*>(d, 0x1c) = m;
                    if (!m) return 0;
                    memcpy_backward_545550(static_cast<uint8_t*>(m), r + 0x60, 0x108);
                } else {
                    at<void*>(d, 0x1c) = nullptr;
                }
                ++idx;
                d += 0x128;
            }
        }
        for (uint32_t i = 0; i < at<uint32_t>(a1, 0x20); ++i) {
            const int off = static_cast<int>(i * 0x10);
            uint32_t list[4];
            list_init(list);
            for (uint8_t* e = reinterpret_cast<uint8_t*>(
                     chain_find_by_key_54cc50(fi, static_cast<uint8_t*>(a3), reinterpret_cast<const void*>(0x5ad6f8)));
                 e; e = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(field14_or_zero_54ccc0(f, e)))) {
                uint8_t* const r =
                    reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(pow_chunk_load_data_checked_548da0(f, e)));
                if (at<uint32_t>(r, 4) != i) continue;
                uint8_t* const it = static_cast<uint8_t*>(heap_alloc(g_dat_869d48, 0x20));
                if (!it) return 0;
                at<uint8_t*>(it, 0x10) = r;
                at<uint32_t>(it, 0x18) = at<uint32_t>(r, 0x20);
                at<uint32_t>(it, 0x14) = at<uint32_t>(r, 0);
                at<uint32_t>(it, 0x1c) = 0;
                at<uint32_t>(it, 8) = 0;
                list_push_front(list, it);
            }
            // Baum: Eintrag mit +0x18 == -1 ist die Wurzel (der letzte gewinnt), sonst als erstes Kind (+0x1c, Bruder
            // +8) an den Eintrag mit +0x14 == +0x18 hängen.
            uint8_t* root = nullptr;
            for (uint8_t* n = static_cast<uint8_t*>(list_first(list)); n;
                 n = static_cast<uint8_t*>(list_next(list, n))) {
                if (at<int>(n, 0x18) == -1) {
                    root = n;
                    continue;
                }
                for (uint8_t* q = static_cast<uint8_t*>(list_first(list)); q;
                     q = static_cast<uint8_t*>(list_next(list, q))) {
                    if (at<uint32_t>(q, 0x14) == at<uint32_t>(n, 0x18)) {
                        at<uint32_t>(n, 8) = at<uint32_t>(q, 0x1c);
                        at<uint8_t*>(q, 0x1c) = n;
                        break;
                    }
                }
            }
            int counter = 0;
            tree_flatten_547c60(root, at<uint8_t*>(at<uint8_t*>(a1, 0x28) + off, 0xc), nullptr, &counter);
            uint8_t* const nodes = at<uint8_t*>(at<uint8_t*>(a1, 0x28) + off, 0xc);
            fn_54e534(nodes, at<int>(at<uint8_t*>(a1, 0x28) + off, 0), 0x7c, reinterpret_cast<void*>(0x547610));
            auto ncount = [&]() { return at<uint32_t>(at<uint8_t*>(a1, 0x28) + off, 0); };
            for (uint32_t b = 0; b < ncount(); ++b) {
                uint8_t* const nb = nodes + b * 0x7c;
                for (uint32_t k = 0; k < ncount(); ++k) {
                    if (at<uint32_t>(nb, 0x30) == at<uint32_t>(nodes + k * 0x7c, 8))
                        at<uint8_t*>(nb, 0x24) = nodes + k * 0x7c;
                }
            }
            for (uint32_t b = 0; b < ncount(); ++b) {
                uint8_t* const nb = nodes + b * 0x7c;
                if (at<uint32_t>(nb, 0) == 0) continue;
                const uint32_t total = ncount();
                for (uint32_t k = b + 1; k < total; ++k) {
                    if (at<uint32_t>(nb, 8) == at<uint32_t>(nodes + k * 0x7c, 0x30)) {
                        at<uint8_t*>(nb, 0x20) = nodes + k * 0x7c;
                        break;
                    }
                }
            }
            for (uint8_t* it = static_cast<uint8_t*>(list_first(list)); it;
                 it = static_cast<uint8_t*>(list_next(list, it))) {
                uint8_t* const entry = at<uint8_t*>(a1, 0x28) + off;
                uint32_t ni = 0;
                if (at<uint32_t>(entry, 0)) {
                    uint8_t* q = at<uint8_t*>(entry, 0xc) + 8;
                    const uint32_t key = at<uint32_t>(it, 0x14);
                    while (at<uint32_t>(q, 0) != key) {
                        ++ni;
                        q += 0x7c;
                        if (ni >= at<uint32_t>(entry, 0)) break;
                    }
                }
                uint8_t* const node = at<uint8_t*>(entry, 0xc) + ni * 0x7c;
                const int n1 = at<int>(node, 0x3c) * 4;
                const int n2 = at<int>(node, 0x40) * 8;
                at<void*>(node, 0x64) = heap_alloc_zero(g_dat_869d48, at<int>(node, 0x34) * 0x24);
                void* const faces = heap_alloc_zero(g_dat_869d48, at<int>(node, 0x38) * 0x24);
                at<void*>(node, 0x68) = faces;
                at<float>(node, 0x44) = x87_mul2_w194(a5, at<float>(node, 0x44), g_float_55c31c);
                at<float>(node, 0x48) = x87_mul2_w194(a5, at<float>(node, 0x48), g_float_55c31c);
                at<float>(node, 0x4c) = x87_mul2_w194(a5, at<float>(node, 0x4c), g_float_55c31c);
                if (!at<void*>(node, 0x64) || !faces) {
                    if (at<int>(node, 0x40) != 0 && at<int>(node, 0x3c) != 0) {
                        bt_fatal(reinterpret_cast<const char*>(0x5ad68c),
                                 a1 + 8);  // "Fail to allocate pCurNode->pVert..."
                        return 0;
                    }
                    continue;
                }
                uint8_t* data = at<uint8_t*>(it, 0x10) + 0x5c;
                float mx[3];
                float mn[3];
                for (int a = 0; a < 3; ++a) {
                    mx[a] = bits_to_float_w194(0xe0ad78ec);  // -1e20
                    mn[a] = bits_to_float_w194(0x60ad78ec);  // 1e20
                }
                for (uint32_t k = 0; k < at<uint32_t>(node, 0x34); ++k) {
                    float* const v = reinterpret_cast<float*>(at<uint8_t*>(node, 0x64) + k * 0x24);
                    memcpy_backward_545550(reinterpret_cast<uint8_t*>(v), data, 0x1c);
                    v[0] = x87_mul2_w194(a5, v[0], g_float_55c31c);
                    v[1] = x87_mul2_w194(a5, v[1], g_float_55c31c);
                    v[2] = x87_mul2_w194(a5, v[2], g_float_55c31c);
                    for (int a = 0; a < 3; ++a) {
                        if (v[a] > mx[a]) mx[a] = v[a];
                    }
                    for (int a = 0; a < 3; ++a) {
                        if (!(v[a] >= mn[a])) mn[a] = v[a];
                    }
                    vec3_normalize_53ca50(v + 3);
                    data += 0x1c;
                    memcpy_backward_545550(reinterpret_cast<uint8_t*>(v) + 0x1c, data, n2);
                    data += n2;
                }
                x87_bounds_w194(mx, mn, reinterpret_cast<float*>(node + 0x6c));
                for (uint32_t k = 0; k < at<uint32_t>(node, 0x38); ++k) {
                    memcpy_backward_545550(at<uint8_t*>(node, 0x68) + k * 0x24, data, 0x14);
                    data += 0x14;
                    memcpy_backward_545550(at<uint8_t*>(node, 0x68) + k * 0x24 + 0x14, data, n1);
                    data += n1;
                    uint8_t* const t = at<uint8_t*>(node, 0x68) + k * 0x24;
                    const uint32_t ti = at<uint32_t>(t, 0);
                    if (ti >= cnt) {
                        at<uint32_t>(t, 0) = 0;
                        continue;
                    }
                    uint8_t* const tex = at<uint8_t*>(arr, static_cast<int>(ti * 0x128 + 0x124));
                    if (!tex) {
                        at<uint32_t>(t, 0) = 0;
                        continue;
                    }
                    const uint32_t tc = at<uint32_t>(arr, static_cast<int>(ti * 0x128 + 0x120));
                    uint32_t j = 0;
                    while (j < tc && at<int>(tex, static_cast<int>(j * 0x108)) != 1) ++j;
                    if (j >= tc) j = 0;
                    const char* const name = reinterpret_cast<const char*>(tex + j * 0x108 + 4);
                    if (iface) {
                        char* const path = working_dir_copy_533c60(nullptr, reinterpret_cast<const char*>(f), name);
                        at<int(__cdecl*)(void*, char*, int*, int)>(iface, 0x7c)(owner, path, &out, 1);
                    } else if (g_dat_5c6c08) {
                        out = g_dat_5c6c08(name);
                    }
                    at<int>(at<uint8_t*>(node, 0x68), static_cast<int>(k * 0x24)) = out;
                }
            }
            list_free_all(list);
        }
    }
    for (uint32_t i = 0; i < cnt; ++i) heap_free(at<void*>(arr, static_cast<int>(i * 0x128 + 0x124)));
    if (arr) heap_free(arr);
    return 1;
}
RE_HOOK(0x547d30, fn_547d30, "83 ec 44 53 55 56 57");

// ---- Welle 21, Paket 1: große Funktionen als naked asm 1:1 ----
namespace {
auto* const matrix_transform_vec3_transposed_53d6a0 =
    re::orig<void __cdecl(const float*, const float*, float*)>(0x53d6a0);
}  // namespace

// Vor 0x542e30: füllt die Tabelle 0x5d2920 (600 Byte, 5 x 5 Einträge zu 0x18 Byte, Versätze und Arten je Schrittweite
// 1, 2, 4) und setzt die Ecken; dann je Zelle des Gitters (p+0x1d9c x p+0x1da0, Höhen p+0x1dcc, Raster p+0x1da8) zwei
// Dreiecksnormalen (Diagonale je nach Schachbrettfeld), über vec3_normalize_53ca50 normiert, nach p+0x1dd0 (0x18 Byte
// je Zelle). EAX beim RET: Rest der Schleife wie im Original. Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für
// Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x5427a0
__declspec(naked) int __cdecl grid_build_table_normals_5427a0(void* /*p*/) {
    __asm {
        sub esp, 0xa0
        push ebx
        push ebp
        push esi
        push edi
        xor ebx, ebx
        push 0x258
        push ebx
        push 0x5d2920
        call fill_bytes_backward_5455a0
        mov edx, 0x1
        add esp, 0xc
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x14], 0x2
    L_5427d0:
        mov dword ptr [esp + 0x1c], edx
        and edx, 0xffff
        mov esi, edx
        neg esi
        lea eax, dword ptr [esi + 0x4]
        cmp edx, eax
        jg L_542940
        mov edi, edx
    L_5427eb:
        xor ebp, ebp
        xor ecx, ecx
    L_5427ef:
        lea ebx, dword ptr [edi + ecx*4]
        mov eax, ecx
        add eax, ebx
        xor ebx, ebx
        lea eax, dword ptr [eax + eax*2]
        shl eax, 0x3
        mov word ptr [eax + 0x5d2928], bx
        mov dword ptr [eax + 0x5d2920], ebx
        mov dword ptr [eax + 0x5d2924], esi
        mov word ptr [eax + 0x5d2934], 0x2
        mov dword ptr [eax + 0x5d292c], ebx
        mov dword ptr [eax + 0x5d2930], edx
        lea eax, dword ptr [edi + edi*4]
        add eax, ecx
        mov ecx, dword ptr [esp + 0x14]
        add ebp, ecx
        lea eax, dword ptr [eax + eax*2]
        mov ecx, ebp
        shl eax, 0x3
        and ecx, 0xffff
        mov word ptr [eax + 0x5d2928], 0x3
        mov dword ptr [eax + 0x5d2920], esi
        mov dword ptr [eax + 0x5d2924], ebx
        mov word ptr [eax + 0x5d2934], 0x1
        mov dword ptr [eax + 0x5d292c], edx
        cmp ecx, 0x4
        mov dword ptr [eax + 0x5d2930], ebx
        jle L_5427ef
        mov ecx, dword ptr [esp + 0x24]
        lea eax, dword ptr [esi + 0x4]
        cmp edx, eax
        jg L_542924
        mov dword ptr [esp + 0x18], eax
    L_542881:
        mov ebp, dword ptr [esp + 0x1c]
        mov eax, ecx
        xor eax, ebp
        mov ebp, dword ptr [esp + 0x14]
        and eax, ebp
        test ax, ax
        mov eax, ecx
        jz L_5428d2
        and eax, 0xffff
        lea ebp, dword ptr [edi + eax*4]
        add eax, ebp
        lea eax, dword ptr [eax + eax*2]
        shl eax, 0x3
        mov word ptr [eax + 0x5d2928], 0x1
        mov dword ptr [eax + 0x5d2920], esi
        mov dword ptr [eax + 0x5d2924], esi
        mov word ptr [eax + 0x5d2934], 0x2
        mov dword ptr [eax + 0x5d292c], edx
        mov dword ptr [eax + 0x5d2930], edx
        jmp L_54290a
    L_5428d2:
        and eax, 0xffff
        lea ebp, dword ptr [edi + eax*4]
        add eax, ebp
        lea eax, dword ptr [eax + eax*2]
        shl eax, 0x3
        mov word ptr [eax + 0x5d2928], 0x3
        mov dword ptr [eax + 0x5d2920], esi
        mov dword ptr [eax + 0x5d2924], edx
        mov word ptr [eax + 0x5d2934], bx
        mov dword ptr [eax + 0x5d292c], edx
        mov dword ptr [eax + 0x5d2930], esi
    L_54290a:
        mov ebp, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x18]
        add ecx, ebp
        mov ebp, ecx
        and ebp, 0xffff
        cmp ebp, eax
        jle L_542881
    L_542924:
        mov edi, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x14]
        add edi, ecx
        mov dword ptr [esp + 0x1c], edi
        and edi, 0xffff
        cmp edi, eax
        jle L_5427eb
    L_542940:
        mov eax, dword ptr [esp + 0x14]
        mov edx, eax
        shl eax, 0x1
        cmp dx, 0x5
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x14], eax
        jc L_5427d0
        mov esi, dword ptr [esp + 0xb4]
        mov eax, 0x4
        mov dword ptr ds:[0x5d2a50], ebx
        mov dword ptr ds:[0x5d2a4c], ebx
        mov dword ptr ds:[0x5d2a44], ebx
        mov dword ptr ds:[0x5d2a40], ebx
        mov word ptr ds:[0x5d2a54], ax
        mov word ptr ds:[0x5d2a48], ax
        mov dword ptr ds:[0x5d2930], ebx
        mov dword ptr ds:[0x5d292c], ebx
        mov dword ptr ds:[0x5d2924], ebx
        mov dword ptr ds:[0x5d2920], ebx
        mov word ptr ds:[0x5d2934], ax
        mov word ptr ds:[0x5d2928], ax
        mov dword ptr ds:[0x5d2b70], ebx
        mov dword ptr ds:[0x5d2b6c], ebx
        mov dword ptr ds:[0x5d2b64], ebx
        mov dword ptr ds:[0x5d2b60], ebx
        mov word ptr ds:[0x5d2b74], ax
        mov word ptr ds:[0x5d2b68], ax
        mov dword ptr ds:[0x5d2b10], ebx
        mov dword ptr ds:[0x5d2b0c], ebx
        mov dword ptr ds:[0x5d2b04], ebx
        mov dword ptr ds:[0x5d2b00], ebx
        mov word ptr ds:[0x5d2b14], ax
        mov word ptr ds:[0x5d2b08], ax
        mov dword ptr ds:[0x5d2990], ebx
        mov dword ptr ds:[0x5d298c], ebx
        mov dword ptr ds:[0x5d2984], ebx
        mov dword ptr ds:[0x5d2980], ebx
        mov word ptr ds:[0x5d2994], ax
        mov word ptr ds:[0x5d2988], ax
        mov ecx, dword ptr [esi + 0x1da0]
        xor eax, eax
        xor ebp, ebp
        dec ecx
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x24], ebp
        mov dword ptr [esp + 0x14], ebx
        jz L_542e23
    L_542a37:
        mov edi, dword ptr [esi + 0x1d9c]
        xor edx, edx
        mov dword ptr [esp + 0x1c], edx
        lea ecx, dword ptr [edi - 0x1]
        test ecx, ecx
        jbe L_542e02
        jmp L_542a54
    L_542a50:
        mov edx, dword ptr [esp + 0x1c]
    L_542a54:
        mov cl, al
        xor cl, dl
        test cl, 0x1
        jz L_542b5a
        and edx, 0xffff
        and eax, 0xffff
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0x1dcc]
        mov eax, ebp
        and eax, 0xffff
        fst dword ptr [esp + 0x18]
        fadd dword ptr ds:[0x55c30c]
        lea ebp, dword ptr [eax + 0x1]
        shl ebp, 0x4
        fmul dword ptr [esi + 0x1da8]
        fild dword ptr [esp + 0x20]
        add ebp, ecx
        inc edx
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [esp + 0x20]
        fmul dword ptr [esi + 0x1da8]
        inc edx
        mov dword ptr [esp + 0x28], ebp
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [edi + eax*1]
        mov ebp, dword ptr [ebp]
        fst dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x68]
        fild dword ptr [esp + 0x10]
        lea edi, dword ptr [edx + 0x1]
        mov dword ptr [esp + 0x6c], ebp
        shl edi, 0x4
        fmul dword ptr [esi + 0x1da8]
        shl edx, 0x4
        add edx, ecx
        shl eax, 0x4
        fst dword ptr [esp + 0x10]
        fild dword ptr [esp + 0x20]
        fmul dword ptr [esi + 0x1da8]
        fst dword ptr [esp + 0x74]
        fld dword ptr [edi + ecx*1]
        mov edi, dword ptr [edx]
        mov edx, dword ptr [edx]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esi + 0x1da8]
        mov dword ptr [esp + 0x84], edi
        mov edi, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x38], edi
        mov dword ptr [esp + 0x54], edx
        fst dword ptr [esp + 0x7c]
        fld st(1)
        fstp dword ptr [esp + 0x80]
        fst dword ptr [esp + 0x34]
        fld dword ptr [eax + ecx*1]
        mov eax, dword ptr [esp + 0x10]
        mov ecx, edi
        fstp dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x40], eax
        mov eax, dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [eax]
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x48], ecx
        jmp L_542c4e
    L_542b5a:
        and edx, 0xffff
        and eax, 0xffff
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0x1dcc]
        mov eax, ebp
        and eax, 0xffff
        fmul dword ptr [esi + 0x1da8]
        mov ebp, eax
        shl ebp, 0x4
        add ebp, ecx
        inc edx
        fst dword ptr [esp + 0x18]
        fild dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [esp + 0x20]
        inc edx
        mov dword ptr [esp + 0xa0], ebp
        fmul dword ptr [esi + 0x1da8]
        mov ebp, dword ptr [ebp]
        mov dword ptr [esp + 0x6c], ebp
        fst dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x68]
        fild dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x28], edx
        lea edx, dword ptr [edi + eax*1]
        fmul dword ptr [esi + 0x1da8]
        lea edi, dword ptr [edx + 0x1]
        shl edi, 0x4
        add edi, ecx
        fst dword ptr [esp + 0x10]
        fild dword ptr [esp + 0x28]
        mov ebp, dword ptr [edi]
        shl edx, 0x4
        fmul dword ptr [esi + 0x1da8]
        mov dword ptr [esp + 0x78], ebp
        mov ebp, dword ptr [esp + 0x18]
        inc eax
        mov dword ptr [esp + 0x7c], ebp
        shl eax, 0x4
        fst dword ptr [esp + 0x74]
        fst dword ptr [esp + 0x80]
        fld dword ptr [edx + ecx*1]
        mov edx, ebp
        fstp dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [esp + 0x2c]
        fld dword ptr [eax + ecx*1]
        mov dword ptr [esp + 0x38], edx
        mov edx, dword ptr [esp + 0xa0]
        fstp dword ptr [esp + 0x48]
        mov edx, dword ptr [edx]
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x4c], eax
        fstp dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x40], edx
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x44], edx
        mov dword ptr [esp + 0x54], ecx
    L_542c4e:
        fsub st, st(1)
        lea edx, dword ptr [esp + 0x94]
        push edx
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x6c]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [esp + 0x7c]
        fsub dword ptr [esp + 0x70]
        fstp dword ptr [esp + 0x64]
        fsubr dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x70]
        fld st
        fmul dword ptr [esp + 0x60]
        fld st(2)
        fmul dword ptr [esp + 0x64]
        fsubp st(1), st
        fstp dword ptr [esp + 0x98]
        fld st(2)
        fmul dword ptr [esp + 0x64]
        fxch st(1)
        fmul dword ptr [esp + 0x5c]
        fsubp st(1), st
        fstp dword ptr [esp + 0x9c]
        fmul dword ptr [esp + 0x5c]
        fxch st(1)
        fmul dword ptr [esp + 0x60]
        fsubp st(1), st
        fstp dword ptr [esp + 0xa0]
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x44]
        fsub dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x50]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0x54]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0x58]
        fsub dword ptr [esp + 0x40]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0xac]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0xa8]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x90]
        fstp st
        fld dword ptr [esp + 0xac]
        fmul st, st(2)
        fld dword ptr [esp + 0xa8]
        fmul st, st(2)
        lea eax, dword ptr [esp + 0x8c]
        push eax
        fsubp st(1), st
        fstp dword ptr [esp + 0x98]
        fstp st
        fstp st
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esp + 0x1c]
        mov ebp, dword ptr [esi + 0x1dd0]
        mov eax, ecx
        mov edi, dword ptr [esp + 0x9c]
        and eax, 0xffff
        add esp, 0x8
        fstp st
        lea eax, dword ptr [eax + eax*2]
        shl eax, 0x3
        mov edx, eax
        add edx, ebp
        mov ebp, dword ptr [esp + 0x24]
        mov dword ptr [edx], edi
        mov edi, dword ptr [esp + 0x98]
        mov dword ptr [edx + 0x4], edi
        mov edi, dword ptr [esp + 0x9c]
        mov dword ptr [edx + 0x8], edi
        mov edx, dword ptr [esi + 0x1dd0]
        lea eax, dword ptr [eax + edx*1 + 0xc]
        mov edx, dword ptr [esp + 0x88]
        mov dword ptr [eax], edx
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x90]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x1c]
        mov edi, dword ptr [esi + 0x1d9c]
        inc eax
        inc ebp
        inc ecx
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x14], ecx
        lea ecx, dword ptr [edi - 0x1]
        and eax, 0xffff
        cmp eax, ecx
        mov eax, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x24], ebp
        jc L_542a50
    L_542e02:
        mov edx, dword ptr [esi + 0x1da0]
        inc eax
        mov ecx, eax
        inc ebp
        dec edx
        and ecx, 0xffff
        cmp ecx, edx
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x24], ebp
        jc L_542a37
    L_542e23:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa0
        ret
    }
}
RE_HOOK(0x5427a0, grid_build_table_normals_5427a0, "81 ec a0 00 00 00 53 55 56 57");

// Aus 0x5485c0: füllt Knochensatz set der Art type (type+0x28, 16 Byte je Satz, 0x7c Byte je Knochen) aus der Datei f:
// Texturliste (Block 0x5ad518/0x5ad510, 0x128 Byte je Eintrag), Knochen aus Block 0x5ad684 als Liste, Eltern über
// +0x18, 0x546e30 flach legen, mit qsort 0x54e534 sortieren (Vergleich 0x547610), Elternzeiger setzen; je Knochen Ecken
// (+0x64) und Flächen
// (+0x68) anlegen, mit scale_bits (float) und 0x55c31c skalieren, Texturen über owner+0x74 -> +8 -> +0x7c bzw.
// 0x5c6c08. Rückgabe 1, bei Fehler 0 (frühe Abbrüche ohne Aufräumen wie im Original). Ablauf als naked asm 1:1 (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x547630
__declspec(naked) int __cdecl spw_bone_set_fill_547630(void* /*type*/, uint32_t /*set*/, void* /*f*/, void* /*chunk*/,
                                                       uint32_t /*owner*/, uint32_t /*scale_bits*/) {
    __asm {
        sub esp, 0x28
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x44]
        xor ebp, ebp
        cmp edi, ebp
        jz L_547c0c
        mov eax, dword ptr [esp + 0x4c]
        cmp eax, ebp
        jz L_547659
        mov eax, dword ptr [eax + 0x74]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], ecx
        jmp L_54765d
    L_547659:
        mov dword ptr [esp + 0x18], ebp
    L_54765d:
        push 0x5ad518
        push edi
        call chain_114_find_by_key_54cc00
        mov esi, eax
        add esp, 0x8
        cmp esi, ebp
        jz L_547799
        push esi
        call dword ptr [field10_or_zero_54ce10]
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x24], eax
        jnz L_547690
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_547690:
        mov ecx, dword ptr ds:[0x869f10]
        lea edx, dword ptr [eax + eax*8]
        lea eax, dword ptr [eax + edx*4]
        shl eax, 0x3
        push eax
        push ecx
        call dword ptr [heap_alloc_zero]
        mov ebx, eax
        add esp, 0x8
        cmp ebx, ebp
        mov dword ptr [esp + 0x1c], ebx
        jnz L_5476bd
    L_5476b3:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x28
        ret
    L_5476bd:
        push 0x5ad510
        push esi
        push edi
        mov dword ptr [esp + 0x20], ebp
        call chain_find_by_key_54cc50
        mov ebp, eax
        add esp, 0xc
        test ebp, ebp
        jz L_547799
        add ebx, 0x108
    L_5476e0:
        push ebp
        push edi
        call pow_chunk_load_data_checked_548da0
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jz L_547785
        mov edx, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x14]
        cmp eax, edx
        jnc L_5476b3
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [esi + 0x4]
        push 0x104
        lea edx, dword ptr [ebx - 0x104]
        push ecx
        push edx
        mov dword ptr [ebx - 0x108], eax
        call memcpy_backward_545550
        lea eax, dword ptr [esi + 0x44]
        push 0x18
        push eax
        push ebx
        call memcpy_backward_545550
        mov eax, dword ptr [esi + 0x5c]
        add esp, 0x18
        test eax, eax
        mov dword ptr [ebx + 0x18], eax
        jz L_54776f
        mov edx, dword ptr ds:[0x869f10]
        mov ecx, eax
        shl ecx, 0x5
        add ecx, eax
        shl ecx, 0x3
        push ecx
        push edx
        call dword ptr [heap_alloc_zero]
        add esp, 0x8
        mov dword ptr [ebx + 0x1c], eax
        test eax, eax
        jz L_5476b3
        add esi, 0x60
        push 0x108
        push esi
        push eax
        call memcpy_backward_545550
        add esp, 0xc
        jmp L_547776
    L_54776f:
        mov dword ptr [ebx + 0x1c], 0x0
    L_547776:
        mov ecx, dword ptr [esp + 0x14]
        inc ecx
        add ebx, 0x128
        mov dword ptr [esp + 0x14], ecx
    L_547785:
        push ebp
        push edi
        call dword ptr [field14_or_zero_54ccc0]
        mov ebp, eax
        add esp, 0x8
        test ebp, ebp
        jnz L_5476e0
    L_547799:
        mov ebx, dword ptr [esp + 0x3c]
        mov ebp, dword ptr [esp + 0x40]
        shl ebp, 0x4
        mov eax, dword ptr [ebx + 0x28]
        lea edx, dword ptr [esp + 0x30]
        push edx
        mov dword ptr [esp + 0x18], ebp
        mov ecx, dword ptr [eax + ebp*1 + 0xc]
        mov dword ptr [esp + 0x14], ecx
        call dword ptr [list_init]
        mov eax, dword ptr [esp + 0x4c]
        push 0x5ad684
        push eax
        push edi
        call chain_find_by_key_54cc50
        mov esi, eax
        add esp, 0x10
        test esi, esi
        jz L_54782d
    L_5477d6:
        push esi
        push edi
        call pow_chunk_load_data_checked_548da0
        mov ecx, dword ptr ds:[0x869d48]
        push 0x20
        push ecx
        mov ebx, eax
        call dword ptr [heap_alloc]
        add esp, 0x10
        test eax, eax
        jz L_5476b3
        mov dword ptr [eax + 0xc], ebx
        mov edx, dword ptr [ebx + 0x1c]
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [ebx]
        mov dword ptr [eax + 0x14], ecx
        lea edx, dword ptr [esp + 0x30]
        xor ecx, ecx
        push eax
        push edx
        mov dword ptr [eax + 0x1c], ecx
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [list_push_front]
        push esi
        push edi
        call dword ptr [field14_or_zero_54ccc0]
        mov esi, eax
        add esp, 0x10
        test esi, esi
        jnz L_5477d6
        mov ebx, dword ptr [esp + 0x3c]
    L_54782d:
        lea eax, dword ptr [esp + 0x30]
        xor edi, edi
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_547898
    L_547842:
        cmp dword ptr [esi + 0x18], -0x1
        jnz L_54784c
        mov edi, esi
        jmp L_547884
    L_54784c:
        lea ecx, dword ptr [esp + 0x30]
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_547884
    L_54785d:
        mov edx, dword ptr [eax + 0x14]
        mov ecx, dword ptr [esi + 0x18]
        cmp edx, ecx
        jz L_54787b
        push eax
        lea eax, dword ptr [esp + 0x34]
        push eax
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_54785d
        jmp L_547884
    L_54787b:
        mov ecx, dword ptr [eax + 0x1c]
        mov dword ptr [esi + 0x8], ecx
        mov dword ptr [eax + 0x1c], esi
    L_547884:
        lea edx, dword ptr [esp + 0x30]
        push esi
        push edx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_547842
    L_547898:
        mov eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x28]
        add eax, 0x7c
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], eax
        push ecx
        push edx
        add eax, -0x7c
        push 0x0
        push eax
        push edi
        mov dword ptr [esp + 0x3c], 0x0
        call tree_flatten_children_546e30
        mov eax, dword ptr [ebx + 0x28]
        push 0x547610
        add eax, ebp
        push 0x7c
        mov ecx, dword ptr [eax + 0xc]
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax]
        push edx
        push ecx
        call dword ptr [fn_54e534]
        mov eax, dword ptr [ebx + 0x28]
        add esp, 0x24
        mov dword ptr [esp + 0x40], 0x0
        mov eax, dword ptr [eax + ebp*1]
        test eax, eax
        jbe L_54793c
        mov edi, dword ptr [esp + 0x10]
        mov esi, 0x24
    L_5478fb:
        xor edx, edx
        test eax, eax
        jbe L_547926
        xor ecx, ecx
    L_547903:
        mov ebx, dword ptr [esi + edi*1 + 0xc]
        lea eax, dword ptr [ecx + edi*1]
        cmp ebx, dword ptr [eax + 0x8]
        jnz L_547916
        mov dword ptr [esi + edi*1], eax
        mov edi, dword ptr [esp + 0x10]
    L_547916:
        mov ebx, dword ptr [esp + 0x3c]
        inc edx
        add ecx, 0x7c
        mov eax, dword ptr [ebx + 0x28]
        cmp edx, dword ptr [eax + ebp*1]
        jc L_547903
    L_547926:
        mov edx, dword ptr [ebx + 0x28]
        mov ecx, dword ptr [esp + 0x40]
        inc ecx
        add esi, 0x7c
        mov eax, dword ptr [edx + ebp*1]
        mov dword ptr [esp + 0x40], ecx
        cmp ecx, eax
        jc L_5478fb
    L_54793c:
        lea eax, dword ptr [esp + 0x30]
        push eax
        call dword ptr [list_first]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        mov dword ptr [esp + 0x48], ebx
        jz L_547c0c
        jmp L_54795d
    L_547959:
        mov ebp, dword ptr [esp + 0x14]
    L_54795d:
        mov ecx, dword ptr [esp + 0x3c]
        xor eax, eax
        mov edx, dword ptr [ecx + 0x28]
        add edx, ebp
        mov esi, dword ptr [edx]
        test esi, esi
        jbe L_547983
        mov ecx, dword ptr [edx + 0xc]
        mov edi, dword ptr [ebx + 0x14]
        add ecx, 0x8
    L_547977:
        cmp dword ptr [ecx], edi
        jz L_547983
        inc eax
        add ecx, 0x7c
        cmp eax, esi
        jc L_547977
    L_547983:
        mov edx, dword ptr [edx + 0xc]
        mov ecx, eax
        shl ecx, 0x5
        sub ecx, eax
        mov eax, dword ptr [edx + ecx*4 + 0x3c]
        shl eax, 0x2
        lea esi, dword ptr [edx + ecx*4]
        mov ecx, dword ptr ds:[0x869d48]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esi + 0x34]
        mov ebp, dword ptr [esi + 0x40]
        shl ebp, 0x3
        lea eax, dword ptr [eax + eax*8]
        shl eax, 0x2
        push eax
        push ecx
        call dword ptr [heap_alloc_zero]
        mov dword ptr [esi + 0x64], eax
        mov eax, dword ptr [esi + 0x38]
        lea edx, dword ptr [eax + eax*8]
        mov eax, dword ptr ds:[0x869d48]
        shl edx, 0x2
        push edx
        push eax
        call dword ptr [heap_alloc_zero]
        fld dword ptr [esp + 0x60]
        fmul dword ptr [esi + 0x44]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x10
        test ecx, ecx
        fmul dword ptr ds:[0x55c31c]
        mov dword ptr [esi + 0x68], eax
        fstp dword ptr [esi + 0x44]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esi + 0x48]
        fmul dword ptr ds:[0x55c31c]
        fstp dword ptr [esi + 0x48]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esi + 0x4c]
        fmul dword ptr ds:[0x55c31c]
        fstp dword ptr [esi + 0x4c]
        jz L_547bda
        test eax, eax
        jz L_547bda
        mov ebx, dword ptr [ebx + 0xc]
        mov eax, dword ptr [esi + 0x34]
        add ebx, 0x54
        mov dword ptr [esp + 0x40], 0x0
        test eax, eax
        jbe L_547ac3
        xor edi, edi
    L_547a33:
        mov edx, dword ptr [esi + 0x64]
        mov ecx, edi
        push 0x1c
        add ecx, edx
        push ebx
        push ecx
        call memcpy_backward_545550
        mov edx, dword ptr [esi + 0x64]
        fld dword ptr [esp + 0x5c]
        fmul dword ptr [edi + edx*1]
        lea eax, dword ptr [edi + edx*1]
        fmul dword ptr ds:[0x55c31c]
        fstp dword ptr [eax]
        mov eax, dword ptr [esi + 0x64]
        fld dword ptr [esp + 0x5c]
        fmul dword ptr [edi + eax*1 + 0x4]
        lea eax, dword ptr [edi + eax*1 + 0x4]
        fmul dword ptr ds:[0x55c31c]
        fstp dword ptr [eax]
        mov ecx, dword ptr [esi + 0x64]
        fld dword ptr [esp + 0x5c]
        fmul dword ptr [edi + ecx*1 + 0x8]
        lea eax, dword ptr [edi + ecx*1 + 0x8]
        fmul dword ptr ds:[0x55c31c]
        fstp dword ptr [eax]
        mov edx, dword ptr [esi + 0x64]
        lea eax, dword ptr [edi + edx*1 + 0xc]
        push eax
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x64]
        add ebx, 0x1c
        push ebp
        push ebx
        lea edx, dword ptr [edi + ecx*1 + 0x1c]
        push edx
        fstp st
        call memcpy_backward_545550
        mov eax, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esi + 0x34]
        add esp, 0x1c
        add ebx, ebp
        inc eax
        add edi, 0x24
        cmp eax, ecx
        mov dword ptr [esp + 0x40], eax
        jc L_547a33
    L_547ac3:
        mov eax, dword ptr [esi + 0x38]
        mov dword ptr [esp + 0x40], 0x0
        test eax, eax
        jbe L_547bec
        xor edi, edi
    L_547ad8:
        mov eax, dword ptr [esi + 0x68]
        push 0x14
        add eax, edi
        push ebx
        push eax
        call memcpy_backward_545550
        mov ecx, dword ptr [esi + 0x68]
        mov ebp, dword ptr [esp + 0x38]
        add ebx, 0x14
        push ebp
        lea edx, dword ptr [ecx + edi*1 + 0x14]
        push ebx
        push edx
        call memcpy_backward_545550
        mov eax, dword ptr [esi + 0x68]
        add ebx, ebp
        add esp, 0x18
        lea edx, dword ptr [eax + edi*1]
        mov eax, dword ptr [eax + edi*1]
        lea ecx, dword ptr [eax + eax*8]
        lea eax, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [esp + 0x1c]
        mov ebp, dword ptr [ecx + eax*8 + 0x124]
        lea ecx, dword ptr [ecx + eax*8]
        test ebp, ebp
        jz L_547bbb
        mov ecx, dword ptr [ecx + 0x120]
        xor eax, eax
        test ecx, ecx
        jbe L_547b44
        mov edx, ebp
    L_547b34:
        cmp dword ptr [edx], 0x1
        jz L_547b44
        inc eax
        add edx, 0x108
        cmp eax, ecx
        jc L_547b34
    L_547b44:
        cmp eax, ecx
        jc L_547b4a
        xor eax, eax
    L_547b4a:
        mov ecx, dword ptr [esp + 0x18]
        test ecx, ecx
        jz L_547b90
        mov ecx, eax
        lea edx, dword ptr [esp + 0x20]
        shl ecx, 0x5
        add ecx, eax
        mov eax, dword ptr [esp + 0x44]
        push 0x1
        push edx
        lea edx, dword ptr [ebp + ecx*8 + 0x4]
        push edx
        push eax
        push 0x0
        call dword ptr [working_dir_copy_533c60]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x2c]
        add esp, 0xc
        push eax
        push ecx
        call dword ptr [edx + 0x7c]
        mov ecx, dword ptr [esi + 0x68]
        mov edx, dword ptr [esp + 0x30]
        add esp, 0x10
        mov dword ptr [ecx + edi*1], edx
        jmp L_547bc1
    L_547b90:
        mov ecx, dword ptr ds:[0x5c6c08]
        test ecx, ecx
        jz L_547baf
        mov edx, eax
        shl edx, 0x5
        add edx, eax
        lea eax, dword ptr [ebp + edx*8 + 0x4]
        push eax
        call ecx
        add esp, 0x4
        mov dword ptr [esp + 0x20], eax
    L_547baf:
        mov ecx, dword ptr [esi + 0x68]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [ecx + edi*1], edx
        jmp L_547bc1
    L_547bbb:
        mov dword ptr [edx], 0x0
    L_547bc1:
        mov eax, dword ptr [esp + 0x40]
        mov ecx, dword ptr [esi + 0x38]
        inc eax
        add edi, 0x24
        cmp eax, ecx
        mov dword ptr [esp + 0x40], eax
        jc L_547ad8
        jmp L_547bec
    L_547bda:
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jz L_547bec
        mov eax, dword ptr [esi + 0x3c]
        test eax, eax
        jnz L_5476b3
    L_547bec:
        mov eax, dword ptr [esp + 0x48]
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        call dword ptr [list_next]
        mov ebx, eax
        add esp, 0x8
        test ebx, ebx
        mov dword ptr [esp + 0x48], ebx
        jnz L_547959
    L_547c0c:
        lea edx, dword ptr [esp + 0x30]
        push edx
        call dword ptr [list_free_all]
        mov edi, dword ptr [esp + 0x28]
        mov ebx, dword ptr [esp + 0x20]
        add esp, 0x4
        test edi, edi
        jbe L_547c3f
        lea esi, dword ptr [ebx + 0x124]
    L_547c2b:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        add esi, 0x128
        dec edi
        jnz L_547c2b
    L_547c3f:
        test ebx, ebx
        jz L_547c4c
        push ebx
        call dword ptr [heap_free]
        add esp, 0x4
    L_547c4c:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x547630, spw_bone_set_fill_547630, "83 ec 28 53 55 56 57 8b 7c 24 44");

// Blatt des BSP-Laufs (aus 0x54adc0): 0x54b680, Matrix 0x8628a0 x leaf+0x2c, Detailstufe über 0x535860 nach leaf+0xb8,
// je Ebene (Anzahl 0x5d2234) 0x5c6db8 ff. über 0x53c760/0x53c7d0 nach 0x5c7580 und Abstände nach 0x5c7a20. Dann Lauf
// über die Knoten mit zwei Stapeln in Globals (0x5c7aa4/0x5c7260 mit Zähler 0x5c7dc8 sowie 0x5c6f3c/0x5c7700 mit Zähler
// 0x5c7dcc, Masken 0x5d2240/0x5d2580), Ebenentest je Bit der Maske, je Fläche drei Ecken über 0x54ba30 (mit Licht) bzw.
// 0x53c760 und Ausgabe über die Methoden +0xd4/+0xe0 von 0x5c6f38. Ablauf als naked asm 1:1 (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x54bc90
__declspec(naked) int __cdecl bsp_leaf_process_54bc90(void* /*leaf*/, uint32_t /*mask*/) {
    __asm {
        sub esp, 0xd0
        push ebx
        mov ebx, dword ptr [esp + 0xdc]
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0xe4]
        push ebx
        push edi
        call object_nodes_collide_draw_54b680
        lea eax, dword ptr [esp + 0x9c]
        lea ecx, dword ptr [edi + 0x2c]
        push eax
        xor esi, esi
        push ecx
        push 0x8628a0
        mov dword ptr [esp + 0x54], esi
        mov dword ptr [esp + 0x70], esi
        mov dword ptr [esp + 0x8c], esi
        call dword ptr [matrix4_multiply_53c6c0]
        mov eax, dword ptr [edi + 0xb4]
        lea edx, dword ptr [esp + 0xe8]
        add eax, 0x54
        push edx
        lea ecx, dword ptr [esp + 0xac]
        push eax
        push ecx
        call dword ptr [vec3_transform]
        lea edx, dword ptr [esp + 0x54]
        lea eax, dword ptr [esp + 0xe4]
        push edx
        lea ecx, dword ptr [esp + 0xb8]
        push eax
        push ecx
        call dword ptr [matrix_transform_vec3_transposed_53d6a0]
        fld dword ptr [esp + 0x108]
        mov edx, dword ptr [edi + 0xb4]
        add esp, 0x2c
        fchs
        fstp dword ptr [esp + 0x18]
        mov eax, dword ptr [edx + 0x34]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        dec eax
        push eax
        push ecx
        mov ecx, dword ptr ds:[0x5c6da8]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [level_by_threshold_535860]
        mov edx, dword ptr [edi + 0xc4]
        mov dword ptr [edi + 0xb8], eax
        add esp, 0xc
        cmp ebx, esi
        mov eax, dword ptr [edx + eax*4]
        mov dword ptr [esp + 0x14], eax
        jz L_54be25
        mov eax, dword ptr ds:[0x5d2234]
        mov dword ptr [esp + 0x10], esi
        cmp eax, esi
        jbe L_54be25
        mov dword ptr [esp + 0x1c], 0x5c7a20
    L_54bd79:
        mov ecx, dword ptr ds:[0x5c6db4]
        lea ebp, dword ptr [esi + 0x5c6db8]
        push ebp
        lea eax, dword ptr [edi + 0x6c]
        lea edx, dword ptr [esi + ecx*1]
        push edx
        push eax
        call dword ptr [vec3_transform]
        mov eax, dword ptr ds:[0x5d28a8]
        lea ebx, dword ptr [esi + 0x5c7580]
        push ebx
        lea ecx, dword ptr [esi + eax*1]
        lea eax, dword ptr [edi + 0x6c]
        push ecx
        push eax
        call dword ptr [matrix_transform_vec3_53c7d0]
        fld dword ptr [edi + 0xac]
        fmul dword ptr [ebx]
        mov ecx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x28]
        add ecx, 0x4
        add esp, 0x18
        fstp dword ptr [ebx]
        fld dword ptr [edi + 0xac]
        fmul dword ptr [esi + 0x5c7584]
        mov dword ptr [esp + 0x1c], ecx
        inc eax
        add esi, 0xc
        mov dword ptr [esp + 0x10], eax
        fstp dword ptr [esi + 0x5c7578]
        fld dword ptr [edi + 0xac]
        fmul dword ptr [esi + 0x5c757c]
        fst dword ptr [esi + 0x5c757c]
        fmul dword ptr [esi + 0x5c6db4]
        fld dword ptr [esi + 0x5c6db0]
        fmul dword ptr [esi + 0x5c7578]
        faddp st(1), st
        fld dword ptr [ebx]
        fmul dword ptr [ebp]
        faddp st(1), st
        fstp dword ptr [ecx - 0x4]
        cmp eax, dword ptr ds:[0x5d2234]
        jc L_54bd79
        mov ebx, dword ptr [esp + 0xe8]
    L_54be25:
        mov eax, dword ptr [edi + 0xb8]
        mov ecx, dword ptr [edi + 0xb4]
        lea edx, dword ptr [eax*8]
        sub edx, eax
        mov eax, dword ptr [ecx + 0x64]
        fld dword ptr [eax + edx*8 + 0x20]
        fmul dword ptr [edi + 0xac]
        fld dword ptr ds:[0x5ad718]
        lea edx, dword ptr [eax + edx*8]
        fadd dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], edx
        fcompp
        fnstsw ax
        test ah, 0x1
        jz L_54be6d
        mov dword ptr [esp + 0x18], 0x1
        xor eax, eax
        jmp L_54be73
    L_54be6d:
        xor eax, eax
        mov dword ptr [esp + 0x18], eax
    L_54be73:
        test byte ptr [ecx + 0x40], 0x20
        jnz L_54be7d
        mov dword ptr [esp + 0x18], eax
    L_54be7d:
        mov ecx, dword ptr [edx + 0x34]
        mov dword ptr ds:[0x5c7dc8], eax
        mov dword ptr ds:[0x5c7dcc], eax
        mov esi, dword ptr [edx + 0x24]
        push edi
        mov dword ptr [esp + 0x2c], ecx
        dec esi
        call list_f0_transform_54b720
        add esp, 0x4
        test eax, eax
        jnz L_54bebd
        mov eax, dword ptr ds:[0x5c7dcc]
        mov dword ptr [eax*4 + 0x5c6f3c], ebx
        mov dword ptr [eax*4 + 0x5c7700], esi
        inc eax
        mov dword ptr ds:[0x5c7dcc], eax
        jmp L_54c1df
    L_54bebd:
        mov eax, dword ptr ds:[0x5c7dc8]
        mov dword ptr [eax*4 + 0x5c7aa4], ebx
        mov dword ptr [eax*4 + 0x5c7260], esi
        inc eax
        mov dword ptr ds:[0x5c7dc8], eax
    L_54bed6:
        mov ecx, dword ptr ds:[0x5c7dc8]
        test ecx, ecx
        jz L_54c700
        mov edx, dword ptr ds:[0x5c7dd0]
        mov ebp, dword ptr [ecx*4 + 0x5c7aa0]
        mov eax, dword ptr [ecx*4 + 0x5c725c]
        dec ecx
        mov dword ptr ds:[0x5c7dc8], ecx
        add ecx, edx
        shl ecx, 0x2
        mov dword ptr [esp + 0xe8], ebp
        mov edx, dword ptr [ecx + 0x5d2240]
        mov ecx, dword ptr [ecx + 0x5d2580]
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x2c], ecx
    L_54bf1f:
        lea edx, dword ptr [eax + eax*8]
        mov eax, dword ptr [esp + 0x28]
        test ebp, ebp
        lea esi, dword ptr [eax + edx*4]
        jz L_54bfac
        mov eax, dword ptr ds:[0x5d2234]
        xor edx, edx
        test eax, eax
        mov ebx, 0x1
        mov dword ptr [esp + 0x10], ebp
        jbe L_54bfac
        mov edi, 0x5c7a20
        mov ecx, 0x5c7584
    L_54bf4b:
        test byte ptr [esp + 0x10], 0x1
        jz L_54bf90
        fld dword ptr [ecx + 0x4]
        fmul dword ptr [esi + 0x10]
        fld dword ptr [ecx - 0x4]
        fmul dword ptr [esi + 0x8]
        faddp st(1), st
        fld dword ptr [esi + 0xc]
        fmul dword ptr [ecx]
        faddp st(1), st
        fsub dword ptr [edi]
        fcom dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz L_54bf7c
        xor ebp, ebx
        mov dword ptr [esp + 0xe8], ebp
    L_54bf7c:
        fld dword ptr [esi + 0x14]
        fchs
        fxch st(1)
        fcompp
        fnstsw ax
        test ah, 0x1
        jnz L_54bed6
    L_54bf90:
        mov eax, dword ptr [esp + 0x10]
        add ecx, 0xc
        shr eax, 0x1
        shl ebx, 0x1
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr ds:[0x5d2234]
        inc edx
        add edi, 0x4
        cmp edx, eax
        jc L_54bf4b
    L_54bfac:
        mov eax, dword ptr [esi + 0x14]
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x24]
        push ecx
        push edx
        lea ecx, dword ptr [esi + 0x8]
        push eax
        push ecx
        call list_f0_move_far_entries_54b7f0
        mov edx, dword ptr [esp + 0x3c]
        add esp, 0x10
        test edx, edx
        jz L_54c02b
        mov eax, dword ptr [esi + 0x4]
        or edi, 0xffffffff
        cmp eax, edi
        jnz L_54c3ef
        cmp dword ptr [esi + 0x20], edi
        jz L_54c019
        mov eax, dword ptr ds:[0x5c7dd0]
        mov ecx, dword ptr ds:[0x5c7dc8]
        mov ebx, dword ptr [esp + 0x24]
        add eax, ecx
        shl eax, 0x2
        mov dword ptr [ecx*4 + 0x5c7aa4], ebp
        inc ecx
        mov dword ptr [eax + 0x5d2240], ebx
        mov dword ptr [eax + 0x5d2580], edx
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr ds:[0x5c7dc8], ecx
        mov dword ptr [ecx*4 + 0x5c725c], edx
    L_54c019:
        mov esi, dword ptr [esi + 0x1c]
        cmp esi, edi
        jz L_54bed6
        mov eax, esi
        jmp L_54bf1f
    L_54c02b:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, -0x1
        jz L_54c3ae
        mov ecx, dword ptr [esp + 0x20]
        lea eax, dword ptr [eax + eax*8]
        mov edx, dword ptr [ecx + 0x2c]
        lea ebp, dword ptr [edx + eax*4]
        mov eax, ecx
        mov edx, dword ptr [ebp + 0x14]
        mov ebx, dword ptr [eax + 0x28]
        mov eax, dword ptr [ebp + 0x10]
        lea ecx, dword ptr [edx + edx*4]
        test eax, 0x80000000
        lea esi, dword ptr [ebx + ecx*4]
        jnz L_54c092
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esi]
        fld dword ptr [esp + 0x38]
        fsub dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esi + 0x8]
        fmul dword ptr [ebp + 0xc]
        fxch st(1)
        fmul dword ptr [ebp + 0x8]
        faddp st(1), st
        fxch st(1)
        fmul dword ptr [ebp + 0x4]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_54c1da
    L_54c092:
        mov ecx, dword ptr [ebp + 0x18]
        mov eax, dword ptr [ebp + 0x1c]
        mov dword ptr [esp + 0x10], eax
        lea edi, dword ptr [ecx + ecx*4]
        lea eax, dword ptr [eax + eax*4]
        lea edi, dword ptr [ebx + edi*4]
        lea ebx, dword ptr [ebx + eax*4]
        mov eax, dword ptr [esp + 0x18]
        test eax, eax
        jz L_54c2d5
        mov eax, dword ptr ds:[0x5ad718]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + edx*4]
        lea eax, dword ptr [esp + 0x40]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x14]
        add eax, 0x8
        mov edx, dword ptr [edx + ecx*4]
        lea ecx, dword ptr [esp + 0x5c]
        push eax
        lea eax, dword ptr [esp + 0x98]
        mov dword ptr [ecx + 0x4], edx
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        push esi
        push eax
        mov edx, dword ptr [edx + ecx*4]
        lea ecx, dword ptr [esp + 0x84]
        mov dword ptr [ecx + 0x4], edx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0x68]
        lea ecx, dword ptr [esp + 0xa0]
        add eax, 0x8
        push eax
        push edi
        push ecx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0x90]
        lea edx, dword ptr [esp + 0xac]
        add eax, 0x8
        push eax
        push ebx
        push edx
        call dword ptr [vec3_transform]
        fld dword ptr [esp + 0x40]
        lea ecx, dword ptr [esp + 0x64]
        add esp, 0x24
        fld st
        fcomp dword ptr [ecx + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_54c14b
        fstp st
        fld dword ptr [ecx + 0x10]
    L_54c14b:
        lea edx, dword ptr [esp + 0x5c]
        fld st
        fcomp dword ptr [edx + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_54c160
        fstp st
        fld dword ptr [edx + 0x10]
    L_54c160:
        lea edx, dword ptr [esp + 0x78]
        fld st
        fcomp dword ptr [edx + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_54c175
        fstp st
        fld dword ptr [edx + 0x10]
    L_54c175:
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x5ad718]
        mov dword ptr [ecx + 0x18], eax
        mov ecx, dword ptr [edi + 0xc]
        lea eax, dword ptr [esp + 0x5c]
        mov dword ptr [eax + 0x14], ecx
        mov ecx, dword ptr [edi + 0x10]
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [ebx + 0xc]
        mov dword ptr [edx + 0x14], eax
        mov ecx, dword ptr [ebx + 0x10]
        fnstsw ax
        mov dword ptr [edx + 0x18], ecx
        test ah, 0x40
        jz L_54c296
        mov edx, dword ptr [esp + 0xe8]
        mov eax, dword ptr [ebp]
        push edx
        mov edx, dword ptr ds:[0x5c7aa0]
        push 0x0
        push eax
        mov eax, dword ptr ds:[0x5c6f38]
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x3
        push ecx
        push edx
        call dword ptr [eax + 0xd4]
        add esp, 0x1c
    L_54c1da:
        mov eax, dword ptr ds:[0x5c7dcc]
    L_54c1df:
        test eax, eax
        jz L_54bed6
        mov ecx, dword ptr [eax*4 + 0x5c6f38]
        dec eax
        mov dword ptr ds:[0x5c7dcc], eax
        mov dword ptr [esp + 0xe8], ecx
        mov eax, dword ptr [eax*4 + 0x5c7700]
        mov ebp, ecx
    L_54c204:
        lea edx, dword ptr [eax + eax*8]
        mov eax, dword ptr [esp + 0x28]
        test ebp, ebp
        lea esi, dword ptr [eax + edx*4]
        jz L_54c02b
        mov edi, 0x1
        mov ebx, ebp
        mov dword ptr [esp + 0x10], 0x0
        mov edx, 0x5c7a20
        mov ecx, 0x5c7584
    L_54c22f:
        mov eax, dword ptr ds:[0x5d2234]
        mov ebp, dword ptr [esp + 0x10]
        cmp ebp, eax
        jnc L_54c3e3
        test bl, 0x1
        jz L_54c281
        fld dword ptr [ecx + 0x4]
        fmul dword ptr [esi + 0x10]
        fld dword ptr [ecx - 0x4]
        fmul dword ptr [esi + 0x8]
        faddp st(1), st
        fld dword ptr [esi + 0xc]
        fmul dword ptr [ecx]
        faddp st(1), st
        fsub dword ptr [edx]
        fcom dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz L_54c26d
        xor dword ptr [esp + 0xe8], edi
    L_54c26d:
        fld dword ptr [esi + 0x14]
        fchs
        fxch st(1)
        fcompp
        fnstsw ax
        test ah, 0x1
        jnz L_54c1da
    L_54c281:
        mov eax, dword ptr [esp + 0x10]
        add ecx, 0xc
        shl edi, 0x1
        shr ebx, 0x1
        inc eax
        add edx, 0x4
        mov dword ptr [esp + 0x10], eax
        jmp L_54c22f
    L_54c296:
        mov ecx, dword ptr ds:[0x5ad71c]
        mov edx, dword ptr ds:[0x5ad718]
        mov eax, dword ptr [esp + 0xe8]
        push ecx
        mov ecx, dword ptr [ebp]
        push edx
        push eax
        mov eax, dword ptr ds:[0x5c7aa0]
        push 0x0
        push ecx
        mov ecx, dword ptr ds:[0x5c6f38]
        push 0x1
        lea edx, dword ptr [esp + 0x58]
        push 0x3
        push edx
        push eax
        call dword ptr [ecx + 0xe0]
        add esp, 0x24
        jmp L_54c1da
    L_54c2d5:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + edx*4]
        lea eax, dword ptr [esp + 0x40]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x14]
        add eax, 0x8
        mov edx, dword ptr [edx + ecx*4]
        lea ecx, dword ptr [esp + 0x5c]
        push eax
        lea eax, dword ptr [esp + 0x98]
        mov dword ptr [ecx + 0x4], edx
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x14]
        push esi
        push eax
        mov edx, dword ptr [ecx + edx*4]
        lea ecx, dword ptr [esp + 0x84]
        mov dword ptr [ecx + 0x4], edx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0x68]
        lea ecx, dword ptr [esp + 0xa0]
        add eax, 0x8
        push eax
        push edi
        push ecx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0x90]
        lea edx, dword ptr [esp + 0xac]
        add eax, 0x8
        push eax
        push ebx
        push edx
        call dword ptr [vec3_transform]
        mov ecx, dword ptr [esi + 0xc]
        lea eax, dword ptr [esp + 0x64]
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr [esi + 0x10]
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [edi + 0xc]
        lea eax, dword ptr [esp + 0x80]
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [ebx + 0xc]
        lea eax, dword ptr [esp + 0x9c]
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr [ebx + 0x10]
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esp + 0x10c]
        mov ecx, dword ptr [ebp]
        push eax
        mov eax, dword ptr ds:[0x5c7aa0]
        push 0x0
        push ecx
        mov ecx, dword ptr ds:[0x5c6f38]
        push 0x1
        lea edx, dword ptr [esp + 0x74]
        push 0x3
        push edx
        push eax
        call dword ptr [ecx + 0xd4]
        add esp, 0x40
        jmp L_54c1da
    L_54c3ae:
        cmp dword ptr [esi + 0x20], -0x1
        jz L_54c3d0
        mov eax, dword ptr ds:[0x5c7dcc]
        mov dword ptr [eax*4 + 0x5c6f3c], ebp
        mov edx, dword ptr [esi + 0x20]
        mov dword ptr [eax*4 + 0x5c7700], edx
        inc eax
        mov dword ptr ds:[0x5c7dcc], eax
    L_54c3d0:
        mov esi, dword ptr [esi + 0x1c]
        cmp esi, -0x1
        jz L_54c1da
        mov eax, esi
        jmp L_54c204
    L_54c3e3:
        mov ebp, dword ptr [esp + 0xe8]
        jmp L_54c02b
    L_54c3ef:
        mov esi, dword ptr [esi + 0x4]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0x2c]
        lea ecx, dword ptr [esi + esi*8]
        mov ebx, dword ptr [edx + 0x28]
        lea ebp, dword ptr [eax + ecx*4]
        mov ecx, dword ptr [eax + ecx*4 + 0x14]
        lea eax, dword ptr [ecx + ecx*4]
        lea esi, dword ptr [ebx + eax*4]
        mov eax, dword ptr [ebp + 0x10]
        test eax, 0x80000000
        jnz L_54c44c
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esi]
        fld dword ptr [esp + 0x38]
        fsub dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esi + 0x8]
        fmul dword ptr [ebp + 0xc]
        fxch st(1)
        fmul dword ptr [ebp + 0x8]
        faddp st(1), st
        fxch st(1)
        fmul dword ptr [ebp + 0x4]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_54bed6
    L_54c44c:
        mov eax, dword ptr [ebp + 0x18]
        mov edx, dword ptr [ebp + 0x1c]
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x10], edx
        lea eax, dword ptr [eax + eax*4]
        lea edx, dword ptr [edx + edx*4]
        lea edi, dword ptr [ebx + eax*4]
        mov eax, dword ptr [esp + 0x18]
        test eax, eax
        lea ebx, dword ptr [ebx + edx*4]
        jz L_54c601
        mov eax, dword ptr ds:[0x5ad718]
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x1c], eax
        lea eax, dword ptr [ebp + 0x4]
        push eax
        lea eax, dword ptr [esp + 0x44]
        push eax
        lea eax, dword ptr [edx + ecx*4]
        push eax
        push esi
        call vertex_light_color_54ba30
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x40]
        lea eax, dword ptr [ebp + 0x4]
        push eax
        lea eax, dword ptr [esp + 0x70]
        push eax
        lea eax, dword ptr [ecx + edx*4]
        push eax
        push edi
        call vertex_light_color_54ba30
        mov ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x30]
        lea eax, dword ptr [ebp + 0x4]
        push eax
        lea eax, dword ptr [esp + 0x9c]
        push eax
        lea eax, dword ptr [ecx + edx*4]
        push eax
        push ebx
        call vertex_light_color_54ba30
        lea eax, dword ptr [esp + 0x70]
        lea ecx, dword ptr [esp + 0xc4]
        add eax, 0x8
        push eax
        push esi
        push ecx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0x98]
        lea edx, dword ptr [esp + 0xd0]
        add eax, 0x8
        push eax
        push edi
        push edx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0xc0]
        add esp, 0x48
        add eax, 0x8
        push eax
        lea eax, dword ptr [esp + 0x98]
        push ebx
        push eax
        call dword ptr [vec3_transform]
        fld dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x4c]
        add esp, 0xc
        fld st
        fcomp dword ptr [ecx + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_54c532
        fstp st
        fld dword ptr [ecx + 0x10]
    L_54c532:
        lea edx, dword ptr [esp + 0x5c]
        fld st
        fcomp dword ptr [edx + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_54c547
        fstp st
        fld dword ptr [edx + 0x10]
    L_54c547:
        lea edx, dword ptr [esp + 0x78]
        fld st
        fcomp dword ptr [edx + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_54c55c
        fstp st
        fld dword ptr [edx + 0x10]
    L_54c55c:
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x5ad718]
        mov dword ptr [ecx + 0x18], eax
        mov ecx, dword ptr [edi + 0xc]
        lea eax, dword ptr [esp + 0x5c]
        mov dword ptr [eax + 0x14], ecx
        mov ecx, dword ptr [edi + 0x10]
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [ebx + 0xc]
        mov dword ptr [edx + 0x14], eax
        mov ecx, dword ptr [ebx + 0x10]
        fnstsw ax
        mov dword ptr [edx + 0x18], ecx
        test ah, 0x40
        jz L_54c5c2
        mov edx, dword ptr [esp + 0xe8]
        mov eax, dword ptr [ebp]
        push edx
        mov edx, dword ptr ds:[0x5c7aa0]
        push 0x0
        push eax
        mov eax, dword ptr ds:[0x5c6f38]
        push 0x1
        lea ecx, dword ptr [esp + 0x50]
        push 0x3
        push ecx
        push edx
        call dword ptr [eax + 0xd4]
        add esp, 0x1c
        jmp L_54bed6
    L_54c5c2:
        mov ecx, dword ptr ds:[0x5ad71c]
        mov edx, dword ptr ds:[0x5ad718]
        mov eax, dword ptr [esp + 0xe8]
        push ecx
        mov ecx, dword ptr [ebp]
        push edx
        push eax
        mov eax, dword ptr ds:[0x5c7aa0]
        push 0x0
        push ecx
        mov ecx, dword ptr ds:[0x5c6f38]
        push 0x1
        lea edx, dword ptr [esp + 0x58]
        push 0x3
        push edx
        push eax
        call dword ptr [ecx + 0xe0]
        add esp, 0x24
        jmp L_54bed6
    L_54c601:
        mov edx, dword ptr [esp + 0x14]
        lea eax, dword ptr [ebp + 0x4]
        push eax
        lea eax, dword ptr [esp + 0x44]
        push eax
        lea eax, dword ptr [edx + ecx*4]
        push eax
        push esi
        call vertex_light_color_54ba30
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x40]
        lea eax, dword ptr [ebp + 0x4]
        push eax
        lea eax, dword ptr [esp + 0x70]
        push eax
        lea eax, dword ptr [ecx + edx*4]
        push eax
        push edi
        call vertex_light_color_54ba30
        mov ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x30]
        lea eax, dword ptr [ebp + 0x4]
        push eax
        lea eax, dword ptr [esp + 0x9c]
        push eax
        lea eax, dword ptr [ecx + edx*4]
        push eax
        push ebx
        call vertex_light_color_54ba30
        lea eax, dword ptr [esp + 0x70]
        lea ecx, dword ptr [esp + 0xc4]
        add eax, 0x8
        push eax
        push esi
        push ecx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0x98]
        lea edx, dword ptr [esp + 0xd0]
        add eax, 0x8
        push eax
        push edi
        push edx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [esp + 0xc0]
        add esp, 0x48
        add eax, 0x8
        push eax
        lea eax, dword ptr [esp + 0x98]
        push ebx
        push eax
        call dword ptr [vec3_transform]
        mov ecx, dword ptr [esi + 0xc]
        lea eax, dword ptr [esp + 0x4c]
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr [esi + 0x10]
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [edi + 0xc]
        lea eax, dword ptr [esp + 0x68]
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [ebx + 0xc]
        lea eax, dword ptr [esp + 0x84]
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr [ebx + 0x10]
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esp + 0xf4]
        mov ecx, dword ptr [ebp]
        push eax
        mov eax, dword ptr ds:[0x5c7aa0]
        push 0x0
        push ecx
        mov ecx, dword ptr ds:[0x5c6f38]
        push 0x1
        lea edx, dword ptr [esp + 0x5c]
        push 0x3
        push edx
        push eax
        call dword ptr [ecx + 0xd4]
        add esp, 0x28
        jmp L_54bed6
    L_54c700:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xd0
        ret
    }
}
RE_HOOK(0x54bc90, bsp_leaf_process_54bc90, "81 ec d0 00 00 00 53");
