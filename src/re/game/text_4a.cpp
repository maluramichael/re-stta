// Nachbauten aus dem Adressbereich 0x4a0000 bis 0x4affff (Eingabe-Weiterleitungen, Listen, kleine Tabellenzugriffe).
// Beleg: work/w4_1.txt (Disassembly), ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

namespace {
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const global_5b7f08_get = re::orig<int __cdecl()>(0x4f0050);
auto* const send_11a_49ad60 = re::orig<int __cdecl(int)>(0x49ad60);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const send_714_4a71d0 = re::orig<int __cdecl()>(0x4a71d0);
auto* const send_713_4a71f0 = re::orig<int __cdecl()>(0x4a71f0);

template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
template <class T = int>
T& at(int p, int offset) {
    return at<T>(reinterpret_cast<void*>(p), offset);
}
// Objekt unter global(0x5b7f08) -> +0x2c -> +0x8.
int owner_obj_of(int h) { return at(at(h, 0x2c), 8); }
}  // namespace

// Zustand setzen, +0x40 aus +0x3c füllen. Rückgabe wie im Original: +0x3c, im bereits gesetzten Fall der Flag-Wert.
// FUNCTION: STTA 0x4a42d0
int __cdecl obj_flag1_copy_3c_to_40_4a42d0(void* p) {
    uint32_t f = at<uint32_t>(p, 0xd4);
    if (!(f & 1)) {
        at<uint32_t>(p, 0xd4) = f | 1;
        const int v = at(p, 0x3c);
        at(p, 0x40) = v;
        return v;
    }
    at(p, 0x40) = at(p, 0x3c);
    return static_cast<int>(f);
}
RE_HOOK(0x4a42d0, obj_flag1_copy_3c_to_40_4a42d0, "8b 4c 24 04 8b 81 d4 00 00 00");

// Knoten aus der Freiliste bei p+0x14, sonst neu vom Heap (0x34 Byte).
// FUNCTION: STTA 0x4a4320
void* __cdecl node_take_or_alloc_34_4a4320(void* p) {
    void* n = list_take_first(static_cast<uint8_t*>(p) + 0x14);
    if (!n) n = heap_alloc(at<void*>(p, 0), 0x34);
    return n;
}
RE_HOOK(0x4a4320, node_take_or_alloc_34_4a4320, "56 8b 74 24 08 8d 46 14 50");

// FUNCTION: STTA 0x4a4350
int __cdecl list_move_front_14_4a4350(void* a, void* b) {
    list_remove(b);
    return list_push_front(static_cast<uint8_t*>(a) + 0x14, b);
}
RE_HOOK(0x4a4350, list_move_front_14_4a4350, "56 8b 74 24 0c 56");

// Ist x in 0x33..0x36 oder 0x3b.
// FUNCTION: STTA 0x4a5760
int __cdecl in_range_33_36_or_3b_4a5760(uint32_t x) {
    return x >= 0x33 && (x <= 0x36 || x == 0x3b);
}
RE_HOOK(0x4a5760, in_range_33_36_or_3b_4a5760, "8b 44 24 04 83 f8 33 72 10");

// FUNCTION: STTA 0x4a6c80
int __cdecl list_move_front_8_4a6c80(void* a, void* b) {
    list_remove(b);
    return list_push_front(static_cast<uint8_t*>(a) + 8, b);
}
RE_HOOK(0x4a6c80, list_move_front_8_4a6c80, "56 8b 74 24 0c 56");

// Ersten Knoten der Liste bei p+8 abkoppeln und zurückgeben.
// FUNCTION: STTA 0x4a6e10
void* __cdecl list_take_first_8_4a6e10(void* p) {
    void* n = list_first(static_cast<uint8_t*>(p) + 8);
    if (n) list_remove(n);
    return n;
}
RE_HOOK(0x4a6e10, list_take_first_8_4a6e10, "8b 44 24 04 56 83 c0 08");

// FUNCTION: STTA 0x4ae0c0
int __cdecl dispatch_736_4ae0c0() {
    const int h = global_5b7f08_get();
    return h ? input_dispatch(h, 0x736, 0, 0) : 0;
}
RE_HOOK(0x4ae0c0, dispatch_736_4ae0c0, "e8 8b 1f 04 00 85 c0 74 13");

