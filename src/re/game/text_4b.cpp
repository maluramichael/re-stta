// Nachbauten aus dem Adressbereich 0x4b0000 bis 0x4bffff (Tabellensuche und -zählung in Objektfeldern),
// Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include <cstring>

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
int __cdecl find_slot_table164_4b0010(void* p, int value) {
    return find_in_table(p, 0x164, 0x39, value);
}
RE_HOOK(0x4b0010, find_slot_table164_4b0010, "8b 4c 24 04 8b 54 24 08 33 c0");

// Erster freier Eintrag (0) in der Tabelle (36 Einträge) ab +0x164, sonst -1
// FUNCTION: STTA 0x4b0190
int __cdecl find_free_slot_table164_4b0190(void* p) {
    return find_in_table(p, 0x164, 0x24, 0);
}
RE_HOOK(0x4b0190, find_free_slot_table164_4b0190, "8b 4c 24 04 33 c0 81 c1 64 01 00 00");

// Erster freier Eintrag in der Tabelle (3 Einträge) ab +0x23c, Ergebnis index + 0x36, sonst -1
// FUNCTION: STTA 0x4b01b0
int __cdecl find_free_slot_table23c_4b01b0(void* p) {
    const int i = find_in_table(p, 0x23c, 3, 0);
    return i < 0 ? -1 : i + 0x36;
}
RE_HOOK(0x4b01b0, find_free_slot_table23c_4b01b0, "8b 4c 24 04 33 c0 81 c1 3c 02 00 00");

// FUNCTION: STTA 0x4b0210
int __cdecl count_used_table164_4b0210(void* p) {
    return count_nonzero(p, 0x164, 0x24);
}
RE_HOOK(0x4b0210, count_used_table164_4b0210, "8b 4c 24 04 33 c0 81 c1 64 01 00 00");

// FUNCTION: STTA 0x4b0590
int __cdecl count_used_table1f4_4b0590(void* p) {
    return count_nonzero(p, 0x1f4, 0x12);
}
RE_HOOK(0x4b0590, count_used_table1f4_4b0590, "8b 4c 24 04 33 c0 81 c1 f4 01 00 00");

// FUNCTION: STTA 0x4b05b0
int __cdecl count_used_table23c_4b05b0(void* p) {
    return count_nonzero(p, 0x23c, 3);
}
RE_HOOK(0x4b05b0, count_used_table23c_4b05b0, "8b 4c 24 04 33 c0 81 c1 3c 02 00 00");

// Index des Werts *value in der Tabelle (4 Einträge) ab +0x88, sonst -1
// FUNCTION: STTA 0x4b1330
int __cdecl find_slot_table88_4b1330(void* p, const int* value) {
    return find_in_table(p, 0x88, 4, *value);
}
RE_HOOK(0x4b1330, find_slot_table88_4b1330, "8b 4c 24 08 33 c0 8b 11 8b 4c 24 04");

// FUNCTION: STTA 0x4b4460
int __cdecl find_slot_tablecc_4b4460(void* p, int value) {
    return find_in_table(p, 0xcc, 6, value);
}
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
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);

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
uint8_t* __cdecl record_with_flags_5_4b0c30(int idx) {
    return record_with_flags(idx, 0x5);
}
RE_HOOK(0x4b0c30, record_with_flags_5_4b0c30, "8b 44 24 04 56 3d d6 00 00 00");

// FUNCTION: STTA 0x4b0c70
uint8_t* __cdecl record_with_flags_9_4b0c70(int idx) {
    return record_with_flags(idx, 0x9);
}
RE_HOOK(0x4b0c70, record_with_flags_9_4b0c70, "8b 44 24 04 56 3d d6 00 00 00");

// FUNCTION: STTA 0x4b0cb0
uint8_t* __cdecl record_with_flags_21_4b0cb0(int idx) {
    return record_with_flags(idx, 0x21);
}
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
    bt_log(reinterpret_cast<const char*>(0x570458));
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
auto* const table_58cd38_get4 = re::orig<int __cdecl(int)>(0x52b950);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
const char* w_str(uint32_t a) {
    return reinterpret_cast<const char*>(a);
}
}  // namespace

// Erster freier Slot (18 Stück ab +0x1f4) als Index + 0x24, sonst -1. Ist flag 0, werden die Slots 0, 6, 12
// übersprungen.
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
    if (table_58cd38_get4(3) == 1) return 1;
    uint8_t* e = &re::global<uint8_t>(0x56d318);
    for (int i = 0; i < 14; ++i, e += 12)
        if (at(e, 0) == key && at(obj, 0x158) >= at(e, 8)) return 1;
    return 0;
}
RE_HOOK(0x4b1830, table_entry_match_4b1830, "56 57 6a 03 e8 17 a1 07 00");

// FUNCTION: STTA 0x4b41a0
void __cdecl c1m3_find_special_units_4b41a0(void* p) {
    bt_log(w_str(0x56e7e0));
    input_dispatch(global_5b7ec4_get(), 0x12b, 0x4b4200, reinterpret_cast<int>(p));
    at(p, 0xe8) = at(p, 0xe4);
    bt_log(w_str(0x56e7bc), at(p, 0xe4));
    bt_log(w_str(0x56e7a0), at(p, 0x104));
}
RE_HOOK(0x4b41a0, c1m3_find_special_units_4b41a0, "56 68 e0 e7 56 00 e8 55 dc 07 00");

// ---- Funktionen von 101 bis 160 Byte (Paket w7_1) ----------------------------------------------------------------
namespace {
inline void* x7_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v)));
}
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const send_11a_49ad60 = re::orig<int __cdecl(int)>(0x49ad60);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const field70_set_reciprocal_53f2c0 = re::orig<void __cdecl(int, float)>(0x53f2c0);
float& g_float_55c310 = re::global<float>(0x55c310);

// Allen Einheiten (Typ +0x1c == 0x22) der Liste der Nachricht 0x124 ("Computer") mit Antwort `state` auf 0x34e die
// Nachricht msg (a, b) schicken. Rückgabe 0 wie im Original.
int computer_units_send_if_state(int state, int msg, int a, int b) {
    int list = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    void* head = static_cast<uint8_t*>(x7_ptr(list)) + 0xc;
    for (void* n = list_first(head); n; n = list_next(head, n)) {
        if (at<int>(n, 0x1c) == 0x22 && input_dispatch(at<int>(n, 0xcc), 0x34e, 0, 0) == state)
            input_dispatch(at<int>(n, 0xcc), msg, a, b);
    }
    return 0;
}
}  // namespace

// Zeiger auf a oder b wählen: Bit 2 (+0x44) vor Bit 4, dann +0x54, +0x7c, +0x78 (signed, kleiner gewinnt), zuletzt
// Float +0x68 (kleiner gewinnt, bei Gleichheit oder NaN a).
// FUNCTION: STTA 0x4b0660
void* __cdecl pick_entry_4b0660(void* a, void* b) {
    uint32_t fa = at<uint32_t>(a, 0x44), fb = at<uint32_t>(b, 0x44);
    if (fa & 2) return a;
    if (fb & 2) return b;
    if (fa & 4) return a;
    if (fb & 4) return b;
    if (at<int>(a, 0x54) != at<int>(b, 0x54)) return at<int>(a, 0x54) < at<int>(b, 0x54) ? a : b;
    if (at<int>(a, 0x7c) != at<int>(b, 0x7c)) return at<int>(a, 0x7c) < at<int>(b, 0x7c) ? a : b;
    if (at<int>(a, 0x78) != at<int>(b, 0x78)) return at<int>(a, 0x78) < at<int>(b, 0x78) ? a : b;
    float x = at<float>(a, 0x68), y = at<float>(b, 0x68);
    if (!(x < y) && !(x > y)) return a;
    return x < y ? a : b;
}
RE_HOOK(0x4b0660, pick_entry_4b0660, "8b 4c 24 04 8b 54 24 08 56 57");

// Computer-Einheiten im Zustand 3: Nachricht 0x353 (1).
// FUNCTION: STTA 0x4b2d30
int __cdecl computer_state3_send_353_4b2d30() {
    return computer_units_send_if_state(3, 0x353, 1, 0);
}
RE_HOOK(0x4b2d30, computer_state3_send_353_4b2d30, "56 57 6a 00 68 7c 10 56 00");

// Computer-Einheiten im Zustand 2: Nachricht 0x35b (1).
// FUNCTION: STTA 0x4b8030
int __cdecl computer_state2_send_35b_4b8030() {
    return computer_units_send_if_state(2, 0x35b, 1, 0);
}
RE_HOOK(0x4b8030, computer_state2_send_35b_4b8030, "56 57 6a 00 68 7c 10 56 00");

// Computer-Einheiten im Zustand 2: Nachricht 0x342.
// FUNCTION: STTA 0x4b8180
int __cdecl computer_state2_send_342_4b8180() {
    return computer_units_send_if_state(2, 0x342, 0, 0);
}
RE_HOOK(0x4b8180, computer_state2_send_342_4b8180, "56 57 6a 00 68 7c 10 56 00");

// Für alle Handles der Tabelle ab +0x22c (Anzahl +0x23c) dem Objekt die Nachrichten 0x344 und 0x342 schicken.
// Rückgabe: Anzahl.
// FUNCTION: STTA 0x4bd130
unsigned __cdecl handles_notify_4bd130(void* p) {
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x23c); ++i) {
        int o = send_11a_49ad60(at<int>(p, 0x22c + i * 4));
        if (o != 0) {
            input_dispatch(at<int>(x7_ptr(o), 0xcc), 0x344, 0, 0);
            input_dispatch(at<int>(x7_ptr(o), 0xcc), 0x342, 0, 0);
        }
    }
    return at<uint32_t>(p, 0x23c);
}
RE_HOOK(0x4bd130, handles_notify_4bd130, "53 55 8b 6c 24 0c 33 db");

// Fünf Pendelwerte (+0x254, Richtung +0x268, Objekt +0x240) um die Bildzeit weiterlaufen lassen, an den Grenzen
// (0x5708cc, Paare unten/oben) die Richtung umkehren und den Wert ans Objekt melden (0x53f2c0).
// FUNCTION: STTA 0x4bd1a0
void __cdecl oscillate_values_4bd1a0(void* p) {
    float dt = static_cast<float>(static_cast<double>(frame_seconds_avg()) * g_float_55c310);
    const float* lim = static_cast<const float*>(x7_ptr(0x5708cc));
    for (int k = 0; k < 5; ++k, lim += 2) {
        int obj = at<int>(p, 0x240 + k * 4);
        if (!obj) continue;
        float& v = at<float>(p, 0x254 + k * 4);
        int& dir = at<int>(p, 0x268 + k * 4);
        bool flip;
        if (dir != 0) {
            double nv = static_cast<double>(dt) + v;
            v = static_cast<float>(nv);
            flip = nv > lim[1];
        } else {
            double nv = static_cast<double>(v) - dt;
            v = static_cast<float>(nv);
            flip = !(nv >= lim[0]);
        }
        if (flip) dir = (dir == 0) ? 1 : 0;
        field70_set_reciprocal_53f2c0(obj, v);
    }
}
RE_HOOK(0x4bd1a0, oscillate_values_4bd1a0, "51 56 57 e8 68 6d 07 00");

// ---- Paket w8_5
namespace {
auto* const best_slot_le6_4affd0 = re::orig<int __cdecl(void*)>(0x4affd0);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, void*, void*, int)>(0x48d950);
auto* const index_by_name_59647c_4f0380 = re::orig<int __cdecl(const char*)>(0x4f0380);
auto* const table_596478_entry = re::orig<void* __cdecl(int)>(0x4f03c0);
auto* const table_592488_entry = re::orig<void* __cdecl(int)>(0x4b0040);
auto* const sound_get_volume_4f9dd0 = re::orig<double __cdecl()>(0x4f9dd0);
auto* const send_b1e_via_5b7efc_4f9db0 = re::orig<int __cdecl()>(0x4f9db0);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);

// num / den mal Konstante 0x55c3ec, mit dem Original-__ftol (0x54dd50) abgeschnitten.
__declspec(naked) int __cdecl ratio_scaled_ftol(int num, float den) {
    __asm {
        fild dword ptr [esp + 4]
        fdiv dword ptr [esp + 8]
        fmul dword ptr ds:[0x55c3ec]
        mov eax, 0x54dd50
        call eax
        ret
    }
}

// out = b * Konstante 0x55c344 + a, je Komponente (x87, ein Rundungsschritt auf float).
__declspec(naked) void __cdecl scaled_offset_vec3_55c344(float* out, const float* a, const float* b) {
    __asm {
        mov edx, [esp + 4]
        mov ecx, [esp + 8]
        mov eax, [esp + 12]
        fld dword ptr [eax]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [ecx]
        fstp dword ptr [edx]
        fld dword ptr [eax + 4]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [ecx + 4]
        fstp dword ptr [edx + 4]
        fld dword ptr [eax + 8]
        fmul dword ptr ds:[0x55c344]
        fadd dword ptr [ecx + 8]
        fstp dword ptr [edx + 8]
        ret
    }
}
}  // namespace

// Bester Slot (best_slot_le6): Feld +0xac auf 2 setzen, wenn es 0 ist. Rückgabe: der Slot.
// FUNCTION: STTA 0x4b1650
int __cdecl slot_default_ac_4b1650(void* p) {
    const int s = best_slot_le6_4affd0(p);
    if (at(x7_ptr(s), 0xac) == 0) at(x7_ptr(s), 0xac) = 2;
    return s;
}
RE_HOOK(0x4b1650, slot_default_ac_4b1650, "8b 44 24 04 50");

// Wie oben für Feld +0xb0.
// FUNCTION: STTA 0x4b1680
int __cdecl slot_default_b0_4b1680(void* p) {
    const int s = best_slot_le6_4affd0(p);
    if (at(x7_ptr(s), 0xb0) == 0) at(x7_ptr(s), 0xb0) = 2;
    return s;
}
RE_HOOK(0x4b1680, slot_default_b0_4b1680, "8b 44 24 04 50");

// Ruft für a (wenn gesetzt) den Callback 0x4c79c0 über die Liste g_node_5d20fc; Zeiger auf den zweiten Parameter als
// Datum.
// FUNCTION: STTA 0x4b6c90
int __cdecl foreach_others_79c0_4b6c90(void* a, int b) {
    if (!a) return 0;
    return list_foreach_others_48d950(g_node_5d20fc, a, reinterpret_cast<void*>(0x4c79c0), reinterpret_cast<int>(&b));
}
RE_HOOK(0x4b6c90, foreach_others_79c0_4b6c90, "8b 44 24 04 85 c0");

// Identisch zu foreach_others_79c0_4b6c90.
// FUNCTION: STTA 0x4b8260
int __cdecl foreach_others_79c0_4b8260(void* a, int b) {
    if (!a) return 0;
    return list_foreach_others_48d950(g_node_5d20fc, a, reinterpret_cast<void*>(0x4c79c0), reinterpret_cast<int>(&b));
}
RE_HOOK(0x4b8260, foreach_others_79c0_4b8260, "8b 44 24 04 85 c0");

// Wert +0x248 + 4 * Index aus a. Index: Feld 0 des Eintrags aus 0x56d318, wenn dessen Feld 1 gleich b ist, sonst b.
// FUNCTION: STTA 0x4b1750
int __cdecl value_248_by_entry_4b1750(void* a, int b) {
    uint8_t* e = find_entry_56d318_4b17a0(b);
    if (at(e, 4) == b) return at(a, 0x248 + at(e, 0) * 4);
    return at(a, 0x248 + b * 4);
}
RE_HOOK(0x4b1750, value_248_by_entry_4b1750, "56 8b 74 24 0c 56");

// Name bei +0xd8: Index in der Tabelle 0x59647c suchen und den Namen des nächsten Eintrags aus 0x596478 (Feld +4)
// zurückkopieren.
// FUNCTION: STTA 0x4b1700
int __cdecl copy_next_name_d8_4b1700(void* p) {
    char* dst = static_cast<char*>(p) + 0xd8;
    const int idx = index_by_name_59647c_4f0380(dst);
    const char* src = at<const char*>(table_596478_entry(idx + 1), 4);
    while ((*dst++ = *src++) != '\0') {
    }
    return 0;
}
RE_HOOK(0x4b1700, copy_next_name_d8_4b1700, "8b 44 24 04 53 56 57");

// C1M3: Mission anhalten. Mit Bit 0x100 in +0 die Lautstärke nach +0x58 holen und loggen, dann Zustand +0x5c auf 5,
// alter Wert nach +0x60.
// FUNCTION: STTA 0x4b4f10
int __cdecl c1m3_halt_mission_4b4f10(void* p) {
    bt_log(w_str(0x56e9b4));
    if (at<uint32_t>(p, 0) & 0x100) {
        const float t = static_cast<float>(sound_get_volume_4f9dd0());
        at<float>(p, 0x58) = t;
        send_b1e_via_5b7efc_4f9db0();
        bt_log(w_str(0x56e994), static_cast<double>(t));
    }
    const int old = at(p, 0x5c);
    at(p, 0x5c) = 5;
    at(p, 0x60) = old;
    return old;
}
RE_HOOK(0x4b4f10, c1m3_halt_mission_4b4f10, "56 68 b4 e9 56 00");

// Eintrag "MITransport<b>" (Namenstabelle 0x56e9d4) in der Tabelle bei +0x30 zurücksetzen (+0x90 = 0, Bits 0..2 in
// +0x40 löschen), dann Nachricht 0x1c14.
// FUNCTION: STTA 0x4b6620
int __cdecl mitransport_reset_4b6620(void* a, int b) {
    char* e = table_entry_by_name_51bb70(at<uint8_t*>(a, 0x30), re::global<const char*>(0x56e9d4 + b * 4));
    at(e, 0x90) = 0;
    at<uint32_t>(e, 0x40) &= 0xfffffff8;
    return input_dispatch(at(x7_ptr(at(a, 0x74 + b * 4)), 0xcc), 0x1c14, 0, 0);
}
RE_HOOK(0x4b6620, mitransport_reset_4b6620, "56 8b 74 24 0c 57 8b 7c 24 0c");

// Ab Index +0x50 - 1 abwärts den ersten aktiven Eintrag, dessen Bit 1 in +0x94 gleich Feld +4 des Eintrags aus 0x592488
// (Index +0x84) ist.
// FUNCTION: STTA 0x4b0e60
void* __cdecl find_entry_side_down_4b0e60(void* p) {
    void* e = table_592488_entry(at(p, 0x84));
    const int i = at(p, 0x50);
    void* q = find_active_entry_down_4b0d40(i < 0 ? 0 : i - 1);
    while (q && at(e, 4) != static_cast<int>((at<uint32_t>(q, 0x94) >> 1) & 1))
        q = find_active_entry_down_4b0d40(at(q, 0) - 1);
    return q;
}
RE_HOOK(0x4b0e60, find_entry_side_down_4b0e60, "56 8b 74 24 08 57");

// Wie oben aufwärts, ab Index +0x50 + 1 (bei -1 ab 0).
// FUNCTION: STTA 0x4b0d90
void* __cdecl find_entry_side_up_4b0d90(void* p) {
    void* e = table_592488_entry(at(p, 0x84));
    const int i = at(p, 0x50);
    void* q = find_active_entry_up_4b0cf0(i == -1 ? 0 : i + 1);
    while (q && at(e, 4) != static_cast<int>((at<uint32_t>(q, 0x94) >> 1) & 1))
        q = find_active_entry_up_4b0cf0(at(q, 0) + 1);
    return q;
}
RE_HOOK(0x4b0d90, find_entry_side_up_4b0d90, "56 8b 74 24 08 57");

// Zeile in den Tabellen 0x56d288 bis 0x56d300 für das Objekt wählen.
// FUNCTION: STTA 0x4b0ff0
void* __cdecl table_row_for_object_4b0ff0(void* p) {
    if (at(p, 0x50) != -1) return reinterpret_cast<void*>(0x56d300);
    if (at(p, 0x4c) != -1) {
        uint8_t* e = global_5b7b3c_get() + at(p, 0x4c) * 0x9c;
        return reinterpret_cast<void*>(0x56d2b8 + at(e, 0x34) * 24);
    }
    const int r = find_slot_table88_4b1330(p, reinterpret_cast<const int*>(global_5b7b3c_get() + 0x7bb4));
    return reinterpret_cast<void*>(r == -1 ? 0x56d288 : 0x56d2a0);
}
RE_HOOK(0x4b0ff0, table_row_for_object_4b0ff0, "56 8b 74 24 08 83 7e 50 ff");

// 7 Floats ab +0x5c nach out kopieren, dann den Block des Slots (+0x50, sonst +0x4c) addieren. Rückgabe -1, wenn beide
// -1 sind.
// FUNCTION: STTA 0x4b1470
int __cdecl add_slot_block_4b1470(void* a, float* out) {
    for (int i = 0; i < 7; ++i) at<uint32_t>(out, i * 4) = at<uint32_t>(a, 0x5c + i * 4);
    if (at(a, 0x4c) == -1 && at(a, 0x50) == -1) return -1;
    const int idx = at(a, 0x50) == -1 ? at(a, 0x4c) : at(a, 0x50);
    float local[7];
    copy_fields_38_to_block_4b1430(local, global_5b7b3c_get() + idx * 0x9c);
    return reinterpret_cast<int>(floats7_add_4b13e0(out, out, local));
}
RE_HOOK(0x4b1470, add_slot_block_4b1470, "83 ec 1c b9 07 00 00 00");

// Punktzahl aus Verhältnis der besetzten Slots (Tabelle +0x1f4) von b zu a, Summen über 21 Einträge ab c+0xc,
// Schwellentabelle 0x56d3c0.
// FUNCTION: STTA 0x4b18f0
int __cdecl score_rating_4b18f0(void* a, void* b, void* c) {
    const int ca = count_used_table1f4_4b0590(a);
    const float fa = static_cast<float>(ca);
    const int cb = count_used_table1f4_4b0590(b);
    const int base = ratio_scaled_ftol(cb, fa);
    int sum_a = 0, sum_b = 0;
    uint8_t* e = static_cast<uint8_t*>(c) + 0xc;
    for (int i = 0; i < 0x15; ++i, e += 0x20) {
        if (at(b, 0x1f4 + i * 4) != 0) {
            sum_b += at(e, 8);
            sum_a += at(e, 0);
        }
    }
    at(b, 0x15c) += sum_b;
    for (int k = 0; k < 8; ++k) {
        if (sum_b <= re::global<int>(0x56d3c0 + k * 8)) return base + re::global<int>(0x56d3c4 + k * 8) + sum_a * 2;
    }
    return base + sum_a * 2;
}
RE_HOOK(0x4b18f0, score_rating_4b18f0, "51 8b 44 24 08 53 55 56 57");

// Alle Einheiten (Typ +0x1c == 0x22) der Liste "Computer" mit Antwort 2 auf 0x34e in die Tabelle +0x22c (höchstens 4,
// Anzahl +0x23c) eintragen und loggen.
// FUNCTION: STTA 0x4bd080
int __cdecl computer_collect_bugholes_4bd080(void* p) {
    const int l = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);
    void* head = static_cast<uint8_t*>(x7_ptr(l)) + 0xc;
    at(p, 0x23c) = 0;
    for (void* n = list_first(head); n; n = list_next(head, n)) {
        if (at(n, 0x1c) == 0x22 && input_dispatch(at(n, 0xcc), 0x34e, 0, 0) == 2 && at<uint32_t>(p, 0x23c) < 4) {
            at(p, 0x22c + at(p, 0x23c) * 4) = at(n, 0x10);
            const int idx = ++at(p, 0x23c);
            bt_log(w_str(0x570f38), idx, at(p, 0x228 + idx * 4));
        }
    }
    return 0;
}
RE_HOOK(0x4bd080, computer_collect_bugholes_4bd080, "53 56 57 6a 00 68 7c 10 56 00");

