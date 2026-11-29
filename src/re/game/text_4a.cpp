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
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
auto* const heap_alloc_zero = re::orig<void* __cdecl(int, int)>(0x5323e0);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
void* w_off(void* p, int off) { return static_cast<uint8_t*>(p) + off; }
const char* w_str(uint32_t a) { return reinterpret_cast<const char*>(a); }
}  // namespace

// Knoten aus der Freiliste (p+0x14) oder 0xa0 Byte vom Heap, in die Liste bei p+0xc hängen.
// FUNCTION: STTA 0x4a0560
void* __cdecl list_acquire_node_a0_4a0560(void* p) {
    if (!p) return nullptr;
    void* n = list_first(w_off(p, 0x14));
    if (!n)
        n = heap_alloc_zero(at(p, 0), 0xa0);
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
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        if (at(n, 8) == key) {
            input_dispatch(key, 0x29, reinterpret_cast<int>(p), 0);
            return list_delete(n);
        }
    }
    return 0;
}
RE_HOOK(0x4a0ae0, listener_remove_dispatch_29_4a0ae0, "53 55 8b 6c 24 0c 56 57");

// Nachricht 0x2a an alle Einträge der Liste bei p+4, Abbruch beim ersten Ergebnis 0.
// FUNCTION: STTA 0x4a0b40
int __cdecl listeners_dispatch_2a_4a0b40(void* p, int a, int b) {
    void* l = w_off(p, 4);
    for (void* n = list_first(l); n; n = list_next(l, n))
        if (!input_dispatch(at(n, 8), 0x2a, a, b)) break;
    return 0;
}
RE_HOOK(0x4a0b40, listeners_dispatch_2a_4a0b40, "8b 44 24 04 53 55 56 57");

// FUNCTION: STTA 0x4a0b90
int __cdecl listeners_dispatch_2b_4a0b90(void* p, int a, int b) {
    void* l = w_off(p, 4);
    for (void* n = list_first(l); n; n = list_next(l, n))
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
    bt_log(w_str(0x56ca30));
    uint32_t f = at<uint32_t>(o, 0x3054);
    int on;
    if (f & 1) {
        at<uint32_t>(o, 0x3054) = f & 0xfffffffe;
        on = 0;
    } else {
        at<uint32_t>(o, 0x3054) = f | 1;
        on = 1;
    }
    return input_dispatch(global_5b7e88_get(), 0x92b, on, 0);
}
RE_HOOK(0x4ae500, c1m4_toggle_truck_flag_4ae500, "56 e8 4a 1b 04 00 85 c0");

// Objekt freigeben: 0x39 Slots ab +0x164 einzeln freigeben, dann den Block.
// FUNCTION: STTA 0x4aee70
int __cdecl obj_free_with_slots_4aee70(void* p) {
    at<uint8_t>(p, 0x90) = 0;
    for (int i = 0; i < 0x39; ++i) {
        int& s = at(p, 0x164 + i * 4);
        if (s) {
            heap_free_4aee60(s);
            s = 0;
        }
    }
    return heap_free(p);
}
RE_HOOK(0x4aee70, obj_free_with_slots_4aee70, "53 8b 5c 24 08 56 57");

// ---- Funktionen von 101 bis 160 Byte (Paket w7_1) ----------------------------------------------------------------
#include <cstring>

namespace {
inline void* x7_ptr(int v) { return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v))); }
auto* const chain_405570 = re::orig<int __cdecl(int)>(0x405570);
auto* const bt_fatal = re::orig<void __cdecl(const char*)>(0x531f30);
float& g_volume_min = re::global<float>(0x55c324);
float& x7_g_5cee10 = re::global<float>(0x5cee10);
}  // namespace

// Zeitschritt für eine Animation: dt (Global 0x5cee10) nach +0x18, Zeit +0x14 um dt erhöhen. Mit Bit 8 in +0x10 läuft sie
// gegen das Ziel +0x20 (Restzeit nach +0x1c, auf dt begrenzt); ist es erreicht, Bit 0x20 setzen, +0x7c des Besitzers (+0xc)
// um Bit 0x100 ergänzen und 0 liefern. Sonst 1.
// FUNCTION: STTA 0x4a0730
int __cdecl anim_step_4a0730(void* a) {
    float dt = x7_g_5cee10;
    at<float>(a, 0x18) = dt;
    uint32_t flags = at<uint32_t>(a, 0x10);
    if (!(flags & 8)) {
        at<float>(a, 0x1c) = dt;
        at<float>(a, 0x14) = dt + at<float>(a, 0x14);
        return 1;
    }
    double r = static_cast<double>(at<float>(a, 0x20)) - at<float>(a, 0x14);
    at<float>(a, 0x1c) = static_cast<float>(r);
    if (!(r > g_volume_min)) {
        at<uint32_t>(a, 0x10) = flags | 0x20;
        at<uint32_t>(at<void*>(a, 0xc), 0x7c) |= 0x100;
        at<float>(a, 0x14) = at<float>(a, 0x20);
        return 0;
    }
    at<float>(a, 0x1c) = (r < at<float>(a, 0x18)) ? static_cast<float>(r) : at<float>(a, 0x18);
    at<float>(a, 0x14) = at<float>(a, 0x18) + at<float>(a, 0x14);
    return 1;
}
RE_HOOK(0x4a0730, anim_step_4a0730, "8b 4c 24 04 a1 10 ee 5c 00");

// Nachricht 0x247 (Werte +0x88/+0x8c von a) an das Objekt von b (+0xcc); Antwort: +0x24 Bit 2 verneint, Bit 1 wählt
// zwischen Wert +4 (Gewicht +0xc) und Wert +0 (Gewicht +8), jeweils nur bei Gewicht > 0. Sonst -1.
// FUNCTION: STTA 0x4ab350
int __cdecl reply_value_4ab350(void* a, void* b) {
    if (!a || !b) return -1;
    int r = input_dispatch(at<int>(b, 0xcc), 0x247, at<int>(a, 0x88), at<int>(a, 0x8c));
    if (!r) return -1;
    void* p = x7_ptr(r);
    uint32_t f = at<uint32_t>(p, 0x24);
    if (f & 2) return -1;
    if (f & 1) {
        if (!(at<float>(p, 0xc) > g_volume_min)) return -1;
        return at<int>(p, 4);
    }
    if (!(at<float>(p, 8) > g_volume_min)) return -1;
    return at<int>(p, 0);
}
RE_HOOK(0x4ab350, reply_value_4ab350, "8b 44 24 04 85 c0 74 62 8b 4c 24 08");

// Nachricht 0x733 an global_5b7f08 mit einem Paket: pos (Bit 1), dir (Bit 2), Wert *c (Bit 4), d. Die Flags
// und nicht gesetzte Felder sind im Original uninitialisiert, hier 0.
// FUNCTION: STTA 0x4adf20
int __cdecl send_733_4adf20(const int* a, const int* b, const int* c, int d) {
    int pkt[9] = {};
    if (a) {
        pkt[0] = a[0];
        pkt[1] = a[1];
        pkt[2] = a[2];
        pkt[7] |= 1;
    }
    if (b) {
        pkt[3] = b[0];
        pkt[4] = b[1];
        pkt[5] = b[2];
        pkt[7] |= 2;
    }
    if (c) {
        pkt[6] = c[0];
        pkt[7] |= 4;
    }
    pkt[8] = d;
    return input_dispatch(global_5b7f08_get(), 0x733, static_cast<int>(reinterpret_cast<uintptr_t>(pkt)), 0);
}
RE_HOOK(0x4adf20, send_733_4adf20, "8b 44 24 04 83 ec 24 85 c0");