// Flags +0x28 des Besitzerobjekts: Bit 15 und Bit 2 gesetzt.
// FUNCTION: STTA 0x4ae1e0
int __cdecl owner_flags28_8000_and_4_4ae1e0() {
    const int h = global_5b7f08_get();
    if (h) {
        const uint32_t v = at<uint32_t>(owner_obj_of(h), 0x28);
        if ((v & 0x8000) && (v & 4)) return 1;
    }
    return 0;
}
RE_HOOK(0x4ae1e0, owner_flags28_8000_and_4_4ae1e0, "e8 6b 1e 04 00 85 c0 74 18");

// FUNCTION: STTA 0x4ae2c0
int __cdecl dispatch_73e_4ae2c0() {
    const int h = global_5b7f08_get();
    return h ? input_dispatch(h, 0x73e, 0, 0) : 0;
}
RE_HOOK(0x4ae2c0, dispatch_73e_4ae2c0, "e8 8b 1d 04 00 85 c0 74 12");

// FUNCTION: STTA 0x4ae2e0
int __cdecl owner_flags3060_test_4ae2e0(uint32_t mask) {
    const int h = global_5b7f08_get();
    if (h && (at<uint32_t>(owner_obj_of(h), 0x3060) & mask)) return 1;
    return 0;
}
RE_HOOK(0x4ae2e0, owner_flags3060_test_4ae2e0, "e8 6b 1d 04 00 85 c0 74 18");

// Flags +0x3060 lesen und löschen.
// FUNCTION: STTA 0x4ae310
int __cdecl owner_flags3060_take_4ae310() {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    const int o = owner_obj_of(h);
    const int v = at(o, 0x3060);
    at(o, 0x3060) = 0;
    return v;
}
RE_HOOK(0x4ae310, owner_flags3060_take_4ae310, "e8 3b 1d 04 00 33 c9 85 c0");

// Ergebnis von send_11a(+0x40), nur wenn dessen Feld +0xcc gesetzt ist.
// FUNCTION: STTA 0x4ae390
int __cdecl send_11a_if_cc_4ae390(void* p) {
    if (!p) return 0;
    const int r = send_11a_49ad60(at(p, 0x40));
    if (!r || !at(r, 0xcc)) return 0;
    return r;
}
RE_HOOK(0x4ae390, send_11a_if_cc_4ae390, "8b 4c 24 04 33 c0 85 c9 74 1c");

// FUNCTION: STTA 0x4ae450
uint32_t __cdecl owner_flags28_bit4_4ae450() {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    return ((at<uint32_t>(owner_obj_of(h), 0x28) & 0xff) >> 4) & 1;
}
RE_HOOK(0x4ae450, owner_flags28_bit4_4ae450, "e8 fb 1b 04 00 85 c0 74 15");

// FUNCTION: STTA 0x4ae480
uint32_t __cdecl owner_flags28_bit0_4ae480() {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    return at<uint32_t>(owner_obj_of(h), 0x28) & 1;
}
RE_HOOK(0x4ae480, owner_flags28_bit0_4ae480, "e8 cb 1b 04 00 85 c0 74 12");

// Tabelle aus 16-Byte-Einträgen ab 0x56cca8: erster Eintrag, dessen Schwelle (+0x14) x nicht unterschreitet (signed).
// FUNCTION: STTA 0x4ae580
const char* __cdecl table_56cca8_by_threshold_4ae580(int x) {
    uint32_t addr = 0x56ccbc;
    int idx = 0;
    for (;;) {
        if (x < re::global<int>(addr)) break;
        addr += 0x10;
        ++idx;
        if (!(static_cast<int>(addr) < 0x56cfdc)) break;
    }
    return &re::global<const char>(0x56cca8 + idx * 0x10);
}
RE_HOOK(0x4ae580, table_56cca8_by_threshold_4ae580, "8b 54 24 04 33 c9 b8 bc cc 56 00");

// Eintrag der Tabelle ab 0x56ccb8, dessen Feld +0xc gleich x ist (sonst der Eintrag hinter dem Ende).
// FUNCTION: STTA 0x4ae5d0
void* __cdecl table_56ccb8_by_key_4ae5d0(int x) {
    uint32_t addr = 0x56ccc4;
    int idx = 0;
    for (;;) {
        if (x == re::global<int>(addr)) break;
        addr += 0x10;
        ++idx;
        if (!(static_cast<int>(addr) < 0x56cfe4)) break;
    }
    return &re::global<uint8_t>(0x56ccb8 + idx * 0x10);
}
RE_HOOK(0x4ae5d0, table_56ccb8_by_key_4ae5d0, "8b 54 24 04 33 c0 b9 c4 cc 56 00");