// Regelprüfung gegen die Tabelle 0x56cffc (Zeile +0x54, 0x48 Byte): 1, wenn ein Eintrag zu b passt, 0, wenn zusätzlich
// der Zustand b+0x34 zu Modus c passt, -1 ohne Treffer.
// FUNCTION: STTA 0x4b0f30
int __cdecl slot_rule_check_4b0f30(void* a, int* b, int c) {
    int r = -1;
    if (at(a, 0x50) != -1) return r;
    const int* t = &re::global<int>(0x56cffc + at(a, 0x54) * 0x48);
    for (int i = 0; i < 0x12; ++i) {
        if (t[i] == -1) return r;
        if (t[i] != b[0]) continue;
        const int side = static_cast<int>((at<uint32_t>(b, 0x94) >> 1) & 1);
        if (at(table_592488_entry(at(a, 0x84)), 4) != side) continue;
        r = 1;
        const int v = at(b, 0x34);
        bool hit = false;
        if (c == 0)
            hit = v == 2;
        else if (c == 1)
            hit = v == 1 || v == 2;
        else if (c == 2)
            hit = v == 0 || v == 1 || v == 2;
        if (hit) r = 0;
    }
    return r;
}
RE_HOOK(0x4b0f30, slot_rule_check_4b0f30, "51 8b 4c 24 08 53 83 cb ff");

// Viermal Nachricht 0x113 mit einem Anfrageblock (Typ 0x4f, Computer-Liste) senden und das Feld +0x10 der Antworten
// nach +0x12c.. schreiben.
// FUNCTION: STTA 0x4b4a20
int __cdecl computer_fetch_4_113_4b4a20(void* p) {
    uint8_t* l = static_cast<uint8_t*>(x7_ptr(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0)));
    int req[16] = {};
    req[0] = 0x4f;
    req[1] = at(l, 8);
    req[8] = reinterpret_cast<int>(l) + 0xc;
    req[10] = 1;
    req[11] = 0x3f800000;
    int r = 0;
    for (int i = 0; i < 4; ++i) {
        r = at(x7_ptr(dispatch_113_49ade0(reinterpret_cast<int>(req), 0)), 0x10);
        at(p, 0x12c + i * 4) = r;
    }
    return r;
}
RE_HOOK(0x4b4a20, computer_fetch_4_113_4b4a20, "83 ec 40 56 57 6a 00 68 7c 10 56 00");

// Objekt +0x218: Nachrichten 0x225 (0), 0x228 (1), 0x11f, dann 0x24b mit Position a + b * Konstante 0x55c344.
// FUNCTION: STTA 0x4bd780
int __cdecl send_target_sequence_4bd780(void* p, float* a, float* b) {
    const int obj = at(p, 0x218);
    if (!obj) return 0;
    void* o = x7_ptr(obj);
    input_dispatch(at(o, 0xcc), 0x225, 0, 0);
    input_dispatch(at(o, 0xcc), 0x228, 1, 0);
    input_dispatch(global_5b7ec4_get(), 0x11f, obj, 0);
    float v[3];
    scaled_offset_vec3_55c344(v, a, b);
    return input_dispatch(at(o, 0xcc), 0x24b, reinterpret_cast<int>(v), reinterpret_cast<int>(b));
}
RE_HOOK(0x4bd780, send_target_sequence_4bd780, "83 ec 0c 56 8b 74 24 14");

// ---- Paket w9_2 (bis 300 Byte)
// ----------------------------------------------------------------------------------------
namespace {
auto* const last_not_minus1_of3_at48_4aea90 = re::orig<int __cdecl(int)>(0x4aea90);
auto* const unit_type_entry = re::orig<int __cdecl(int)>(0x49b770);
auto* const unit_type_flags_and_49b780 = re::orig<int __cdecl(int, int)>(0x49b780);
auto* const highest_bit = re::orig<int __cdecl(uint32_t)>(0x49b7b0);
auto* const entry1c_field14_52b5b0 = re::orig<int __cdecl(uint8_t*, int)>(0x52b5b0);
auto* const list_entry_add_4f9b40 = re::orig<int __cdecl(int*, int, int, uint32_t, int, int)>(0x4f9b40);
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);

// Eintrag idx der Tabelle 0x869f3c belegen (Rückruf fn, Größe size, Wörter 5 bis 7 aus g5 bis g7). 1 bei Erfolg, sonst
// 0.
int table_register(int idx, int fn, int size, int g5 = 0, int g6 = 0, int g7 = 0) {
    return table_entry_set_537960(idx, fn, 4, size, 0, g5, g6, g7, 0, 0, 0, 0, 0) != 0;
}
}  // namespace

// FUNCTION: STTA 0x4b0490
int __cdecl unit_type_set_fields90_94_4b0490(void* p) {
    uint8_t* e = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(
        static_cast<uint32_t>(unit_type_entry(last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(p))))));
    at(p, 0x90) = at(e, 0x18);
    at(p, 0x94) = at(e, 0x1c);
    return reinterpret_cast<int>(e);
}
RE_HOOK(0x4b0490, unit_type_set_fields90_94_4b0490, "56 8b 74 24 08 56 e8 f5 e5 ff ff 50");

// 1, wenn key der Eintrag aus 0x56d318 ist (Feld +4, wenn Wert +0x248 gleich 1, sonst Feld +0).
// FUNCTION: STTA 0x4b17e0
int __cdecl entry_56d318_matches_4b17e0(void* obj, int key) {
    uint8_t* e = find_entry_56d318_4b17a0(key);
    if (!e) return 0;
    if (value_248_by_entry_4b1750(obj, key) == 1) return key == at(e, 4);
    return key == at(e, 0);
}
RE_HOOK(0x4b17e0, entry_56d318_matches_4b17e0, "56 8b 74 24 0c 57 56 e8 b4 ff ff ff");

// FUNCTION: STTA 0x4b19d0
int __cdecl table_register_9_4b19d0() {
    return table_register(9, 0x4b1a30, 0x2a8);
}
RE_HOOK(0x4b19d0, table_register_9_4b19d0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4b2f80
int __cdecl table_register_10_4b2f80() {
    return table_register(10, 0x4b2fe0, 0x170);
}
RE_HOOK(0x4b2f80, table_register_10_4b2f80, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4b5400
int __cdecl table_register_11_4b5400() {
    return table_register(11, 0x4b5460, 0xf4);
}
RE_HOOK(0x4b5400, table_register_11_4b5400, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4b6cc0
int __cdecl table_register_12_4b6cc0() {
    return table_register(12, 0x4b6d20, 0x12c);
}
RE_HOOK(0x4b6cc0, table_register_12_4b6cc0, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4b8290
int __cdecl table_register_20_4b8290() {
    return table_register(20, 0x4b82f0, 0x148);
}
RE_HOOK(0x4b8290, table_register_20_4b8290, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4bae50
int __cdecl table_register_17_4bae50() {
    return table_register(17, 0x4baeb0, 0x434);
}
RE_HOOK(0x4bae50, table_register_17_4bae50, "83 ec 34 56 57 83 ec 34 33 c0");

// FUNCTION: STTA 0x4bdba0
int __cdecl table_register_19_4bdba0() {
    return table_register(19, 0x4bdc00, 0x164);
}
RE_HOOK(0x4bdba0, table_register_19_4bdba0, "83 ec 34 56 57 83 ec 34 33 c0");

// Wie oben, zusätzlich Wörter 5 bis 7 aus den Globals 0x571648 bis 0x571650.
// FUNCTION: STTA 0x4bff30
int __cdecl table_register_21_4bff30() {
    const int g5 = re::global<int>(0x571648);
    const int g6 = re::global<int>(0x57164c);
    const uint8_t g7 = re::global<uint8_t>(0x571650);
    return table_register(21, 0x4bffa0, 0x3bc, g5, g6, g7);
}
RE_HOOK(0x4bff30, table_register_21_4bff30, "83 ec 34 8b 0d 4c 16 57 00");

// Wert aus der Zeile des Objekts, Index = höchstes Bit der gemeinsamen Typ-Flags; 0 bei Feld +0x88 == -1.
// FUNCTION: STTA 0x4b1100
int __cdecl row_value_by_type_bit_4b1100(void* p) {
    uint8_t* row = static_cast<uint8_t*>(table_row_for_object_4b0ff0(p));
    int r = 0;
    const int idx = at(p, 0x88);
    if (idx != -1) {
        uint8_t* g = global_5b7b3c_get();
        const int flags =
            unit_type_flags_and_49b780(last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(p)), at(g, idx * 0x9c));
        r = at(row, highest_bit(static_cast<uint32_t>(flags)) * 4 + 4);
    }
    return r;
}
RE_HOOK(0x4b1100, row_value_by_type_bit_4b1100, "56 8b 74 24 08 57 56 e8 e4 fe ff ff");

// Eintrag aufwärts weitersuchen, solange der Prüfer a den Eintrag (Feld 0) verwirft; Index +0x50 wird danach
// zurückgesetzt.
// FUNCTION: STTA 0x4b0df0
void* __cdecl find_entry_side_up_accepted_4b0df0(uint8_t* a, void* p) {
    const int saved = at(p, 0x50);
    if (saved == -1) return p;
    void* e = find_entry_side_up_4b0d90(p);
    while (e && entry1c_field14_52b5b0(a, at(e, 0)) != 0) {
        at(p, 0x50) = at(p, 0x50) + 1;
        e = find_entry_side_up_4b0d90(p);
    }
    at(p, 0x50) = saved;
    return e;
}
RE_HOOK(0x4b0df0, find_entry_side_up_accepted_4b0df0, "55 56 57 8b 7c 24 14 8b 6f 50");

// Wie find_entry_side_up_accepted_4b0df0, abwärts.
// FUNCTION: STTA 0x4b0ec0
void* __cdecl find_entry_side_down_accepted_4b0ec0(uint8_t* a, void* p) {
    const int saved = at(p, 0x50);
    if (saved == -1) return p;
    void* e = find_entry_side_down_4b0e60(p);
    while (e && entry1c_field14_52b5b0(a, at(e, 0)) != 0) {
        at(p, 0x50) = at(p, 0x50) - 1;
        e = find_entry_side_down_4b0e60(p);
    }
    at(p, 0x50) = saved;
    return e;
}
RE_HOOK(0x4b0ec0, find_entry_side_down_accepted_4b0ec0, "55 56 57 8b 7c 24 14 8b 6f 50");

// Wert +0x248 des Eintrags noch 0 und passend: Betrag (+8) von +0x158 abziehen, Wert +0x248 auf 1.
// FUNCTION: STTA 0x4b1880
int __cdecl entry_56d318_take_4b1880(void* obj, int key) {
    uint8_t* e = find_entry_56d318_4b17a0(key);
    if (!e) return 0;
    if (value_248_by_entry_4b1750(obj, key) != 0) return 0;
    if (table_entry_match_4b1830(obj, key) != 1) return 0;
    at(obj, 0x158) = at(obj, 0x158) - at(e, 8);
    at(obj, 0x248 + key * 4) = 1;
    return 1;
}
RE_HOOK(0x4b1880, entry_56d318_take_4b1880, "53 56 57 8b 7c 24 14 57");

// Index des "besten" nicht leeren Slots (+0x164) im Bereich start bis start + count (count < 0: bis count).
// FUNCTION: STTA 0x4b06f0
int __cdecl best_slot_range_4b06f0(void* p, int start, int count) {
    int end = count;
    if (count >= 0) end = count + start;
    int best = -1;
    for (int i = start; i < end; ++i) {
        void* cur = at<void*>(p, 0x164 + i * 4);
        if (!cur) continue;
        if (best != -1 && pick_entry_4b0660(cur, at<void*>(p, 0x164 + best * 4)) != cur) continue;
        best = i;
    }
    return best;
}
RE_HOOK(0x4b06f0, best_slot_range_4b06f0, "8b 44 24 0c 53 57 8b 7c 24 10 85 c0");

// Wie best_slot_range_4b06f0, Ende bei count < 0 der Slot 0x39; ein Slot ersetzt den besten nur, wenn dieser gewinnt.
// FUNCTION: STTA 0x4b0760
int __cdecl best_slot_range_to39_4b0760(void* p, int start, int count) {
    int end = 0x39;
    if (count >= 0) end = count + start;
    int best = -1;
    for (int i = start; i < end; ++i) {
        void* cur = at<void*>(p, 0x164 + i * 4);
        if (!cur) continue;
        if (best != -1) {
            void* b = at<void*>(p, 0x164 + best * 4);
            if (pick_entry_4b0660(cur, b) != b) continue;
        }
        best = i;
    }
    return best;
}
RE_HOOK(0x4b0760, best_slot_range_to39_4b0760, "8b 44 24 0c 53 57 8b 7c 24 10 85 c0");

// Zählt die belegten der 21 Slots ab +0x1f4, deren Typ gleich b ist (bei c == 1 auch b +/- 1, je nach Bit 2 in +0x94
// der Zeile b).
// FUNCTION: STTA 0x4b05d0
int __cdecl count_slots_of_type_4b05d0(void* a, int b, int c) {
    int other = b;
    if (c == 1) {
        uint8_t* g = global_5b7b3c_get();
        other = (at<uint8_t>(g, b * 0x9c + 0x94) & 2) ? b - 1 : b + 1;
    }
    int n = 0;
    for (int i = 0; i < 0x15; ++i) {
        const int v = at(a, 0x1f4 + i * 4);
        if (v == 0) continue;
        const int t = last_not_minus1_of3_at48_4aea90(v);
        if (t == b || t == other) ++n;
    }
    return n;
}
RE_HOOK(0x4b05d0, count_slots_of_type_4b05d0, "8b 44 24 0c 53 55 56 83 f8 01 57");

// Zeiger-Slots ab +0x68 auf -1, Liste anlegen (+0x80), je Eintrag (Anzahl +0x104) einen Listeneintrag aus der Nachricht
// 0x11a.
// FUNCTION: STTA 0x4b4330
uint32_t __cdecl list_slots_init_4b4330(void* p) {
    for (int i = 0; i < 7; ++i) at(p, 0x68 + i * 4) = -1;
    at(p, 0x80) = list_entry_add_4f9b40(reinterpret_cast<int*>(0x56df58), 0, 0x11, 0x400, 0xffff0000, 1);
    uint32_t count = at<uint32_t>(p, 0x104);
    for (uint32_t i = 0; i < count; ++i) {
        const int m = send_11a_49ad60(at(p, 0x10c + i * 4));
        if (m != 0)
            at(p, 0x68 + i * 4) = list_entry_add_4f9b40(reinterpret_cast<int*>(m + 0x20), 0, 0xe, 0x400, 0xffffff00, 0);
        count = at<uint32_t>(p, 0x104);
    }
    return count;
}
RE_HOOK(0x4b4330, list_slots_init_4b4330, "53 8b 5c 24 08 56 57 6a 01 8d 73 68");

// Prüft die Zeile des Objekts: -1 (nicht anwendbar), 0, 1 oder 2 (Wert in der Zeile größer als Feld 0).
// FUNCTION: STTA 0x4b1050
int __cdecl row_check_4b1050(void* obj, void* e) {
    const uint32_t f = at<uint32_t>(e, 0x94);
    if ((f & 9) != 9) return -1;
    if ((f & 0x10) && at(obj, 0x50) == -1) return -1;
    const int flags = unit_type_flags_and_49b780(last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(obj)), at(e, 0));
    if (flags == 0) return -1;
    const int bit = highest_bit(static_cast<uint32_t>(flags));
    uint8_t* row = static_cast<uint8_t*>(table_row_for_object_4b0ff0(obj));
    const int v = at(row, bit * 4 + 4);
    if (v == 0) return -1;
    if (v > at(row, 0)) return 2;
    if (table_58cd38_get4(3) == 1) return 0;
    if (table_58cd38_get4(3) != 0) return 0;
    return at(at<int*>(obj, 0x58), 0) < at(e, 0x1c);
}
RE_HOOK(0x4b1050, row_check_4b1050, "53 55 8b 6c 24 10 83 cb ff 56");

// Effekt (Nachricht 0x1c13, Typ 0x2e2) an Position pos (3 Floats) starten, Handle in die Liste ab +0x3f8 (Zähler
// +0x428).
// FUNCTION: STTA 0x4bda70
int __cdecl spawn_effect_2e2_4bda70(void* obj, const uint32_t* pos) {
    if (!pos) return 0;
    uint32_t b[0x74 / 4] = {};
    float pz;
    std::memcpy(&pz, &pos[2], 4);
    const float z = pz + g_float_55c3ec;
    b[0x00 / 4] = 0x2e2;
    b[0x04 / 4] = pos[0];
    b[0x08 / 4] = pos[1];
    std::memcpy(&b[0x0c / 4], &z, 4);
    b[0x1c / 4] = 0;
    b[0x20 / 4] = 0;
    b[0x24 / 4] = 0x3f800000;
    b[0x28 / 4] = 0x3dcccccd;
    b[0x2c / 4] = 0x41666667;
    b[0x30 / 4] = 0x3ecccccd;
    b[0x34 / 4] = 0x40e00000;
    b[0x38 / 4] = 0x3e99999a;
    b[0x40 / 4] = static_cast<uint32_t>(table_5bb148_int(6));
    b[0x44 / 4] = 0x10;
    b[0x48 / 4] = 0x41400000;
    b[0x4c / 4] = 0x40900000;
    b[0x5c / 4] = 0x3ecccccd;
    b[0x64 / 4] = 0xc0800000;
    b[0x68 / 4] = 0x40800000;
    b[0x6c / 4] = 0x3fb33333;
    const int h = input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(b), 0);
    at(obj, 0x3f8 + at(obj, 0x428) * 4) = h;
    const int n = at(obj, 0x428) + 1;
    at(obj, 0x428) = n;
    return n;
}
RE_HOOK(0x4bda70, spawn_effect_2e2_4bda70, "8b 44 24 08 83 ec 74 85 c0");

// Rauch-Effekt (Mission C1M3) an Position pos starten (Nachricht 0x1c13, Typ 0x2e2) und die Position loggen.
// FUNCTION: STTA 0x4b4910
int __cdecl spawn_smoke_c1m3_4b4910(int unused, const uint32_t* pos) {
    const int t = table_5bb148_int(6);
    if (t == 0) return 0;
    if (!pos) return t;
    float x, y, z;
    std::memcpy(&x, &pos[0], 4);
    std::memcpy(&y, &pos[1], 4);
    std::memcpy(&z, &pos[2], 4);
    bt_log(w_str(0x56e93c), static_cast<double>(x), static_cast<double>(y), static_cast<double>(z));
    uint32_t b[0x74 / 4] = {};
    b[0x00 / 4] = 0x2e2;
    b[0x04 / 4] = pos[0];
    b[0x08 / 4] = pos[1];
    b[0x0c / 4] = pos[2];
    b[0x1c / 4] = 0;
    b[0x20 / 4] = 0;
    b[0x24 / 4] = 0x3f800000;
    b[0x28 / 4] = 0x3dcccccd;
    b[0x2c / 4] = 0x40accccd;
    b[0x30 / 4] = 0x3ecccccd;
    b[0x34 / 4] = 0x3fc00000;
    b[0x38 / 4] = 0x3e99999a;
    b[0x40 / 4] = static_cast<uint32_t>(t);
    b[0x44 / 4] = 0x10;
    b[0x48 / 4] = 0x41c80000;
    b[0x4c / 4] = 0x3fc00000;
    b[0x5c / 4] = 0x3f800000;
    b[0x64 / 4] = 0xc0800000;
    b[0x68 / 4] = 0x40800000;
    b[0x6c / 4] = 0x3f4ccccd;
    return input_dispatch(global_5b7ee4_get(), 0x1c13, reinterpret_cast<int>(b), 0);
}
RE_HOOK(0x4b4910, spawn_smoke_c1m3_4b4910, "83 ec 74 56 57 6a 06 e8 d4 a2 04 00");

// Lädt die Sprites hud/textures/64truck_move.ppm und 64truck_stop.ppm und legt sie als Einträge 0x69bf, 0x69c0 an
// (Felder +0xd8, +0xdc).
// FUNCTION: STTA 0x4b66b0
int __cdecl load_truck_sprites_4b66b0(void* p) {
    typedef int(__cdecl * LoadFn)(void*, const char*, int*, int);
    const int one = 0x3f800000;
    int l[7];
    LoadFn load = at<LoadFn>(at<void*>(at<void*>(display_get(), 0x74), 8), 0x7c);
    load(display_get(), w_str(0x56ed3c), &l[0], 1);
    if (l[0] == 0) {
        bt_log(w_str(0x56ecec), w_str(0x56ed3c));
        return 0;
    }
    l[3] = one;
    l[4] = one;
    l[5] = 0;
    l[6] = 0;
    l[1] = one;
    l[2] = one;
    at<void*>(p, 0xd8) = list_869d20_add_entry_539020(l[0], 0x69bf, &l[5], &l[3], &l[1], &l[1], one);
    load = at<LoadFn>(at<void*>(at<void*>(display_get(), 0x74), 8), 0x7c);
    load(display_get(), w_str(0x56eccc), &l[0], 1);
    if (l[0] == 0) {
        bt_log(w_str(0x56ecec), w_str(0x56eccc));
        return 0;
    }
    at<void*>(p, 0xdc) = list_869d20_add_entry_539020(l[0], 0x69c0, &l[5], &l[3], &l[1], &l[1], one);
    return 1;
}
RE_HOOK(0x4b66b0, load_truck_sprites_4b66b0, "83 ec 1c 56 e8 97 bd f4 ff 8b 40 74");

// ---- Paket w10_4 ----------------------------------------------------------------------------------------------------
namespace {
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, const char*)>(0x488110);
auto* const table_add_entry_4f2a80 = re::orig<int __cdecl(int, int, int)>(0x4f2a80);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<void* __cdecl(uint8_t*, const void*)>(0x54a410);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const bt_fatal = re::orig<void __cdecl(const char*)>(0x531f30);
auto* const fields88_8c_reset_4b1160 = re::orig<void* __cdecl(void*)>(0x4b1160);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
const float& g_float_55c534 = re::global<const float>(0x55c534);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c560 = re::global<const float>(0x55c560);
const float& g_float_55c570 = re::global<const float>(0x55c570);
}  // namespace

// Zustand +0x10 = 2; bei Bit 1 in +0x94 die Flags der Verknüpfung (+0x128) löschen. Rückgabe wie im Original: Ergebnis
// des Aufrufs, sonst b.
// FUNCTION: STTA 0x4b8200
int __cdecl state2_clear_flags_4b8200(int, void* b) {
    at(b, 0x10) = 2;
    if (at<uint8_t>(b, 0x94) & 2) return unit_send_263_clear_flags_4f3a40(at(b, 0x128));
    return static_cast<int>(reinterpret_cast<uintptr_t>(b));
}
RE_HOOK(0x4b8200, state2_clear_flags_4b8200, "8b 44 24 08 b9 02 00 00 00");

// Nur bei mode == 1: den Slot start der Tabelle ab +0x164 mit dem besten Slot (best_slot_range_to39_4b0760) tauschen.
// Rückgabe: mode, bei mode 1 der gefundene Index (oder -1).
// FUNCTION: STTA 0x4b07e0
int __cdecl slot_swap_best_4b07e0(void* p, int start, int count, int mode) {
    if (mode != 1) return mode;
    const int best = best_slot_range_to39_4b0760(p, start, count);
    if (best != -1) {
        const int a = at(p, 0x164 + start * 4);
        const int b = at(p, 0x164 + best * 4);
        at(p, 0x164 + best * 4) = a;
        at(p, 0x164 + start * 4) = b;
    }
    return best;
}
RE_HOOK(0x4b07e0, slot_swap_best_4b07e0, "8b 44 24 10 56 83 f8 01 57");

// Mission C1M3: Rückholzone "RZone" suchen, in +0x16c merken, eintragen und ihre Position (+0x10 bis +0x18) nach +0x3c
// bis +0x44 kopieren.
// FUNCTION: STTA 0x4b4410
int __cdecl c1m3_set_retrieval_zone_4b4410(void* a) {
    bt_log(w_str(0x56e870));
    const int z = foreach_result_488110(g_node_5d20fc, w_str(0x56ddcc));
    at(a, 0x16c) = z;
    const int r = table_add_entry_4f2a80(z, 1, 0);
    void* zp = x7_ptr(z);
    at<float>(a, 0x3c) = at<float>(zp, 0x10);
    at<float>(a, 0x40) = at<float>(zp, 0x14);
    at<float>(a, 0x44) = at<float>(zp, 0x18);
    return r;
}
RE_HOOK(0x4b4410, c1m3_set_retrieval_zone_4b4410, "56 57 68 70 e8 56 00");

// Wie 4b4410 für Mission C2M6: Zone in +0x144, Position nach +0x7c bis +0x84.
// FUNCTION: STTA 0x4b9ec0
int __cdecl c2m6_set_retrieval_zone_4b9ec0(void* a) {
    bt_log(w_str(0x570208));
    const int z = foreach_result_488110(g_node_5d20fc, w_str(0x56ddcc));
    at(a, 0x144) = z;
    const int r = table_add_entry_4f2a80(z, 1, 0);
    void* zp = x7_ptr(z);
    at<float>(a, 0x7c) = at<float>(zp, 0x10);
    at<float>(a, 0x80) = at<float>(zp, 0x14);
    at<float>(a, 0x84) = at<float>(zp, 0x18);
    return r;
}
RE_HOOK(0x4b9ec0, c2m6_set_retrieval_zone_4b9ec0, "56 57 68 08 02 57 00");

// Flag 0x80 (nur mit Flag 0x10) und Flag 0x100 in +0x12c löschen und je das Handle (+0xdc bzw. +0x160) mit 0x4f3a40
// bedienen. Rückgabe: Ergebnis des zweiten Aufrufs, sonst der Flagwert.
// FUNCTION: STTA 0x4bfee0
int __cdecl linked_flags_clear_4bfee0(int, void* b) {
    uint32_t f = at<uint32_t>(b, 0x12c);
    if ((f & 0x10) && (f & 0x80)) {
        at<uint32_t>(b, 0x12c) = f & ~0x80u;
        unit_send_263_clear_flags_4f3a40(at(b, 0xdc));
    }
    f = at<uint32_t>(b, 0x12c);
    if (f & 0x100) {
        at<uint32_t>(b, 0x12c) = f & ~0x100u;
        return unit_send_263_clear_flags_4f3a40(at(b, 0x160));
    }
    return static_cast<int>(f);
}
RE_HOOK(0x4bfee0, linked_flags_clear_4bfee0, "56 8b 74 24 0c 8b 86 2c 01 00 00");

// Mission C2M6: Brücke name loggen ("enabled"/"disabled" nach mode == 1) und für die Gegenstellen des Knotens name den
// Rückruf 0x4d3340 mit Zeiger auf mode ausführen. Ohne Name 0 (das Original lässt EAX unverändert).
// FUNCTION: STTA 0x4ba1a0
int __cdecl c2m6_bridge_links_4ba1a0(const char* name, int mode) {
    if (!name) return 0;
    bt_log(w_str(0x5702fc), name, mode == 1 ? w_str(0x570324) : w_str(0x570318));
    const int n = foreach_result_488110(g_node_5d20fc, name);
    return list_foreach_others_48d950(g_node_5d20fc, x7_ptr(n), reinterpret_cast<void*>(0x4d3340),
                                      static_cast<int>(reinterpret_cast<uintptr_t>(&mode)));
}
RE_HOOK(0x4ba1a0, c2m6_bridge_links_4ba1a0, "56 8b 74 24 08 85 f6 74 45");

// Feld +0x14 der Zeile des Objekts, wenn die Zeile des Eintrags +0x88 passt (row_check_4b1050 == 0), sonst 0.
// FUNCTION: STTA 0x4b12d0
int __cdecl row_field14_4b12d0(void* obj) {
    const int i = at(obj, 0x88);
    if (i == -1) return 0;
    uint8_t* e = global_5b7b3c_get() + i * 0x9c;
    int r = 0;
    if (row_check_4b1050(obj, e) == 0) {
        unit_type_flags_and_49b780(last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(obj)), at(e, 0));
        r = at(table_row_for_object_4b0ff0(obj), 0x14);
    }
    return r;
}
RE_HOOK(0x4b12d0, row_field14_4b12d0, "56 57 8b 7c 24 0c 8b b7 88 00 00 00");