// Aktiven Satz (Index +0x1d10 im Objekt [[global_5b7f08+0x2c]+8]) sichern und auf Satz idx umschalten: je 13 Dwords aus
// der Tabelle +0x1b70 bzw. +0x1c40 (Stride 0x34) in den Eintrag der Kette +0x18d8 kopieren, +0x68 / +0x9c löschen.
// Rückgabe wie EAX im Original (0, Feld +0x2c oder der zuletzt behandelte Eintrag).
// FUNCTION: STTA 0x4ae020
int __cdecl set_switch_4ae020(int idx) {
    void* g = x7_ptr(global_5b7f08_get());
    if (!g) return 0;
    void* inner = at<void*>(g, 0x2c);
    void* s = at<void*>(inner, 8);
    if (!s) return static_cast<int>(reinterpret_cast<uintptr_t>(inner));
    int cur = at<int>(s, 0x1d10);
    void* n = x7_ptr(chain_405570(at<int>(s, 0x18d8 + cur * 4)));
    cur = at<int>(s, 0x1d10);
    std::memcpy(static_cast<uint8_t*>(n) + 0x2c, static_cast<uint8_t*>(s) + 0x1b70 + cur * 0x34, 0x34);
    at<int>(n, 0x68) = 0;
    at<int>(n, 0x9c) = 0;
    at<int>(s, 0x1d10) = idx;
    n = x7_ptr(chain_405570(at<int>(s, 0x18d8 + idx * 4)));
    cur = at<int>(s, 0x1d10);
    std::memcpy(static_cast<uint8_t*>(n) + 0x2c, static_cast<uint8_t*>(s) + 0x1c40 + cur * 0x34, 0x34);
    at<int>(n, 0x68) = 0;
    at<int>(n, 0x9c) = 0;
    return static_cast<int>(reinterpret_cast<uintptr_t>(n));
}
RE_HOOK(0x4ae020, set_switch_4ae020, "53 55 e8 29 20 04 00");

// Neuen Zug (0x5a0 Byte, Heap 0x869f38) anlegen und mit den Vorgabewerten besetzen ("NoName", "PlatName" u. a.).
// FUNCTION: STTA 0x4aedc0
void* __cdecl platoon_new_4aedc0() {
    uint8_t* n = static_cast<uint8_t*>(heap_alloc_zero(re::global<int>(0x869f38), 0x5a0));
    if (!n) bt_fatal(static_cast<const char*>(x7_ptr(0x56d47c)));
    *reinterpret_cast<uint32_t*>(n + 0x10) = re::global<uint32_t>(0x56d474);
    *reinterpret_cast<uint16_t*>(n + 0x14) = re::global<uint16_t>(0x56d478);
    n[0x16] = re::global<uint8_t>(0x56d47a);
    *reinterpret_cast<uint32_t*>(n + 0x50) = re::global<uint32_t>(0x56d46c);
    *reinterpret_cast<uint32_t*>(n + 0x54) = re::global<uint32_t>(0x56d470);
    *reinterpret_cast<uint32_t*>(n + 0x90) = re::global<uint32_t>(0x56d460);
    *reinterpret_cast<uint32_t*>(n + 0x94) = re::global<uint32_t>(0x56d464);
    n[0x98] = re::global<uint8_t>(0x56d468);
    *reinterpret_cast<uint32_t*>(n + 0xd8) = re::global<uint32_t>(0x56d458);
    n[0xdc] = re::global<uint8_t>(0x56d45c);
    return n;
}
RE_HOOK(0x4aedc0, platoon_new_4aedc0, "a1 38 9f 86 00 56 68 a0 05 00 00");

// ---- Funktionen bis 250 Byte (Paket w8_4) ------------------------------------------------------------------------------
namespace {
auto* const global_5b7ed0_get = re::orig<int __cdecl()>(0x4f0040);
auto* const table_592488_entry = re::orig<int __cdecl(int)>(0x4b0040);
auto* const dispatch_d15_496f10 = re::orig<int __cdecl(int)>(0x496f10);
auto* const table_active_flag20_4f3380 = re::orig<uint32_t __cdecl()>(0x4f3380);
auto* const table_active_flag2_4f33b0 = re::orig<uint32_t __cdecl()>(0x4f33b0);
auto* const table_active_id_4f3350 = re::orig<int __cdecl()>(0x4f3350);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const display_get = re::orig<int __cdecl(int, void*, int)>(0x402450);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const global_5b7f28_addr = re::orig<int __cdecl()>(0x4f00d0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);  // Rückgabe in ST0, nicht auf float gerundet
auto* const vec4_mul_matrix4_53c720 = re::orig<int __cdecl(const void*, const float*, float*)>(0x53c720);
float& g_float_one = re::global<float>(0x55c30c);
float (&g_promote_table)[9][7] = re::global<float[9][7]>(0x5b7a00);
uint8_t& g_5b79c8 = re::global<uint8_t>(0x5b79c8);
uint8_t& g_5b79f8 = re::global<uint8_t>(0x5b79f8);
uint8_t& g_56bb60 = re::global<uint8_t>(0x56bb60);
uint8_t& g_56bb20 = re::global<uint8_t>(0x56bb20);
float (&g_spline_a_5b7688)[6] = re::global<float[6]>(0x5b7688);
float (&g_spline_b_5b76c0)[6] = re::global<float[6]>(0x5b76c0);

// Vektor (x^3, x^2, x, 1) mal Matrix m nach out[4].
void spline_out_w8(const void* m, float x, float* out) {
    float in[4];
    in[0] = static_cast<float>(static_cast<double>(x) * x * x);
    in[1] = static_cast<float>(static_cast<double>(x) * x);
    in[2] = x;
    in[3] = 1.0f;
    vec4_mul_matrix4_53c720(m, in, out);
}
inline double mul_w8(float a, float b) { return static_cast<double>(a) * b; }

// Slotwert -> Objekt (0x4ae390); an dessen Eintrag msg senden (Ziel global 5b7ec4), bei 0x11f noch 0x283 an das Objekt +0xcc.
int slot_dispatch_w8(int slotval, int msg) {
    const int s = send_11a_if_cc_4ae390(x7_ptr(slotval));
    if (!s) return 0;
    int r = input_dispatch(global_5b7ec4_get(), msg, s, at(s, 0x14));
    if (msg == 0x11f) r = input_dispatch(at(s, 0xcc), 0x283, 1, 0);
    return r;
}
}  // namespace

// Feld +0xc des Tabelleneintrags 0x56cca8 zu x.
// FUNCTION: STTA 0x4ae5b0
int __cdecl table_56cca8_field_c_4ae5b0(int x) {
    return at(reinterpret_cast<int>(table_56cca8_by_threshold_4ae580(x)), 0xc);
}
RE_HOOK(0x4ae5b0, table_56cca8_field_c_4ae5b0, "8b 44 24 04 50 e8 c6 ff ff ff");

// FUNCTION: STTA 0x4aea90
int __cdecl last_not_minus1_of3_at48_4aea90(int a) {
    return last_not_minus1_of3_4aea70(reinterpret_cast<const int*>(static_cast<uintptr_t>(static_cast<uint32_t>(a + 0x48))));
}
RE_HOOK(0x4aea90, last_not_minus1_of3_at48_4aea90, "8b 44 24 04 83 c0 48 50");

// FUNCTION: STTA 0x4ae370
int __cdecl send_11a_field40_4ae370(void* p) {
    if (!p) return 0;
    return send_11a_49ad60(at(p, 0x40));
}
RE_HOOK(0x4ae370, send_11a_field40_4ae370, "8b 4c 24 04 33 c0 85 c9 74 0c");

// Bit 2 in +0x3054 des Besitzerobjekts setzen. Rückgabe das Besitzerobjekt, ohne Handle 0.
// FUNCTION: STTA 0x4ae560
int __cdecl owner_flag3054_set4_4ae560() {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    const int o = owner_obj_of(h);
    at<uint32_t>(o, 0x3054) |= 4;
    return o;
}
RE_HOOK(0x4ae560, owner_flag3054_set4_4ae560, "e8 eb 1a 04 00 85 c0 74 0d");

