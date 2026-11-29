// Nachbauten aus dem Adressbereich 0x4b0000 bis 0x4bffff (Tabellensuche und -zählung in Objektfeldern),
// Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

int find_in_table(void* p, int offset, int count, int value) {
    for (int i = 0; i < count; ++i)
        if (at(p, offset + i * 4) == value) return i;
    return -1;
}
int count_nonzero(void* p, int offset, int count) {
    int n = 0;
    for (int i = 0; i < count; ++i)
        if (at(p, offset + i * 4) != 0) ++n;
    return n;
}
}  // namespace

// Index von value in der Tabelle (57 Einträge) ab +0x164, sonst -1
// FUNCTION: STTA 0x4b0010
int __cdecl find_slot_table164_4b0010(void* p, int value) { return find_in_table(p, 0x164, 0x39, value); }
RE_HOOK(0x4b0010, find_slot_table164_4b0010, "8b 4c 24 04 8b 54 24 08 33 c0");

// Erster freier Eintrag (0) in der Tabelle (36 Einträge) ab +0x164, sonst -1
// FUNCTION: STTA 0x4b0190
int __cdecl find_free_slot_table164_4b0190(void* p) { return find_in_table(p, 0x164, 0x24, 0); }
RE_HOOK(0x4b0190, find_free_slot_table164_4b0190, "8b 4c 24 04 33 c0 81 c1 64 01 00 00");

// Erster freier Eintrag in der Tabelle (3 Einträge) ab +0x23c, Ergebnis index + 0x36, sonst -1
// FUNCTION: STTA 0x4b01b0
int __cdecl find_free_slot_table23c_4b01b0(void* p) {
    const int i = find_in_table(p, 0x23c, 3, 0);
    return i < 0 ? -1 : i + 0x36;
}
RE_HOOK(0x4b01b0, find_free_slot_table23c_4b01b0, "8b 4c 24 04 33 c0 81 c1 3c 02 00 00");

// FUNCTION: STTA 0x4b0210
int __cdecl count_used_table164_4b0210(void* p) { return count_nonzero(p, 0x164, 0x24); }
RE_HOOK(0x4b0210, count_used_table164_4b0210, "8b 4c 24 04 33 c0 81 c1 64 01 00 00");

// FUNCTION: STTA 0x4b0590
int __cdecl count_used_table1f4_4b0590(void* p) { return count_nonzero(p, 0x1f4, 0x12); }
RE_HOOK(0x4b0590, count_used_table1f4_4b0590, "8b 4c 24 04 33 c0 81 c1 f4 01 00 00");

// FUNCTION: STTA 0x4b05b0
int __cdecl count_used_table23c_4b05b0(void* p) { return count_nonzero(p, 0x23c, 3); }
RE_HOOK(0x4b05b0, count_used_table23c_4b05b0, "8b 4c 24 04 33 c0 81 c1 3c 02 00 00");

// Index des Werts *value in der Tabelle (4 Einträge) ab +0x88, sonst -1
// FUNCTION: STTA 0x4b1330
int __cdecl find_slot_table88_4b1330(void* p, const int* value) { return find_in_table(p, 0x88, 4, *value); }
RE_HOOK(0x4b1330, find_slot_table88_4b1330, "8b 4c 24 08 33 c0 8b 11 8b 4c 24 04");

// FUNCTION: STTA 0x4b4460
int __cdecl find_slot_tablecc_4b4460(void* p, int value) { return find_in_table(p, 0xcc, 6, value); }
RE_HOOK(0x4b4460, find_slot_tablecc_4b4460, "8b 4c 24 04 8b 54 24 08 33 c0");

// Sucht in 6 Einträgen ab +0x54 den ersten mit Wert 1, schreibt den Index (sonst -1) nach +0x6c.
// Rückgabe wie EAX beim RET: Index, bei Nichtfund 6.
// FUNCTION: STTA 0x4b6550
int __cdecl select_first_one_4b6550(void* p) {
    uint32_t i = 0;
    do {
        if (at(p, 0x54 + i * 4) == 1) {
            at(p, 0x6c) = static_cast<int>(i);
            return static_cast<int>(i);
        }
        ++i;
    } while (i < 6);
    at(p, 0x6c) = -1;
    return static_cast<int>(i);
}
RE_HOOK(0x4b6550, select_first_one_4b6550, "8b 54 24 04 33 c0 8d 4a 54");