// 1, solange der Zeilenwert des höchsten gemeinsamen Typbits kleiner als der Wert in Feld 0 der Zeile ist (oder ohne
// Zeile), sonst 0.
// FUNCTION: STTA 0x4b1250
int __cdecl row_below_limit_4b1250(void* obj) {
    const int i = at(obj, 0x88);
    if (i == -1) return 1;
    uint8_t* e = global_5b7b3c_get() + i * 0x9c;
    int r = 1;
    if (row_check_4b1050(obj, e) == 0) {
        const int flags =
            unit_type_flags_and_49b780(last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(obj)), at(e, 0));
        void* row = table_row_for_object_4b0ff0(obj);
        const int bit = highest_bit(static_cast<uint32_t>(flags));
        if (at(row, bit * 4 + 4) >= at(row, 0)) r = 0;
    }
    return r;
}
RE_HOOK(0x4b1250, row_below_limit_4b1250, "56 8b 74 24 08 57 8b be 88 00 00 00");

// +0xc0 und +0xc4 auf -1, dann je einen Listeneintrag an den Knoten 0x56dd68 (Typ 0x11, Farbe 0xffff0000) und 0x56fc4c
// (Typ 0xf, Farbe 0xffffa800) anlegen. Rückgabe: der zweite Eintrag.
// FUNCTION: STTA 0x4b9e40
int __cdecl list_entries_c0_c4_4b9e40(void* a) {
    at(a, 0xc0) = -1;
    at(a, 0xc4) = -1;
    int n = foreach_result_488110(g_node_5d20fc, w_str(0x56dd68));
    at(a, 0xc0) = list_entry_add_4f9b40(reinterpret_cast<int*>(static_cast<uintptr_t>(n) + 0x10), 0, 0x11, 0x400,
                                        static_cast<int>(0xffff0000u), 0);
    n = foreach_result_488110(g_node_5d20fc, w_str(0x56fc4c));
    const int r = list_entry_add_4f9b40(reinterpret_cast<int*>(static_cast<uintptr_t>(n) + 0x10), 0, 0xf, 0x400,
                                        static_cast<int>(0xffffa800u), 0);
    at(a, 0xc4) = r;
    return r;
}
RE_HOOK(0x4b9e40, list_entries_c0_c4_4b9e40, "56 57 8b 7c 24 0c 83 c8 ff");

// 1, wenn die Ziele +0xe8 und +0xf0 (über 0x49ad60) beide höchstens g_float_55c534 (Abstand zum Quadrat) vom Knoten
// 0x56fc4c entfernt sind.
// FUNCTION: STTA 0x4ba690
int __cdecl zone_targets_near_4ba690(void* a) {
    uint8_t* z = static_cast<uint8_t*>(x7_ptr(foreach_result_488110(g_node_5d20fc, w_str(0x56fc4c))));
    uint8_t* t = static_cast<uint8_t*>(x7_ptr(send_11a_49ad60(at(a, 0xe8))));
    if (!t) return 0;
    if (vec3_dist_sq_53c960(reinterpret_cast<const float*>(z + 0x10), reinterpret_cast<const float*>(t + 0x20)) >
        g_float_55c534)
        return 0;
    t = static_cast<uint8_t*>(x7_ptr(send_11a_49ad60(at(a, 0xf0))));
    if (!t) return 0;
    if (vec3_dist_sq_53c960(reinterpret_cast<const float*>(z + 0x10), reinterpret_cast<const float*>(t + 0x20)) >
        g_float_55c534)
        return 0;
    return 1;
}
RE_HOOK(0x4ba690, zone_targets_near_4ba690, "a1 fc 20 5d 00 56 57 68 4c fc 56 00");

// Mission C2M6: Nachricht 0x12b mit Rückruf 0x4b9cb0 senden, die Weltobjekte (Liste global_5b7f14 +0xe4) loggen und bei
// den Objekten c2m8BridgeBroke08/05/01 das Bit 4 in +0x20 setzen. Rückgabe: letztes gefundenes Objekt (oder 0).
// FUNCTION: STTA 0x4b9be0
int __cdecl c2m6_find_special_units_4b9be0(int a) {
    bt_log(w_str(0x570178));
    input_dispatch(global_5b7ec4_get(), 0x12b, 0x4b9cb0, a);
    bt_log(w_str(0x570154));
    void* head = static_cast<uint8_t*>(x7_ptr(global_5b7f14_get())) + 0xe4;
    for (void* n = list_first(head); n; n = list_next(head, n))
        bt_log(w_str(0x57011c), static_cast<uint8_t*>(n) + 8, static_cast<uint8_t*>(n) + 0x1c);
    static const uint32_t keys[3] = {0x570108, 0x5700f4, 0x5700e0};
    void* p = nullptr;
    for (const uint32_t k : keys) {
        p = tree_find_by_key_field_ec_54a410(static_cast<uint8_t*>(x7_ptr(global_5b7f14_get())), w_str(k));
        if (p) at<uint32_t>(p, 0x20) |= 4;
    }
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
RE_HOOK(0x4b9be0, c2m6_find_special_units_4b9be0, "56 57 68 78 01 57 00");

// Wert idx der Zeile eintragen: Ist die Zeilenzahl für das höchste Typbit 1, Feld +0x88+idx*4 setzen (vorher bei
// Zeilenwert > 1 0x4b1160); bei 2 Feld +0x88 und +0x8c (je nach Zeilenfeld +0x14 == 1 gleich oder -1), sonst "Too many
// slots" melden. Rückgabe 1, bei 2 Zeilen 0.
// FUNCTION: STTA 0x4b1180
int __cdecl row_slot_set_4b1180(void* obj, const int* e, int idx) {
    if (row_check_4b1050(obj, const_cast<int*>(e)) != 0) return 1;
    const int flags = unit_type_flags_and_49b780(last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(obj)), *e);
    void* row = table_row_for_object_4b0ff0(obj);
    const int v = at(row, highest_bit(static_cast<uint32_t>(flags)) * 4 + 4);
    if (v == 1) {
        if (row_value_by_type_bit_4b1100(obj) > 1) fields88_8c_reset_4b1160(obj);
        at(obj, 0x88 + idx * 4) = *e;
        return 1;
    }
    if (v != 2) {
        bt_fatal(w_str(0x56dcb8));
        return 1;
    }
    at(obj, 0x88) = *e;
    at(obj, 0x8c) = at(row, 0x14) == 1 ? *e : -1;
    return 0;
}
RE_HOOK(0x4b1180, row_slot_set_4b1180, "53 56 8b 74 24 0c 57 8b 7c 24 14");

// Mission C2M6: die Ziele +0xe8, +0xec, +0xf0 (Major Bishop, Commander Chavez, Lt. Kursov) wiederbeleben, wenn
// Nachricht 0x21c an das Objekt (+0xcc) 1 liefert (loggen, Flags löschen); danach +0x8c = +0x90 und +0xac = +0xb0.
// Rückgabe +0x90.
// FUNCTION: STTA 0x4ba930
int __cdecl c2m6_resurrect_targets_4ba930(int, void* b) {
    static const struct {
        int off;
        uint32_t fmt;
    } t[3] = {{0xe8, 0x570428}, {0xec, 0x5703f4}, {0xf0, 0x5703c8}};
    for (const auto& e : t) {
        void* u = x7_ptr(send_11a_49ad60(at(b, e.off)));
        if (!u) continue;
        if (input_dispatch(at(u, 0xcc), 0x21c, 0, 0) == 1) {
            bt_log(w_str(e.fmt), at(u, 0x10));
            unit_send_263_clear_flags_4f3a40(at(b, e.off));
        }
    }
    at(b, 0x8c) = at(b, 0x90);
    at(b, 0xac) = at(b, 0xb0);
    return at(b, 0x90);
}
RE_HOOK(0x4ba930, c2m6_resurrect_targets_4ba930, "56 57 8b 7c 24 10 8b 87 e8 00 00 00");

// Mission C2M6: Zeitzähler +0xa4 um die Bildzeit erhöhen; ab den Schwellen 0x55c358, 0x55c560 und 0x55c570 nacheinander
// die Stufen 2, 4 und 8 in +4 setzen und den Zielen +0xe8, +0xec, +0xf0 Nachrichten (0x266, bei +0xec auch 0x228 und
// 0x225) schicken. Rückgabe: im Original je nach Pfad unterschiedlich (EAX nicht belegt), hier keine.
// FUNCTION: STTA 0x4bad10
void __cdecl c2m6_timer_stages_4bad10(void* a) {
    const double t = static_cast<double>(frame_seconds_get()) + static_cast<double>(at<float>(a, 0xa4));
    at<float>(a, 0xa4) = static_cast<float>(t);
    uint32_t f = at<uint32_t>(a, 4);
    if (!(f & 2) && t > g_float_55c358) {
        at<uint32_t>(a, 4) = f | 2;
        const int h = send_11a_49ad60(at(a, 0xe8));
        if (h) input_dispatch(at(x7_ptr(h), 0xcc), 0x266, 0x56f390, 0);
    }
    f = at<uint32_t>(a, 4);
    if (!(f & 4) && (f & 2) && at<float>(a, 0xa4) > g_float_55c560) {
        at<uint32_t>(a, 4) = f | 4;
        const int h = send_11a_49ad60(at(a, 0xec));
        if (h) {
            void* u = x7_ptr(h);
            input_dispatch(at(u, 0xcc), 0x228, 1, 0);
            input_dispatch(at(u, 0xcc), 0x225, 0, 0);
            input_dispatch(at(u, 0xcc), 0x266, 0x56f3a0, 0);
        }
    }
    f = at<uint32_t>(a, 4);
    if (!(f & 8) && (f & 4) && at<float>(a, 0xa4) > g_float_55c570) {
        at<uint32_t>(a, 4) = f | 8;
        const int h = send_11a_49ad60(at(a, 0xf0));
        if (h) input_dispatch(at(x7_ptr(h), 0xcc), 0x266, 0x56f3b0, 0);
    }
}
RE_HOOK(0x4bad10, c2m6_timer_stages_4bad10, "56 8b 74 24 08 e8 e6 91 07 00");

// Für die Knoten DGATE1 und DGATE2 (Namen im 0x100-Raster ab 0x570a10) den Rückruf 0x4d4c70 auf die Gegenstellen
// anwenden. Rückgabe: Ergebnis des letzten Aufrufs.
// FUNCTION: STTA 0x4bcc90
int __cdecl dgate_foreach_cb4d4c70_4bcc90() {
    int r = 0;
    for (uint32_t s = 0x570a10; s < 0x570c10; s += 0x100) {
        const int n = foreach_result_488110(g_node_5d20fc, w_str(s));
        r = list_foreach_others_48d950(g_node_5d20fc, x7_ptr(n), reinterpret_cast<void*>(0x4d4c70), 0);
    }
    return r;
}
RE_HOOK(0x4bcc90, dgate_foreach_cb4d4c70_4bcc90, "56 be 10 0a 57 00 a1 fc 20 5d 00");

// Wie dgate_foreach_cb4d4c70_4bcc90 mit Rückruf 0x4d4c10.
// FUNCTION: STTA 0x4bccd0
int __cdecl dgate_foreach_cb4d4c10_4bccd0() {
    int r = 0;
    for (uint32_t s = 0x570a10; s < 0x570c10; s += 0x100) {
        const int n = foreach_result_488110(g_node_5d20fc, w_str(s));
        r = list_foreach_others_48d950(g_node_5d20fc, x7_ptr(n), reinterpret_cast<void*>(0x4d4c10), 0);
    }
    return r;
}
RE_HOOK(0x4bccd0, dgate_foreach_cb4d4c10_4bccd0, "56 be 10 0a 57 00 a1 fc 20 5d 00");