// Erstes Feld von hinten (p[2], p[1], p[0]), das nicht -1 ist; sonst p[0].
// FUNCTION: STTA 0x4aea70
int __cdecl last_not_minus1_of3_4aea70(const int* p) {
    if (p[2] != -1) return p[2];
    if (p[1] != -1) return p[1];
    return p[0];
}
RE_HOOK(0x4aea70, last_not_minus1_of3_4aea70, "8b 4c 24 04 8b 41 08 83 f8 ff");

// Eintrag i (52 Byte) eines Arrays, 0 wenn dessen Feld +8 die Marke 0xdeaddead trägt.
// FUNCTION: STTA 0x4aead0
void* __cdecl entry52_unless_dead_4aead0(void* base, int i) {
    uint8_t* e = static_cast<uint8_t*>(base) + i * 0x34;
    if (at<uint32_t>(e, 8) == 0xdeaddeadu) return nullptr;
    return e;
}
RE_HOOK(0x4aead0, entry52_unless_dead_4aead0, "8b 44 24 08 8d 0c 40 8d 14 88");

// FUNCTION: STTA 0x4aeda0
int __cdecl free_global_5b7b3c_4aeda0() {
    int& g = re::global<int>(0x5b7b3c);
    if (!g) return 0;
    const int r = heap_free(reinterpret_cast<void*>(g));
    g = 0;
    return r;
}
RE_HOOK(0x4aeda0, free_global_5b7b3c_4aeda0, "a1 3c 7b 5b 00 85 c0 74 13");

// Knoten p: 0x34 an das Objekt des Besitzers senden, dann in die Liste +0x38 des Besitzers (vorn) umhängen.
// FUNCTION: STTA 0x4a06e0
int __cdecl node_move_to_owner_list_4a06e0(void* p) {
    input_dispatch(at(at(at(p, 0xc), 8), 0x14), 0x34, reinterpret_cast<int>(p), 0);
    list_remove(p);
    return list_push_front(reinterpret_cast<void*>(at(at(p, 0xc), 0xc) + 0x38), p);
}
RE_HOOK(0x4a06e0, node_move_to_owner_list_4a06e0, "56 8b 74 24 08 6a 00 56");

// Knoten (12 Byte, Feld +8 = b) hinten an Liste a+4 hängen und 0x28 an b senden.
// FUNCTION: STTA 0x4a0aa0
int __cdecl list_add_and_dispatch_28_4a0aa0(void* a, int b) {
    void* n = heap_alloc(at<void*>(a, 0), 0xc);
    if (!n) return 0;
    at(n, 8) = b;
    list_push_back(static_cast<uint8_t*>(a) + 4, n);
    return input_dispatch(b, 0x28, reinterpret_cast<int>(a), 0);
}
RE_HOOK(0x4a0aa0, list_add_and_dispatch_28_4a0aa0, "56 8b 74 24 08 6a 0c 8b 06");

// Ist x in 0x33..0x36 oder 0x39..0x3b.
// FUNCTION: STTA 0x4a5730
int __cdecl is_33_36_or_39_3b_4a5730(int x) {
    return (x >= 0x33 && x <= 0x36) || (x >= 0x39 && x <= 0x3b);
}
RE_HOOK(0x4a5730, is_33_36_or_39_3b_4a5730, "8b 44 24 04 83 f8 33 74 21");

// 0 bei x <= Schwelle 0x55c3ec (auch NaN), 2 bei x > Schwelle 0x55c310, sonst 1.
// FUNCTION: STTA 0x4a58f0
int __cdecl classify_float_4a58f0(float x) {
    if (!(x > re::global<float>(0x55c3ec))) return 0;
    if (x > re::global<float>(0x55c310)) return 2;
    return 1;
}
RE_HOOK(0x4a58f0, classify_float_4a58f0, "d9 44 24 04 d8 1d ec c3 55 00");

