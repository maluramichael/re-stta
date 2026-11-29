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

// Setzt out+8 und out+0xc auf 0 und addiert je nach den Flags out+0x10, +0x14, +0x18, +0x1c den Wert ctx->0x1db0 (Float)
// dazu; out+8 wird am Ende negiert. Gibt out zurück.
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
// dem kleinsten quadratischen Abstand zu pos. *best = Knoten, *best_dist2 = Abstand (nur wenn kleiner als der alte Wert).
// FUNCTION: STTA 0x54a9a0
__declspec(naked) void __cdecl tree_nearest_by_name1c_54a9a0(void* node, const char* name, const float* pos, void** best,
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

// Baumsuche: Knoten mit Objekt (+8) liefern das Objekt, wenn dessen 0x14 Byte ab +8 dem Schlüssel entsprechen (sonst 0),
// Knoten ohne Objekt durchsuchen erst +0x20, dann +0x24.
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

// Gibt die Tabellen des Typ-Eintrags i frei (Zeiger +0x2c, je Feld Zeiger +0x20 und dessen Einträge), wenn +0x2c gesetzt
// und +0x30 leer ist, und nullt +0x2c. 0 bei i == 700 oder fehlendem Bit 0 in +0x38, sonst 1.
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
// nicht am Rand, 4 rechts nicht am Rand, 8 links), Versatz +8, Konstanten 20.0f bei +0x38/+0x40, zwei Listen bei +0x64 und
// +0x6c. Gibt die Zelle zurück.
// FUNCTION: STTA 0x5434c0
uint8_t* __cdecl grid_cell_init_5434c0(uint8_t* ctx, int x, int y, int w, int h) {
    uint8_t* cell = &g_cells_5d2b80 + (y * w + x) * 0x74;
    const uint32_t flags = (1u < static_cast<uint32_t>(w - x) ? 0u : 4u) | (1u < static_cast<uint32_t>(h - y) ? 0u : 2u) |
                           (x != 0 ? 0u : 8u) | (y == 0 ? 1u : 0u);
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
    if (p10) x = at<float>(p10, 8);
    else if (p1c) x = at<float>(p1c, 8);
    if (p14) x = at<float>(p14, 8) + x;
    else if (p18) x = at<float>(p18, 8) + x;
    if (p10) y = at<float>(p10, 0xc);
    else if (p14) y = at<float>(p14, 0xc);
    if (p1c) y = at<float>(p1c, 0xc) + y;
    else if (p18) y = at<float>(p18, 0xc) + y;
    if (!(x > g_volume_min)) x = -x;
}
RE_HOOK(0x543680, neighbor_sum_543680, "8b 4c 24 08 8b 51 10");

// Baumlauf über Knoten (+0 Maske, +8 Handle, +0xc/+0x10/+0x14 Mittelpunkt, +0x18 Radius, +0x20 Kind, +0x24 Bruder): Knoten
// mit gesetzter Maske (0x5ad720) und Mittelpunkt innerhalb der Kugel um 0x5c6c84 rufen bei Handle den Rückruf 0x5c6cb0 auf
// (Ergebnis nach 0x5c6c40, 0x5c6c2c = 1) und beenden den Lauf, sonst Abstieg über die Kinder. Vergleich mit NaN beendet.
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
// gleich key und key+0x14 hat, und liefert seinen Index in der Tabelle bei 0x869d5c (0x70 Byte je Eintrag, 500 Stück) nach
// *out. Ohne Fund steht in *out der erste freie Index (oder 500). Rückgabe 1 nur bei Fund mit Index.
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
// (radius + Eintrag+0x80) von pos weg liegt, werden aus der Liste genommen, hinter *tail eingehängt (tail wandert auf sie)
// und *count wird verringert. Am Ende steht tail in *tailp.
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

// Löst das Objekt p (+0xa4 Partner) von seinem Partner: im Partner und in p werden die Einträge (0x4c Byte je, Tabelle bei
// +0xe4, Anzahl im Typ-Eintrag +0x24) gelöscht, die auf p zeigen bzw. in p alle (+0x40 = -1); +0xa4 wird 0, Bit 0x100000
// in +0xc gelöscht, p aus seiner Liste genommen und an die Liste (p->0xdc)+0x28 angehängt.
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
            g_walk_continue_5c6c40 = g_walk2_cb_5c6c70(e, tab, g_walk2_arg_a_5c6c24, g_walk2_arg_b_5c6c10, g_walk2_arg_c_5c6c14);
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
    if (a > g_volume_min) t = a * a;
    else if (!(c >= g_volume_min)) t = c * c;
    if (b > g_volume_min) t = t + b * b;
    else if (!(d >= g_volume_min)) t = t + d * d;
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
// Gemeinsamer Rumpf von 0x54aa40, 0x54ab50 und 0x54ad00: Baum bei +0xec mit best/dist (Startwert 0x58635fa9) durchsuchen.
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
int __cdecl tree_call_by_name1c_field_ec_54ac20(uint8_t* p, const char* name, void(__cdecl* cb)(void*, void*), void* arg) {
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

// Eintrag idx des Typs type (nicht 0x2bc, Bit 0 bei +0x38) freigeben: Puffer (0x5475a0), Block +0xc, Felder +0xc und +0.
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
        for (uint32_t j = 0; j < n; ++j) partner_release_541ac0(reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(seen[j])));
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
        matrix_transform_vec3_53c7d0(reinterpret_cast<const float*>(p + 0x6c), reinterpret_cast<const float*>(node + 0x1c),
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
