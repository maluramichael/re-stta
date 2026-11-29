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
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
}

// Gibt die Blöcke bei +0x10, +0xc, +8, +4, +0 und den Block selbst frei.
// FUNCTION: STTA 0x51e4b0
int __cdecl free_block_with_5_fields_51e4b0(void* p) {
    heap_free(at<void*>(p, 0x10));
    heap_free(at<void*>(p, 0xc));
    heap_free(at<void*>(p, 8));
    heap_free(at<void*>(p, 4));
    heap_free(at<void*>(p, 0));
    return heap_free(p);
}
RE_HOOK(0x51e4b0, free_block_with_5_fields_51e4b0, "56 8b 74 24 08 8b 46 10");

// ---- Welle 6, Paket 3 (65 bis 100 Byte)
namespace {
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const bt_fatal = re::orig<int __cdecl(const char*, ...)>(0x531f30);
void*& g_main_heap = re::global<void*>(0x869d3c);
}  // namespace

// Block size Byte aus dem Haupt-Heap, in Liste list+8 eingehängt, Feld +8 = key; bei Fehler bt_fatal und 0.
// FUNCTION: STTA 0x51b900
void* __cdecl list_alloc_with_key_51b900(uint8_t* list, int size, int key) {
    void* n = heap_alloc(g_main_heap, size);
    if (!n) {
        bt_fatal(reinterpret_cast<const char*>(0x58abb4), key, at<int>(list, 0));
        return nullptr;
    }
    list_push_back(list + 8, n);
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
    void* n = list_first(base + 0x18);
    while (n) {
        if (_stricmp(reinterpret_cast<const char*>(static_cast<uint8_t*>(n) + 0x30), name) == 0) return n;
        n = list_next(base + 0x18, n);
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

// ---- Welle 7, Paket 3 (101 bis 160 Byte)
namespace {
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int id)>(0x401740);
auto* const unit_type_entry = re::orig<char** __cdecl(int)>(0x49b770);
}  // namespace

// Holt den Text zu id (locale_get_string_offset(0, id)), legt ihn nach *out_str und sucht darin das erste ':'.
// *out_colon = Zeiger hinter dem ':' (0 wenn keins, dann Fehlermeldung über den Einheitentyp, außer der Text ist
// leer). Rückgabe: Index des ':' (sonst 0).
// FUNCTION: STTA 0x51e040
int __cdecl locale_split_colon_51e040(int id, const char** out_str, const char** out_colon) {
    int result = 0;
    *out_colon = nullptr;
    const char* s = locale_get_string_offset(0, id);
    *out_str = s;
    const int len = static_cast<int>(strlen(s));
    if (len != 0) {
        if (len > 0) {
            int i = 0;
            do {
                if (s[i] == ':') {
                    *out_colon = s + i + 1;
                    result = i;
                    break;
                }
                ++i;
            } while (i < len);
        }
        if (*out_colon == nullptr) {
            char** entry = unit_type_entry(id);
            bt_fatal(reinterpret_cast<const char*>(0x58ae7c), *entry);
        }
    }
    return result;
}
RE_HOOK(0x51e040, locale_split_colon_51e040, "53 8b 5c 24 10 55 8b 6c 24 0c 56 57");

// ---- Welle 8, Paket 8 (bis 250 Byte)
namespace {
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
const float& g_float_one = re::global<const float>(0x55c30c);   // 1.0
const float& g_volume_min = re::global<const float>(0x55c324);  // 0.0

// Nachricht 0x35fff mit den vier Werten des Eintrags idx aus der Tabelle 0x560990 und den Feldern +0x14/+0x18 von p2
// über die Methode +0x74 des Objekts ((p1+0x50)->0x74)->8.
int send_35fff_table(uint8_t* p1, uint8_t* p2, int idx) {
    int L[20] = {};
    uint8_t* iv = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(p1, 0x50), 0x74), 8);
    L[7] = at<int>(p2, 0x14);
    L[5] = 0x3f800000;
    L[8] = at<int>(p2, 0x18);
    L[6] = 0x3f800000;
    for (int k = 0; k < 4; k++) L[1 + k] = at<int>(table_560990_entry(idx), k * 4);
    L[0] = 0x35fff;
    at<int(__cdecl*)(void*, void*)>(iv, 0x74)(p1, L);
    return 1;
}
}  // namespace

