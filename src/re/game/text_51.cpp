// Nachbauten aus dem Adressbereich 0x510000 bis 0x51ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

namespace {
int& g_5bb1a0 = re::global<int>(0x5bb1a0);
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
    int& g = g_5bb1a0;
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

// ---- Paket w10_8
namespace {
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const obj_set_flag4_list_4056a0 = re::orig<int __cdecl(void*, int)>(0x4056a0);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);
int& g_5cee08 = re::global<int>(0x5cee08);
}  // namespace

// Setzt +0x2d8 = 2 und +0x300 = 0 (mit Flag 4 der Liste +0x24 gelöscht), wenn der Name (+0x14)->4 einer von zwei festen
// Texten ist oder 0x5cee08 != 0, sonst +0x300 = 1; danach Flag 4 des Objekts 0x11 in der Liste
// (((p+4)->0x10)->0x10)->0x34 setzen. Rückgabe wie EAX: alter Bitwert.
// FUNCTION: STTA 0x51fd40
uint32_t __cdecl obj_mode_init_51fd40(uint8_t* p) {
    at(p, 0x2d8) = 2;
    const char* name = at<const char*>(at<uint8_t*>(p, 0x14), 4);
    bool same = strcmpi_crt(reinterpret_cast<const char*>(0x58b214), name) == 0;
    if (!same) same = strcmpi_crt(reinterpret_cast<const char*>(0x56d458), at<const char*>(at<uint8_t*>(p, 0x14), 4)) == 0;
    if (same || g_5cee08 != 0) {
        at(p, 0x300) = 0;
        obj_set_flag4_list_4056a0(at<void*>(p, 0x24), 0);
    } else {
        at(p, 0x300) = 1;
    }
    uint8_t* l = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(p, 4), 0x10), 0x10);
    void* o = list_find_obj_by_10_405530(at<void*>(l, 0x34), 0x11);
    return obj_set_flag4_4056e0(o, 1);
}
RE_HOOK(0x51fd40, obj_mode_init_51fd40, "56 8b 74 24 08 8b 46 14");

// ---- Paket w11_11
namespace {
auto* const table_instance_new_5379f0 = re::orig<uint8_t* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const global_5bb1a0_get = re::orig<int __cdecl()>(0x51ac80);
auto* const list_find_5b3c04_493c70 = re::orig<void* __cdecl(int)>(0x493c70);
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, int, uint32_t, int, int, int, int, int, int, const int*)>(0x493ca0);
auto* const table_entry_register_f4_50f6b0 = re::orig<int __cdecl()>(0x50f6b0);
auto* const table_entry_register_76_50fe50 = re::orig<int __cdecl()>(0x50fe50);
auto* const table_entry_register_77_50fdd0 = re::orig<int __cdecl()>(0x50fdd0);
auto* const table_entry_init_id40_500c20 = re::orig<int __cdecl()>(0x500c20);
auto* const table_entry_init_id41_5010b0 = re::orig<int __cdecl()>(0x5010b0);
auto* const table_entry_init_id42_501360 = re::orig<int __cdecl()>(0x501360);
auto* const table_entry_init_id43_502280 = re::orig<int __cdecl()>(0x502280);
auto* const table_entry_init_id44_502410 = re::orig<int __cdecl()>(0x502410);
auto* const table_entry_init_id45_502860 = re::orig<int __cdecl()>(0x502860);
auto* const table_entry_init_id47_502dc0 = re::orig<int __cdecl()>(0x502dc0);
auto* const table_entry_init_id48_503220 = re::orig<int __cdecl()>(0x503220);
auto* const table_entry_init_id49_5033c0 = re::orig<int __cdecl()>(0x5033c0);
auto* const table_entry_register_4a_509c10 = re::orig<int __cdecl()>(0x509c10);
auto* const table_entry_register_4b_509ee0 = re::orig<int __cdecl()>(0x509ee0);
auto* const table_entry_register_4c_50a150 = re::orig<int __cdecl()>(0x50a150);
auto* const table_entry_register_4d_508e20 = re::orig<int __cdecl()>(0x508e20);
auto* const table_entry_register_4e_509110 = re::orig<int __cdecl()>(0x509110);
auto* const table_entry_register_4f_5096f0 = re::orig<int __cdecl()>(0x5096f0);
auto* const table_entry_register_52_509990 = re::orig<int __cdecl()>(0x509990);
auto* const table_entry_init_id66_503780 = re::orig<int __cdecl()>(0x503780);
auto* const table_entry_init_id67_504020 = re::orig<int __cdecl()>(0x504020);
auto* const table_entry_init_id50_506040 = re::orig<int __cdecl()>(0x506040);
auto* const table_entry_init_id51_5046f0 = re::orig<int __cdecl()>(0x5046f0);
auto* const table_entry_init_id53_506f30 = re::orig<int __cdecl()>(0x506f30);
auto* const table_entry_register_54_508250 = re::orig<int __cdecl()>(0x508250);
auto* const table_entry_init_id55_5072e0 = re::orig<int __cdecl()>(0x5072e0);
auto* const table_entry_init_id56_5075d0 = re::orig<int __cdecl()>(0x5075d0);
auto* const table_entry_init_id57_507960 = re::orig<int __cdecl()>(0x507960);
auto* const table_entry_init_id58_507bf0 = re::orig<int __cdecl()>(0x507bf0);
auto* const table_entry_init_id59_507e80 = re::orig<int __cdecl()>(0x507e80);
auto* const table_entry_init_ide6_506500 = re::orig<int __cdecl()>(0x506500);
auto* const table_entry_init_ide8_5069f0 = re::orig<int __cdecl()>(0x5069f0);
auto* const table_entry_init_id5b_5062a0 = re::orig<int __cdecl()>(0x5062a0);
auto* const table_entry_init_id5c_5015a0 = re::orig<int __cdecl()>(0x5015a0);
auto* const table_entry_init_id5d_5017c0 = re::orig<int __cdecl()>(0x5017c0);
auto* const table_entry_init_id5e_501b50 = re::orig<int __cdecl()>(0x501b50);
auto* const table_entry_init_id5f_501ca0 = re::orig<int __cdecl()>(0x501ca0);
auto* const table_entry_init_id60_501e50 = re::orig<int __cdecl()>(0x501e50);
auto* const table_entry_init_id61_502030 = re::orig<int __cdecl()>(0x502030);
auto* const table_entry_register_62_5084b0 = re::orig<int __cdecl()>(0x5084b0);
auto* const table_entry_register_63_508660 = re::orig<int __cdecl()>(0x508660);
auto* const table_entry_register_64_508880 = re::orig<int __cdecl()>(0x508880);
auto* const table_entry_register_65_508b70 = re::orig<int __cdecl()>(0x508b70);
auto* const table_entry_register_69_50aa00 = re::orig<int __cdecl()>(0x50aa00);
auto* const table_entry_register_6a_50aca0 = re::orig<int __cdecl()>(0x50aca0);
auto* const table_entry_register_e7_50a4b0 = re::orig<int __cdecl()>(0x50a4b0);
auto* const table_entry_register_6c_50b130 = re::orig<int __cdecl()>(0x50b130);
auto* const table_entry_register_f9_50b370 = re::orig<int __cdecl()>(0x50b370);
auto* const table_entry_register_fa_50b400 = re::orig<int __cdecl()>(0x50b400);
auto* const table_entry_register_6d_50c300 = re::orig<int __cdecl()>(0x50c300);
auto* const table_entry_register_6e_50cb90 = re::orig<int __cdecl()>(0x50cb90);
auto* const table_entry_register_6f_50d0a0 = re::orig<int __cdecl()>(0x50d0a0);
auto* const table_entry_register_70_50bf10 = re::orig<int __cdecl()>(0x50bf10);
auto* const table_entry_register_71_50c0a0 = re::orig<int __cdecl()>(0x50c0a0);
auto* const table_entry_init_id1d_4ecbf0 = re::orig<int __cdecl()>(0x4ecbf0);
auto* const table_entry_register_79_50d340 = re::orig<int __cdecl()>(0x50d340);
}  // namespace

// Legt Instanz 0x1e der Tabellenvorlage an (Parent = a) und merkt sie in 0x5bb1a0. Rückgabe: Instanz gesetzt.
// FUNCTION: STTA 0x51ac20
int __cdecl table_instance_new_1e_51ac20(void* a) {
    uint8_t* r = table_instance_new_5379f0(0x1e, a, 0, 0, 0);
    g_5bb1a0 = reinterpret_cast<int>(r);
    return r != nullptr;
}
RE_HOOK(0x51ac20, table_instance_new_1e_51ac20, "33 c9 33 c0 51 50 8b 44 24 0c");

// Legt Instanz 0x1f an: Parent ist das Objekt aus 0x5bb1a0, a und ein Zeiger auf {b, c} gehen als weitere Argumente mit.
// FUNCTION: STTA 0x51ba50
uint8_t* __cdecl table_instance_new_1f_51ba50(int a, int b, int c) {
    int local[2] = {b, c};
    int g = global_5bb1a0_get();
    return table_instance_new_5379f0(0x1f, reinterpret_cast<void*>(g), 0, a, reinterpret_cast<int>(local));
}
RE_HOOK(0x51ba50, table_instance_new_1f_51ba50, "83 ec 08 8b 4c 24 14 8b 44 24 10");

// Eintrag zur id in der Liste 0x5b3c04 suchen, sonst je nach Modus (1: Typ 3 mit 12.0, 2/3/5: Typ 5, 4: Typ 3, sonst Typ 4)
// per entry_create anlegen. Ergebnis geht nach *out und zurück. Ohne id wird *out auf 0 gesetzt.
// FUNCTION: STTA 0x511c10
int __cdecl entry_find_or_create_511c10(int id, int* out, int mode) {
    if (id == 0) {
        if (out) *out = 0;
        return reinterpret_cast<int>(out);
    }
    if (!out) return 0;
    int found = reinterpret_cast<int>(list_find_5b3c04_493c70(id));
    *out = found;
    if (found != 0) return found;
    const int local[2] = {0, static_cast<int>(0xbf800000)};
    int type = 4;
    int size = 0x41000000;
    switch (static_cast<uint32_t>(mode - 1)) {
        case 0: type = 3; size = 0x41400000; break;
        case 1: type = 5; break;
        case 2: type = 5; break;
        case 3: type = 3; break;
        case 4: type = 5; break;
        default: break;
    }
    int e = reinterpret_cast<int>(
        entry_create_493ca0(type, id, 0x701, size, 0x3dcccccd, 0x41700000, 0x431b0000, 0, 0, local));
    *out = e;
    return e;
}
RE_HOOK(0x511c10, entry_find_or_create_511c10, "83 ec 08 56 57 8b 7c 24 14 85 ff");

// Registriert die Tabelleneinträge 0x1e und 0x1f und ruft dann alle Registrierfunktionen der Objekttypen auf; setzt 0x5bb1a0 auf 0.
// Rückgabe: 1, bei Fehlschlag eines der beiden ersten Einträge 0.
// FUNCTION: STTA 0x51aa30
int __cdecl tables_register_all_51aa30() {
    if (!register_entry(0x1e, 0x51ac90, 4, 4, nullptr, 0)) return 0;
    if (!register_entry(0x1f, 0x51bbc0, 4, 0x34, nullptr, 0)) return 0;
    table_register_3c_511b90();
    table_register_3d_511b20();
    table_register_3e_5141d0();
    table_entry_register_f4_50f6b0();
    table_register_72_518cf0();
    table_register_73_51a770();
    table_register_74_5144a0();
    table_register_75_514430();
    table_entry_register_76_50fe50();
    table_entry_register_77_50fdd0();
    table_entry_init_id40_500c20();
    table_entry_init_id41_5010b0();
    table_entry_init_id42_501360();
    table_entry_init_id43_502280();
    table_entry_init_id44_502410();
    table_entry_init_id45_502860();
    table_entry_init_id47_502dc0();
    table_entry_init_id48_503220();
    table_entry_init_id49_5033c0();
    table_entry_register_4a_509c10();
    table_entry_register_4b_509ee0();
    table_entry_register_4c_50a150();
    table_entry_register_4d_508e20();
    table_entry_register_4e_509110();
    table_entry_register_4f_5096f0();
    table_entry_register_52_509990();
    table_entry_init_id66_503780();
    table_entry_init_id67_504020();
    table_entry_init_id50_506040();
    table_entry_init_id51_5046f0();
    table_entry_init_id53_506f30();
    table_entry_register_54_508250();
    table_entry_init_id55_5072e0();
    table_entry_init_id56_5075d0();
    table_entry_init_id57_507960();
    table_entry_init_id58_507bf0();
    table_entry_init_id59_507e80();
    table_entry_init_ide6_506500();
    table_entry_init_ide8_5069f0();
    table_entry_init_id5b_5062a0();
    table_entry_init_id5c_5015a0();
    table_entry_init_id5d_5017c0();
    table_entry_init_id5e_501b50();
    table_entry_init_id5f_501ca0();
    table_entry_init_id60_501e50();
    table_entry_init_id61_502030();
    table_entry_register_62_5084b0();
    table_entry_register_63_508660();
    table_entry_register_64_508880();
    table_entry_register_65_508b70();
    table_entry_register_69_50aa00();
    table_entry_register_6a_50aca0();
    table_entry_register_e7_50a4b0();
    table_entry_register_6c_50b130();
    table_entry_register_f9_50b370();
    table_entry_register_fa_50b400();
    table_entry_register_6d_50c300();
    table_entry_register_6e_50cb90();
    table_entry_register_6f_50d0a0();
    table_entry_register_70_50bf10();
    table_entry_register_71_50c0a0();
    table_entry_init_id1d_4ecbf0();
    table_entry_register_79_50d340();
    g_5bb1a0 = 0;
    return 1;
}
RE_HOOK(0x51aa30, tables_register_all_51aa30, "83 ec 34 53 56 57 33 db 83 ec 34");