// Zähler +0x4c erhöhen; läuft er von -1 auf 0, auf 1 setzen und 0x12b mit Callback 0x4a7030 senden.
// FUNCTION: STTA 0x4a7000
int __cdecl counter_inc_dispatch_12b_4a7000(void* p) {
    const int c = at(p, 0x4c) + 1;
    at(p, 0x4c) = c;
    if (c == 0) {
        at(p, 0x4c) = 1;
        return input_dispatch(global_5b7ec4_get(), 0x12b, 0x4a7030, 0);
    }
    return reinterpret_cast<int>(p);
}
RE_HOOK(0x4a7000, counter_inc_dispatch_12b_4a7000, "8b 44 24 04 8b 48 4c 41");

// Sendet 0x723, wenn das Objekt unter global_5b7f08 die Marken 0xababcdcd (+0x20) und 0xefefdead (+0x24) trägt.
// FUNCTION: STTA 0x4a7270
int __cdecl dispatch_723_if_marked_4a7270() {
    int g = global_5b7f08_get();
    if (!g) return 0;
    g = global_5b7f08_get();
    if (at<uint32_t>(g, 0x20) != 0xababcdcdu) return g;
    g = global_5b7f08_get();
    if (at<uint32_t>(g, 0x24) != 0xefefdeadu) return g;
    return input_dispatch(global_5b7f08_get(), 0x723, 0, 0);
}
RE_HOOK(0x4a7270, dispatch_723_if_marked_4a7270, "e8 db 8d 04 00 85 c0 74 33");

// -1 ohne Zeiger, bei Flag 2 oder Feld 0 == -1; sonst Bit 0 der Flags +0x24.
// FUNCTION: STTA 0x4ab320
int __cdecl entry_flag1_or_minus1_4ab320(void* p) {
    if (!p) return -1;
    const uint32_t f = at<uint32_t>(p, 0x24);
    if (f & 2) return -1;
    if (at(p, 0) == -1) return -1;
    return static_cast<int>(f & 1);
}
RE_HOOK(0x4ab320, entry_flag1_or_minus1_4ab320, "8b 4c 24 04 85 c9 75 04");

// Bit 18 (0x40000) im Besitzerobjekt setzen/löschen und 0x714 bzw. 0x713 senden.
// FUNCTION: STTA 0x4ae280
int __cdecl owner_flag40000_set_4ae280(int on) {
    const int g = global_5b7f08_get();
    if (!g) return 0;
    const int o = owner_obj_of(g);
    if (on) {
        at<uint32_t>(o, 0x28) |= 0x40000;
        return send_714_4a71d0();
    }
    at<uint32_t>(o, 0x28) &= 0xfffbffffu;
    return send_713_4a71f0();
}
RE_HOOK(0x4ae280, owner_flag40000_set_4ae280, "e8 cb 1d 04 00 85 c0 74 2d");

// Bit 19 (0x80000) im Besitzerobjekt setzen/löschen. Rückgabe das Besitzerobjekt.
// FUNCTION: STTA 0x4ae340
int __cdecl owner_flag80000_set_4ae340(int on) {
    const int g = global_5b7f08_get();
    if (!g) return 0;
    const int o = owner_obj_of(g);
    if (on)
        at<uint32_t>(o, 0x28) |= 0x80000;
    else
        at<uint32_t>(o, 0x28) &= 0xfff7ffffu;
    return o;
}
RE_HOOK(0x4ae340, owner_flag80000_set_4ae340, "e8 0b 1d 04 00 85 c0 74 24");

// Bit 24 der Flags +0x28 zurückgeben, Bit 25 nach *out (falls out).
// FUNCTION: STTA 0x4ae3c0
uint32_t __cdecl owner_flags28_bit24_4ae3c0(uint32_t* out) {
    const int g = global_5b7f08_get();
    if (!g) return 0;
    const int o = owner_obj_of(g);
    if (out) *out = (at<uint32_t>(o, 0x28) >> 0x19) & 1;
    return (at<uint32_t>(o, 0x28) >> 0x18) & 1;
}
RE_HOOK(0x4ae3c0, owner_flags28_bit24_4ae3c0, "e8 8b 1c 04 00 85 c0 74 23");

