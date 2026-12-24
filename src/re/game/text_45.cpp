// Nachbauten aus dem Adressbereich 0x450000 bis 0x45ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const dot_ge_45b210 = re::orig<int __cdecl(const float* a, const float* b, const float* c)>(0x45b210);
auto* const dir_sincos_set_45b190 = re::orig<void __cdecl(void* base, int index, float* v)>(0x45b190);
auto* const arc_move_update_452580 = re::orig<int __cdecl(float* p)>(0x452580);
auto* const fn_459ab0 = re::orig<int __cdecl(void* p)>(0x459ab0);
auto* const fn_458a00 = re::orig<int __cdecl(void* slot, const void* src)>(0x458a00);
}  // namespace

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
        case 0xd:
        case 0xe:
        case 0xf:
        case 0x12:
        case 0x13:
        case 0x17:
        case 0x1a:
            return 0x28;
        case 0x10:
        case 0x11:
        case 0x14:
        case 0x18:
        case 0x1b:
            return 0x14;
        default:
            return 0;
    }
}
RE_HOOK(0x453770, id_value_453770, "8b 44 24 04 83 c0 f3 83 f8 0e");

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

namespace {
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c340 = re::global<const float>(0x55c340);
uint8_t* bytes_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
}  // namespace

// 10 Slots ab +0x18 (je 0x28 Byte): bei gesetztem Bit 0 in +0xc und Wert (+0) >= Untergrenze den Wert um die Frame-Zeit
// senken; erreicht er die Untergrenze, Slot freigeben (+0xc = 0, Zähler +0x198 senken, Liste +0x10 löschen).
// FUNCTION: STTA 0x453a90
void __cdecl slots_fade_453a90(void* p) {
    const float dt = frame_seconds_get();
    uint8_t* slot = bytes_at(p, 0x18);
    for (int i = 0; i < 10; ++i, slot += 0x28) {
        if ((at<uint8_t>(slot, 0xc) & 1) == 0) continue;
        const float v = at<float>(slot, 0);
        if (!(v >= g_volume_min)) continue;
        const float nv = v - dt;
        at<float>(slot, 0) = nv;
        if (nv > g_volume_min) continue;
        at<int>(slot, 0xc) = 0;
        at<int>(p, 0x198) -= 1;
        void* list = at<void*>(slot, 0x10);
        if (list) {
            list_delete_safe(list);
            at<void*>(slot, 0x10) = nullptr;
        }
    }
}
RE_HOOK(0x453a90, slots_fade_453a90, "51 53 55 56 57 e8 66 04 0e 00");

// Bits der Maske *flags löschen, wenn der Zustand in a sie überflüssig macht: Bit 0 und 4 immer; Bit 1 bei +0x80 == 1;
// Bit 6 bei +0x5c == 1; Bit 3 bei +0x2c == +0x24; Bit 5 bei +0 == 0; Bit 8 bei g_volume_min < +0x3c < +0x4.
// FUNCTION: STTA 0x458f50
void __cdecl flags_clear_458f50(void* a, uint32_t* flags) {
    *flags &= ~0x11u;
    if ((*flags & 2) && at<int>(a, 0x80) == 1) *flags &= ~2u;
    if ((*flags & 0x40) && at<int>(a, 0x5c) == 1) *flags &= ~0x40u;
    if ((*flags & 8) && at<int>(a, 0x2c) == at<int>(a, 0x24)) *flags &= ~8u;
    if ((*flags & 0x20) && at<int>(a, 0) == 0) *flags &= ~0x20u;
    if ((*flags & 0x100) && at<float>(a, 0x3c) > g_volume_min && at<float>(a, 4) > at<float>(a, 0x3c)) {
        *flags &= ~0x100u;
    }
}
RE_HOOK(0x458f50, flags_clear_458f50, "8b 4c 24 08 ba 01 00 00 00 8b 01");

// Zeiten ab +0x40 (Zähler +0x7c) um die Frame-Zeit erhöhen; Einträge über der Konstante 0x55c340 entfernen und die
// folgenden in beiden Tabellen (+0 und +0x40) nachrücken lassen.
// FUNCTION: STTA 0x45b500
void __cdecl timers_age_45b500(void* p) {
    const float dt = frame_seconds_avg();
    if (at<int>(p, 0x7c) <= 0) return;
    int i = 1;
    uint8_t* e = bytes_at(p, 0x40);
    do {
        const float v = dt + at<float>(e, 0);
        at<float>(e, 0) = v;
        if (!(v > g_float_55c340)) {
            e += 4;
            ++i;
        } else {
            int j = i;
            if (i < at<int>(p, 0x7c)) {
                uint8_t* c = e + 4;
                do {
                    if (j > 0) {
                        at<int>(c, -0x40) = at<int>(c, -0x3c);
                        at<int>(c, -4) = at<int>(c, 0);
                    }
                    ++j;
                    c += 4;
                } while (j < at<int>(p, 0x7c));
            }
            at<int>(p, 0x7c) -= 1;
        }
    } while (i - 1 < at<int>(p, 0x7c));
}
RE_HOOK(0x45b500, timers_age_45b500, "51 e8 0a 8a 0d 00 8b 54 24 08");

// ---- Runde w9_12 (Adressen 0x45xxxx)

#include <cstring>

namespace {
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);  // Länge in ST0
const float& g_float_55c3b4 = re::global<const float>(0x55c3b4);
uint8_t& g_5b188c = re::global<uint8_t>(0x5b188c);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, w2, Größe, 0) vorbereiten; der Rest bleibt 0.
TableEntry table_entry_base(int id, uint32_t callback, int w2, int size) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = w2;
    e.w[3] = size;
    return e;
}
}  // namespace

// Knoten +0x48 freigeben, Puffer +0x28 mit heap_free freigeben, beide Felder auf 0. Rückgabe 1.
// FUNCTION: STTA 0x459280
int __cdecl release_node_and_buffer_459280(void* p) {
    if (at<int>(p, 0x48) != 0) {
        node_release_492030(at<void*>(p, 0x48));
        at<int>(p, 0x48) = 0;
    }
    if (at<int>(p, 0x28) != 0) {
        heap_free(at<void*>(p, 0x28));
        at<int>(p, 0x28) = 0;
    }
    return 1;
}
RE_HOOK(0x459280, release_node_and_buffer_459280, "56 8b 74 24 08 8b 46 48 85 c0");

// Für jeden Eintrag (0x94 Byte, n Stück) mit Zustand +0 == 1 die Bits aus *out über flags_clear_458f50 bereinigen und
// die Ergebnisse verodern; ohne Liste *out = 0.
// FUNCTION: STTA 0x458940
void __cdecl flags_clear_all_458940(uint8_t* a, uint32_t n, uint32_t* out) {
    if (!a) {
        *out = 0;
        return;
    }
    uint32_t acc = 0;
    for (; n != 0; --n) {
        if (at<int>(a, 0) == 1) {
            uint32_t f = *out;
            flags_clear_458f50(a, &f);
            acc |= f;
        }
        a += 0x94;
    }
    *out = acc;
}
RE_HOOK(0x458940, flags_clear_all_458940, "56 8b 74 24 08 85 f6 75 08");

// Tabelleneintrag 0xea (Rückruf 0x454b10, 4, 0x2a4) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x455450
int __cdecl table_entry_ea_455450() {
    return table_entry_set_537960(table_entry_base(0xea, 0x454b10, 4, 0x2a4));
}
RE_HOOK(0x455450, table_entry_ea_455450, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xee (Rückruf 0x459ea0, 4, 0x540) setzen. Rückgabe: Ergebnis von 0x537960.
// FUNCTION: STTA 0x45a820
int __cdecl table_entry_ee_45a820() {
    return table_entry_set_537960(table_entry_base(0xee, 0x459ea0, 4, 0x540));
}
RE_HOOK(0x45a820, table_entry_ee_45a820, "83 ec 34 56 57 b8 34 00 00 00");

// Tabelleneintrag 0xa3 (Rückruf 0x45ee40, 4, 0x3c, Byte aus 0x5b188c) setzen. Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x45ede0
int __cdecl table_entry_a3_45ede0() {
    TableEntry e = table_entry_base(0xa3, 0x45ee40, 4, 0x3c);
    *reinterpret_cast<uint8_t*>(&e.w[5]) = g_5b188c;
    return table_entry_set_537960(e) != 0;
}
RE_HOOK(0x45ede0, table_entry_a3_45ede0, "83 ec 34 a0 8c 18 5b 00");

// Zustand setzen: nur mit Zeiger +4 (sonst 0). +0 = 1, +0x34 = +0x2c = 0, +8..+0x10 und +0x14..+0x1c = q+8..q+0x10,
// +0x20..+0x28 = normalisierter Vektor (g_volume_min - q+0x18, q+0x14 - g_volume_min, 0) mal Konstante 0x55c340; im
// Objekt +4: +0x18..+0x20 = q+8..q+0x10, +0x20 += Konstante 0x55c3b4, Bit 6 in +0xc löschen. Rückgabe 1.
// FUNCTION: STTA 0x452480
int __cdecl obj_init_452480(void* p, void* q) {
    if (at<int>(p, 4) == 0) return 0;
    at<int>(p, 0) = 1;
    at<int>(p, 0x34) = 0;
    at<int>(p, 0x2c) = 0;
    for (int i = 0; i < 3; ++i) {
        at<uint32_t>(p, 8 + i * 4) = at<uint32_t>(q, 8 + i * 4);
        at<uint32_t>(p, 0x14 + i * 4) = at<uint32_t>(q, 8 + i * 4);
    }
    float v[3];
    v[0] = g_volume_min - at<float>(q, 0x18);
    v[2] = 0.0f;
    v[1] = at<float>(q, 0x14) - g_volume_min;
    vec3_normalize_53ca50(v);
    at<float>(p, 0x20) = v[0] * g_float_55c340;
    at<float>(p, 0x24) = v[1] * g_float_55c340;
    at<float>(p, 0x28) = v[2] * g_float_55c340;
    void* o = at<void*>(p, 4);
    for (int i = 0; i < 3; ++i) at<uint32_t>(o, 0x18 + i * 4) = at<uint32_t>(q, 8 + i * 4);
    at<float>(o, 0x20) = at<float>(o, 0x20) + g_float_55c3b4;
    at<uint32_t>(o, 0xc) &= 0xffffffbf;
    return 1;
}
RE_HOOK(0x452480, obj_init_452480, "83 ec 0c 33 c0 56 8b 74 24 14");

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, int a, int b)>(0x5381c0);
auto* const point_in_polygon_489230 = re::orig<int __cdecl(void*, void*, const float*)>(0x489230);
}  // namespace