// ---- Paket w13_8
namespace {
auto* const node_recycle_to_pool_493de0 = re::orig<int __cdecl(void*)>(0x493de0);
}  // namespace

// Sucht den Knoten zu key (list_find_5b3c04) und gibt ihn über node_recycle_to_pool frei. Rückgabe wie EAX: Ergebnis des
// Aufrufs, sonst 0.
// FUNCTION: STTA 0x511d90
int __cdecl node_recycle_by_key_511d90(int key) {
    if (!key) return 0;
    void* const n = list_find_5b3c04_493c70(key);
    if (!n) return 0;
    return node_recycle_to_pool_493de0(n);
}
RE_HOOK(0x511d90, node_recycle_by_key_511d90, "8b 44 24 04 85 c0 74 14 50");

// ---- Paket w14_7: Interpolation von Quaternionen, Zeichenlisten, Debriefing-Platoons, Nachrichtenbehandlung
namespace {
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const message_deliver = re::orig<int __cdecl(int, int, int, int, int)>(0x537db0);
auto* const timer_delete = re::orig<int __cdecl(int)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(int, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(int, int, int, int, int)>(0x538140);
auto* const event_insert_type_field_5421a0 = re::orig<int __cdecl(int, int, int, const void*, const void*)>(0x5421a0);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, int, float, float, float, uint32_t)>(0x5386a0);
auto* const text_draw_until_width_538c40 = re::orig<int __cdecl(int, int, int, float, float, float, float, float, uint32_t)>(0x538c40);
auto* const text_lines_draw_limited_538cd0 = re::orig<int __cdecl(int, int, float, float, float, float, int)>(0x538cd0);
int& g_58af28 = re::global<int>(0x58af28);
int& g_58af34 = re::global<int>(0x58af34);
auto* const obj_free_with_slots_4aee70 = re::orig<int __cdecl(int)>(0x4aee70);
auto* const slots_swap_best_count6_all_4b0850 = re::orig<int __cdecl(int)>(0x4b0850);
auto* const copy_next_name_d8_4b1700 = re::orig<int __cdecl(int)>(0x4b1700);
auto* const slots164_free_unrevalidated_4b1600 = re::orig<int __cdecl(int)>(0x4b1600);
auto* const global_5bb1a8_addr = re::orig<void* __cdecl()>(0x52b930);
auto* const fn_4afa00 = re::orig<int __cdecl(int, void*)>(0x4afa00);
auto* const platoon_clone_4b14f0 = re::orig<int __cdecl(int)>(0x4b14f0);
auto* const sub_51fad0 = re::orig<int __cdecl(void*)>(0x51fad0);
auto* const score_rating_4b18f0 = re::orig<int __cdecl(int, int, const void*)>(0x4b18f0);
auto* const slots164_add_random_entries_4b0350 = re::orig<int __cdecl(int, int)>(0x4b0350);

const char* str_51(uint32_t a) { return reinterpret_cast<const char*>(a); }
const void* addr_51(uint32_t a) { return reinterpret_cast<const void*>(a); }
// Ganzzahlfeld als float (FILD/FSTP)
float itof_51(void* p, int off) { return static_cast<float>(at(p, off)); }
}  // namespace

// Kugelförmige Interpolation (slerp) zweier Vierervektoren a, b mit Parameter t nach out. Skalarprodukt + 1.0 <= Grenze
// 0x55c7c0: Sonderfall (b wird um eine Achse gedreht, Sinus mit 0x55c3c0); 1.0 - Skalarprodukt <= Grenze: lineare
// Gewichte (1 - t, t); sonst Winkel über 0x54e1c0 (ST0 rein, ST0 raus) und Sinusgewichte. x87 bitgleich übernommen.
// FUNCTION: STTA 0x51c750
__declspec(naked) void __cdecl quat_slerp_51c750(const float*, const float*, float*, float) {
    __asm {
        push esi
        mov esi, [esp + 8]
        push edi
        mov edi, [esp + 0x10]
        fld dword ptr [edi + 8]
        fmul dword ptr [esi + 8]
        fld dword ptr [edi + 4]
        fmul dword ptr [esi + 4]
        faddp st(1), st
        fld dword ptr [edi + 0xc]
        fmul dword ptr [esi + 0xc]
        faddp st(1), st
        fld dword ptr [esi]
        fmul dword ptr [edi]
        faddp st(1), st
        fst dword ptr [esp + 0xc]
        fadd dword ptr ds:[0x55c30c]
        fcomp dword ptr ds:[0x55c7c0]
        fnstsw ax
        test ah, 0x41
        jnz Lopposite
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c7c0]
        fnstsw ax
        test ah, 0x41
        jnz Lnear
        fld dword ptr [esp + 0xc]
        mov eax, 0x54e1c0
        call eax
        fst dword ptr [esp + 0xc]
        fsin
        fstp dword ptr [esp + 0x10]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0xc]
        fsin
        fdiv dword ptr [esp + 0x10]
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0x18]
        fsin
        fdiv dword ptr [esp + 0x10]
        jmp Lmix
    Lnear:
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x18]
    Lmix:
        mov ecx, [esp + 0x14]
        sub esi, edi
        mov eax, edi
        sub ecx, edi
        mov edx, 4
    Lloop4:
        fld st(1)
        fmul dword ptr [esi + eax]
        fld st(1)
        fmul dword ptr [eax]
        add eax, 4
        dec edx
        faddp st(1), st
        fstp dword ptr [ecx + eax - 4]
        jnz Lloop4
        fstp st(0)
        pop edi
        pop esi
        fstp st(0)
        ret
    Lopposite:
        fld dword ptr [esi + 4]
        mov eax, [esp + 0x14]
        fchs
        fstp dword ptr [eax]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x18]
        mov ecx, [esi]
        mov [eax + 4], ecx
        mov edx, [esi + 0xc]
        fmul dword ptr ds:[0x55c3c0]
        mov [eax + 8], edx
        mov ecx, [esi + 8]
        mov [eax + 0xc], ecx
        sub esi, eax
        fsin
        mov ecx, 3
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c3c0]
        fsin
    Lloop3:
        fld st(1)
        fmul dword ptr [esi + eax]
        fld st(1)
        fmul dword ptr [eax]
        add eax, 4
        dec ecx
        faddp st(1), st
        fstp dword ptr [eax - 4]
        jnz Lloop3
        fstp st(0)
        pop edi
        pop esi
        fstp st(0)
        ret
    }
}
RE_HOOK(0x51c750, quat_slerp_51c750, "56 8b 74 24 08 57 8b 7c 24 10");

// Quadratische Interpolation: slerp(p1, p4, t) nach l10, slerp(p2, p3, t) nach l20, dann
// slerp(l10, l20, 2 * (1.0 - t) * t) nach out. x87 bitgleich übernommen (Rückgabe EAX unbestimmt, deshalb void).
// FUNCTION: STTA 0x51c6e0
__declspec(naked) void __cdecl quat_squad_51c6e0(const float*, const float*, const float*, const float*, float*, float) {
    __asm {
        mov ecx, [esp + 0x10]
        mov edx, [esp + 4]
        sub esp, 0x20
        lea eax, [esp + 0x10]
        push esi
        mov esi, [esp + 0x3c]
        push esi
        push eax
        push ecx
        push edx
        call quat_slerp_51c750
        mov ecx, [esp + 0x40]
        mov edx, [esp + 0x3c]
        lea eax, [esp + 0x14]
        push esi
        push eax
        push ecx
        push edx
        call quat_slerp_51c750
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x5c]
        mov eax, [esp + 0x58]
        add esp, 0x1c
        lea ecx, [esp + 8]
        lea edx, [esp + 0x18]
        fmul dword ptr [esp + 0x40]
        fadd st(0), st(0)
        fstp dword ptr [esp]
        push eax
        push ecx
        push edx
        call quat_slerp_51c750
        add esp, 0x10
        pop esi
        add esp, 0x20
        ret
    }
}
RE_HOOK(0x51c6e0, quat_squad_51c6e0, "8b 4c 24 10 8b 54 24 04 83 ec 20");

// Wie quat_squad_51c6e0 mit den Vierervektoren an +0x18, +8, +0x30 und +0x40 des Objekts p.
// FUNCTION: STTA 0x51c6b0
void __cdecl quat_squad_obj_51c6b0(void* p, float* out, float t) {
    uint8_t* b = static_cast<uint8_t*>(p);
    quat_squad_51c6e0(reinterpret_cast<float*>(b + 0x18), reinterpret_cast<float*>(b + 8),
                      reinterpret_cast<float*>(b + 0x30), reinterpret_cast<float*>(b + 0x40), out, t);
}
RE_HOOK(0x51c6b0, quat_squad_obj_51c6b0, "8b 44 24 04 8b 4c 24 0c 8b 54 24 08");

// Ruft 0x5421a0(p+0x14, 0, p+0x24, Rückruf 0x514010, {p, 2}).
// FUNCTION: STTA 0x513fe0
int __cdecl call_5421a0_cb514010_513fe0(void* p) {
    struct Ctx {
        void* p;
        int mode;
    } ctx = {p, 2};
    return event_insert_type_field_5421a0(at(p, 0x14), 0, at(p, 0x24), addr_51(0x514010), &ctx);
}
RE_HOOK(0x513fe0, call_5421a0_cb514010_513fe0, "83 ec 08 8b 44 24 0c 8d 4c 24 00 51");

// Wie oben mit p+0x20 und Rückruf 0x516e40.
// FUNCTION: STTA 0x516e10
int __cdecl call_5421a0_cb516e40_516e10(void* p) {
    struct Ctx {
        void* p;
        int mode;
    } ctx = {p, 2};
    return event_insert_type_field_5421a0(at(p, 0x14), 0, at(p, 0x20), addr_51(0x516e40), &ctx);
}
RE_HOOK(0x516e10, call_5421a0_cb516e40_516e10, "83 ec 08 8b 44 24 0c 8d 4c 24 00 51");

// Ersetzt die Daten bei (p->4)->0x18 durch eine neue Kopie (+0x304) und gibt die alte frei. Rückgabe wie EAX: p->4.
// FUNCTION: STTA 0x51fce0
void* __cdecl replace_field18_by_field304_51fce0(void* p) {
    obj_free_with_slots_4aee70(at(at<void*>(p, 4), 0x18));
    slots_swap_best_count6_all_4b0850(at(p, 0x304));
    copy_next_name_d8_4b1700(at(p, 0x304));
    slots164_free_unrevalidated_4b1600(at(p, 0x304));
    fn_4afa00(at(p, 0x304), global_5bb1a8_addr());
    at(at<void*>(p, 4), 0x18) = at(p, 0x304);
    return at<void*>(p, 4);
}
RE_HOOK(0x51fce0, replace_field18_by_field304_51fce0, "56 8b 74 24 08 8b 46 04 8b 48 18 51");

// Nachricht 0x27e aus zwei Namen: Text bei (b+0x18) wird mit dem Format 0x56c64c in zwei Teile zerlegt, über 0x427880 und
// 0x427990 in Zahlen umgesetzt; sind beide >= 0, geht Nachricht 0x27e (Zahl 1, Zahl 2) an das Objekt (*(a+0x90))+0xcc.
// Danach Logzeile. Rückgabe wie EAX (Ergebnis von bt_log).
// FUNCTION: STTA 0x51a9b0
int __cdecl stss_set_terran_mode_51a9b0(void* a, void* b) {
    char first[0x28];
    char second[0x28];
    crt_sscanf_54d6d9(at<const char*>(b, 0x18), str_51(0x56c64c), first, second);
    const int i = state_name_index_427880(first);
    const int j = anim_name_index_427990(second);
    if (i >= 0 && j >= 0) input_dispatch(at(at<void*>(a, 0x90), 0xcc), 0x27e, i, j);
    return bt_log(str_51(0x58a984));
}
RE_HOOK(0x51a9b0, stss_set_terran_mode_51a9b0, "8b 54 24 08 83 ec 50 8d 44 24 28");

// Sucht ab Index p[0x2f8] + 1 (bis 7) den ersten Eintrag ab +0x98, in dem other und base sich unterscheiden; setzt dann
// den Index, leert +0x2ec und +0x2e0, setzt +0x2dc auf 1 und ruft 0x4f4870(0x3d, 0). Rückgabe Index oder -1.
// FUNCTION: STTA 0x51f840
int __cdecl find_next_differing_slot_51f840(void* p, void* other, void* base) {
    if (other) {
        for (int i = at(p, 0x2f8) + 1; i < 8; ++i) {
            if (at(other, 0x98 + i * 4) != at(base, 0x98 + i * 4)) {
                at(p, 0x2f8) = i;
                at(p, 0x2ec) = 0;
                at(p, 0x2e0) = 0;
                at(p, 0x2dc) = 1;
                sound_play_slot_plain_4f4870(0x3d, nullptr);
                return i;
            }
        }
    }
    return -1;
}
RE_HOOK(0x51f840, find_next_differing_slot_51f840, "8b 54 24 08 55 56 57 85 d2 74 2f");