// Setzt Feld +0xb30 auf mode und schaltet die Listen +0x2c/+0x30 aus; 0 schaltet Liste +0x2c ein, 1 Liste +0x30
// (dann +0xb34 = 1.0, +0xb38 = 0). Rückgabe: Ergebnis des letzten Listenaufrufs, sonst mode - 1.
// FUNCTION: STTA 0x51e0c0
int __cdecl set_mode_b30_51e0c0(uint8_t* p, int mode) {
    at<int>(p, 0xb30) = mode;
    input_dispatch_82f_all_4055b0(at<void*>(p, 0x2c), 0);
    input_dispatch_82f_all_4055b0(at<void*>(p, 0x30), 0);
    int m = at<int>(p, 0xb30);
    if (m == 0) return input_dispatch_82f_all_4055b0(at<void*>(p, 0x2c), 1);
    if (m - 1 != 0) return m - 1;
    at<int>(p, 0xb34) = 0x3f800000;
    at<int>(p, 0xb38) = 0;
    return input_dispatch_82f_all_4055b0(at<void*>(p, 0x30), 1);
}
RE_HOOK(0x51e0c0, set_mode_b30_51e0c0, "8b 44 24 08 56 8b 74 24 08 6a 00");

// Schlüsselbild-Bereich: erster und letzter Index (Schritt 0x10 Byte) mit lo < Schlüssel <= hi, lo = n*scale, hi = n*v
// (n = Feld +0x28, v auf 0..1 begrenzt). count == 0: *out_first = -1. Rückgabe: Zeiger auf das zuletzt beschriebene Ziel.
// FUNCTION: STTA 0x51c4e0
int __cdecl keyframe_index_range_51c4e0(uint8_t* obj, int* keys, int count, float scale, float v, int* out_first,
                                         int* out_last) {
    if (!(v >= g_volume_min)) v = 0.0f;
    else if (v > g_float_one) v = 1.0f;
    int first = -1, last = -1;
    if (count == 0) {
        *out_first = -1;
        return reinterpret_cast<int>(out_first);
    }
    const float n = static_cast<float>(at<int>(obj, 0x28));
    const int lo = static_cast<int>(n * scale);
    const int hi = static_cast<int>(n * v);
    for (int i = 0; i < count; i++, keys += 4) {
        const int key = *keys;
        if (key > lo) {
            if (key > hi) break;
            if (first == -1) first = i;
            last = i;
        }
    }
    *out_first = first;
    *out_last = last;
    return reinterpret_cast<int>(out_last);
}
RE_HOOK(0x51c4e0, keyframe_index_range_51c4e0, "d9 44 24 14 d8 1d 24 c3 55 00 53");

