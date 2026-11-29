// Nachbauten aus dem Adressbereich 0x510000 bis 0x51ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, int a, int b)>(0x5381c0);
auto* const array164_get_4b0650 = re::orig<int __cdecl(int p, int i)>(0x4b0650);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
}  // namespace

// Schickt Nachricht 2 an das Objekt in 0x5bb1a0 und leert die Variable.
// FUNCTION: STTA 0x51ac50
int __cdecl send_2_and_clear_5bb1a0_51ac50() {
    int& g = re::global<int>(0x5bb1a0);
    if (g == 0) return 0;
    const int r = input_dispatch(g, 2, 0, 0);
    g = 0;
    return r;
}
RE_HOOK(0x51ac50, send_2_and_clear_5bb1a0_51ac50, "a1 a0 b1 5b 00 85 c0");

// Liest zwei Felder (+0x14, +0x18) des Objekts (p->2c)->8 in die Ausgabezeiger, nullptr wird übersprungen.
// FUNCTION: STTA 0x51cb40
int __cdecl obj_inner_get_14_18_51cb40(void* p, int* out14, int* out18) {
    uint8_t* inner = at<uint8_t*>(at<void*>(p, 0x2c), 8);
    int ret = reinterpret_cast<int>(inner);
    if (out14) *out14 = at(inner, 0x14);
    if (out18) ret = *out18 = at(inner, 0x18);
    return ret;
}
RE_HOOK(0x51cb40, obj_inner_get_14_18_51cb40, "8b 44 24 04 8b 48 2c");

// Kopiert 3 Werte nach (p->2c)->8 + 0x1c.
// FUNCTION: STTA 0x51cb70
int __cdecl obj_inner_set_1c_51cb70(void* p, const int* v) {
    uint8_t* inner = at<uint8_t*>(at<void*>(p, 0x2c), 8);
    at(inner, 0x1c) = v[0];
    at(inner, 0x20) = v[1];
    at(inner, 0x24) = v[2];
    return v[2];
}
RE_HOOK(0x51cb70, obj_inner_set_1c_51cb70, "8b 44 24 04 8b 48 2c");

// Zähler arr[idx] bis max hochzählen: 0 wenn erhöht, 1 wenn schon am Limit.
// FUNCTION: STTA 0x5219c0
int __cdecl counter_inc_limited_5219c0(int* arr, int idx, int max) {
    int v = arr[idx];
    if (v >= max) return 1;
    arr[idx] = v + 1;
    return 0;
}
RE_HOOK(0x5219c0, counter_inc_limited_5219c0, "8b 4c 24 04 8b 54 24 08");

// Löscht Bit 1 im Feld +0x44 der 0x39 Einträge von array164_get.
// FUNCTION: STTA 0x521ab0
int __cdecl array164_clear_flag2_521ab0(int p) {
    int e = 0;
    for (int i = 0; i < 0x39; ++i) {
        e = array164_get_4b0650(p, i);
        if (e) at(reinterpret_cast<void*>(e), 0x44) &= ~2;
    }
    return e;
}
RE_HOOK(0x521ab0, array164_clear_flag2_521ab0, "56 57 8b 7c 24 0c 33 f6");

namespace {
auto* const heap_free_532420 = re::orig<int __cdecl(void*)>(0x532420);
}

// Gibt die Blöcke bei +0x10, +0xc, +8, +4, +0 und den Block selbst frei.
// FUNCTION: STTA 0x51e4b0
int __cdecl free_block_with_5_fields_51e4b0(void* p) {
    heap_free_532420(at<void*>(p, 0x10));
    heap_free_532420(at<void*>(p, 0xc));
    heap_free_532420(at<void*>(p, 8));
    heap_free_532420(at<void*>(p, 4));
    heap_free_532420(at<void*>(p, 0));
    return heap_free_532420(p);
}
RE_HOOK(0x51e4b0, free_block_with_5_fields_51e4b0, "56 8b 74 24 08 8b 46 10");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const heap_alloc_w6 = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const list_push_back_w6 = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_first_w6 = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next_w6 = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const bt_fatal_w6 = re::orig<int __cdecl(const char*, ...)>(0x531f30);
void*& g_main_heap_w6 = re::global<void*>(0x869d3c);
}  // namespace