// Gibt den aktuellen Eintrag ((*(p+4))->0x18 + 0x1f4 + Index * 4, Index +0x2f4) frei, meldet das mit Nachricht 0x14
// und rückt auf den nächsten belegten Eintrag (bis 0x14) vor; je nach Flags (+0x44) 0x4f4870(0x40, 0x3f oder 0x3e).
// Rückgabe neuer Index oder -1.
// FUNCTION: STTA 0x51f8c0
int __cdecl advance_item_slot_51f8c0(void* p) {
    if (at(p, 0x2f4) != -1) {
        heap_free_4aee60(at(at<void*>(at<void*>(p, 4), 0x18), 0x1f4 + at(p, 0x2f4) * 4));
        at(at<void*>(at<void*>(p, 4), 0x18), 0x1f4 + at(p, 0x2f4) * 4) = 0;
        input_dispatch(at(at<void*>(p, 0), 0x14), 0x14, 1, 0);
    }
    uint8_t* tab = at<uint8_t*>(at<void*>(p, 4), 0x18);
    for (int i = at(p, 0x2f4) + 1; i < 0x15; ++i) {
        void* item = at<void*>(tab, 0x1f4 + i * 4);
        if (!item) continue;
        at(p, 0x2f4) = i;
        at(p, 0x2f8) = -1;
        at(p, 0x2e0) = 0;
        at(p, 0x2e4) = 0;
        at(p, 0x2e8) = 0;
        at(p, 0x2ec) = 0;
        at(p, 0x2dc) = 0;
        const uint32_t fl = at<uint32_t>(item, 0x44);
        if (fl & 2) {
            if (fl & 8)
                sound_play_slot_plain_4f4870(0x40, nullptr);
            else if (fl & 0x10)
                sound_play_slot_plain_4f4870(0x3f, nullptr);
            else
                sound_play_slot_plain_4f4870(0x3e, nullptr);
        }
        return i;
    }
    return -1;
}
RE_HOOK(0x51f8c0, advance_item_slot_51f8c0, "53 56 8b 74 24 0c 33 db 57");

// Debriefing: neuen Platoon anlegen (+0x304), Punkte (0x4b18f0) zum Stand +0x158 addieren (nur ohne Wiederholungen
// 0x5cee08), Logzeile; je nach Missionsname (*(p+0x14))->4 (Vergleiche mit 0x56d458, 0x58b214, 0x58b20c, 0x58b204)
// 0x4b0350(Platoon, 3 oder 6); Stand +0x158 als float nach +0x2fc. Rückgabe wie EAX: 0 oder Ergebnis von 0x4b0350.
// FUNCTION: STTA 0x51f9b0
int __cdecl debriefing_score_platoon_51f9b0(void* p) {
    const int plt = platoon_clone_4b14f0(at(at<void*>(p, 4), 0x18));
    at(p, 0x304) = plt;
    slots164_free_unrevalidated_4b1600(plt);
    sub_51fad0(p);
    const int score = score_rating_4b18f0(at(at<void*>(p, 4), 0x18), at(p, 0x304), static_cast<uint8_t*>(p) + 0x30);
    const int retries = g_5cee08;
    if (retries == 0) {
        void* o = at<void*>(p, 0x304);
        at(o, 0x158) = at(o, 0x158) + score;
        bt_log(str_51(0x58b260), score, at(at<void*>(p, 0x304), 0x158));
    } else {
        bt_log(str_51(0x58b21c), retries);
    }
    int ret = 0;
    if (strcmpi_crt(at<const char*>(at<void*>(p, 0x14), 4), str_51(0x56d458)) != 0 &&
        strcmpi_crt(at<const char*>(at<void*>(p, 0x14), 4), str_51(0x58b214)) != 0) {
        int mode = 6;
        if (strcmpi_crt(at<const char*>(at<void*>(p, 0x14), 4), str_51(0x58b20c)) == 0 &&
            strcmpi_crt(at<const char*>(at<void*>(p, 0x14), 4), str_51(0x58b204)) == 0)
            mode = 3;
        ret = slots164_add_random_entries_4b0350(at(p, 0x304), mode);
    }
    at<float>(p, 0x2fc) = static_cast<float>(at(at<void*>(p, 0x304), 0x158));
    return ret;
}
RE_HOOK(0x51f9b0, debriefing_score_platoon_51f9b0, "56 8b 74 24 08 8b 46 04 8b 48 18 51");

// Nachrichtenbehandlung einer Ablaufsequenz: Art 1 startet einen Timer in *((*(a0+0x2c))+8), Art 2 löscht ihn, Art 5 mit
// a3->0xc == 0x1f schreibt eine Logzeile, Art 0xc13 wird an a0->0x14 weitergegeben; danach immer 0x538140 mit denselben
// Argumenten. Rückgabe deren Ergebnis.
// FUNCTION: STTA 0x51ac90
int __cdecl scripted_sequence_message_51ac90(void* a0, int a1, uint32_t kind, void* a3, int a4) {
    int* st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (kind <= 5) {
        if (kind == 5) {
            if (at(a3, 0xc) == 0x1f) bt_log(str_51(0x58a9a0), a4);
        } else if (kind == 1) {
            *st = 0;
            *st = timer_add_537610(reinterpret_cast<int>(a0), 1, 0, 1);
        } else if (kind == 2 && *st != 0) {
            timer_delete(*st);
            *st = 0;
        }
    } else if (kind == 0xc13) {
        message_deliver(at(a0, 0x14), a1, 0xc13, reinterpret_cast<int>(a3), a4);
    }
    return message_on_2_release_notify_538140(reinterpret_cast<int>(a0), a1, static_cast<int>(kind), reinterpret_cast<int>(a3), a4);
}
RE_HOOK(0x51ac90, scripted_sequence_message_51ac90, "53 8b 5c 24 08 55 8b 6c 24 1c");

// Zeichnet drei Rechtecklisten (0x5386a0, 0x538c40, 0x538cd0), Farbe 0xffcfe1ff. Zuerst der Eintrag aus der Liste
// ((((*p)->0x10)->0xc)->0x4c, Schlüssel 0x190); ist p->0x3c gesetzt, folgen Rechtecke aus p->0x34 und p->0x38.
// Rückgabe wie EAX: Ergebnis des letzten Aufrufs.
// FUNCTION: STTA 0x51d550
int __cdecl draw_list_rects_51d550(int a0, void* p) {
    void* node = reinterpret_cast<void*>(list_58_find_next_by_key_539f20(
        at(at<void*>(at<void*>(at<void*>(p, 0), 0x10), 0xc), 0x4c), 0, 0x190));
    const int r1 = string_draw_5386a0(a0, global_5b1910_get(), at(at<void*>(p, 0x14), 8), itof_51(node, 0xc), itof_51(node, 0x10),
                             1.0f, 0xffcfe1ff);
    void* q = at<void*>(p, 0x3c);
    if (!q) return r1;
    void* b = at<void*>(p, 0x34);
    text_draw_until_width_538c40(a0, global_5b1910_get(), at(q, 0), itof_51(b, 0x14), itof_51(b, 0x18), itof_51(b, 0xc), itof_51(b, 0x10),
              1.0f, 0xffcfe1ff);
    void* c = at<void*>(p, 0x38);
    const int r3 = text_lines_draw_limited_538cd0(global_5b1910_get(), at(q, 4), itof_51(c, 0x14), itof_51(c, 0x18), itof_51(c, 0xc),
                             itof_51(c, 0x10), at(p, 0x18));
    return text_draw_until_width_538c40(a0, global_5b1910_get(), r3, itof_51(c, 0x14), itof_51(c, 0x18), itof_51(c, 0xc), itof_51(c, 0x10),
                     1.0f, 0xffcfe1ff);
}
RE_HOOK(0x51d550, draw_list_rects_51d550, "53 57 8b 7c 24 10 68 90 01 00 00");

// Wie draw_list_rects_51d550, aber Liste ((((p->4)->0x10)->0xc)->0x50), Rechtecke aus p->0x28 mit den Globals 0x58af28
// (Farbe 0xffffae00) und 0x58af34.
// FUNCTION: STTA 0x51ef50
int __cdecl draw_list_rects_51ef50(int a0, void* p) {
    void* node = reinterpret_cast<void*>(list_58_find_next_by_key_539f20(
        at(at<void*>(at<void*>(at<void*>(p, 4), 0x10), 0xc), 0x50), 0, 0x190));
    const int r1 = string_draw_5386a0(a0, global_5b1910_get(), at(at<void*>(p, 0x14), 8), itof_51(node, 0xc), itof_51(node, 0x10),
                             1.0f, 0xffcfe1ff);
    void* q = at<void*>(p, 0x28);
    if (!q) return r1;
    void* a = reinterpret_cast<void*>(g_58af28);
    text_draw_until_width_538c40(a0, global_5b1910_get(), at(q, 0), itof_51(a, 0x14), itof_51(a, 0x18), itof_51(a, 0xc), itof_51(a, 0x10),
              1.0f, 0xffffae00);
    void* b = reinterpret_cast<void*>(g_58af34);
    const int r3 = text_lines_draw_limited_538cd0(global_5b1910_get(), at(q, 8), itof_51(b, 0x14), itof_51(b, 0x18), itof_51(b, 0xc),
                             itof_51(b, 0x10), at(p, 0x18));
    return text_draw_until_width_538c40(a0, global_5b1910_get(), r3, itof_51(b, 0x14), itof_51(b, 0x18), itof_51(b, 0xc), itof_51(b, 0x10),
                     1.0f, 0xffcfe1ff);
}
RE_HOOK(0x51ef50, draw_list_rects_51ef50, "56 8b 74 24 0c 57 68 90 01 00 00");

// ---- Welle 15, Paket 8

namespace {
auto* const display_get = re::orig<int __cdecl()>(0x402450);
auto* const call_53a030_zero_53a010 = re::orig<uint8_t* __cdecl(const char*, int)>(0x53a010);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const table_56cca8_by_threshold_4ae580 = re::orig<const int* __cdecl(int)>(0x4ae580);
auto* const table_field_c_gt_field54_4ae600 = re::orig<int __cdecl(void*)>(0x4ae600);
auto* const table_56cca8_field_c_4ae5b0 = re::orig<int __cdecl(int)>(0x4ae5b0);
auto* const slots_count_lt_limit_4ae650 = re::orig<int __cdecl(void*, int)>(0x4ae650);
auto* const promote_apply_levels_4ae720 = re::orig<int __cdecl(void*, int)>(0x4ae720);
auto* const unit_reset_field4c_notify_4b1390 = re::orig<int __cdecl(int, void*)>(0x4b1390);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c398 = re::global<const float>(0x55c398);

float x87_int_add_51(int v, float a) {  // v + a wie FILD/FADD/FSTP
    float r;
    __asm {
        fild dword ptr [v]
        fadd a
        fstp r
    }
    return r;
}
// Mitte eines Rahmens (+0xc/+0x10 Ecke, +0x14/+0x18 Größe, Hälfte wie CDQ/SUB/SAR) als Float
float rect_center_51(int e, int size_off, int pos_off) {
    void* r = reinterpret_cast<void*>(e);
    return static_cast<float>(at(r, size_off) / 2 + at(r, pos_off));
}
}  // namespace

// Drehung zum Ziel: Richtung d = b - a, Neigung asin-artig (0x53c570) aus dz / |d| plus 0x55c3c0 (bei |d| gleich
// g_volume_min oder NaN nur 0x55c3c0), mal 0x55c308; daraus die Quaternion (sin, 0, 0, sqrt(1 - sin^2)) und die Drehung
// von (0, 1, 0) auf die normierte waagerechte Richtung (0x53c220, Ersatzachse (0, 0, 1)), beide über 0x53cef0 nach out.
// x87 Befehl für Befehl wie im Original. Rückgabe: EAX von 0x53cef0.
// FUNCTION: STTA 0x51c880
__declspec(naked) int __cdecl quat_look_at_51c880(const float* /*a*/, const float* /*b*/, float* /*out*/) {
    __asm {
        sub esp, 0x44
        push esi
        mov esi, dword ptr [esp + 0x50]
        push edi
        mov edi, dword ptr [esp + 0x50]
        fld dword ptr [esi]
        fsub dword ptr [edi]
        push ecx
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x28], 0x3f800000
        mov dword ptr [esp + 0x2c], 0x0
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esi + 0x4]
        fsub dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [edi + 0x8]
        fst dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x10]
        faddp st(1), st
        fld dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0xc]
        faddp st(1), st
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esi + 0x8]
        fsub dword ptr [edi + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        fstp dword ptr [esp + 0x48]
        fld dword ptr ds:[0x55c3c0]
        fld dword ptr [esp + 0x4c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz look_at_flat
        fstp st(0)
        fld dword ptr [esp + 0x48]
        fdiv dword ptr [esp + 0x4c]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c570
        call eax
        fadd dword ptr ds:[0x55c3c0]
        add esp, 0x4
    look_at_flat:
        fmul dword ptr ds:[0x55c308]
        push ecx
        fstp dword ptr [esp]
        mov eax, 0x53c9e0
        call eax
        fst dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x50]
        fsubr dword ptr ds:[0x55c30c]
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        mov eax, dword ptr [esp + 0x50]
        lea ecx, [esp + 0x4]
        fstp dword ptr [esp + 0x34]
        push ecx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x10], 0x0
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0x3f800000
        mov eax, 0x53ca50
        call eax
        lea edx, [esp + 0x3c]
        lea eax, [esp + 0x14]
        push edx
        lea ecx, [esp + 0xc]
        push eax
        lea edx, [esp + 0x28]
        push ecx
        push edx
        fstp st(0)
        mov eax, 0x53c220
        call eax
        mov eax, dword ptr [esp + 0x68]
        lea ecx, [esp + 0x3c]
        push eax
        lea edx, [esp + 0x50]
        push ecx
        push edx
        mov eax, 0x53cef0
        call eax
        add esp, 0x68
        ret
    }
}
RE_HOOK(0x51c880, quat_look_at_51c880, "83 ec 44 56 8b 74 24 50");