// Sucht in den Schlüsselbildern (Schritt stride Byte, Zeit im ersten Feld) das Paar um t = n*v (n = Feld +0x28,
// v auf 0..1 begrenzt): *out_lo/*out_hi = Indizes, Rückgabe = Anteil dazwischen. Vor dem ersten: 0, hinter dem letzten:
// 0 mit beiden Indizes count - 1. Keine Schlüsselbilder: bt_fatal.
// FUNCTION: STTA 0x51c3f0
double __cdecl keyframe_find_fraction_51c3f0(uint8_t* obj, uint8_t* keys, int count, float v, int* out_lo, int* out_hi,
                                              int stride) {
    if (!(v >= g_volume_min)) v = 0.0f;
    else if (v > g_float_one) v = 1.0f;
    if (count == 0) bt_fatal(reinterpret_cast<const char*>(0x58ae50));
    const int t = static_cast<int>(static_cast<float>(at<int>(obj, 0x28)) * v);
    int i = 0;
    double frac;
    int lo, hi;
    uint8_t* e = keys;
    bool found = false;
    if (count > 0) {
        do {
            const int key = at<int>(e, 0);
            if ((static_cast<uint32_t>(t) - static_cast<uint32_t>(key)) >> 31) {
                found = true;
                break;
            }
            i++;
            e += stride;
        } while (i < count);
    }
    if (found) {
        if (i == 0) {
            frac = g_volume_min;
            lo = hi = 0;
        } else {
            lo = i - 1;
            hi = i;
            const int k0 = at<int>(keys, lo * stride);
            const int num = t - k0;
            const int den = at<int>(e, 0) - k0;
            frac = static_cast<double>(num) / static_cast<double>(den);
        }
    } else if (i == count) {
        frac = g_volume_min;
        lo = hi = count - 1;
    } else {
        frac = v;
        std::memcpy(&lo, &v, 4);
        hi = lo;
    }
    *out_lo = lo;
    *out_hi = hi;
    return frac;
}
RE_HOOK(0x51c3f0, keyframe_find_fraction_51c3f0, "d9 44 24 10 d8 1d 24 c3 55 00");

// FUNCTION: STTA 0x51d490
int __cdecl send_35fff_table560990_7_51d490(uint8_t* p1, uint8_t* p2) { return send_35fff_table(p1, p2, 7); }
RE_HOOK(0x51d490, send_35fff_table560990_7_51d490, "83 ec 60 53 56 57 8b 7c 24 70");

// Setzt Bit 2 (4) in +0x20; für alle Knoten vom Typ 8 (+8) aller Listen jedes Eintrags (0x94 Byte ab +0x9c) wird der
// Name (+0x14) in der Paartabelle table gesucht und der Wert in +0xc abgelegt, bei Fehlschlag Bit 2 wieder gelöscht.
// Rückgabe: Anzahl bei +0x24 (oder die Flags, wenn Bit 2 schon gesetzt war).
// FUNCTION: STTA 0x51ca70
int __cdecl entries_resolve_type8_pairs_51ca70(uint8_t* p, const char** table, int count) {
    uint32_t f = at<uint32_t>(p, 0x20);
    if (f & 4) return static_cast<int>(f);
    at<uint32_t>(p, 0x20) = f | 4;
    if (at<int>(p, 0x24) <= 0) return at<int>(p, 0x24);
    uint8_t* b = p + 0x9c;
    for (int k = 0; k < at<int>(p, 0x24); k++, b += 0x94) {
        for (int j = 0; j < at<int>(b, 0); j++) {
            uint8_t* list = at<uint8_t*>(b, 0x18) + j * 0x10 + 8;
            for (uint8_t* n = static_cast<uint8_t*>(list_first(list)); n;
                 n = static_cast<uint8_t*>(list_next(list, n))) {
                if (at<int>(n, 8) == 8) {
                    const int r = pair_table_lookup_51ca20(table, at<const char*>(n, 0x14), count);
                    if (r == -1) at<uint32_t>(p, 0x20) &= ~4u;
                    else at<int>(n, 0xc) = r;
                }
            }
        }
    }
    return at<int>(p, 0x24);
}
RE_HOOK(0x51ca70, entries_resolve_type8_pairs_51ca70, "8b 4c 24 04 83 ec 08 8b 41 20");