// Bit 23 der Flags +0x28 zurückgeben, (Feld +0x2e2c > 0) nach *out (falls out).
// FUNCTION: STTA 0x4ae3f0
uint32_t __cdecl owner_flags28_bit23_4ae3f0(uint32_t* out) {
    const int g = global_5b7f08_get();
    if (!g) return 0;
    const int o = owner_obj_of(g);
    if (out) *out = at(o, 0x2e2c) > 0 ? 1u : 0u;
    return (at<uint32_t>(o, 0x28) >> 0x17) & 1;
}
RE_HOOK(0x4ae3f0, owner_flags28_bit23_4ae3f0, "e8 5b 1c 04 00 85 c0 74 29");

// Zählt die Einträge der 0x39 Zeiger ab +0x164, deren Feld +0x54 gleich x ist.
// FUNCTION: STTA 0x4ae620
int __cdecl count_slots_field54_4ae620(void* p, int x) {
    int n = 0;
    const int* s = &at<int>(p, 0x164);
    for (int i = 0; i < 0x39; ++i)
        if (s[i] && at(s[i], 0x54) == x) ++n;
    return n;
}
RE_HOOK(0x4ae620, count_slots_field54_4ae620, "8b 4c 24 04 56 57 8b 7c 24 10");

// 1, wenn Feld +8 in {0x74, 0x75, 0x7c, 0x7d} liegt (Sprungtabelle geprüft) oder bei +8 == -1 das Feld +4 nicht -1 ist.
// FUNCTION: STTA 0x4aeca0
int __cdecl entry_kind_check_4aeca0(void* p) {
    const int k = at(p, 8);
    if (k == -1) return at(p, 4) != -1 ? 1 : 0;
    const uint32_t d = static_cast<uint32_t>(k - 0x74);
    return d <= 9 && (d <= 1 || d >= 8) ? 1 : 0;
}
RE_HOOK(0x4aeca0, entry_kind_check_4aeca0, "8b 4c 24 04 8b 41 08 83 f8 ff");

// Aus den 0x39 Zeigern ab +0x164: der erste, dann jeder mit größerem Feld +0x54 (signed), der höchstens 6 ist.
// FUNCTION: STTA 0x4affd0
int __cdecl best_slot_le6_4affd0(void* p) {
    int best = 0;
    const int* s = &at<int>(p, 0x164);
    for (int i = 0; i < 0x39; ++i) {
        const int c = s[i];
        if (!c) continue;
        if (!best || (at(c, 0x54) > at(best, 0x54) && at(c, 0x54) <= 6)) best = c;
    }
    return best;
}
RE_HOOK(0x4affd0, best_slot_le6_4affd0, "8b 4c 24 04 53 56 57 33 c0");

// ---- Paket w6_2: Listen-Knoten, Beobachter-Weiterleitungen, Kurve, Wahrheitsschalter
namespace {
auto* const w_list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const w_list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const w_heap_alloc_zero = re::orig<void* __cdecl(int, int)>(0x5323e0);
auto* const w_heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const w_global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const w_bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
void* w_off(void* p, int off) { return static_cast<uint8_t*>(p) + off; }
const char* w_str(uint32_t a) { return reinterpret_cast<const char*>(a); }
}  // namespace

// Knoten aus der Freiliste (p+0x14) oder 0xa0 Byte vom Heap, in die Liste bei p+0xc hängen.
// FUNCTION: STTA 0x4a0560
void* __cdecl list_acquire_node_a0_4a0560(void* p) {
    if (!p) return nullptr;
    void* n = list_first(w_off(p, 0x14));
    if (!n)
        n = w_heap_alloc_zero(at(p, 0), 0xa0);
    else
        list_remove(n);
    if (n) {
        at<void*>(n, 0xc) = p;
        list_push_back(w_off(p, 0xc), n);
    }
    return n;
}
RE_HOOK(0x4a0560, list_acquire_node_a0_4a0560, "56 57 8b 7c 24 0c 33 c0 85 ff");

// Eintrag mit +8 == key aus der Liste bei p+4 entfernen, vorher Nachricht 0x29 an key.
// FUNCTION: STTA 0x4a0ae0
int __cdecl listener_remove_dispatch_29_4a0ae0(void* p, int key) {
    void* l = w_off(p, 4);
    for (void* n = list_first(l); n; n = w_list_next(l, n)) {
        if (at(n, 8) == key) {
            input_dispatch(key, 0x29, reinterpret_cast<int>(p), 0);
            return w_list_delete(n);
        }
    }
    return 0;
}
RE_HOOK(0x4a0ae0, listener_remove_dispatch_29_4a0ae0, "53 55 8b 6c 24 0c 56 57");