// reset_fields_4592c0 und release_node_and_buffer_459280, Rückgabe 1.
// FUNCTION: STTA 0x458f00
int __cdecl reset_and_release_458f00(void* p) {
    reset_fields_4592c0(p);
    release_node_and_buffer_459280(p);
    return 1;
}
RE_HOOK(0x458f00, reset_and_release_458f00, "56 8b 74 24 08 56");

// Knoten in p+0x48 freigeben (und löschen), dann release_node_and_buffer_459280, Rückgabe 1.
// FUNCTION: STTA 0x458f20
int __cdecl release_node48_and_buffer_458f20(void* p) {
    if (at<int>(p, 0x48) != 0) {
        node_release_492030(at<void*>(p, 0x48));
        at<int>(p, 0x48) = 0;
    }
    release_node_and_buffer_459280(p);
    return 1;
}
RE_HOOK(0x458f20, release_node48_and_buffer_458f20, "56 8b 74 24 08 8b 46 48 85 c0");

// arc_move_update_452580 für alle belegten der 5 Einträge (je 0x38 Byte), Rückgabe 1.
// FUNCTION: STTA 0x452390
int __cdecl arc_move_update_all_452390(float* p) {
    uint8_t* e = reinterpret_cast<uint8_t*>(p);
    for (int i = 5; i != 0; --i, e += 0x38) {
        if (*reinterpret_cast<int*>(e) != 0) arc_move_update_452580(reinterpret_cast<float*>(e));
    }
    return 1;
}
RE_HOOK(0x452390, arc_move_update_all_452390, "56 8b 74 24 08 57 bf 05 00 00 00");

// Ersten freien Eintrag (erstes Feld 0) der 5 Einträge je 0x38 Byte mit obj_init_452480 füllen. 1 bei Erfolg, sonst 0.
// FUNCTION: STTA 0x452350
int __cdecl obj_init_free_slot_452350(void* p, void* q) {
    uint32_t i = 0;
    uint8_t* e = static_cast<uint8_t*>(p);
    for (;;) {
        if (*reinterpret_cast<int*>(e) == 0) break;
        ++i;
        e += 0x38;
        if (i >= 5) return 0;
    }
    obj_init_452480(e, q);
    return 1;
}
RE_HOOK(0x452350, obj_init_free_slot_452350, "8b 54 24 04 33 c0 8b ca 83 39 00");

// Liegt Punkt b im Polygon bei **d+0x20, input_dispatch(**d+0xcc, 0x426, b, 0) und Rückgabe 0, sonst 1.
// FUNCTION: STTA 0x457790
int __cdecl polygon_hit_dispatch_457790(void* a, void* b, void*, int* d) {
    uint8_t* const s = reinterpret_cast<uint8_t*>(*d);
    if (point_in_polygon_489230(a, b, reinterpret_cast<const float*>(s + 0x20)) != 0) {
        input_dispatch(at<int>(s, 0xcc), 0x426, reinterpret_cast<int>(b), 0);
        return 0;
    }
    return 1;
}
RE_HOOK(0x457790, polygon_hit_dispatch_457790, "56 8b 74 24 14 8b 4c 24 08 57");

// ---- Paket w11_0
namespace {
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const list_find_5b3c04_493c70 = re::orig<void* __cdecl(int)>(0x493c70);
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, int, uint32_t, int, int, int, int, int, int, const int*)>(0x493ca0);
auto* const display_get = re::orig<int __cdecl()>(0x402450);
const char* const s_sprites_effects_CherryBomberExpl_565300 = &re::global<const char>(0x565300);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, void*, int)>(0x5379f0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const set_packed_bytes_to_floats_9c_53f280 = re::orig<int __cdecl(void*, uint32_t)>(0x53f280);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
const float& g_float_55c658 = re::global<const float>(0x55c658);
const float& g_float_55c5fc = re::global<const float>(0x55c5fc);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& g_volume_scale = re::global<const float>(0x55c314);  // 255.0
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);
}  // namespace

// Objekt in p+4 freigeben und nullen. Rückgabe wie EAX im Original (Ergebnis der Freigabe, sonst 0).
// FUNCTION: STTA 0x452680
int __cdecl free_field4_452680(void* p) {
    int r = 0;
    if (at<int>(p, 4) != 0) {
        r = spw_object_free_53f970(at<void*>(p, 4));
        at<int>(p, 4) = 0;
    }
    return r;
}
RE_HOOK(0x452680, free_field4_452680, "56 8b 74 24 08 8b 46 04 85 c0");

// Alle n Einträge (je 0x94 Byte) mit Zustand 1 über reset_and_release_458f00 zurücksetzen. Rückgabe 1, ohne Feld 0.
// FUNCTION: STTA 0x4588b0
int __cdecl reset_array_4588b0(void* p, uint32_t n) {
    if (p == nullptr) return 0;
    uint8_t* e = static_cast<uint8_t*>(p);
    for (; n != 0; --n, e += 0x94) {
        if (at<int>(e, 0) == 1) reset_and_release_458f00(e);
    }
    return 1;
}
RE_HOOK(0x4588b0, reset_array_4588b0, "56 8b 74 24 08 85 f6 75 04");

// Alle n Einträge (je 0x94 Byte) des Felds **pp freigeben (458f20), das Feld freigeben und *pp nullen. Rückgabe 1, ohne
// Feld 0.
// FUNCTION: STTA 0x4588f0
int __cdecl free_array_4588f0(void** pp, uint32_t n) {
    if (*pp == nullptr) return 0;
    if (n != 0) {
        int off = 0;
        do {
            release_node48_and_buffer_458f20(static_cast<uint8_t*>(*pp) + off);
            off += 0x94;
        } while (--n != 0);
    }
    heap_free(*pp);
    *pp = nullptr;
    return 1;
}
RE_HOOK(0x4588f0, free_array_4588f0, "53 8b 5c 24 08 83 3b 00");

// Eintrag zu Kennung a suchen (list_find_5b3c04_493c70), nach *out; fehlt er, Art 9 neu anlegen.
// FUNCTION: STTA 0x459e20
int __cdecl entry_find_or_create_459e20(int a, int* out) {
    if (a == 0) {
        if (out != nullptr) *out = 0;
        return reinterpret_cast<int>(out);
    }
    if (out == nullptr) return 0;
    void* const found = list_find_5b3c04_493c70(a);
    *out = reinterpret_cast<int>(found);
    if (found != nullptr) return *out;
    const int local[2] = {0, static_cast<int>(0xbf800000u)};
    void* const r = entry_create_493ca0(9, a, 0x701, 0x41000000, 0x3dcccccd, 0x41700000, 0x431b0000, 0, 0, local);
    *out = reinterpret_cast<int>(r);
    return *out;
}
RE_HOOK(0x459e20, entry_find_or_create_459e20, "83 ec 08 56 57 8b 7c 24 14 85 ff");