// Feld +4 des Eintrags der Tabelle 0x592488 zum Index +0x84 von a.
// FUNCTION: STTA 0x4aeab0
int __cdecl table_592488_field4_of_84_4aeab0(int a) {
    return at(table_592488_entry(at(a, 0x84)), 4);
}
RE_HOOK(0x4aeab0, table_592488_field4_of_84_4aeab0, "8b 44 24 04 8b 88 84 00 00 00 51");

// Nachricht 0x738 an global_5b7f08 mit Wert a, danach 0x723-Prüfung (Rückgabe wie 0x4a7270).
// FUNCTION: STTA 0x4ae120
int __cdecl dispatch_738_then_723_4ae120(int a) {
    input_dispatch(global_5b7f08_get(), 0x738, a, 0);
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4ae120, dispatch_738_then_723_4ae120, "8b 44 24 04 6a 00 50 68 38 07 00 00");

// FUNCTION: STTA 0x4ae140
int __cdecl dispatch_739_then_723_4ae140(int a) {
    input_dispatch(global_5b7f08_get(), 0x739, a, 0);
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4ae140, dispatch_739_then_723_4ae140, "8b 44 24 04 6a 00 50 68 39 07 00 00");

// FUNCTION: STTA 0x4ae160
int __cdecl dispatch_73b_then_723_4ae160(int a) {
    input_dispatch(global_5b7f08_get(), 0x73b, a, 0);
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4ae160, dispatch_73b_then_723_4ae160, "8b 44 24 04 6a 00 50 68 3b 07 00 00");

// FUNCTION: STTA 0x4ae1c0
int __cdecl dispatch_73a_then_723_4ae1c0(int a) {
    input_dispatch(global_5b7f08_get(), 0x73a, a, 0);
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4ae1c0, dispatch_73a_then_723_4ae1c0, "8b 44 24 04 6a 00 50 68 3a 07 00 00");

// Anzahl der Slots mit Feld +0x54 == x ist kleiner als das Limit in 0x56cfd8[x].
// FUNCTION: STTA 0x4ae650
int __cdecl slots_count_lt_limit_4ae650(void* p, int x) {
    const int n = count_slots_field54_4ae620(p, x);
    return n < re::global<int>(0x56cfd8 + static_cast<uint32_t>(x) * 4) ? 1 : 0;
}
RE_HOOK(0x4ae650, slots_count_lt_limit_4ae650, "8b 44 24 04 56 8b 74 24 0c 56 50");

// Alle Knoten der Liste bei p+0x94 nacheinander umhängen (0x4a06e0), bis sie leer ist.
// FUNCTION: STTA 0x4a08f0
int __cdecl node_drain_list_94_4a08f0(void* p) {
    void* l = static_cast<uint8_t*>(p) + 0x94;
    for (void* n = list_first(l); n; n = list_first(l)) node_move_to_owner_list_4a06e0(n);
    return 0;
}
RE_HOOK(0x4a08f0, node_drain_list_94_4a08f0, "8b 44 24 04 56 8d b0 94 00 00 00");

// Bit 7 der Flags +0x28 des Besitzerobjekts: a != 0 löscht, a == 0 setzt. Danach 0x723-Prüfung.
// FUNCTION: STTA 0x4adea0
int __cdecl owner_flag28_bit7_4adea0(int a) {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    const int o = owner_obj_of(h);
    if (!o) return 0;
    uint32_t& f = at<uint32_t>(o, 0x28);
    if (a)
        f &= 0xffffff7fu;
    else
        f |= 0x80;
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4adea0, owner_flag28_bit7_4adea0, "e8 ab 21 04 00 85 c0 74 25");

// Bit 8 der Flags +0x28: a != 0 löscht, a == 0 setzt. Danach 0x723-Prüfung.
// FUNCTION: STTA 0x4aded0
int __cdecl owner_flag28_bit8_4aded0(int a) {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    const int o = owner_obj_of(h);
    if (!o) return 0;
    uint32_t& f = at<uint32_t>(o, 0x28);
    if (a)
        f &= 0xfffffeffu;
    else
        f |= 0x100;
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4aded0, owner_flag28_bit8_4aded0, "e8 7b 21 04 00 85 c0 74 25");

// Nachricht 0x737 mit Wert a, dann 0xd15 mit (a != 0), dann 0x723-Prüfung.
// FUNCTION: STTA 0x4ae0e0
int __cdecl dispatch_737_d15_4ae0e0(int a) {
    input_dispatch(global_5b7f08_get(), 0x737, a, 0);
    dispatch_d15_496f10(a != 0 ? 1 : 0);
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4ae0e0, dispatch_737_d15_4ae0e0, "56 8b 74 24 08 6a 00 56 68 37 07 00 00");

// Kette bei p+0x140 (verkettet über +0x10) Knoten für Knoten in die Liste bei a+8 vorn einhängen, Kopf auf 0.
// FUNCTION: STTA 0x4a6c40
int __cdecl chain_140_move_front_8_4a6c40(void* a, void* p) {
    void* n = at<void*>(p, 0x140);
    while (n) {
        void* next = at<void*>(n, 0x10);
        list_move_front_8_4a6c80(a, n);
        n = next;
    }
    at<void*>(p, 0x140) = nullptr;
    return 0;
}
RE_HOOK(0x4a6c40, chain_140_move_front_8_4a6c40, "53 8b 5c 24 0c 8b 83 40 01 00 00 85 c0");

// Ist Bit 7 der Flags +0x28 des Besitzerobjekts nicht gesetzt und gibt es einen aktiven Tabelleneintrag, die drei Werte ab
// +0x10 nach *out (falls out) kopieren und 1 liefern, sonst 0.
// FUNCTION: STTA 0x4ae4a0
int __cdecl active_pos_copy_4ae4a0(int* out) {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    const int o = owner_obj_of(h);
    if (at<uint8_t>(o, 0x28) & 0x80) return 0;
    if (!table_active_flag20_4f3380() && !table_active_flag2_4f33b0()) return 0;
    const int e = table_active_id_4f3350();
    if (!e) return 0;
    if (out) {
        out[0] = at(e, 0x10);
        out[1] = at(e, 0x14);
        out[2] = at(e, 0x18);
    }
    return 1;
}
RE_HOOK(0x4ae4a0, active_pos_copy_4ae4a0, "e8 ab 1b 04 00 85 c0 74 46");

// Knoten der Freiliste (p+0x24) in die Liste p+0x18 hängen, Werte a (+8) und b (+0x14) sowie p+0x3c (+0x20) eintragen,
// als aktuellen Knoten p+0x20 setzen. Mit Bit 6 in +0xd8 noch +0xb8 / +0x2c in den Knoten (wie im Original ohne Nullprüfung).
// FUNCTION: STTA 0x4a46f0
int __cdecl node_add_pos_pair_4a46f0(void* p, const int* a, const int* b) {
    void* n = node_take_or_alloc_34_4a4320(at<void*>(p, 0x24));
    if (n) {
        list_push_back(static_cast<uint8_t*>(p) + 0x18, n);
        at(n, 0x8) = a[0];
        at(n, 0xc) = a[1];
        at(n, 0x10) = a[2];
        at(n, 0x14) = b[0];
        at(n, 0x18) = b[1];
        at(n, 0x1c) = b[2];
        at(n, 0x20) = at(p, 0x3c);
    }
    const uint8_t fl = at<uint8_t>(p, 0xd8);
    at<void*>(p, 0x20) = n;
    if (fl & 0x40) {
        at(n, 0x2c) = at(p, 0xb8);
        at(n, 0x30) = at(p, 0x2c);
    }
    return static_cast<int>(reinterpret_cast<uintptr_t>(n));
}
RE_HOOK(0x4a46f0, node_add_pos_pair_4a46f0, "56 57 8b 7c 24 0c 8b 47 24 50");