// Nachricht 0x2a an alle Einträge der Liste bei p+4, Abbruch beim ersten Ergebnis 0.
// FUNCTION: STTA 0x4a0b40
int __cdecl listeners_dispatch_2a_4a0b40(void* p, int a, int b) {
    void* l = w_off(p, 4);
    for (void* n = list_first(l); n; n = w_list_next(l, n))
        if (!input_dispatch(at(n, 8), 0x2a, a, b)) break;
    return 0;
}
RE_HOOK(0x4a0b40, listeners_dispatch_2a_4a0b40, "8b 44 24 04 53 55 56 57");

// FUNCTION: STTA 0x4a0b90
int __cdecl listeners_dispatch_2b_4a0b90(void* p, int a, int b) {
    void* l = w_off(p, 4);
    for (void* n = list_first(l); n; n = w_list_next(l, n))
        if (!input_dispatch(at(n, 8), 0x2b, a, b)) break;
    return 0;
}
RE_HOOK(0x4a0b90, listeners_dispatch_2b_4a0b90, "8b 44 24 04 53 55 56 57");

// Kurve in x (Rückgabe ST0): unter der Schwelle bei 0x55c330 x * y * Faktor, darüber 1 - (x-1) * (x - c + 1) * k, mal y.
// x87 wie im Original (Vergleich mit FCOMP/TEST AH,1: NaN nimmt den ersten Zweig).
// FUNCTION: STTA 0x4a2490
__declspec(naked) float __cdecl mix_curve_4a2490(float x, float y) {
    __asm {
        fld dword ptr [esp + 4]
        mov edx, 0x55c330
        fcomp dword ptr [edx]
        fld dword ptr [esp + 4]
        fnstsw ax
        test ah, 1
        jz Lhigh
        fmul dword ptr [esp + 8]
        mov edx, 0x55c354
        fmul dword ptr [edx]
        ret
    Lhigh:
        mov edx, 0x55c59c
        fsub dword ptr [edx]
        mov edx, 0x55c30c
        fadd dword ptr [edx]
        fld dword ptr [esp + 4]
        fsub dword ptr [edx]
        fmulp st(1), st
        mov edx, 0x55c7d0
        fmul dword ptr [edx]
        mov edx, 0x55c30c
        fsubr dword ptr [edx]
        fmul dword ptr [esp + 8]
        ret
    }
}
RE_HOOK(0x4a2490, mix_curve_4a2490, "d9 44 24 04 d8 1d 30 c3 55 00");

// Bit 0 in +0x3054 des Objekts unter global(0x5b7f08)->+0x2c->+8 umschalten, Nachricht 0x92b.
// FUNCTION: STTA 0x4ae500
int __cdecl c1m4_toggle_truck_flag_4ae500() {
    int g = global_5b7f08_get();
    if (!g) return 0;
    int o = owner_obj_of(g);
    w_bt_log(w_str(0x56ca30));
    uint32_t f = at<uint32_t>(o, 0x3054);
    int on;
    if (f & 1) {
        at<uint32_t>(o, 0x3054) = f & 0xfffffffe;
        on = 0;
    } else {
        at<uint32_t>(o, 0x3054) = f | 1;
        on = 1;
    }
    return input_dispatch(w_global_5b7e88_get(), 0x92b, on, 0);
}
RE_HOOK(0x4ae500, c1m4_toggle_truck_flag_4ae500, "56 e8 4a 1b 04 00 85 c0");

// Objekt freigeben: 0x39 Slots ab +0x164 einzeln freigeben, dann den Block.
// FUNCTION: STTA 0x4aee70
int __cdecl obj_free_with_slots_4aee70(void* p) {
    at<uint8_t>(p, 0x90) = 0;
    for (int i = 0; i < 0x39; ++i) {
        int& s = at(p, 0x164 + i * 4);
        if (s) {
            w_heap_free_4aee60(s);
            s = 0;
        }
    }
    return heap_free(p);
}
RE_HOOK(0x4aee70, obj_free_with_slots_4aee70, "53 8b 5c 24 08 56 57");