// Taktische Karte aus "Interface/FrontEndTacMaps.b2d" laden: Rahmen "tacmap_<name>" (Name an *p +0x18 +0xd8); Eintrag 0
// (0x34 Byte) nach out, Mitte von Eintrag 1 und 2 nach +0xac/+0xb8 (z 0, ohne Eintrag alles -1), alle Einträge 3 und 4
// als Punkte ab +0xc4 bzw. +0x574 (je 12 Byte, Anzahl +0xb28/+0xb2c), die Symbole 1 bis 4 aus "tacmap_icons" ab +0xa58.
// Rückgabe 1.
// FUNCTION: STTA 0x51d660
int __cdecl tacmap_load_51d660(void* out, uint8_t* p) {
    uint8_t* obj = call_53a030_zero_53a010(reinterpret_cast<const char*>(0x586fb4), display_get());
    const char* name = va_format(reinterpret_cast<const char*>(0x586fa8), at<uint8_t*>(at<uint8_t*>(p, 0), 0x18) + 0xd8);
    const int frame = reinterpret_cast<int>(list_4_find_by_name_539ed0(obj, name));
    memcpy(out, reinterpret_cast<void*>(list_58_find_next_by_key_539f20(frame, 0, 0)), 0x34);
    int e = list_58_find_next_by_key_539f20(frame, 0, 1);
    if (e) {
        at<float>(p, 0xac) = rect_center_51(e, 0x14, 0xc);
        at(p, 0xb4) = 0;
        at<float>(p, 0xb0) = rect_center_51(e, 0x18, 0x10);
    } else {
        at<uint32_t>(p, 0xac) = 0xbf800000;
        at<uint32_t>(p, 0xb0) = 0xbf800000;
        at<uint32_t>(p, 0xb4) = 0xbf800000;
    }
    e = list_58_find_next_by_key_539f20(frame, 0, 2);
    if (e) {
        at<float>(p, 0xb8) = rect_center_51(e, 0x14, 0xc);
        at(p, 0xc0) = 0;
        at<float>(p, 0xbc) = rect_center_51(e, 0x18, 0x10);
    } else {
        at<uint32_t>(p, 0xb8) = 0xbf800000;
        at<uint32_t>(p, 0xbc) = 0xbf800000;
        at<uint32_t>(p, 0xc0) = 0xbf800000;
    }
    at(p, 0xb28) = 0;
    for (e = list_58_find_next_by_key_539f20(frame, 0, 3); e;) {
        const int n = at(p, 0xb28);
        at<float>(p, 0xc4 + n * 12) = rect_center_51(e, 0x14, 0xc);
        at<float>(p, 0xc8 + n * 12) = rect_center_51(e, 0x18, 0x10);
        at(p, (n + 0x11) * 12) = 0;
        e = list_58_find_next_by_key_539f20(frame, e, 3);
        at(p, 0xb28) = n + 1;
    }
    at(p, 0xb2c) = 0;
    for (e = list_58_find_next_by_key_539f20(frame, 0, 4); e;) {
        const int n = at(p, 0xb2c);
        at<float>(p, 0x574 + n * 12) = rect_center_51(e, 0x14, 0xc);
        at<float>(p, 0x578 + n * 12) = rect_center_51(e, 0x18, 0x10);
        at(p, (n + 0x75) * 12) = 0;
        e = list_58_find_next_by_key_539f20(frame, e, 4);
        at(p, 0xb2c) = n + 1;
    }
    const int icons = reinterpret_cast<int>(list_4_find_by_name_539ed0(obj, reinterpret_cast<const char*>(0x58ae6c)));
    uint8_t* dst = p + 0xa58;
    for (int k = 1; k < 5; ++k, dst += 0x34)
        memcpy(dst, reinterpret_cast<void*>(list_58_find_next_by_key_539f20(icons, 0, k)), 0x34);
    object_with_children_free_539ca0(obj);
    return 1;
}
RE_HOOK(0x51d660, tacmap_load_51d660, "51 53 55 56 57 e8 e6 4d ee ff");

// Zustandsmaschine (+0x2dc) für Eintrag +0x2f4: 0 zählt +0x2e4 hoch (bis 1, nur wenn Bit 1 in +0x44 der Einheit) und
// wechselt bei +0x2ec > 0x55c354 nach 2 (Wartezeit 0.5); 1 zählt +0x2e0 hoch und wechselt bei +0x2ec > 0x55c308 nach 2
// (+0x2e0 = 1, Wartezeit 3); 2 sucht bei +0x2ec > +0x2f0 den nächsten Platz (0x51f840, sonst 0x51f8c0, sonst 0x51fd40).
// Rückgabe: Ergebnis dieser Aufrufe, sonst 0 (im Original FPU-Statuswort, nicht belegt).
// FUNCTION: STTA 0x51f6e0
int __cdecl obj_mode_update_51f6e0(uint8_t* p) {
    const int idx = at(p, 0x2f4);
    void* other = at<void*>(at<uint8_t*>(p, 0x304), 0x1f4 + idx * 4);
    uint8_t* unit = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(p, 4), 0x18), idx * 4 + 0x1f4);
    switch (at(p, 0x2dc)) {
        case 0:
            if (at<uint8_t>(unit, 0x44) & 2) {
                const float t = frame_seconds_get() + at<float>(p, 0x2e4);
                at<float>(p, 0x2e4) = t;
                if (t > g_float_one) at<uint32_t>(p, 0x2e4) = 0x3f800000;
            }
            if (at<float>(p, 0x2ec) > g_float_55c354) {
                at(p, 0x2ec) = 0;
                at<uint32_t>(p, 0x2f0) = 0x3f000000;
                at(p, 0x2dc) = 2;
            }
            return 0;
        case 1: {
            const float t = frame_seconds_get() + at<float>(p, 0x2e0);
            at<float>(p, 0x2e0) = t;
            if (t > g_float_one) at<uint32_t>(p, 0x2e0) = 0x3f800000;
            if (at<float>(p, 0x2ec) > x7_const_55c308) {
                at<uint32_t>(p, 0x2e0) = 0x3f800000;
                at(p, 0x2ec) = 0;
                at<uint32_t>(p, 0x2f0) = 0x40400000;
                at(p, 0x2dc) = 2;
            }
            return 0;
        }
        case 2: {
            if (!(at<float>(p, 0x2ec) > at<float>(p, 0x2f0))) return 0;
            at(p, 0x2ec) = 0;
            int r = find_next_differing_slot_51f840(p, other, unit);
            if (r != -1) return r;
            r = advance_item_slot_51f8c0(p);  // das Original übergibt zusätzlich 1, das 0x51f8c0 nicht liest
            if (r != -1) return r;
            return static_cast<int>(obj_mode_init_51fd40(p));
        }
        default:
            return 0;
    }
}
RE_HOOK(0x51f6e0, obj_mode_update_51f6e0, "56 8b 74 24 08 8b 86 f4 02 00 00");

// Für die 21 Einheiten ab +0x304 +0x1f4 (vorhanden, nicht tot): Zähler +0x48 (Abstand 0x20) um 100 erhöhen und zu +0x7c
// addieren, +0x68 um das Doppelte der Stufendifferenz (Tabelle 0x4ae580) erhöhen, bei möglicher Beförderung die höchste
// freie Stufe über +0x54 anwenden (0x4ae720, 0x4b1390); +0x78 += Zähler -4, +0x80 += 1; Missionsname (+0x14 +4) setzt
// +0x98/+0x9c/+0xa0; Schwellen setzen einmalig +0xa4 (+0x5c skaliert) und +0xa8 (+0x60, +0x68, +0x64 skaliert, Faktor
// 0x55c398); Zustände 2 in +0xac/+0xb0/+0xb4 werden 1 (+0xb0 skaliert +0x68). Rückgabe wie EAX: Zeiger hinter den Slots.
// FUNCTION: STTA 0x51fad0
int __cdecl slots_add_score_promote_51fad0(uint8_t* p) {
    uint8_t* const base = at<uint8_t*>(p, 0x304);
    uint8_t** slot = reinterpret_cast<uint8_t**>(base + 0x1f4);
    int* acc = reinterpret_cast<int*>(p + 0x48);
    for (int n = 0x15; n; --n, ++slot, acc += 8) {
        uint8_t* const u = *slot;
        if (!u || (at<uint8_t>(u, 0x44) & 2)) continue;
        const int* t0 = table_56cca8_by_threshold_4ae580(at(u, 0x7c));
        const int a = *acc + 100;
        *acc = a;
        at(u, 0x7c) = at(u, 0x7c) + a;
        const int* t1 = table_56cca8_by_threshold_4ae580(at(u, 0x7c));
        const int diff2 = static_cast<int>(static_cast<uint32_t>(*t1 - *t0) << 1);
        at<float>(u, 0x68) = x87_int_add_51(diff2, at<float>(u, 0x68));
        if (table_field_c_gt_field54_4ae600(u) == 1) {
            int lv = table_56cca8_field_c_4ae5b0(at(u, 0x7c));
            if (lv > at(u, 0x54)) {
                do {
                    if (slots_count_lt_limit_4ae650(base, lv) == 1) {
                        promote_apply_levels_4ae720(u, lv);
                        unit_reset_field4c_notify_4b1390(reinterpret_cast<int>(base), u);
                        break;
                    }
                    --lv;
                } while (lv > at(u, 0x54));
            }
        }
        at(u, 0x78) = at(u, 0x78) + acc[-1];
        at(u, 0x80) = at(u, 0x80) + 1;
        if (strcmpi_crt(at<const char*>(at<uint8_t*>(p, 0x14), 4), reinterpret_cast<const char*>(0x58b2d8)) == 0)
            at(u, 0x98) = 1;
        if (strcmpi_crt(at<const char*>(at<uint8_t*>(p, 0x14), 4), reinterpret_cast<const char*>(0x58b2d0)) == 0)
            at(u, 0x9c) = 1;
        if (strcmpi_crt(at<const char*>(at<uint8_t*>(p, 0x14), 4), reinterpret_cast<const char*>(0x58b2c8)) == 0)
            at(u, 0xa0) = 1;
        if (at(u, 0x78) > 0x14 && !at(u, 0xa4)) {
            at<float>(u, 0x5c) = at<float>(u, 0x5c) * g_float_55c398;
            at(u, 0xa4) = 1;
        }
        if (at(u, 0x80) > 10 && !at(u, 0xa8)) {
            at<float>(u, 0x60) = at<float>(u, 0x60) * g_float_55c398;
            at(u, 0xa8) = 1;
            at<float>(u, 0x68) = at<float>(u, 0x68) * g_float_55c398;
            at<float>(u, 0x64) = at<float>(u, 0x64) * g_float_55c398;
        }
        if (at(u, 0xac) == 2) at(u, 0xac) = 1;
        if (at(u, 0xb0) == 2) {
            at<float>(u, 0x68) = at<float>(u, 0x68) * g_float_55c398;
            at(u, 0xb0) = 1;
        }
        if (at(u, 0xb4) == 2) at(u, 0xb4) = 1;
    }
    return reinterpret_cast<int>(slot);
}
RE_HOOK(0x51fad0, slots_add_score_promote_51fad0, "83 ec 10 53 55 8b 6c 24 1c");

// ---- Paket w16_6
namespace {
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const spw_find_named_child_then_541430_541a60 =
    re::orig<int __cdecl(int handle, const char* name, void* out, int* scratch)>(0x541a60);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const locale_get_string = re::orig<int __cdecl(int)>(0x401730);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const quad_submit_53a900 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53a900);
const float& const_55c514 = re::global<const float>(0x55c514);
const float& g_float_55c958 = re::global<const float>(0x55c958);
const float& g_float_55c960 = re::global<const float>(0x55c960);
const float& g_volume_scale = re::global<const float>(0x55c314);
const char* const (&g_thrust_names_58a454)[2] = re::global<const char* const[2]>(0x58a454);  // thrustmain1, thrustmain2

// Eckpunkt der Zeichenfunktion in Tabelle +0xf0 (7 Wörter): ?, Farbe, x, y, z, u, v
struct ThrustVertex {
    uint32_t w0;
    uint32_t color;
    float x, y, z, u, v;
};
using ThrustDrawFn = int(__cdecl*)(void*, void*, int, int, int, const float*, int);

// fpu_sin(a) + 1 wie im Original: das x87-Ergebnis wird ungerundet addiert.
__declspec(naked) float __cdecl sin_plus_one_51d900(float) {
    __asm {
        push dword ptr [esp + 4]
        mov eax, 0x53c9e0
        call eax
        add esp, 4
        mov eax, 0x55c30c
        fadd dword ptr [eax]
        ret
    }
}
}  // namespace

// Zwei Triebwerksflammen (Knoten thrustmain1/2 von obj+0x14) als Vierecke zeichnen: Blickrichtung (0, 0, -1) durch den
// Stapel 0x5d0760, Lage des Knotens nach obj+0x38 (z + 1) und obj+0x44, Länge rand%100 * 0x55c958 + 0x55c514 entlang
// obj+0x44 - obj+0x38, Breite + 0x55c354 quer dazu; transformiert mit dem Stapel 0x5cee40, Farbe 0xff404040, Textur
// obj+0x58, Zeichnen über (ctx+0x74 -> +8) +0xf0 mit ctx = ((arg+8) -> +0x10) -> +0x50. Fehlt ein Knoten, endet die
// Funktion (Rückgabe 0), sonst Rückgabe des letzten Zeichnens.
// FUNCTION: STTA 0x516ff0
int __cdecl thrustmain_draw_516ff0(uint8_t* arg, uint8_t* obj) {
    uint8_t* const ctx = at<uint8_t*>(at<uint8_t*>(at<uint8_t*>(arg, 8), 0x10), 0x50);
    uint8_t* const table = at<uint8_t*>(at<uint8_t*>(ctx, 0x74), 8);
    const float dir[3] = {0.0f, 0.0f, -1.0f};
    const float* const view = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5d0760)));
    const float* const world = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    float d[3];
    matrix_transform_vec3_53c7d0(view, dir, d);
    int r = 0;
    for (int n = 0; n < 2; ++n) {
        const float rf = static_cast<float>(crt_rand_54e0bf() % 100) * g_float_55c958;
        float m[16] = {};
        int scratch = 0;
        r = spw_find_named_child_then_541430_541a60(at(obj, 0x14), g_thrust_names_58a454[n], m, &scratch);
        if (r == 0) return 0;
        at<float>(obj, 0x3c) = m[13];
        at<float>(obj, 0x38) = m[12];
        at<float>(obj, 0x40) = m[14];
        at(obj, 0x44) = at(obj, 0x38);
        at(obj, 0x48) = at(obj, 0x3c);
        at(obj, 0x4c) = at(obj, 0x40);
        at<float>(obj, 0x40) = m[14] + g_float_one;
        const float p0 = at<float>(obj, 0x38);
        const float p1 = at<float>(obj, 0x3c);
        const float p2 = at<float>(obj, 0x40);
        const float e0 = at<float>(obj, 0x44) - m[12];
        const float e1 = at<float>(obj, 0x48) - m[13];
        const float e2 = at<float>(obj, 0x4c) - p2;
        const float n0 = d[2] * e1 - d[1] * e2;
        const float n1 = d[0] * e2 - d[2] * e0;
        const float n2 = d[1] * e0 - d[0] * e1;
        const float len = rf + const_55c514;
        const float le0 = len * e0;
        const float le1 = len * e1;
        const float le2 = e2 * len;
        const float wid = rf + g_float_55c354;
        const float w0 = wid * n0;
        const float w1 = wid * n1;
        const float w2 = wid * n2;
        ThrustVertex v[4] = {};
        v[0].x = w0 + p0;
        v[0].y = w1 + p1;
        v[0].z = w2 + p2;
        v[0].u = 0.0f;
        v[0].v = 0.0f;
        v[1].x = p0 - w0;
        v[1].y = p1 - w1;
        v[1].z = p2 - w2;
        v[1].u = 0.0f;
        v[1].v = 0.5f;
        v[2].x = (p0 + le0) - w0;
        v[2].y = (p1 + le1) - w1;
        v[2].z = (p2 + le2) - w2;
        v[2].u = 0.5f;
        v[2].v = 0.5f;
        v[3].x = w0 + (p0 + le0);
        v[3].y = w1 + (p1 + le1);
        v[3].z = w2 + (le2 + p2);
        v[3].u = 0.5f;
        v[3].v = 0.0f;
        for (ThrustVertex& q : v) {
            float t[3];
            vec3_transform(world, &q.x, t);
            q.x = t[0];
            q.y = t[1];
            q.z = t[2];
            q.color = 0xff404040;
        }
        r = at<ThrustDrawFn>(table, 0xf0)(ctx, v, 4, 1, at(obj, 0x58), d, -1);
    }
    return r;
}
RE_HOOK(0x516ff0, thrustmain_draw_516ff0, "81 ec 18 01 00 00 8b 84 24 1c 01 00 00");