// Setzt alle Einträge (0x94 Byte ab +0x70) zurück (Flags Bit 0 bis 2, Zähler/Zeiger 0, +0x1c = 1.0, Bit 0 in den
// Unterlisten bei +0x3c/+0x40/+0x44); bei Flag 0x10 wird der Eintrag mit dem Namen bei -0x20 in +0x48 verknüpft.
// FUNCTION: STTA 0x51ba80
int __cdecl entries_reset_51ba80(uint8_t* p) {
    for (int k = 0; k < at<int>(p, 0x24); k++) {
        uint8_t* e = p + 0x70 + k * 0x94;
        at<uint32_t>(e, 0) &= ~7u;
        at<int>(e, 4) = 0;
        at<int>(e, 8) = 0;
        at<int>(e, 0xc) = 0;
        at<int>(e, 0x18) = 0;
        at<int>(e, 0x14) = 0;
        at<int>(e, 0x10) = 0;
        at<int>(e, 0x1c) = 0x3f800000;
        at<int>(e, 0x30) = 0;
        at<int>(e, 0x34) = 0;
        at<int>(e, 0x38) = 0;
        for (int i = 0; i < at<int>(e, 0x24); i++) at<uint32_t>(at<uint8_t*>(e, 0x3c) + i * 0x2c, 4) &= ~1u;
        for (int i = 0; i < at<int>(e, 0x28); i++) at<uint32_t>(at<uint8_t*>(e, 0x40) + i * 0x28, 4) &= ~1u;
        for (int i = 0; i < at<int>(e, 0x2c); i++) at<uint32_t>(at<uint8_t*>(e, 0x44) + i * 0x10, 4) &= ~1u;
        if (at<uint32_t>(e, 0) & 0x10) {
            uint8_t* t =
                reinterpret_cast<uint8_t*>(table_entry_by_name_51bb70(p, reinterpret_cast<const char*>(e - 0x20)));
            at<void*>(e, 0x48) = t;
            at<uint32_t>(t, 0x40) |= 8;
        }
    }
    return at<int>(p, 0x24);
}
RE_HOOK(0x51ba80, entries_reset_51ba80, "53 55 8b 6c 24 0c 33 db 89 5c 24 0c");

// Legt über das Objekt aus 0x5b7ee4 (Nachricht 0x1c13) einen Effekt an (Werte fest, Position aus *pos, Wert aus
// Tabelle 0x5bb148[6]); Ergebnis in +0x84. Ohne Tabellenwert oder pos wird nichts getan.
// FUNCTION: STTA 0x51a680
int __cdecl dispatch_1c13_store_84_51a680(uint8_t* p1, const int* pos) {
    const int tv = table_5bb148_int(6);
    if (tv == 0 || pos == nullptr) return tv;
    int L[0x74 / 4 + 1] = {};
    auto at_n = [&](int n) -> int& { return L[(0x74 - n) / 4]; };
    at_n(0x70) = pos[0];
    at_n(0x6c) = pos[1];
    at_n(0x68) = pos[2];
    at_n(0x40) = 0x40000000;
    at_n(0x48) = 0x40accccd;
    at_n(0x4c) = 0x3e19999a;
    at_n(0x3c) = 0x3e99999a;
    at_n(0x44) = 0x3ecccccd;
    at_n(0x58) = 0;
    at_n(0x54) = 0;
    at_n(0x50) = 0x3f800000;
    at_n(0x34) = tv;
    at_n(0x30) = 0x10;
    at_n(0x2c) = 0x41c80000;
    at_n(0x28) = 0x40900000;
    at_n(0x10) = 0xc0800000;
    at_n(0x0c) = 0x40800000;
    at_n(0x18) = 0x3ecccccd;
    at_n(0x08) = 0x3fe00000;
    at_n(0x74) = 0x2e2;
    const int r = input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(L), 0);
    at<int>(p1, 0x84) = r;
    return r;
}
RE_HOOK(0x51a680, dispatch_1c13_store_84_51a680, "83 ec 74 6a 06 e8 66 45 fe ff");