// Stufen bis b hochzählen (Zähler +0x54), dabei je Stufe die Zeile der Tabelle 0x5b7a00 auf die sieben Werte ab +0x5c addieren.
// Danach +0x58 = Tabelleneintrag (0x4ae580) zu +0x7c. Rückgabe a.
// FUNCTION: STTA 0x4ae720
int __cdecl promote_apply_levels_4ae720(void* a, int b) {
    while (at(a, 0x54) < b) {
        const int idx = ++at(a, 0x54);
        const float* row = &g_promote_table[0][0] + idx * 7;
        for (int k = 0; k < 7; ++k) at<float>(a, 0x5c + k * 4) = row[k] + at<float>(a, 0x5c + k * 4);
    }
    at<const char*>(a, 0x58) = table_56cca8_by_threshold_4ae580(at(a, 0x7c));
    return static_cast<int>(reinterpret_cast<uintptr_t>(a));
}
RE_HOOK(0x4ae720, promote_apply_levels_4ae720, "8b 54 24 08 56 8b 74 24 08 39 56 54");

// a != 0: +0xf70 des Besitzerobjekts = 0x1000, Bit 0 von +0x3054 löschen, 0x92b senden, Bit 8 von +0x5c im Objekt von
// global_5b7ed0 setzen. a == 0: +0xf70 = 0, Bit 8 dort löschen. Danach 0x723-Prüfung.
// FUNCTION: STTA 0x4ade10
int __cdecl owner_set_mode_f70_4ade10(int a) {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    const int s = owner_obj_of(h);
    if (s) {
        const int e = owner_obj_of(global_5b7ed0_get());
        if (a) {
            at(s, 0xf70) = 0x1000;
            at<uint32_t>(s, 0x3054) &= 0xfffffffeu;
            input_dispatch(global_5b7e88_get(), 0x92b, 0, 0);
            if (e) at<uint32_t>(e, 0x5c) |= 0x100;
        } else {
            at(s, 0xf70) = 0;
            if (e) at<uint32_t>(e, 0x5c) &= 0xfffffeffu;
        }
    }
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4ade10, owner_set_mode_f70_4ade10, "e8 3b 22 04 00 85 c0");

// Knoten (0x24 Byte) aus der Freiliste (Besitzer +0xc, +0x38) oder vom Heap holen, füllen, in die Liste p+0x94 hängen und
// 0x33 an das Objekt von p+8 (+0x14) senden. 0 bei Heap-Fehler.
// FUNCTION: STTA 0x4a0630
void* __cdecl list_node_add_33_4a0630(void* p, int b, int c, uint32_t d) {
    void* owner = at<void*>(p, 0xc);
    void* n = list_first(static_cast<uint8_t*>(owner) + 0x38);
    if (!n) {
        n = heap_alloc(at<void*>(owner, 0), 0x24);
        if (!n) return nullptr;
    } else {
        list_remove(n);
    }
    at<uint32_t>(n, 0x10) = d;
    at<void*>(n, 0xc) = p;
    at(n, 0x8) = b;
    at(n, 0x20) = (d & 8) ? c : 0;
    at(n, 0x18) = 0;
    at(n, 0x14) = 0;
    if (at<uint32_t>(p, 0x7c) & 0x200) at<uint32_t>(n, 0x10) |= 0x10;
    list_push_back(static_cast<uint8_t*>(p) + 0x94, n);
    input_dispatch(at(at<void*>(p, 8), 0x14), 0x33, static_cast<int>(reinterpret_cast<uintptr_t>(n)), 0);
    return n;
}
RE_HOOK(0x4a0630, list_node_add_33_4a0630, "56 57 8b 7c 24 0c 8b 47 0c 83 c0 38");

// Ohne b: a + 0x2eb8. Sonst Render-Ziel (b+0xc bei c == 1, sonst b+8) über display_get an die Funktion +0x7c der
// Renderertabelle, den Block 0x5b79c8 (Größe 0x40, Skalierung 1.0) zurücksetzen und seine Adresse liefern.
// FUNCTION: STTA 0x4aebb0
int __cdecl renderer_view_reset_4aebb0(int a, void* b, int c) {
    if (!b) return a + 0x2eb8;
    uint8_t* rt = renderer_table();
    const int target = (c == 1) ? at(b, 0xc) : at(b, 8);
    const int d = display_get(target, &g_5b79f8, 1);
    reinterpret_cast<int(__cdecl*)(int)>(at<uint32_t>(rt, 0x7c))(d);
    uint8_t* g = &g_5b79c8;
    at<uint32_t>(g, 0x14) = 0x40;
    at<uint32_t>(g, 0x18) = 0x40;
    at<uint32_t>(g, 0x8) = 0;
    at<uint32_t>(g, 0x20) = 0;
    at<uint32_t>(g, 0x28) = 0x3f800000;
    at<uint32_t>(g, 0x24) = 0;
    at<uint32_t>(g, 0x2c) = 0x3f800000;
    at<uint32_t>(g, 0xc) = 0;
    at<uint32_t>(g, 0x10) = 0;
    return static_cast<int>(reinterpret_cast<uintptr_t>(g));
}
RE_HOOK(0x4aebb0, renderer_view_reset_4aebb0, "56 8b 74 24 0c 85 f6 75 0b");

// 4 (Teilname "Fort_Wall" oder "Building") bzw. 3 ("Bridge"), wenn eines der Teile der Liste +0x28 (Zähler vorn, ohne
// Bit 26 in +0xc) so heißt. Sonst Feld +0x68 des Objekts global_5b7f28, auf 0 nach unten begrenzt.
// FUNCTION: STTA 0x4a6540
int __cdecl part_kind_4a6540(void* p) {
    if (p) {
        void* s = at<void*>(p, 0x28);
        if (s && at<uint32_t>(s, 0) != 0) {
            uint32_t i = 0;
            int off = 4;
            do {
                const int part = at(s, off);
                if (!(at<uint32_t>(p, 0xc) & 0x4000000)) {
                    const char* name = reinterpret_cast<const char*>(at(part, 0xb4) + 0x1c);
                    if (strcmpi_crt(name, w_str(0x56585c)) == 0) return 4;
                    if (strcmpi_crt(name, w_str(0x56bd04)) == 0) return 3;
                    if (strcmpi_crt(name, w_str(0x56bcf8)) == 0) return 4;
                }
                s = at<void*>(p, 0x28);
                ++i;
                off += 4;
            } while (i < at<uint32_t>(s, 0));
        }
    }
    const int v = at(global_5b7f28_addr(), 0x68);
    return v < 0 ? 0 : v;
}
RE_HOOK(0x4a6540, part_kind_4a6540, "53 55 56 57 8b 7c 24 14 85 ff 74 7d");

// Zwei Werte (q[0] Anteil, q[1] Dauer) in Zustand p: Restzeit +0x80 und Anteil +0x84. Kein Schritt bei q[1] == 0 (oder NaN).
// FUNCTION: STTA 0x4a5660
void __cdecl float_pair_step_4a5660(void* p, const float* q, int c) {
    float& v80 = at<float>(p, 0x80);
    float& v84 = at<float>(p, 0x84);
    if (!(v80 > g_volume_min)) {
        v84 = q[0] + v84;
    } else {
        if (q[1] == g_volume_min || q[1] != q[1]) return;
        const float t = static_cast<float>(-(static_cast<double>(v80) / q[1]));
        const double nv = static_cast<double>(v80) + q[1];
        v80 = static_cast<float>(nv);
        if (!(nv > g_volume_min))
            v84 = q[0] + v84;
        else if (c == 0 && !(t >= g_float_one))
            v84 = static_cast<float>(static_cast<double>(t) * q[0] + v84);
    }
    if (!(v84 >= g_volume_min)) v84 = 0.0f;
    if (!(v80 >= g_volume_min)) v80 = 0.0f;
}
RE_HOOK(0x4a5660, float_pair_step_4a5660, "8b 4c 24 04 d9 81 80 00 00 00");