// FUNCTION: STTA 0x4b9f10
void* __cdecl clear_fields_110_4b9f10(void* p) {
    at(p, 0x11c) = 0;
    at(p, 0x114) = 0;
    at(p, 0x118) = 0;
    at(p, 0x110) = 0;
    return p;
}
RE_HOOK(0x4b9f10, clear_fields_110_4b9f10, "8b 44 24 04 33 c9 89 88 1c 01 00 00");

// Löscht +0x20c/+0x210 und setzt Bit 0x40 in Flags (+0xc) des Objekts bei +0x208, Rückgabe dieses Objekts
// FUNCTION: STTA 0x4bd060
void* __cdecl clear_and_flag40_4bd060(void* p) {
    at(p, 0x210) = 0;
    at(p, 0x20c) = 0;
    void* o = at<void*>(p, 0x208);
    at<uint32_t>(o, 0xc) |= 0x40;
    return o;
}
RE_HOOK(0x4bd060, clear_and_flag40_4bd060, "8b 44 24 04 33 c9 89 88 10 02 00 00");

namespace {
auto* const global_5b7b3c_get = re::orig<uint8_t* __cdecl()>(0x4b08d0);
auto* const bt_log_4b = re::orig<void __cdecl(const char*, ...)>(0x531e00);

// Eintrag ab Index idx (Größe 0x9c, 0xd6 Stück) mit allen Bits aus mask in Feld +0x94, sonst 0
uint8_t* record_with_flags(int idx, uint32_t mask) {
    if (idx >= 0xd6) return nullptr;
    int off = idx * 0x9c;
    do {
        uint8_t* base = global_5b7b3c_get();
        if ((static_cast<uint8_t>(at<uint32_t>(base, off + 0x94)) & mask) == mask) return base + off;
        off += 0x9c;
    } while (off < 0x8268);
    return nullptr;
}
}  // namespace

// Erster belegter Slot (18 Stück ab +0x1f4), dessen Feld +0x90 oder +0x94 gleich -1 ist: Index + 0x24, sonst -1
// FUNCTION: STTA 0x4b00a0
int __cdecl slot_index_with_unset_90_94_4b00a0(void* p) {
    for (int i = 0; i < 0x12; ++i) {
        void* s = at<void*>(p, 0x1f4 + i * 4);
        if (s && (at(s, 0x90) == -1 || at(s, 0x94) == -1)) return i + 0x24;
    }
    return -1;
}
RE_HOOK(0x4b00a0, slot_index_with_unset_90_94_4b00a0, "8b 44 24 04 56 33 d2");

// Erster freier Slot (Eintrag 0) unter n Einträgen ab +0x23c: Index + 0x36, sonst -1
// FUNCTION: STTA 0x4b01e0
int __cdecl first_free_slot_23c_4b01e0(void* p, int n) {
    for (int i = 0; i < n; ++i)
        if (at(p, 0x23c + i * 4) == 0) return i + 0x36;
    return -1;
}
RE_HOOK(0x4b01e0, first_free_slot_23c_4b01e0, "8b 54 24 08 33 c0 85 d2");

// Objekt aus der Tabelle +0x164 (57 Stück), dessen Feld +0x40 gleich value ist, sonst 0
// FUNCTION: STTA 0x4b03a0
int __cdecl slot_by_field40_164_4b03a0(void* p, int value) {
    for (int i = 0; i < 0x39; ++i) {
        void* s = at<void*>(p, 0x164 + i * 4);
        if (s && at(s, 0x40) == value) return reinterpret_cast<int>(s);
    }
    return 0;
}
RE_HOOK(0x4b03a0, slot_by_field40_164_4b03a0, "56 8b 74 24 0c 57 8b 7c 24 0c");