// Sprite "sprites/effects/CherryBomberExpl..." über die Zeichnertabelle (+0x7c) laden und mit der Parameterliste (26
// Wörter, Position aus (*p)+0x20) als Tabellenobjekt 0xf1 anlegen. Rückgabe: das neue Objekt.
// FUNCTION: STTA 0x45bfd0
void* __cdecl cherry_bomber_effect_45bfd0(void* p) {
    uint32_t s[26];
    uint8_t* const disp = reinterpret_cast<uint8_t*>(display_get());
    uint8_t* const rt = at<uint8_t*>(at<void*>(disp, 0x74), 8);
    using LoadFn = int(__cdecl*)(int display, const char* name, void* dst, int flag);
    reinterpret_cast<LoadFn>(at<uintptr_t>(rt, 0x7c))(display_get(), s_sprites_effects_CherryBomberExpl_565300, &s[13],
                                                      1);
    uint8_t* const o = at<uint8_t*>(p, 0);
    s[0] = 0x3f800000;
    s[1] = at<uint32_t>(o, 0x88);
    s[3] = at<uint32_t>(o, 0x88);
    s[2] = 0x3f800000;
    s[15] = 0x1e;
    s[4] = 0x437f0000;
    s[5] = 0x437f0000;
    s[6] = 0x437f0000;
    s[7] = 0x437f0000;
    s[8] = 0x43160000;
    s[9] = 0x43160000;
    s[10] = 0x437f0000;
    s[11] = 0x437f0000;
    s[24] = 0;
    s[25] = 3;
    s[14] = 0x3b83126f;
    s[12] = 0x3e99999a;
    s[23] = 0x3f800000;
    s[19] = 0;
    s[20] = 0;
    s[21] = 0;
    s[22] = 0x3f800000;
    s[16] = at<uint32_t>(o, 0x20);
    s[17] = at<uint32_t>(o, 0x24);
    s[18] = at<uint32_t>(o, 0x28);
    return table_instance_new_5379f0(0xf1, nullptr, 0, s, 0);
}
RE_HOOK(0x45bfd0, cherry_bomber_effect_45bfd0, "83 ec 68 56 e8 77 64 fa ff");

// Die Einträge (je 0x34 Byte, Feld +0x28 des Besitzers p, Anzahl +0x24) mit Zustand 0 um die Frame-Zeit +4
// weiterbewegen (Position +0x1c, Geschwindigkeit, Alter +0x30); läuft der Zeitgeber über, wird ein Effekt (Art 0x14)
// angelegt. Fällt +0x24 unter 0, wird der Eintrag beendet (+0x2c des Besitzers zählt hoch). Rückgabe 1.
// FUNCTION: STTA 0x4592e0
int __cdecl entries_step_4592e0(void* p) {
    if (at<uint32_t>(p, 0x24) == 0) return 1;
    uint32_t i = 0;
    int off = 0;
    auto entry = [&]() { return at<uint8_t*>(p, 0x28) + off; };
    do {
        if (at<int>(entry(), 0) == 0) {
            const double dt = at<float>(p, 4);
            at<float>(entry(), 0x1c) = static_cast<float>(static_cast<double>(at<float>(entry(), 4)) * dt +
                                                          static_cast<double>(at<float>(entry(), 0x10)));
            at<float>(entry(), 0x20) = static_cast<float>(static_cast<double>(at<float>(entry(), 8)) * dt +
                                                          static_cast<double>(at<float>(entry(), 0x14)));
            at<float>(entry(), 0x24) = static_cast<float>(
                (static_cast<double>(at<float>(entry(), 0xc)) - dt * static_cast<double>(g_float_55c658)) * dt +
                static_cast<double>(at<float>(entry(), 0x18)));
            at<float>(entry(), 0x28) =
                static_cast<float>(static_cast<double>(at<float>(entry(), 0x28)) + static_cast<double>(g_float_55c5fc));
            float* const age = &at<float>(entry(), 0x30);
            *age = static_cast<float>(static_cast<double>(frame_seconds_avg()) + static_cast<double>(*age));
            if (at<float>(entry(), 0x30) > g_float_55c360) {
                at<float>(entry(), 0x30) = at<float>(entry(), 0x30) - g_float_55c360;
                float vec[7] = {};
                memcpy(vec, &at<uint8_t>(entry(), 0x1c), 12);
                vec[6] = 1.0f;
                void* ent;
                if (at<uint32_t>(p, 0x14) & 0x400) {
                    const int color = static_cast<int>(0xff1898ffu);
                    const int t = table_5bb148_int(0x14);
                    ent = list_d0_add_entry_538f00(global_5b7f14_get(), t, reinterpret_cast<const int*>(vec),
                                                   0x3f4ccccd, 0x3fd9999a, 0x3f800000, &color, 0x180a88);
                } else {
                    const int e2c = at<int>(entry(), 0x2c);
                    const int t = table_5bb148_int(0x14);
                    ent = list_d0_add_entry_538f00(global_5b7f14_get(), t, reinterpret_cast<const int*>(vec), e2c, e2c,
                                                   0x3f800000, nullptr, 0x180a88);
                }
                if (ent != nullptr) fields58_5c_set_538ee0(ent, 0x459790, 0);
            }
            if (!(at<float>(entry(), 0x24) >= g_volume_min)) {
                at<int>(entry(), 0) = 1;
                at<int>(p, 0x2c) = at<int>(p, 0x2c) + 1;
            }
        }
        ++i;
        off += 0x34;
    } while (i < at<uint32_t>(p, 0x24));
    return 1;
}
RE_HOOK(0x4592e0, entries_step_4592e0, "83 ec 24 56 8b 74 24 2c 57 33 ff");

// Zeichnet die Zeilen (je 0x24 Byte, Anzahl +0x38, von hinten bis +0x40) des Polygonsatzes b über die Zeichnermethode
// +0xd4: Eckpunkte aus dem Vertexfeld +0x30, Index-Feld +0x34, mit Versatz +0x4c/+0x50, Skalierung +0x2c, Ursprung
// (*b)+0x20 und Matrix der Stapelspitze; Alpha aus (*b)+0x84 / Tabellenwert. Rückgabe 1.
// FUNCTION: STTA 0x453480
int __cdecl polys_submit_453480(void* a1, void* b) {
    void* const v4 = at<void*>(at<void*>(at<void*>(a1, 8), 0x10), 0x50);
    uint8_t* const v5 = at<uint8_t*>(at<void*>(v4, 0x74), 8);
    const float* const matrix = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    void* const sr = send_122_49ab00();
    void* const tbl = at<void*>(sr, 0xa0);
    void* const obj = at<void*>(b, 0);
    const int k = at<int>(obj, 0x1c);
    const double q = static_cast<double>(at<float>(obj, 0x84)) * static_cast<double>(g_volume_scale) /
                     static_cast<double>(at<float>(tbl, k * 0x9c + 0x44));
    const uint32_t alpha = static_cast<uint32_t>(static_cast<int32_t>(q));
    if (alpha < 0x20) {
        if (at<uint8_t>(b, 4) & 0x10) {
            set_packed_bytes_to_floats_9c_53f280(at<void*>(b, 0x60), 0xff000000u);
            return 1;
        }
        set_packed_bytes_to_floats_9c_53f280(at<void*>(b, 0x60), 0xffb0ffb0u);
    }
    const uint32_t color = (alpha << 24) | 0xffffffu;
    int row = at<int>(b, 0x38) - 1;
    if (row < at<int>(b, 0x40)) return 1;
    int off = row * 0x24;
    uint32_t buf[7 * 16];
    do {
        const int prim = at<int>(at<void*>(b, 0x34), off);
        int count = at<int>(b, 0x3c);
        if (count > 0) {
            int idxoff = off + 0x14;
            int j = 0;
            do {
                uint32_t* const v = buf + 7 * j;
                const int idx = at<int>(at<void*>(b, 0x34), idxoff);
                uint8_t* const vert = at<uint8_t*>(b, 0x30) + idx * 0x24;
                v[5] = at<uint32_t>(vert, 0x1c);
                v[6] = at<uint32_t>(vert, 0x20);
                float* const uv = reinterpret_cast<float*>(v + 5);
                uv[0] = at<float>(b, 0x4c) + uv[0];
                uv[1] = at<float>(b, 0x50) + uv[1];
                float* const xyz = reinterpret_cast<float*>(v + 2);
                v[2] = at<uint32_t>(vert, 0);
                v[3] = at<uint32_t>(vert, 4);
                v[4] = at<uint32_t>(vert, 8);
                void* const o = at<void*>(b, 0);
                const float sc = at<float>(b, 0x2c);
                xyz[0] = sc * xyz[0];
                xyz[1] = sc * xyz[1];
                xyz[2] = sc * xyz[2];
                xyz[0] = at<float>(o, 0x20) + xyz[0];
                xyz[1] = at<float>(o, 0x24) + xyz[1];
                xyz[2] = at<float>(o, 0x28) + xyz[2];
                float out[3];
                vec3_transform(matrix, xyz, out);
                xyz[0] = out[0];
                xyz[1] = out[1];
                xyz[2] = out[2];
                v[1] = color;
                count = at<int>(b, 0x3c);
                idxoff += 4;
                ++j;
            } while (j < count);
        }
        using DrawFn = int(__cdecl*)(void* dev, void* verts, int count, int one, int prim, void* idx, int m1);
        reinterpret_cast<DrawFn>(at<uintptr_t>(v5, 0xd4))(v4, buf, at<int>(b, 0x3c), 1, prim,
                                                          at<uint8_t*>(b, 0x34) + off + 4, -1);
        --row;
        off -= 0x24;
    } while (row >= at<int>(b, 0x40));
    return 1;
}
RE_HOOK(0x453480, polys_submit_453480, "81 ec 9c 00 00 00");