// Punkt auf einer Kurve (Matrix 0x56bb60) im Parameter x: out = Summe der Matrix-Ergebnisse o[0..3] mal den Basen
// 0x5b7688 / 0x5b76c0.
// FUNCTION: STTA 0x4a0cf0
void __cdecl spline_eval_4a0cf0(float x, float* out) {
    float o[4];
    spline_out_w8(&g_56bb60, x, o);
    const float* a = g_spline_a_5b7688;
    const float* b = g_spline_b_5b76c0;
    out[0] = static_cast<float>(mul_w8(b[0], o[3]) + mul_w8(b[3], o[2]) + mul_w8(a[3], o[1]) + mul_w8(a[0], o[0]));
    out[1] = static_cast<float>(mul_w8(b[1], o[3]) + mul_w8(b[4], o[2]) + mul_w8(a[4], o[1]) + mul_w8(a[1], o[0]));
    out[2] = static_cast<float>(mul_w8(b[2], o[3]) + mul_w8(b[5], o[2]) + mul_w8(a[5], o[1]) + mul_w8(a[2], o[0]));
}
RE_HOOK(0x4a0cf0, spline_eval_4a0cf0, "83 ec 20 d9 44 24 24 d8 4c 24 24");

// Wie 0x4a0cf0 mit Matrix 0x56bb20 und anderer Zuordnung der Basen.
// FUNCTION: STTA 0x4a0dd0
void __cdecl spline_eval_4a0dd0(float x, float* out) {
    float o[4];
    spline_out_w8(&g_56bb20, x, o);
    const float* a = g_spline_a_5b7688;
    const float* b = g_spline_b_5b76c0;
    out[0] = static_cast<float>(mul_w8(b[3], o[3]) + mul_w8(a[3], o[2]) + mul_w8(b[0], o[1]) + mul_w8(a[0], o[0]));
    out[1] = static_cast<float>(mul_w8(b[4], o[3]) + mul_w8(a[4], o[2]) + mul_w8(b[1], o[1]) + mul_w8(a[1], o[0]));
    out[2] = static_cast<float>(mul_w8(b[5], o[3]) + mul_w8(a[5], o[2]) + mul_w8(b[2], o[1]) + mul_w8(a[2], o[0]));
}
RE_HOOK(0x4a0dd0, spline_eval_4a0dd0, "83 ec 20 d9 44 24 24 d8 4c 24 24");

// Nachricht msg an die sechs Slots ab p+0xdbc + (n*6-6)*0x14 und an den Slot p+0xf24+(n-1)*0x14 (Slotwert -> 0x4ae390).
// Rückgabe wie im Original: Ergebnis des letzten Slots.
// FUNCTION: STTA 0x4ace30
int __cdecl slots_dispatch_6_plus_1_4ace30(void* p, int n, int msg) {
    const uint32_t hi = static_cast<uint32_t>(n) * 6;
    const uint32_t lo = hi - 6;
    if (lo < hi) {
        uint32_t addr = lo * 0x14;
        for (int i = 0; i < 6; ++i, addr += 0x14) slot_dispatch_w8(at(p, 0xdbc + static_cast<int>(addr)), msg);
    }
    return slot_dispatch_w8(at(p, 0xf24 + (n - 1) * 0x14), msg);
}
RE_HOOK(0x4ace30, slots_dispatch_6_plus_1_4ace30, "8b 44 24 08 53 55 8b 5c 24 14");

// Geschwindigkeit p (3 Floats) um q * (c / b) erhöhen, z nach unten auf 0 begrenzen (nur für die Länge), Betrag über d
// herunterskalieren; p[2] wird zuletzt auf min(z, d) gesetzt.
// FUNCTION: STTA 0x4a66f0
void __cdecl vec_accum_clamp_4a66f0(float* p, const float* q, float b, float d, float c) {
    const double t = static_cast<double>(c) / b;
    const float dx = static_cast<float>(t * q[0]);
    const float dy = static_cast<float>(t * q[1]);
    const double dz = t * q[2];
    const float x = dx + p[0];
    p[0] = x;
    const float y = dy + p[1];
    p[1] = y;
    const double zd = dz + static_cast<double>(p[2]);
    p[2] = static_cast<float>(zd);
    const float zf = static_cast<float>(zd);
    if (!(zd >= g_volume_min)) p[2] = 0.0f;
    const double sum = mul_w8(p[2], p[2]) + mul_w8(y, y) + mul_w8(x, x);
    if (sum > mul_w8(d, d)) {
        const double f = static_cast<double>(d) / sqrt_guarded_53c9f0(static_cast<float>(sum));
        p[0] = static_cast<float>(f * p[0]);
        p[1] = static_cast<float>(f * p[1]);
        p[2] = static_cast<float>(f * p[2]);
    }
    p[2] = (zf > d) ? d : zf;
}
RE_HOOK(0x4a66f0, vec_accum_clamp_4a66f0, "83 ec 0c d9 44 24 20 d8 74 24 18");