// Gibt Block p (Einträge 0x94 Byte ab +0xb0 mit Blöcken bei -4, +0 und Listen bei +4) und p selbst frei.
// FUNCTION: STTA 0x51b960
int __cdecl free_entries_and_self_51b960(uint8_t* p) {
    if (p == nullptr) return 0;
    uint8_t* b = p + 0xb0;
    for (int k = 0; k < at<int>(p, 0x24); k++, b += 0x94) {
        if (at<void*>(b, -4)) heap_free(at<void*>(b, -4));
        if (at<void*>(b, 0)) heap_free(at<void*>(b, 0));
        if (at<uint8_t*>(b, 4)) {
            for (int j = 0; j < at<int>(b, -0x14); j++) {
                uint8_t* list = at<uint8_t*>(b, 4) + j * 0x10 + 8;
                void* n = list_first(list);
                while (n) {
                    void* next = list_next(list, n);
                    heap_free(n);
                    n = next;
                }
            }
            heap_free(at<void*>(b, 4));
        }
    }
    return heap_free(p);
}
RE_HOOK(0x51b960, free_entries_and_self_51b960, "83 ec 0c 56 57 8b 7c 24 18 33 f6");

// ---- Welle 9, Paket 8 (bis 300 Byte)
namespace {
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const node_acquire_491fa0 = re::orig<void* __cdecl(void*, int, int*, int, uint32_t)>(0x491fa0);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);

// Gibt den Knoten im Slot (p + off + idx * 4) frei und leert den Slot.
void release_slot(uint8_t* p, int idx, int off) {
    int& slot = at<int>(p, off + idx * 4);
    if (slot != 0) {
        node_release_492030(reinterpret_cast<void*>(slot));
        slot = 0;
    }
}

// Legt den Knoten im Slot an, falls leer. Gibt den Slotwert zurück (EAX am Ende).
int acquire_slot(int a1, uint8_t* p, int idx, int off) {
    int& slot = at<int>(p, off + idx * 4);
    if (slot == 0) {
        slot = reinterpret_cast<int>(
            node_acquire_491fa0(reinterpret_cast<void*>(global_5b7f1c_get()), a1, nullptr, idx, 1));
    }
    return slot;
}

// Tabelleneintrag (13 Stapelwörter): id, Funktion, 4 oder 8, Größe, 0, danach n Bytes ab Wort 5 (Rest 0).
int register_entry(int id, int fn, int w2, int size, const void* tail, int n) {
    int w[13] = {id, fn, w2, size, 0};
    if (tail) memcpy(&w[5], tail, n);
    return table_entry_set_537960(w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8], w[9], w[10], w[11], w[12]) != 0;
}
}  // namespace

// Gibt den Knoten im Slot frei und leert ihn. EAX am Ende: 0 (Slot leer) oder Ergebnis des Aufrufs (void), also 0.
// FUNCTION: STTA 0x513fb0
int __cdecl node_slot_release_34_513fb0(uint8_t* p, int idx) {
    release_slot(p, idx, 0x34);
    return 0;
}
RE_HOOK(0x513fb0, node_slot_release_34_513fb0, "56 8b 74 24 08 57 8b 7c 24 10");

// FUNCTION: STTA 0x5165f0
int __cdecl node_slot_release_30_5165f0(uint8_t* p, int idx) {
    release_slot(p, idx, 0x30);
    return 0;
}
RE_HOOK(0x5165f0, node_slot_release_30_5165f0, "56 8b 74 24 08 57 8b 7c 24 10");

// FUNCTION: STTA 0x516de0
int __cdecl node_slot_release_20_516de0(uint8_t* p, int idx) {
    release_slot(p, idx, 0x20);
    return 0;
}
RE_HOOK(0x516de0, node_slot_release_20_516de0, "56 8b 74 24 08 57 8b 7c 24 10");

// Wie oben, danach: ist der andere Slot (idx == 0 ? 1 : 0) leer, wird das Feld +0x68 gelöscht. Gibt (idx == 0) zurück.
// FUNCTION: STTA 0x511ae0
int __cdecl node_slot_release_30_clear_68_511ae0(uint8_t* p, int idx) {
    release_slot(p, idx, 0x30);
    const int other = (idx == 0);
    if (at<int>(p, 0x30 + other * 4) == 0) at<int>(p, 0x68) = 0;
    return other;
}
RE_HOOK(0x511ae0, node_slot_release_30_clear_68_511ae0, "56 8b 74 24 08 57 8b 7c 24 10");