// Anzeige zeichnen (p = Zustand): Liste 0x53b030 und 0x4054b0, Überschrift Locale 0x434 (Schrift 2, Farbe 0xff3b3b3b)
// mittig über dem Eintrag 1000 der Liste; ist p+0x4c nicht 0xdeaddead, das Bild p+0x44 an p+0x40 mit Versatz
// (p+0x58, p+0x5c) und die Teile p+0xa58, p+0xa8c, p+0xac0 (p+0xb28 mal) und p+0xaf4 (p+0xb2c mal) mit Alpha
// (sin(2 * p+0x10) + 1) * 0x55c308 * 0x55c314. Rückgabe wie EAX: 0xdeaddead bzw. der letzte Zählerstand.
// FUNCTION: STTA 0x51d900
int __cdecl panel_434_draw_51d900(void* dst, uint8_t* p) {
    uint8_t* const owner = at<uint8_t*>(at<uint8_t*>(p, 0), 0x10);
    uint8_t* const list = at<uint8_t*>(at<uint8_t*>(owner, 0xc), 0x20);
    const float left = g_float_55c960 - static_cast<float>(at(list, 0x4c));
    list58_call_53a780_53b030(dst, list, left, 0.0f, 0x40000000);
    input_dispatch_833_all_4054b0(dst, at<void*>(p, 0x2c), reinterpret_cast<void*>(-1));
    uint8_t* const e = reinterpret_cast<uint8_t*>(list_58_find_next_by_key_539f20(reinterpret_cast<int>(list), 0, 1000));
    const int half_w = at(e, 0x14) / 2;
    const float ty = static_cast<float>(at(e, 0x10));
    const float tx = (static_cast<float>(half_w) + static_cast<float>(at(e, 0xc))) + left;
    const int text = locale_get_string(0x434);
    const int font = reinterpret_cast<int>(font_get_402d70(2));
    string_draw_minus_scaled_width_5386e0(dst, font, text, tx, ty, 0x3f800000, 0xff3b3b3b);
    if (at<uint32_t>(p, 0x4c) == 0xdeaddead) return static_cast<int>(0xdeaddead);
    uint8_t* const r = at<uint8_t*>(p, 0x40);
    const float t1 = (static_cast<float>(at(r, 0x14)) - static_cast<float>(at(p, 0x58))) * x7_const_55c308;
    const float t2 = g_float_55c960 -
                     static_cast<float>(at(at<uint8_t*>(at<uint8_t*>(owner, 0xc), 0x20), 0x4c));
    const float fx = (t1 + t2) + static_cast<float>(at(r, 0xc));
    const float fy = (static_cast<float>(at(r, 0x18)) - static_cast<float>(at(p, 0x5c))) * x7_const_55c308 +
                     static_cast<float>(at(r, 0x10));
    quad_submit_53a900(dst, p + 0x44, fx, fy, 0x40000000, 0xffffffff);
    const float phase = at<float>(p, 0x10);
    const float pulse = sin_plus_one_51d900(phase + phase) * x7_const_55c308 * g_volume_scale;
    const uint32_t color = (static_cast<uint32_t>(static_cast<uint8_t>(static_cast<int>(pulse))) << 24) | 0xffffff;
    // Teil an (fx + ox, fy + oy), um die halbe Größe von spr (+0x14, +0x18) nach links oben verschoben
    auto part = [&](uint8_t* spr, float ox, float oy) {
        const int hh = at(spr, 0x18) / 2;
        const float y = (fy + oy) - static_cast<float>(hh);
        const int hw = at(spr, 0x14) / 2;
        const float x = (fx + ox) - static_cast<float>(hw);
        quad_submit_53a900(dst, spr, x, y, 0x3f800000, color);
    };
    if (at<float>(p, 0xac) >= g_volume_min) part(p + 0xa58, at<float>(p, 0xac), at<float>(p, 0xb0));
    if (at<float>(p, 0xb8) >= g_volume_min) part(p + 0xa8c, at<float>(p, 0xb8), at<float>(p, 0xbc));
    int i = 0;
    if (at(p, 0xb28) > 0) {
        const float* pos = reinterpret_cast<const float*>(p + 0xc4);
        do {
            part(p + 0xac0, pos[0], pos[1]);
            ++i;
            pos += 3;
        } while (i < at(p, 0xb28));
    }
    if (at(p, 0xb2c) <= 0) return at(p, 0xb2c);
    i = 0;
    const float* pos = reinterpret_cast<const float*>(p + 0x574);
    do {
        part(p + 0xaf4, pos[0], pos[1]);
        ++i;
        pos += 3;
    } while (i < at(p, 0xb2c));
    return i;
}
RE_HOOK(0x51d900, panel_434_draw_51d900, "83 ec 10 53 55 56 8b 74 24 24");

// ---- Paket w17_6
namespace {
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const send_926_4f0cd0 = re::orig<int __cdecl(int)>(0x4f0cd0);
auto* const table_500_find_by_name_538280 = re::orig<void* __cdecl(const char*)>(0x538280);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);

void copy_dwords_w17(void* dst, const void* src, int n) {
    for (int k = 0; k < n; ++k) static_cast<uint32_t*>(dst)[k] = static_cast<const uint32_t*>(src)[k];
}
}  // namespace

// Sequenz-Schritt für das Objekt obj (Zeit a5, vorherige Zeit a4): bei Flag 0x10 zuerst das Elternobjekt +0x88 (rekursiv).
// Position +0x44 aus den Schlüsselbildern +0x7c (Anzahl +0x64, 0x2c Byte, Kurve 0x51c5a0) plus Versatz ofs; Drehung
// +0x50 bei Flag 0x10 auf das Elternobjekt gerichtet (0x51c880), sonst aus +0x80 (Anzahl +0x68, 0x28 Byte, 0x51c6b0).
// Flag 1: nach Kamera global_5b7f18 (+0x18/+0x24) kopieren, Flag 2: nach dynamischem Objekt +0x8c, Flag 4: 0xc15 an die
// Einheit +0x90. Ist a7 == 1, werden die Ereignisse +0x84 (Anzahl +0x6c, 0x10 Byte) im Zeitfenster einmal ausgeführt
// (Bit 0 in +4): Liste +8 mit SSCOMMAND-Knoten (Art +8, Sprungtabelle 0x51c3bc, 0..9). Rückgabe wie EAX: 0 ohne
// Ereignisse, deren Anzahl bei a7 != 1, -1 ohne Treffer, sonst der Index hinter dem letzten Ereignis.
// FUNCTION: STTA 0x51be70
int __cdecl ss_sequence_update_51be70(int a1, uint8_t* a2, uint8_t* obj, float a4, float a5, const float* ofs, int a7) {
    if (at<uint8_t>(obj, 0x40) & 0x10) ss_sequence_update_51be70(a1, a2, at<uint8_t*>(obj, 0x88), a4, a5, ofs, a7);
    float* const pos = reinterpret_cast<float*>(obj + 0x44);
    float* const rot = reinterpret_cast<float*>(obj + 0x50);
    const int npos = at(obj, 0x64);
    if (npos != 0) {
        if (npos > 1) {
            int lo, hi;
            const float t =
                static_cast<float>(keyframe_find_fraction_51c3f0(a2, at<uint8_t*>(obj, 0x7c), npos, a5, &lo, &hi, 0x2c));
            if (lo == hi) {
                copy_dwords_w17(pos, at<uint8_t*>(obj, 0x7c) + lo * 0x2c + 0x20, 3);
            } else {
                curve_eval_51c5a0(at<uint8_t*>(obj, 0x7c) + lo * 0x2c, pos, t);
            }
        } else {
            copy_dwords_w17(pos, at<uint8_t*>(obj, 0x7c) + 0x20, 3);
        }
        pos[0] = pos[0] + ofs[0];
        pos[1] = ofs[1] + pos[1];
        pos[2] = ofs[2] + pos[2];
    }
    if (at<uint8_t>(obj, 0x40) & 0x10) {
        quat_look_at_51c880(pos, reinterpret_cast<const float*>(at<uint8_t*>(obj, 0x88) + 0x44), rot);
    } else {
        const int nrot = at(obj, 0x68);
        if (nrot != 0) {
            if (nrot > 1) {
                int lo, hi;
                const float t = static_cast<float>(
                    keyframe_find_fraction_51c3f0(a2, at<uint8_t*>(obj, 0x80), nrot, a5, &lo, &hi, 0x28));
                if (lo == hi) {
                    copy_dwords_w17(rot, at<uint8_t*>(obj, 0x80) + lo * 0x28 + 0x18, 4);
                } else {
                    quat_squad_obj_51c6b0(at<uint8_t*>(obj, 0x80) + lo * 0x28, rot, t);
                }
            } else {
                copy_dwords_w17(rot, at<uint8_t*>(obj, 0x80) + 0x18, 4);
            }
        }
    }
    if (at<uint8_t>(obj, 0x40) & 1) {
        uint8_t* const cam = reinterpret_cast<uint8_t*>(global_5b7f18_get());
        copy_dwords_w17(cam + 0x18, pos, 3);
        copy_dwords_w17(cam + 0x24, rot, 4);
    }
    if (at<uint8_t>(obj, 0x40) & 2) {
        copy_dwords_w17(at<uint8_t*>(obj, 0x8c) + 0x18, pos, 3);
        copy_dwords_w17(at<uint8_t*>(obj, 0x8c) + 0x24, rot, 4);
    }
    if (at<uint8_t>(obj, 0x40) & 4) input_dispatch(at(at<void*>(obj, 0x90), 0xcc), 0xc15, reinterpret_cast<int>(obj), 0);
    const int nev = at(obj, 0x6c);
    if (nev == 0) return 0;
    if (a7 != 1) return nev;
    int first, last;
    keyframe_index_range_51c4e0(a2, at<int*>(obj, 0x84), nev, a4, a5, &first, &last);
    if (first == -1) return -1;
    int i = first;
    if (i >= last + 1) return i;
    int off = i << 4;
    do {
        uint8_t* const ev = at<uint8_t*>(obj, 0x84) + off;
        if (!(at<uint8_t>(ev, 4) & 1)) {
            for (uint8_t* n = static_cast<uint8_t*>(list_first(ev + 8)); n;
                 n = static_cast<uint8_t*>(list_next(ev + 8, n))) {
                switch (at<uint32_t>(n, 8)) {
                case 0:
                    bt_log(str_51(0x58ae38), at(n, 0xc));
                    break;
                case 1: {
                    bt_log(str_51(0x58ae1c), at(n, 0xc));
                    const uint32_t f = at<uint32_t>(obj, 0x40) & ~7u;
                    at<uint32_t>(obj, 0x40) = f;
                    if (at(n, 0xc) == 1) {
                        at<uint32_t>(obj, 0x40) = f | 1;
                        send_926_4f0cd0(0);
                    } else {
                        at<uint32_t>(obj, 0x40) = f & 1;
                        send_926_4f0cd0(1);
                        input_dispatch(global_5b7ecc_get(), 0x640, 0, 0);
                    }
                    break;
                }
                case 2:
                    bt_log(str_51(0x58adfc), at(n, 0xc), at(n, 0x10));
                    break;
                case 3: {
                    bt_log(str_51(0x58ade0), at(n, 0xc));
                    void* const dobj = list_28_find_by_name_542750(reinterpret_cast<uint8_t*>(global_5b7f14_get()),
                                                                   at<const char*>(n, 0xc));
                    at<void*>(obj, 0x8c) = dobj;
                    if (!dobj) bt_fatal(str_51(0x58adb0), at(n, 0xc), a2);
                    at<uint32_t>(obj, 0x40) = (at<uint32_t>(obj, 0x40) & ~5u) | 2;
                    break;
                }
                case 4:
                    bt_log(str_51(0x58ad90), at(n, 0xc), at(n, 0x10));
                    break;
                case 5:
                    bt_log(str_51(0x58ad74), at(n, 0xc));
                    break;
                case 6:
                    bt_log(str_51(0x58ad58), at(n, 0xc));
                    break;
                case 7: {
                    bt_log(str_51(0x58ad34), at(n, 0x10), at(n, 0x14));
                    int* const task = static_cast<int*>(table_500_find_by_name_538280(at<const char*>(n, 0xc)));
                    if (task) {
                        void* ctx[2] = {obj, n};
                        uint8_t* const inst = table_instance_new_5379f0(*task, reinterpret_cast<void*>(a1), 0,
                                                                        reinterpret_cast<int>(a2), reinterpret_cast<int>(ctx));
                        std::strcpy(reinterpret_cast<char*>(inst + 0x30), at<const char*>(n, 0x10));
                    } else {
                        bt_fatal(str_51(0x58ad04), at(n, 0x10), a2);
                    }
                    break;
                }
                case 8: {
                    bt_log(str_51(0x58acd4), at(n, 0x10), at(n, 0x14), at(n, 0x18));
                    void* const task = list_find_by_name_30_51c9d0(reinterpret_cast<uint8_t*>(a1), at<const char*>(n, 0x10));
                    if (task) {
                        input_dispatch(reinterpret_cast<int>(task), 0xc14, reinterpret_cast<int>(obj), reinterpret_cast<int>(n));
                    } else {
                        bt_fatal(str_51(0x58aca0), at(n, 0x10), a2, a2);
                    }
                    break;
                }
                case 9: {
                    const uint32_t f = at<uint32_t>(a2, 0x20) & ~2u;
                    at<uint32_t>(a2, 0x20) = f;
                    if (at(n, 0xc) == 1) at<uint32_t>(a2, 0x20) = f | 2;
                    bt_log(str_51(0x58ac78), at(n, 0xc));
                    break;
                }
                default:
                    break;
                }
            }
            at<uint32_t>(ev, 4) |= 1;
        }
        ++i;
        off += 0x10;
    } while (i < last + 1);
    return i;
}
RE_HOOK(0x51be70, ss_sequence_update_51be70, "83 ec 08 53 8b 5c 24 18 55 56");