// ---- Paket w11_10 ---------------------------------------------------------------------------------------------------
namespace {
auto* const list_remove_by_key_494b10 = re::orig<int __cdecl(int)>(0x494b10);
auto* const light_entry_add_53ed30 =
    re::orig<uint8_t* __cdecl(uint8_t*, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
}  // namespace

// Tabelle ab p+0x84 (6 Paare zu je 8 Byte, Schlüssel im zweiten Feld +0x88): das Paar mit Schlüssel key suchen, das
// Objekt aus dem ersten Feld entfernen (0x494b10) und das Paar auf -1 / 0 setzen. Rückgabe wie EAX: Ergebnis von
// 0x494b10, ohne Treffer der Zeiger hinter der Tabelle (p+0xb8).
// FUNCTION: STTA 0x4b43c0
int __cdecl slot_clear_by_key_4b43c0(void* p, int key) {
    for (int i = 0; i < 6; ++i) {
        if (at(p, 0x88 + i * 8) == key) {
            const int r = list_remove_by_key_494b10(at(p, 0x84 + i * 8));
            at(p, 0x84 + i * 8) = -1;
            at(p, 0x88 + i * 8) = 0;
            return r;
        }
    }
    return static_cast<int>(reinterpret_cast<uintptr_t>(static_cast<uint8_t*>(p) + 0x88 + 6 * 8));
}
RE_HOOK(0x4b43c0, slot_clear_by_key_4b43c0, "8b 4c 24 08 56 57 8b 7c 24 0c");

// Nachricht 0x1c13 mit Position pos (3 Werte) und Wert a an das Objekt send_11a(obj+0x12c+idx*4)+0xcc; bei flag == 1
// zusätzlich einen Lichteintrag (0x53ed30, Farbe 0xfff0670e) mit Radius a * b auf global_5b7f14 anlegen und in
// obj+0x13c+idx*4 (Eintrag) und +0x14c+idx*4 (a * b) merken.
// FUNCTION: STTA 0x4b4ae0
void __cdecl send_1c13_light_4b4ae0(void* obj, int idx, const int* pos, float a, int flag, float b) {
    const int r = send_11a_49ad60(at(obj, 0x12c + idx * 4));
    if (!r) return;
    void* rp = reinterpret_cast<void*>(r);
    int msg[10] = {};
    msg[0] = pos[0];
    msg[1] = pos[1];
    msg[2] = pos[2];
    std::memcpy(&msg[3], &a, sizeof a);
    msg[4] = static_cast<int>(0xbf800000);
    input_dispatch(at(rp, 0xcc), 0x1c13, reinterpret_cast<int>(msg), 0);
    if (flag == 1) {
        const float radius = a * b;
        uint8_t* e = light_entry_add_53ed30(reinterpret_cast<uint8_t*>(global_5b7f14_get()),
                                            reinterpret_cast<const uint32_t*>(pos), radius, 0xfff0670e, 1, 0);
        at<uint8_t*>(obj, 0x13c + idx * 4) = e;
        at<float>(obj, 0x14c + idx * 4) = radius;
    }
}
RE_HOOK(0x4b4ae0, send_1c13_light_4b4ae0, "83 ec 28 53 8b 5c 24 34 56 8b 74 24 34");

// ---- Paket w13_5 ----------------------------------------------------------------------------------------------------
namespace {
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const strncat_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54e8d0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const grid_visit_cells_4a6e40 =
    re::orig<int __cdecl(int(__cdecl*)(int, int, int), int, void*, int, const float*, float, uint32_t, uint32_t)>(
        0x4a6e40);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(uint32_t, const int*, const int*, const int*, int)>(0x4948e0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument und Ergebnis über ST0 / EAX
auto* const send_11b_49adc0 = re::orig<uint8_t* __cdecl()>(0x49adc0);
const float& g_float_one = re::global<const float>(0x55c30c);  // 1.0
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c370 = re::global<const float>(0x55c370);
const float& g_float_55c418 = re::global<const float>(0x55c418);
const float& g_float_55c424 = re::global<const float>(0x55c424);
const float& g_float_55c484 = re::global<const float>(0x55c484);
const float& g_float_55c488 = re::global<const float>(0x55c488);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c688 = re::global<const float>(0x55c688);
const float& g_float_55c780 = re::global<const float>(0x55c780);
const float& g_float_55c840 = re::global<const float>(0x55c840);
const char* (&g_name_table_592098)[0x4f] = re::global<const char* [0x4f]>(0x592098);
const char* (&g_name_table_5921d4)[0x4f] = re::global<const char* [0x4f]>(0x5921d4);
const char* (&g_name_table_592310)[0x2f] = re::global<const char* [0x2f]>(0x592310);
const char* (&g_name_table_5923cc)[0x2f] = re::global<const char* [0x2f]>(0x5923cc);
uint8_t& g_name_buffer_5b7afc = re::global<uint8_t>(0x5b7afc);

inline int bits_of_float(float f) {
    int i;
    std::memcpy(&i, &f, sizeof i);
    return i;
}
}  // namespace

// rand() % 2 mit der Vorzeichenbehandlung des Compilers (rand() ist nie negativ, also rand() & 1)
// FUNCTION: STTA 0x4b0230
int __cdecl rand_mod2_4b0230() {
    uint32_t v = static_cast<uint32_t>(crt_rand_54e0bf()) & 0x80000001u;
    if (static_cast<int32_t>(v) < 0) v = ((v - 1) | 0xfffffffeu) + 1;
    return static_cast<int>(v);
}
RE_HOOK(0x4b0230, rand_mod2_4b0230, "e8 8a de 09 00 25 01 00 00 80");

// Wie slot_swap_best_4b07e0 mit count = 6
// FUNCTION: STTA 0x4b0830
int __cdecl slot_swap_best_count6_4b0830(void* p, int start, int mode) {
    return slot_swap_best_4b07e0(p, start, 6, mode);
}
RE_HOOK(0x4b0830, slot_swap_best_count6_4b0830, "8b 44 24 0c 8b 4c 24 08 8b 54 24 04");

// Zellen des Rasters global_5b7ff4 um pos mit Radius 150.0 besuchen (Rückruf 0x4cfd00, Maske 0x400000, Ausschluss 0xc8)
// FUNCTION: STTA 0x4bdb70
int __cdecl grid_visit_cells_radius150_4bdb70(const float* pos) {
    return grid_visit_cells_4a6e40(reinterpret_cast<int(__cdecl*)(int, int, int)>(0x4cfd00), reinterpret_cast<int>(pos),
                                   x7_ptr(global_5b7ff4_get()), 0, pos, 150.0f, 0x400000, 0xc8);
}
RE_HOOK(0x4bdb70, grid_visit_cells_radius150_4bdb70, "56 8b 74 24 08 68 c8 00 00 00");

// Zufallszahl: a == 0: rand() % 60 + 22, sonst rand() % 22 + 84
// FUNCTION: STTA 0x4b0250
int __cdecl random_range_4b0250(int a) {
    if (a == 0) return crt_rand_54e0bf() % 0x3c + 0x16;
    return crt_rand_54e0bf() % 0x16 + 0x54;
}
RE_HOOK(0x4b0250, random_range_4b0250, "8b 44 24 04 85 c0 75 13");

// Zeilen der Typtabelle des Objekts eintragen: Felder +0x88/+0x8c zurücksetzen, dann je Typeintrag-Feld +0x10 (Index 0)
// und +0x14 (Index 1, benutzt wie im Original ebenfalls den Zeilenindex aus +0x10) row_slot_set_4b1180 mit der Zeile
// aus 0x5b7b3c. Rückgabe wie EAX: Ergebnis des letzten row_slot_set, sonst Typeintrag +0x10.
// FUNCTION: STTA 0x4b0420
int __cdecl unit_apply_type_rows_4b0420(int obj) {
    void* const objp = x7_ptr(obj);
    void* const e = x7_ptr(unit_type_entry(last_not_minus1_of3_at48_4aea90(obj)));
    fields88_8c_reset_4b1160(objp);
    int r = at<int>(e, 0x10);
    if (r != -1) {
        r = row_slot_set_4b1180(objp, reinterpret_cast<const int*>(global_5b7b3c_get() + at<int>(e, 0x10) * 0x9c), 0);
    }
    if (at<int>(e, 0x14) != -1) {
        r = row_slot_set_4b1180(objp, reinterpret_cast<const int*>(global_5b7b3c_get() + at<int>(e, 0x10) * 0x9c), 1);
    }
    return r;
}
RE_HOOK(0x4b0420, unit_apply_type_rows_4b0420, "56 57 8b 7c 24 0c 57 e8 64 e6 ff ff");

// Mission C2M6: Ereignis-Symbole anlegen. +0xb4/+0xb8/+0xbc = -1, dann je ein Weltsymbol (0x4948e0) an den Positionen
// der Listeneinträge 0x56dd68 (Typ 2, nach +0xb8) und 0x56fc4c (Typ 0, nach +0xbc). Rückgabe: Nummer des zweiten
// Symbols.
// FUNCTION: STTA 0x4b9dc0
int __cdecl c2m6_init_event_icons_4b9dc0(void* obj) {
    bt_log(w_str(0x5701e8));
    at<int>(obj, 0xb4) = -1;
    at<int>(obj, 0xb8) = -1;
    at<int>(obj, 0xbc) = -1;
    int r = foreach_result_488110(g_node_5d20fc, w_str(0x56dd68));
    at<int>(obj, 0xb8) = world_icon_add_4948e0(2, nullptr, nullptr, reinterpret_cast<const int*>(r + 0x10), 0);
    r = foreach_result_488110(g_node_5d20fc, w_str(0x56fc4c));
    const int icon = world_icon_add_4948e0(0, nullptr, nullptr, reinterpret_cast<const int*>(r + 0x10), 0);
    at<int>(obj, 0xbc) = icon;
    return icon;
}
RE_HOOK(0x4b9dc0, c2m6_init_event_icons_4b9dc0, "56 68 e8 01 57 00 e8 35 80 07 00");

// Zeit +0x54 um die Frame-Zeit erhöhen; erreicht sie 0x55c780, auf 0 setzen und bei den 4 Zeigern ab +0x13c, die nicht
// 0 sind, field70_set_reciprocal mit rand() * 0x55c4ac * w * 0x55c424 + w * 0x55c418 aufrufen (w = Wert 0x10 Byte
// hinter dem Zeiger).
// FUNCTION: STTA 0x4b4bc0
void __cdecl field70_set_reciprocal_timer4_4b4bc0(void* p) {
    const double t = static_cast<double>(frame_seconds_get()) + static_cast<double>(at<float>(p, 0x54));
    at<float>(p, 0x54) = static_cast<float>(t);
    if (!(t >= static_cast<double>(g_float_55c780))) return;
    at<float>(p, 0x54) = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const int q = at<int>(p, 0x13c + i * 4);
        if (q == 0) continue;
        const float w = at<float>(p, 0x14c + i * 4);
        const float base = w * g_float_55c418;
        const int r = crt_rand_54e0bf();
        field70_set_reciprocal_53f2c0(q, static_cast<float>(r) * g_float_55c4ac * w * g_float_55c424 + base);
    }
}
RE_HOOK(0x4b4bc0, field70_set_reciprocal_timer4_4b4bc0, "51 56 8b 74 24 0c e8 35 f3 07 00");

// Wie field70_set_reciprocal_timer4_4b4bc0 für den einen Zeiger +0x110, Zeit +0x118, Grenze +0x11c, Wert +0x114
// FUNCTION: STTA 0x4b9f50
void __cdecl field70_set_reciprocal_timer1_4b9f50(void* p) {
    const int target = at<int>(p, 0x110);
    if (target == 0) return;
    const double t = static_cast<double>(frame_seconds_get()) + static_cast<double>(at<float>(p, 0x118));
    at<float>(p, 0x118) = static_cast<float>(t);
    if (!(t >= static_cast<double>(at<float>(p, 0x11c)))) return;
    at<float>(p, 0x118) = 0.0f;
    const float base = at<float>(p, 0x114) * g_float_55c418;
    const int r = crt_rand_54e0bf();
    field70_set_reciprocal_53f2c0(target,
                                  static_cast<float>(r) * g_float_55c4ac * at<float>(p, 0x114) * g_float_55c424 + base);
}
RE_HOOK(0x4b9f50, field70_set_reciprocal_timer1_4b9f50, "51 56 8b 74 24 0c 8b 86 10 01 00 00");

// Zufälliger Name "Vorname Nachname" in den Puffer 0x5b7afc (je nach Feld +4 des Eintrags aus 0x592488 aus den Tabellen
// 0x592098/0x5921d4 mit 79 Einträgen oder 0x592310/0x5923cc mit 47 Einträgen; Trenntext 0x56dcb4). Rückgabe: der
// Puffer.
// FUNCTION: STTA 0x4b0280
char* __cdecl random_name_4b0280(int a) {
    void* const e = table_592488_entry(a);
    const char* first;
    const char* second;
    if (at<int>(e, 4) == 0) {
        first = g_name_table_592098[crt_rand_54e0bf() % 0x4f];
        second = g_name_table_5921d4[crt_rand_54e0bf() % 0x4f];
    } else {
        first = g_name_table_592310[crt_rand_54e0bf() % 0x2f];
        second = g_name_table_5923cc[crt_rand_54e0bf() % 0x2f];
    }
    char* const buf = reinterpret_cast<char*>(&g_name_buffer_5b7afc);
    strncpy_crt(buf, first, 0x40);
    strncat_crt(buf, w_str(0x56dcb4), 0x40);
    strncat_crt(buf, second, 0x40);
    return buf;
}
RE_HOOK(0x4b0280, random_name_4b0280, "8b 44 24 04 56 57 50 e8 b4 fd ff ff");

// Die Felder +0x88 bis +0x94 von b prüfen (Flags +0x44 werden gelöscht; Bit 2 ohne Bit 8: Rückgabe 0). Ist a nicht 0,
// jeden Eintrag != -1, dessen Tabellenzeile (0x56d318) für a den Wert 1 liefert und dessen Feld 0 gleich dem Eintrag
// ist: bei Index 0 und 1 die Zeile aus 0x5b7b3c mit row_slot_set_4b1180 setzen, sonst Feld 1 der Tabellenzeile
// eintragen. Rückgabe 1.
// FUNCTION: STTA 0x4b1560
int __cdecl slots88_revalidate_4b1560(void* a, void* b) {
    const uint32_t flags = at<uint32_t>(b, 0x44);
    at<uint32_t>(b, 0x44) = 0;
    if ((flags & 2) && !(flags & 8)) return 0;
    if (!a) return 1;
    for (int i = 0; i < 4; ++i) {
        const int slot = at<int>(b, 0x88 + i * 4);
        if (slot == -1) continue;
        uint8_t* const e = find_entry_56d318_4b17a0(slot);
        if (!e) continue;
        if (value_248_by_entry_4b1750(a, slot) != 1) continue;
        const int first = at<int>(e, 0);
        if (slot != first) continue;
        at<int>(b, 0x88 + i * 4) = first;
        if (i <= 1)
            row_slot_set_4b1180(b, reinterpret_cast<const int*>(global_5b7b3c_get() + at<int>(e, 4) * 0x9c), i);
        else
            at<int>(b, 0x88 + i * 4) = at<int>(e, 4);
    }
    return 1;
}
RE_HOOK(0x4b1560, slots88_revalidate_4b1560, "53 55 8b 6c 24 10 33 db 8b 45 44");

// Block +0x5c (7 Floats) aus der Zeile +0x48 von 0x5b7b3c kopieren und mit einem Faktor skalieren: bei mode == 1
// (0x55c840 - rand() % 10) * 0x55c370, sonst 1.0. Rückgabe: Ergebnis von 0x4b1430.
// FUNCTION: STTA 0x4b04e0
void* __cdecl block_5c_copy_scaled_4b04e0(void* obj, int mode) {
    float s;
    if (mode == 1) {
        const int r = crt_rand_54e0bf() % 10;
        s = (g_float_55c840 - static_cast<float>(r)) * g_float_55c370;
    } else {
        s = 1.0f;
    }
    void* const blk = static_cast<uint8_t*>(obj) + 0x5c;
    void* const ret = copy_fields_38_to_block_4b1430(blk, global_5b7b3c_get() + at<int>(obj, 0x48) * 0x9c);
    at<float>(obj, 0x60) = s * at<float>(obj, 0x60);
    at<float>(obj, 0x74) = s * at<float>(obj, 0x74);
    at<float>(obj, 0x68) = s * at<float>(obj, 0x68);
    at<float>(obj, 0x64) = s * at<float>(obj, 0x64);
    at<float>(obj, 0x70) = s * at<float>(obj, 0x70);
    at<float>(obj, 0x6c) = s * at<float>(obj, 0x6c);
    at<float>(obj, 0x5c) = s * at<float>(obj, 0x5c);
    return ret;
}
RE_HOOK(0x4b04e0, block_5c_copy_scaled_4b04e0, "83 7c 24 08 01 75 27");

// Erster Slot (18 ab +0x1f4) mit Objekt, ohne Bit 2 in +0x44, dessen Zeile row (0x5b7b3c) row_check_4b1050 == 0 liefert
// und der frei (+0x8c == -1) oder mode == 1 ist: Passt er in die Tabelle 0x5b7b3c + 0x7bb4, Zeile mit Index 1 setzen,
// bei mode == 1 sonst mit Index 0. Rückgabe Slotindex + 0x24, sonst -1.
// FUNCTION: STTA 0x4b00e0
int __cdecl slot_try_assign_row_4b00e0(void* p, int row, int mode) {
    uint8_t* const rowp = global_5b7b3c_get() + row * 0x9c;
    for (int i = 0; i < 0x12; ++i) {
        void* const o = at<void*>(p, 0x1f4 + i * 4);
        if (!o) continue;
        if (at<uint8_t>(o, 0x44) & 2) continue;
        if (row_check_4b1050(o, rowp) != 0) continue;
        if (at<int>(o, 0x8c) != -1 && mode != 1) continue;
        const int probe = find_slot_table88_4b1330(o, reinterpret_cast<const int*>(global_5b7b3c_get() + 0x7bb4));
        if (probe == 1) {
            row_slot_set_4b1180(o, reinterpret_cast<const int*>(rowp), 1);
            return i + 0x24;
        }
        if (mode == 1) {
            row_slot_set_4b1180(o, reinterpret_cast<const int*>(rowp), 0);
            return i + 0x24;
        }
    }
    return -1;
}
RE_HOOK(0x4b00e0, slot_try_assign_row_4b00e0, "53 55 56 57 e8 e7 07 00 00");

// Mission C1M3: Ereignis-Symbole anlegen. +0x64 = -1, die 6 Paare ab +0x84 auf (-1, 0), dann für jedes der +0xe4
// Objekte ab +0xcc (send_11a) ein Weltsymbol (Typ 2, Position +0x20/+0x24, z = +0x2c * 0x55c344 + +0x28) nach +0x84 + i
// * 8 und die Nummer +0x10 des Objekts nach +0x88 + i * 8. Rückgabe im Original unbestimmt (EAX), hier keine.
// FUNCTION: STTA 0x4b4270
void __cdecl c1m3_init_event_icons_4b4270(void* obj) {
    bt_log(w_str(0x56e850));
    at<int>(obj, 0x64) = -1;
    for (int i = 0; i < 6; ++i) {
        at<int>(obj, 0x84 + i * 8) = -1;
        at<int>(obj, 0x88 + i * 8) = 0;
    }
    for (uint32_t i = 0; i < at<uint32_t>(obj, 0xe4); ++i) {
        const int r = send_11a_49ad60(at<int>(obj, 0xcc + i * 4));
        if (!r) continue;
        void* const rp = x7_ptr(r);
        int pos[3];
        pos[0] = at<int>(rp, 0x20);
        pos[1] = at<int>(rp, 0x24);
        pos[2] = bits_of_float(at<float>(rp, 0x2c) * g_float_55c344 + at<float>(rp, 0x28));
        at<int>(obj, 0x84 + i * 8) = world_icon_add_4948e0(2, nullptr, nullptr, pos, 1);
        at<int>(obj, 0x88 + i * 8) = at<int>(rp, 0x10);
    }
}
RE_HOOK(0x4b4270, c1m3_init_event_icons_4b4270, "83 ec 0c 53 55 57 68 50 e8 56 00");

// Nachricht 0x13 (Objekt anlegen, dispatch_113) mit Position (192, 484), Wert rand() % 100 + 0x55c484 und der Nummer
// (+8) des Eintrags der Nachricht 0x124 ("Computer"). Rückgabe: Ergebnis von 0x49ade0.
// FUNCTION: STTA 0x4b80b0
int __cdecl dispatch_113_computer_4b80b0() {
    void* const list = x7_ptr(input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0));
    int msg[16] = {};
    msg[2] = bits_of_float(192.0f);
    msg[3] = bits_of_float(484.0f);
    msg[4] = bits_of_float(static_cast<float>(crt_rand_54e0bf() % 100) + g_float_55c484);
    msg[10] = 1;
    msg[12] = bits_of_float(1.0f);
    msg[1] = at<int>(list, 8);
    msg[0] = 0x13;
    return dispatch_113_49ade0(reinterpret_cast<int>(msg), 0);
}
RE_HOOK(0x4b80b0, dispatch_113_computer_4b80b0, "83 ec 44 56 57 6a 00 68 7c 10 56 00");

// Pulsierende Helligkeit des Objekts +0x208: Zeit +0x210 um die mittlere Frame-Zeit erhöhen; bei +0x20c != 0 zufällig
// (rand() * 0x55c4ac * 0x55c5b8), sonst aus einer Kosinuswelle (Zeit mod 0x55c358 * 0x55c308 * 0x55c47c, FCOS); nach
// oben auf 0x55c5b8, nach unten auf 0x55c324 bzw. 0x55c418 klemmen, mit +0x144 von +0xdc des Objekts malnehmen nach
// +0x134 und Bit 0x2000000 in +0xc setzen. Rückgabe wie EAX: das Objekt +0x208 (0 ohne). Naked asm (FCOS,
// x87-Vergleiche).
// FUNCTION: STTA 0x4bcf50
__declspec(naked) int __cdecl pulse_value_134_4bcf50(void* p) {
    __asm {
        push esi
        mov esi,dword ptr [esp + 8]
        mov eax,dword ptr [esi + 0x208]
        test eax,eax
        jz Ldone
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x210]
        fstp dword ptr [esp + 8]
        mov eax,dword ptr [esp + 8]
        mov dword ptr [esi + 0x210],eax
        mov eax,dword ptr [esi + 0x20c]
        test eax,eax
        jz Lwave
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 8],eax
        fild dword ptr [esp + 8]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c5b8]
        jmp Lclamp
    Lwave:
        fld dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah,0x41
        jnz Lnowrap
        fld dword ptr [esp + 8]
        fsub dword ptr ds:[0x55c358]
        fstp dword ptr [esi + 0x210]
    Lnowrap:
        fld dword ptr [esi + 0x210]
        fmul dword ptr ds:[0x55c308]
        fmul dword ptr ds:[0x55c47c]
        fcos
        fadd dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c320]
        fsubr dword ptr ds:[0x55c5b8]
    Lclamp:
        fcom dword ptr ds:[0x55c5b8]
        fnstsw ax
        test ah,0x41
        jnz Lhigh_ok
        fstp st(0)
        fld dword ptr ds:[0x55c5b8]
    Lhigh_ok:
        mov eax,dword ptr [esi + 0x20c]
        test eax,eax
        jz Llow_b
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah,1
        jz Lstore
        fstp st(0)
        fld dword ptr ds:[0x55c324]
        jmp Lstore
    Llow_b:
        fcom dword ptr ds:[0x55c418]
        fnstsw ax
        test ah,1
        jz Lstore
        fstp st(0)
        fld dword ptr ds:[0x55c418]
    Lstore:
        mov eax,dword ptr [esi + 0x208]
        mov ecx,dword ptr [eax + 0xdc]
        fmul dword ptr [ecx + 0x144]
        fstp dword ptr [eax + 0x134]
        mov esi,dword ptr [esi + 0x208]
        or dword ptr [esi + 0xc],0x2000000
    Ldone:
        pop esi
        ret
    }
}
RE_HOOK(0x4bcf50, pulse_value_134_4bcf50, "56 8b 74 24 08 8b 86 08 02 00 00");

// Nachrichten 0x1915 und 0x1914 an das Objekt +0x120 mit je einem Vektor (3 Werte, Floats ab v[0]) und Werten in v[6],
// v[7]. mode 0: erst zufällige Werte (Tabelle nach +0x140 = 0, 1, sonst), danach +0x140 um 1 erhöhen (ab 3 auf 0); dann
// wie bei mode 1 die festen Endwerte senden. Andere mode: Rückgabe mode - 1 ohne Nachricht, ohne Objekt +0x120: 0.
// FUNCTION: STTA 0x4baa80
int __cdecl msgs_1914_1915_4baa80(void* obj, int mode) {
    if (at<int>(obj, 0x120) == 0) return 0;
    uint32_t v[8] = {};
    auto set_f = [&](int i, float f) { v[i] = static_cast<uint32_t>(bits_of_float(f)); };
    auto pick = [](int sel) { return sel == 0 ? 0 : (sel == 1 ? 1 : 2); };
    if (mode == 0) {
        static const uint32_t a[3][3] = {{0x43e80000, 0x446e0000, 0x42d00000},
                                         {0x43b70000, 0x445a399a, 0x42ff0000},
                                         {0x43b94000, 0x44632ccd, 0x42e93333}};
        static const uint32_t b[3][3] = {{0x43b00000, 0x4462d99a, 0x42bd999a},
                                         {0x43b40000, 0x44620000, 0x42ce0000},
                                         {0x43d70000, 0x444a4000, 0x42d00000}};
        const int s1 = pick(at<int>(obj, 0x140));
        v[0] = a[s1][0];
        v[1] = a[s1][1];
        v[2] = a[s1][2];
        set_f(7, static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac + g_float_one);
        set_f(6, static_cast<float>(crt_rand_54e0bf() % 0x4b) + g_float_55c488);
        input_dispatch(at<int>(obj, 0x120), 0x1915, reinterpret_cast<int>(v), 0);
        const int s2 = pick(at<int>(obj, 0x140));
        v[0] = b[s2][0];
        v[1] = b[s2][1];
        v[2] = b[s2][2];
        set_f(7, static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c424 + g_float_one);
        set_f(6, static_cast<float>(crt_rand_54e0bf() % 0x32) + g_float_55c688);
        input_dispatch(at<int>(obj, 0x120), 0x1914, reinterpret_cast<int>(v), 0);
        const uint32_t next = at<uint32_t>(obj, 0x140) + 1;
        at<uint32_t>(obj, 0x140) = next;
        if (next >= 3) at<int>(obj, 0x140) = 0;
    } else if (mode != 1) {
        return mode - 1;
    }
    set_f(7, 1.0f);
    set_f(6, 40.0f);
    v[0] = 0x44580000;
    v[1] = 0x44228000;
    v[2] = 0x42cccccd;
    input_dispatch(at<int>(obj, 0x120), 0x1915, reinterpret_cast<int>(v), 0);
    set_f(7, 0.5f);
    set_f(6, 50.0f);
    v[0] = 0x44526000;
    v[1] = 0x442d8000;
    v[2] = 0x42b20000;
    return input_dispatch(at<int>(obj, 0x120), 0x1914, reinterpret_cast<int>(v), 0);
}
RE_HOOK(0x4baa80, msgs_1914_1915_4baa80, "83 ec 20 56 8b 74 24 28");

// Sechs Objekte per Nachricht (dispatch_113) anlegen und im Objekt ablegen: 3 mal Typ 0x74 (Objekte +0xb0, +0xb4,
// +0xb8, ihre Nummern +0x98, +0x9c, +0xa0), dann Typ 0x6f (+0xc4, Nummer +0xbc), 0x8e (+0xc8, +0xc0) und 0x24 (+0xd0,
// +0xcc, mit Position (0, 0, -300) und Wert Eintrag(0x49adc0) + 0xc). Bei den Typ-0x6f/0x8e-Objekten wird das Kind
// +0xc4 des Objekts +0xb0 bzw. +0xb4 (Bit 7 aus, Bit 3 an in +0x7c) angepasst, überall Bits in +0x18 gelöscht. Zuletzt
// Nachricht 0x23c an +0xcc des letzten Objekts. Rückgabe: deren Ergebnis.
// FUNCTION: STTA 0x4b7dc0
int __cdecl dispatch_113_create_6_objects_4b7dc0(void* obj) {
    uint8_t* const s = send_11b_49adc0();
    int msg[16] = {};
    msg[0] = 0x74;
    msg[1] = at<int>(s, 8);
    msg[4] = static_cast<int>(0xc2c80000u);
    msg[10] = 1;
    msg[12] = bits_of_float(1.0f);
    const int mp = reinterpret_cast<int>(msg);
    for (int i = 0; i < 3; ++i) {
        msg[8] = 0;
        const int o = dispatch_113_49ade0(mp, 0);
        at<int>(obj, 0xb0 + i * 4) = o;
        at<uint32_t>(x7_ptr(o), 0x18) &= 0xefbfffffu;
        at<int>(obj, 0x98 + i * 4) = at<int>(x7_ptr(o), 0x10);
    }
    msg[8] = 0;
    msg[0] = 0x6f;
    const int n1 = dispatch_113_49ade0(mp, 0);
    at<int>(obj, 0xc4) = n1;
    {
        void* const child = x7_ptr(at<int>(x7_ptr(at<int>(obj, 0xb0)), 0xc4));
        at<uint32_t>(child, 0x7c) &= 0xffffff7fu;
        at<uint32_t>(child, 0x7c) |= 8;
    }
    at<uint32_t>(x7_ptr(n1), 0x18) &= 0xef9fffffu;  // nacheinander 0xffbfffff, 0xffdfffff, 0xefffffff
    at<int>(obj, 0xbc) = at<int>(x7_ptr(n1), 0x10);
    msg[8] = 0;
    msg[0] = 0x8e;
    const int n2 = dispatch_113_49ade0(mp, 0);
    at<int>(obj, 0xc8) = n2;
    {
        void* const child = x7_ptr(at<int>(x7_ptr(at<int>(obj, 0xb4)), 0xc4));
        at<uint32_t>(child, 0x7c) &= 0xffffff7fu;
        at<uint32_t>(child, 0x7c) |= 8;
    }
    at<uint32_t>(x7_ptr(n2), 0x18) &= 0xef9fffffu;  // nacheinander 0xffbfffff, 0xffdfffff, 0xefffffff
    at<int>(obj, 0xc0) = at<int>(x7_ptr(n2), 0x10);
    msg[2] = 0;
    msg[3] = 0;
    msg[4] = static_cast<int>(0xc3960000u);
    msg[8] = static_cast<int>(reinterpret_cast<uintptr_t>(s)) + 0xc;
    msg[0] = 0x24;
    msg[14] = 1;
    msg[15] = 0;
    const int n3 = dispatch_113_49ade0(mp, 0);
    at<int>(obj, 0xd0) = n3;
    at<int>(obj, 0xcc) = at<int>(x7_ptr(n3), 0x10);
    at<uint32_t>(x7_ptr(n3), 0x18) &= 0xef1fffffu;  // nacheinander 0xff7fffff, 0xffbfffff, 0xffdfffff, 0xefffffff
    return input_dispatch(at<int>(x7_ptr(n3), 0xcc), 0x23c, 0, 0);
}
RE_HOOK(0x4b7dc0, dispatch_113_create_6_objects_4b7dc0, "83 ec 44 53 55 56 57 e8 f4 2f fe ff");