// FUNCTION: STTA 0x518cb0
int __cdecl node_slot_release_38_clear_70_518cb0(uint8_t* p, int idx) {
    release_slot(p, idx, 0x38);
    const int other = (idx == 0);
    if (at<int>(p, 0x38 + other * 4) == 0) at<int>(p, 0x70) = 0;
    return other;
}
RE_HOOK(0x518cb0, node_slot_release_38_clear_70_518cb0, "56 8b 74 24 08 57 8b 7c 24 10");

// FUNCTION: STTA 0x51a640
int __cdecl node_slot_release_2c_clear_64_51a640(uint8_t* p, int idx) {
    release_slot(p, idx, 0x2c);
    const int other = (idx == 0);
    if (at<int>(p, 0x2c + other * 4) == 0) at<int>(p, 0x64) = 0;
    return other;
}
RE_HOOK(0x51a640, node_slot_release_2c_clear_64_51a640, "56 8b 74 24 08 57 8b 7c 24 10");

// Slot anlegen, danach 0.15f (0x3e19999a) in ein Feld je nach idx. Gibt den Slotwert zurück.
// FUNCTION: STTA 0x516d90
int __cdecl node_slot_acquire_20_516d90(int a1, uint8_t* p, int idx) {
    const int r = acquire_slot(a1, p, idx, 0x20);
    at<uint32_t>(p, idx == 0 ? 0x7c : 0x80) = 0x3e19999a;
    return r;
}
RE_HOOK(0x516d90, node_slot_acquire_20_516d90, "56 8b 74 24 10 57 8b 7c 24 10");

// FUNCTION: STTA 0x513f60
int __cdecl node_slot_acquire_34_513f60(int a1, uint8_t* p, int idx) {
    const int r = acquire_slot(a1, p, idx, 0x34);
    at<uint32_t>(p, idx == 0 ? 0x88 : 0x8c) = 0x3e19999a;
    return r;
}
RE_HOOK(0x513f60, node_slot_acquire_34_513f60, "56 8b 74 24 10 57 8b 7c 24 10");

// FUNCTION: STTA 0x5165a0
int __cdecl node_slot_acquire_30_5165a0(int a1, uint8_t* p, int idx) {
    const int r = acquire_slot(a1, p, idx, 0x30);
    at<uint32_t>(p, idx == 0 ? 0x8c : 0x90) = 0x3e19999a;
    return r;
}
RE_HOOK(0x5165a0, node_slot_acquire_30_5165a0, "56 8b 74 24 10 57 8b 7c 24 10");

// Wie oben, zusätzlich ein Feld = 1 und ein Feld = 0.75f (0x3f400000).
// FUNCTION: STTA 0x51a5d0
int __cdecl node_slot_acquire_2c_51a5d0(int a1, uint8_t* p, int idx) {
    const int r = acquire_slot(a1, p, idx, 0x2c);
    at<uint32_t>(p, idx == 0 ? 0x74 : 0x78) = 0x3e19999a;
    at<int>(p, 0x64) = 1;
    at<uint32_t>(p, 0x5c) = 0x3f400000;
    return r;
}
RE_HOOK(0x51a5d0, node_slot_acquire_2c_51a5d0, "56 8b 74 24 0c 57 8b 7c 24 14");

// FUNCTION: STTA 0x518c40
int __cdecl node_slot_acquire_38_518c40(int a1, uint8_t* p, int idx) {
    const int r = acquire_slot(a1, p, idx, 0x38);
    at<uint32_t>(p, idx == 0 ? 0x7c : 0x80) = 0x3e19999a;
    at<int>(p, 0x70) = 1;
    at<uint32_t>(p, 0x68) = 0x3f400000;
    return r;
}
RE_HOOK(0x518c40, node_slot_acquire_38_518c40, "56 8b 74 24 0c 57 8b 7c 24 14");