// ---- Welle 9, Paket 1 (0x4a0000 bis 0x4affff) ----
namespace {
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_is_empty = re::orig<int __cdecl(void*)>(0x53c1a0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const slot_by_field40_from_24_4b03e0 = re::orig<int __cdecl(int, int)>(0x4b03e0);
auto* const table_entry_set_537960 =
    re::orig<int __cdecl(int, int, int, int, int, int, int, int, int, int, int, int, int)>(0x537960);
auto* const table_entry_4aeb70 = re::orig<void* __cdecl(void*, int)>(0x4aeb70);
auto* const rect_update_all_405600 = re::orig<int __cdecl(void*, float, float)>(0x405600);
auto* const global_5b7ef4_get = re::orig<int __cdecl()>(0x4effb0);
auto* const obj_pos_dir_get_49e9e0 = re::orig<int __cdecl(int, int, float*, float*)>(0x49e9e0);
auto* const message_deliver = re::orig<int __cdecl(int, int, int, int, int)>(0x537db0);
auto* const list_find_byte_e_488520 = re::orig<void* __cdecl(void*, uint32_t)>(0x488520);
auto* const next_same_byte_488560 = re::orig<void* __cdecl(void*, void*)>(0x488560);
auto* const fieldc_bit25_4a0be0 = re::orig<int __cdecl(int, int)>(0x4a0be0);
float& g_scale_55c568 = re::global<float>(0x55c568);
float& g_const_55c388 = re::global<float>(0x55c388);
float& g_const_55c758 = re::global<float>(0x55c758);
float& g_const_55c32c = re::global<float>(0x55c32c);
uint8_t*& g_obj_5b79c0 = re::global<uint8_t*>(0x5b79c0);
}  // namespace

// send_733 (0x4adf20) mit viertem Argument 0.
// FUNCTION: STTA 0x4adf00
int __cdecl send_733_flag0_4adf00(const int* a, const int* b, const int* c) { return send_733_4adf20(a, b, c, 0); }
RE_HOOK(0x4adf00, send_733_flag0_4adf00, "8b 44 24 0c 8b 4c 24 08 8b 54 24 04");

// 1, wenn der Tabellenwert zu +0x7c (0x4ae5b0) über dem Zähler +0x54 liegt (vorzeichenbehaftet).
// FUNCTION: STTA 0x4ae600
int __cdecl table_field_c_gt_field54_4ae600(void* p) {
    return table_56cca8_field_c_4ae5b0(at(p, 0x7c)) > at(p, 0x54) ? 1 : 0;
}
RE_HOOK(0x4ae600, table_field_c_gt_field54_4ae600, "56 8b 74 24 08 8b 46 7c 50");

// Knoten b leeren (0x4a08f0), aus seiner Liste lösen und vorn in die Liste bei a+0x14 setzen. Ohne a oder b nichts.
// FUNCTION: STTA 0x4a05c0
int __cdecl node_requeue_into_14_4a05c0(void* a, void* b) {
    if (!a || !b) return 0;
    node_drain_list_94_4a08f0(b);
    list_remove(b);
    return list_push_front(static_cast<uint8_t*>(a) + 0x14, b);
}
RE_HOOK(0x4a05c0, node_requeue_into_14_4a05c0, "56 57 8b 7c 24 0c 85 ff 74 21");

// Bit 0x400 in +0x44 der drei Einträge +0x1f4, +0x20c, +0x224 des Objekts 0x4f0290 setzen (soweit vorhanden).
// Rückgabe wie im Original: der letzte geladene Eintrag (+0x224).
// FUNCTION: STTA 0x4ae240
int __cdecl owner_slots_flag400_set_4ae240() {
    const int o = global_5b7e90_field_94_4f0290();
    if (const int e = at(o, 0x1f4)) at<uint32_t>(e, 0x44) |= 0x400;
    if (const int e = at(o, 0x20c)) at<uint32_t>(e, 0x44) |= 0x400;
    const int e = at(o, 0x224);
    if (e) at<uint32_t>(e, 0x44) |= 0x400;
    return e;
}
RE_HOOK(0x4ae240, owner_slots_flag400_set_4ae240, "e8 4b 20 04 00 8b 88 f4 01 00 00");

// Eintrag p+0x30 im Besitzer 0x4f0290 nachschlagen (Tabelle ab 0x24) und den Knoten send_11a(p+0x30) prüfen:
// 0 bei gesetztem Bit 1 im Eintrag oder ohne Knoten, 1 bei Knotenart 0x68 bis 0x6d, sonst Bit 10 des Eintrags.
// FUNCTION: STTA 0x4acf10
int __cdecl slot_ready_bit10_4acf10(void* p) {
    const int key = at(p, 0x30);
    const int slot = slot_by_field40_from_24_4b03e0(global_5b7e90_field_94_4f0290(), key);
    const int node = send_11a_49ad60(key);
    const uint32_t f = at<uint32_t>(slot, 0x44);
    if (f & 2) return 0;
    if (!node) return 0;
    const uint32_t kind = at<uint32_t>(node, 0x1c);
    if (kind >= 0x68 && kind <= 0x6d) return 1;
    return (f >> 10) & 1;
}
RE_HOOK(0x4acf10, slot_ready_bit10_4acf10, "56 8b 74 24 08 57 8b 46 30 50");

// Tabelleneintrag 0xc5 (Rückruf 0x4a73d0, 8, 0x307c) über 0x537960 setzen. 1, wenn das gelang.
// Im Original gehen von den 13 Stapelwörtern nur die ersten fünf (und ein Byte des sechsten) definiert mit; der Rest
// ist Stapelinhalt. Hier Nullen.
// FUNCTION: STTA 0x4a7160
int __cdecl table_entry_set_c5_4a7160() {
    return table_entry_set_537960(0xc5, 0x4a73d0, 8, 0x307c, 0, 0, 0, 0, 0, 0, 0, 0, 0) != 0 ? 1 : 0;
}
RE_HOOK(0x4a7160, table_entry_set_c5_4a7160, "83 ec 34 56 57 83 ec 34 33 c0");

// Eintrag von a nach den Flags in b+0x44: mit Bit 1 je nach Bit 3, Bit 4 die Tabelleneintrag-Art 1, 2 oder 3
// (0x4aeb70), sonst den Eintrag 0x4aead0 zum letzten Wert ungleich -1 aus b.
// FUNCTION: STTA 0x4aeaf0
void* __cdecl entry_by_flags_4aeaf0(void* a, int b) {
    const uint32_t f = at<uint32_t>(b, 0x44);
    if (!(f & 2)) return entry52_unless_dead_4aead0(a, last_not_minus1_of3_at48_4aea90(b));
    if (f & 8) return table_entry_4aeb70(a, 1);
    if (f & 0x10) return table_entry_4aeb70(a, 2);
    return table_entry_4aeb70(a, 3);
}
RE_HOOK(0x4aeaf0, entry_by_flags_4aeaf0, "8b 4c 24 08 8b 41 44 a8 02");

// Stufen des Objekts auf den Tabellenwert zu +0x7c anheben (wie 0x4ae720), Rückgabe p.
// FUNCTION: STTA 0x4ae680
int __cdecl promote_to_table_level_4ae680(void* p) {
    const int lim = table_56cca8_field_c_4ae5b0(at(p, 0x7c));
    return promote_apply_levels_4ae720(p, lim);
}
RE_HOOK(0x4ae680, promote_to_table_level_4ae680, "56 8b 74 24 08 8b 46 7c 50");

// Position/Richtung zum Objekt +0xa0 holen (Skalierung 1.6f), Richtung mit g_scale_55c568 multiplizieren, Zähler +0xb0
// erhöhen; ist er danach nicht 0, mit z + g_const_55c388 ein Paar an den Knoten hängen (0x4a46f0). Rückgabe wie 0x49e9e0.
// FUNCTION: STTA 0x4a4770
int __cdecl obj_pos_dir_add_pair_4a4770(void* p) {
    float dir[3];
    float pos[3];
    const int r = obj_pos_dir_get_49e9e0(at(p, 0xa0), 0x3fcccccd, pos, dir);
    dir[0] = dir[0] * g_scale_55c568;
    const int n = at(p, 0xb0) + 1;
    dir[1] = dir[1] * g_scale_55c568;
    at(p, 0xb0) = n;
    dir[2] = dir[2] * g_scale_55c568;
    if (n != 0) {
        pos[2] = pos[2] + g_const_55c388;
        node_add_pos_pair_4a46f0(p, reinterpret_cast<const int*>(pos), reinterpret_cast<const int*>(dir));
    }
    return r;
}
RE_HOOK(0x4a4770, obj_pos_dir_add_pair_4a4770, "83 ec 18 56 8b 74 24 20 8d 44 24 04");

// Alle Listen (Anzahl +0x44 * +0x48, je 8 Byte ab +0x10) leeren (Knoten per 0x4a6c40 nach vorn), dann +0x10, +0 und
// das Objekt selbst freigeben. Rückgabe: letztes heap_free.
// FUNCTION: STTA 0x4a6ba0
int __cdecl chain_destroy_4a6ba0(void* p) {
    if (!p) return 0;
    for (uint32_t i = 0; i < static_cast<uint32_t>(at(p, 0x44) * at(p, 0x48)); ++i) {
        void* l = at<uint8_t*>(p, 0x10) + i * 8;
        while (!list_is_empty(l)) chain_140_move_front_8_4a6c40(p, at<void*>(list_first(l), 8));
    }
    if (at<void*>(p, 0x10)) heap_free(at<void*>(p, 0x10));
    if (at<void*>(p, 0)) heap_free(at<void*>(p, 0));
    return heap_free(p);
}
RE_HOOK(0x4a6ba0, chain_destroy_4a6ba0, "56 8b 74 24 08 85 f6");

// Vier Rechtecklisten (+0x40, +0x1120, +0x1d1c, +0x1644) an die Anzeige anpassen (0x405600): Versatz aus Anzeigegröße
// (display+0x10/+0x14) minus Größe des Fensterobjekts.
// FUNCTION: STTA 0x4ad1f0
int __cdecl rects_update_screen_4ad1f0(void* p) {
    uint8_t* const win = at<uint8_t*>(p, 0x10);
    uint8_t* const w0 = at<uint8_t*>(at<uint8_t*>(win, 0xc), 0);
    const float fx = at<float>(display_get(0, nullptr, 0), 0x10) - static_cast<float>(at(w0, 0x4c));
    const float fy = at<float>(display_get(0, nullptr, 0), 0x14) - static_cast<float>(at(w0, 0x50));
    rect_update_all_405600(at<void*>(p, 0x40), fx, fy);
    uint8_t* const c = at<uint8_t*>(at<uint8_t*>(win, 0xc), 0x34);
    rect_update_all_405600(at<void*>(p, 0x1120), fx - (static_cast<float>(at(c, 0x4c)) - g_const_55c758), fy);
    uint8_t* const d = at<uint8_t*>(at<uint8_t*>(win, 0xc), 0xc);
    const float dy = at<float>(display_get(0, nullptr, 0), 0x14) - static_cast<float>(at(d, 0x50));
    rect_update_all_405600(at<void*>(p, 0x1d1c), 0.0f, dy);
    return rect_update_all_405600(at<void*>(p, 0x1644), 0.0f, 0.0f);
}
RE_HOOK(0x4ad1f0, rects_update_screen_4ad1f0, "51 53 56 8b 74 24 10 57 8b 7e 10");

namespace {
uint8_t* display_ptr() { return reinterpret_cast<uint8_t*>(display_get(0, nullptr, 0)); }
}  // namespace

// Die 21 Einträge +0x1f4 bis +0x244 des Objekts 0x4f0290 in die Tabelle ab p+0xdbc (je 0x14 Byte) übernehmen; zählt die
// Einträge mit Bit 0x800000 im Knoten send_11a(+0x40) nach +0x3c, merkt den Index (+0x38) und die Kennung (+0x30) des
// besten Eintrags (größtes +0x54; die Einträge 0, 6, 12 haben Vorrang, der erste davon gilt).
// FUNCTION: STTA 0x4a9820
void __cdecl slots_scan_best_4a9820(void* p) {
    int best = -4;
    bool found = false;
    int res = 0;
    at(p, 0x3c) = 0;
    uint8_t* slotp = static_cast<uint8_t*>(p) + 0xdbc;
    int i = 0;
    for (int off = 0x1f4; off < 0x248; off += 4, ++i, slotp += 0x14) {
        const int s = at(global_5b7e90_field_94_4f0290(), off);
        at(slotp, 0) = s;
        if (!s) continue;
        const int node = send_11a_49ad60(at(s, 0x40));
        if (!node || !(at<uint32_t>(node, 0x18) & 0x800000)) continue;
        if (!found) {
            const int cur = at(at(slotp, 0), 0x54);
            if (i == 0 || i == 6 || i == 12) {
                found = true;
                res = at(s, 0x40);
                best = cur;
                at(p, 0x38) = i;
            } else if (cur > best) {
                res = at(s, 0x40);
                best = cur;
                at(p, 0x38) = i;
            }
        }
        ++at(p, 0x3c);
    }
    at(p, 0x30) = res;
}
RE_HOOK(0x4a9820, slots_scan_best_4a9820, "83 ec 08 53 8b 5c 24 10 55 56 33 f6");

// Fahrzeug v wechselt den Knoten (+0x9c) auf node: Nachrichten 0x31 (alter) und 0x32 (neuer) an +0x8->+0x14, bei
// gesetztem Bit 25 im Besitzer (+0xc) die Listener 0x2b (alter) und 0x2a (neuer), bei Bit 31 im Knoten Logzeile.
// FUNCTION: STTA 0x4a0bf0
void __cdecl vehicle_set_node_4a0bf0(int, int v, int node) {
    if (node == at(v, 0x9c)) return;
    int t = at(at(v, 8), 0x14);
    if (t) input_dispatch(t, 0x31, v, at(v, 0x9c));
    t = at(at(v, 8), 0x14);
    if (t) input_dispatch(t, 0x32, v, node);
    int c = at(v, 0x9c);
    if (c && node != c) {
        if (fieldc_bit25_4a0be0(at(v, 0xc), c)) listeners_dispatch_2b_4a0b90(reinterpret_cast<void*>(at(v, 0xc)), c, v);
    }
    if (node && node != at(v, 0x9c)) {
        if (fieldc_bit25_4a0be0(at(v, 0xc), node))
            listeners_dispatch_2a_4a0b40(reinterpret_cast<void*>(at(v, 0xc)), node, v);
    }
    c = at(v, 0x9c);
    if (c && node != c && (at<uint32_t>(c, 0xc) & 0x80000000u))
        bt_log(reinterpret_cast<const char*>(0x56bafc), v, at(c, 8));
    if (node && node != at(v, 0x9c) && (at<uint32_t>(node, 0xc) & 0x80000000u))
        bt_log(reinterpret_cast<const char*>(0x56bad4), v, at(node, 8));
    at(v, 0x9c) = node;
}
RE_HOOK(0x4a0bf0, vehicle_set_node_4a0bf0, "56 8b 74 24 0c 57 8b 7c 24 14 8b 8e 9c");

// Block 0x40 aus dem Heap h anlegen: Zähler f (+0x1c), 1.0/f (+0x20), Werte a2, obj, obj+0x3c34, vier Listen (+4, +0xc,
// +0x14, +0x38) und eine Kopie der je drei Werte (+0x10) aller Knoten mit Byte +0xe == 0x20 in obj (+0x30, Anzahl +0x34).
// FUNCTION: STTA 0x4a0920
void* __cdecl obj_new_40_4a0920(void* h, int a2, void* obj, float f) {
    if (!h) return nullptr;
    uint8_t* n = static_cast<uint8_t*>(heap_alloc(h, 0x40));
    if (n) {
        const float q = g_float_one / f;
        at<float>(n, 0x1c) = f;
        at<void*>(n, 0) = h;
        at<void*>(n, 0x28) = obj;
        at<float>(n, 0x20) = q;
        at(n, 0x24) = a2;
        at(n, 0x2c) = at(obj, 0x3c34);
        list_init(n + 4);
        list_init(n + 0xc);
        list_init(n + 0x14);
        list_init(n + 0x38);
    }
    int cnt = 0;
    for (void* k = list_find_byte_e_488520(obj, 0x20); k; k = next_same_byte_488560(obj, k)) ++cnt;
    if (!n) return nullptr;
    at(n, 0x34) = 0;
    at(n, 0x30) = 0;
    if (cnt != 0) {
        uint8_t* buf = static_cast<uint8_t*>(heap_alloc(h, cnt * 12));
        at<uint8_t*>(n, 0x30) = buf;
        if (buf) {
            at(n, 0x34) = cnt;
            void* k = list_find_byte_e_488520(obj, 0x20);
            int off = 0;
            while (k) {
                uint8_t* src = at<uint8_t*>(k, 8) + 0x10;
                uint8_t* dst = at<uint8_t*>(n, 0x30) + off;
                off += 12;
                at(dst, 0) = at(src, 0);
                at(dst, 4) = at(src, 4);
                at(dst, 8) = at(src, 8);
                k = next_same_byte_488560(obj, k);
            }
        }
    }
    return n;
}
RE_HOOK(0x4a0920, obj_new_40_4a0920, "53 55 8b 6c 24 0c 33 c0 56 57");

// Eingabe-Nachricht 0x1313 mit einer Effektbeschreibung (Position pos, Farben nach Antwort 0x255 des Besitzers +0xcc,
// Besitzer owner) an global_5b7ef4. Im Original sind einige Felder der Beschreibung Stapelinhalt, hier Nullen.
// FUNCTION: STTA 0x4a48f0
int __cdecl effect_spawn_4a48f0(int owner, const int* pos) {
    uint32_t c1, c2;
    switch (static_cast<uint32_t>(input_dispatch(at(owner, 0xcc), 0x255, 0, 0))) {
        case 0: c1 = 0xe1000080u; c2 = 0xe10000ffu; break;
        case 1: c1 = 0xe1465080u; c2 = 0xe18ca0ffu; break;
        case 2: c1 = 0xe1804000u; c2 = 0xe1ff8000u; break;
        case 3: c1 = 0xe1800000u; c2 = 0xe1ff0000u; break;
        default: c1 = 0xff000000u; c2 = 0xff202020u; break;
    }
    uint32_t s[0x18] = {};
    s[0] = pos[0];
    s[1] = pos[1];
    s[2] = pos[2];
    s[6] = 0x3e19999au;
    s[7] = 0x3e19999au;
    s[8] = 0x3dcccccdu;
    s[10] = 0x28;
    s[11] = 0;
    s[14] = c1;
    s[16] = c2;
    s[18] = 3;
    s[19] = 6;
    s[20] = static_cast<uint32_t>(owner);
    s[21] = 0x1e8c;
    return input_dispatch(global_5b7ef4_get(), 0x1313, static_cast<int>(reinterpret_cast<uintptr_t>(s)), 0);
}
RE_HOOK(0x4a48f0, effect_spawn_4a48f0, "83 ec 58 56 8b 74 24 60 6a 00 6a 00");

// Wie 0x4a48f0, aber mit zwei Positionen (a1, a2; z von a1 plus Konstante 0x55c32c) und vier Werten, danach hängt es die
// Position a5 (z plus Konstante) mit a6 an den neuen Knoten (0x4a46f0). Rückgabe der Knoten. Nicht gesetzte Felder: Nullen.
// FUNCTION: STTA 0x4a4a00
int __cdecl effect_spawn_pair_4a4a00(void* a1, void* a2, int a3, int a4, void* a5, const int* a6, int a7, int a8) {
    uint32_t t[0x18] = {};
    t[0] = at<uint32_t>(a1, 0);
    t[1] = at<uint32_t>(a1, 4);
    at<float>(t, 8) = at<float>(a1, 8) + g_const_55c32c;
    t[3] = at<uint32_t>(a2, 0);
    t[4] = at<uint32_t>(a2, 4);
    t[5] = at<uint32_t>(a2, 8);
    t[6] = 0x3e19999au;
    t[7] = 0x3e19999au;
    t[8] = 0x3dcccccdu;
    t[10] = 0x20;
    t[11] = 0;
    t[14] = static_cast<uint32_t>(a3);
    t[15] = static_cast<uint32_t>(a7);
    t[16] = static_cast<uint32_t>(a4);
    t[17] = static_cast<uint32_t>(a8);
    t[18] = 3;
    t[19] = 6;
    t[21] = 0x3c8e;
    const int r = input_dispatch(global_5b7ef4_get(), 0x1313, static_cast<int>(reinterpret_cast<uintptr_t>(t)), 0);
    uint32_t u[3];
    u[0] = at<uint32_t>(a5, 0);
    u[1] = at<uint32_t>(a5, 4);
    at<float>(u, 8) = at<float>(a5, 8) + g_const_55c32c;
    node_add_pos_pair_4a46f0(reinterpret_cast<void*>(static_cast<intptr_t>(r)), reinterpret_cast<const int*>(u), a6);
    return r;
}
RE_HOOK(0x4a4a00, effect_spawn_pair_4a4a00, "83 ec 64 8b 4c 24 74 8b 44 24 70");

// Prüft, ob der Punkt (x, y) in einem der Bereiche des Objekts 0x5b79c0 (+0x2c -> +8) liegt (Grenzen aus Anzeigegröße
// minus Fenstergröße, Vergleiche im Float-Bereich und im Ganzzahl-Bereich). 1 oder 0.
// FUNCTION: STTA 0x4a72b0
int __cdecl screen_point_test_4a72b0(int x, int y) {
    if (!g_obj_5b79c0) return 0;
    uint8_t* const e = at<uint8_t*>(at<uint8_t*>(g_obj_5b79c0, 0x2c), 8);
    if (!at(e, 0x18)) return 0;
    uint8_t* const w = at<uint8_t*>(e, 0x10);
    uint8_t* const w0 = at<uint8_t*>(at<uint8_t*>(w, 0xc), 0);
    const float a = at<float>(display_ptr(), 0x14) - static_cast<float>(at(w0, 0x50));
    const float b = at<float>(display_ptr(), 0x10) - static_cast<float>(at(w0, 0x4c));
    const float fy = static_cast<float>(y);
    if (fy > a && static_cast<float>(x) > b) return 1;
    if ((at<uint8_t>(e, 0x1c) & 8) && fy > a) {
        const float c = b - static_cast<float>(at(at<uint8_t*>(at<uint8_t*>(w, 0xc), 0x34), 0x4c));
        if (!(c >= static_cast<float>(x))) return 1;
    }
    const int slot = slot_by_field40_from_24_4b03e0(global_5b7e90_field_94_4f0290(), at(e, 0x30));
    if (!slot) return 0;
    uint8_t* const ecx = at<uint8_t*>(w, 0xc);
    uint8_t* const q = at<uint8_t*>(ecx, 0x14);
    if (y < at(q, 0x50) && x < at(q, 0x4c)) return 1;
    uint8_t* const r = at<uint8_t*>(ecx, 0xc);
    const float d = at<float>(display_ptr(), 0x14) - static_cast<float>(at(r, 0x50));
    if (!(d >= fy) && x < at(r, 0x4c)) return 1;
    return 0;
}
RE_HOOK(0x4a72b0, screen_point_test_4a72b0, "a1 c0 79 5b 00 83 ec 0c 85 c0");

// Alle Knoten der Liste p+0x94 einen Schritt weiterführen (0x4a0730), bei Erfolg Nachricht 0x35 an den Empfänger
// ([[[n+0xc]+8]+0x14]) und dessen Ergebnis (Bits 0 bis 2) in out[0] sammeln; out[0..7] vorher auf 0. Knoten mit Bit 5
// werden danach verschoben (0x4a06e0), wenn +0x7c Bit 8 gesetzt ist. 1, wenn out[0] nicht 0, sonst 0.
// FUNCTION: STTA 0x4a07c0
int __cdecl anim_list_step_4a07c0(void* p, uint32_t* out) {
    uint8_t* const l = static_cast<uint8_t*>(p) + 0x94;
    if (list_is_empty(l)) return 0;
    for (int i = 0; i < 8; ++i) out[i] = 0;
    at<uint32_t>(p, 0x7c) |= 0x200;
    for (void* n = list_first(l); n; n = list_next(l, n)) {
        const uint32_t f = at<uint32_t>(n, 0x10);
        if (f & 0x20) continue;
        if (f & 0x10) {
            at<uint32_t>(n, 0x10) = f & ~0x10u;
            continue;
        }
        if (!anim_step_4a0730(n)) continue;
        const int t = at(at(at(n, 0xc), 8), 0x14);
        if (!t) continue;
        const int r = message_deliver(t, 0, 0x35, static_cast<int>(reinterpret_cast<uintptr_t>(n)),
                                      static_cast<int>(reinterpret_cast<uintptr_t>(out)));
        out[0] |= static_cast<uint32_t>(r) & 7;
    }
    const uint32_t fl = at<uint32_t>(p, 0x7c);
    at<uint32_t>(p, 0x7c) = fl & ~0x200u;
    if (fl & 0x100) {
        void* n = list_first(l);
        while (n) {
            void* next = list_next(l, n);
            if (at<uint8_t>(n, 0x10) & 0x20) node_move_to_owner_list_4a06e0(n);
            n = next;
        }
    }
    return out[0] != 0 ? 1 : 0;
}
RE_HOOK(0x4a07c0, anim_list_step_4a07c0, "51 53 55 56 57 8b 7c 24 18 33 db");