// Aufgeklapptes Viereck am Bildschirmpunkt der Einheit (send_11a von +0x88): Weltposition (+0x20/+0x24/+0x28 +
// 0x55c3ec) mit der Matrix 0x5cee40 transformieren, bei Tiefe vor der Nahebene aus der Größe (Eintrag +0xd8 bzw. +0xdc,
// je nach Zustand +0xc8) und den Kamerawerten 4 Eckpunkte (je 0x1c Byte, Farbe weiß) bauen und über die Methode +0xd4
// des Geräts (global_5b7e94 +0x50) zeichnen. Naked asm (x87-Stapel mit __ftol), Befehl für Befehl wie im Original.
// FUNCTION: STTA 0x4b67e0
__declspec(naked) void __cdecl billboard_quad_draw_4b67e0(void* obj) {
    __asm {
        mov eax,dword ptr [esp + 4]
        sub esp,0xa4
        mov ecx,dword ptr [eax + 0xc8]
        push ebx
        push esi
        cmp ecx,1
        push edi
        jz L6805
        cmp ecx,8
        jz L6805
        mov esi,dword ptr [eax + 0xdc]
        jmp L680b
    L6805:
        mov esi,dword ptr [eax + 0xd8]
    L680b:
        test esi,esi
        jz Lend
        mov eax,dword ptr [eax + 0x88]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi,eax
        add esp,4
        test edi,edi
        jz Lend
        mov eax,dword ptr [edi + 0xcc]
        test eax,eax
        jz Lend
        push 0
        push 0
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp,0x10
        cmp eax,1
        jz Lend
        add edi,0x20
        mov ecx,dword ptr [edi]
        mov dword ptr [esp + 0x18],ecx
        mov edx,dword ptr [edi + 4]
        mov dword ptr [esp + 0x1c],edx
        mov eax,dword ptr [edi + 8]
        mov dword ptr [esp + 0x20],eax
        fld dword ptr [esp + 0x20]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x20]
        call dword ptr [global_5b7e94_get]
        mov edi,eax
        push 0x5cee40
        mov dword ptr [esp + 0x40],edi
        mov ecx,dword ptr [edi + 0x54]
        mov ebx,dword ptr [ecx + 8]
        call dword ptr [stack_top_53c8f0]
        lea edx,[esp + 0x28]
        lea ecx,[esp + 0x1c]
        push edx
        push ecx
        push eax
        call dword ptr [vec3_transform]
        fld dword ptr [ebx + 0x14]
        fchs
        fcomp dword ptr [esp + 0x3c]
        add esp,0x10
        fnstsw ax
        test ah,0x41
        jnz Lend
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [ebx + 0x14]
        mov eax,dword ptr [edi + 0x50]
        push ebp
        fchs
        fld st(0)
        fmul dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x18]
        fmul dword ptr [eax + 0x1c]
        fld dword ptr [esp + 0x28]
        fdiv dword ptr [esp + 0x18]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x10],eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x2c]
        fdiv st(0),st(1)
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x10],eax
        mov edx,dword ptr [esp + 0x30]
        fild dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x3c],edx
        lea eax,[esp + 0x48]
        mov edx,4
        mov cl,0xff
        fmul st(0),st(1)
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c568]
        mov edi,dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c3f0]
    Lloop:
        mov ebp,dword ptr [esp + 0x34]
        lea ebx,[eax + 4]
        add eax,0x1c
        dec edx
        mov dword ptr [ebx],ebp
        mov ebp,dword ptr [esp + 0x3c]
        mov dword ptr [ebx + 4],edi
        mov dword ptr [ebx + 8],ebp
        mov byte ptr [eax - 0x1c],cl
        mov byte ptr [eax - 0x1b],cl
        mov byte ptr [eax - 0x1a],cl
        mov byte ptr [eax - 0x19],cl
        jnz Lloop
        fld dword ptr [esp + 0x4c]
        fsub dword ptr [esp + 0x10]
        push -1
        push 0
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x58]
        fadd st(0),st(1)
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x18]
        mov eax,dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x60],eax
        mov ecx,dword ptr [esi + 0x14]
        mov dword ptr [esp + 0x64],ecx
        mov ecx,dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x74]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x74]
        mov edx,dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x7c],edx
        fld dword ptr [esi + 0x14]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x8c]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esp + 0x90]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x98]
        fld dword ptr [esi + 0x14]
        fadd dword ptr [esi + 0x2c]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esp + 0xa8]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [esp + 0xac]
        fadd st(0),st(1)
        fstp dword ptr [esp + 0xac]
        fstp st(0)
        fld dword ptr [esi + 0x28]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0xb4]
        mov eax,dword ptr [esi + 0x14]
        mov dword ptr [esp + 0xb8],eax
        mov eax,dword ptr [ecx + 0x50]
        mov edx,dword ptr [eax + 0x74]
        mov ecx,dword ptr [edx + 8]
        mov edx,dword ptr [esi + 8]
        push edx
        push 1
        lea edx,[esp + 0x54]
        push 4
        push edx
        push eax
        call dword ptr [ecx + 0xd4]
        add esp,0x1c
        pop ebp
    Lend:
        pop edi
        pop esi
        pop ebx
        add esp,0xa4
        ret
    }
}
RE_HOOK(0x4b67e0, billboard_quad_draw_4b67e0, "8b 44 24 04 81 ec a4 00 00 00");

// ---- Welle 14, Paket 5: Platoon-Tabellen (0x4b0000 bis 0x4b1fff) und Missionsskripte C1M3 / C2M6 / C2M3 ----

// 0x4b3d30 und 0x4b4c50 sind am Ende dieser Datei nachgebaut (Welle 15).
int __cdecl fn_4b3d30(int, void*, int);
int __cdecl fn_4b4c50(void*, int);

namespace {
auto* const unit_slot_assign_4aeec0 = re::orig<int __cdecl(int, int, int)>(0x4aeec0);
auto* const unit_new_named_4aeff0 = re::orig<int __cdecl(int, int, int, const char*)>(0x4aeff0);
auto* const unit_new_4aef70 = re::orig<void* __cdecl()>(0x4aef70);
auto* const platoon_new_4aedc0 = re::orig<void* __cdecl()>(0x4aedc0);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const send_72b_4add70 = re::orig<int __cdecl(const char*, int)>(0x4add70);
auto* const c2m6_bridge_links_4ba1a0_p =
    reinterpret_cast<decltype(re::orig<int __cdecl(const char*, int)>(0))>(0x4ba1a0);
auto* const fn_4ba4c0 = re::orig<int __cdecl(int, void*)>(0x4ba4c0);
auto* const unit_slot_assign_4f1fa0 = re::orig<int __cdecl(int)>(0x4f1fa0);
auto* const sound_stream_close_then_play_8_4f2350 = re::orig<int __cdecl()>(0x4f2350);
auto* const fn_4f2740 =
    re::orig<int __cdecl(int, int, int, const char*, const void*, const void*, const void*, int, int, int)>(0x4f2740);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, int)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const camera_control_setup_4f18b0 =
    re::orig<int __cdecl(const void*, const void*, const void*, const void*, uint32_t)>(0x4f18b0);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b859c_addr = re::orig<void* __cdecl()>(0x4f1e20);
auto* const set_view_params_4f9ce0 = re::orig<int __cdecl(int, int, int, int, int)>(0x4f9ce0);
auto* const send_b1d_via_5b7efc_4f9d90 = re::orig<int __cdecl()>(0x4f9d90);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_stream_play_4f5260 = re::orig<int __cdecl(int)>(0x4f5260);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const int*)>(0x4f55d0);
auto* const table_instance_new_1f_51ba50 = re::orig<int __cdecl(int, int, int)>(0x51ba50);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int*, int)>(0x5400b0);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, int)>(0x545d20);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int, const float*, const float*, float, float*, float*)>(0x549420);
auto* const fn_53a030 = re::orig<void* __cdecl(const char*, void*, int)>(0x53a030);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const child_find_by_name_539f70 = re::orig<void* __cdecl(void*, const char*, int*)>(0x539f70);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const unit_count_flag_filter_497ba0 = re::orig<int __cdecl(int, uint32_t, uint32_t)>(0x497ba0);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
const float& g_float_55c844 = re::global<const float>(0x55c844);
const float& g_float_55c848 = re::global<const float>(0x55c848);
const float& g_float_55c858 = re::global<const float>(0x55c858);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_56f6e8 = re::global<const float>(0x56f6e8);
const float (&g_table_56e040)[6] = re::global<const float[6]>(0x56e040);
const float (&g_table_56f3e8)[54] = re::global<const float[54]>(0x56f3e8);
const float (&g_table_56f568)[54] = re::global<const float[54]>(0x56f568);
const int (&g_vec_56df38)[3] = re::global<const int[3]>(0x56df38);
const int (&g_vec_56df88)[3] = re::global<const int[3]>(0x56df88);

// Missionsskript C2M6: Figur mit 0x4f2740 anlegen, Zeiger nach +ptr_off, ihre Kennung (+0x40) nach +id_off. Rückgabe
// wie EAX.
int c2m6_spawn_unit(void* p, int a1, int a2, int a3, uint32_t name, uint32_t a5, uint32_t a6, int ptr_off, int id_off) {
    const void* const sender = send_11b_49adc0();
    int r =
        fn_4f2740(a1, a2, a3, w_str(name), x7_ptr(static_cast<int>(a5)), x7_ptr(static_cast<int>(a6)), sender, 0, 1, 0);
    at<int>(p, ptr_off) = r;
    if (r != 0) {
        r = at<int>(x7_ptr(r), 0x40);
        at<int>(p, id_off) = r;
    }
    return r;
}

// Missionsskript C2M6: Figur (Kennung +id_off) mit Flags 0xc00000 und Nachricht 0x225 versehen, danach das Objekt
// +obj_off per 0x4f1fa0 behandeln und das Bit in +8 setzen. Rückgabe wie EAX.
int c2m6_activate_unit(void* p, int id_off, int obj_off, uint32_t bit) {
    const int e = send_11a_49ad60(at<int>(p, id_off));
    if (e == 0) return 0;
    void* const ep = x7_ptr(e);
    at<uint32_t>(ep, 0x18) |= 0xc00000;
    input_dispatch(at<int>(ep, 0xcc), 0x225, 0, 0);
    const int obj = at<int>(p, obj_off);
    if (obj == 0) return 0;
    unit_slot_assign_4f1fa0(obj);
    at<uint32_t>(p, 8) |= bit;
    return at<int>(p, 8);
}
}  // namespace

// Setzt +0x50 auf -1 und meldet den Eintrag über 0x4aeec0 (Index aus last_not_minus1_of3_at48_4aea90)
// FUNCTION: STTA 0x4b1360
int __cdecl unit_reset_field50_notify_4b1360(int a, void* b) {
    at<int>(b, 0x50) = -1;
    return unit_slot_assign_4aeec0(a, reinterpret_cast<int>(b),
                                   last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(b)));
}
RE_HOOK(0x4b1360, unit_reset_field50_notify_4b1360, "56 8b 74 24 0c 56");

// Wie 0x4b1360 mit +0x4c
// FUNCTION: STTA 0x4b1390
int __cdecl unit_reset_field4c_notify_4b1390(int a, void* b) {
    at<int>(b, 0x4c) = -1;
    return unit_slot_assign_4aeec0(a, reinterpret_cast<int>(b),
                                   last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(b)));
}
RE_HOOK(0x4b1390, unit_reset_field4c_notify_4b1390, "56 8b 74 24 0c 56");

// FUNCTION: STTA 0x4b13c0
int __cdecl unit_reset_fields50_4c_notify_4b13c0(int a, void* b) {
    unit_reset_field50_notify_4b1360(a, b);
    return unit_reset_field4c_notify_4b1390(a, b);
}
RE_HOOK(0x4b13c0, unit_reset_fields50_4c_notify_4b13c0, "56 8b 74 24 0c 57 8b 7c 24 0c");

// FUNCTION: STTA 0x4b04c0
int __cdecl unit_apply_type_rows_and_fields_4b04c0(void* p) {
    unit_apply_type_rows_4b0420(reinterpret_cast<int>(p));
    return unit_type_set_fields90_94_4b0490(p);
}
RE_HOOK(0x4b04c0, unit_apply_type_rows_and_fields_4b04c0, "56 8b 74 24 08 56");

// Zufälliger Namenseintrag: Zufallsbit (0x4b0230) + 0x7a, Zufallsbereich (0x4b0250), Name (0x4b0280), Eintrag über
// 0x4aeff0
// FUNCTION: STTA 0x4b0320
int __cdecl random_name_entry_add_4b0320() {
    const int v = rand_mod2_4b0230();
    const int range = random_range_4b0250(v);
    char* const name = random_name_4b0280(range);
    return unit_new_named_4aeff0(v + 0x7a, 0, range, name);
}
RE_HOOK(0x4b0320, random_name_entry_add_4b0320, "56 57 e8 09 ff ff ff");

// Bis zu n zufällige Einträge in freie Plätze der Tabelle +0x164 setzen (Abbruch bei mehr als 0x18 belegten) und je
// mit 0x4b1560 prüfen. Rückgabe wie EAX im letzten Durchlauf.
// FUNCTION: STTA 0x4b0350
int __cdecl slots164_add_random_entries_4b0350(void* p, int n) {
    int r = 0;
    for (int i = 0; i < n; ++i) {
        r = count_used_table164_4b0210(p);
        if (r > 0x18) return r;
        const int idx = find_free_slot_table164_4b0190(p);
        r = idx;
        if (idx != -1) {
            const int e = random_name_entry_add_4b0320();
            at<int>(p, 0x164 + idx * 4) = e;
            r = slots88_revalidate_4b1560(p, x7_ptr(e));
        }
    }
    return r;
}
RE_HOOK(0x4b0350, slots164_add_random_entries_4b0350, "53 55 8b 6c 24 10 33 db");

// Jeden Eintrag der Tabelle +0x164 (57 Stück), den 0x4b1560 nicht bestätigt, freigeben und auf 0 setzen
// FUNCTION: STTA 0x4b1600
int __cdecl slots164_free_unrevalidated_4b1600(void* p) {
    int r = 0;
    for (int i = 0; i < 0x39; ++i) {
        const int e = at<int>(p, 0x164 + i * 4);
        if (e == 0) continue;
        r = slots88_revalidate_4b1560(p, x7_ptr(e));
        if (r == 0) {
            r = heap_free_4aee60(e);
            at<int>(p, 0x164 + i * 4) = 0;
        }
    }
    return r;
}
RE_HOOK(0x4b1600, slots164_free_unrevalidated_4b1600, "53 55 8b 6c 24 0c 56 57");

// slot_swap_best_count6 (Modus 1) für die Starts 0, 6, bis 0x1e, dann für die Starts 0x24 (Modus 0), 0x24 und 0x2a
// (Modus 1, Formel (3i+0x12)*2)
// FUNCTION: STTA 0x4b0850
int __cdecl slots_swap_best_count6_all_4b0850(void* p) {
    int r = 0;
    for (int start = 0; start < 0x24; start += 6) r = slot_swap_best_count6_4b0830(p, start, 1);
    for (int i = 0; i < 3; ++i) {
        if (i == 0)
            r = slot_swap_best_count6_4b0830(p, 0x24, 0);
        else
            r = slot_swap_best_count6_4b0830(p, (i * 3 + 0x12) * 2, 1);
    }
    return r;
}
RE_HOOK(0x4b0850, slots_swap_best_count6_all_4b0850, "56 57 8b 7c 24 0c 33 f6");

// Kopie eines Platoons: neue Struktur (0x4aedc0), 0x168 Dwords kopieren, danach jeden belegten Eintrag der Tabelle
// +0x164 durch eine Kopie (0x4aef70, 0x2f Dwords) ersetzen
// FUNCTION: STTA 0x4b14f0
void* __cdecl platoon_clone_4b14f0(void* src) {
    void* const dst = platoon_new_4aedc0();
    memcpy(dst, src, 0x168 * 4);
    for (int i = 0; i < 0x39; ++i) {
        const int off = 0x164 + i * 4;
        if (at<int>(src, off) == 0) continue;
        void* const copy = unit_new_4aef70();
        at<void*>(dst, off) = copy;
        memcpy(copy, x7_ptr(at<int>(src, off)), 0x2f * 4);
    }
    return dst;
}
RE_HOOK(0x4b14f0, platoon_clone_4b14f0, "51 53 55 56 57 e8 c6 d8 ff ff");

// Sound-Eintrag über 0x4f4870 suchen (Position aus d über den Baumknoten 0x5d20fc, sonst e); bei f == 1 Wert a setzen.
// -1 ohne Position.
// FUNCTION: STTA 0x4b48b0
int __cdecl sound_entry_find_play_4b48b0(int a, int unused, int c, const char* d, int e, int f) {
    (void)unused;
    if (d != nullptr) {
        const int r = foreach_result_488110(g_node_5d20fc, d);
        if (r != 0) e = r + 0x10;
    }
    if (e == 0) return -1;
    const int s = sound_play_slot_plain_4f4870(c, e);
    if (s != -1 && f == 1) sound_set_entry_value_4f5410(s, a);
    return s;
}
RE_HOOK(0x4b48b0, sound_entry_find_play_4b48b0, "8b 44 24 10 56 8b 74 24 18 57");

// Mission C1M3: Zeitgeber. Bit 0x100 gesetzt: Wert aus +0x58 (nur wenn größer als Konstante, sonst 52.5) loggen,
// Ansicht und Sound zurücksetzen; in jedem Fall +0x5c = +0x60. Rückgabe wie EAX.
// FUNCTION: STTA 0x4b4e90
int __cdecl c1m3_timer_reset_4b4e90(int a, void* p) {
    (void)a;
    if ((at<uint32_t>(p, 0) & 0x100) == 0) {
        const int r = at<int>(p, 0x60);
        at<int>(p, 0x5c) = r;
        return r;
    }
    float v = 52.5f;
    if (at<float>(p, 0x58) > g_float_55c848) v = at<float>(p, 0x58);
    bt_log(w_str(0x56e968), static_cast<double>(v));
    send_b1e_via_5b7efc_4f9db0();
    set_view_params_4f9ce0(bits_of_float(v), 0, 0, 1, static_cast<int>(0xffff0000u));
    send_b1d_via_5b7efc_4f9d90();
    sound_stream_close_all_4f5230();
    const int r = sound_stream_play_4f5260(7);
    at<int>(p, 0x5c) = at<int>(p, 0x60);
    return r;
}
RE_HOOK(0x4b4e90, c1m3_timer_reset_4b4e90, "56 8b 74 24 0c 8b 06 f6 c4 01");

// Mission C1M3: Missionsbeginn. Zwei Vektoren (3 Werte) aus 0x56df38 / 0x56df88 nach +0x24 / +0x30, Nachricht 0x915,
// +0x5c = 1, Text 0x295 ausgeben.
// FUNCTION: STTA 0x4b3cb0
int __cdecl c1m3_begin_mission_4b3cb0(int a, void* p) {
    bt_log(w_str(0x56e608));
    for (int i = 0; i < 3; ++i) {
        at<int>(p, 0x24 + i * 4) = g_vec_56df38[i];
        at<int>(p, 0x30 + i * 4) = g_vec_56df88[i];
    }
    input_dispatch(a, 0x915, reinterpret_cast<int>(static_cast<uint8_t*>(p) + 0x24),
                   reinterpret_cast<int>(static_cast<uint8_t*>(p) + 0x30));
    at<int>(p, 0x5c) = 1;
    return send_72b_4add70(locale_get_string_offset(0x295, 1), 0);
}
RE_HOOK(0x4b3cb0, c1m3_begin_mission_4b3cb0, "56 68 08 e6 56 00");

// Mission C1M3: Zustandsautomat nach +0x5c (0 bis 4, sonst Rückgabe des Werts). Zustand 0: Missionsbeginn; 1 und 2:
// Ereignisse 4 und 0x80 über 0x4b3d30; 3: weiter nach 4; 4: Ereignisse 0x800 und 0x1000. Rückgabe wie EAX (bei den
// Abbrüchen nach dem FNSTSW im Zustand 4 im Original mit Statuswortbits, hier das Flagwort).
// FUNCTION: STTA 0x4b3ba0
int __cdecl c1m3_state_update_4b3ba0(int a, void* p) {
    const uint32_t state = at<uint32_t>(p, 0x5c);
    if (state > 4) return static_cast<int>(state);
    switch (state) {
        case 0:
            return c1m3_begin_mission_4b3cb0(a, p);
        case 1:
        case 2: {
            if ((at<uint32_t>(p, 0) & 4) == 0 && at<float>(p, 0x4c) > g_float_55c3b0) fn_4b3d30(a, p, 4);
            const uint32_t fl = at<uint32_t>(p, 0);
            if ((fl & 0x81) == 0 && (fl & 8) != 0 && (fl & 0x40) != 0) return fn_4b3d30(a, p, 0x80);
            return static_cast<int>(fl);
        }
        case 3:
            at<int>(p, 0x5c) = 4;
            return 3;
        default: {
            uint32_t fl = at<uint32_t>(p, 0);
            if ((fl & 0x800) == 0 && (fl & 0x400) != 0) {
                uint8_t* const r = send_11b_49adc0();
                if (r != nullptr && unit_count_flag_filter_497ba0(at<int>(r, 8), 0x1004000, 0x10000000) == 0)
                    fn_4b3d30(a, p, 0x800);
            }
            fl = at<uint32_t>(p, 0);
            if ((fl & 0x1000) == 0 && (fl & 0x800) != 0 && at<float>(p, 0x4c) > g_float_55c844)
                return fn_4b3d30(a, p, 0x1000);
            return static_cast<int>(fl);
        }
    }
}
RE_HOOK(0x4b3ba0, c1m3_state_update_4b3ba0, "56 8b 74 24 0c 57 8b 46 5c 83 f8 04");

// Mission C2M6: Figur Alexander Bishop anlegen (+0xf4 Objekt, +0xe8 Kennung)
// FUNCTION: STTA 0x4ba840
int __cdecl c2m6_create_bishop_4ba840(void* p) {
    return c2m6_spawn_unit(p, 0x80, 0x6e, 7, 0x570394, 0x5b7b50, 0x56f320, 0xf4, 0xe8);
}
RE_HOOK(0x4ba840, c2m6_create_bishop_4ba840, "e8 7b 05 fe ff 6a 00");

// Mission C2M6: Figur Juanita Chaplin anlegen (+0xf8 Objekt, +0xec Kennung)
// FUNCTION: STTA 0x4ba890
int __cdecl c2m6_create_chaplin_4ba890(void* p) {
    return c2m6_spawn_unit(p, 0xd3, 0x74, 8, 0x5703a8, 0x56f330, 0x56f340, 0xf8, 0xec);
}
RE_HOOK(0x4ba890, c2m6_create_chaplin_4ba890, "e8 2b 05 fe ff 6a 00");

// Mission C2M6: Figur Dimitri Kursov anlegen (+0xfc Objekt, +0xf0 Kennung)
// FUNCTION: STTA 0x4ba8e0
int __cdecl c2m6_create_dimitri_4ba8e0(void* p) {
    return c2m6_spawn_unit(p, 0x7c, 0x71, 4, 0x5703b8, 0x56f350, 0x56f360, 0xfc, 0xf0);
}
RE_HOOK(0x4ba8e0, c2m6_create_dimitri_4ba8e0, "e8 db 04 fe ff 6a 00");

// FUNCTION: STTA 0x4ba720
int __cdecl c2m6_activate_unit_e8_f4_4ba720(void* p) {
    return c2m6_activate_unit(p, 0xe8, 0xf4, 1);
}
RE_HOOK(0x4ba720, c2m6_activate_unit_e8_f4_4ba720, "56 8b 74 24 08 8b 86 e8 00 00 00");

// FUNCTION: STTA 0x4ba780
int __cdecl c2m6_activate_unit_ec_f8_4ba780(void* p) {
    return c2m6_activate_unit(p, 0xec, 0xf8, 2);
}
RE_HOOK(0x4ba780, c2m6_activate_unit_ec_f8_4ba780, "56 8b 74 24 08 8b 86 ec 00 00 00");

// FUNCTION: STTA 0x4ba7e0
int __cdecl c2m6_activate_unit_f0_fc_4ba7e0(void* p) {
    return c2m6_activate_unit(p, 0xf0, 0xfc, 4);
}
RE_HOOK(0x4ba7e0, c2m6_activate_unit_f0_fc_4ba7e0, "56 8b 74 24 08 8b 86 f0 00 00 00");

// Mission C2M6: Felsbrocken-Objekt laden (0x545d20 mit Pfad, 0x5400b0), in +0x124 ablegen, dort Bit 0x40 in +0xc setzen
// FUNCTION: STTA 0x4ba1f0
int __cdecl c2m6_create_volcrock_4ba1f0(void* p) {
    int v[8] = {0, 0, 0, 0, 0, 0, 0x3f800000, 0x3f800000};
    int out = 0;
    file_load_dispatch_wrapper_545d20(w_str(0x57032c), display_get(), &out, 0x3f266666);
    const int r = dynamic_object_create_5400b0(global_5b7f14_get(), out, 0, 0, v, 0);
    at<int>(p, 0x124) = r;
    if (r != 0) at<uint32_t>(x7_ptr(r), 0xc) |= 0x40;
    return r;
}
RE_HOOK(0x4ba1f0, c2m6_create_volcrock_4ba1f0, "83 ec 24 8d 44 24 00 68 66 66 26 3f");