// FUNCTION: STTA 0x511a70
int __cdecl node_slot_acquire_30_511a70(int a1, uint8_t* p, int idx) {
    const int r = acquire_slot(a1, p, idx, 0x30);
    at<uint32_t>(p, idx == 0 ? 0x90 : 0x94) = 0x3e19999a;
    at<int>(p, 0x68) = 1;
    at<uint32_t>(p, 0x6c) = 0x3f400000;
    return r;
}
RE_HOOK(0x511a70, node_slot_acquire_30_511a70, "56 8b 74 24 0c 57 8b 7c 24 14");

// Tabelleneintrag 0x29 (Funktion 0x51cc70, Größe 0xb4c) anmelden. 1 bei Erfolg.
// FUNCTION: STTA 0x51cc10
int __cdecl table_register_29_51cc10() { return register_entry(0x29, 0x51cc70, 8, 0xb4c, nullptr, 0); }
RE_HOOK(0x51cc10, table_register_29_51cc10, "83 ec 34 56 57 83 ec 34 33 c0 b9 0d");

// FUNCTION: STTA 0x51e4f0
int __cdecl table_register_2a_51e4f0() { return register_entry(0x2a, 0x51e550, 8, 0x310, nullptr, 0); }
RE_HOOK(0x51e4f0, table_register_2a_51e4f0, "83 ec 34 56 57 83 ec 34 33 c0 b9 0d");

// Eintrag 0x73 mit dem Namen "SSRetrievalBoatExplode" (23 Byte ab 0x58a8f0).
// FUNCTION: STTA 0x51a770
int __cdecl table_register_73_51a770() {
    return register_entry(0x73, 0x51a7e0, 4, 0x20, reinterpret_cast<const void*>(0x58a8f0), 23);
}
RE_HOOK(0x51a770, table_register_73_51a770, "83 ec 34 56 57 b9 05 00 00 00");

// FUNCTION: STTA 0x511b20
int __cdecl table_register_3d_511b20() {
    return register_entry(0x3d, 0x511db0, 4, 0xb8, reinterpret_cast<const void*>(0x58a2b8), 12);
}
RE_HOOK(0x511b20, table_register_3d_511b20, "83 ec 34 8b 0d bc a2 58 00");

// FUNCTION: STTA 0x514430
int __cdecl table_register_75_514430() {
    return register_entry(0x75, 0x514590, 4, 0xc0, reinterpret_cast<const void*>(0x58a4f0), 12);
}
RE_HOOK(0x514430, table_register_75_514430, "83 ec 34 8b 0d f4 a4 58 00");

// FUNCTION: STTA 0x514520
int __cdecl table_register_b8_514520() {
    return register_entry(0xb8, 0x516620, 4, 0x94, reinterpret_cast<const void*>(0x58a508), 9);
}
RE_HOOK(0x514520, table_register_b8_514520, "83 ec 34 8b 0d 0c a5 58 00");

// FUNCTION: STTA 0x5173c0
int __cdecl table_register_bb_5173c0() {
    return register_entry(0xbb, 0x517430, 4, 0x84, reinterpret_cast<const void*>(0x58a764), 12);
}
RE_HOOK(0x5173c0, table_register_bb_5173c0, "83 ec 34 8b 0d 68 a7 58 00");

// FUNCTION: STTA 0x518cf0
int __cdecl table_register_72_518cf0() {
    return register_entry(0x72, 0x518d70, 4, 0x88, reinterpret_cast<const void*>(0x58a8bc), 16);
}
RE_HOOK(0x518cf0, table_register_72_518cf0, "83 ec 34 a1 bc a8 58 00");

// Eintrag 0x3c mit dem Namen "SSDropShip" (11 Byte ab 0x58a2c4), Funktion 0x512180.
// FUNCTION: STTA 0x511b90
int __cdecl table_register_3c_511b90() {
    return register_entry(0x3c, 0x512180, 4, 0xb8, reinterpret_cast<const void*>(0x58a2c4), 11);
}
RE_HOOK(0x511b90, table_register_3c_511b90, "83 ec 34 a1 c4 a2 58 00");