// ---- Paket w18_4: große Funktionen aus 0x510000 bis 0x51ffff ----
namespace {
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const locale_text_1a7 = re::orig<const char* __cdecl(int)>(0x4aed10);
auto* const locale_text_1c6 = re::orig<const char* __cdecl(int)>(0x4aed50);
auto* const entry_kind_check_4aeca0 = re::orig<int __cdecl(void*)>(0x4aeca0);
auto* const table_592488_entry = re::orig<int __cdecl(int)>(0x4b0040);
auto* const renderer_view_reset_4aebb0 = re::orig<int __cdecl(int, int, int)>(0x4aebb0);
auto* const table_entry_4aeb90 = re::orig<void* __cdecl(void*, int)>(0x4aeb90);
auto* const string_draw_minus_width_538730 =
    re::orig<int __cdecl(int, int, int, float, float, float, uint32_t)>(0x538730);
const float& g_float_55c738 = re::global<const float>(0x55c738);

// Zeiger aus der Layouttabelle (je Eintrag 12 Byte, erstes Wort: Rechteck x +0xc, y +0x10, Breite +0x14).
uint8_t* layout_w181(uint32_t addr) { return re::global<uint8_t*>(addr); }

// x87 wie im Original (ein Rundungsschritt beim FSTP), unabhängig von der FPU-Genauigkeit.
float x87_add_int_w181(int v, float acc) {  // v + acc
    float r;
    __asm {
        fild dword ptr [v]
        fadd acc
        fstp r
    }
    return r;
}
float x87_sub_int_w181(float a, int n) {  // a - n
    float r;
    __asm {
        fild dword ptr [n]
        fsubr a
        fstp r
    }
    return r;
}
// Abschneiden mit dem Original-__ftol (0x54dd50), Zwischenwerte in Erweiterung.
__declspec(naked) int __cdecl ftol_w181(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
__declspec(naked) int __cdecl ftol_mul_int_w181(int, float) {  // ftol(v * f)
    __asm {
        fild dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
__declspec(naked) int __cdecl ftol_mul_w181(float, float) {  // ftol(a * b)
    __asm {
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 8]
        mov eax, 0x54dd50
        call eax
        ret
    }
}
// ftol(min(a * 255 + 0x55c52c, 255)), Vergleich wie im Original (NaN bleibt ungeklemmt).
__declspec(naked) int __cdecl ftol_scaled_clamped_w181(float) {
    __asm {
        fld dword ptr [esp + 4]
        mov eax, 0x55c314
        fmul dword ptr [eax]
        mov eax, 0x55c52c
        fadd dword ptr [eax]
        mov eax, 0x55c314
        fcom dword ptr [eax]
        fnstsw ax
        test ah, 0x41
        jnz keep
        fstp st(0)
        mov eax, 0x55c314
        fld dword ptr [eax]
    keep:
        mov eax, 0x54dd50
        call eax
        ret
    }
}
}  // namespace

// Werteseite der Einheit p (Auswahl +0x2f4): Name, Bild, Beschriftungen 0x1e1..0x1e5 mit Werten aus p+0x34+32*i
// (mal Faktor), acht Felder mit Farben nach den Tabellen +0x98 und +0x2f8, Zusatzbild nach Bit 1/3/4 von +0x44 und
// Hinweis 0x3ed bei abweichendem +0x54. Rückgabe wie EAX.
// FUNCTION: STTA 0x51f080
int __cdecl unit_stats_screen_draw_51f080(int view, uint8_t* p) {
    uint8_t* const obj = at<uint8_t*>(p, 4);
    const int idx = at<int>(p, 0x2f4);
    uint8_t* const v10 = at<uint8_t*>(obj, 0x10);
    uint8_t* b = at<uint8_t*>(at<uint8_t*>(p, 0x304), idx * 4 + 0x1f4);
    uint8_t* const a = at<uint8_t*>(at<uint8_t*>(obj, 0x18), idx * 4 + 0x1f4);
    float scale;
    if (at<uint8_t>(a, 0x44) & 2) {
        b = a;
        scale = 0.0f;
    } else if (at<int>(p, 0x2dc) == 0) {
        scale = at<float>(p, 0x2ec) * g_float_55c738;
    } else {
        scale = 1.0f;
    }
    uint8_t* const stats = p + idx * 32 + 0x34;
    const int font = global_5b1910_get();
    const float off = x87_sub_int_w181(g_float_55c960, at<int>(at<uint8_t*>(at<uint8_t*>(v10, 0xc), 0x74), 0x4c));
    uint8_t* const rt = renderer_table();
    reinterpret_cast<int(__cdecl*)(int)>(at<void*>(rt, 0x40))(display_get());

    uint8_t* r = layout_w181(0x58af40);
    float y = static_cast<float>(at<int>(r, 0x10));
    float x = x87_add_int_w181(at<int>(r, 0xc), off);
    const char* t = locale_text_1a7(at<int>(b, 0x54));
    string_draw_5386a0(view, font, reinterpret_cast<int>(va_format(str_51(0x56c64c), t, b)), x, y, 1.0f, 0xffcfe1ff);

    r = layout_w181(0x58afb8);
    const int kind = entry_kind_check_4aeca0(b + 0x48);
    const int ent = table_592488_entry(at<int>(b, 0x84));
    const int img = renderer_view_reset_4aebb0(at<int>(at<uint8_t*>(p, 4), 0x1c), ent, kind);
    y = static_cast<float>(at<int>(r, 0x10));
    x = x87_add_int_w181(at<int>(r, 0xc), off);
    quad_submit_53a900(reinterpret_cast<void*>(view), reinterpret_cast<void*>(img), x, y, 0x3f800000, 0xffffffff);

    auto label = [&](uint32_t row, int id, uint32_t color) {
        uint8_t* const g = layout_w181(row);
        const float yy = static_cast<float>(at<int>(g, 0x10));
        const float xx = x87_add_int_w181(at<int>(g, 0xc), off);
        string_draw_5386a0(view, font, locale_get_string(id), xx, yy, 1.0f, color);
    };
    auto value = [&](uint32_t row, int v, uint32_t color) {
        uint8_t* const g = layout_w181(row);
        const float yy = static_cast<float>(at<int>(g, 0x10));
        const float xx = x87_add_int_w181(at<int>(g, 0x14) + at<int>(g, 0xc), off);
        string_draw_minus_width_538730(view, font, reinterpret_cast<int>(va_format(str_51(0x5610d4), v)), xx, yy, 1.0f,
                                       color);
    };
    label(0x58afc4, 0x1e1, 0xffcfe1ff);
    value(0x58afd0, ftol_mul_int_w181(at<int>(stats, 0x10), scale), 0xffcfe1ff);
    label(0x58afdc, 0x1e2, 0xffcfe1ff);
    value(0x58afe8, ftol_mul_int_w181(at<int>(stats, 0x8), scale), 0xffcfe1ff);
    label(0x58aff4, 0x1e3, 0xffcfe1ff);
    value(0x58b000, ftol_mul_int_w181(at<int>(stats, 0xc), scale), 0xffcfe1ff);
    label(0x58b00c, 0x1e4, 0xffcfe1ff);
    value(0x58b018, ftol_w181(scale), 0xffcfe1ff);
    label(0x58b024, 0x1e5, 0xffff0000);
    value(0x58b030, ftol_mul_int_w181(at<int>(stats, 0x14), scale), 0xffff0000);

    int i = 0;
    for (uint32_t tab = 0x58af4c; tab < 0x58afac; tab += 0xc, ++i) {
        uint32_t color = 0xff323232;
        if (!(at<uint8_t>(b, 0x44) & 2)) {
            if (at<int>(a, 0x98 + i * 4) == 1) {
                color = 0xffffffff;
            } else if (at<int>(b, 0x98 + i * 4) == 1) {
                const int cur = at<int>(p, 0x2f8);
                if (cur > i) {
                    color = 0xffffffff;
                } else if (cur == i) {
                    const uint32_t c = static_cast<uint8_t>(ftol_scaled_clamped_w181(at<float>(p, 0x2e0)));
                    color = 0xff000000u | c << 16 | c << 8 | c;
                    uint8_t* const g = layout_w181(0x58afac);
                    const float yy = static_cast<float>(at<int>(g, 0x10));
                    const float xx = x87_add_int_w181(at<int>(g, 0x14) / 2 + at<int>(g, 0xc), off);
                    const int s = reinterpret_cast<int>(locale_text_1c6(i));
                    string_draw_minus_scaled_width_5386e0(reinterpret_cast<void*>(view), global_5b1910_get(), s, xx, yy,
                                                          0x3f800000, 0xffff0000);
                }
            }
        }
        uint8_t* const g = re::global<uint8_t*>(tab);
        void* const pic = table_entry_4aeb90(at<void*>(at<uint8_t*>(p, 4), 0x1c), i);
        const float yy = static_cast<float>(at<int>(g, 0x10));
        const float xx = x87_add_int_w181(at<int>(g, 0xc), off);
        quad_submit_53a900(reinterpret_cast<void*>(view), pic, xx, yy, 0x3f800000, color);
    }

    if (at<uint8_t>(a, 0x44) & 2) {
        const uint32_t c = static_cast<uint8_t>(ftol_mul_w181(at<float>(p, 0x2e4), g_volume_scale));
        const uint32_t color = 0xff000000u | c << 16 | c << 8 | c;
        const uint32_t fl = at<uint32_t>(a, 0x44);
        uint8_t* const g = layout_w181(0x58b048);
        int pic;
        if (fl & 8)
            pic = re::global<int>(0x58b06c);
        else
            pic = (fl & 0x10) ? re::global<int>(0x58b060) : re::global<int>(0x58b054);
        const float yy = static_cast<float>(at<int>(g, 0x10));
        const float xx = x87_add_int_w181(at<int>(g, 0xc), off);
        const int q = quad_submit_53a900(reinterpret_cast<void*>(view), reinterpret_cast<void*>(pic), xx, yy, 0x3f800000,
                                         color);
        const uint8_t fb = at<uint8_t>(a, 0x44);
        if (fb & 2) return static_cast<int>((static_cast<uint32_t>(q) & 0xffffff00u) | fb);
    }
    const int bu = at<int>(b, 0x54);
    const int au = at<int>(a, 0x54);
    if (au == bu) return au;
    uint8_t* const g = layout_w181(0x58b03c);
    const float yy = static_cast<float>(at<int>(g, 0x10));
    const float xx = x87_add_int_w181(at<int>(g, 0x14) / 2 + at<int>(g, 0xc), off);
    const char* const name = locale_text_1a7(bu);
    const char* const fmt = reinterpret_cast<const char*>(locale_get_string(0x3ed));
    const int s = reinterpret_cast<int>(va_format(fmt, name));
    return string_draw_minus_scaled_width_5386e0(reinterpret_cast<void*>(view), global_5b1910_get(), s, xx, yy, 0x3f800000,
                                                 0xffff0000);
}
RE_HOOK(0x51f080, unit_stats_screen_draw_51f080, "83 ec 18 8b 44 24 20 53 55 56");

// ---- Welle 19, Paket 3 (große Funktionen, 0x510000 bis 0x51ffff)
namespace {
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(int)>(0x53f1f0);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(int)>(0x53f970);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, int, int*, float)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<uint8_t* __cdecl(int, int, int, int, const void*, int)>(0x5400b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(int, int, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(int, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(int, const char*)>(0x5401a0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const fn_510a20 = re::orig<int __cdecl(int, uint8_t*, int)>(0x510a20);
const char* const& g_thrustbrake1_name_589f2c = re::global<const char* const>(0x589f2c);
const char* const (&g_cargoship_trace_names_589f18)[5] = re::global<const char* const[5]>(0x589f18);  // ..., gearDown, ...

auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const working_dir_copy_533c60 = re::orig<char* __cdecl(char*, const char*, const char*)>(0x533c60);
auto* const copy_working_dir_533cd0 = re::orig<int __cdecl()>(0x533cd0);
auto* const set_working_directory = re::orig<void __cdecl(const char*)>(0x533b60);
auto* const workdir_restore = re::orig<void __cdecl()>(0x533d00);
auto& get_private_profile_int_a = re::global<UINT(__stdcall*)(const char*, const char*, INT, const char*)>(0x55c0a8);
auto& get_private_profile_string_a =
    re::global<DWORD(__stdcall*)(const char*, const char*, const char*, char*, DWORD, const char*)>(0x55c08c);
const float& g_float_55c95c = re::global<const float>(0x55c95c);
const float& g_float_55c31c = re::global<const float>(0x55c31c);

// Sprite name über die Ladefunktion der Anzeige (Tabelle +0x74, +8, Eintrag +0x7c) nach dst laden.
void display_load_sprite_510080(const char* name, void* dst) {
    uint8_t* const vt = at<uint8_t*>(at<uint8_t*>(reinterpret_cast<uint8_t*>(display_get()), 0x74), 8);
    reinterpret_cast<int(__cdecl*)(int, const char*, void*, int)>(at<void*>(vt, 0x7c))(display_get(), name, dst, 1);
}

// d = *a - *b (x87), bei d < 0.0 (oder NaN) Vorzeichen umdrehen; ist d < 0x55c570 (oder NaN), *dst = (d - 1.0) * 0x55c950.
__declspec(naked) void __cdecl brake_volume_510080(const float* a, const float* b, float* dst) {
    __asm {
        mov eax, [esp + 4]
        mov ecx, [esp + 8]
        fld dword ptr [eax]
        fsub dword ptr [ecx]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz not_negative
        fchs
    not_negative:
        fcom dword ptr ds:[0x55c570]
        fnstsw ax
        test ah, 1
        jz keep
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c950]
        mov ecx, [esp + 12]
        fstp dword ptr [ecx]
        ret
    keep:
        fstp st(0)
        ret
    }
}

// *acc += frame_seconds_avg() (Summe ungerundet verglichen wie im Original); 1, wenn sie größer als 0x55c424 ist (NaN: 0).
__declspec(naked) int __cdecl frame_accum_gt_55c424_510080(float* acc) {
    __asm {
        mov eax, 0x533f10  // frame_seconds_avg
        call eax
        mov ecx, [esp + 4]
        fadd dword ptr [ecx]
        fst dword ptr [ecx]
        fcomp dword ptr ds:[0x55c424]
        fnstsw ax
        test ah, 0x41
        jnz not_greater
        mov eax, 1
        ret
    not_greater:
        xor eax, eax
        ret
    }
}

// Spur aus dem Feld p+off am Objekt +0x14 starten (0x5402d0 mit 0.0, danach 0x5405b0 mit Rückruf 0x53f5d0).
void cargoship_trace_start_510080(uint8_t* p, int off, uint32_t flags, uint32_t scale) {
    spw_field_set_float_scaled_5402d0(at<int>(p, 0x14), at<int>(p, off), 0.0f);
    spw_entries_set_fields_flags_5405b0(at<int>(p, 0x14), at<int>(p, off), 0xffffffffu, 0x53f5d0, 0, flags, scale);
}

// Die fünf Spuren (Namen ab 0x589f18) am Objekt +0x14 nach +0x18 bis +0x28 holen und für jede ein Ereignis mit Rückruf
// engine_noop und dem Kontext (p, Index) eintragen.
void cargoship_traces_init_510080(uint8_t* p) {
    for (int i = 0; i < 5; i++)
        at<int>(p, 0x18 + i * 4) = spw_find_trace_by_name_5401a0(at<int>(p, 0x14), g_cargoship_trace_names_589f18[i]);
    struct {
        uint8_t* p;
        int i;
    } ctx;
    ctx.p = p;
    for (int i = 0; i < 5; i++) {
        ctx.i = i;
        event_insert_type_field_5421a0(at<int>(p, 0x14), 0, at<int>(p, 0x18 + i * 4), reinterpret_cast<const void*>(0x53f5c0),
                                       &ctx);
    }
}
}  // namespace

// Nachrichten des Frachtschiffs (Meldungen STSS_MESS_CARGOSHIP_*): 1 Init (Sprite, Tabellenwert 0x13, Nachricht 0xc19 an sich
// selbst, Zeitgeber), 2 Abbau, 8 Triebwerkslautstärke über den Knoten thrustbrake1, 0x10 weiter an 0x510a20, 0xc13 Nachricht 2,
// 0xc14 Skriptbefehl a5[3] (0 bis 13), 0xc19 Objekt Cargo.pow suchen oder anlegen. Danach immer die Standardbehandlung 0x538140,
// deren Ergebnis zurückkommt.
// FUNCTION: STTA 0x510080
int __cdecl cargoship_on_message_510080(uint8_t* obj, int a2, uint32_t msg, int a4, int* a5) {
    uint8_t* const p = at<uint8_t*>(at<uint8_t*>(obj, 0x2c), 8);
    const int self = reinterpret_cast<int>(obj);
    if (msg > 0x10) {
        if (msg == 0xc13) {
            message_queue_add_norc_5381f0(self, 2, 0, 0);
        } else if (msg == 0xc14) {
            switch (static_cast<uint32_t>(a5[3])) {
                case 0:
                    node_slot_acquire_30_511a70(self, p, 1);
                    break;
                case 1:
                    node_slot_release_30_clear_68_511ae0(p, 1);
                    break;
                case 2:
                    node_slot_acquire_30_511a70(self, p, 0);
                    break;
                case 3:
                    node_slot_release_30_clear_68_511ae0(p, 0);
                    for (int i = 0; i < 8; i++) {
                        int& n = at<int>(p, 0x70 + i * 4);
                        if (n) node_move_children_and_requeue_53f1f0(n);
                        n = 0;
                    }
                    break;
                case 4:
                    cargoship_trace_start_510080(p, 0x28, 9, 0x3f800000);
                    sound_play_slot_plain_4f4870(0x305, at<uint8_t*>(p, 0x10) + 0x44);
                    break;
                case 5:
                    cargoship_trace_start_510080(p, 0x1c, 9, 0x3f800000);
                    sound_play_slot_plain_4f4870(0x306, at<uint8_t*>(p, 0x10) + 0x44);
                    break;
                case 6:
                    cargoship_trace_start_510080(p, 0x20, 9, 0x3f800000);
                    sound_play_slot_plain_4f4870(0x308, at<uint8_t*>(p, 0x10) + 0x44);
                    if (at<int>(p, 0x60) >= 0) {
                        sample_stop_4f4c70(at<int>(p, 0x60));
                        at<int>(p, 0x60) = -1;
                    }
                    break;
                case 7: {
                    cargoship_trace_start_510080(p, 0x24, 9, 0x3f800000);
                    uint8_t* const q = at<uint8_t*>(p, 0x14);
                    bt_log(str_51(0x58a0d8), static_cast<double>(at<float>(q, 0x18)), static_cast<double>(at<float>(q, 0x1c)),
                           static_cast<double>(at<float>(q, 0x20)));  // STSS_MESS_CARGOSHIP_DOOR_CLOSE
                    const float down[3] = {0.0f, -1.0f, 0.0f};
                    float out[3];
                    quat_rotate_vec3_53d050(reinterpret_cast<const float*>(at<uint8_t*>(p, 0x14) + 0x24), down, out);
                    sound_play_slot_plain_4f4870(0x309, at<uint8_t*>(p, 0x10) + 0x44);
                    break;
                }
                case 8:
                    cargoship_trace_start_510080(p, 0x18, 1, 0);
                    break;
                case 9:
                    message_queue_add_norc_5381f0(self, 2, 0, 0);
                    break;
                case 10:
                    break;
                case 11: {
                    char nm[256];
                    crt_sscanf_54d6d9(reinterpret_cast<const char*>(a5[6]), str_51(0x56477c), nm);
                    bt_log(str_51(0x58a0b0), nm);
                    at<void*>(p, 0x14) = list_28_find_by_name_542750(reinterpret_cast<uint8_t*>(global_5b7f14_get()), nm);
                    if (!at<void*>(p, 0x14)) {
                        int h = 0;
                        file_load_dispatch_wrapper_545d20(str_51(0x58a120), display_get(), &h, 1.0f);  // Export/Pows/Cargo.pow
                        const float t[8] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f};
                        uint8_t* const r = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, t, 0);
                        at<uint8_t*>(p, 0x14) = r;
                        if (r) at<uint32_t>(r, 0xc) |= 0x8000000;
                        spw_entries_set_fields_flags_5405b0(at<int>(p, 0x14), 0, 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
                        set_name_field_148_542720(at<int>(p, 0x14), nm);
                        bt_log(str_51(0x58a090), at<int>(p, 0x14), nm);
                        cargoship_traces_init_510080(p);
                    }
                    entry_find_or_create_511c10(at<int>(p, 0x14), &at<int>(p, 0x98), 4);
                    break;
                }
                case 12: {
                    char nm[256];
                    crt_sscanf_54d6d9(reinterpret_cast<const char*>(a5[6]), str_51(0x56477c), nm);
                    void* const q = list_28_find_by_name_542750(reinterpret_cast<uint8_t*>(global_5b7f14_get()), nm);
                    if (q) {
                        entries_clear_bit1_by_key_51cba0(at<uint8_t*>(obj, 0x14), static_cast<uint32_t>(reinterpret_cast<uintptr_t>(q)));
                        node_recycle_by_key_511d90(reinterpret_cast<int>(q));
                        spw_object_free_53f970(reinterpret_cast<int>(q));
                    }
                    at<int>(p, 0x14) = 0;
                    at<int>(p, 0x98) = 0;
                    break;
                }
                case 13:
                    at<int>(p, 0x9c) = 0;
                    break;
                default:
                    break;
            }
            bt_log(str_51(0x5872a0), a5[6]);  // "[%s]"
        } else if (msg == 0xc19) {
            char nm[256];
            crt_sscanf_54d6d9(reinterpret_cast<const char*>(a4), str_51(0x56477c), nm);
            bt_log(str_51(0x58a138), nm);  // SGM_ST_SS_DROPSHIP_INIT ...
            at<void*>(p, 0x14) = list_28_find_by_name_542750(reinterpret_cast<uint8_t*>(global_5b7f14_get()), nm);
            if (!at<void*>(p, 0x14)) {
                int h = 0;
                file_load_dispatch_wrapper_545d20(str_51(0x58a120), display_get(), &h, 1.0f);  // Export/Pows/Cargo.pow
                uint32_t t[8];
                memcpy(t, reinterpret_cast<const uint8_t*>(a5) + 0x44, sizeof(t));
                uint8_t* const r = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, t, 0);
                at<uint8_t*>(p, 0x14) = r;
                if (r) at<uint32_t>(r, 0xc) |= 0x8000000;
                spw_entries_set_fields_flags_5405b0(at<int>(p, 0x14), 0, 0xffffffffu, 0x53f5d0, 0, 9, 0x3f800000);
                set_name_field_148_542720(at<int>(p, 0x14), reinterpret_cast<const char*>(a4));
                bt_log(str_51(0x58a104), at<int>(p, 0x14));
                at<uint32_t>(at<uint8_t*>(p, 0x14), 0xc) |= 0x8000000;
                at<uint32_t>(at<uint8_t*>(p, 0x14), 0xcc) = 0x41a00000;  // 20.0
                entry_find_or_create_511c10(at<int>(p, 0x14), &at<int>(p, 0x98), 4);
            }
            if (at<int>(p, 0x60) < 0 && at<int>(p, 0x64) != 0)
                at<int>(p, 0x60) = sound_play_plain_volume_4f4c10(0x2fb, at<uint8_t*>(p, 0x10) + 0x44);
            cargoship_traces_init_510080(p);
        }
    } else if (msg == 0x10) {
        if (at<int>(p, 0x14) != 0) {
            const int k = at<int>(reinterpret_cast<uint8_t*>(a4), 0x10);
            if (k == 0) {
                if (at<int>(p, 0x30)) fn_510a20(a4, p, 0);
            } else if (k == 1) {
                if (at<int>(p, 0x34)) fn_510a20(a4, p, 1);
            }
        }
    } else if (msg == 1) {
        at<int>(p, 0xc) = a4;
        at<int>(p, 0x10) = *a5;
        entries_resolve_type8_pairs_51ca70(reinterpret_cast<uint8_t*>(a4), reinterpret_cast<const char**>(0x589f60), 0xe);
        at<int>(p, 0x30) = 0;
        at<int>(p, 0x34) = 0;
        at<int>(p, 0x50) = 0;
        at<int>(p, 0x54) = 0;
        at<uint32_t>(p, 0x5c) = 0x3f800000;
        for (int i = 0; i < 8; i++) at<int>(p, 0x70 + i * 4) = 0;
        display_load_sprite_510080(str_51(0x561218), p + 0x2c);  // sprites/effects/thrusters2.ppm
        const int t = table_5bb148_int(0x13);
        at<int>(p, 0x58) = t ? at<int>(reinterpret_cast<uint8_t*>(t), 8) : 0;
        at<int>(p, 0x60) = -1;
        at<int>(p, 0x64) = 1;
        at<int>(p, 0x9c) = 1;
        input_dispatch(self, 0xc19, reinterpret_cast<int>(str_51(0x58a084)), *a5);  // "CargoShip"
        at<int>(p, 0) = timer_add_537610(self, 1, 0, 1);
    } else if (msg == 2) {
        for (int i = 0; i < 8; i++) {
            if (at<int>(p, 0x70 + i * 4)) node_move_children_and_requeue_53f1f0(at<int>(p, 0x70 + i * 4));
        }
        if (at<int>(p, 0x60) >= 0) {
            sample_stop_4f4c70(at<int>(p, 0x60));
            at<int>(p, 0x60) = -1;
        }
        for (int i = 0; i < 2; i++) node_slot_release_30_clear_68_511ae0(p, i);
        if (at<int>(p, 0)) {
            timer_delete(at<int>(p, 0));
            at<int>(p, 0) = 0;
        }
        if (at<int>(p, 0x14) && at<int>(p, 0x9c) == 1) {
            node_recycle_by_key_511d90(at<int>(p, 0x14));
            spw_object_free_53f970(at<int>(p, 0x14));
        }
        at<int>(p, 0x14) = 0;
        at<int>(p, 0x98) = 0;
        bt_log(str_51(0x58a164));  // "Cargoship killed!"
    } else if (msg == 8) {
        if (at<int>(p, 0x60) >= 0) sound_set_entry_vec3_4f55d0(at<int>(p, 0x60), at<uint8_t*>(p, 0x10) + 0x44);
        if (at<int>(p, 0x14) != 0) {
            cast_vector_from_quat_4704a0(at<int>(p, 0x14), at<int>(p, 0x98));
            uint32_t m[16];
            int scratch;
            // Anders als beim Rückholboot (0x5048a0) geht es hier weiter, wenn die Suche 0 liefert.
            if (spw_find_named_child_then_541430_541a60(at<int>(p, 0x14), g_thrustbrake1_name_589f2c, m, &scratch)) {
                at<uint32_t>(p, 0x5c) = 0x3f800000;
            } else {
                uint32_t a[3] = {m[12], m[13], m[14]};
                uint32_t b[3] = {m[12], m[13], m[14]};
                if (!grid_tri_height_544540(global_5b7f14_get(), reinterpret_cast<float*>(b))) at<uint32_t>(p, 0x5c) = 0x3f800000;
                brake_volume_510080(reinterpret_cast<const float*>(&a[2]), reinterpret_cast<const float*>(&b[2]), &at<float>(p, 0x5c));
                if (at<int>(p, 0x68) == 1 && frame_accum_gt_55c424_510080(&at<float>(p, 0x6c))) {
                    at<int>(p, 0x6c) = 0;
                    sound_play_slot_plain_4f4870(0x307, a);
                }
            }
        }
    }
    return message_on_2_release_notify_538140(self, a2, static_cast<int>(msg), a4, reinterpret_cast<int>(a5));
}
RE_HOOK(0x510080, cargoship_on_message_510080, "8b 4c 24 04 81 ec 60 01 00 00");

// ---- Skriptsequenz laden (0x51ad50)
namespace {
// Zeichenpuffer im Stapelrahmen wie im Original (ESP+0x4c bis +0xc88), damit überlange Werte in dieselben Nachbarpuffer laufen.
struct SeqLoadFrame51ad50 {
    char s4c[0x64];       // +0x4c
    char sb0[0x20];       // +0xb0
    char sd0[0x20];       // +0xd0
    char sf0[0x20];       // +0xf0
    char ini[0x108];      // +0x110 voller INI-Pfad
    char s218[0x64];      // +0x218
    char section[0x104];  // +0x27c
    char key[0x104];      // +0x380
    char value[0x400];    // +0x484
    char s884[0x200];     // +0x884
    char cmdkey[0x104];   // +0xa84 "N%dC%d"
    char sb88[0x100];     // +0xb88
};

// Befehlseintrag (Liste ce+8) mit Schlüssel key und n Zeichenketten anlegen: Kopf hdr Byte, die Zeiger auf die Kopien ab +first.
uint8_t* seq_cmd_strings_51ad50(uint8_t* ce, int key, int hdr, int first, const char* const* s, int n) {
    size_t len[3];
    size_t total = 0;
    for (int i = 0; i < n; i++) {
        len[i] = strlen(s[i]) + 1;
        total += len[i];
    }
    uint8_t* const e = static_cast<uint8_t*>(list_alloc_with_key_51b900(ce, static_cast<int>(total) + hdr, key));
    char* d = reinterpret_cast<char*>(e) + hdr;
    for (int i = 0; i < n; i++) {
        at<char*>(e, first + i * 4) = d;
        d += len[i];
    }
    for (int i = 0; i < n; i++) memcpy(at<char*>(e, first + i * 4), s[i], strlen(s[i]) + 1);
    return e;
}

// Rumpf von 0x51ad50; false heißt: weiter zur Fehlermeldung "[SS]: Error in Scripted Sequence".
bool seq_load_body_51ad50(SeqLoadFrame51ad50& f, uint8_t*& res) {
    const char* const def = str_51(0x58ab98);      // "Definition"
    const char* const name_key = str_51(0x56afd4);
    const char* const dflt = str_51(0x5b188c);
    const int n = static_cast<int>(get_private_profile_int_a(def, str_51(0x58aba4), 0, f.ini));  // NumComponents
    if (n == 0) return false;
    res = static_cast<uint8_t*>(heap_alloc_zero(g_main_heap, n * 0x94 + 0x30));
    if (!res) {
        bt_fatal(str_51(0x58ab5c));
        return false;
    }
    at<int>(res, 0x24) = n;
    if (!get_private_profile_string_a(def, name_key, dflt, reinterpret_cast<char*>(res), 0x20, f.ini)) return false;
    const int len = static_cast<int>(get_private_profile_int_a(def, str_51(0x58ab54), 0, f.ini));  // Length
    at<int>(res, 0x28) = len;
    if (len == 0) return false;
    at<float>(res, 0x2c) = static_cast<float>(static_cast<double>(len) * static_cast<double>(g_float_55c95c));
    int cmd = 0;
    int flag40 = 0;
    int flag44 = 0;
    for (int i = 0; i < at<int>(res, 0x24); i++) {
        uint8_t* const comp = res + 0x30 + i * 0x94;
        crt_sprintf(f.section, str_51(0x58ab50), i);
        if (!get_private_profile_string_a(f.section, name_key, dflt, reinterpret_cast<char*>(comp), 0x20, f.ini)) return false;
        at<int>(comp, 0x64) = static_cast<int>(get_private_profile_int_a(f.section, str_51(0x58ab4c), 0, f.ini));
        at<int>(comp, 0x68) = static_cast<int>(get_private_profile_int_a(f.section, str_51(0x58ab48), 0, f.ini));
        at<int>(comp, 0x6c) = static_cast<int>(get_private_profile_int_a(f.section, str_51(0x58ab44), 0, f.ini));
        if (get_private_profile_string_a(f.section, str_51(0x58ab3c), dflt, reinterpret_cast<char*>(comp) + 0x20, 0x20, f.ini))
            at<uint32_t>(comp, 0x40) |= 0x10;  // "Target"
        // Positionen: je 0x2c Byte, %d und neun Floats ab +8, alle mal 0x55c31c.
        if (at<int>(comp, 0x64) != 0) {
            at<void*>(comp, 0x7c) = heap_alloc(g_main_heap, at<int>(comp, 0x64) * 0x2c);
            for (int j = 0; j < at<int>(comp, 0x64); j++) {
                uint8_t* const e = at<uint8_t*>(comp, 0x7c) + j * 0x2c;
                crt_sprintf(f.key, str_51(0x58ab38), j);
                if (!get_private_profile_string_a(f.section, f.key, dflt, f.value, 0x400, f.ini)) {
                    bt_fatal(str_51(0x58aa54), f.key, res);  // Invalid position key
                    return false;
                }
                crt_sscanf_54d6d9(f.value, str_51(0x58ab18), e, e + 8, e + 0xc, e + 0x10, e + 0x14, e + 0x18, e + 0x1c, e + 0x20,
                                  e + 0x24, e + 0x28);
                for (int o = 8; o <= 0x28; o += 4) at<float>(e, o) = at<float>(e, o) * g_float_55c31c;
            }
        }
        // Drehungen: je 0x28 Byte, %d und acht Floats ab +8; +8, +0xc, +0x10, +0x18, +0x1c, +0x20 werden negiert (FCHS).
        if (at<int>(comp, 0x68) != 0) {
            at<void*>(comp, 0x80) = heap_alloc(g_main_heap, at<int>(comp, 0x68) * 0x28);
            for (int j = 0; j < at<int>(comp, 0x68); j++) {
                uint8_t* const e = at<uint8_t*>(comp, 0x80) + j * 0x28;
                crt_sprintf(f.key, str_51(0x58ab14), j);
                if (!get_private_profile_string_a(f.section, f.key, dflt, f.value, 0x400, f.ini)) {
                    bt_fatal(str_51(0x58aa1c), f.key, res);  // Invalid rotation key
                    return false;
                }
                crt_sscanf_54d6d9(f.value, str_51(0x58aaf8), e, e + 8, e + 0xc, e + 0x10, e + 0x14, e + 0x18, e + 0x1c, e + 0x20,
                                  e + 0x24);
                static const int neg[6] = {8, 0xc, 0x10, 0x18, 0x1c, 0x20};
                for (int o : neg) at<uint32_t>(e, o) ^= 0x80000000u;
            }
        }
        // Befehle: je 0x10 Byte (%d, +4 = 0, Liste +8), Unterbefehle aus den Schlüsseln N<j>C<k>, bis einer fehlt.
        if (at<int>(comp, 0x6c) != 0) {
            at<void*>(comp, 0x84) = heap_alloc(g_main_heap, at<int>(comp, 0x6c) << 4);
            for (int j = 0; j < at<int>(comp, 0x6c); j++) {
                uint8_t* const ce = at<uint8_t*>(comp, 0x84) + j * 0x10;
                at<int>(ce, 4) = 0;
                crt_sprintf(f.key, str_51(0x58aaf4), j);
                if (!get_private_profile_string_a(f.section, f.key, dflt, f.value, 0x400, f.ini)) {
                    bt_fatal(str_51(0x58a9e8), f.key, res);  // Invalid command key
                    return false;
                }
                crt_sscanf_54d6d9(f.value, str_51(0x5610d4), ce);  // "%d"
                list_init(ce + 8);
                int k = 0;
                crt_sprintf(f.cmdkey, str_51(0x58aaec), j, k);
                while (get_private_profile_string_a(f.section, f.cmdkey, dflt, f.value, 0x400, f.ini)) {
                    crt_sscanf_54d6d9(f.value, str_51(0x5610d4), &cmd);
                    switch (static_cast<uint32_t>(cmd)) {
                        case 0: {
                            crt_sscanf_54d6d9(f.value, str_51(0x58aae0), &cmd, f.s884);
                            const char* const s[1] = {f.s884};
                            seq_cmd_strings_51ad50(ce, cmd, 0x10, 0xc, s, 1);
                            break;
                        }
                        case 1: {
                            crt_sscanf_54d6d9(f.value, str_51(0x56b0b8), &cmd, &flag40);
                            uint8_t* const e = static_cast<uint8_t*>(list_alloc_with_key_51b900(ce, 0x10, cmd));
                            at<int>(e, 0xc) = flag40 != 0;
                            break;
                        }
                        case 2:
                        case 4: {
                            crt_sscanf_54d6d9(f.value, str_51(0x58aacc), &cmd, f.s218, f.s4c);
                            const char* const s[2] = {f.s218, f.s4c};
                            seq_cmd_strings_51ad50(ce, cmd, 0x14, 0xc, s, 2);
                            break;
                        }
                        case 3:
                        case 5:
                        case 6: {
                            crt_sscanf_54d6d9(f.value, str_51(0x58aae0), &cmd, f.s4c);
                            const char* const s[1] = {f.s4c};
                            seq_cmd_strings_51ad50(ce, cmd, 0x10, 0xc, s, 1);
                            break;
                        }
                        case 7: {
                            crt_sscanf_54d6d9(f.value, str_51(0x58aab0), &cmd, f.sd0, f.sb0, f.s884);
                            const char* const s[3] = {f.sd0, f.sb0, f.s884};
                            seq_cmd_strings_51ad50(ce, cmd, 0x18, 0xc, s, 3);
                            break;
                        }
                        case 8: {
                            crt_sscanf_54d6d9(f.value, str_51(0x58aab0), &cmd, f.sf0, f.sb88, f.s884);
                            const char* const s[3] = {f.sf0, f.sb88, f.s884};
                            uint8_t* const e = seq_cmd_strings_51ad50(ce, cmd, 0x1c, 0x10, s, 3);
                            at<int>(e, 0xc) = -1;
                            break;
                        }
                        case 9: {
                            crt_sscanf_54d6d9(f.value, str_51(0x56b0b8), &cmd, &flag44);
                            uint8_t* const e = static_cast<uint8_t*>(list_alloc_with_key_51b900(ce, 0x10, cmd));
                            at<int>(e, 0xc) = flag44 != 0;
                            break;
                        }
                        default:
                            bt_fatal(str_51(0x58aa8c), cmd);  // SS: [%d] is not a support command
                            break;
                    }
                    k++;
                    crt_sprintf(f.cmdkey, str_51(0x58aaec), j, k);
                }
            }
        }
    }
    return true;
}
}  // namespace

// Lädt eine Skriptsequenz (INI im Verzeichnis path): Abschnitt Definition (NumComponents, Name, Length), danach je Komponente
// Name, Ziel, Positionen, Drehungen und Befehle in einen Block aus dem Haupt-Heap (0x30 Kopf + 0x94 je Komponente). Bei Fehlern
// Meldung, Block frei und 0. Arbeitsverzeichnis wird vorher gesichert und danach wiederhergestellt.
// FUNCTION: STTA 0x51ad50
uint8_t* __cdecl scripted_sequence_load_51ad50(const char* path) {
    SeqLoadFrame51ad50 f;
    memset(f.ini, 0, 0x105);
    uint8_t* res = nullptr;
    working_dir_copy_533c60(f.ini, nullptr, path);
    copy_working_dir_533cd0();
    set_working_directory(path);
    if (seq_load_body_51ad50(f, res)) {
        workdir_restore();
        return res;
    }
    bt_fatal(str_51(0x58a9c0), path);  // [SS]: Error in Scripted Sequence
    if (res) heap_free(res);
    workdir_restore();
    return nullptr;
}
RE_HOOK(0x51ad50, scripted_sequence_load_51ad50, "81 ec 78 0c 00 00 53 55 56");