// Mission C2M6: Figuren und Felsbrocken anlegen
// FUNCTION: STTA 0x4b9bb0
int __cdecl c2m6_create_in_game_units_4b9bb0(void* p) {
    bt_log(w_str(0x5700c4));
    c2m6_create_bishop_4ba840(p);
    c2m6_create_chaplin_4ba890(p);
    c2m6_create_dimitri_4ba8e0(p);
    return c2m6_create_volcrock_4ba1f0(p);
}
RE_HOOK(0x4b9bb0, c2m6_create_in_game_units_4b9bb0, "56 68 c4 00 57 00");

// Block aus globaler Struktur 0x5b859c auf Modus 3 / Wert 0xc0 setzen und 0x4f18b0 mit Konstanten aufrufen. Ohne
// Struktur 0.
// FUNCTION: STTA 0x4bacd0
int __cdecl global_5b859c_setup_mode3_4bacd0() {
    void* const g = global_5b859c_addr();
    if (g == nullptr) return 0;
    at<int>(g, 0x68) = 3;
    at<int>(g, 0) = 0xc0;
    return camera_control_setup_4f18b0(x7_ptr(0x56f254), x7_ptr(0x56f2a0), x7_ptr(0x56f260), x7_ptr(0x56f2b0),
                                       0x41700000);
}
RE_HOOK(0x4bacd0, global_5b859c_setup_mode3_4bacd0, "e8 4b 71 03 00 85 c0");

// Mission C2M3: Name aus Format 0x56477c in den Baum 0x5b7f14 suchen und Bit 8 in +0x20 setzen. Rückgabe wie EAX
// (Eintrag oder 0).
// FUNCTION: STTA 0x4bcc50
int __cdecl c2m3_shield_flag8_set_4bcc50() {
    char buf[0x28];
    crt_sprintf(buf, w_str(0x56477c), w_str(0x570ed8));
    void* const e = tree_find_by_key_field_ec_54a410(reinterpret_cast<uint8_t*>(x7_ptr(global_5b7f14_get())), buf);
    if (e != nullptr) at<uint32_t>(e, 0x20) |= 8;
    return reinterpret_cast<int>(e);
}
RE_HOOK(0x4bcc50, c2m3_shield_flag8_set_4bcc50, "83 ec 28 8d 44 24 00");

// Mission C2M6: Vulkan-Ausbruch beginnen. Bit 0x8000 in +0, Sound 0x115 (+0xd0), globale Struktur 0x5b859c auf Modus 0
// / 0xc0 und 0x4f18b0 mit Konstanten.
// FUNCTION: STTA 0x4ba090
int __cdecl c2m6_begin_volcano_eruption_4ba090(int a, void* p) {
    bt_log(w_str(0x570274));
    at<uint32_t>(p, 0) |= 0x8000;
    const int s = sound_play_slot_plain_4f4870(0x115, global_5b7f18_get() + 0x18);
    if (s != -1) {
        bt_log(w_str(0x57023c), s);
        at<int>(p, 0xd0) = s;
        sound_set_entry_value_4f5410(s, a);
    }
    void* const g = global_5b859c_addr();
    at<int>(g, 0x68) = 0;
    at<int>(g, 0) = 0xc0;
    return camera_control_setup_4f18b0(x7_ptr(0x56f230), x7_ptr(0x56f270), x7_ptr(0x56f23c), x7_ptr(0x56f280),
                                       0x41180000);
}
RE_HOOK(0x4ba090, c2m6_begin_volcano_eruption_4ba090, "56 57 68 74 02 57 00");

// Mission C2M6: Vulkan bricht aus. Sound 0x116 (+0xd4), danach Nachrichten über 0x4baa80 (Modus 0).
// FUNCTION: STTA 0x4ba120
int __cdecl c2m6_volcano_erupts_4ba120(int a, void* p) {
    bt_log(w_str(0x5702c4));
    const int s = sound_play_slot_plain_4f4870(0x116, global_5b7f18_get() + 0x18);
    if (s != -1) {
        bt_log(w_str(0x570294), s);
        at<int>(p, 0xd4) = s;
        sound_set_entry_value_4f5410(s, a);
    }
    return msgs_1914_1915_4baa80(p, 0);
}
RE_HOOK(0x4ba120, c2m6_volcano_erupts_4ba120, "56 57 68 c4 02 57 00");

// Mission C2M6: Missionsbeginn. Eintrag 0x4ba1a0 mit Name aus 0x56fe20, Tabelleneintrag aus +0xc, drei Sounds 0x119 (ab
// +0xdc) aus 0x56f3c0 (Schritt 0xc), +0xac = 1, Text 0x31a, +0x8c = 0.
// FUNCTION: STTA 0x4b9530
int __cdecl c2m6_begin_mission_4b9530(int a, void* p) {
    (void)a;
    bt_log(w_str(0x56fe28));
    c2m6_bridge_links_4ba1a0_p(w_str(0x56fe20), 1);
    at<int>(p, 0x38) = table_instance_new_1f_51ba50(at<int>(p, 0xc), 0, 0);
    int i = 0;
    for (uint32_t s = 0x56f3c0; s < 0x56f3e4; s += 0xc, ++i)
        at<int>(p, 0xdc + i * 4) = sound_play_slot_plain_4f4870(0x119, static_cast<int>(s));
    at<int>(p, 0xac) = 1;
    const int r = send_72b_4add70(locale_get_string_offset(0x31a, 1), 1);
    at<int>(p, 0x8c) = 0;
    return r;
}
RE_HOOK(0x4b9530, c2m6_begin_mission_4b9530, "53 56 57 68 28 fe 56 00");

// Mission C2M6: Vulkangrollen. Ohne Bit 1 in +4 Nachricht 0x637 mit Struktur (Position aus 0x5b7f18+0x18, 3.0, 1.0,
// 500.0, 50) an 0x5b7ecc, dann Sound 0x115 über 0x4b48b0 nach +0xcc.
// FUNCTION: STTA 0x4b9fe0
int __cdecl c2m6_volcano_rumble_4b9fe0(int a, void* p) {
    bt_log(w_str(0x570224));
    if ((at<uint8_t>(p, 4) & 1) == 0) {
        int l[8] = {};
        l[5] = 1;
        l[4] = 0x40400000;
        l[3] = 0x3f800000;
        l[6] = 0x43fa0000;
        l[7] = 0x32;
        void* const g = x7_ptr(global_5b7f18_get());
        l[0] = at<int>(g, 0x18);
        l[1] = at<int>(g, 0x1c);
        l[2] = at<int>(g, 0x20);
        input_dispatch(global_5b7ecc_get(), 0x637, reinterpret_cast<int>(l), 0);
    }
    const int r = sound_entry_find_play_4b48b0(a, reinterpret_cast<int>(p), 0x115, nullptr, 0x56f2c0, 0);
    at<int>(p, 0xcc) = r;
    return r;
}
RE_HOOK(0x4b9fe0, c2m6_volcano_rumble_4b9fe0, "83 ec 20 56 68 24 02 57 00");

// Mission C2M6: Feuerball starten (einmalig über Bit 0x20000). Zufallsindex 0..17 nach +0x13c, Richtung +0x128 aus der
// Differenz der Tabellen 0x56f568 und 0x56f3e8 (je 12 Byte), normalisiert (Länge nach +0x134), Objekt +0x124 an den
// Startpunkt, Sound 0x118 nach +0xd8, +0x9c = 0. Rückgabe wie EAX.
// FUNCTION: STTA 0x4ba290
int __cdecl c2m6_start_fire_ball_4ba290(int a, void* p) {
    (void)a;
    bt_log(w_str(0x570364));
    uint32_t& flags = at<uint32_t>(p, 0);
    if ((flags & 0x20000) != 0) return static_cast<int>(flags);
    flags |= 0x20000;
    const int idx = crt_rand_54e0bf() % 0x12;
    at<int>(p, 0x13c) = idx;
    bt_log(w_str(0x570348), idx);
    const float* const t1 = &g_table_56f3e8[idx * 3];
    const float* const t2 = &g_table_56f568[idx * 3];
    at<float>(p, 0x128) = t2[0] - t1[0];
    at<float>(p, 0x12c) = t2[1] - t1[1];
    at<float>(p, 0x130) = t2[2] - t1[2];
    at<float>(p, 0x134) = static_cast<float>(vec3_normalize_53ca50(&at<float>(p, 0x128)));
    const int obj = at<int>(p, 0x124);
    if (obj != 0) {
        void* const o = x7_ptr(obj);
        at<uint32_t>(o, 0xc) &= 0xffffffbfu;
        memcpy(static_cast<uint8_t*>(o) + 0x18, t1, 12);
    }
    const int s = sound_play_plain_volume_4f4c10(0x118, t1);
    at<int>(p, 0xd8) = s;
    at<int>(p, 0x9c) = 0;
    return s;
}
RE_HOOK(0x4ba290, c2m6_start_fire_ball_4ba290, "56 68 64 03 57 00");

// Mission C2M6: Feuerball bewegen. t = +0x9c begrenzt auf 0x56f6e8, v = 1 - (grenze - t) / grenze, auf 0..1 geklemmt;
// Position des Objekts +0x124 = Richtung * Länge * v + Startpunkt. Ab v > Konstante 0x55c858 zusätzlich 0x4ba4c0; Sound
// +0xd8 an die Position binden. Rückgabe wie EAX.
// FUNCTION: STTA 0x4ba3a0
int __cdecl c2m6_fire_ball_update_4ba3a0(int a, void* p) {
    const int obj = at<int>(p, 0x124);
    if (obj == 0) return 0;
    float x = at<float>(p, 0x9c);
    if (x > g_float_56f6e8) x = g_float_56f6e8;
    float v = g_float_one - (g_float_56f6e8 - x) / g_float_56f6e8;
    if (!(v >= g_volume_min))
        v = g_volume_min;
    else if (v > g_float_one)
        v = g_float_one;
    const int idx = at<int>(p, 0x13c);
    void* const o = x7_ptr(obj);
    at<float>(o, 0x18) = at<float>(p, 0x128) * at<float>(p, 0x134) * v + g_table_56f3e8[idx * 3];
    at<float>(o, 0x1c) = at<float>(p, 0x12c) * at<float>(p, 0x134) * v + g_table_56f3e8[idx * 3 + 1];
    at<float>(o, 0x20) = at<float>(p, 0x130) * at<float>(p, 0x134) * v + g_table_56f3e8[idx * 3 + 2];
    if (v > g_float_55c858) fn_4ba4c0(a, p);
    const int snd = at<int>(p, 0xd8);
    if (snd == -1) return -1;
    return reinterpret_cast<int>(sound_set_entry_vec3_4f55d0(
        snd, reinterpret_cast<const int*>(static_cast<uint8_t*>(x7_ptr(at<int>(p, 0x124))) + 0x18)));
}
RE_HOOK(0x4ba3a0, c2m6_fire_ball_update_4ba3a0, "56 8b 74 24 0c 8b 8e 24 01 00 00");

// Spieler-Einheit (Nachricht 0x11b an 0x5b7ec4): nur ohne passende Einheit (0x497ba0 mit 0x1004000 / 0x10000000 liefert
// 0) +0x4c = Tabelleneintrag aus +0x38, +0xd0 = 4, +4 = 0, +0x50 = 5, danach 0x4f2350. Ohne Antwort +0x90 = 0, +0x4c
// wie oben, +0x50 = 5. Rückgabe wie EAX.
// FUNCTION: STTA 0x4b6580
int __cdecl check_player_unit_set_state_4b6580(void* p) {
    const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (r != 0) {
        const int c = unit_count_flag_filter_497ba0(at<int>(x7_ptr(r), 8), 0x1004000, 0x10000000);
        if (c != 0) return c;
        at<int>(p, 0x4c) = table_instance_new_1f_51ba50(at<int>(p, 0x38), 0, 0);
        at<int>(p, 0xd0) = 4;
        at<int>(p, 4) = 0;
        at<int>(p, 0x50) = 5;
        return sound_stream_close_then_play_8_4f2350();
    }
    at<int>(p, 0x90) = 0;
    const int t = table_instance_new_1f_51ba50(at<int>(p, 0x38), 0, 0);
    at<int>(p, 0x4c) = t;
    at<int>(p, 0x50) = 5;
    return t;
}
RE_HOOK(0x4b6580, check_player_unit_set_state_4b6580, "56 6a 00 6a 00 68 1b 01 00 00");

// Wie 0x4b6580, andere Felder: Ergebnis des Zählens nach +0x1f4, Tabelleneintrag aus +0xd8 nach +0x128, +0x328 =
// 0x41880000 (17.0), +0x138 = 0xd. Rückgabe wie EAX.
// FUNCTION: STTA 0x4bcd10
int __cdecl check_player_unit_set_state_1f4_4bcd10(void* p) {
    int ret;
    const int r = input_dispatch(global_5b7ec4_get(), 0x11b, 0, 0);
    if (r != 0) {
        const int c = unit_count_flag_filter_497ba0(at<int>(x7_ptr(r), 8), 0x1004000, 0x10000000);
        at<int>(p, 0x1f4) = c;
        if (c != 0) return c;
        ret = table_instance_new_1f_51ba50(at<int>(p, 0xd8), 0, 0);
        at<int>(p, 0x128) = ret;
        ret = sound_stream_close_then_play_8_4f2350();
    } else {
        at<int>(p, 0x1f4) = 0;
        ret = table_instance_new_1f_51ba50(at<int>(p, 0xd8), 0, 0);
        at<int>(p, 0x128) = ret;
    }
    at<int>(p, 0x328) = 0x41880000;
    at<int>(p, 0x138) = 0xd;
    return ret;
}
RE_HOOK(0x4bcd10, check_player_unit_set_state_1f4_4bcd10, "56 6a 00 6a 00 68 1b 01 00 00");

// Figur Alexander Bishop anlegen (Richtungsvektor 0, 1, 0, Flag 1) und in +0x220 / +0x218 / +0x21c / +0x228 eintragen,
// Flags +0x18 |= 0x10600000. Rückgabe wie EAX (Eintrag der Antwort).
// FUNCTION: STTA 0x4bd6e0
int __cdecl create_bishop_unit_4bd6e0(void* p) {
    const void* const sender = send_11b_49adc0();
    const uint32_t zero[3] = {0, 0, 0};
    const uint32_t dir[3] = {0, 0x3f800000, 0};
    const int r = fn_4f2740(0x80, 0x6e, 7, w_str(0x570394), zero, dir, sender, 1, 1, 0);
    at<int>(p, 0x220) = r;
    at<int>(p, 0x228) = 1;
    const int e = send_11a_49ad60(at<int>(x7_ptr(r), 0x40));
    at<int>(p, 0x218) = e;
    at<int>(p, 0x21c) = at<int>(x7_ptr(e), 0x10);
    at<uint32_t>(x7_ptr(e), 0x18) |= 0x10600000;
    return e;
}
RE_HOOK(0x4bd6e0, create_bishop_unit_4bd6e0, "83 ec 18 56 e8 d7 d6 fd ff");

// Typ-Icons laden: Datei 0x56665c, Liste 0x56d448; für jede der 214 Zeilen (je 0x9c Byte) der Tabelle 0x5b7b3c +0x20 =
// -1, bei Fund eines Kindes mit dem Namen des Typs (+0x30 != 0) dessen Index eintragen, Kind löschen. Rückgabe 1.
// FUNCTION: STTA 0x4b08e0
int __cdecl unit_type_icons_load_4b08e0() {
    void* const root = fn_53a030(w_str(0x56665c), display_get(), 1);
    void* const list = list_4_find_by_name_539ed0(root, w_str(0x56d448));
    int off = 0;
    int i = 0;
    do {
        uint8_t* const row = global_5b7b3c_get() + off;
        at<int>(row, 0x20) = -1;
        int idx = 0;
        const char* const name = at<const char*>(x7_ptr(unit_type_entry(i)), 0);
        void* const child = child_find_by_name_539f70(list, name, &idx);
        if (child != nullptr) {
            if (at<uint32_t>(child, 0x30) != 0) at<int>(row, 0x20) = idx;
            list_delete(child);
        }
        off += 0x9c;
        ++i;
    } while (off < 0x8268);
    object_with_children_free_539ca0(root);
    return 1;
}
RE_HOOK(0x4b08e0, unit_type_icons_load_4b08e0, "83 ec 08 53 55 56 57 6a 01");

// Z-Wert (+8) des Punkts p auf den Boden anheben: Höhenzelle über 0x544540 vorbereiten, dann Strahl nach unten (0, 0,
// -1) von (x, y, z + Konstante) über 0x549420 (Länge 1000); liegt der Treffer höher als +8, wird er übernommen.
// Rückgabe wie EAX.
// FUNCTION: STTA 0x4b5360
int __cdecl object_raise_z_to_ground_4b5360(void* p) {
    const float dir[3] = {0.0f, 0.0f, -1.0f};
    grid_tri_height_544540(global_5b7f14_get(), reinterpret_cast<float*>(p));
    float pos[3];
    pos[0] = at<float>(p, 0);
    pos[1] = at<float>(p, 4);
    pos[2] = at<float>(p, 8) + g_float_55c4b0;
    float far_dist = 1000000.0f;
    float out[3] = {0.0f, 0.0f, 0.0f};  // Trefferpunkt x, y, z
    const int r = ray_sphere_tree_trace_549420(global_5b7f14_get(), pos, dir, 1000.0f, out, &far_dist);
    if (r != 0 && out[2] > at<float>(p, 8)) at<float>(p, 8) = out[2];
    return r;
}
RE_HOOK(0x4b5360, object_raise_z_to_ground_4b5360, "83 ec 24 56 8b 74 24 2c 56");

// Mission C1M3: Einheiten anlegen. 0x4b4c50 für 0 bis 5; dann für jede der sechs Einträge ab +0xec: Kennung aus +0x40
// des Objekts, Eintrag in Liste +0xcc (Zähler +0xe4), Nachrichten 0x225 (1), 0x226, 0x41c (0xc0000), 0x41e (1), Flags
// &= 0xef3fffff, +0x84 mit Tabelle 0x56e040 multipliziert; zum Schluss 0x4b4a20.
// FUNCTION: STTA 0x4b4070
int __cdecl c1m3_create_in_game_units_4b4070(void* p) {
    bt_log(w_str(0x56e784));
    for (int i = 0; i < 6; ++i) fn_4b4c50(p, i);
    for (int i = 0; i < 6; ++i) {
        const int u = at<int>(p, 0xec + i * 4);
        if (u == 0) continue;
        const int e = send_11a_49ad60(at<int>(x7_ptr(u), 0x40));
        if (e == 0) continue;
        void* const ep = x7_ptr(e);
        const int n = at<int>(p, 0xe4);
        at<int>(p, 0xcc + n * 4) = at<int>(ep, 0x10);
        at<int>(p, 0xe4) = n + 1;
        input_dispatch(at<int>(ep, 0xcc), 0x225, 1, 0);
        input_dispatch(at<int>(ep, 0xcc), 0x226, 0, 0);
        input_dispatch(at<int>(ep, 0xcc), 0x41c, 0xc0000, 0);
        input_dispatch(at<int>(ep, 0xcc), 0x41e, 1, 0);
        at<uint32_t>(ep, 0x18) &= 0xef3fffffu;
        at<float>(ep, 0x84) = g_table_56e040[i] * at<float>(ep, 0x84);
    }
    return computer_fetch_4_113_4b4a20(p);
}
RE_HOOK(0x4b4070, c1m3_create_in_game_units_4b4070, "53 55 56 57 68 84 e7 56 00");

// ---- Welle 15, Paket 5: Einheitenattribute, Truppen am Ort, Mission C1M3, Transporter ----

namespace {
auto* const set_flag1_send_1713_4e8340 = re::orig<uint32_t* __cdecl(int, uint32_t*, int)>(0x4e8340);
auto* const list_entry_clear_flag20_4f9c90 = re::orig<int __cdecl(int)>(0x4f9c90);
auto* const sound_stream_close_if_enabled_4f51c0 = re::orig<int __cdecl(int)>(0x4f51c0);
auto* const table_entry_flag4_set_4f2d00 = re::orig<int __cdecl(int)>(0x4f2d00);
auto* const missioncont_unlock_rzone_4f3180 = re::orig<int __cdecl(int)>(0x4f3180);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const strcpy_at_100_49b310 = re::orig<int __cdecl(int, const char*)>(0x49b310);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const sample_stop_4f4c70 = re::orig<void __cdecl(int)>(0x4f4c70);
const double& g_double_55c800 = re::global<const double>(0x55c800);
}  // namespace

// Einheitenattribute laden: Tabelle 0x8268 Byte (214 Zeilen zu 0x9c) vom Heap 0x869f38; units/st_db_attr.txt (0x56b4b0,
// Modus 0x560a74) zeilenweise lesen (0x54e4e8 je Zeichen), Kennung per sscanf (0x56b4ac); Zeilen mit 0x563db0 (strstr)
// überspringen. Leere Zeile oder weniger als 0x1d Felder aus Format 0x56b428: Ende. Neue Kennung belegt die Zeile
// (Kennung, +0x94, +4/+8 = 0, Listen +0x8c/+0x84), dann 30 Dwords nach +0xc. Rückgabe Tabelle. 1:1 aus dem
// Maschinencode (sscanf mit 37 Zielen).
// FUNCTION: STTA 0x4b0980
__declspec(naked) int __cdecl fn_4b0980() {
    __asm {
        mov eax, dword ptr ds:[0x869f38]
        sub esp, 0x8a4
        push ebx
        push ebp
        push edi
        push 0x8268
        push eax
        mov eax, 0x5323e0
        call eax  // heap_alloc_zero
        push 0x560a74
        push 0x56b4b0
        mov ebp, eax
        mov eax, 0x54d674
        call eax  // crt_fopen
        mov ebx, eax
        xor edi, edi
        add esp, 0x10
        cmp ebx, edi
        jz L_4b0c23
        push esi
        mov dword ptr [esp + 0x14], 0xffffffff
    L_4b09c2:
        push ebx
        xor esi, esi
        mov eax, 0x54e4e8
        call eax  // FUN_0054e4e8
        add esp, 0x4
        cmp eax, -0x1
        jz L_4b09ed
    L_4b09d2:
        cmp eax, 0xa
        jz L_4b09ed
        mov byte ptr [esp + esi*1 + 0xb4], al
        push ebx
        inc esi
        mov eax, 0x54e4e8
        call eax  // FUN_0054e4e8
        add esp, 0x4
        cmp eax, -0x1
        jnz L_4b09d2
    L_4b09ed:
        lea ecx, [esp + 0x10]
        lea edx, [esp + 0xb4]
        push ecx
        push 0x56b4ac
        push edx
        mov byte ptr [esp + esi*1 + 0xc0], 0x0
        mov eax, 0x54d6d9
        call eax  // FUN_0054d6d9
        lea eax, [esp + 0xc0]
        push 0x563db0
        push eax
        mov eax, 0x54d710
        call eax  // FUN_0054d710
        add esp, 0x14
        test eax, eax
        jnz L_4b09c2
        cmp esi, edi
        jle L_4b0c0d
        lea ecx, [esp + 0x38]
        lea edx, [esp + 0x34]
        push ecx
        lea eax, [esp + 0x34]
        push edx
        lea ecx, [esp + 0x34]
        push eax
        lea edx, [esp + 0x34]
        push ecx
        lea eax, [esp + 0x34]
        push edx
        lea ecx, [esp + 0x34]
        push eax
        lea edx, [esp + 0x34]
        push ecx
        lea eax, [esp + 0x34]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xd0]
        push eax
        lea edx, [esp + 0xd0]
        push ecx
        lea eax, [esp + 0xd0]
        push edx
        lea ecx, [esp + 0xcc]
        push eax
        lea edx, [esp + 0xcc]
        push ecx
        lea eax, [esp + 0xcc]
        push edx
        lea ecx, [esp + 0x9c]
        push eax
        push ecx
        lea edx, [esp + 0x148]
        push 0x56b428
        push edx
        mov eax, 0x54d6d9
        call eax  // FUN_0054d6d9
        add esp, 0x9c
        cmp eax, 0x1d
        jc L_4b0c0d
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        cmp eax, ecx
        mov dword ptr [esp + 0x50], 0xffffffff
        jz L_4b0beb
        lea ecx, [eax + eax*4]
        shl ecx, 0x3
        sub ecx, eax
        mov dword ptr [ebp + ecx*4], eax
        mov eax, dword ptr [esp + 0x10]
        lea edx, [eax + eax*4]
        shl edx, 0x3
        sub edx, eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [ebp + edx*4 + 0x94], eax
        mov eax, dword ptr [esp + 0x10]
        lea ecx, [eax + eax*4]
        shl ecx, 0x3
        sub ecx, eax
        mov dword ptr [ebp + ecx*4 + 0x8], edi
        mov eax, dword ptr [esp + 0x10]
        lea edx, [eax + eax*4]
        shl edx, 0x3
        sub edx, eax
        mov dword ptr [ebp + edx*4 + 0x4], edi
        mov eax, dword ptr [esp + 0x10]
        lea ecx, [eax + eax*4]
        shl ecx, 0x3
        sub ecx, eax
        lea edx, [ebp + ecx*4 + 0x8c]
        push edx
        mov eax, 0x53bf30
        call eax  // list_init
        mov eax, dword ptr [esp + 0x14]
        lea ecx, [eax + eax*4]
        shl ecx, 0x3
        sub ecx, eax
        lea edx, [ebp + ecx*4 + 0x84]
        push edx
        mov eax, 0x53bf30
        call eax  // list_init
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x8
    L_4b0beb:
        lea ecx, [eax + eax*4]
        lea esi, [esp + 0x3c]
        shl ecx, 0x3
        sub ecx, eax
        mov dword ptr [esp + 0x14], eax
        lea edi, [ebp + ecx*4 + 0xc]
        mov ecx, 0x1e
        rep movsd
        xor edi, edi
        jmp L_4b09c2
    L_4b0c0d:
        push ebx
        mov eax, 0x54d5fe
        call eax  // crt_fclose
        add esp, 0x4
        mov eax, ebp
        pop esi
        pop edi
        pop ebp
        pop ebx
        add esp, 0x8a4
        ret
    L_4b0c23:
        mov eax, ebp
        pop edi
        pop ebp
        pop ebx
        add esp, 0x8a4
        ret
    }
}
RE_HOOK(0x4b0980, fn_4b0980, "a1 38 9f 86 00 81 ec a4 08 00 00");