// FUNCTION: STTA 0x5144a0
int __cdecl table_register_74_5144a0() {
    return register_entry(0x74, 0x514780, 4, 0xc0, reinterpret_cast<const void*>(0x58a4fc), 11);
}
RE_HOOK(0x5144a0, table_register_74_5144a0, "83 ec 34 a1 fc a4 58 00");

// Eintrag 0x3e mit dem Namen "SSDropShipExplode" (18 Byte ab 0x58a3a0).
// FUNCTION: STTA 0x5141d0
int __cdecl table_register_3e_5141d0() {
    return register_entry(0x3e, 0x514260, 4, 0x20, reinterpret_cast<const void*>(0x58a3a0), 18);
}
RE_HOOK(0x5141d0, table_register_3e_5141d0, "83 ec 34 8b 0d a4 a3 58 00");

// Kubische Bézier-Kurve in Bernstein-Form je Komponente x, y, z (Stützpunkte aus dem Objekt p1, t = Parameter),
// Ergebnis nach p2[0..2]. Als naked asm, damit die x87-Rechnung bitgleich bleibt.
// FUNCTION: STTA 0x51c5a0
__declspec(naked) int __cdecl curve_eval_51c5a0(const void* p1, float* p2, float t) {
    __asm {
        sub esp, 0x18
        mov eax, [esp + 0x1c]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x24]
        mov ecx, [eax + 0x2c]
        mov edx, [eax]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x24]
        sub ecx, edx
        mov [esp + 0x1c], ecx
        mov ecx, [esp + 0x20]
        fild dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c554]
        fld st(0)
        fmul dword ptr [eax + 0x34]
        fadd dword ptr [eax + 0x4c]
        fstp dword ptr [esp]
        fld st(0)
        fmul dword ptr [eax + 0x38]
        fadd dword ptr [eax + 0x50]
        fstp dword ptr [esp + 4]
        fld st(0)
        fmul dword ptr [eax + 0x3c]
        fadd dword ptr [eax + 0x54]
        fstp dword ptr [esp + 8]
        fld st(0)
        fmul dword ptr [eax + 0x14]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0xc]
        fld st(0)
        fmul dword ptr [eax + 0x18]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [eax + 0x1c]
        fadd dword ptr [eax + 0x28]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c340]
        fld st(2)
        fmul dword ptr ds:[0x55c340]
        fld st(4)
        fmul dword ptr [eax + 0x20]
        fld st(2)
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fmul st, st(5)
        fld st(1)
        fmul dword ptr [esp]
        faddp st(1), st
        fmul st, st(5)
        fld st(4)
        fmul dword ptr [eax + 0x4c]
        fmul dword ptr [esp + 0x24]
        faddp st(1), st
        fstp dword ptr [ecx]
        fld st(4)
        fmul dword ptr [eax + 0x24]
        fld st(2)
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fmul st, st(5)
        fld st(1)
        fmul dword ptr [esp + 4]
        faddp st(1), st
        fmul st, st(5)
        fld st(4)
        fmul dword ptr [eax + 0x50]
        fmul dword ptr [esp + 0x24]
        faddp st(1), st
        fstp dword ptr [ecx + 4]
        fld st(4)
        fmul dword ptr [eax + 0x28]
        fxch st(2)
        fmul st, st(3)
        faddp st(2), st
        fxch st(1)
        fmul st, st(4)
        fxch st(1)
        fmul dword ptr [esp + 8]
        faddp st(1), st
        fmul st, st(3)
        fxch st(2)
        fmul dword ptr [eax + 0x54]
        fmul dword ptr [esp + 0x24]
        faddp st(2), st
        fxch st(1)
        fstp dword ptr [ecx + 8]
        fstp st(0)
        fstp st(0)
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x51c5a0, curve_eval_51c5a0, "83 ec 18 8b 44 24 1c");