// Liegt Punkt pt im Sichtbereich des Objekts (*a)->+0xf8? Drei Halbebenen-Tests (dot_ge_45b210) mit der Blickrichtung
// (+0xc4)+0x54, dann (+0xc4)+0x6c in voller und in mit Konstante skalierter Länge, zuletzt Abstand <= Radius (*a)+0x88.
// FUNCTION: STTA 0x45b250
int __cdecl point_visible_45b250(void* a, const float* pt) {
    {
        uint8_t* const t = at<uint8_t*>(at<void*>(a, 0), 0xf8);
        const float A[3] = {at<float>(t, 0x20), at<float>(t, 0x24), at<float>(t, 0x28)};
        uint8_t* const q = at<uint8_t*>(t, 0xc4);
        const float B[3] = {at<float>(q, 0x54), at<float>(q, 0x58), at<float>(q, 0x5c)};
        if (dot_ge_45b210(pt, B, A) == 0) return 0;
    }
    auto test = [&](const float* V) -> int {
        uint8_t* const t = at<uint8_t*>(at<void*>(a, 0), 0xf8);
        const float r = at<float>(t, 0xa4);
        const float m1 = r * V[1];
        const float m2 = r * V[2];
        const float A[3] = {static_cast<float>(static_cast<double>(r) * static_cast<double>(V[0]) +
                                               static_cast<double>(at<float>(t, 0x20))),
                            static_cast<float>(static_cast<double>(m1) + static_cast<double>(at<float>(t, 0x24))),
                            static_cast<float>(static_cast<double>(m2) + static_cast<double>(at<float>(t, 0x28)))};
        return dot_ge_45b210(pt, V, A);
    };
    {
        uint8_t* const q = at<uint8_t*>(at<uint8_t*>(at<void*>(a, 0), 0xf8), 0xc4);
        const float V[3] = {at<float>(q, 0x6c), at<float>(q, 0x70), at<float>(q, 0x74)};
        if (test(V) == 1) return 0;
    }
    {
        uint8_t* const q = at<uint8_t*>(at<uint8_t*>(at<void*>(a, 0), 0xf8), 0xc4);
        const double k = g_float_55c3a8;
        const float V[3] = {static_cast<float>(static_cast<double>(at<float>(q, 0x6c)) * k),
                            static_cast<float>(static_cast<double>(at<float>(q, 0x70)) * k),
                            static_cast<float>(static_cast<double>(at<float>(q, 0x74)) * k)};
        if (test(V) == 1) return 0;
    }
    uint8_t* const o = at<uint8_t*>(a, 0);
    uint8_t* const t = at<uint8_t*>(o, 0xf8);
    const double dx = static_cast<double>(pt[0]) - static_cast<double>(at<float>(t, 0x20));
    const double dy = static_cast<double>(pt[1]) - static_cast<double>(at<float>(t, 0x24));
    const double dz = static_cast<double>(pt[2]) - static_cast<double>(at<float>(t, 0x28));
    const double R = at<float>(o, 0x88);
    const double sum = (dz * dz + dy * dy) + dx * dx;
    return (R * R >= sum) ? 1 : 0;
}
RE_HOOK(0x45b250, point_visible_45b250, "83 ec 24 53 56 57 8b 7c 24 34");

// ---- Paket w13_2
namespace {
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 = re::orig<int __cdecl(void* cb, int a2, int grid, void* a4, const void* pos,
                                                           int radius, uint32_t want, uint32_t skip)>(0x4a6e40);
}  // namespace

// Fünf Einträge zu je 0x38 Byte ab p nacheinander über 0x452680 freigeben, Rückgabe immer 1.
// FUNCTION: STTA 0x4523c0
int __cdecl free_field4_array5_4523c0(uint8_t* p) {
    for (int i = 0; i < 5; ++i, p += 0x38) free_field4_452680(p);
    return 1;
}
RE_HOOK(0x4523c0, free_field4_array5_4523c0, "56 8b 74 24 08 57 bf 05 00 00 00");

// Gittersuche (0x4a6e40) um das Objekt p (Mitte p+0x20, Radius +0x88), Rückruf 0x451bc0, Rückgabe wie das Original (EAX
// der Suche).
// FUNCTION: STTA 0x4522f0
int __cdecl grid_visit_cb_451bc0_4522f0(uint8_t* p) {
    int radius = at<int>(p, 0x88);
    int grid = global_5b7ff4_get();
    return grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x451bc0), 0, grid, p, p + 0x20, radius, 0x400000,
                                   0x10000c8);
}
RE_HOOK(0x4522f0, grid_visit_cb_451bc0_4522f0, "8b 44 24 04 68 c8 00 00 01");

// Wie 0x4522f0, aber das Objekt steht in *pp, Rückruf 0x45ba30.
// FUNCTION: STTA 0x45c0e0
int __cdecl grid_visit_cb_45ba30_45c0e0(uint8_t** pp) {
    uint8_t* p = *pp;
    int radius = at<int>(p, 0x88);
    int grid = global_5b7ff4_get();
    return grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x45ba30), 0, grid, p, p + 0x20, radius, 0x400000,
                                   0x10000c8);
}
RE_HOOK(0x45c0e0, grid_visit_cb_45ba30_45c0e0, "8b 44 24 04 68 c8 00 00 01");

// Gittersuche um p+0x19c (Radius +0x1a8), Rückruf 0x453d90 mit p als zweitem Argument.
// FUNCTION: STTA 0x453d50
int __cdecl grid_visit_cb_453d90_453d50(uint8_t* p) {
    int radius = at<int>(p, 0x1a8);
    int grid = global_5b7ff4_get();
    return grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x453d90), reinterpret_cast<int>(p), grid, nullptr,
                                   p + 0x19c, radius, 0x10400000, 0x40c8);
}
RE_HOOK(0x453d50, grid_visit_cb_453d90_453d50, "56 8b 74 24 08 68 c8 40 00 00");