// Drei Trooper (Vorlage 0x7a/0x17, Name "Trooper" 0x56deb8, Richtung (0, 1, 0), Besitzer 0x49adc0) um pos herum
// anlegen: Versatz (0, 0), (2.5, 0), (2.5, 2.5) (Fälle 0 bis 2 der Sprungtabelle 0x4b2f60); pos wird dabei
// überschrieben (zuletzt der dritte Ort). Erster Parameter unbenutzt. Objekte nach objs[i], Kennungen (+0x40) nach
// ids[i]. Je Einheit +0x84 halbieren (0x55c800), Nachricht 0x23c an +0xcc mit 0xac (rand % 3 == 0 oder 1) bzw. 0xac und
// 0xb9 (== 2), Flags +0x18 &= 0xef1fffff, Nachricht 0x13 (pos) an +0xc8. Rückgabe wie EAX.
// FUNCTION: STTA 0x4b2db0
int __cdecl spawn_three_troopers_4b2db0(int, float* pos, int* ids, int* objs) {
    const float x = pos[0];
    const float y = pos[1];
    const float z = pos[2];
    uint8_t* const owner = send_11b_49adc0();
    static const float dx[3] = {0.0f, 2.5f, 2.5f};
    static const float dy[3] = {0.0f, 0.0f, 2.5f};
    int r = 0;
    for (int i = 0; i < 3; ++i) {
        pos[0] = x + dx[i];
        pos[1] = y + dy[i];
        pos[2] = z;
        const float dir[3] = {0.0f, 1.0f, 0.0f};
        const int obj = fn_4f2740(0x7a, 0x17, 0, w_str(0x56deb8), pos, dir, owner, 0, 1, 0);
        objs[i] = obj;
        const int id = at<int>(x7_ptr(obj), 0x40);
        ids[i] = id;
        void* const u = x7_ptr(send_11a_49ad60(id));
        at<float>(u, 0x84) = static_cast<float>(static_cast<double>(at<float>(u, 0x84)) * g_double_55c800);
        const int pick = crt_rand_54e0bf() % 3;
        if (pick == 0 || pick == 1) {
            input_dispatch(at<int>(u, 0xcc), 0x23c, 0xac, 0);
        } else {
            if (pick == 2) input_dispatch(at<int>(u, 0xcc), 0x23c, 0xac, 0);
            input_dispatch(at<int>(u, 0xcc), 0x23c, 0xb9, 0);
        }
        at<uint32_t>(u, 0x18) &= 0xef1fffffu;
        r = input_dispatch(at<int>(u, 0xc8), 0x13, reinterpret_cast<int>(pos), 0);
    }
    return r;
}
RE_HOOK(0x4b2db0, spawn_three_troopers_4b2db0, "83 ec 1c 53 55 56 57");

// Mission C1M3: Ereignis ev (Bitwert) melden (bt_log), Bit in p[0] setzen und auslösen. 4, 0x10, 0x20, 0x80: Dialog
// über 0x4e8340 (Daten 0x56dec0, 0x56df08, 0x56df20, 0x56def0); 8: alle Verwundeten gefunden, Eintrag p[0x20] freigeben
// (0x4f9c90), ohne Bit 0x40 Dialog 0x56ded8; 0x100: Kamera (0x4f9ce0), 0x4f9d90, Musik 0xc aus, 7 an,
// 0x4f2d00(p[0x5b]); 0x200: p[7] = 0x51ba50(p[4]); 0x400: 0x4f3180(p[0x5b]); 0x800: p[8] = 0x51ba50(p[5]), Siegesmusik;
// 0x1000: Nachricht 0x924 (1, 5) an global_5b7e88, Zustand p[0x17] nach p[0x18], p[0x17] = 5. Außer bei 0x200 und 0x400
// danach p[0x13] = 0. Fälle unter 0x100 aus den Tabellen 0x4b3fe8 / 0x4b3fd0. Rückgabe wie EAX: Ergebnis des letzten
// Aufrufs, bei 0x1000 der alte Zustand, bei unbekanntem ev ev - 4 (unter 0x100) bzw. ev.
// FUNCTION: STTA 0x4b3d30
int __cdecl fn_4b3d30(int a, void* pv, int ev) {
    uint32_t* const p = static_cast<uint32_t*>(pv);
    const uint32_t e = static_cast<uint32_t>(ev);
    auto dialog = [&](uint32_t log, uint32_t bit, uint32_t data) {
        bt_log(w_str(log));
        p[0] |= bit;
        const int r = reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, static_cast<int>(data)));
        p[0x13] = 0;
        return r;
    };
    switch (e) {
        case 4:
            return dialog(0x56e768, 4, 0x56dec0);
        case 8: {
            bt_log(w_str(0x56e744));
            p[0] |= 8;
            const int r = list_entry_clear_flag20_4f9c90(static_cast<int>(p[0x20]));
            if ((p[0] & 0x40) != 0) {
                p[0x13] = 0;
                return static_cast<int>((static_cast<uint32_t>(r) & 0xffffff00u) | (p[0] & 0xffu));
            }
            bt_log(w_str(0x56e728));
            const int s = reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, 0x56ded8));
            p[0x13] = 0;
            return s;
        }
        case 0x10:
            return dialog(0x56e70c, 0x10, 0x56df08);
        case 0x20:
            return dialog(0x56e6f0, 0x20, 0x56df20);
        case 0x80:
            return dialog(0x56e6d4, 0x80, 0x56def0);
        case 0x100: {
            bt_log(w_str(0x56e6b4));
            p[0] |= 0x100;
            set_view_params_4f9ce0(0x43520000, 0, 0, 1, static_cast<int>(0xffff0000u));
            send_b1d_via_5b7efc_4f9d90();
            sound_stream_close_if_enabled_4f51c0(0xc);
            sound_stream_play_4f5260(7);
            const int r = table_entry_flag4_set_4f2d00(static_cast<int>(p[0x5b]));
            p[0x13] = 0;
            return r;
        }
        case 0x200: {
            bt_log(w_str(0x56e674));
            p[0] |= 0x200;
            const int r = table_instance_new_1f_51ba50(static_cast<int>(p[4]), 0, 0);
            p[7] = static_cast<uint32_t>(r);
            return r;
        }
        case 0x400:
            bt_log(w_str(0x56e694));
            p[0] |= 0x400;
            return missioncont_unlock_rzone_4f3180(static_cast<int>(p[0x5b]));
        case 0x800: {
            bt_log(w_str(0x56e658));
            p[0] |= 0x800;
            p[8] = static_cast<uint32_t>(table_instance_new_1f_51ba50(static_cast<int>(p[5]), 0, 0));
            bt_log(w_str(0x56e63c));
            sound_stream_close_if_enabled_4f51c0(7);
            const int r = sound_stream_close_then_play_8_4f2350();
            p[0x13] = 0;
            return r;
        }
        case 0x1000: {
            bt_log(w_str(0x56e620));
            p[0] |= 0x1000;
            input_dispatch(global_5b7e88_get(), 0x924, 1, 5);
            const uint32_t old = p[0x17];
            p[0x18] = old;
            p[0x17] = 5;
            p[0x13] = 0;
            return static_cast<int>(old);
        }
        default:
            return e < 0x100 ? ev - 4 : ev;
    }
}
RE_HOOK(0x4b3d30, fn_4b3d30, "8b 44 24 0c 56 3d 00 01 00 00");

// Mission C1M3: Einheit i (0 bis 5, Fälle aus der Sprungtabelle 0x4b4e6c) über 0x4f2740 anlegen (Vorlage, Typ,
// Variante, Datenpaar 0x56dfb0.. / 0x56dff8.., Besitzer 0x49adc0, letzter Wert 0x9c bei 0 und 0xac bei 5), nach
// p+0xec+4i; Bit 2 in +0x44 löschen, Kennung +0x40 nach p+0xcc+4i, Eintrag (0x49ad60) bekommt den Rangnamen aus
// 0x56df94[i] (0x49b310). Rückgabe wie EAX.
// FUNCTION: STTA 0x4b4c50
int __cdecl fn_4b4c50(void* p, int i) {
    struct Spec {
        int kind;
        int type;
        int variant;
        uint32_t a;
        uint32_t b;
        int last;
    };
    static const Spec specs[6] = {{0x7a, 0x1c, 2, 0x56dfb0, 0x56dff8, 0x9c}, {0x78, 0x1d, 0, 0x56dfbc, 0x56e004, 0},
                                  {0x7a, 0x1e, 0, 0x56dfc8, 0x56e010, 0},    {0x7a, 0x1f, 0, 0x56dfd4, 0x56e01c, 0},
                                  {0x7a, 0x20, 0, 0x56dfe0, 0x56e028, 0},    {0x7a, 0x21, 3, 0x56dfec, 0x56e034, 0xac}};
    uint8_t* const owner = send_11b_49adc0();
    if (static_cast<uint32_t>(i) > 5) return reinterpret_cast<int>(owner);
    const Spec& s = specs[i];
    const int obj = fn_4f2740(s.kind, s.type, s.variant, nullptr, reinterpret_cast<const void*>(s.a),
                              reinterpret_cast<const void*>(s.b), owner, 0, 1, s.last);
    at<int>(p, 0xec + i * 4) = obj;
    if (obj == 0) return 0;
    at<uint32_t>(x7_ptr(obj), 0x44) &= 0xfffffffbu;
    const int o = at<int>(p, 0xec + i * 4);
    at<int>(p, 0xcc + i * 4) = at<int>(x7_ptr(o), 0x40);
    if (o == 0) return 0;
    const int u = send_11a_49ad60(at<int>(x7_ptr(o), 0x40));
    if (u == 0) return 0;
    return strcpy_at_100_49b310(u, *reinterpret_cast<const char* const*>(0x56df94 + i * 4));
}
RE_HOOK(0x4b4c50, fn_4b4c50, "56 e8 6a 61 fe ff");

// Transporter starten (Zustand +0x50 == 1 oder 2 und Bit 0x40 in +0xe4 frei): die drei alten Objekte (Kennungen +0x80)
// per Nachricht 0x114 abmelden, drei neue (Tabelle 0x56e9d4: MITransport12 ...) über 0x49ade0 an den Orten aus der
// Tabelle +0x2c anlegen (Ausrichtung (0, -1, 0) mit dem Quaternion +0x50 gedreht), nach +0x74.., Kennungen nach
// +0x80..; Nachricht 0x1c14 (0, 1). Laufenden Ton +0xcc stoppen, +0x8c = 3, +0xc8 = 4, Objekte mit Bit 0x400000 an die
// Einträge der Tabelle +0x30 hängen (+0x90, Bits 0..1 = 0, Bit 2). Zustand 2: +0xc4 = 0.8, +0xc8 = 1. Immer: Text 0x29e
// (Zustand) über 0x4add70 (1), +0xd0 = 1. Rückgabe wie EAX.
// FUNCTION: STTA 0x4b6a60
int __cdecl mission_transports_launch_4b6a60(int, void* p) {
    const uint32_t names = 0x56e9d4;
    int st = at<int>(p, 0x50);
    if ((st == 1 || st == 2) && (at<uint8_t>(p, 0xe4) & 0x40) == 0) {
        for (int i = 0; i < 3; ++i) {
            const int e = send_11a_49ad60(at<int>(p, 0x80 + i * 4));
            if (e != 0) message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, e, 0);
        }
        at<int>(p, 0xc4) = 0;
        uint8_t* const owner = send_11b_49adc0();
        const float dir[3] = {0.0f, -1.0f, 0.0f};
        for (int i = 0; i < 3; ++i) {
            uint32_t rec[16] = {};
            rec[0] = 0xc9;
            rec[1] = at<uint32_t>(owner, 8);
            rec[8] = reinterpret_cast<uint32_t>(owner + 0xc);
            rec[10] = 1;
            const char* const name = *reinterpret_cast<const char* const*>(names + i * 4);
            uint8_t* const t = reinterpret_cast<uint8_t*>(
                table_entry_by_name_51bb70(static_cast<uint8_t*>(x7_ptr(at<int>(p, 0x2c))), name));
            rec[2] = at<uint32_t>(t, 0x44);
            rec[3] = at<uint32_t>(t, 0x48);
            rec[4] = at<uint32_t>(t, 0x4c);
            quat_rotate_vec3_53d050(reinterpret_cast<const float*>(t + 0x50), dir, reinterpret_cast<float*>(&rec[11]));
            const int obj = dispatch_113_49ade0(reinterpret_cast<int>(rec), 0);
            at<int>(p, 0x74 + i * 4) = obj;
            at<int>(p, 0x80 + i * 4) = at<int>(x7_ptr(obj), 0x10);
            at<uint32_t>(x7_ptr(obj), 0x18) &= 0xffbfffffu;
            input_dispatch(at<int>(x7_ptr(at<int>(p, 0x74 + i * 4)), 0xcc), 0x1c14, 0, 1);
        }
        if (at<int>(p, 0xcc) >= 0) {
            sample_stop_4f4c70(at<int>(p, 0xcc));
            at<int>(p, 0xcc) = -1;
        }
        at<int>(p, 0x8c) = 3;
        at<int>(p, 0xc8) = 4;
        for (int i = 0; i < 3; ++i) {
            at<uint32_t>(x7_ptr(at<int>(p, 0x74 + i * 4)), 0x18) |= 0x400000u;
            const char* const name = *reinterpret_cast<const char* const*>(names + i * 4);
            uint8_t* const t = reinterpret_cast<uint8_t*>(
                table_entry_by_name_51bb70(static_cast<uint8_t*>(x7_ptr(at<int>(p, 0x30))), name));
            at<int>(t, 0x90) = at<int>(p, 0x74 + i * 4);
            at<uint32_t>(t, 0x40) = (at<uint32_t>(t, 0x40) & 0xfffffffcu) | 4u;
            input_dispatch(at<int>(x7_ptr(at<int>(p, 0x74 + i * 4)), 0xcc), 0x1c14, 0, 1);
        }
        st = at<int>(p, 0x50);
        if (st == 2) {
            at<uint32_t>(p, 0xc4) = 0x3f4ccccdu;
            at<int>(p, 0xc8) = 1;
        }
    }
    const int r = send_72b_4add70(locale_get_string_offset(0x29e, st), 1);
    at<int>(p, 0xd0) = 1;
    return r;
}
RE_HOOK(0x4b6a60, mission_transports_launch_4b6a60, "83 ec 4c 55 8b 6c 24 58");

// ---- Paket w16_5: Einheiten und Krieger einer Mission anlegen
namespace {
auto* const sub_4f2740 =
    re::orig<void* __cdecl(int, int, int, const char*, const int*, const int*, uint8_t*, int, int, int)>(0x4f2740);
auto* const list_find_obj_field8_48bc40 = re::orig<uint8_t* __cdecl(int, uint32_t)>(0x48bc40);
auto* const message_deliver = re::orig<int __cdecl(int, int, int, int, int)>(0x537db0);
const float& const_55c514 = re::global<const float>(0x55c514);
const float& g_float_570f70 = re::global<const float>(0x570f70);
const float& g_float_570f74 = re::global<const float>(0x570f74);
const float& g_float_570f78 = re::global<const float>(0x570f78);
const char* const& g_name_ptr_570f84 = re::global<const char* const>(0x570f84);
const char* const& g_name_ptr_570f88 = re::global<const char* const>(0x570f88);
}  // namespace

// Sechs Einheiten um den Punkt 0x570f70 anlegen (0x4f2740: "Alexander Bishop" Typ 0x80, "Karl Nixon" Typ 0xd4 einen
// Schritt 0x55c514 in x, dann vier Typ-0x7a-Einheiten ringsum), je Einheit +0xc4/+0xac/+0xdc + i * 4 setzen und die
// Position per 0x13 schicken; danach zwei Objekte 0x82/0x83 bei (0, 0, -100) über 0x49ade0 nach +0xf4/+0x124.
// Sprungtabelle 0x4bf8f8 (sechs Fälle in Adressreihenfolge, aus der Exe gelesen). Rückgabe EAX = Objekt +0x124.
// FUNCTION: STTA 0x4bf560
int __cdecl mission_create_units_bishop_4bf560(uint8_t* p) {
    uint8_t* const sel = send_11b_49adc0();
    int msg[16] = {};
    float pd[6] = {0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f};  // Position, Richtung (0, -1, 0)
    msg[1] = at(sel, 8);
    msg[10] = 1;
    msg[12] = 0x3f800000;  // 1.0f
    uint8_t* const owner = send_11b_49adc0();
    const int* const pos = reinterpret_cast<const int*>(pd);
    const int* const dir = reinterpret_cast<const int*>(pd + 3);
    for (int i = 0; i < 6; ++i) {
        uint8_t* u;
        if (i == 0) {
            pd[0] = g_float_570f70;
            pd[1] = g_float_570f74;
            pd[2] = g_float_570f78;
            u = static_cast<uint8_t*>(
                sub_4f2740(0x80, 0x6e, 7, reinterpret_cast<const char*>(0x570394), pos, dir, owner, 0, 1, 0));
        } else {
            int type = 0x7a, b = 0, c = 0;
            const char* name = nullptr;
            float x = g_float_570f70, y = g_float_570f74;
            if (i == 1) {
                x = g_float_570f70 + const_55c514;
                type = 0xd4;
                b = 0x73;
                c = 3;
                name = reinterpret_cast<const char*>(0x5713b4);
            } else if (i == 2) {
                x = g_float_570f70 + const_55c514;
                y = g_float_570f74 + const_55c514;
                b = 0x22;
            } else if (i == 3) {
                y = g_float_570f74 + const_55c514;
                b = 0x19;
            } else if (i == 4) {
                y = g_float_570f74 - const_55c514;
                b = 0x1e;
            } else {
                x = g_float_570f70 - const_55c514;
                b = 0x20;
            }
            pd[0] = x;
            pd[1] = y;
            pd[2] = g_float_570f78;
            u = static_cast<uint8_t*>(sub_4f2740(type, b, c, name, pos, dir, owner, 0, 1, 0));
            at<uint32_t>(u, 0x44) &= 0xfffffffbu;
        }
        at<uint8_t*>(p, 0xc4 + i * 4) = u;
        uint8_t* const s = reinterpret_cast<uint8_t*>(send_11a_49ad60(at(u, 0x40)));
        at<uint8_t*>(p, 0xac + i * 4) = s;
        if (s) {
            input_dispatch(at(s, 0xc8), 0x13, reinterpret_cast<int>(pd), 0);
            at<uint32_t>(s, 0x18) &= 0xef9fffffu;
            at(p, 0xdc + i * 4) = at(u, 0x40);
        }
    }
    for (int k = 0; k < 2; ++k) {
        const int off = k ? 0x124 : 0xf4;
        msg[2] = 0;
        msg[3] = 0;
        msg[4] = static_cast<int>(0xc2c80000u);  // -100.0f
        msg[0] = k ? 0x83 : 0x82;
        uint8_t* const o = reinterpret_cast<uint8_t*>(dispatch_113_49ade0(reinterpret_cast<int>(msg), 0));
        at<uint8_t*>(p, off) = o;
        at<uint32_t>(at<uint8_t*>(o, 0xc4), 0x7c) &= 0xffffff7fu;
        at<uint32_t>(at<uint8_t*>(at<uint8_t*>(p, off), 0xc4), 0x7c) |= 8u;
        at<uint32_t>(at<uint8_t*>(p, off), 0x18) &= 0xefbfffffu;
        at(p, k ? 0x120 : 0xf8) = at(at<uint8_t*>(p, off), 0x10);
    }
    return at(p, 0x124);
}
RE_HOOK(0x4bf560, mission_create_units_bishop_4bf560, "83 ec 5c 53 55 56 57");

// Vier Krieger (Nachricht 0x1a über message_deliver 0x113) abwechselnd an den Punkten BSW3 (Name *0x570f84) und
// BSW2 (Name *0x570f88) anlegen, Kennung +0x10 nach +0x100..+0x10c, je 0x317 mit dem Objekt 0x59a, Protokoll
// "Create WArrior[%d] at BSW3/BSW4". Rückgabe EAX = +0x12c nach dem Setzen von Bit 1.
// FUNCTION: STTA 0x4bf910
int __cdecl mission_create_warriors_bsw_4bf910(uint8_t* p) {
    const int comp = input_dispatch(global_5b7ec4_get(), 0x124, 0x56107c, 0);  // "Computer"
    int msg[16] = {};
    msg[1] = at(reinterpret_cast<uint8_t*>(comp), 8);
    msg[10] = 1;
    msg[12] = 0x3f800000;  // 1.0f
    msg[14] = 1;
    const int target = reinterpret_cast<int>(list_find_obj_field8_48bc40(reinterpret_cast<int>(g_node_5d20fc), 0x59a));
    for (int i = 0; i < 4; ++i) {
        const bool bsw2 = (i & 1) != 0;
        const char* const name = bsw2 ? g_name_ptr_570f88 : g_name_ptr_570f84;
        uint8_t* const q = reinterpret_cast<uint8_t*>(foreach_result_488110(g_node_5d20fc, name));
        std::memcpy(&msg[2], q + 0x10, 12);
        bt_log(reinterpret_cast<const char*>(bsw2 ? 0x5713dc : 0x57140c), static_cast<double>(at<float>(q, 0x10)),
               static_cast<double>(at<float>(q, 0x14)), static_cast<double>(at<float>(q, 0x18)));
        msg[14] = 1;
        msg[0] = 0x1a;
        uint8_t* const w =
            reinterpret_cast<uint8_t*>(message_deliver(global_5b7ec4_get(), 0, 0x113, reinterpret_cast<int>(msg), 0));
        at(p, 0x100 + i * 4) = at(w, 0x10);
        input_dispatch(at(w, 0xcc), 0x317, target, 0);
        bt_log(reinterpret_cast<const char*>(bsw2 ? 0x5713c0 : 0x5713f0), at(w, 0x10));
    }
    return at(p, 0x12c) |= 2;
}
RE_HOOK(0x4bf910, mission_create_warriors_bsw_4bf910, "55 8b ec 83 e4 f8 83 ec 44");