// wie oben, aber nur Einträge 0x24 bis 0x38
// FUNCTION: STTA 0x4b03e0
int __cdecl slot_by_field40_from_24_4b03e0(void* p, int value) {
    for (int i = 0x24; i < 0x39; ++i) {
        void* s = at<void*>(p, 0x164 + i * 4);
        if (s && at(s, 0x40) == value) return reinterpret_cast<int>(s);
    }
    return 0;
}
RE_HOOK(0x4b03e0, slot_by_field40_from_24_4b03e0, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Tauscht zwei Einträge der Tabelle +0x164, Rückgabe p (EAX)
// FUNCTION: STTA 0x4b08a0
void* __cdecl swap_slots_164_4b08a0(void* p, int a, int b) {
    const int t = at(p, 0x164 + a * 4);
    at(p, 0x164 + a * 4) = at(p, 0x164 + b * 4);
    at(p, 0x164 + b * 4) = t;
    return p;
}
RE_HOOK(0x4b08a0, swap_slots_164_4b08a0, "8b 44 24 04 8b 4c 24 08 56");

// FUNCTION: STTA 0x4b0c30
uint8_t* __cdecl record_with_flags_5_4b0c30(int idx) { return record_with_flags(idx, 0x5); }
RE_HOOK(0x4b0c30, record_with_flags_5_4b0c30, "8b 44 24 04 56 3d d6 00 00 00");

// FUNCTION: STTA 0x4b0c70
uint8_t* __cdecl record_with_flags_9_4b0c70(int idx) { return record_with_flags(idx, 0x9); }
RE_HOOK(0x4b0c70, record_with_flags_9_4b0c70, "8b 44 24 04 56 3d d6 00 00 00");

// FUNCTION: STTA 0x4b0cb0
uint8_t* __cdecl record_with_flags_21_4b0cb0(int idx) { return record_with_flags(idx, 0x21); }
RE_HOOK(0x4b0cb0, record_with_flags_21_4b0cb0, "8b 44 24 04 56 3d d6 00 00 00");

// Kopiert sieben Felder von src (+0x38 ... +0x54) in einen Block dst, Rückgabe dst (EAX)
// FUNCTION: STTA 0x4b1430
void* __cdecl copy_fields_38_to_block_4b1430(void* dst, void* src) {
    at(dst, 0x4) = at(src, 0x38);
    at(dst, 0x18) = at(src, 0x40);
    at(dst, 0xc) = at(src, 0x44);
    at(dst, 0x8) = at(src, 0x48);
    at(dst, 0x14) = at(src, 0x4c);
    at(dst, 0x10) = at(src, 0x50);
    at(dst, 0x0) = at(src, 0x54);
    return dst;
}
RE_HOOK(0x4b1430, copy_fields_38_to_block_4b1430, "8b 4c 24 08 8b 44 24 04 8b 51 38");

// 1, wenn ein Slot (21 ab +0x1f4) Feld +0xac == 1 hat
// FUNCTION: STTA 0x4b16d0
int __cdecl any_slot_field_ac_is_1_4b16d0(void* p) {
    for (int i = 0; i < 0x15; ++i) {
        void* s = at<void*>(p, 0x1f4 + i * 4);
        if (s && at(s, 0xac) == 1) return 1;
    }
    return 0;
}
RE_HOOK(0x4b16d0, any_slot_field_ac_is_1_4b16d0, "8b 44 24 04 56 33 f6");

// Eintrag (14 mal 12 Byte ab 0x56d318), dessen erstes oder zweites Feld gleich value ist, sonst 0
// FUNCTION: STTA 0x4b17a0
uint8_t* __cdecl find_entry_56d318_4b17a0(int value) {
    uint8_t* const base = reinterpret_cast<uint8_t*>(0x56d318);
    for (int i = 0; i < 14; ++i) {
        uint8_t* e = base + i * 12;
        if (at(e, 0) == value || at(e, 4) == value) return e;
    }
    return nullptr;
}
RE_HOOK(0x4b17a0, find_entry_56d318_4b17a0, "56 8b 74 24 08 33 d2 33 c0");

// Erster belegter Slot (18 ab +0x1f4) mit Feld +0x50 == -1 und Feld +0x4c != -1, sonst 0
// FUNCTION: STTA 0x4b19a0
void* __cdecl slot_with_4c_set_50_unset_4b19a0(void* p) {
    for (int i = 0; i < 0x12; ++i) {
        void* s = at<void*>(p, 0x1f4 + i * 4);
        if (s && at(s, 0x50) == -1 && at(s, 0x4c) != -1) return s;
    }
    return nullptr;
}
RE_HOOK(0x4b19a0, slot_with_4c_set_50_unset_4b19a0, "8b 44 24 04 56 33 d2");

// Missionsschritt C2M6 "Halt mission": merkt Felder +0x8c und +0xac, setzt +0xac auf 7. Rückgabe p (EAX).
// FUNCTION: STTA 0x4baa40
void* __cdecl c2m6_halt_mission_4baa40(void* p) {
    bt_log_4b(reinterpret_cast<const char*>(0x570458));
    const int a = at(p, 0x8c);
    const int b = at(p, 0xac);
    at(p, 0x90) = a;
    at(p, 0xb0) = b;
    at(p, 0xac) = 7;
    return p;
}
RE_HOOK(0x4baa40, c2m6_halt_mission_4baa40, "68 58 04 57 00 e8 b6 73 07 00");

// ---- Paket w6_2
namespace {
auto* const w_table_58cd38_get4 = re::orig<int __cdecl(int)>(0x52b950);
auto* const w_input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const w_global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
const char* w_str(uint32_t a) { return reinterpret_cast<const char*>(a); }
}  // namespace

// Erster freier Slot (18 Stück ab +0x1f4) als Index + 0x24, sonst -1. Ist flag 0, werden die Slots 0, 6, 12 übersprungen.
// FUNCTION: STTA 0x4b0050
int __cdecl find_free_slot_36_4b0050(void* p, int flag) {
    for (int i = 0; i < 0x12; ++i) {
        if (!((flag == 0 && i % 6 == 0) || at(p, 0x1f4 + i * 4) != 0)) return i + 0x24;
    }
    return -1;
}
RE_HOOK(0x4b0050, find_free_slot_36_4b0050, "8b 44 24 04 53 56 57 8b 7c 24 14");

// Aktiver Eintrag (Größe 0x9c, Flags +0x94: Bits 0x11 gesetzt, 0x28 frei) ab idx aufwärts, höchstens 0xd6 Stück.
// FUNCTION: STTA 0x4b0cf0
void* __cdecl find_active_entry_up_4b0cf0(int idx) {
    if (idx >= 0xd6) return nullptr;
    int off = idx * 0x9c;
    do {
        uint8_t* base = global_5b7b3c_get();
        const uint32_t f = at<uint32_t>(base, off + 0x94);
        if ((f & 0x11) == 0x11 && !(f & 0x28)) return base + off;
        off += 0x9c;
    } while (off < 0x8268);
    return nullptr;
}
RE_HOOK(0x4b0cf0, find_active_entry_up_4b0cf0, "8b 44 24 04 56 3d d6 00 00 00");

// Wie oben, aber ab idx abwärts bis 0.
// FUNCTION: STTA 0x4b0d40
void* __cdecl find_active_entry_down_4b0d40(int idx) {
    if (idx < 0) return nullptr;
    int off = idx * 0x9c;
    do {
        uint8_t* base = global_5b7b3c_get();
        const uint32_t f = at<uint32_t>(base, off + 0x94);
        if ((f & 0x11) == 0x11 && !(f & 0x28)) return base + off;
        --idx;
        off -= 0x9c;
    } while (idx >= 0);
    return nullptr;
}
RE_HOOK(0x4b0d40, find_active_entry_down_4b0d40, "8b 44 24 04 56 57 8b f8 85 c0");

// Sieben Floats elementweise addieren: dst = a + b.
// FUNCTION: STTA 0x4b13e0
float* __cdecl floats7_add_4b13e0(float* dst, const float* a, const float* b) {
    for (int i = 0; i < 7; ++i) dst[i] = a[i] + b[i];
    return dst;
}
RE_HOOK(0x4b13e0, floats7_add_4b13e0, "8b 4c 24 08 8b 54 24 0c 8b 44 24 04");

// Tabelle bei 0x56d318 (14 Einträge zu 12 Byte): Eintrag mit Feld0 == key und Feld2 <= obj+0x158. Gilt immer, wenn
// table_58cd38_get4(3) == 1.
// FUNCTION: STTA 0x4b1830
int __cdecl table_entry_match_4b1830(void* obj, int key) {
    if (w_table_58cd38_get4(3) == 1) return 1;
    uint8_t* e = &re::global<uint8_t>(0x56d318);
    for (int i = 0; i < 14; ++i, e += 12)
        if (at(e, 0) == key && at(obj, 0x158) >= at(e, 8)) return 1;
    return 0;
}
RE_HOOK(0x4b1830, table_entry_match_4b1830, "56 57 6a 03 e8 17 a1 07 00");

// FUNCTION: STTA 0x4b41a0
void __cdecl c1m3_find_special_units_4b41a0(void* p) {
    bt_log_4b(w_str(0x56e7e0));
    w_input_dispatch(w_global_5b7ec4_get(), 0x12b, 0x4b4200, reinterpret_cast<int>(p));
    at(p, 0xe8) = at(p, 0xe4);
    bt_log_4b(w_str(0x56e7bc), at(p, 0xe4));
    bt_log_4b(w_str(0x56e7a0), at(p, 0x104));
}
RE_HOOK(0x4b41a0, c1m3_find_special_units_4b41a0, "56 68 e0 e7 56 00 e8 55 dc 07 00");