// ---- Welle 14: Pow-Slots (0x458780 bis 0x4599f0), Schalen-Pow, Zielsuche und Linien (0x452200 bis 0x45c7b0)
namespace {
auto* const sub_458ff0 = re::orig<int __cdecl(void*)>(0x458ff0);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, int, int*, uint32_t)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, void*, int)>(0x5400b0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const sub_45c7b0 = re::orig<int __cdecl(void*, void*, void*, const void*, uint32_t, int)>(0x45c7b0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const draw_line_3d_4a61c0 = re::orig<int __cdecl(const void*, const void*, int, int, int)>(0x4a61c0);
auto* const draw_circle_3d_4a6230 = re::orig<int __cdecl(void*, int, int, int, int)>(0x4a6230);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
void*& g_main_heap = re::global<void*>(0x869d3c);
uint8_t*& g_spw_types = re::global<uint8_t*>(0x869d24);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const char* const s_Export_Pows_shell_pow_565170 = &re::global<const char>(0x565170);
const char* const s_Export_Pows_sphere_pow_565288 = &re::global<const char>(0x565288);
const char* const s_Export_Pows_shockwave_pow_56526c = &re::global<const char>(0x56526c);

// a + b in float (x87: Summe in doppelter Genauigkeit, dann auf float gerundet).
int float_sum_bits(float a, float b) {
    return std::bit_cast<int>(static_cast<float>(static_cast<double>(a) + static_cast<double>(b)));
}

// Pow-Datei name laden (0x545d20, der Typindex landet in *idx). Bei Erfolg die Felder +0xe0, +0xe4, +0xb4, +0xb8 des
// Typeintrags (g_spw_types + idx * 0x60, +0x28, +0xc) nach dst+base, +4, +8, +0xc kopieren, sonst dst+base+8 und +0xc
// löschen.
int pow_fields_load(const char* name, void* dst, int* idx, int base) {
    if (file_load_dispatch_wrapper_545d20(name, display_get(), idx, 0x3f800000) == 0) {
        at<int>(dst, base + 8) = 0;
        at<int>(dst, base + 0xc) = 0;
        return 0;
    }
    auto ent = [&]() { return at<uint8_t*>(at<uint8_t*>(g_spw_types + *idx * 0x60, 0x28), 0xc); };
    at<int>(dst, base) = at<int>(ent(), 0xe0);
    at<int>(dst, base + 4) = at<int>(ent(), 0xe4);
    at<int>(dst, base + 8) = at<int>(ent(), 0xb4);
    at<int>(dst, base + 0xc) = at<int>(ent(), 0xb8);
    return 1;
}
}  // namespace

// FUNCTION: STTA 0x459260
int __cdecl call_459ab0_if_48_459260(int* p) {
    if (p[0x12] != 0) fn_459ab0(p);
    return 1;
}
RE_HOOK(0x459260, call_459ab0_if_48_459260, "8b 44 24 04 8b 48 48");

// Typindex steckt anfangs im Parameter (bei Fehler von 0x545d20 bleibt der Zeigerwert stehen).
// FUNCTION: STTA 0x4523f0
int __cdecl shell_pow_spawn_4523f0(int* p) {
    p[0] = 0;
    p[1] = 0;
    at<uint32_t>(p, 0x30) = 0x3f333333;
    int idx = reinterpret_cast<int>(p);
    file_load_dispatch_wrapper_545d20(s_Export_Pows_shell_pow_565170, display_get(), &idx, 0x3f800000);
    int local[8] = {};
    local[7] = 0x3f800000;
    void* r = dynamic_object_create_5400b0(global_5b7f14_get(), idx, 0, 0, local, 0);
    p[1] = reinterpret_cast<int>(r);
    if (!r) return 0;
    at<uint32_t>(r, 0xc) |= 0x40;
    return 1;
}
RE_HOOK(0x4523f0, shell_pow_spawn_4523f0, "83 ec 20 56 8b 74 24 28 57");

// Fünf Einträge zu je 0x38 Byte, bei der ersten Null Abbruch mit 0.
// FUNCTION: STTA 0x452320
int __cdecl shell_pow_spawn_5_452320(int* p) {
    uint8_t* q = reinterpret_cast<uint8_t*>(p);
    for (unsigned i = 0; i < 5; ++i, q += 0x38)
        if (shell_pow_spawn_4523f0(reinterpret_cast<int*>(q)) == 0) return 0;
    return 1;
}
RE_HOOK(0x452320, shell_pow_spawn_5_452320, "56 57 8b 7c 24 0c 33 f6");

// Eintrag (0x94 Byte): Position p[0] übernehmen (+0x20 bis +0x28), Liste +0x2c leeren, Zustand 1, dann Tabelleneintrag
// 0x1a in die Liste 0xd0 eintragen, Rückruf 0x4522f0 und Nachricht 0x114.
// FUNCTION: STTA 0x452200
int __cdecl obj_place_452200(int* p, const int* q) {
    uint8_t* obj = at<uint8_t*>(p, 0);
    at<int>(obj, 0x20) = q[0];
    at<int>(obj, 0x24) = q[1];
    at<int>(obj, 0x28) = q[2];
    p[1] = 1;
    if (p[0xb] != 0) {
        list_delete_safe(reinterpret_cast<void*>(p[0xb]));
        p[0xb] = 0;
    }
    obj = at<uint8_t*>(p, 0);
    int s[7] = {at<int>(obj, 0x20), at<int>(obj, 0x24), float_sum_bits(at<float>(obj, 0x28), g_float_55c3b4), 0, 0, 0,
                0x42480000};
    const int t = table_5bb148_int(0x1a);
    const int g = global_5b7f14_get();
    list_d0_add_entry_538f00(g, t, s, 0x40400000, 0x40400000, 0x3f800000, nullptr, 0x180888);
    grid_visit_cb_451bc0_4522f0(at<uint8_t*>(p, 0));
    return message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, p[0], 0);
}
RE_HOOK(0x452200, obj_place_452200, "8b 44 24 08 83 ec 1c 8b 10 56");

// Pow-Slots (0x94 Byte): bei jedem Slot mit Zustand 1 (0x458ff0 bzw. 0x459ab0 über 0x459260) aufrufen.
// FUNCTION: STTA 0x458830
int __cdecl pow_slots_call_458ff0_458830(int* p, unsigned n) {
    if (!p) return 0;
    for (; n != 0; --n, p = reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(p) + 0x94))
        if (*p == 1) sub_458ff0(p);
    return 1;
}
RE_HOOK(0x458830, pow_slots_call_458ff0_458830, "56 8b 74 24 08 85 f6 75 04");

// FUNCTION: STTA 0x458870
int __cdecl pow_slots_call_459260_458870(int* p, unsigned n) {
    if (!p) return 0;
    for (; n != 0; --n, p = reinterpret_cast<int*>(reinterpret_cast<uint8_t*>(p) + 0x94))
        if (*p == 1) call_459ab0_if_48_459260(p);
    return 1;
}
RE_HOOK(0x458870, pow_slots_call_459260_458870, "56 8b 74 24 08 85 f6 75 04");

// FUNCTION: STTA 0x4599f0
int __cdecl pow_fields_load_4599f0(const char* name, void* dst, int* idx) {
    return pow_fields_load(name, dst, idx, 0x14);
}
RE_HOOK(0x4599f0, pow_fields_load_4599f0, "56 8b 74 24 10 68 00 00 80 3f 56");

// FUNCTION: STTA 0x4533c0
int __cdecl pow_fields_load_4533c0(const char* name, void* dst, int* idx) {
    return pow_fields_load(name, dst, idx, 0xc);
}
RE_HOOK(0x4533c0, pow_fields_load_4533c0, "56 8b 74 24 10 68 00 00 80 3f 56");

// Slot (0x94 Byte) vorbelegen und die beiden Pow-Dateien (Kugel, Stoßwelle) in +0x4c und +0x70 laden.
// FUNCTION: STTA 0x4589a0
int __cdecl pow_slot_init_4589a0(void* p) {
    at<int>(p, 0) = 0;
    at<int>(p, 0x2c) = 0;
    at<int>(p, 0x44) = 0;
    at<int>(p, 0x48) = 0;
    at<int>(p, 0x80) = 1;
    at<int>(p, 0x5c) = 1;
    void* a = &at<int>(p, 0x4c);
    if (pow_fields_load_4599f0(s_Export_Pows_sphere_pow_565288, a, static_cast<int*>(a)) == 0) return 0;
    void* b = &at<int>(p, 0x70);
    return pow_fields_load_4599f0(s_Export_Pows_shockwave_pow_56526c, b, static_cast<int*>(b)) != 0;
}
RE_HOOK(0x4589a0, pow_slot_init_4589a0, "56 8b 74 24 08 33 c0 89 06 89 46 2c");

// Slot-Feld *pp anlegen (count * 0x94 Byte, genullt), wenn noch leer, und alle Slots initialisieren.
// FUNCTION: STTA 0x458780
int __cdecl pow_slots_alloc_458780(int* pp, unsigned count) {
    if (*pp != 0) return 0;
    void* mem = heap_alloc_zero(g_main_heap, static_cast<int>(count * 0x94));
    *pp = reinterpret_cast<int>(mem);
    if (!mem) return 0;
    unsigned off = 0;
    for (unsigned n = count; n != 0; --n, off += 0x94) pow_slot_init_4589a0(reinterpret_cast<void*>(*pp + off));
    return 1;
}
RE_HOOK(0x458780, pow_slots_alloc_458780, "53 8b 5c 24 08 57 83 3b 00");

// Ersten freien Slot (Zustand 0) unter count Slots suchen und mit 0x458a00 aus v füllen.
// FUNCTION: STTA 0x4587e0
int __cdecl pow_slot_set_first_free_4587e0(int* p, const void* v, unsigned count) {
    if (!p) return 0;
    if (count == 0) return 1;
    unsigned i = 0;
    const int* q = p;
    while (*q != 0) {
        ++i;
        q = reinterpret_cast<const int*>(reinterpret_cast<const uint8_t*>(q) + 0x94);
        if (i >= count) return 1;
    }
    fn_458a00(reinterpret_cast<uint8_t*>(p) + i * 0x94, v);
    return 1;
}
RE_HOOK(0x4587e0, pow_slot_set_first_free_4587e0, "56 8b 74 24 08 85 f6 75 04 33 c0");

// Slot-Feld in p+0x10 anlegen und einen Slot aus einer 0x4c Byte großen Struktur (Typ 3, Position des Objekts *p, z +
// Konstante) belegen. Die Wörter +0x34 und +0x3c der Struktur setzt das Original nicht.
// FUNCTION: STTA 0x45bef0
int __cdecl pow_slot_add_45bef0(int* p, int a) {
    p[4] = 0;
    pow_slots_alloc_458780(&p[4], 1);
    uint8_t* obj = at<uint8_t*>(p, 0);
    int s[19] = {};
    s[0] = a;
    s[1] = 3;
    s[5] = std::bit_cast<int>(at<float>(obj, 0x88) * g_float_55c354);
    s[6] = 0x3f800000;
    s[9] = 0x40a00000;
    s[11] = 2;
    s[16] = at<int>(obj, 0x20);
    s[17] = at<int>(obj, 0x24);
    s[18] = float_sum_bits(at<float>(obj, 0x28), g_float_55c354);
    return pow_slot_set_first_free_4587e0(reinterpret_cast<int*>(p[4]), s, 1);
}
RE_HOOK(0x45bef0, pow_slot_add_45bef0, "83 ec 4c 56 57 8b 7c 24 58 6a 01");