namespace {
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const table_instance_new_5379f0 = re::orig<uint8_t* __cdecl(int, uint8_t*, int, int, int)>(0x5379f0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, float, float, float, const int*, uint32_t)>(0x538f00);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const dispatch_737_d15_4ae0e0 = re::orig<int __cdecl(int)>(0x4ae0e0);
auto* const dispatch_738_then_723_4ae120 = re::orig<int __cdecl(int)>(0x4ae120);
auto* const dispatch_739_then_723_4ae140 = re::orig<int __cdecl(int)>(0x4ae140);
auto* const list_find_by_name_30_51c9d0 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x51c9d0);
auto* const list_set_flag1_5b7edc_494a90 = re::orig<void* __cdecl(int)>(0x494a90);
auto* const list_clear_flag1_5b7edc_494ad0 = re::orig<void* __cdecl(int)>(0x494ad0);
auto* const list_entry_set_flag20_4f9c70 = re::orig<int __cdecl(int)>(0x4f9c70);
auto* const list_entry_set_flag200_4f9cb0 = re::orig<int __cdecl(int, int)>(0x4f9cb0);
auto* const c2m6_end_volcano = re::orig<int* __cdecl(int, int*)>(0x4ba180);
int (&g_vec_56df48)[3] = re::global<int[3]>(0x56df48);
int (&g_vec_56df58)[3] = re::global<int[3]>(0x56df58);
int (&g_vec_56df68)[3] = re::global<int[3]>(0x56df68);
uint8_t& g_5b188c = re::global<uint8_t>(0x5b188c);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& g_float_55c4c4 = re::global<const float>(0x55c4c4);
const float& const_55c52c = re::global<const float>(0x55c52c);
const float& g_float_55c640 = re::global<const float>(0x55c640);
}  // namespace

// C1M3 "Begin camp fire scene": Skript +0x18 = 0x51ba50(+0xc, 0, 0), Punkte Fire01/Fire02 aus der Tabelle +0xc nach
// 0x56df38/0x56df48; an den vier Punkten 0x56df38/48/58/68 je Licht 0x4b4ae0 (z + 1) und Rauch 0x4b4910 (z + 2); zwei
// Netzobjekte (0x56df58/68) nach +0x164/+0x168; drei Sounds 0x87 nach +0xb8/+0xbc/+0xc0. Danach jede Einheit aus
// send_11b+0xc mit Bit 0x10000 und ohne 0x1004000/0xc8 mit 0x800000 markieren; die ersten 18 mit Tabellenpunkt
// "Trooper%02d" bekommen Nachricht 0x24b (Punkt +0x44, Richtung = normierte zweite Matrixzeile der Drehung +0x50).
// Rückgabe EAX = 0x52cfe0(1).
// FUNCTION: STTA 0x4b4490
int __cdecl c1m3_begin_camp_fire_scene_4b4490(int a, uint8_t* p) {
    bt_log(w_str(0x56e91c));
    at(p, 0x18) = table_instance_new_1f_51ba50(at(p, 0xc), 0, 0);
    if (const char* e = table_entry_by_name_51bb70(at<uint8_t*>(p, 0xc), w_str(0x56e914)))  // "Fire01"
        std::memcpy(const_cast<int*>(g_vec_56df38), e + 0x44, 12);
    if (const char* e = table_entry_by_name_51bb70(at<uint8_t*>(p, 0xc), w_str(0x56e90c)))  // "Fire02"
        std::memcpy(g_vec_56df48, e + 0x44, 12);
    const int* const pts[4] = {g_vec_56df38, g_vec_56df48, g_vec_56df58, g_vec_56df68};
    for (int i = 0; i < 4; ++i) {
        int pos[3] = {pts[i][0], pts[i][1], 0};
        at<float>(pos, 8) = reinterpret_cast<const float*>(pts[i])[2] + g_float_one;
        send_1c13_light_4b4ae0(p, i, pos, 3.0f, 1, 20.0f);
        at<float>(pos, 8) = at<float>(pos, 8) + g_float_one;
        spawn_smoke_c1m3_4b4910(reinterpret_cast<int>(p), reinterpret_cast<const uint32_t*>(pos));
    }
    at(p, 0x164) = reinterpret_cast<int>(net_object_add_489930(g_node_5d20fc, g_vec_56df58, 3.0f, &g_5b188c));
    at(p, 0x168) = reinterpret_cast<int>(net_object_add_489930(g_node_5d20fc, g_vec_56df68, 3.0f, &g_5b188c));
    tree_rebuild_4897a0(g_node_5d20fc);
    const int pi = reinterpret_cast<int>(p);
    at(p, 0xb8) = sound_entry_find_play_4b48b0(a, pi, 0x87, nullptr, reinterpret_cast<int>(g_vec_56df38), 0);
    at(p, 0xbc) = sound_entry_find_play_4b48b0(a, pi, 0x87, nullptr, reinterpret_cast<int>(g_vec_56df58), 0);
    at(p, 0xc0) = sound_entry_find_play_4b48b0(a, pi, 0x87, nullptr, reinterpret_cast<int>(g_vec_56df68), 0);
    unsigned n = 0;
    if (at(p, 0x18) != 0) {
        uint8_t* const list = send_11b_49adc0() + 0xc;
        for (uint8_t* u = static_cast<uint8_t*>(list_first(list)); u; u = static_cast<uint8_t*>(list_next(list, u))) {
            const uint32_t fl = at<uint32_t>(u, 0x18);
            if (!(fl & 0x10000) || (fl & 0x1004000) || (fl & 0xc8)) continue;
            char name[16];
            crt_sprintf(name, w_str(0x56e900), n + 1);  // "Trooper%02d"
            bt_log(w_str(0x56e8d8), name);              // "C1M3: Setting unit position for <%s>"
            if (n < 0x12) {
                char* const e = table_entry_by_name_51bb70(at<uint8_t*>(p, 0xc), name);
                if (e) {
                    bt_log(w_str(0x56e8bc), name);  // "C1M3: <%s> position set"
                    float m[16];
                    quat_to_matrix4_53cb90(m, reinterpret_cast<const float*>(e + 0x50));
                    float dir[3] = {m[4], m[5], m[6]};
                    vec3_normalize_53ca50(dir);
                    bt_log(w_str(0x56e88c), name, static_cast<double>(dir[0]), static_cast<double>(dir[1]),
                           static_cast<double>(dir[2]));
                    input_dispatch(at(u, 0xcc), 0x24b, reinterpret_cast<int>(e + 0x44), reinterpret_cast<int>(dir));
                    ++n;
                }
            }
            at<uint32_t>(u, 0x18) |= 0x800000;
        }
    }
    return set_input_locked_52cfe0(1);
}
RE_HOOK(0x4b4490, c1m3_begin_camp_fire_scene_4b4490, "55 8b ec 83 e4 f8 83 ec 74");

// Zeitgeber +0x128 um die Bildzeit erhöhen; erst wenn er die Schwelle +0x124 übersteigt: bei ungeradem Zufallswert
// Tabelleninstanz 0x7b (Eltern a) von einem Zufallspunkt um global_5b7f18+0x18 in Höhe 120 zu einem daneben liegenden
// Bodenpunkt (0x4b5360) nach +0x120, sonst Bodeneffekt 0x23/0x24 über list_d0 an einem Zufallspunkt mit Geländehöhe
// (0x544540) plus Sound 0x315/0x317. Danach +0x128 = 0 und neue Zufallsschwelle. Rückgabe EAX = letzter Zufallswert
// (0 ohne Ablauf, im Original Restwert von FNSTSW).
// FUNCTION: STTA 0x4b4f60
int __cdecl timer_random_effect_near_5b7f18_4b4f60(int a, uint8_t* p) {
    const float t = frame_seconds_get() + at<float>(p, 0x128);
    at<float>(p, 0x128) = t;
    if (!(t > at<float>(p, 0x124))) return 0;
    if (crt_rand_54e0bf() % 2 != 0) {
        const float* const c = reinterpret_cast<const float*>(global_5b7f18_get() + 0x18);
        const float cx = c[0];
        const float cy = c[1];
        const float ang = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c47c;
        float v[3];
        v[0] = fpu_cos(ang);
        v[1] = fpu_sin(ang);
        v[2] = 0.0f;
        v[0] = (static_cast<float>(crt_rand_54e0bf() % 100) + const_55c52c) * v[0];
        v[1] = (static_cast<float>(crt_rand_54e0bf() % 100) + const_55c52c) * v[1];
        crt_rand_54e0bf();
        v[0] = cx + v[0];
        v[2] = 120.0f;
        v[1] = cy + v[1];
        float w[3];
        float x;
        if (crt_rand_54e0bf() % 2 != 0)
            x = static_cast<float>(crt_rand_54e0bf() % 10) + v[0];
        else
            x = v[0] - static_cast<float>(crt_rand_54e0bf() % 10);
        w[0] = x + g_float_55c4c4;
        if (crt_rand_54e0bf() % 2 != 0)
            x = static_cast<float>(crt_rand_54e0bf() % 10) + v[1];
        else
            x = v[1] - static_cast<float>(crt_rand_54e0bf() % 10);
        w[2] = 0.0f;
        w[1] = x + g_float_55c4c4;
        object_raise_z_to_ground_4b5360(w);
        at(p, 0x120) = reinterpret_cast<int>(table_instance_new_5379f0(
            0x7b, reinterpret_cast<uint8_t*>(a), 0, reinterpret_cast<int>(v), reinterpret_cast<int>(w)));
    } else {
        const float* const c = reinterpret_cast<const float*>(global_5b7f18_get() + 0x18);
        float v[3] = {c[0], c[1], c[2]};
        if (crt_rand_54e0bf() % 2 != 0)
            v[0] = static_cast<float>(crt_rand_54e0bf() % 150) + v[0] + g_float_55c640;
        else
            v[0] = v[0] - (static_cast<float>(crt_rand_54e0bf() % 150) + g_float_55c640);
        if (crt_rand_54e0bf() % 2 != 0)
            v[1] = static_cast<float>(crt_rand_54e0bf() % 150) + v[1] + g_float_55c640;
        else
            v[1] = v[1] - (static_cast<float>(crt_rand_54e0bf() % 150) + g_float_55c640);
        v[2] = 0.0f;
        grid_tri_height_544540(global_5b7f14_get(), v);
        const int r1 = crt_rand_54e0bf();
        int q[7] = {};  // Punkt, drei Nullen, 1.0
        at<float>(q, 0) = v[0];
        at<float>(q, 4) = v[1];
        q[6] = 0x3f800000;
        v[2] = static_cast<float>(r1) * g_float_55c4ac * g_float_55c310 + v[2] + g_float_55c310;
        at<float>(q, 8) = v[2];
        const float size = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c3ec + g_float_55c3ec;
        const int kind = crt_rand_54e0bf() % 2 != 0 ? 0x23 : 0x24;
        const int tex = table_5bb148_int(kind);
        list_d0_add_entry_538f00(global_5b7f14_get(), tex, q, size, size, 1.5f, nullptr, 0x180a88);
        const int snd = crt_rand_54e0bf() % 2 != 0 ? 0x315 : 0x317;
        sound_play_slot_plain_4f4870(snd, reinterpret_cast<int>(v));
    }
    at(p, 0x128) = 0;
    const int r = crt_rand_54e0bf();
    at<float>(p, 0x124) = static_cast<float>(r) * g_float_55c4ac * g_float_55c3ec + g_float_55c3ec;
    return r;
}
RE_HOOK(0x4b4f60, timer_random_effect_near_5b7f18_4b4f60, "83 ec 40 57 8b 7c 24 4c");

// C2M6: Ereignis ev (ein Bit) ausführen: Bit in *p setzen, Log, dann je nach Bit Musik (0x4f2330/0x4f2350), Dialog
// (0x4e8340 mit Daten 0x56f130 ff.), Skripte (0x51ba50 nach +0x44/+0x54/+0x5c/+0x60), Vulkan (0x4b9fe0, 0x4ba090,
// 0x4ba120, 0x4ba180), Absturzstelle und Kursov (Listenflags +0xb8/+0xc0), Chaplin (+0x4 Bit 0, +0xbc/+0xc4), Bergung
// (+0x144) und Missionsende (0x924 an global_5b7e88, Zustand +0xac = 7); in den meisten Fällen danach +0x8c = 0.
// Bytetabelle 0x4b9b2c und Sprungtabelle 0x4b9b14 aus der Exe gelesen (Fälle 4, 8, 0x20, 0x40, 0x80). Rückgabe EAX wie
// im Original: Ergebnis des letzten Aufrufs, ohne Treffer ev - 4 (ev < 0x100) oder ev.
// FUNCTION: STTA 0x4b95c0
int __cdecl c2m6_trigger_event_4b95c0(int a, uint32_t* p, uint32_t ev) {
    uint8_t* const b = reinterpret_cast<uint8_t*>(p);
    int r;
    switch (ev) {
        case 4:
            bt_log(w_str(0x5700ac));  // "C2M6: Dropship clear"
            p[0] |= 4;
            bt_log(w_str(0x570090));  // "C2M6: Play battle music"
            r = sound_stream_close_then_play_field_74_4f2330();
            break;
        case 8:
            bt_log(w_str(0x570074));  // "C2M6: Play SS1 dialogue"
            p[0] |= 8;
            r = reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, 0x56f130));
            break;
        case 0x20:
            bt_log(w_str(0x570058));  // "C2M6: Play SS2 dialogue"
            p[0] |= 0x20;
            r = reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, 0x56f148));
            break;
        case 0x40:
            bt_log(w_str(0x57003c));  // "C2M6: Play SS3 dialogue"
            p[0] |= 0x40;
            set_flag1_send_1713_4e8340(a, p, 0x56f188);
            dispatch_737_d15_4ae0e0(1);
            dispatch_738_then_723_4ae120(1);
            r = dispatch_739_then_723_4ae140(1);
            break;
        case 0x80: {
            bt_log(w_str(0x570004));  // "C2M6: Play transports leave script"
            p[0] |= 0x80;
            void* const o = list_find_by_name_30_51c9d0(at<uint8_t*>(b, 0x104), w_str(0x56fff4));  // "TransportExit"
            r = input_dispatch(reinterpret_cast<int>(o), 0xc19, 0, 0);
            break;
        }
        case 0x100:
            bt_log(w_str(0x56ffd8));  // "C2M6: Crash site revealed"
            p[0] |= 0x100;
            list_set_flag1_5b7edc_494a90(at(b, 0xb8));
            list_entry_set_flag20_4f9c70(at(b, 0xc0));
            r = list_entry_set_flag200_4f9cb0(at(b, 0xc0), 1);
            break;
        case 0x200: {
            bt_log(w_str(0x56ffa0));  // "C2M6: Kursov found - Mist uncloak"
            p[0] |= 0x200;
            const int s = send_11a_49ad60(at(b, 0x108));
            if (s) at(b, 0x54) = table_instance_new_1f_51ba50(at(b, 0x28), s, at(b, 0xf0));
            bt_log(w_str(0x56ff84));  // "C2M6: Play SS4A dialogue"
            set_flag1_send_1713_4e8340(a, p, 0x56f1b8);
            list_clear_flag1_5b7edc_494ad0(at(b, 0xb8));
            r = list_entry_clear_flag20_4f9c90(at(b, 0xc0));
            break;
        }
        case 0x800:
            p[0] |= 0x800;
            return c2m6_volcano_rumble_4b9fe0(a, p);
        case 0x1000:
            p[0] |= 0x1000;
            return c2m6_begin_volcano_eruption_4ba090(a, p);
        case 0x2000:
            p[0] |= 0x2000;
            return c2m6_volcano_erupts_4ba120(a, p);
        case 0x4000:
            p[0] |= 0x4000;
            r = reinterpret_cast<int>(c2m6_end_volcano(a, reinterpret_cast<int*>(p)));
            break;
        case 0x40000:
            bt_log(w_str(0x56ff30));  // "C2M6: Play SS4B dialogue"
            p[0] |= 0x40000;
            r = reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, 0x56f1d0));
            break;
        case 0x80000:
            bt_log(w_str(0x56ff4c));  // "C2M6: Play bridge destruction script"
            p[0] |= 0x80000;
            r = at(b, 0x44) = table_instance_new_1f_51ba50(at(b, 0x18), 2, 0);
            break;
        case 0x100000:
            bt_log(w_str(0x56ff10));  // "C2M6: Chaplin found - play SS5"
            p[0] |= 0x100000;
            p[1] |= 1;
            global_5b859c_setup_mode3_4bacd0();
            list_clear_flag1_5b7edc_494ad0(at(b, 0xbc));
            r = list_entry_clear_flag20_4f9c90(at(b, 0xc4));
            at(b, 0x8c) = 0;
            at(b, 0xa4) = 0;
            return r;
        case 0x200000:
            bt_log(w_str(0x56fef4));  // "C2M6: Play SS5 dialogue"
            p[0] |= 0x200000;
            r = reinterpret_cast<int>(set_flag1_send_1713_4e8340(a, p, 0x56f1e8));
            break;
        case 0x400000:
            bt_log(w_str(0x56fed4));  // "C2M6: Cleared for retrieval"
            p[0] |= 0x400000;
            r = table_entry_flag4_set_4f2d00(at(b, 0x144));
            break;
        case 0x800000:
            bt_log(w_str(0x56fe94));  // "C2M6: Start retrieval sequence"
            p[0] |= 0x800000;
            return at(b, 0x5c) = table_instance_new_1f_51ba50(at(b, 0x30), 0, 0);
        case 0x1000000:
            bt_log(w_str(0x56feb4));  // "C2M6: Retrieval boat landed"
            p[0] |= 0x1000000;
            return missioncont_unlock_rzone_4f3180(at(b, 0x144));
        case 0x2000000:
            bt_log(w_str(0x56fe78));  // "C2M6: Play retrieval out"
            p[0] |= 0x2000000;
            at(b, 0x60) = table_instance_new_1f_51ba50(at(b, 0x34), 0, 0);
            bt_log(w_str(0x56fe5c));  // "C2M6: Play victory music"
            r = sound_stream_close_then_play_8_4f2350();
            break;
        case 0x4000000:
            bt_log(w_str(0x56fe40));  // "C2M6: Mission completed"
            p[0] |= 0x4000000;
            r = input_dispatch(global_5b7e88_get(), 0x924, 1, 5);
            at(b, 0xac) = 7;
            break;
        default:
            return static_cast<int>(ev < 0x100 ? ev - 4 : ev);
    }
    at(b, 0x8c) = 0;
    return r;
}
RE_HOOK(0x4b95c0, c2m6_trigger_event_4b95c0, "8b 44 24 0c 56 3d 00 40 00 00");

// Effekte am Punkt idx der Tabelle 0x5705a0 (12 Byte je Punkt): Zufallssound 0x315 bis 0x319, drei Slots über 0x4587e0
// (Liste o+0x308, Vorlage im Stapelrahmen ab +0x2c mit Stärke s und o+0x80), vier list_d0-Einträge (Typen 0x22, 0x21,
// 0x23 und o+0x324) und Nachricht 0x637 an global_5b7ecc. Der Stapelrahmen (0x98 Byte) ist als Ganzes nachgebildet, die
// im Original nicht beschriebenen Felder sind hier 0. Rückgabe EAX = Ergebnis von input_dispatch.
// FUNCTION: STTA 0x4bd230
int __cdecl effects_at_point_5705a0_4bd230(uint8_t* o, int idx, uint32_t s) {
    const int* const pt = reinterpret_cast<const int*>(0x5705a0 + idx * 12);
    const int k = crt_rand_54e0bf() % 5;
    if (static_cast<unsigned>(k) <= 4) sound_play_slot_plain_4f4870(0x315 + k, reinterpret_cast<int>(pt));
    int st[0x98 / 4] = {};
    uint8_t* const f = reinterpret_cast<uint8_t*>(st);
    auto F = [f](int off) -> float& { return at<float>(f, off); };
    auto set_pt = [f, pt](int off) {
        at(f, off) = pt[0];
        at(f, off + 4) = pt[1];
        at(f, off + 8) = pt[2];
    };
    at(f, 0x48) = 10;
    at(f, 0x58) = 0x2b;
    at(f, 0x30) = 3;
    at(f, 0x2c) = at(o, 0x80);
    F(0x50) = 25.0f;
    F(0x54) = 100.0f;
    F(0x4c) = 2.5f;
    set_pt(0x6c);
    F(0x74) = static_cast<float>(crt_rand_54e0bf() % 5) + F(0x74);
    F(0x38) = 7000.0f;
    F(0x34) = static_cast<float>(s);
    F(0x40) = static_cast<float>(s) * g_float_55c354;
    F(0x68) = -1.0f;
    F(0x60) = static_cast<float>(static_cast<double>(crt_rand_54e0bf() % 3) + g_double_55c800);
    at(f, 0x64) = 0;
    F(0x5c) = static_cast<float>(static_cast<double>(crt_rand_54e0bf() % 3) + g_double_55c800);
    pow_slot_set_first_free_4587e0(at(o, 0x308), f + 0x2c, 0x1f);
    at(f, 0x48) = 0x1e;
    at(f, 0x58) = 8;
    F(0x50) = 15.0f;
    F(0x4c) = 3.0f;
    set_pt(0x6c);
    F(0x74) = F(0x74) - static_cast<float>(crt_rand_54e0bf() % 5);
    pow_slot_set_first_free_4587e0(at(o, 0x308), f + 0x2c, 0x1f);
    at(f, 0x48) = 0x1e;
    at(f, 0x58) = 8;
    F(0x50) = 15.0f;
    F(0x4c) = 1.0f;
    set_pt(0x6c);
    F(0x74) = static_cast<float>(crt_rand_54e0bf() % 5) + F(0x74);
    pow_slot_set_first_free_4587e0(at(o, 0x308), f + 0x2c, 0x1f);
    // Punkt (+0x10), drei Nullen, 1.0 für list_d0
    const int* const v = reinterpret_cast<const int*>(f + 0x10);
    at(f, 0x1c) = 0;
    at(f, 0x20) = 0;
    at(f, 0x24) = 0;
    set_pt(0x10);
    F(0x18) = static_cast<float>(crt_rand_54e0bf() % 8) + F(0x18);
    F(0x28) = 1.0f;
    int tex = table_5bb148_int(0x22);
    list_d0_add_entry_538f00(global_5b7f14_get(), tex, v, 20.0f, 20.0f, 1.0f, nullptr, 0x180888);
    tex = table_5bb148_int(0x21);
    list_d0_add_entry_538f00(global_5b7f14_get(), tex, v, 20.0f, 20.0f, 1.0f, nullptr, 0x180888);
    F(0x18) = static_cast<float>(crt_rand_54e0bf() % 5) + F(0x18);
    tex = table_5bb148_int(0x23);
    list_d0_add_entry_538f00(global_5b7f14_get(), tex, v, 25.0f, 25.0f, 1.0f, nullptr, 0x180888);
    F(0x10) = static_cast<float>(crt_rand_54e0bf() % 4) + F(0x10);
    F(0x14) = static_cast<float>(crt_rand_54e0bf() % 4) + F(0x14);
    F(0x18) = static_cast<float>(crt_rand_54e0bf() % 5) + F(0x18);
    list_d0_add_entry_538f00(global_5b7f14_get(), at(o, 0x324), v, 25.0f, 25.0f, 1.0f, nullptr, 0x180a88);
    // Nachricht 0x637: Punkt, 0.7, 1.0, 1, 100.0, 50
    set_pt(0x78);
    at(f, 0x84) = 0x3f333333;
    at(f, 0x88) = 0x3f800000;
    at(f, 0x8c) = 1;
    at(f, 0x90) = 0x42c80000;
    at(f, 0x94) = 0x32;
    return input_dispatch(global_5b7ecc_get(), 0x637, reinterpret_cast<int>(f + 0x78), 0);
}
RE_HOOK(0x4bd230, effects_at_point_5705a0_4bd230, "81 ec 90 00 00 00 56 57");