// Block size Byte aus dem Haupt-Heap, in Liste list+8 eingehängt, Feld +8 = key; bei Fehler bt_fatal und 0.
// FUNCTION: STTA 0x51b900
void* __cdecl list_alloc_with_key_51b900(uint8_t* list, int size, int key) {
    void* n = heap_alloc_w6(g_main_heap_w6, size);
    if (!n) {
        bt_fatal_w6(reinterpret_cast<const char*>(0x58abb4), key, at<int>(list, 0));
        return nullptr;
    }
    list_push_back_w6(list + 8, n);
    at<int>(n, 8) = key;
    return n;
}
RE_HOOK(0x51b900, list_alloc_with_key_51b900, "8b 44 24 08 8b 0d 3c 9d 86 00");

// Eintrag (Größe 0x94, ab +0x30, Name am Anfang) mit Namen name in der Tabelle; Anzahl bei +0x24.
// FUNCTION: STTA 0x51bb70
char* __cdecl table_entry_by_name_51bb70(uint8_t* base, const char* name) {
    char* p = reinterpret_cast<char*>(base + 0x30);
    for (int i = 0; i < at<int>(base, 0x24); i++, p += 0x94) {
        if (_stricmp(name, p) == 0) return p;
    }
    return nullptr;
}
RE_HOOK(0x51bb70, table_entry_by_name_51bb70, "53 8b 5c 24 08 55 56 8b 43 24");

// Knoten der Liste base+0x18 mit Namen (+0x30) gleich name.
// FUNCTION: STTA 0x51c9d0
void* __cdecl list_find_by_name_30_51c9d0(uint8_t* base, const char* name) {
    void* n = list_first_w6(base + 0x18);
    while (n) {
        if (_stricmp(reinterpret_cast<const char*>(static_cast<uint8_t*>(n) + 0x30), name) == 0) return n;
        n = list_next_w6(base + 0x18, n);
    }
    return nullptr;
}
RE_HOOK(0x51c9d0, list_find_by_name_30_51c9d0, "8b 44 24 04 53 56 57 8d 78 18");

// Wert zum Namen aus einer Tabelle von (Name, Wert)-Paaren, -1 wenn nicht gefunden.
// FUNCTION: STTA 0x51ca20
int __cdecl pair_table_lookup_51ca20(const char** table, const char* name, int count) {
    for (int i = 0; i < count; i++) {
        if (_stricmp(table[i * 2], name) == 0) return reinterpret_cast<const int*>(table)[i * 2 + 1];
    }
    return -1;
}
RE_HOOK(0x51ca20, pair_table_lookup_51ca20, "53 8b 5c 24 10 55 56 33 f6");

// Löscht Bit 1 in allen Einträgen (0x94 Byte ab +0x70), deren Feld +0x4c gleich key ist; 1 wenn einer getroffen wurde.
// FUNCTION: STTA 0x51cba0
int __cdecl entries_clear_bit1_by_key_51cba0(uint8_t* obj, uint32_t key) {
    int hit = 0;
    uint8_t* b = at<uint8_t*>(at<uint8_t*>(obj, 0x2c), 8);
    uint8_t* c = at<uint8_t*>(b, 4);
    if (at<int>(c, 0x24) <= 0) return 0;
    uint8_t* p = c + 0x70;
    for (int i = 0; i < at<int>(at<uint8_t*>(b, 4), 0x24); i++, p += 0x94) {
        if ((at<uint32_t>(p, 0) & 2) && at<uint32_t>(p, 0x4c) == key) {
            hit = 1;
            at<uint32_t>(p, 0) &= ~2u;
        }
    }
    return hit;
}
RE_HOOK(0x51cba0, entries_clear_bit1_by_key_51cba0, "8b 44 24 04 56 57 33 f6 8b 48 2c");