// Zielfelder +0x34 bis +0x4c löschen; bei gesetztem Ziel +0x30 Nachricht 0x24d holen und 0x45c7b0 aufrufen.
// FUNCTION: STTA 0x45ca00
int __cdecl target_state_reset_45ca00(int* p) {
    p[0xd] = 0;
    p[0xe] = 0;
    p[0xf] = 0;
    p[0x10] = 0;
    p[0x11] = 0;
    p[0x12] = 0;
    p[0x13] = 0;
    if (p[0xc] == 0) return 0;
    int loc[3] = {};
    const int t = at<int>(reinterpret_cast<void*>(p[0xc]), 0xcc);
    if (t != 0) input_dispatch(t, 0x24d, reinterpret_cast<int>(loc), 0);
    return sub_45c7b0(p, reinterpret_cast<void*>(p[0xc]), loc, reinterpret_cast<uint8_t*>(p) + 0x24,
                      at<uint32_t>(at<void*>(p, 0), 0x88), 0);
}
RE_HOOK(0x45ca00, target_state_reset_45ca00, "83 ec 0c 33 c0 33 c9 56 8b 74 24 14");

// Nachricht 0x24d an q holen (Ergebnis in v[3..5]) und 0x4a5280(*p, q, 0, &v[3], &v[0], 0) aufrufen; Rückgabe: rand().
// FUNCTION: STTA 0x45c5c0
int __cdecl dispatch_24d_then_4a5280_45c5c0(int* p, void* q) {
    int v[6] = {};
    input_dispatch(at<int>(q, 0xcc), 0x24d, reinterpret_cast<int>(&v[3]), 0);
    fn_4a5280(reinterpret_cast<void*>(p[0]), q, 0, &v[3], &v[0], 0);
    return crt_rand_54e0bf();
}
RE_HOOK(0x45c5c0, dispatch_24d_then_4a5280_45c5c0, "83 ec 18 56 8b 74 24 24 8d 44 24 10");

// Kennung 0x41, 0x5c bis 0x5f, 0x62 bis 0x65, 0x68 bis 0x6b, 0x74, 0x75 (Tabelle 0x45b7bc): Nachricht 0x205 + rand %
// 0x14, sonst 0x1eb + rand % 0x1a.
// FUNCTION: STTA 0x45b750
int __cdecl random_fn4f4870_45b750(void* p, const void* q) {
    const int t = at<int>(p, 0x1c);
    const bool a = t == 0x41 || (t >= 0x5c && t <= 0x5f) || (t >= 0x62 && t <= 0x65) || (t >= 0x68 && t <= 0x6b) ||
                   t == 0x74 || t == 0x75;
    if (a) return sound_play_slot_plain_4f4870(crt_rand_54e0bf() % 0x14 + 0x205, q);
    return sound_play_slot_plain_4f4870(crt_rand_54e0bf() % 0x1a + 0x1eb, q);
}
RE_HOOK(0x45b750, random_fn4f4870_45b750, "8b 44 24 04 8b 40 1c 83 c0 bf");

// Nächstes Ziel in Reichweite (Gitter 0x4a6e40, Rückruf 0x45c700, Kontext {p, r*r, Position, Ergebnis}) suchen,
// in das erste freie Feld +0x30 bis +0x3c eintragen, Nachricht 0x24d holen und 0x45c7b0 mit r - g_float_55c340, Tiefe+1
// rufen.
// FUNCTION: STTA 0x45c620
int __cdecl nearest_target_register_45c620(void* p, float radius, const int* pos, int depth) {
    struct Ctx {
        void* owner;
        float radius_sq;
        int pos[3];
        void* best;
        int pad;
    } ctx = {p, radius * radius, {pos[0], pos[1], pos[2]}, nullptr, 0};
    const int r =
        grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x45c700), reinterpret_cast<int>(&ctx), global_5b7ff4_get(),
                                nullptr, ctx.pos, std::bit_cast<int>(radius), 0x400000, 0);
    if (ctx.best == nullptr) return r;
    for (int i = 0; i < 4; ++i) {
        if (at<int>(p, 0x30 + 4 * i) == 0) {
            at<void*>(p, 0x30 + 4 * i) = ctx.best;
            break;
        }
    }
    int v[3] = {};
    input_dispatch(at<int>(ctx.best, 0xcc), 0x24d, reinterpret_cast<int>(v), 0);
    const float r2 = static_cast<float>(static_cast<double>(radius) - static_cast<double>(g_float_55c340));
    return sub_45c7b0(p, ctx.best, v, pos, std::bit_cast<uint32_t>(r2), depth + 1);
}
RE_HOOK(0x45c620, nearest_target_register_45c620, "83 ec 28 56 57 8b 7c 24 3c");

// Zehn Einträge zu je 0x28 Byte (Bit 0 in +0x1c: Linie von der Position zu z + Konstante, Farbe 200/0/0) und ein
// Eintrag +0x19c (Farbe 200/200/200); nur wenn Bit 3 in +0x80 der Struktur 0x49ab00 gesetzt ist.
// FUNCTION: STTA 0x453c30
int __cdecl debug_lines_453c30(void* p) {
    void* flags = send_122_49ab00();
    if ((at<uint8_t>(flags, 0x80) & 8) == 0) return reinterpret_cast<int>(flags);
    uint8_t* e = static_cast<uint8_t*>(p) + 8;
    for (int n = 10; n != 0; --n, e += 0x28) {
        if (at<uint8_t>(e, 0x1c) & 1) {
            int loc[6] = {at<int>(e, 0), at<int>(e, 4), float_sum_bits(at<float>(e, 8), g_float_55c344),
                          at<int>(e, 0), at<int>(e, 4), at<int>(e, 8)};
            draw_line_3d_4a61c0(&loc[3], &loc[0], 200, 0, 0);
            draw_circle_3d_4a6230(e, at<int>(e, 0xc), 0, 200, 200);
        }
    }
    e = static_cast<uint8_t*>(p) + 0x19c;
    int loc[6] = {at<int>(e, 0), at<int>(e, 4), float_sum_bits(at<float>(e, 8), g_float_55c344),
                  at<int>(e, 0), at<int>(e, 4), at<int>(e, 8)};
    draw_line_3d_4a61c0(&loc[3], &loc[0], 200, 200, 200);
    return draw_circle_3d_4a6230(e, at<int>(p, 0x1a8), 0x96, 0xff, 0);
}
RE_HOOK(0x453c30, debug_lines_453c30, "83 ec 18 e8 c8 6e 04 00");

// Alle Objekte der Liste (+0xf0, Zähler +0xf4) von *p außer dem Objekt selbst und Kennung 0x52 mit Abstand^2 < limit:
// Richtung normieren, Entfernung (sqrt) bilden, 0x4a5280 und Nachricht 0x235 an p[2] schicken. Rückgabe 1, wenn eines
// gefunden wurde. x87: dz bleibt ungerundet, dx/dy werden als float neu geladen.
// FUNCTION: STTA 0x456290
int __cdecl nearby_objects_notify_456290(int* p, float limit) {
    int result = 0;
    uint8_t* obj = at<uint8_t*>(p, 0);
    if (at<uint32_t>(obj, 0xf4) == 0) return 0;
    unsigned i = 0;
    do {
        uint8_t* other = at<uint8_t**>(obj, 0xf0)[i];
        if (other != obj && at<int>(other, 0x1c) != 0x52) {
            const double dz = static_cast<double>(at<float>(other, 0x28)) - static_cast<double>(at<float>(obj, 0x28));
            float v[3];
            v[0] = static_cast<float>(static_cast<double>(at<float>(other, 0x20)) -
                                      static_cast<double>(at<float>(obj, 0x20)));
            v[1] = static_cast<float>(static_cast<double>(at<float>(other, 0x24)) -
                                      static_cast<double>(at<float>(obj, 0x24)));
            v[2] = static_cast<float>(dz);
            const double d2 = dz * static_cast<double>(v[2]) + static_cast<double>(v[1]) * static_cast<double>(v[1]) +
                              static_cast<double>(v[0]) * static_cast<double>(v[0]);
            if (!(d2 >= static_cast<double>(limit))) {  // FCOMP, C0 (auch ungeordnet)
                const float d2f = static_cast<float>(d2);
                vec3_normalize_53ca50(v);
                const float dist = static_cast<float>(sqrt_guarded_53c9f0(d2f));
                void* t = send_11a_49ad60(p[2]);
                if (t) {
                    other = at<uint8_t**>(at<uint8_t*>(p, 0), 0xf0)[i];
                    const int r = fn_4a5280(at<void*>(p, 0), other, std::bit_cast<uint32_t>(dist), other + 0x20, v, 0);
                    send_235_42df10(t, r, at<int>(at<void*>(p, 0), 0x1c), at<int>(other, 0x1c), 1);
                }
                result = 1;
            }
        }
        obj = at<uint8_t*>(p, 0);
        ++i;
    } while (i < at<uint32_t>(obj, 0xf4));
    return result;
}
RE_HOOK(0x456290, nearby_objects_notify_456290, "83 ec 0c 33 d2 56 57 8b 7c 24 18");

// ---- Welle 18, Paket w18_0 (Adressen 0x45xxxx): Slot mit Objekt, Ton und zwei Effekten 0x1313, Segment-Quads

namespace {
struct QuadVertex {
    uint32_t w0;
    uint32_t color;
    float pos[3];
    float s;
    float t;
};
using QuadDrawFn = int(__cdecl*)(void* dev, const void* verts, int count, int one, int tex, const float* normal,
                                 int m1);
void* w18_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
int w18_int(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
// __ftol der Exe: abschneiden über einen 64-Bit-Wert, EAX = unteres Wort.
int w18_ftol(float f) {
    return static_cast<int>(static_cast<int64_t>(f));
}
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const global_5b7ef4_get = re::orig<int __cdecl()>(0x4effb0);
auto* const node_add_pos_pair_4a46f0 = re::orig<int __cdecl(void*, const int*, const int*)>(0x4a46f0);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c310 = re::global<const float>(0x55c310);  // 20.0
const float& g_float_55c320 = re::global<const float>(0x55c320);  // 0.3
const float& g_float_55c330 = re::global<const float>(0x55c330);  // 0.8
const float& g_const_55c388 = re::global<const float>(0x55c388);  // 0.6
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);  // 10.0
const float& g_float_55c40c = re::global<const float>(0x55c40c);  // 0.333
const float& g_float_55c418 = re::global<const float>(0x55c418);  // 0.25
const float& g_float_55c4c4 = re::global<const float>(0x55c4c4);  // 40.0
const float& g_float_55c59c = re::global<const float>(0x55c59c);  // 1.6
const float& g_float_55c600 = re::global<const float>(0x55c600);  // 0.005
const float& g_float_55c61c = re::global<const float>(0x55c61c);  // 1/256
const float& g_float_55c670 = re::global<const float>(0x55c670);  // 0.48
const float& g_float_55c674 = re::global<const float>(0x55c674);  // 0.065
const float& g_float_55c678 = re::global<const float>(0x55c678);  // -0.0325
const float& g_float_55c67c = re::global<const float>(0x55c67c);  // -16.0
const float& g_float_55c680 = re::global<const float>(0x55c680);  // -8.0
const float& g_float_55c684 = re::global<const float>(0x55c684);  // -13.75
const float& g_float_55c688 = re::global<const float>(0x55c688);  // 160.0
const float& g_float_55c6a0 = re::global<const float>(0x55c6a0);  // 64.0

// Farbanteil wie im Original: __ftol(f) + 0x1fe als vorzeichenloses 64-Bit-Wort (FILD qword), mal 0.333, __ftol.
uint32_t w18_color_part(float f) {
    const uint32_t u = static_cast<uint32_t>(w18_ftol(f)) + 0x1feu;
    return static_cast<uint32_t>(
        w18_ftol(static_cast<float>(static_cast<double>(u) * static_cast<double>(g_float_55c40c))));
}
}  // namespace

// Slot idx (1..4) des Objekts p einrichten: Richtung n = normalize(p+0x10, p+0x14, 0) nach +0x1c, n*160 nach
// +0x158+12*idx, Position P (+0x11c+12*idx) = n*160*-13.75 + p+0x10 (z plus 40), je nach Slot seitlich (10 bzw. 20)
// und nach hinten (-8 bzw. -16) versetzt. Ton 0x30a..0x30c zufällig an P (+0x1a8+4*idx), Objekt über 0x5400b0
// (+0xf4+4*idx, Eintrag 0x459e20 nach +0x108+4*idx, Knoten in die Liste (*p)+0x30), Richtung -n an 0x45b190, +0x28 =
// P.z. Dann Versatzwerte +0x70/+0xac+12*idx, Farben aus global_5b7f14 +0x138..+0x140 und zwei Effekte 0x1313 (Ergebnis
// nach +0x44+8*idx, Paar über 0x4a46f0). Felder der Effektbeschreibung, die das Original nicht setzt, sind hier 0.
// Rückgabe: EAX des Originals (p+0xb4+12*idx).
// FUNCTION: STTA 0x45aa20
void* __cdecl slot_spawn_effects_45aa20(void* p, int idx) {
    float n[3];
    n[0] = at<float>(p, 0x10);
    n[1] = at<float>(p, 0x14);
    n[2] = 0.0f;
    vec3_normalize_53ca50(n);
    const float w0 = n[0] * g_float_55c688;
    const float w1 = n[1] * g_float_55c688;
    const float w2 = n[2] * g_float_55c688;
    at<float>(p, 0x1c) = n[0];
    at<float>(p, 0x20) = n[1];
    at<float>(p, 0x24) = n[2];
    uint8_t* const q = static_cast<uint8_t*>(p) + idx * 12;
    float* const pos = reinterpret_cast<float*>(q + 0x11c);
    at<float>(q, 0x158) = w0;
    at<float>(q, 0x15c) = w1;
    at<float>(q, 0x160) = w2;
    pos[0] = w0 * g_float_55c684 + at<float>(p, 0x10);
    pos[1] = w1 * g_float_55c684 + at<float>(p, 0x14);
    pos[2] = w2 * g_float_55c684 + at<float>(p, 0x18) + g_float_55c4c4;
    // Sprungtabelle 0x45b048: 1/3 seitlich (n.y, -n.x), 2/4 (-n.y, n.x); 1/2 mit 10 und -8, 3/4 mit 20 und -16.
    if (static_cast<uint32_t>(idx - 1) <= 3u) {
        float t0;
        float t1;
        if (idx == 1 || idx == 3) {
            t0 = n[1] - g_volume_min;
            t1 = g_volume_min - n[0];
        } else {
            t0 = g_volume_min - n[1];
            t1 = n[0] - g_volume_min;
        }
        const float side = idx <= 2 ? g_float_55c3ec : g_float_55c310;
        const float back = idx <= 2 ? g_float_55c680 : g_float_55c67c;
        t0 = t0 * side;
        t1 = t1 * side;
        const float tz = 0.0f * side;
        pos[0] = t0 + pos[0];
        pos[1] = t1 + pos[1];
        pos[2] = tz + pos[2];
        const float bx = n[0] * back;
        const float by = n[1] * back;
        const float bz = n[2] * back;
        pos[0] = bx + pos[0];
        pos[1] = by + pos[1];
        pos[2] = bz + pos[2];
    }
    const int r = crt_rand_54e0bf() % 3;
    const int sound = r == 0 ? 0x30a : (r == 1 ? 0x30b : 0x30c);
    at<int>(p, 0x1a8 + idx * 4) = sound_play_plain_volume_4f4c10(sound, pos);
    float m[8] = {pos[0], pos[1], pos[2], 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
    const int kind = at<int>(p, 4);
    void* const obj = dynamic_object_create_5400b0(global_5b7f14_get(), kind, 0, 0, m, 0);
    at<void*>(p, 0xf4 + idx * 4) = obj;
    entry_find_or_create_459e20(w18_int(obj), &at<int>(p, 0x108 + idx * 4));
    void* const node = list_take_first_14_497330(send_122_49ab00());
    if (node) {
        at<void*>(node, 8) = at<void*>(p, 0xf4 + idx * 4);
        list_push_back(static_cast<uint8_t*>(at<void*>(p, 0)) + 0x30, node);
    }
    n[0] = n[0] * g_float_55c3a8;
    n[1] = n[1] * g_float_55c3a8;
    n[2] = n[2] * g_float_55c3a8;
    dir_sincos_set_45b190(p, idx, n);
    at<uint32_t>(p, 0x28) = at<uint32_t>(q, 0x124);
    uint8_t* const g = static_cast<uint8_t*>(w18_ptr(global_5b7f14_get()));
    at<int>(p, 0x6c) = 0;
    float a0 = n[1] - g_volume_min;
    float a1 = g_volume_min - n[0];
    a0 = a0 * g_float_55c3ec;
    a1 = a1 * g_float_55c3ec;
    const float a2 = 0.0f * g_float_55c3ec;
    at<float>(q, 0x70) = a0 * g_float_55c678;
    at<float>(q, 0x74) = a1 * g_float_55c678;
    at<float>(q, 0x78) = a2 * g_float_55c678;
    at<float>(q, 0xac) = a0 * g_float_55c674;
    at<float>(q, 0xb0) = a1 * g_float_55c674;
    at<float>(q, 0xb4) = a2 * g_float_55c674;
    at<float>(q, 0x78) = at<float>(q, 0x78) + g_float_55c670;
    const float lift = at<float>(q, 0x78);  // bleibt im Original auf dem x87-Stapel und geht in die z-Position ein
    const uint32_t cr = w18_color_part(at<float>(g, 0x138));
    const uint32_t cg = w18_color_part(at<float>(g, 0x13c));
    const uint32_t cb = w18_color_part(at<float>(g, 0x140));
    uint32_t d[22] = {};
    float* const df = reinterpret_cast<float*>(d);
    df[0] = at<float>(q, 0x70) + pos[0];
    df[1] = at<float>(q, 0x74) + pos[1];
    df[2] = lift + pos[2];
    df[3] = at<float>(q, 0x158) * g_const_55c388;
    df[4] = at<float>(q, 0x15c) * g_const_55c388;
    df[5] = at<float>(q, 0x160) * g_const_55c388;
    d[6] = 0x3d99999a;
    d[7] = 0x3ecccccd;
    d[10] = 2;
    d[11] = 0x40800000;
    d[12] = 0x3f2b851f;
    d[14] = (((cr | 0xffffdc00u) << 8 | cg) << 8) | cb;
    d[15] = ((cr << 8 | cg) << 8) | cb;
    d[18] = 3;
    d[19] = 6;
    d[21] = 0xc0e4;
    for (int k = 0; k < 2; ++k) {
        const int fx = input_dispatch(global_5b7ef4_get(), 0x1313, w18_int(d), 0);
        at<int>(p, 0x44 + idx * 8 + k * 4) = fx;
        if (reinterpret_cast<uintptr_t>(p) + 0x44 != 0) {
            node_add_pos_pair_4a46f0(w18_ptr(fx), reinterpret_cast<const int*>(df),
                                     reinterpret_cast<const int*>(df + 3));
        }
        df[0] = df[0] + at<float>(q, 0xac);
        df[1] = df[1] + at<float>(q, 0xb0);
        df[2] = df[2] + at<float>(q, 0xb4);
    }
    return q + 0xb4;
}
RE_HOOK(0x45aa20, slot_spawn_effects_45aa20, "81 ec ac 00 00 00 53");

// Segment o+0x14 -> o+0x20 zeichnen (Kontext ctx wie 0x4087c0): Quer zur Blickrichtung (0, 0, -1, Matrix 0x5d0760) ein
// Quad der Länge 1.6 mit Breite 0.8 (Textur o+0xc, Spalte zufällig 0..2 in Vierteln), nur bei Kreuzprodukt ungleich 0.
// Ist |Blickrichtung * Segmentrichtung| echt größer als 0.3, ein zweites Quad seitlich (Breite rand % 100 * 0.005 +
// 0.3, feste Texturkoordinaten). Danach o+0x38 += Frame-Zeit, über 1.0 minus 1.0.
// FUNCTION: STTA 0x45d680
void __cdecl draw_segment_quads_45d680(void* ctx, void* o) {
    const float dt = frame_seconds_get();
    void* const dev = at<void*>(at<void*>(at<void*>(ctx, 8), 0x10), 0x50);
    void* const tbl = at<void*>(at<void*>(dev, 0x74), 8);
    const float down[3] = {0.0f, 0.0f, -1.0f};
    const float* const view = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5d0760)));
    const float* const world = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    float d[3];
    matrix_transform_vec3_53c7d0(view, down, d);
    float e[3];
    e[0] = at<float>(o, 0x20) - at<float>(o, 0x14);
    e[1] = at<float>(o, 0x24) - at<float>(o, 0x18);
    e[2] = at<float>(o, 0x28) - at<float>(o, 0x1c);
    QuadVertex v[4] = {};
    v[0].pos[0] = at<float>(o, 0x14);
    v[0].pos[1] = at<float>(o, 0x18);
    v[0].pos[2] = at<float>(o, 0x1c);
    v[1].pos[0] = v[0].pos[0];
    v[1].pos[1] = v[0].pos[1];
    v[1].pos[2] = v[0].pos[2];
    float c[3];
    c[0] = d[2] * e[1] - d[1] * e[2];
    c[1] = d[0] * e[2] - d[2] * e[0];
    c[2] = d[1] * e[0] - d[0] * e[1];
    vec3_normalize_53ca50(e);
    const double len = vec3_normalize_53ca50(c);
    // FCOMP, TEST AH,0x40: bei Länge 0 oder NaN kein erstes Quad.
    if (len < static_cast<double>(g_volume_min) || len > static_cast<double>(g_volume_min)) {
        const float gx = e[0] * g_float_55c59c;
        const float gy = e[1] * g_float_55c59c;
        const float gz = e[2] * g_float_55c59c;
        v[2].pos[0] = v[0].pos[0] + gx;
        v[2].pos[1] = v[0].pos[1] + gy;
        v[2].pos[2] = v[0].pos[2] + gz;
        const float x3 = gx + v[1].pos[0];
        v[3].pos[1] = v[1].pos[1] + gy;
        v[3].pos[2] = v[1].pos[2] + gz;
        c[0] = c[0] * g_float_55c330;
        c[1] = c[1] * g_float_55c330;
        c[2] = c[2] * g_float_55c330;
        for (int k = 0; k < 3; ++k) {
            v[0].pos[k] = v[0].pos[k] + c[k];
            v[1].pos[k] = v[1].pos[k] - c[k];
            v[2].pos[k] = v[2].pos[k] - c[k];
        }
        v[3].pos[0] = x3 + c[0];
        v[3].pos[1] = v[3].pos[1] + c[1];
        v[3].pos[2] = v[3].pos[2] + c[2];
        const int r = crt_rand_54e0bf() % 3;
        v[3].t = 0.0f;
        v[0].t = 0.0f;
        v[2].t = 0.25f;
        v[1].t = 0.25f;
        const uint32_t col = static_cast<uint32_t>(r) % 3u;  // DIV nach IDIV, FILD qword
        const float s0 = static_cast<float>(col) * g_float_55c6a0 * g_float_55c61c;
        v[1].s = s0;
        v[0].s = s0;
        v[3].s = s0 + g_float_55c418;
        v[2].s = v[3].s;
        for (QuadVertex& qv : v) {
            float w[3];
            vec3_transform(world, qv.pos, w);
            qv.pos[0] = w[0];
            qv.pos[1] = w[1];
            qv.pos[2] = w[2];
            qv.color = 0xffffffffu;
        }
        at<QuadDrawFn>(tbl, 0xf0)(dev, v, 4, 1, at<int>(o, 0xc), d, -1);
    }
    float h[3];
    h[0] = e[1] - g_volume_min;
    h[1] = g_volume_min - e[0];
    h[2] = 0.0f;
    float dot = d[2] * e[2] + d[1] * e[1] + d[0] * e[0];
    // FCOM, TEST AH,1: kleiner 0 oder NaN wird negiert; danach FCOMP, TEST AH,0x41: nur echt größer als 0.3.
    if (!(dot >= g_volume_min)) dot = -dot;
    if (dot > g_float_55c320) {
        const float sc = static_cast<float>(crt_rand_54e0bf() % 100) * g_float_55c600 + g_float_55c320;
        const float hx = sc * h[0];
        h[1] = sc * h[1];
        h[2] = sc * h[2];
        v[0].pos[0] = at<float>(o, 0x14) - hx;
        v[0].pos[1] = at<float>(o, 0x18) - h[1];
        v[0].pos[2] = at<float>(o, 0x1c) - h[2];
        v[1].pos[1] = v[0].pos[1];
        v[1].pos[0] = v[0].pos[0];
        v[1].pos[2] = v[0].pos[2];
        v[2].pos[0] = hx + at<float>(o, 0x14);
        v[2].pos[1] = h[1] + at<float>(o, 0x18);
        v[2].pos[2] = h[2] + at<float>(o, 0x1c);
        v[3].pos[1] = v[2].pos[1];
        v[3].pos[0] = v[2].pos[0];
        v[3].pos[2] = v[2].pos[2];
        c[0] = g_volume_min;
        c[1] = g_volume_min;
        c[2] = sc;
        for (int k = 0; k < 3; ++k) {
            v[0].pos[k] = v[0].pos[k] + c[k];
            v[1].pos[k] = v[1].pos[k] - c[k];
            v[2].pos[k] = v[2].pos[k] - c[k];
            v[3].pos[k] = v[3].pos[k] + c[k];
        }
        v[1].s = std::bit_cast<float>(0x3f460000u);
        v[0].s = v[1].s;
        v[3].s = std::bit_cast<float>(0x3f780000u);
        v[2].s = v[3].s;
        v[3].t = std::bit_cast<float>(0x3ce00000u);
        v[0].t = v[3].t;
        v[2].t = std::bit_cast<float>(0x3e640000u);
        v[1].t = v[2].t;
        for (QuadVertex& qv : v) {
            float w[3];
            vec3_transform(world, qv.pos, w);
            qv.pos[0] = w[0];
            qv.pos[1] = w[1];
            qv.pos[2] = w[2];
            qv.color = 0xffffffffu;
        }
        at<QuadDrawFn>(tbl, 0xf0)(dev, v, 4, 1, at<int>(o, 0xc), e, -1);
    }
    const float acc = dt + at<float>(o, 0x38);
    at<float>(o, 0x38) = acc;
    // FCOM, TEST AH,0x41: nur bei echt größer als 1.0 zurücksetzen.
    if (acc > g_float_one) at<float>(o, 0x38) = acc - g_float_one;
}
RE_HOOK(0x45d680, draw_segment_quads_45d680, "81 ec d0 00 00 00 53 55 56 57");
