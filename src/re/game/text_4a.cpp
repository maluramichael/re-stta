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
int owner_obj_of(int h) {
    return at(at(h, 0x2c), 8);
}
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
void* w_off(void* p, int off) {
    return static_cast<uint8_t*>(p) + off;
}
const char* w_str(uint32_t a) {
    return reinterpret_cast<const char*>(a);
}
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

// Kurve in x (Rückgabe ST0): unter der Schwelle bei 0x55c330 x * y * Faktor, darüber 1 - (x-1) * (x - c + 1) * k, mal
// y. x87 wie im Original (Vergleich mit FCOMP/TEST AH,1: NaN nimmt den ersten Zweig).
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
inline void* x7_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v)));
}
auto* const chain_405570 = re::orig<int __cdecl(int)>(0x405570);
auto* const bt_fatal = re::orig<void __cdecl(const char*)>(0x531f30);
float& g_volume_min = re::global<float>(0x55c324);
float& x7_g_5cee10 = re::global<float>(0x5cee10);
}  // namespace

// Zeitschritt für eine Animation: dt (Global 0x5cee10) nach +0x18, Zeit +0x14 um dt erhöhen. Mit Bit 8 in +0x10 läuft
// sie gegen das Ziel +0x20 (Restzeit nach +0x1c, auf dt begrenzt); ist es erreicht, Bit 0x20 setzen, +0x7c des
// Besitzers (+0xc) um Bit 0x100 ergänzen und 0 liefern. Sonst 1.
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

// ---- Funktionen bis 250 Byte (Paket w8_4)
// ------------------------------------------------------------------------------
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
auto* const sqrt_guarded_53c9f0 =
    re::orig<double __cdecl(float)>(0x53c9f0);  // Rückgabe in ST0, nicht auf float gerundet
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
inline double mul_w8(float a, float b) {
    return static_cast<double>(a) * b;
}

// Slotwert -> Objekt (0x4ae390); an dessen Eintrag msg senden (Ziel global 5b7ec4), bei 0x11f noch 0x283 an das Objekt
// +0xcc.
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
    return last_not_minus1_of3_4aea70(
        reinterpret_cast<const int*>(static_cast<uintptr_t>(static_cast<uint32_t>(a + 0x48))));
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

// Ist Bit 7 der Flags +0x28 des Besitzerobjekts nicht gesetzt und gibt es einen aktiven Tabelleneintrag, die drei Werte
// ab +0x10 nach *out (falls out) kopieren und 1 liefern, sonst 0.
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
// als aktuellen Knoten p+0x20 setzen. Mit Bit 6 in +0xd8 noch +0xb8 / +0x2c in den Knoten (wie im Original ohne
// Nullprüfung).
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

// Stufen bis b hochzählen (Zähler +0x54), dabei je Stufe die Zeile der Tabelle 0x5b7a00 auf die sieben Werte ab +0x5c
// addieren. Danach +0x58 = Tabelleneintrag (0x4ae580) zu +0x7c. Rückgabe a.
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

// Knoten (0x24 Byte) aus der Freiliste (Besitzer +0xc, +0x38) oder vom Heap holen, füllen, in die Liste p+0x94 hängen
// und 0x33 an das Objekt von p+8 (+0x14) senden. 0 bei Heap-Fehler.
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

// Zwei Werte (q[0] Anteil, q[1] Dauer) in Zustand p: Restzeit +0x80 und Anteil +0x84. Kein Schritt bei q[1] == 0 (oder
// NaN).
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
int __cdecl send_733_flag0_4adf00(const int* a, const int* b, const int* c) {
    return send_733_4adf20(a, b, c, 0);
}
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
// erhöhen; ist er danach nicht 0, mit z + g_const_55c388 ein Paar an den Knoten hängen (0x4a46f0). Rückgabe wie
// 0x49e9e0.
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
uint8_t* display_ptr() {
    return reinterpret_cast<uint8_t*>(display_get(0, nullptr, 0));
}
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
// +0x14, +0x38) und eine Kopie der je drei Werte (+0x10) aller Knoten mit Byte +0xe == 0x20 in obj (+0x30, Anzahl
// +0x34).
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
        case 0:
            c1 = 0xe1000080u;
            c2 = 0xe10000ffu;
            break;
        case 1:
            c1 = 0xe1465080u;
            c2 = 0xe18ca0ffu;
            break;
        case 2:
            c1 = 0xe1804000u;
            c2 = 0xe1ff8000u;
            break;
        case 3:
            c1 = 0xe1800000u;
            c2 = 0xe1ff0000u;
            break;
        default:
            c1 = 0xff000000u;
            c2 = 0xff202020u;
            break;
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

// Wie 0x4a48f0, aber mit zwei Positionen (a1, a2; z von a1 plus Konstante 0x55c32c) und vier Werten, danach hängt es
// die Position a5 (z plus Konstante) mit a6 an den neuen Knoten (0x4a46f0). Rückgabe der Knoten. Nicht gesetzte Felder:
// Nullen.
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

// ---- Paket w10_4 ----------------------------------------------------------------------------------------------------
namespace {
auto* const float_to_int = re::orig<int __cdecl(float)>(0x53e5e0);
auto* const ceil_to_int_53c1f0 = re::orig<int __cdecl(float)>(0x53c1f0);
auto* const obj_set_flag4_list_4056a0 = re::orig<int __cdecl(void*, int)>(0x4056a0);
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const list_set_obj_48_405670 = re::orig<int __cdecl(void*, int)>(0x405670);
auto* const node_reparent_list_405710 = re::orig<int __cdecl(void*, int)>(0x405710);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);

// 13 Wörter kopieren (rep movsd mit ecx = 0xd).
void copy13(void* dst, const void* src) {
    uint32_t* d = static_cast<uint32_t*>(dst);
    const uint32_t* s = static_cast<const uint32_t*>(src);
    for (int i = 0; i < 13; ++i) d[i] = s[i];
}
}  // namespace

// Alle Knoten der Liste bei a+0xc nacheinander in die Liste bei a+0x14 umhängen (0x4a05c0). Rückgabe: letztes Ergebnis
// von list_is_empty.
// FUNCTION: STTA 0x4a05f0
int __cdecl list_c_requeue_all_4a05f0(void* a) {
    if (!a) return 0;
    void* l = static_cast<uint8_t*>(a) + 0xc;
    int e = list_is_empty(l);
    while (!e) {
        node_requeue_into_14_4a05c0(a, list_first(l));
        e = list_is_empty(l);
    }
    return e;
}
RE_HOOK(0x4a05f0, list_c_requeue_all_4a05f0, "56 57 8b 7c 24 0c 85 ff 74 2a");

// Gitter: Zellbereich des Objekts o (Mittelpunkt +0x20/+0x24, Radius +0x2c, Zellmaß g+0x38/+0x3c) bestimmen. Hat er
// sich gegenüber +0x144/+0x148/+0x14c geändert, die Zellknoten des Objekts neu einhängen (Kette +0x140, Listen ab
// g+0x10). Die x87-Zwischenwerte sind in double nachgerechnet; die Stapelplätze der Argumente nutzt das Original nur
// als Zwischenspeicher.
// FUNCTION: STTA 0x4a6ca0
void __cdecl grid_object_cells_update_4a6ca0(void* g, void* o) {
    const double cx = at<float>(o, 0x20);
    const double cy = at<float>(o, 0x24);
    const double r = at<float>(o, 0x2c);
    const double sx = at<float>(g, 0x38);
    const double sy = at<float>(g, 0x3c);
    const float y0 = static_cast<float>(cy - r);
    const float x1 = static_cast<float>(r + cx);
    const float y1 = static_cast<float>(cy + r);
    const int ix0 = float_to_int(static_cast<float>((cx - r) * sx));
    const int iy0 = float_to_int(static_cast<float>(static_cast<double>(y0) * sy));
    const int ix1 = ceil_to_int_53c1f0(static_cast<float>(static_cast<double>(x1) * sx));
    const int iy1 = ceil_to_int_53c1f0(static_cast<float>(static_cast<double>(y1) * sy));
    const int dimx = at(g, 0x44);
    const int first = dimx * iy0 + ix0;
    const int width = ix1 - ix0;
    const int stride = dimx - width;
    if (at(o, 0x144) == first && at(o, 0x148) == width && at(o, 0x14c) == iy1 - iy0) return;
    chain_140_move_front_8_4a6c40(g, o);
    int idx = first;
    for (int y = iy0; y < iy1; ++y) {
        for (int x = ix0; x < ix1; ++x) {
            if (static_cast<uint32_t>(y) < at<uint32_t>(g, 0x48) && static_cast<uint32_t>(x) < at<uint32_t>(g, 0x44)) {
                void* n = list_take_first_8_4a6e10(g);
                if (n) {
                    at<void*>(n, 0x10) = at<void*>(o, 0x140);
                    at<void*>(o, 0x140) = n;
                    at<void*>(n, 8) = o;
                    at(n, 0xc) = idx;
                    list_push_back(at<uint8_t*>(g, 0x10) + idx * 8, n);
                }
            }
            ++idx;
        }
        idx += stride;
    }
}
RE_HOOK(0x4a6ca0, grid_object_cells_update_4a6ca0, "83 ec 24 53 55 56 8b 74 24 38 57");

// Vier Eckpunkte (je 0x1c Byte) auf dem Stapel aufbauen und über die Methode +0xec der Schnittstelle
// ([[a1+0x50]+0x74]+8) zeichnen (4 Punkte, Flag 1, Wert a2+0x30). Argumente a1 (Zeichner), a2 (Bild), a3 bis a6
// Zusatzwerte. Als naked asm: das Original rechnet in x87 mit einem Rundungsschritt je FST/FSTP, bitgleich nur so.
// FUNCTION: STTA 0x4ac4b0
__declspec(naked) void __cdecl draw_quad_scaled_4ac4b0(int, int, const float*, int, int, const float*) {
    __asm {
        sub esp, 0x80
        mov ecx, dword ptr [esp + 0x88]
        push esi
        mov esi, dword ptr [esp + 0x88]
        push edi
        mov eax, dword ptr [ecx + 0x14]
        mov edi, dword ptr [esp + 0x94]
        mov dword ptr [esp + 0x14], eax
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x8], eax
        mov eax, dword ptr [ecx + 0x18]
        fild dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x10], eax
        cdq
        fsubr dword ptr [edi]
        sub eax, edx
        mov edx, dword ptr [ecx + 0x24]
        sar eax, 0x1
        fadd dword ptr [esi + 0x20]
        mov dword ptr [esp + 0xc], eax
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0x98]
        mov eax, dword ptr [ecx + 0x20]
        fadd dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [ecx + 0x20]
        mov dword ptr [esp + 0x48], edx
        mov edx, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x2c], eax
        fstp dword ptr [esp + 0x8]
        fild dword ptr [esp + 0xc]
        mov eax, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [esp + 0x9c]
        fsubr dword ptr [edi + 0x4]
        mov edi, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x3c], edi
        mov edi, dword ptr [esp + 0x98]
        fadd dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x44], edi
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x70], eax
        fadd dword ptr [esi + 0x14]
        mov esi, dword ptr [esi + 0x50]
        fst dword ptr [esp + 0x24]
        fld dword ptr [ecx + 0x2c]
        fmul dword ptr [edx + 0x4]
        fadd dword ptr [ecx + 0x24]
        fst dword ptr [esp + 0x4c]
        fild dword ptr [esp + 0x10]
        fmul dword ptr [edx + 0x4]
        fadd st(0), st(2)
        fst dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [ecx + 0x28]
        fmul dword ptr [edx]
        fadd dword ptr [ecx + 0x20]
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x68]
        fild dword ptr [esp + 0x14]
        fmul dword ptr [edx]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x5c], edx
        mov edx, edi
        fadd dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x80], edx
        mov edx, dword ptr [ecx + 0x24]
        mov dword ptr [esp + 0x84], edx
        mov edx, edi
        fst dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x7c], edx
        fstp dword ptr [esp + 0x78]
        mov eax, dword ptr [esi + 0x74]
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [ecx + 0x30]
        push eax
        push 0x1
        lea ecx, [esp + 0x20]
        push 0x4
        push ecx
        push esi
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop edi
        pop esi
        add esp, 0x80
        ret
    }
}
RE_HOOK(0x4ac4b0, draw_quad_scaled_4ac4b0, "81 ec 80 00 00 00");

// Wie draw_quad_scaled_4ac4b0, aber v-Koordinaten mit (1.0 - a6[1]) gespiegelt.
// FUNCTION: STTA 0x4ac610
__declspec(naked) void __cdecl draw_quad_scaled_flipv_4ac610(int, int, const float*, int, int, const float*) {
    __asm {
        sub esp, 0x84
        mov ecx, dword ptr [esp + 0x8c]
        push esi
        mov esi, dword ptr [esp + 0x8c]
        push edi
        mov eax, dword ptr [ecx + 0x14]
        mov edi, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x14], eax
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x8], eax
        mov eax, dword ptr [ecx + 0x18]
        fild dword ptr [esp + 0x8]
        mov dword ptr [esp + 0xc], eax
        cdq
        fsubr dword ptr [edi]
        sub eax, edx
        mov edx, dword ptr [esp + 0xa4]
        sar eax, 0x1
        fadd dword ptr [esi + 0x20]
        mov dword ptr [esp + 0x8], eax
        mov eax, dword ptr [ecx + 0x20]
        mov dword ptr [esp + 0x30], eax
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x18]
        fild dword ptr [esp + 0x8]
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x24], eax
        mov eax, dword ptr [esp + 0x9c]
        fsubr dword ptr [edi + 0x4]
        mov edi, dword ptr [ecx + 0x20]
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esp + 0xa0]
        mov dword ptr [esp + 0x4c], edi
        fadd dword ptr [esi + 0x24]
        mov edi, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esp + 0x40], edi
        mov edi, dword ptr [esp + 0x9c]
        fadd dword ptr [esi + 0x14]
        mov dword ptr [esp + 0x48], edi
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x58], eax
        fstp dword ptr [esp + 0x8]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [edx + 0x4]
        fst dword ptr [esp + 0x10]
        fmul dword ptr [ecx + 0x2c]
        fadd dword ptr [ecx + 0x24]
        fst dword ptr [esp + 0x34]
        fild dword ptr [esp + 0xc]
        fst dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x8]
        fst dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [ecx + 0x2c]
        fadd dword ptr [ecx + 0x24]
        fst dword ptr [esp + 0x50]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x8]
        fst dword ptr [esp + 0x8]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [ecx + 0x28]
        fmul dword ptr [edx]
        fadd dword ptr [ecx + 0x20]
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x6c]
        fild dword ptr [esp + 0x14]
        fmul dword ptr [edx]
        mov edx, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x60], edx
        mov edx, edi
        fadd dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x64], edx
        mov edx, dword ptr [esp + 0xc]
        fst dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x5c]
        mov esi, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0x84], edx
        mov edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x74], eax
        fstp dword ptr [esp + 0x88]
        mov dword ptr [esp + 0x78], edx
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x7c], edx
        mov edx, edi
        mov dword ptr [esp + 0x80], edx
        mov eax, dword ptr [esi + 0x74]
        mov edx, dword ptr [eax + 0x8]
        mov eax, dword ptr [ecx + 0x30]
        push eax
        push 0x1
        lea ecx, [esp + 0x24]
        push 0x4
        push ecx
        push esi
        call dword ptr [edx + 0xec]
        add esp, 0x14
        pop edi
        pop esi
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x4ac610, draw_quad_scaled_flipv_4ac610, "81 ec 84 00 00 00");

// Wie draw_quad_scaled_4ac4b0, aber ohne Skalierung: Lage aus a2+0x30/+0x34/+0x40/+0x44 und a1+0x20/+0x24 (minus 1.0),
// Bild a3.
// FUNCTION: STTA 0x4accf0
__declspec(naked) void __cdecl draw_quad_offset_4accf0(int, int, int, int, int, int) {
    __asm {
        sub esp, 0x7c
        mov eax, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x80]
        push esi
        fld dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        fadd dword ptr [edx + 0x20]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x4]
        fld dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        mov eax, dword ptr [esp + 0x8c]
        fadd dword ptr [edx + 0x24]
        mov esi, dword ptr [eax + 0x20]
        mov ecx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x40], esi
        mov esi, dword ptr [esp + 0x4]
        fsub dword ptr ds:[0x55c30c]
        mov dword ptr [esp + 0x34], esi
        mov esi, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x3c], esi
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [eax + 0x24]
        mov edx, dword ptr [edx + 0x50]
        fst dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [esp + 0x4]
        mov dword ptr [esp + 0x18], ecx
        mov ecx, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [esp + 0x90]
        fst dword ptr [esp + 0x44]
        fild dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x14], ecx
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esp + 0x4c], ecx
        mov dword ptr [esp + 0x68], ecx
        fadd st(0), st(2)
        fadd dword ptr ds:[0x55c358]
        fst dword ptr [esp + 0x8]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        mov esi, dword ptr [esp + 0x8]
        mov dword ptr [esp + 0x54], esi
        mov esi, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x58], esi
        fst dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x5c]
        mov esi, dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x60]
        fild dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x78], esi
        mov esi, dword ptr [eax + 0x24]
        mov eax, dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x7c], esi
        fadd dword ptr [esp + 0x4]
        mov esi, dword ptr [esp + 0x98]
        push eax
        mov dword ptr [esp + 0x78], esi
        push 0x1
        fadd dword ptr ds:[0x55c358]
        lea eax, [esp + 0x18]
        push 0x4
        push eax
        push edx
        fst dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x80]
        fstp dword ptr [esp + 0x84]
        mov ecx, dword ptr [edx + 0x74]
        mov ecx, dword ptr [ecx + 0x8]
        call dword ptr [ecx + 0xec]
        add esp, 0x14
        pop esi
        add esp, 0x7c
        ret
    }
}
RE_HOOK(0x4accf0, draw_quad_offset_4accf0, "83 ec 7c 8b 84 24 84 00 00 00");

// Liste a+0x1120 (Objekt 0x34 des Eintrags +0x10/+0x10) vorbereiten, acht Objekte 0x32 bis 0x39 daraus in a+0x1124
// ablegen, ihre Daten (3 mal 13 Wörter) in die Datensätze ab a+0x1144 (je 0xa0 Byte) sichern und aus den Vorlagen ab
// a+0xf80 (je 0x34 Byte) neu setzen, danach Flag 4 an allen acht löschen. Rückgabe: Ergebnis des letzten 0x4056e0.
// FUNCTION: STTA 0x4ada40
uint32_t __cdecl panel_slots_init_4ada40(void* a, int b) {
    void* list = at<void*>(at<void*>(at<void*>(a, 0x10), 0x10), 0x34);
    at<void*>(a, 0x1120) = list;
    obj_set_flag4_list_4056a0(list, 1);
    input_dispatch_82f_all_4055b0(list, 1);
    rect_update_all_405600(list, 0.0f, 0.0f);
    list_set_obj_48_405670(list, 0x3fd9999a);
    node_reparent_list_405710(list, b);
    void** objs = reinterpret_cast<void**>(static_cast<uint8_t*>(a) + 0x1124);
    uint8_t* rec = static_cast<uint8_t*>(a) + 0x1144;
    for (int i = 0; i < 8; ++i, rec += 0xa0) {
        void* o = list_find_obj_by_10_405530(at<void*>(a, 0x1120), i + 0x32);
        objs[i] = o;
        at<void*>(o, 0x64) = rec;
        const int c = chain_405570(reinterpret_cast<int>(o));
        at(rec, 0x9c) = i;
        copy13(rec, &at(c, 0x2c));
        copy13(rec + 0x34, &at(c, 0x60));
        copy13(rec + 0x68, &at(c, 0x94));
        at<uint32_t>(c, 0x24) = 0xffc8c8c8;
        at<uint32_t>(c, 0x20) = 0xffc8c8ff;
        at<uint32_t>(c, 8) &= 0xfffffcff;
    }
    const uint8_t* src = static_cast<uint8_t*>(a) + 0xf80;
    for (int i = 0; i < 8; ++i, src += 0x34) {
        void* o = objs[i];
        const int c = chain_405570(reinterpret_cast<int>(o));
        at(at<void*>(o, 0x64), 0x9c) = i;
        copy13(&at(c, 0x2c), src);
        at(c, 0x68) = 0;
        at(c, 0x9c) = 0;
    }
    uint32_t r = 0;
    for (int i = 0; i < 8; ++i) r = obj_set_flag4_4056e0(objs[i], 0);
    return r;
}
RE_HOOK(0x4ada40, panel_slots_init_4ada40, "51 53 55 56 8b 74 24 14 57 6a 01");

// Bit 0x20000 im Feld +0x28 des Besitzerobjekts setzen und 0x733 (0x4adf00) mit Nullargumenten senden. Ohne Handle 0.
// FUNCTION: STTA 0x4ae210
int __cdecl owner_flag28_set_send_733_4ae210() {
    const int h = global_5b7f08_get();
    if (!h) return 0;
    at<uint32_t>(owner_obj_of(h), 0x28) |= 0x20000;
    return send_733_flag0_4adf00(nullptr, nullptr, nullptr);
}
RE_HOOK(0x4ae210, owner_flag28_set_send_733_4ae210, "e8 3b 1e 04 00 85 c0 74 1b");

// +0x7c = Wert aus Tabelle 0x56ccb8 zum Schlüssel +0x54, +0x58 = Tabelleneintrag 0x56cca8 dazu, +0x54 = 0, dann Stufe
// hochsetzen (0x4ae680).
// FUNCTION: STTA 0x4ae7b0
int __cdecl table_level_reset_4ae7b0(void* p) {
    const int v = at(table_56ccb8_by_key_4ae5d0(at(p, 0x54)), 4);
    at(p, 0x7c) = v;
    at<uint32_t>(p, 0x58) = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(table_56cca8_by_threshold_4ae580(v)));
    at(p, 0x54) = 0;
    return promote_to_table_level_4ae680(p);
}
RE_HOOK(0x4ae7b0, table_level_reset_4ae7b0, "56 8b 74 24 08 8b 46 54 50");

// ---- Paket w11_10 ---------------------------------------------------------------------------------------------------
namespace {
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const global_5b7ff0_get = re::orig<int __cdecl()>(0x4f00c0);
auto* const table_entry_4aeb50 = re::orig<void* __cdecl(void*, int)>(0x4aeb50);
auto* const quad_submit_rect_53aeb0 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53aeb0);
auto* const quad_submit_53a900 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53a900);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument und Ergebnis über ST0 / EAX
auto* const field150_eq_4c_4a7070 = re::orig<int __cdecl(void*, void*)>(0x4a7070);
auto* const field4c_copy_4a7050 = re::orig<void* __cdecl(void*, void*)>(0x4a7050);
auto* const find_next_by_key_405590 = re::orig<void* __cdecl(int, int)>(0x405590);
auto* const slot_state_global_5b7ec8_4eb190 = re::orig<int __cdecl(int)>(0x4eb190);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const send_122_49ab00 = re::orig<int __cdecl()>(0x49ab00);

// Vergleich wie FCOMP + TEST AH,0x40: gleich oder ungeordnet (NaN) gilt als gleich.
bool fcomp_equal(float a, float b) {
    return !(a < b) && !(a > b);
}
}  // namespace

// Objekt mit drei Listen freigeben: Liste +0xc zurück nach +0x14 (0x4a05f0), alle Knoten der Liste +0x14 entfernen und
// freigeben, Listen +4 und +0x38 leeren, den Puffer +0x30 und das Objekt selbst freigeben. Ohne Objekt 0 (im Original
// bleibt EAX unverändert).
// FUNCTION: STTA 0x4a0a30
int __cdecl obj_free_with_lists_4a0a30(void* p) {
    if (!p) return 0;
    list_c_requeue_all_4a05f0(p);
    void* l = static_cast<uint8_t*>(p) + 0x14;
    while (!list_is_empty(l)) {
        void* n = list_first(l);
        list_remove(n);
        heap_free(n);
    }
    list_free_all(static_cast<uint8_t*>(p) + 4);
    heap_free(at<void*>(p, 0x30));
    list_free_all(static_cast<uint8_t*>(p) + 0x38);
    return heap_free(p);
}
RE_HOOK(0x4a0a30, obj_free_with_lists_4a0a30, "53 8b 5c 24 08 85 db 74 5f 57");

// Die 21 Einträge ab p+0xdbc (je 0x14 Byte, Marke aus p+0x44 + 4 * i) für draw_quad_offset_4accf0 durchgehen:
// ohne Bit 1 (+0x44) mit Bit 0x800000 im Knoten send_11a(+0x40) mit Farbe 0xffffed52 (Besitzer == p+0x30) oder
// 0xffffa800, Größe 2.0; die Einträge mit Bit 1 werden gezählt (+0xf78, bei Änderung 0x723 senden) und danach mit Farbe
// -1 und Größe 1.2 gezeichnet.
// FUNCTION: STTA 0x4acc00
void __cdecl slots_draw_all_4acc00(int dev, void* p) {
    int count = 0;
    for (int i = 0; i < 0x15; ++i) {
        const int e = at(p, 0xdbc + i * 0x14);
        if (!e) continue;
        if (!(at<uint8_t>(e, 0x44) & 1)) {
            const int n = send_11a_field40_4ae370(reinterpret_cast<void*>(e));
            if (n && (at<uint32_t>(n, 0x18) & 0x800000)) {
                const int color = at(n, 0x10) == at(p, 0x30) ? 0xffffed52 : 0xffffa800;
                draw_quad_offset_4accf0(dev, at(p, 0x44 + i * 4), at(p, 0x20), color, reinterpret_cast<int>(p),
                                        0x40000000);
            }
        } else {
            ++count;
        }
    }
    if (at(p, 0xf78) != count) {
        at(p, 0xf78) = count;
        dispatch_723_if_marked_4a7270();
    }
    for (int i = 0; i < 0x15; ++i) {
        const int e = at(p, 0xdbc + i * 0x14);
        if (e && (at<uint8_t>(e, 0x44) & 1))
            draw_quad_offset_4accf0(dev, at(p, 0x44 + i * 4), at(p, 0xf6c), -1, reinterpret_cast<int>(p), 0x3f99999a);
    }
}
RE_HOOK(0x4acc00, slots_draw_all_4acc00, "51 53 55 56 8b 74 24 18 57");

// Panel anlegen: Listenobjekt aus dem Eintrag +0x10 in +0x1d1c, Flag und Rechteck setzen, unter parent einhängen; 17
// Objekte (Kennung 0x19 bis 0x29) in +0x1d20 samt je drei 13-Wörter-Vorlagen (Datensätze ab +0x1d64, je 0xa0 Byte),
// Farben setzen und Bit 8/9 löschen, danach 13 Vorlagen (Schlüssel aus Eintrag +0xc -> +0x28) ab +0x280c und 17
// (Schlüssel +0x2c) ab +0x2ab0 (je 0x34 Byte) kopieren.
// FUNCTION: STTA 0x4ad880
void __cdecl panel_init_obj_slots_4ad880(void* p, void* parent) {
    const int a = at(p, 0x10);
    void* list = at<void*>(at(a, 0x10), 0xc);
    const int owner = at(at(a, 0xc), 0xc);
    at<void*>(p, 0x1d1c) = list;
    obj_set_flag4_list_4056a0(list, 1);
    input_dispatch_82f_all_4055b0(at<void*>(p, 0x1d1c), 1);
    const int disp = display_get(0, nullptr, 0);
    rect_update_all_405600(at<void*>(p, 0x1d1c), 0,
                           static_cast<float>(at<float>(disp, 0x14) - static_cast<double>(at(owner, 0x50))));
    list_set_obj_48_405670(at<void*>(p, 0x1d1c), 0x3fc00000);
    node_reparent_list_405710(at<void*>(p, 0x1d1c), reinterpret_cast<int>(parent));
    uint8_t* const base = static_cast<uint8_t*>(p);
    for (int i = 0; i < 0x11; ++i) {
        uint8_t* rec = base + 0x1d64 + i * 0xa0;
        void* o = list_find_obj_by_10_405530(at<void*>(p, 0x1d1c), i + 0x19);
        at<void*>(p, 0x1d20 + i * 4) = o;
        at<void*>(o, 0x64) = rec;
        uint8_t* c = reinterpret_cast<uint8_t*>(chain_405570(reinterpret_cast<int>(o)));
        at(rec, 0x9c) = i;
        copy13(rec, c + 0x2c);
        copy13(rec + 0x34, c + 0x60);
        copy13(rec + 0x68, c + 0x94);
        at<uint32_t>(c, 0x24) = 0xffc8c8c8;
        at<uint32_t>(c, 0x20) = 0xffc8c8ff;
        at<uint32_t>(c, 8) &= 0xfffffcff;
    }
    const int key1 = at(at(a, 0xc), 0x28);
    for (int i = 0; i < 0xd; ++i) {
        uint8_t* d = base + 0x2804 + i * 0x34;
        copy13(d, find_next_by_key_405590(key1, i));
        at(d, 8) = 0x64;
        at(d, 0x10) = 0;
        at(d, 0xc) = 0;
    }
    const int key2 = at(at(a, 0xc), 0x2c);
    for (int i = 0; i < 0x11; ++i) {
        uint8_t* d = base + 0x2aa8 + i * 0x34;
        copy13(d, find_next_by_key_405590(key2, i));
        at(d, 8) = 0x64;
        at(d, 0x10) = 0;
        at(d, 0xc) = 0;
    }
}
RE_HOOK(0x4ad880, panel_init_obj_slots_4ad880, "51 53 55 56 8b 74 24 14 57 6a 01");

// Flags für die Anzeige eines Slots: *f1 = b+0xf70, *f2 = b+0xf74, dann je nach Antwort der Nachrichten 0x21c/0x248 und
// dem Typ
// (+0x1c) des Knotens send_11a_if_cc(a) Bits setzen (Typ 0x5c bis 0x84 über eine Sprungtabelle).
// FUNCTION: STTA 0x4acf70
void __cdecl slot_flags_collect_4acf70(void* a, void* b, uint32_t* f1, uint32_t* f2) {
    const int n = send_11a_if_cc_4ae390(a);
    *f1 = at<uint32_t>(b, 0xf70);
    *f2 = at<uint32_t>(b, 0xf74);
    if (!n) return;
    if (input_dispatch(at(n, 0xcc), 0x21c, 0, 0)) return;
    *f1 |= 0x3ff;
    const int s = send_122_49ab00();
    // Vier Plätze wie im Original (SUB ESP,0x14): Nachricht 0x248 schreibt mehr als die zwei ausgewerteten. Mit
    // ids[2] überschrieb sie die Rücksprungadresse (Absturz in c3m7).
    int ids[4] = {-1, -1, -1, -1};
    input_dispatch(at(n, 0xcc), 0x248, reinterpret_cast<int>(ids), 0);
    for (int i = 0; i < 2; ++i) {
        if (ids[i] == 0xba || ids[i] == 0xbb) {
            *f1 |= 0x800;
            break;
        }
    }
    for (int i = 0; i < 2; ++i) {
        if (fcomp_equal(at<float>(at(s, 0xa0), 0x30 + ids[i] * 0x9c), g_float_one)) {
            *f2 |= 0x10000;
            break;
        }
    }
    const int o = global_5b7e90_field_94_4f0290();
    if (at(a, 0x40) == at(at(o, 0x1f4), 0x40) && !(at<uint32_t>(b, 0x28) & 0x800)) *f2 |= 0x2000;
    switch (at<uint32_t>(n, 0x1c)) {
        case 0x5c:
        case 0x5d:
        case 0x5e:
        case 0x5f:
            *f1 |= 0x400;
            *f2 |= 0x800;
            break;
        case 0x62:
        case 0x63:
        case 0x64:
        case 0x65:
            *f1 |= 0x400;
            *f2 |= 0x8000;
            break;
        case 0x68:
        case 0x69:
        case 0x6a:
        case 0x6b:
            *f1 |= 0x400;
            *f2 |= 0x4000;
            break;
        case 0x6c:
        case 0x6d:
            *f1 |= 0x20;
            break;
        case 0x74:
        case 0x75:
            *f2 |= 0x242;
            break;
        case 0x78:
        case 0x79:
            *f2 |= 0x81;
            break;
        case 0x7c:
        case 0x7d:
            *f2 |= 0x500;
            break;
        case 0x7e:
        case 0x7f:
        case 0x84:
            *f2 |= 0x3c;
            break;
        default:
            break;
    }
}
RE_HOOK(0x4acf70, slot_flags_collect_4acf70, "83 ec 14 8b 44 24 18 53 56 57");

// Die 21 Slots ab p+0xdbc (Kennung 0x24 bis 0x38) aus owner+0x1f4 neu befüllen: je Slot die Vorlage (drei
// 13-Wörter-Blöcke) des Knotens p+0x44 + 4 * i aus Tabelle 0x4aeb70/0x4aead0/0x4aeaf0 oder aus seinem Datensatz (+0x64)
// in dessen Kette (chain_405570) kopieren, Bit 8 (+8) je Kennung setzen oder löschen, zuletzt 0x4a9820.
// FUNCTION: STTA 0x4ab0c0
void __cdecl slots_refresh_4ab0c0(int, void* owner, void* p) {
    for (int i = 0; i < 0x15; ++i) {
        const int id = 0x24 + i;
        const int node = at(p, 0x44 + i * 4);
        uint8_t* chain = reinterpret_cast<uint8_t*>(chain_405570(node));
        uint8_t* rec = at<uint8_t*>(node, 0x64);
        at(rec, 0x9c) = id;
        const int e = at(owner, 0x1f4 + i * 4);
        uint8_t* s = static_cast<uint8_t*>(p) + 0xdbc + i * 0x14;
        at(s, -4) = id;
        at(s, 0) = e;
        at(s, 4) = 0;
        at(s, 8) = 0;
        at(s, 0xc) = -1;
        const int r = e ? send_11a_49ad60(at(e, 0x40)) : 0;
        if (!e || !r) {
            copy13(chain + 0x2c, rec);
            copy13(chain + 0x60, rec + 0x34);
            copy13(chain + 0x94, rec + 0x68);
            at<uint32_t>(chain, 8) &= 0xfffffeff;
        } else {
            const void* use = nullptr;
            bool plain = false;  // Vorlage unverändert aus dem Datensatz übernommen
            const int table = global_5b7ff0_get();
            if (!(at<uint32_t>(p, 0x28) & 0x200) && !(at<uint8_t>(e, 0x44) & 3)) {
                int idx = 0;
                bool have = true;
                if (at(r, 0x1c) == 0x74 || at(r, 0x1c) == 0x75) {
                    idx = 0xc8;
                } else {
                    idx = reply_value_4ab350(x7_ptr(e), x7_ptr(r));
                    at(s, 0xc) = idx;
                    have = idx != -1;
                }
                if (have)
                    use = entry52_unless_dead_4aead0(reinterpret_cast<void*>(table), idx);
                else
                    plain = true;
            } else if (!(at<uint8_t>(p, 0x3054) & 4) || !at(e, 0x40)) {
                use = entry_by_flags_4aeaf0(reinterpret_cast<void*>(table), e);
            } else {
                const int st = slot_state_global_5b7ec8_4eb190(at(e, 0x40));
                if (st & 2)
                    use = table_entry_4aeb70(reinterpret_cast<void*>(table), 3);
                else if (st & 4)
                    use = table_entry_4aeb70(reinterpret_cast<void*>(table), 2);
                else
                    use = entry_by_flags_4aeaf0(reinterpret_cast<void*>(table), e);
            }
            if (plain) {
                copy13(chain + 0x2c, rec);
                copy13(chain + 0x60, rec + 0x34);
                copy13(chain + 0x94, rec + 0x68);
            } else if (use) {
                copy13(chain + 0x2c, use);
                at(chain, 0x68) = 0;
                at(chain, 0x9c) = 0;
            }
            switch (id) {
                case 0x24:
                case 0x2a:
                case 0x30:
                case 0x36:
                case 0x37:
                case 0x38:
                    at<uint32_t>(chain, 8) &= 0xfffffeff;
                    break;
                default:
                    at<uint32_t>(chain, 8) |= 0x100;
                    break;
            }
        }
    }
    slots_scan_best_4a9820(p);
}
RE_HOOK(0x4ab0c0, slots_refresh_4ab0c0, "83 ec 0c 8b 44 24 18 53 55 56 57");

// Für die 21 Einträge +0x1f4 bis +0x244 des Objekts 0x4f0290: ist der Eintrag gesetzt, das Bild Tabelle 0x4aeb50[Index
// +0x54 des Eintrags] an die Stelle des Panel-Slots (Felder +0x28/+0x30/+0x40 und +0x34/+0x44 plus Konstante 0x55c358)
// mit Größe 1.5 und Farbe -1 absetzen (quad_submit_rect_53aeb0). Als naked asm: das Original rechnet in x87, ein
// Rundungsschritt je FSTP.
// FUNCTION: STTA 0x4abdb0
__declspec(naked) void __cdecl slot_icons_submit_4abdb0(int surf, int panel) {
    __asm {
        push ebx
        mov ebx,dword ptr [esp + 0x8]
        push ebp
        mov ebp,dword ptr [esp + 0x10]
        push esi
        push edi
        mov edi,0x1f4
      L_4abdc1:
        mov esi,dword ptr [edi + ebp*1 - 0x1b0]
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov eax,dword ptr [eax + edi*1]
        test eax,eax
        jz L_4abe1d
        mov eax,dword ptr [eax + 0x54]
        push eax
        call dword ptr [global_5b7ff0_get]
        push eax
        call dword ptr [table_entry_4aeb50]
        fld dword ptr [esi + 0x44]
        fadd dword ptr [esi + 0x34]
        add esp,0x8
        fadd dword ptr ds:[0x55c358]
        push -1
        push 0x3fc00000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [esi + 0x28]
        push ecx
        fadd dword ptr [esi + 0x40]
        fadd dword ptr [esi + 0x30]
        fisub dword ptr [eax + 0x14]
        fsub dword ptr ds:[0x55c358]
        fstp dword ptr [esp]
        push eax
        push ebx
        call dword ptr [quad_submit_rect_53aeb0]
        add esp,0x18
      L_4abe1d:
        add edi,0x4
        cmp edi,0x248
        jl L_4abdc1
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x4abdb0, slot_icons_submit_4abdb0, "53 8b 5c 24 08 55");

// Stufe 3 bis 0x18 aus r = |a * Konstante(0x55c7f8) / b|: 3 bei b == 0 oder r > 0x55c308, sonst Stufe 4 bis 12 über die
// Schwellen ab 0x55c7f4 abwärts, danach ab 13 die erste Stufe n mit 1 - cos(0x55c338 / n) > r, sonst 0x18. Naked asm
// (x87, fpu_cos, Vergleichsflags wie im Original).
// FUNCTION: STTA 0x4a24e0
__declspec(naked) unsigned __cdecl ratio_bucket_4a24e0(float a, float b) {
    __asm {
        fld dword ptr [esp + 0x8]
        fcomp dword ptr ds:[0x55c324]
        sub esp,0x8
        push esi
        fnstsw ax
        test ah,0x40
        jnz L_4a2679
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c7f8]
        fdiv dword ptr [esp + 0x14]
        fst dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah,0x1
        jz L_4a2522
        fld dword ptr [esp + 0x14]
        fchs
        fstp dword ptr [esp + 0x14]
      L_4a2522:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c308]
        fnstsw ax
        test ah,0x41
        jz L_4a2679
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7f4]
        fnstsw ax
        test ah,0x41
        jnz L_4a2552
        mov eax,0x4
        pop esi
        add esp,0x8
        ret
      L_4a2552:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7f0]
        fnstsw ax
        test ah,0x41
        jnz L_4a256d
        mov eax,0x5
        pop esi
        add esp,0x8
        ret
      L_4a256d:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7ec]
        fnstsw ax
        test ah,0x41
        jnz L_4a2588
        mov eax,0x6
        pop esi
        add esp,0x8
        ret
      L_4a2588:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7e8]
        fnstsw ax
        test ah,0x41
        jnz L_4a25a3
        mov eax,0x7
        pop esi
        add esp,0x8
        ret
      L_4a25a3:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7e4]
        fnstsw ax
        test ah,0x41
        jnz L_4a25be
        mov eax,0x8
        pop esi
        add esp,0x8
        ret
      L_4a25be:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7e0]
        fnstsw ax
        test ah,0x41
        jnz L_4a25d9
        mov eax,0x9
        pop esi
        add esp,0x8
        ret
      L_4a25d9:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7dc]
        fnstsw ax
        test ah,0x41
        jnz L_4a25f4
        mov eax,0xa
        pop esi
        add esp,0x8
        ret
      L_4a25f4:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7d8]
        fnstsw ax
        test ah,0x41
        jnz L_4a260f
        mov eax,0xb
        pop esi
        add esp,0x8
        ret
      L_4a260f:
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c7d4]
        fnstsw ax
        test ah,0x41
        jnz L_4a262a
        mov eax,0xc
        pop esi
        add esp,0x8
        ret
      L_4a262a:
        mov esi,0xd
      L_4a262f:
        mov dword ptr [esp + 0x4],esi
        mov dword ptr [esp + 0x8],0x0
        fild qword ptr [esp + 0x4]
        push ecx
        fdivr dword ptr ds:[0x55c338]
        fstp dword ptr [esp]
        call dword ptr [fpu_cos]
        fsubr dword ptr ds:[0x55c30c]
        add esp,0x4
        fcomp dword ptr [esp + 0x14]
        fnstsw ax
        test ah,0x1
        jnz L_4a2672
        inc esi
        cmp esi,0x18
        jc L_4a262f
        mov eax,0x18
        pop esi
        add esp,0x8
        ret
      L_4a2672:
        mov eax,esi
        pop esi
        add esp,0x8
        ret
      L_4a2679:
        mov eax,0x3
        pop esi
        add esp,0x8
        ret
    }
}
RE_HOOK(0x4a24e0, ratio_bucket_4a24e0, "d9 44 24 08 d8 1d 24 c3 55 00");

// Vier Eckpunkte (je 7 Wörter) eines um angle gedrehten Rechtecks der Größe (img+0x14, img+0x18) mal scale mal
// Konstante 0x55c308 um (x, y) berechnen, UV aus img+0x20 bis +0x2c, Farbe -1, und an die Methode +0xec des Zeichners
// (dev+0x50) übergeben (4 Punkte, 1, Flags img+0x30). Naked asm wegen der x87-Zwischenwerte.
// FUNCTION: STTA 0x4adbc0
__declspec(naked) void __cdecl draw_rotated_quad_4adbc0(int dev, int img, float x, float y, float angle, float scale) {
    __asm {
        sub esp,0x84
        push esi
        mov esi,dword ptr [esp + 0x9c]
        push esi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x8]
        push esi
        call dword ptr [fpu_cos]
        mov eax,dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x30],0x3f800000
        mov dword ptr [esp + 0x4c],0x3f800000
        mov dword ptr [esp + 0x68],0x3f800000
        fild dword ptr [eax + 0x14]
        mov edx,dword ptr [eax + 0x24]
        mov ecx,dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x38],edx
        mov edx,dword ptr [eax + 0x20]
        fmul dword ptr [esp + 0xa8]
        mov dword ptr [esp + 0x50],edx
        mov dword ptr [esp + 0x34],ecx
        or ecx,0xffffffff
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x24],ecx
        mov dword ptr [esp + 0x40],ecx
        mov dword ptr [esp + 0x5c],ecx
        fmul dword ptr [esp + 0xa8]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        fld st(0)
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x14]
        fmul st(0), st(1)
        fstp dword ptr [esp + 0xc]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x9c]
        fsub dword ptr [esp + 0xc]
        fst dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x1c]
        fst dword ptr [esp + 0x18]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        fst dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x18]
        fadd st(0),st(2)
        fstp dword ptr [esp + 0x48]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        fst dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x6c]
        mov edx,dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x70]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x88],edx
        mov edx,dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x8c],edx
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x60]
        fld st(0)
        fadd dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0xa0]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [esp + 0xc]
        fadd dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x9c]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0xa0]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x80]
        mov eax,dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x78],ecx
        mov ecx,dword ptr [esp + 0x94]
        mov dword ptr [esp + 0x84],0x3f800000
        push eax
        push 0x1
        mov ecx,dword ptr [ecx + 0x50]
        lea eax,[esp + 0x28]
        push 0x4
        push eax
        mov edx,dword ptr [ecx + 0x74]
        push ecx
        fstp st(0)
        mov edx,dword ptr [edx + 0x8]
        call dword ptr [edx + 0xec]
        add esp,0x1c
        pop esi
        add esp,0x84
        ret
    }
}
RE_HOOK(0x4adbc0, draw_rotated_quad_4adbc0, "81 ec 84 00 00 00");

// Zeichnet den Slot panel+0xdbc[panel+0x38 * 0x14]: Antwort auf Nachricht 0x247 des Objekts send_11a(+0x30)+0xcc
// auswerten, Hintergrund (draw_quad_scaled_4ac4b0), die Marke des gewählten Eintrags (draw_quad_offset_4accf0) und bei
// Gewicht <= 0 die Bilder aus Tabelle 0x4aeb70[4] an den Slots +0x1648/+0x164c (quad_submit_53a900). Naked asm (x87,
// Summen mit einem Rundungsschritt).
// FUNCTION: STTA 0x4ac7a0
__declspec(naked) void __cdecl slot_entry_draw_4ac7a0(int surf, int panel, int* color) {
    __asm {
        sub esp,0x8
        push ebx
        push ebp
        push esi
        push edi
        mov edi,dword ptr [esp + 0x20]
        mov eax,dword ptr [edi + 0x30]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp,0x4
        xor ebx,ebx
        test eax,eax
        mov dword ptr [esp + 0x14],0x3f800000
        jz L_4ac949
        mov ecx,dword ptr [edi + 0x38]
        lea ecx,[ecx + ecx*4]
        mov ecx,dword ptr [edi + ecx*4 + 0xdbc]
        test byte ptr [ecx + 0x44],0x2
        jnz L_4ac949
        mov eax,dword ptr [eax + 0xcc]
        test eax,eax
        jz L_4ac949
        mov edx,dword ptr [ecx + 0x8c]
        mov ecx,dword ptr [ecx + 0x88]
        push edx
        push ecx
        push 0x247
        push eax
        call dword ptr [input_dispatch]
        mov ebp,eax
        add esp,0x10
        test ebp,ebp
        jz L_4ac949
        mov eax,dword ptr [ebp + 0x24]
        test al,0x2
        jz L_4ac821
        mov dword ptr [esp + 0x10],ebx
        jmp L_4ac83a
      L_4ac821:
        test al,0x1
        jz L_4ac82e
        mov edx,dword ptr [ebp + 0xc]
        mov dword ptr [esp + 0x10],edx
        jmp L_4ac835
      L_4ac82e:
        mov eax,dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x10],eax
      L_4ac835:
        mov ebx,0x1
      L_4ac83a:
        mov edx,dword ptr [esp + 0x24]
        mov esi,dword ptr [esp + 0x1c]
        lea ecx,[esp + 0x10]
        mov eax,dword ptr [edx]
        push ecx
        mov ecx,dword ptr [edi + 0x1b68]
        push eax
        push 0x3f800000
        push 0x5b7910
        push ecx
        push esi
        call draw_quad_scaled_4ac4b0
        push ebp
        call entry_flag1_or_minus1_4ab320
        add esp,0x1c
        cmp eax,-1
        jz L_4ac8a1
        xor ecx,ecx
      L_4ac871:
        cmp ecx,eax
        jz L_4ac87d
        inc ecx
        cmp ecx,0x2
        jl L_4ac871
        jmp L_4ac8a1
      L_4ac87d:
        test ebx,ebx
        jz L_4ac8a1
        mov edx,dword ptr [edi + 0x20]
        mov eax,dword ptr [edi + ecx*4 + 0x1648]
        push 0x3fe66666
        push edi
        push 0xffffa800
        push edx
        push eax
        push esi
        call draw_quad_offset_4accf0
        add esp,0x18
      L_4ac8a1:
        push 0x4
        call dword ptr [global_5b7ff0_get]
        push eax
        call dword ptr [table_entry_4aeb70]
        mov ebx,eax
        add esp,0x8
        test ebx,ebx
        jz L_4ac949
        fld dword ptr [ebp + 0x8]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah,0x41
        jz L_4ac902
        cmp dword ptr [ebp],-1
        jz L_4ac902
        mov eax,dword ptr [edi + 0x1648]
        push -1
        push 0x3f800000
        push ecx
        fld dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        fadd dword ptr [esi + 0x24]
        fstp dword ptr [esp]
        fld dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        push ecx
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esp]
        push ebx
        push esi
        call dword ptr [quad_submit_53a900]
        add esp,0x18
      L_4ac902:
        fld dword ptr [ebp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah,0x41
        jz L_4ac949
        cmp dword ptr [ebp + 0x4],-1
        jz L_4ac949
        mov eax,dword ptr [edi + 0x164c]
        push -1
        push 0x3f800000
        push ecx
        fld dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        fadd dword ptr [esi + 0x24]
        fstp dword ptr [esp]
        fld dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        push ecx
        fadd dword ptr [esi + 0x20]
        fstp dword ptr [esp]
        push ebx
        push esi
        call dword ptr [quad_submit_53a900]
        add esp,0x18
      L_4ac949:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp,0x8
        ret
    }
}
RE_HOOK(0x4ac7a0, slot_entry_draw_4ac7a0, "83 ec 08 53 55 56");

// Zellen des Gitters grid (Zellmaß +0x38/+0x3c, Breite +0x44, Höhe +0x48, Listen ab +0x10) im Quadrat pos +/- radius
// durchgehen und für jeden Eintrag mit (Flags +0x18 & want) != 0, (& skip) == 0, der in dieser Runde noch nicht gesehen
// wurde (0x4a7070/0x4a7050), den Rückruf cb(a4, Eintrag, a2) aufrufen; liefert er nicht 1, wird die Zelle verlassen.
// Naked asm (x87, float_to_int/ceil).
// FUNCTION: STTA 0x4a6e40
__declspec(naked) void __cdecl grid_visit_cells_4a6e40(int(__cdecl* cb)(int, int, int), int a2, void* grid, int a4,
                                                       const float* pos, float radius, uint32_t want, uint32_t skip) {
    __asm {
        sub esp,0x28
        mov eax,dword ptr [esp + 0x3c]
        push ebx
        push ebp
        push esi
        fld dword ptr [eax]
        fsub dword ptr [esp + 0x4c]
        fld dword ptr [eax + 0x4]
        fsub dword ptr [esp + 0x4c]
        push edi
        mov edi,dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x50]
        fadd dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x24]
        fmul dword ptr [edi + 0x38]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [edi + 0x3c]
        mov eax,dword ptr [esp + 0x50]
        push eax
        fstp dword ptr [esp + 0x50]
        call dword ptr [float_to_int]
        mov ecx,dword ptr [esp + 0x50]
        mov ebp,eax
        push ecx
        mov dword ptr [esp + 0x20],ebp
        call dword ptr [float_to_int]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [edi + 0x38]
        mov esi,eax
        fstp dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [edi + 0x3c]
        mov edx,dword ptr [esp + 0x58]
        push edx
        fstp dword ptr [esp + 0x58]
        call dword ptr [ceil_to_int_53c1f0]
        mov dword ptr [esp + 0x50],eax
        mov eax,dword ptr [esp + 0x58]
        push eax
        call dword ptr [ceil_to_int_53c1f0]
        mov dword ptr [esp + 0x24],eax
        mov eax,dword ptr [edi + 0x44]
        mov ebx,eax
        mov ecx,dword ptr [esp + 0x54]
        imul eax,esi
        sub ebx,ecx
        add eax,ebp
        add ebx,ebp
        push edi
        mov dword ptr [esp + 0x30],ebx
        mov dword ptr [esp + 0x64],eax
        call counter_inc_dispatch_12b_4a7000
        mov eax,dword ptr [esp + 0x28]
        add esp,0x14
        mov ecx,esi
        cmp esi,eax
        mov dword ptr [esp + 0x10],ecx
        jge L_4a6fed
        mov ebp,dword ptr [esp + 0x48]
      L_4a6f0e:
        mov eax,dword ptr [esp + 0x18]
        mov edx,dword ptr [esp + 0x44]
        cmp eax,edx
        mov dword ptr [esp + 0x4c],eax
        jge L_4a6fd2
      L_4a6f22:
        cmp ecx,dword ptr [edi + 0x48]
        jnc L_4a6fb8
        cmp eax,dword ptr [edi + 0x44]
        jnc L_4a6fb8
        mov ecx,dword ptr [esp + 0x50]
        mov edx,dword ptr [edi + 0x10]
        lea ebx,[ecx*8 + 0x0]
        add edx,ebx
        push edx
        call dword ptr [list_first]
        mov esi,eax
        add esp,0x4
        test esi,esi
        jz L_4a6fac
      L_4a6f53:
        mov ecx,dword ptr [esi + 0x8]
        mov edx,dword ptr [esp + 0x54]
        mov eax,dword ptr [ecx + 0x18]
        test edx,eax
        jz L_4a6f97
        mov edx,dword ptr [esp + 0x58]
        test edx,eax
        jnz L_4a6f97
        push ecx
        push edi
        call dword ptr [field150_eq_4c_4a7070]
        add esp,0x8
        test eax,eax
        jnz L_4a6f97
        mov eax,dword ptr [esi + 0x8]
        push eax
        push edi
        call dword ptr [field4c_copy_4a7050]
        mov ecx,dword ptr [esp + 0x48]
        mov edx,dword ptr [esi + 0x8]
        push ecx
        push edx
        push ebp
        call dword ptr [esp + 0x50]
        add esp,0x14
        cmp eax,0x1
        jnz L_4a6fac
      L_4a6f97:
        mov eax,dword ptr [edi + 0x10]
        push esi
        add eax,ebx
        push eax
        call dword ptr [list_next]
        mov esi,eax
        add esp,0x8
        test esi,esi
        jnz L_4a6f53
      L_4a6fac:
        mov eax,dword ptr [esp + 0x4c]
        mov ebx,dword ptr [esp + 0x1c]
        mov ecx,dword ptr [esp + 0x10]
      L_4a6fb8:
        mov esi,dword ptr [esp + 0x50]
        mov edx,dword ptr [esp + 0x44]
        inc eax
        inc esi
        cmp eax,edx
        mov dword ptr [esp + 0x4c],eax
        mov dword ptr [esp + 0x50],esi
        jl L_4a6f22
      L_4a6fd2:
        mov edx,dword ptr [esp + 0x50]
        mov eax,dword ptr [esp + 0x14]
        inc ecx
        add edx,ebx
        cmp ecx,eax
        mov dword ptr [esp + 0x10],ecx
        mov dword ptr [esp + 0x50],edx
        jl L_4a6f0e
      L_4a6fed:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp,0x28
        ret
    }
}
RE_HOOK(0x4a6e40, grid_visit_cells_4a6e40, "83 ec 28 8b 44 24 3c");

// Wie draw_rotated_quad_4adbc0, aber um die feste Mitte (0x55c81c, 0x55c4e0), Farbe aus a (grau, Alpha 255 + __ftol von
// 1 - a und a * 0x55c824 + 0x55c820), z = 2.0. Der vierte Wert a steht nicht im Decompilat, die Bytes lesen [ESP+0x94]
// vor und [ESP+0x9c] nach den Pushes. Naked asm (x87).
// FUNCTION: STTA 0x4aca20
__declspec(naked) void __cdecl draw_rotated_quad_flat_4aca20(int dev, int img, float angle, float a) {
    __asm {
        sub esp,0x84
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x94]
        push esi
        push edi
        fmul dword ptr ds:[0x55c828]
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x9c]
        fmul dword ptr ds:[0x55c824]
        mov edi,eax
        fadd dword ptr ds:[0x55c820]
        call dword ptr [__ftol]
        mov esi,eax
        or esi,0xffffff00
        shl esi,0x8
        or esi,edi
        shl esi,0x8
        or esi,edi
        mov edi,dword ptr [esp + 0x98]
        push edi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0xc]
        push edi
        call dword ptr [fpu_cos]
        mov eax,dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0x34],0x40000000
        mov dword ptr [esp + 0x28],esi
        mov dword ptr [esp + 0x50],0x40000000
        fild dword ptr [eax + 0x14]
        mov ecx,dword ptr [eax + 0x20]
        mov edx,dword ptr [eax + 0x24]
        mov dword ptr [esp + 0x38],ecx
        mov dword ptr [esp + 0x3c],edx
        fmul dword ptr ds:[0x55c308]
        fild dword ptr [eax + 0x18]
        mov dword ptr [esp + 0x54],ecx
        mov dword ptr [esp + 0x44],esi
        mov dword ptr [esp + 0x6c],0x40000000
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x14]
        fld st(0)
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x14]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x18]
        fmul st(0), st(1)
        fstp dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x14]
        fld dword ptr ds:[0x55c81c]
        fsub dword ptr [esp + 0x10]
        fst dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr ds:[0x55c4e0]
        fsub dword ptr [esp + 0x20]
        fst dword ptr [esp + 0x1c]
        fsub st(0),st(1)
        fstp dword ptr [esp + 0x30]
        fld dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x24]
        fst dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x1c]
        fadd st(0),st(2)
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr [eax + 0x20]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x70]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c81c]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x64]
        fld st(0)
        fadd dword ptr [esp + 0x20]
        fadd dword ptr ds:[0x55c4e0]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x18]
        mov edx,dword ptr [esp + 0x1c]
        mov ecx,dword ptr [eax + 0x24]
        mov eax,dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x8c],edx
        fadd dword ptr ds:[0x55c81c]
        mov edx,dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x90],ecx
        mov dword ptr [esp + 0x60],esi
        mov dword ptr [esp + 0x88],0x40000000
        mov ecx,dword ptr [edx + 0x50]
        mov dword ptr [esp + 0x7c],esi
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x20]
        fadd dword ptr ds:[0x55c4e0]
        push eax
        push 0x1
        lea eax,[esp + 0x2c]
        push 0x4
        fsub st(0),st(1)
        push eax
        push ecx
        fstp dword ptr [esp + 0x98]
        mov edx,dword ptr [ecx + 0x74]
        fstp st(0)
        mov edx,dword ptr [edx + 0x8]
        call dword ptr [edx + 0xec]
        add esp,0x1c
        pop edi
        pop esi
        add esp,0x84
        ret
    }
}
RE_HOOK(0x4aca20, draw_rotated_quad_flat_4aca20, "81 ec 84 00 00 00");

// Löst die Gleichungen mit Radius r (r * r) für die Strecke p1 nach p3 und den Punkt p2 (je zwei Wurzeln über
// sqrt_guarded_53c9f0), wählt je Achse die passende Lösung über Vergleiche mit der Konstante 0x55c578 und schreibt
// out[0], out[1], out[2]. Naked asm (x87, FCOM-Flags).
// FUNCTION: STTA 0x4a5df0
__declspec(naked) void __cdecl circle_solve_out3_4a5df0(const float* p1, const float* p2, const float* p3, float r,
                                                        float* out) {
    __asm {
        sub esp,0x18
        push esi
        mov esi,dword ptr [esp + 0x28]
        push edi
        mov edi,dword ptr [esp + 0x24]
        fld dword ptr [esi]
        fld dword ptr [esi + 0x4]
        fld dword ptr [edi + 0x4]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x30]
        mov eax,dword ptr [esp + 0x28]
        mov ecx,dword ptr [eax]
        mov edx,dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0xc]
        mov eax,dword ptr [edi]
        mov dword ptr [esp + 0x8],ecx
        fxch st(1)
        fsub st(0),st(1)
        mov dword ptr [esp + 0x28],eax
        mov dword ptr [esp + 0x10],edx
        push ecx
        fstp dword ptr [esp + 0x18]
        fstp st(0)
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x18]
        fdiv dword ptr [esp + 0x28]
        fst dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0xc]
        fsub dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x34]
        fst dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x2c]
        fsubp st(1), st(0)
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c30c]
        fld st(1)
        fadd st(0),st(3)
        fdiv st(0),st(1)
        fstp dword ptr [esp + 0x1c]
        fxch st(1)
        fsub st(0),st(2)
        fdiv st(0),st(1)
        fstp dword ptr [esp + 0x20]
        fstp st(0)
        fstp st(0)
        fld dword ptr [esp + 0x28]
        fdiv dword ptr [esp + 0x18]
        fst dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x14]
        fsubr dword ptr [esp + 0xc]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x34]
        fst dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x2c]
        fsubp st(1), st(0)
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c30c]
        fld st(2)
        fsub st(0),st(2)
        add esp,0x4
        fdiv st(0),st(1)
        fstp dword ptr [esp + 0x30]
        fxch st(1)
        fchs
        fsub st(0),st(2)
        fdiv st(0),st(1)
        fstp dword ptr [esp + 0x28]
        fstp st(0)
        fstp st(0)
        fld dword ptr [esp + 0x8]
        fsub dword ptr [esp + 0x18]
        fdivr dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x8]
        fsub dword ptr [esp + 0x1c]
        fdivr dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x30]
        fdivr dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xc]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x28]
        fdivr dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fcom qword ptr ds:[0x55c578]
        fnstsw ax
        test ah,0x1
        jz L_4a5f87
        fstp st(0)
      L_4a5f5b:
        fld dword ptr [esp + 0x1c]
      L_4a5f5f:
        fld dword ptr [esp + 0xc]
        fcomp qword ptr ds:[0x55c578]
        fnstsw ax
        test ah,0x1
        jnz L_4a5fc6
        fld dword ptr [esp + 0x14]
        fcomp qword ptr ds:[0x55c578]
        fnstsw ax
        test ah,0x1
        jz L_4a5fb1
        fld dword ptr [esp + 0x30]
        jmp L_4a5fca
      L_4a5f87:
        fld dword ptr [esp + 0x2c]
        fcomp qword ptr ds:[0x55c578]
        fnstsw ax
        test ah,0x1
        jz L_4a5fa0
        fstp st(0)
        fld dword ptr [esp + 0x18]
        jmp L_4a5f5f
      L_4a5fa0:
        fcomp dword ptr [esp + 0x2c]
        fnstsw ax
        test ah,0x1
        jz L_4a5f5b
        fld dword ptr [esp + 0x18]
        jmp L_4a5f5f
      L_4a5fb1:
        fld dword ptr [esp + 0xc]
        fcomp dword ptr [esp + 0x14]
        fnstsw ax
        test ah,0x1
        jz L_4a5fc6
        fld dword ptr [esp + 0x30]
        jmp L_4a5fca
      L_4a5fc6:
        fld dword ptr [esp + 0x28]
      L_4a5fca:
        fld dword ptr [esp + 0x8]
        fsub st(0),st(2)
        mov eax,dword ptr [esp + 0x34]
        fdivr dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x30]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [edi + 0x8]
        fsub dword ptr [esi + 0x8]
        pop edi
        pop esi
        fdiv dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c5f4]
        fsubp st(1), st(0)
        fstp dword ptr [eax + 0x8]
        add esp,0x18
        ret
    }
}
RE_HOOK(0x4a5df0, circle_solve_out3_4a5df0, "83 ec 18 56 8b 74 24 28");

// Gitter anlegen: Zellzahl (max - min) / cell je Achse (ceil), Kopf 0x50 Byte, count Knoten zu je 0x14 Byte in der
// Liste +8 (list_push_back), Zellen (8 Byte je Liste) ab +0x10, min/max/cell nach +0x14/+0x20/+0x2c, 1/cell nach
// +0x38/+0x3c. 0 bei Speichermangel. Naked asm (x87-Quotient ohne float-Rundung vor ceil).
// FUNCTION: STTA 0x4a69d0
__declspec(naked) int* __cdecl grid_new_4a69d0(int heap, const float* min, const float* max, const float* cell,
                                               int count) {
    __asm {
        sub esp,0xc
        push ebx
        mov ebx,dword ptr [esp + 0x18]
        push ebp
        push esi
        push edi
        mov edi,dword ptr [esp + 0x28]
        mov ebp,dword ptr [esp + 0x2c]
        fld dword ptr [edi]
        fsub dword ptr [ebx]
        fld dword ptr [edi + 0x4]
        fsub dword ptr [ebx + 0x4]
        fstp dword ptr [esp + 0x14]
        fdiv dword ptr [ebp]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x14]
        fdiv dword ptr [ebp + 0x4]
        mov eax,dword ptr [esp + 0x28]
        push eax
        fstp dword ptr [esp + 0x30]
        call dword ptr [ceil_to_int_53c1f0]
        mov ecx,dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x28],eax
        push ecx
        call dword ptr [ceil_to_int_53c1f0]
        mov edx,dword ptr [esp + 0x28]
        push 0x50
        push edx
        mov dword ptr [esp + 0x38],eax
        call dword ptr [heap_alloc_zero]
        mov esi,eax
        add esp,0x10
        test esi,esi
        jz L_4a6b90
        mov eax,dword ptr [esp + 0x20]
        mov dword ptr [esi + 0x4],eax
        lea eax,[esi + 0x8]
        push eax
        call dword ptr [list_init]
        mov eax,dword ptr [esp + 0x34]
        mov edx,dword ptr [esp + 0x24]
        lea ecx,[eax + eax*4]
        shl ecx,0x2
        push ecx
        push edx
        call dword ptr [heap_alloc_zero]
        add esp,0xc
        mov dword ptr [esi],eax
        test eax,eax
        jz L_4a6b68
        mov eax,dword ptr [esp + 0x28]
        mov ecx,dword ptr [esp + 0x20]
        imul eax,dword ptr [esp + 0x24]
        shl eax,0x3
        push eax
        push ecx
        call dword ptr [heap_alloc_zero]
        add esp,0x8
        mov dword ptr [esi + 0x10],eax
        test eax,eax
        jz L_4a6b68
        mov eax,dword ptr [ebx]
        lea edx,[esi + 0x14]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [edx],eax
        mov ecx,dword ptr [ebx + 0x4]
        mov dword ptr [edx + 0x4],ecx
        mov eax,dword ptr [ebx + 0x8]
        lea ecx,[esi + 0x20]
        mov ebx,dword ptr [esp + 0x30]
        mov dword ptr [edx + 0x8],eax
        mov edx,dword ptr [edi]
        mov dword ptr [ecx],edx
        mov eax,dword ptr [edi + 0x4]
        mov dword ptr [ecx + 0x4],eax
        mov edx,dword ptr [edi + 0x8]
        lea eax,[esi + 0x2c]
        xor edi,edi
        mov dword ptr [ecx + 0x8],edx
        mov edx,dword ptr [ebp]
        mov ecx,eax
        cmp ebx,edi
        mov dword ptr [ecx],edx
        mov edx,dword ptr [ebp + 0x4]
        mov dword ptr [ecx + 0x4],edx
        mov edx,dword ptr [ebp + 0x8]
        mov ebp,dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x4c],edi
        mov dword ptr [ecx + 0x8],edx
        mov dword ptr [esi + 0x44],ebp
        fdiv dword ptr [eax]
        mov eax,dword ptr [esp + 0x28]
        mov dword ptr [esi + 0x48],eax
        fstp dword ptr [esi + 0x38]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esi + 0x30]
        fstp dword ptr [esi + 0x3c]
        jbe L_4a6b1a
      L_4a6afd:
        mov ecx,dword ptr [esi]
        mov eax,edi
        add eax,ecx
        push eax
        lea eax,[esi + 0x8]
        push eax
        call dword ptr [list_push_back]
        add esp,0x8
        add edi,0x14
        dec ebx
        jnz L_4a6afd
        mov eax,dword ptr [esp + 0x28]
      L_4a6b1a:
        test eax,eax
        jbe L_4a6b5e
        xor edi,edi
        mov dword ptr [esp + 0x30],eax
        mov dword ptr [esp + 0x20],edi
      L_4a6b28:
        test ebp,ebp
        jbe L_4a6b42
        mov ebx,ebp
      L_4a6b2e:
        mov ecx,dword ptr [esi + 0x10]
        add ecx,edi
        push ecx
        call dword ptr [list_init]
        add esp,0x4
        add edi,0x8
        dec ebx
        jnz L_4a6b2e
      L_4a6b42:
        mov edi,dword ptr [esp + 0x20]
        lea eax,[ebp*8 + 0x0]
        add edi,eax
        mov eax,dword ptr [esp + 0x30]
        dec eax
        mov dword ptr [esp + 0x20],edi
        mov dword ptr [esp + 0x30],eax
        jnz L_4a6b28
      L_4a6b5e:
        mov eax,esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp,0xc
        ret
      L_4a6b68:
        mov eax,dword ptr [esi + 0x10]
        test eax,eax
        jz L_4a6b78
        push eax
        call dword ptr [heap_free]
        add esp,0x4
      L_4a6b78:
        mov eax,dword ptr [esi]
        test eax,eax
        jz L_4a6b87
        push eax
        call dword ptr [heap_free]
        add esp,0x4
      L_4a6b87:
        push esi
        call dword ptr [heap_free]
        add esp,0x4
      L_4a6b90:
        pop edi
        pop esi
        pop ebp
        xor eax,eax
        pop ebx
        add esp,0xc
        ret
    }
}
RE_HOOK(0x4a69d0, grid_new_4a69d0, "83 ec 0c 53 8b 5c 24 18");

// ---- Paket w13_4 ----------------------------------------------------------------------------------------------------
namespace {
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
auto* const point_in_polygon_489230 = re::orig<int __cdecl(void*, void*, const float*)>(0x489230);
auto* const copy_4_from_4c_48d9b0 = re::orig<int __cdecl(int, void*, int*)>(0x48d9b0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const object_clone_87_49e870 = re::orig<void* __cdecl(void*, int)>(0x49e870);
auto* const send_msg2_530c50 = re::orig<int __cdecl(void*)>(0x530c50);
auto* const add_slot_block_4b1470 = re::orig<int __cdecl(void*, float*)>(0x4b1470);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
const float& g_float_55c5d0 = re::global<const float>(0x55c5d0);
const float& g_float_55c608 = re::global<const float>(0x55c608);
float (&g_float_pairs_5b7918)[42] = re::global<float[42]>(0x5b7918);
float (&g_float_pairs_5b78f8)[6] = re::global<float[6]>(0x5b78f8);

void copy_13_dwords_4ad2a0(void* dst, const void* src) {
    for (int k = 0; k < 13; ++k) at<uint32_t>(dst, k * 4) = at<uint32_t>(const_cast<void*>(src), k * 4);
}
uint8_t* slot_list_head_4a7090(void* grid, uint8_t* e) {
    return at<uint8_t*>(grid, 0x10) + at(e, 0xc) * 8;
}
}  // namespace

// Gitterbesuch um die Position p+0x18 mit Radius, Callback 0x4a6060, a2 = {radius, p, c}; want 0x10400000, skip 0x40c8.
// FUNCTION: STTA 0x4a6010
void __cdecl grid_visit_radius_cb4a6060_4a6010(void* p, float radius, int c) {
    int local[3];
    local[0] = at(&radius, 0);
    local[1] = reinterpret_cast<int>(p);
    local[2] = c;
    grid_visit_cells_4a6e40(reinterpret_cast<int(__cdecl*)(int, int, int)>(0x4a6060), reinterpret_cast<int>(local),
                            reinterpret_cast<void*>(global_5b7ff4_get()), 0,
                            reinterpret_cast<const float*>(static_cast<uint8_t*>(p) + 0x18), radius, 0x10400000,
                            0x40c8);
}
RE_HOOK(0x4a6010, grid_visit_radius_cb4a6060_4a6010, "83 ec 0c 8b 44 24 14 8b 54 24 14");

// Wie 0x4a6010, aber Callback 0x4a6900 mit quadriertem Radius; nichts bei p == 0 oder c == 0.
// FUNCTION: STTA 0x4a6970
void __cdecl grid_visit_radius_sq_cb4a6900_4a6970(void* p, float radius, int c, uint32_t want, uint32_t skip) {
    if (!p || !c) return;
    float sq = radius * radius;
    int local[3];
    local[0] = at(&sq, 0);
    local[1] = reinterpret_cast<int>(p);
    local[2] = c;
    grid_visit_cells_4a6e40(reinterpret_cast<int(__cdecl*)(int, int, int)>(0x4a6900), reinterpret_cast<int>(local),
                            reinterpret_cast<void*>(global_5b7ff4_get()), 0, reinterpret_cast<const float*>(p), radius,
                            want, skip);
}
RE_HOOK(0x4a6970, grid_visit_radius_sq_cb4a6900_4a6970, "8b 44 24 04 83 ec 0c 85 c0");

// Zufallspunkt im Rechteck (a+0x4c bis a+0x58), z aus a+0x18, danach point_in_polygon. Rückgabe wie dort.
// FUNCTION: STTA 0x4a5930
int __cdecl random_point_in_rect_4a5930(void* a, float* out) {
    int rect[4];
    copy_4_from_4c_48d9b0(reinterpret_cast<int>(g_node_5d20fc), a, rect);
    const float* const r = reinterpret_cast<const float*>(rect);
    const float f1 = static_cast<float>(crt_rand_54e0bf()) * g_float_55c5d0;
    const float f2 = static_cast<float>(crt_rand_54e0bf()) * g_float_55c5d0;
    out[0] = (r[2] - r[0]) * f1 + r[0];
    out[1] = (r[3] - r[1]) * f2 + r[1];
    at(out, 8) = at(a, 0x18);
    return point_in_polygon_489230(g_node_5d20fc, a, out);
}
RE_HOOK(0x4a5930, random_point_in_rect_4a5930, "83 ec 14 8b 0d fc 20 5d 00 56");

// Größte ratio_bucket-Stufe über die vier Tabellenwerte (zwei bei Bit 0x80 in +0xd8) für das größere von +0x2c/+0x30
// (Bit 1).
// FUNCTION: STTA 0x4a2690
uint32_t __cdecl max_ratio_bucket_4a2690(void* p) {
    const uint32_t flags = at<uint32_t>(p, 0xd8);
    float v;
    if (flags & 1) {
        const float a = at<float>(p, 0x2c);
        const float b = at<float>(p, 0x30);
        v = (b >= a) ? b : a;
    } else {
        v = at<float>(p, 0x2c);
    }
    uint32_t r = ratio_bucket_4a24e0(g_spline_a_5b7688[2], v);
    uint32_t t = ratio_bucket_4a24e0(g_spline_b_5b76c0[2], v);
    if (r < t) r = t;
    if (!(flags & 0x80)) {
        t = ratio_bucket_4a24e0(g_spline_a_5b7688[5], v);
        if (r < t) r = t;
        t = ratio_bucket_4a24e0(g_spline_b_5b76c0[5], v);
        if (r < t) return t;
    }
    return r;
}
RE_HOOK(0x4a2690, max_ratio_bucket_4a2690, "53 8b 5c 24 08 56 57");

// Gedrehtes Quad für den Slot von p+0x30, Anteil r = Wert(+0x84) / Block-Wert (höchstens 1), Winkel (1 - r) *
// Konstante.
// FUNCTION: STTA 0x4ac960
void __cdecl slot_fade_quad_4ac960(int dev, void* p) {
    uint8_t* const blk = reinterpret_cast<uint8_t*>(send_11a_49ad60(at(p, 0x30)));
    if (!blk) return;
    uint8_t* const slot = reinterpret_cast<uint8_t*>(at(p, 0xdbc + at(p, 0x38) * 0x14));
    if (!slot) return;
    float buf[7];
    add_slot_block_4b1470(slot, buf);
    uint8_t* const slot2 = reinterpret_cast<uint8_t*>(at(p, 0xdbc + at(p, 0x38) * 0x14));
    if (at<uint8_t>(slot2, 0x44) & 1) return;
    float r = 1.0f;
    const float e84 = at<float>(blk, 0x84);
    if (!(e84 >= buf[3])) {
        r = e84 / buf[3];
        if (r > g_float_one) r = 1.0f;
    }
    draw_rotated_quad_flat_4aca20(dev, at(p, 0x1b6c), (g_float_one - r) * g_float_55c608, r);
}
RE_HOOK(0x4ac960, slot_fade_quad_4ac960, "83 ec 1c 56 8b 74 24 28 57");

// Für jeden Knoten der Gitterlisten, dessen Objekt zu obj (+0x38) passt, cb(e[8], n[8], arg) aufrufen; cb != 1 bricht
// die Liste ab. Ohne Listenkette (obj+0x140 == 0) direkt grid_visit_cells.
// FUNCTION: STTA 0x4a7090
void __cdecl visit_matching_nodes_4a7090(int(__cdecl* cb)(int, int, int), int arg, void* grid, void* obj) {
    counter_inc_dispatch_12b_4a7000(grid);
    uint8_t* e = at<uint8_t*>(obj, 0x140);
    if (!e) {
        grid_visit_cells_4a6e40(cb, arg, grid, reinterpret_cast<int>(obj),
                                reinterpret_cast<const float*>(static_cast<uint8_t*>(obj) + 0x20), at<float>(obj, 0x2c),
                                at<uint32_t>(obj, 0x38), at<uint32_t>(obj, 0x3c));
        return;
    }
    for (;;) {
        void* n = list_first(slot_list_head_4a7090(grid, e));
        while (n) {
            if (n != e) {
                uint8_t* const o = at<uint8_t*>(n, 8);
                const uint32_t m = at<uint32_t>(o, 0x18);
                if ((m & at<uint32_t>(obj, 0x38)) && !(at<uint32_t>(o, 0x3c) & m)) {
                    if (field150_eq_4c_4a7070(grid, o) == 0) {
                        field4c_copy_4a7050(grid, obj);
                        if (cb(at(e, 8), at(n, 8), arg) != 1) break;
                    }
                }
            }
            n = list_next(slot_list_head_4a7090(grid, e), n);
        }
        e = at<uint8_t*>(e, 0x10);
        if (!e) return;
    }
}
RE_HOOK(0x4a7090, visit_matching_nodes_4a7090, "53 8b 5c 24 10 55 57 53");

// Objekt aus dem Klon von src+0xc8 an Position pos setzen (z plus Konstante), Richtung skalieren, Knotenpaar anhängen;
// ohne Treffer von 0x49e9e0 das Objekt wieder freigeben (0x530c50) und +0xa0 leeren.
// FUNCTION: STTA 0x4a4800
void __cdecl marker_obj_create_4a4800(void* self, void* src, const int* pos) {
    void* const h = object_clone_87_49e870(at<void*>(src, 0xc8), reinterpret_cast<int>(pos));
    at<void*>(self, 0xa0) = h;
    at(self, 0xa4) = pos[0];
    at(self, 0xa8) = pos[1];
    const int z = pos[2];
    at(self, 0x98) = 0;
    at(self, 0xb0) = 0;
    at(self, 0xac) = z;
    at<float>(self, 0xac) = at<float>(self, 0xac) + g_const_55c388;
    float dir[3];
    float p3[3];
    const int r = obj_pos_dir_get_49e9e0(reinterpret_cast<int>(h), 0x3ecccccd, p3, dir);
    dir[0] = dir[0] * g_float_55c3b0;
    dir[1] = dir[1] * g_float_55c3b0;
    dir[2] = dir[2] * g_float_55c3b0;
    p3[2] = p3[2] + g_const_55c388;
    node_add_pos_pair_4a46f0(self, reinterpret_cast<const int*>(p3), reinterpret_cast<const int*>(dir));
    if (!r) {
        send_msg2_530c50(at<void*>(self, 0xa0));
        at<void*>(self, 0xa0) = nullptr;
    }
}
RE_HOOK(0x4a4800, marker_obj_create_4a4800, "83 ec 18 8b 44 24 20 56 57");

// Oberfläche aufbauen: 21 Objekte (Listenschlüssel 0 bis 20) samt je 3 Strukturkopien nach self+0x98 (Schritt 0xa0),
// Mittelpunkte der Elemente 1000+i / 2000+i in zwei Float-Tabellen, 5 Listenköpfe nach +0xf5c, 8 Einträge nach +0xf80.
// Rückgabe 0.
// FUNCTION: STTA 0x4ad2a0
int __cdecl panel_build_4ad2a0(void* self, int parent) {
    uint8_t* const hdr = at<uint8_t*>(self, 0x10);
    uint8_t* const obj = *at<uint8_t**>(hdr, 0x10);
    uint8_t* const res = *at<uint8_t**>(hdr, 0xc);
    at<uint8_t*>(self, 0x40) = obj;
    obj_set_flag4_list_4056a0(obj, 1);
    input_dispatch_82f_all_4055b0(obj, 1);
    const float y = at<float>(display_get(0, nullptr, 0), 0x14) - static_cast<float>(at(res, 0x50));
    const float x = at<float>(display_get(0, nullptr, 0), 0x10) - static_cast<float>(at(res, 0x4c));
    rect_update_all_405600(obj, x, y);
    list_set_obj_48_405670(obj, 0x3fc00000);
    node_reparent_list_405710(obj, parent);
    for (int i = 0; i < 21; ++i) {
        uint8_t* const e = static_cast<uint8_t*>(find_next_by_key_405590(reinterpret_cast<int>(res), 1000 + i));
        g_float_pairs_5b7918[i * 2] =
            static_cast<float>(static_cast<double>(at(e, 0x14) / 2) + static_cast<double>(at(e, 0xc)));
        g_float_pairs_5b7918[i * 2 + 1] =
            static_cast<float>(static_cast<double>(at(e, 0x18) / 2) + static_cast<double>(at(e, 0x10)));
    }
    for (int i = 0; i < 3; ++i) {
        uint8_t* const e = static_cast<uint8_t*>(find_next_by_key_405590(reinterpret_cast<int>(res), 2000 + i));
        g_float_pairs_5b78f8[i * 2] =
            static_cast<float>(static_cast<double>(at(e, 0x14) / 2) + static_cast<double>(at(e, 0xc)));
        g_float_pairs_5b78f8[i * 2 + 1] =
            static_cast<float>(static_cast<double>(at(e, 0x18) / 2) + static_cast<double>(at(e, 0x10)));
    }
    uint8_t* const base = static_cast<uint8_t*>(self);
    for (int i = 0; i < 0x15; ++i) {
        uint8_t* const o = static_cast<uint8_t*>(list_find_obj_by_10_405530(obj, i));
        at<uint8_t*>(self, 0x44 + i * 4) = o;
        uint8_t* const slot = base + 0x98 + i * 0xa0;
        at<uint8_t*>(o, 0x64) = slot;
        uint8_t* const c = reinterpret_cast<uint8_t*>(chain_405570(reinterpret_cast<int>(o)));
        at(slot, 0x9c) = i + 0x24;
        copy_13_dwords_4ad2a0(slot, c + 0x2c);
        copy_13_dwords_4ad2a0(slot + 0x34, c + 0x60);
        copy_13_dwords_4ad2a0(slot + 0x68, c + 0x94);
        at<uint32_t>(c, 0x24) = 0xffc8c8c8;
        at<uint32_t>(c, 0x20) = 0xffc8c8ff;
        at<uint32_t>(c, 8) = (at<uint32_t>(c, 8) & 0xfffffeff) | 0x200;
    }
    at<void*>(self, 0xf5c) = list_first(at<uint8_t*>(at<uint8_t*>(hdr, 0xc), 0x1c) + 0x58);
    at<void*>(self, 0xf60) = list_first(at<uint8_t*>(at<uint8_t*>(hdr, 0xc), 0x44) + 0x58);
    at<void*>(self, 0xf64) = list_first(at<uint8_t*>(at<uint8_t*>(hdr, 0xc), 0x4c) + 0x58);
    at<void*>(self, 0xf68) = list_first(at<uint8_t*>(at<uint8_t*>(hdr, 0xc), 0x50) + 0x58);
    at<void*>(self, 0xf6c) = list_first(at<uint8_t*>(at<uint8_t*>(hdr, 0xc), 0x54) + 0x58);
    const int key = at(at<uint8_t*>(hdr, 0xc), 0x30);
    for (int i = 0; i < 8; ++i) {
        uint8_t* const e = base + 0xf80 + i * 0x34;
        copy_13_dwords_4ad2a0(e, find_next_by_key_405590(key, i));
        at<uint32_t>(e, 8) = 0x64;
        at<uint32_t>(e, 0xc) = 0;
        at<uint32_t>(e, 0x10) = 0;
    }
    return 0;
}
RE_HOOK(0x4ad2a0, panel_build_4ad2a0, "51 53 55 8b 6c 24 10 56 57 6a 01");

// ---- Welle 14, Paket w14_4 (Adressen 0x4axxxx): Einheiten anlegen, Linien und Kreise, Texte an Weltpositionen
// ---------
#include <cstring>

// 0x4a6340 ist weiter unten in dieser Datei nachgebaut (Welle 15).
int __cdecl fn_4a6340(float*, float*, const float*, const float*, int, int);

namespace {
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, int)>(0x4f4870);
auto* const promote_table_load = re::orig<int __cdecl()>(0x4aff40);
auto* const fn_4b0980 = re::orig<int __cdecl()>(0x4b0980);
auto* const unit_type_icons_load_4b08e0 = re::orig<int __cdecl()>(0x4b08e0);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const strncpy64_4aef50 = re::orig<char* __cdecl(char*, const char*)>(0x4aef50);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const block_5c_copy_scaled_4b04e0 = re::orig<void* __cdecl(void*, int)>(0x4b04e0);
auto* const unit_apply_type_rows_and_fields_4b04c0 = re::orig<int __cdecl(void*)>(0x4b04c0);
auto* const slots88_revalidate_4b1560 = re::orig<int __cdecl(void*, void*)>(0x4b1560);
auto* const state_reset_47ca20 = re::orig<int __cdecl(void*)>(0x47ca20);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const view_vfunc_64_call_535150 = re::orig<int __cdecl(int)>(0x535150);
auto* const working_dir_copy_533c60 = re::orig<int __cdecl(char*, int, int)>(0x533c60);
auto* const spw_visit_named_children_541970 =
    re::orig<int __cdecl(int, const char*, int*, int*, void*, void*)>(0x541970);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, const float*, const float*, const float*, int, void*, void*, int)>(
        0x49fc60);
auto* const string_glyphs_draw_minus_scaled_width_538e70 =
    re::orig<int __cdecl(int, int, int, float, float, float, float, uint32_t, void*)>(0x538e70);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_transform = re::orig<void __cdecl(const void*, const float*, float*)>(0x53c760);
auto* const file_verify_checksum = re::orig<int __cdecl(const char*)>(0x403550);
auto* const uuid_from_string_4039d0 = re::orig<int __cdecl(unsigned char*, void*)>(0x4039d0);
auto* const uuid_equal = re::orig<int __cdecl(const void*, const void*)>(0x403a00);

const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c5b0 = re::global<const float>(0x55c5b0);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);
const float& g_float_55c310 = re::global<const float>(0x55c310);

const char* str_at(uint32_t addr) {
    return reinterpret_cast<const char*>(addr);
}
}  // namespace

// Weiterleitung an global_5b7f08_get (0x4f0050), der Original-Thunk besteht nur aus dem JMP.
// FUNCTION: STTA 0x4a71c0
int __cdecl global_5b7f08_thunk_4a71c0() {
    return global_5b7f08_get();
}
RE_HOOK(0x4a71c0, global_5b7f08_thunk_4a71c0, "e9 8b 8e 04 00");

// max_ratio_bucket (0x4a2690) für p, nach unten auf +0xc8 und nach oben auf +0xcc begrenzt (vorzeichenlos).
// FUNCTION: STTA 0x4a2730
uint32_t __cdecl clamped_ratio_bucket_4a2730(void* p) {
    uint32_t v = max_ratio_bucket_4a2690(p);
    if (v < at<uint32_t>(p, 0xc8)) v = at<uint32_t>(p, 0xc8);
    if (v > at<uint32_t>(p, 0xcc)) v = at<uint32_t>(p, 0xcc);
    return v;
}
RE_HOOK(0x4a2730, clamped_ratio_bucket_4a2730, "56 8b 74 24 08 56 e8 55 ff ff ff");

// Nachricht 0x72b (a, b) an global_5b7f08, vorher 0x4f4870(0x36, 0).
// FUNCTION: STTA 0x4add70
int __cdecl send_72b_4add70(int a, int b) {
    sound_play_slot_plain_4f4870(0x36, 0);
    return input_dispatch(global_5b7f08_get(), 0x72b, a, b);
}
RE_HOOK(0x4add70, send_72b_4add70, "6a 00 6a 36 e8 f7 6a 04 00");

// Wie 0x4add70 mit Nachricht 0x72d und b (Gleitkomma) auf ganze Zahl abgeschnitten (__ftol).
// FUNCTION: STTA 0x4addc0
int __cdecl send_72d_ftol_4addc0(int a, float b) {
    sound_play_slot_plain_4f4870(0x36, 0);
    const int v = static_cast<int>(b);
    return input_dispatch(global_5b7f08_get(), 0x72d, a, v);
}
RE_HOOK(0x4addc0, send_72d_ftol_4addc0, "6a 00 6a 36 e8 a7 6a 04 00");

// Tabelle global_5b7b3c freigeben, Beförderungstabelle laden (0x4aff40), global_5b7b3c neu aufbauen (0x4b0980) und
// 0x4b08e0; 1 bei Erfolg.
// FUNCTION: STTA 0x4aed70
int __cdecl global_5b7b3c_reload_4aed70() {
    free_global_5b7b3c_4aeda0();
    if (!promote_table_load()) return 0;
    re::global<int>(0x5b7b3c) = fn_4b0980();
    if (!re::global<int>(0x5b7b3c)) return 0;
    return unit_type_icons_load_4b08e0() != 0 ? 1 : 0;
}
RE_HOOK(0x4aed70, global_5b7b3c_reload_4aed70, "e8 2b 00 00 00 e8 c6 11 00 00");

// Einheit idx (Bits +0x94 des Eintrags aus global_5b7b3c: 0x10 -> +0x50, 4 -> +0x4c, sonst +0x48) in u eintragen; bei
// +0x48 == -1 aus der Tabelle 0x592488 (0x7a, bei +4 == 1 0x7b), dann 0x4b04c0 und 0x4b1560 (ctx, u). Rückgabe von
// 0x4aea90.
// FUNCTION: STTA 0x4aeec0
int __cdecl unit_slot_assign_4aeec0(int ctx, void* u, int idx) {
    const int r = last_not_minus1_of3_at48_4aea90(reinterpret_cast<int>(u));
    const int g = global_5b7b3c_get();
    const uint32_t flags = at<uint32_t>(g + idx * 0x9c, 0x94);
    if (flags & 0x10) {
        at(u, 0x50) = idx;
    } else {
        at(u, 0x50) = -1;
        if (flags & 4) {
            at(u, 0x4c) = idx;
        } else {
            at(u, 0x4c) = -1;
            at(u, 0x48) = idx;
        }
    }
    if (at(u, 0x48) == -1) at(u, 0x48) = 0x7b - (at(table_592488_entry(at(u, 0x84)), 4) != 1 ? 1 : 0);
    unit_apply_type_rows_and_fields_4b04c0(u);
    slots88_revalidate_4b1560(reinterpret_cast<void*>(ctx), u);
    return r;
}
RE_HOOK(0x4aeec0, unit_slot_assign_4aeec0, "56 8b 74 24 0c 57 56 e8 c4 fb ff ff");

// Neue Einheit (0xbc Byte, Heap 0x869f38, bei Fehlschlag Meldung 0x56d4a0) mit Vorgabename (0x56afd4) und Vorgabewerten
// anlegen
// (+0x48 = 0x7a, +0x4c/+0x50 = -1, +0x84 = 0x16), dann 0x4b04e0, 0x4ae7b0, 0x4aeec0 (0, u, 0x7a).
// FUNCTION: STTA 0x4aef70
void* __cdecl unit_new_4aef70() {
    uint8_t* const u = static_cast<uint8_t*>(heap_alloc_zero(re::global<int>(0x869f38), 0xbc));
    if (!u) bt_fatal(str_at(0x56d4a0));
    strncpy64_4aef50(reinterpret_cast<char*>(u), str_at(0x56afd4));
    at(u, 0x40) = 0;
    at(u, 0x48) = 0x7a;
    at(u, 0x4c) = -1;
    at(u, 0x50) = -1;
    at(u, 0x84) = 0x16;
    at(u, 0x54) = 0;
    block_5c_copy_scaled_4b04e0(u, 1);
    table_level_reset_4ae7b0(u);
    unit_slot_assign_4aeec0(0, u, 0x7a);
    return u;
}
RE_HOOK(0x4aef70, unit_new_4aef70, "a1 38 9f 86 00 56 68 bc 00 00 00");

// Wie unit_new, aber Name (wenn != 0), +0x84 = c und +0x54 = b übernehmen; Slot a, danach 0x4b04e0, 0x4ae7b0, 0x4b04c0.
// Rückgabe die Einheit.
// FUNCTION: STTA 0x4aeff0
int __cdecl unit_new_named_4aeff0(int a, int b, int c, const char* name) {
    void* const u = unit_new_4aef70();
    if (name) strncpy64_4aef50(static_cast<char*>(u), name);
    at(u, 0x84) = c;
    at(u, 0x54) = b;
    unit_slot_assign_4aeec0(0, u, a);
    block_5c_copy_scaled_4b04e0(u, 1);
    table_level_reset_4ae7b0(u);
    unit_apply_type_rows_and_fields_4b04c0(u);
    return reinterpret_cast<int>(u);
}
RE_HOOK(0x4aeff0, unit_new_named_4aeff0, "56 e8 7a ff ff ff 8b f0 8b 44 24 14");

// Zufälligen Treffer aus einer Liste: 0x541970 (a, Muster 0x563c54, Rückruf 0x4a5780) füllt local[1..20] und den Zähler
// local[21]; Index rand() % Zähler. -1 ohne Treffer.
// FUNCTION: STTA 0x4a5820
int __cdecl random_match_index_4a5820(int a, int b) {
    uint32_t local[22];
    local[0] = static_cast<uint32_t>(b);
    local[21] = 0;
    spw_visit_named_children_541970(a, str_at(0x563c54), &a, &b, reinterpret_cast<void*>(0x4a5780), local);
    const uint32_t count = local[21];
    if (count == 0) return -1;
    const uint32_t r = static_cast<uint32_t>(crt_rand_54e0bf());
    return static_cast<int>(local[1 + r % count]);
}
RE_HOOK(0x4a5820, random_match_index_4a5820, "83 ec 58 8b 44 24 60 8d 4c 24 00");

// Ziel aus +0xcc der Einheit (Nachricht 0x216; bei Art 0x22 vorher 0x35f, Ergebnis 1 gibt -1) und davon
// random_match_index; -1 ohne Ziel.
// FUNCTION: STTA 0x4a5880
int __cdecl random_match_for_unit_4a5880(int unit, int b) {
    if (at(unit, 0x1c) == 0x22 && at(unit, 0xcc)) {
        if (input_dispatch(at(unit, 0xcc), 0x35f, 0, 0) == 1) return -1;
    }
    const int r = input_dispatch(at(unit, 0xcc), 0x216, 0, 0);
    if (!r) return -1;
    return random_match_index_4a5820(r, b);
}
RE_HOOK(0x4a5880, random_match_for_unit_4a5880, "56 8b 74 24 08 83 7e 1c 22");

// Nur bei gesetztem global_5b7f08: state_reset (0x47ca20) auf das Objekt unter global_5b7ed0 +0x2c +8, Nachricht 0x11f
// (Eintrag aus 0x4ae370 von global_5b7e90_field_94 +0x1f4) an global_5b7ec4, 0x48ec20 auf global_5b7ec4, dann 0x4a7270
// (Rückgabe von dort).
// FUNCTION: STTA 0x4adfb0
int __cdecl dispatch_state_refresh_4adfb0() {
    if (!global_5b7f08_get()) return 0;
    state_reset_47ca20(at<void*>(at(global_5b7ed0_get(), 0x2c), 8));
    const int g = global_5b7e90_field_94_4f0290();
    const int x = at(g, 0x1f4);
    if (x) {
        const int y = send_11a_field40_4ae370(reinterpret_cast<void*>(x));
        if (y) input_dispatch(global_5b7ec4_get(), 0x11f, y, at(y, 0x14));
    }
    prog0_setup_48ec20(global_5b7ec4_get());
    return dispatch_723_if_marked_4a7270();
}
RE_HOOK(0x4adfb0, dispatch_state_refresh_4adfb0, "e8 9b 20 04 00 85 c0 74 5b");

// Linie von a nach b (je 3 Gleitkommawerte) in Farbe (c5, c4, c3, 255) zeichnen: Tabelle des Anzeigeobjekts (display
// +0x74, +8): +0x78 (96-Byte-Puffer), 0x535150 (global_5b7e94), dann +0xe4 (display, a, b, Farbe, 0).
// FUNCTION: STTA 0x4a61c0
int __cdecl draw_line_3d_4a61c0(int a, int b, uint8_t c3, uint8_t c4, uint8_t c5) {
    using Fill = void(__cdecl*)(void*);
    using Draw = int(__cdecl*)(int, int, int, void*, int);
    const int tbl = at(at(display_get(0, nullptr, 0), 0x74), 8);
    uint8_t buf[0x60];
    (*reinterpret_cast<Fill*>(tbl + 0x78))(buf);
    view_vfunc_64_call_535150(global_5b7e94_get());
    uint8_t color[4] = {c5, c4, c3, 0xff};
    return (*reinterpret_cast<Draw*>(tbl + 0xe4))(display_get(0, nullptr, 0), a, b, color, 0);
}
RE_HOOK(0x4a61c0, draw_line_3d_4a61c0, "83 ec 64 56 e8 87 c2 f5 ff");

// Kreis mit acht Ecken (Mittelpunkt c, Radius r, Schritt 0x55c5b0 im Bogenmaß) als Linienzug zeichnen, dazu die
// Verbindung 7 nach 0 und die Durchmesser 0 nach 4 und 2 nach 6; Farbe (c3, c4, c5) wie in 0x4a61c0.
// FUNCTION: STTA 0x4a6230
int __cdecl draw_circle_3d_4a6230(const float* c, float r, int c3, int c4, int c5) {
    float pts[8][3];
    float angle = 0.0f;
    for (int i = 0; i < 8; ++i) {
        const float cs = fpu_cos(angle);
        const float sn = fpu_sin(angle);
        pts[i][0] = c[0] + r * cs;
        pts[i][1] = r * sn + c[1];
        pts[i][2] = r * 0.0f + c[2];
        angle = angle + g_float_55c5b0;
    }
    const uint8_t b3 = static_cast<uint8_t>(c3), b4 = static_cast<uint8_t>(c4), b5 = static_cast<uint8_t>(c5);
    for (int i = 1; i < 8; ++i)
        draw_line_3d_4a61c0(reinterpret_cast<int>(pts[i - 1]), reinterpret_cast<int>(pts[i]), b3, b4, b5);
    draw_line_3d_4a61c0(reinterpret_cast<int>(pts[7]), reinterpret_cast<int>(pts[0]), b3, b4, b5);
    draw_line_3d_4a61c0(reinterpret_cast<int>(pts[0]), reinterpret_cast<int>(pts[4]), b3, b4, b5);
    return draw_line_3d_4a61c0(reinterpret_cast<int>(pts[2]), reinterpret_cast<int>(pts[6]), b3, b4, b5);
}
RE_HOOK(0x4a6230, draw_circle_3d_4a6230, "83 ec 64 53 55 56 57 8b 7c 24 78");

// Richtung von a nach b auf Länge 1 (g_float_one) bringen und mit der Länge als zweitem Wert an 0x4a6340 (c, d) geben.
// Zwischensummen wie im x87 (ungerundet) mit double gerechnet.
// FUNCTION: STTA 0x4a64a0
int __cdecl dir_normalized_call_4a64a0(const float* a, const float* b, int c, int d) {
    float vec[3];
    vec[0] = b[0] - a[0];
    vec[1] = b[1] - a[1];
    const double e2 = static_cast<double>(b[2]) - static_cast<double>(a[2]);
    vec[2] = static_cast<float>(e2);
    double t = e2 * static_cast<double>(vec[2]);
    t += static_cast<double>(vec[1]) * vec[1];
    t += static_cast<double>(vec[0]) * vec[0];
    float len = static_cast<float>(sqrt_guarded_53c9f0(static_cast<float>(t)));
    const double inv = static_cast<double>(g_float_one) / static_cast<double>(len);
    vec[0] = static_cast<float>(inv * vec[0]);
    vec[1] = static_cast<float>(inv * vec[1]);
    vec[2] = static_cast<float>(inv * vec[2]);
    return fn_4a6340(vec, &len, a, b, c, d);
}
RE_HOOK(0x4a64a0, dir_normalized_call_4a64a0, "83 ec 0c 56 8b 74 24 18 57 8b 7c 24 18");

// Zufallsrichtung: Winkel ((2 * rand * 0x55c4ac) - 1) * spread, dir2 (2D) damit gedreht; Ort origin + gedrehte Richtung
// * scale, Richtung (x, y, 0); über 0x49fc60 (g_node_5d20fc, node, p6, p5, origin, Ort, Richtung, p8, ..., 3) ausgeben.
// Nichts bei node == 0.
// FUNCTION: STTA 0x4a6600
int __cdecl spray_random_dir_4a6600(const float* origin, const float* dir2, float scale, float spread, int p5, int p6,
                                    int node, int p8) {
    if (!node) return 0;
    const int rnd = crt_rand_54e0bf();
    const float angle = static_cast<float>((static_cast<double>(rnd) * g_float_55c4ac * 2.0 - g_float_one) * spread);
    const float cos_a = fpu_cos(angle);
    const float x1 = static_cast<float>(static_cast<double>(cos_a) * dir2[0]);
    const float sin_a = fpu_sin(angle);
    const float lx = static_cast<float>(static_cast<double>(x1) - static_cast<double>(sin_a) * dir2[1]);
    const float cos_b = fpu_cos(angle);
    const float y1 = static_cast<float>(static_cast<double>(cos_b) * dir2[1]);
    const float sin_b = fpu_sin(angle);
    const float ly = static_cast<float>(static_cast<double>(sin_b) * dir2[0] + y1);
    const float dir[3] = {lx, ly, 0.0f};
    const float pos[3] = {static_cast<float>(static_cast<double>(lx) * scale + origin[0]),
                          static_cast<float>(static_cast<double>(ly) * scale + origin[1]), origin[2]};
    uint8_t out12[12];
    uint8_t out4[4];
    return fn_49fc60(g_node_5d20fc, node, p6, p5, origin, pos, dir, p8, out12, out4, 3);
}
RE_HOOK(0x4a6600, spray_random_dir_4a6600, "83 ec 28 53 8b 5c 24 48 85 db");

// Text (Zeiger text) an der Bildschirmposition des Weltpunkts pos (z minus 0x55c358) ausgeben, falls vor der Kamera:
// Punkt mit der Matrix 0x5cee40 transformieren, Rückruf +0x8c des Geräts (obj+0x50 +0x74 +8) füllt einen Puffer,
// Projektion mit 0x55c3a8 / z, Ausgabe über 0x538e70.
// FUNCTION: STTA 0x4a67d0
int __cdecl text_at_world_pos_4a67d0(int obj, int text, const float* pos) {
    using Query = void(__cdecl*)(void*);
    const float in[3] = {pos[0], pos[1], static_cast<float>(pos[2] - g_float_55c358)};
    const int cam = at(at(obj, 0x54), 8);
    float out[3];
    vec3_transform(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)), in, out);
    if (!(-at<float>(cam, 0x14) > out[2])) return 0;
    uint8_t buf[0x800];
    (*reinterpret_cast<Query*>(at(at(at(obj, 0x50), 0x74), 8) + 0x8c))(buf);
    const double k = static_cast<double>(g_float_55c3a8) / static_cast<double>(out[2]);
    const float sx = static_cast<float>(static_cast<double>(at<float>(buf, 0x14)) * out[0] * k + at<float>(buf, 0x1c));
    const float sy = static_cast<float>(static_cast<double>(at<float>(buf, 0x18)) * out[1] * k + at<float>(buf, 0x20) -
                                        g_float_55c310);
    int rect[4];
    rect[3] = at(display_get(0, nullptr, 0), 0x14);
    rect[0] = 0;
    rect[2] = at(display_get(0, nullptr, 0), 0x10);
    rect[1] = 0;
    return string_glyphs_draw_minus_scaled_width_538e70(obj, global_5b1910_get(), text, sx, sy, 3.0f, 2.0f, 0xffff00ffu,
                                                        rect);
}
RE_HOOK(0x4a67d0, text_at_world_pos_4a67d0, "81 ec 30 08 00 00 8b 84 24 3c 08 00 00");

// Zug aus der Vorlage tmpl (0x88 Byte nach +0x50, Name nach +0xd8) anlegen und je Eintrag der Tabelle 0x592db0 (57
// Einträge zu 12 Byte: Name, +0x54, +0x84) eine Einheit; beim Eintrag 0x592f60 stammen Name und +0x84 aus der Vorlage
// (tmpl, tmpl+0x84). Einheiten nach pl+0x164.
// FUNCTION: STTA 0x4af050
void* __cdecl platoon_new_from_template_4af050(uint8_t* tmpl) {
    uint8_t* const pl = static_cast<uint8_t*>(platoon_new_4aedc0());
    strncpy_crt(reinterpret_cast<char*>(pl + 0xd8), str_at(0x56d458), 0x40);
    std::memcpy(pl + 0x50, tmpl, 0x88);
    int idx = 0;
    for (uint32_t e = 0x592db0; static_cast<int>(e) < 0x59305c; e += 0xc, ++idx) {
        at(pl, 0x164 + idx * 4) = 0;
        const char* const name = *reinterpret_cast<const char* const*>(e);
        if (!name) continue;
        uint8_t* const u = static_cast<uint8_t*>(unit_new_4aef70());
        at(pl, 0x164 + idx * 4) = reinterpret_cast<int>(u);
        at(u, 0x40) = idx;
        const bool from_template = e == 0x592f60;
        strncpy64_4aef50(reinterpret_cast<char*>(u), from_template ? reinterpret_cast<const char*>(tmpl) : name);
        at(u, 0x84) = from_template ? at(tmpl, 0x84) : *reinterpret_cast<const int*>(e + 8);
        at(u, 0x54) = *reinterpret_cast<const int*>(e + 4);
        const int mode = at(table_592488_entry(at(u, 0x84)), 4) == 1 ? 0x7b : 0x7a;
        unit_slot_assign_4aeec0(reinterpret_cast<int>(pl), u, mode);
        block_5c_copy_scaled_4b04e0(u, 1);
        table_level_reset_4ae7b0(u);
    }
    return pl;
}
RE_HOOK(0x4af050, platoon_new_from_template_4af050, "51 53 55 56 57 e8 66 fd ff ff");

// Datei (Pfad aus 0x533c60 für arg) mit Prüfsumme lesen und in Abschnitt 0x56d4cc / Schlüssel 0x56d4d4 (Vorgabe
// 0x5b188c) eine UUID erwarten, die der Konstante 0x55c830 entspricht. 1 bei Übereinstimmung, sonst 0.
// FUNCTION: STTA 0x4af3b0
int __cdecl ini_uuid_check_4af3b0(int arg) {
    char path[260];
    char value[100];
    uint8_t uuid[16];
    working_dir_copy_533c60(path, 0, arg);
    if (file_verify_checksum(path) != 1) return 0;
    if (!GetPrivateProfileStringA(str_at(0x56d4cc), str_at(0x56d4d4), str_at(0x5b188c), value, 0x40, path)) return 0;
    if (uuid_from_string_4039d0(reinterpret_cast<unsigned char*>(value), uuid) != 1) return 0;
    return uuid_equal(reinterpret_cast<const void*>(0x55c830), uuid) == 1 ? 1 : 0;
}
RE_HOOK(0x4af3b0, ini_uuid_check_4af3b0, "8b 44 24 04 81 ec 78 01 00 00");

// ---- Welle 15, Paket 5: Bewegungs- und Strahltests (x87, naked asm 1:1), Icon-Tabellen, vorgefertigte Züge ----

// Bewegungstest: Start pos, Weg delta und Radius in die Globals ab 0x5b4678 (Start, Ende, Weg, Radius², 1 / |delta|²,
// |delta| über 0x53c9f0, Senkrechte (y, -x) / |delta|, a2 nach 0x5b46f4). Enthält ein Eintrag von g_node_5d20fc den
// Start (0x488dc0), Kollision über 0x488fd0 (ctx, Knoten, 0x49f560(Eintrag), Endpunkt 0x5b46e8) und Flag des Eintrags
// zurücksetzen (0x488ee0). out = Endpunkt, Rückgabe 1. x87 1:1.
// FUNCTION: STTA 0x4a0350
__declspec(naked) int __cdecl trace_point_move_4a0350(int /*ctx*/, int /*a2*/, const float* /*pos*/, float /*radius*/,
                                                      const float* /*delta*/, float* /*out*/) {
    __asm {
        mov eax, dword ptr ds:[0x5d20fc]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x14]
        mov ecx, edi
        mov dword ptr ds:[0x5b46fc], eax
        mov esi, dword ptr [esp + 0x1c]
        mov edx, dword ptr [ecx]
        mov dword ptr ds:[0x5b4688], edx
        mov edx, edi
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr ds:[0x5b468c], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr ds:[0x5b4690], ecx
        mov eax, dword ptr [edx]
        mov dword ptr ds:[0x5b4698], eax
        mov eax, esi
        mov ecx, dword ptr [edx + 0x4]
        fld dword ptr ds:[0x5b4698]
        mov dword ptr ds:[0x5b469c], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr ds:[0x5b46a0], edx
        fadd dword ptr [esi]
        fstp dword ptr ds:[0x5b4698]
        fld dword ptr ds:[0x5b469c]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr ds:[0x5b469c]
        fld dword ptr ds:[0x5b46a0]
        fadd dword ptr [esi + 0x8]
        fstp dword ptr ds:[0x5b46a0]
        mov ecx, dword ptr [eax]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x18]
        mov dword ptr ds:[0x5b4678], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr ds:[0x5b467c], edx
        mov ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr ds:[0x5b7480], ecx
        fstp dword ptr ds:[0x5b46b4]
        mov dword ptr ds:[0x5b4680], eax
        fld dword ptr ds:[0x5b4680]
        fmul dword ptr ds:[0x5b4680]
        fld dword ptr ds:[0x5b467c]
        fmul dword ptr ds:[0x5b467c]
        faddp st(1), st
        fld dword ptr ds:[0x5b4678]
        fmul dword ptr ds:[0x5b4678]
        faddp st(1), st
        fstp dword ptr ds:[0x5b6c88]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr ds:[0x5b6c88]
        mov edx, dword ptr ds:[0x5b6c88]
        push edx
        fstp dword ptr ds:[0x5b46cc]
        mov eax, 0x53c9f0
        call eax  // sqrt_guarded_53c9f0
        fstp dword ptr ds:[0x5b747c]
        fld dword ptr ds:[0x5b4678]
        fchs
        fld dword ptr ds:[0x5b467c]
        fdiv dword ptr ds:[0x5b747c]
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr ds:[0x5b46f8], 0x3f800000
        mov dword ptr ds:[0x5b46e4], 0x0
        mov dword ptr ds:[0x5b46f4], eax
        fstp dword ptr ds:[0x5b6c90]
        fdiv dword ptr ds:[0x5b747c]
        fstp dword ptr ds:[0x5b6c94]
        fld dword ptr [edi]
        fadd dword ptr [esi]
        fstp dword ptr ds:[0x5b46e8]
        fld dword ptr [edi + 0x4]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr ds:[0x5b46ec]
        fld dword ptr [edi + 0x8]
        fadd dword ptr [esi + 0x8]
        mov ecx, dword ptr ds:[0x5b46fc]
        push edi
        push ecx
        fstp dword ptr ds:[0x5b46f0]
        mov eax, 0x488dc0
        call eax  // FUN_00488dc0
        mov esi, eax
        add esp, 0xc
        test esi, esi
        jz L_4a0532
        push esi
        mov eax, 0x49f560
        call eax  // FUN_0049f560
        mov edx, dword ptr ds:[0x5b46fc]
        push 0x0
        push 0x0
        push 0x5b46e8
        push eax
        mov eax, dword ptr [esp + 0x20]
        push edx
        push eax
        mov eax, 0x488fd0
        call eax  // FUN_00488fd0
        add esp, 0x1c
        test eax, eax
        jz L_4a0522
        mov ecx, dword ptr [esp + 0x20]
        mov edx, dword ptr ds:[0x5b46e8]
        push esi
        mov dword ptr [ecx], edx
        mov eax, dword ptr ds:[0x5b46ec]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr ds:[0x5b46f0]
        mov dword ptr [ecx + 0x8], edx
        mov eax, dword ptr ds:[0x5b46fc]
        push eax
        mov eax, 0x488ee0
        call eax  // clear_flag1_rec_488ee0
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        ret
    L_4a0522:
        mov ecx, dword ptr ds:[0x5b46fc]
        push esi
        push ecx
        mov eax, 0x488ee0
        call eax  // clear_flag1_rec_488ee0
        add esp, 0x8
    L_4a0532:
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr ds:[0x5b46e8]
        pop edi
        pop esi
        mov dword ptr [edx], eax
        mov ecx, dword ptr ds:[0x5b46ec]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr ds:[0x5b46f0]
        mov dword ptr [edx + 0x8], eax
        mov eax, 0x1
        ret
    }
}
RE_HOOK(0x4a0350, trace_point_move_4a0350, "a1 fc 20 5d 00 56");

// Schrittzahl für die Kurve 0x5b7688..0x5b76d4: bei Bit 0x80 in +0xd8 Quadratabstand Anfang-Ende mal 0x55c80c, sonst
// Summe der drei Teilstrecken zum Quadrat mal 0x55c808; ohne Bit 0x20 mindestens 1.0 (0x55c30c). Wert * 0x4a2690(p) +
// 0.5 (0x55c800) über die Mantisse (+ 0x5ad044, Bits & 0xffffff) zur Ganzzahl, höchstens +0xb4, mindestens 1. x87 1:1.
// FUNCTION: STTA 0x4a2760
__declspec(naked) uint32_t __cdecl spline_step_count_4a2760(void* /*p*/) {
    __asm {
        push ebp
        mov ebp, esp
        sub esp, 0xc
        push esi
        mov esi, dword ptr [ebp + 0x8]
        mov eax, dword ptr [esi + 0xd8]
        test al, 0x80
        jz L_4a27b6
        fld dword ptr ds:[0x5b76c0]
        fsub dword ptr ds:[0x5b7688]
        fld dword ptr ds:[0x5b76c4]
        fsub dword ptr ds:[0x5b768c]
        fld dword ptr ds:[0x5b76c8]
        fsub dword ptr ds:[0x5b7690]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fmul dword ptr ds:[0x55c80c]
        fstp dword ptr [ebp + 0x8]
        jmp L_4a286d
    L_4a27b6:
        fld dword ptr ds:[0x5b7694]
        fsub dword ptr ds:[0x5b7688]
        fld dword ptr ds:[0x5b7698]
        fsub dword ptr ds:[0x5b768c]
        fld dword ptr ds:[0x5b769c]
        fsub dword ptr ds:[0x5b7690]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp st(3)
        fstp st(0)
        fstp st(0)
        fld dword ptr ds:[0x5b76cc]
        fsub dword ptr ds:[0x5b7694]
        fld dword ptr ds:[0x5b76d0]
        fsub dword ptr ds:[0x5b7698]
        fld dword ptr ds:[0x5b76d4]
        fsub dword ptr ds:[0x5b769c]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        faddp st(4), st
        fstp st(0)
        fstp st(0)
        fstp st(0)
        fld dword ptr ds:[0x5b76c0]
        fsub dword ptr ds:[0x5b76cc]
        fld dword ptr ds:[0x5b76c4]
        fsub dword ptr ds:[0x5b76d0]
        fld dword ptr ds:[0x5b76c8]
        fsub dword ptr ds:[0x5b76d4]
        fld st(0)
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fadd st, st(4)
        fmul dword ptr ds:[0x55c808]
        fstp dword ptr [ebp + 0x8]
        fstp st(0)
    L_4a286d:
        fstp st(0)
        fstp st(0)
        test al, 0x20
        fstp st(0)
        jnz L_4a288e
        fld dword ptr [ebp + 0x8]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x1
        jz L_4a288e
        mov dword ptr [ebp + 0x8], 0x3f800000
    L_4a288e:
        push esi
        mov eax, 0x4a2690
        call eax  // FUN_004a2690
        mov dword ptr [ebp - 0xc], eax
        mov dword ptr [ebp - 0x8], 0x0
        fild qword ptr [ebp - 0xc]
        add esp, 0x4
        mov dword ptr [ebp - 0x4], eax
        fmul dword ptr [ebp + 0x8]
        fadd qword ptr ds:[0x55c800]
        fstp dword ptr [ebp + 0x8]
        fld dword ptr ds:[0x5ad044]
        fadd dword ptr [ebp + 0x8]
        fstp dword ptr [ebp - 0x4]
        mov eax, dword ptr [ebp - 0x4]
        and eax, 0xffffff
        mov dword ptr [ebp - 0x4], eax
        mov ecx, dword ptr [esi + 0xb4]
        mov eax, dword ptr [ebp - 0x4]
        cmp eax, ecx
        pop esi
        jbe L_4a28da
        mov eax, ecx
    L_4a28da:
        cmp eax, 0x1
        jnc L_4a28e4
        mov eax, 0x1
    L_4a28e4:
        mov esp, ebp
        pop ebp
        ret
    }
}
RE_HOOK(0x4a2760, spline_step_count_4a2760, "55 8b ec 83 ec 0c");

// Strahl von pos in Richtung dir (Länge len), hit_obj ist int* (0 erlaubt). len == 0 (0x55c324): 0. flags & 1: zuerst
// Knotengitter g_node_5d20fc (0x489650); dann Szene (0x549500 über global_5b7f14); flags & 2 verwirft einen
// Szenentreffer mit +0xc8 == ignore (!= 0). Knotentreffer: hit, normal = (0, 0, 1) (die vorher zum Knoten normierte
// Richtung wird überschrieben), 1. Szenentreffer: hit, *hit_obj, 1. Sonst Boden unter dem Endpunkt (0x544540, Start
// -1e17): liegt der Endpunkt nicht darüber, hit und Normale (0x543f60), 1. Sonst 0. x87 1:1.
// FUNCTION: STTA 0x4a59c0
__declspec(naked) int __cdecl fn_4a59c0(const float* /*pos*/, const float* /*dir*/, float /*len*/, float* /*hit*/,
                                        float* /*normal*/, int /*hit_obj*/, int /*flags*/, int /*ignore*/) {
    __asm {
        sub esp, 0x4c
        mov eax, dword ptr [esp + 0x64]
        push ebp
        xor ebp, ebp
        push esi
        cmp eax, ebp
        push edi
        mov dword ptr [esp + 0xc], ebp
        jz L_4a59d6
        mov dword ptr [eax], ebp
    L_4a59d6:
        mov eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x64]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x60], ecx
        mov dword ptr [esp + 0x20], edx
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x64]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x24], eax
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x64]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_4a5bf1
        mov edi, dword ptr [esp + 0x5c]
        push ebx
        mov bl, byte ptr [esp + 0x78]
        test bl, 0x1
        jz L_4a5a62
        lea edx, [esp + 0x2c]
        lea eax, [esp + 0x10]
        push edx
        lea ecx, [esp + 0x68]
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        lea edx, [esp + 0x28]
        push ecx
        push edx
        push edi
        push eax
        mov eax, 0x489650
        call eax  // FUN_00489650
        add esp, 0x18
        mov ebp, eax
    L_4a5a62:
        mov esi, dword ptr [esp + 0x70]
        mov eax, dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x64]
        fmul dword ptr [esp + 0x64]
        lea ecx, [esp + 0x68]
        push esi
        lea edx, [esp + 0x54]
        push ecx
        push edx
        lea ecx, [esp + 0x2c]
        fstp dword ptr [esp + 0x74]
        push eax
        push ecx
        push edi
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x549500
        call eax  // FUN_00549500
        add esp, 0x1c
        test bl, 0x2
        pop ebx
        jz L_4a5ab8
        test eax, eax
        jz L_4a5ab8
        mov ecx, dword ptr [eax + 0xc8]
        test ecx, ecx
        jz L_4a5ab8
        mov edx, dword ptr [esp + 0x78]
        test edx, edx
        jz L_4a5ab8
        cmp ecx, edx
        jnz L_4a5ab8
        xor eax, eax
    L_4a5ab8:
        cmp ebp, 0x1
        jnz L_4a5b25
        mov edx, dword ptr [esp + 0x68]
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x30]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esp + 0xc]
        test eax, eax
        jz L_4a5b05
        fld dword ptr [esp + 0x28]
        fsub dword ptr [eax + 0x10]
        push esi
        fstp dword ptr [esi]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0x8]
        mov eax, 0x53ca50
        call eax  // vec3_normalize_53ca50
        fstp st(0)
        add esp, 0x4
    L_4a5b05:
        mov dword ptr [esi], 0x0
        mov dword ptr [esi + 0x4], 0x0
        mov dword ptr [esi + 0x8], 0x3f800000
        pop edi
        pop esi
        mov eax, 0x1
        pop ebp
        add esp, 0x4c
        ret
    L_4a5b25:
        test eax, eax
        jz L_4a5b57
        mov ecx, dword ptr [esp + 0x70]
        test ecx, ecx
        jz L_4a5b33
        mov dword ptr [ecx], eax
    L_4a5b33:
        mov ecx, dword ptr [esp + 0x68]
        mov edx, dword ptr [esp + 0x4c]
        mov eax, dword ptr [esp + 0x50]
        pop edi
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x50]
        pop esi
        pop ebp
        mov dword ptr [ecx + 0x4], eax
        mov eax, 0x1
        mov dword ptr [ecx + 0x8], edx
        add esp, 0x4c
        ret
    L_4a5b57:
        fld dword ptr [esp + 0x40]
        fadd dword ptr [edi]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [edi + 0x4]
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x10], eax
        lea eax, [esp + 0x10]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [edi + 0x8]
        mov ecx, dword ptr [esp + 0x38]
        push eax
        mov dword ptr [esp + 0x18], ecx
        fstp dword ptr [esp + 0x40]
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x1c], edx
        mov dword ptr [esp + 0x1c], 0xdbb1a2bc
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x544540
        call eax  // FUN_00544540
        fld dword ptr [esp + 0x20]
        fcomp dword ptr [esp + 0x44]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jnz L_4a5bf1
        mov ecx, dword ptr [esp + 0x68]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        push esi
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + 0x4], eax
        lea eax, [esp + 0x14]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x543f60
        call eax  // FUN_00543f60
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        add esp, 0x4c
        ret
    L_4a5bf1:
        pop edi
        pop esi
        xor eax, eax
        pop ebp
        add esp, 0x4c
        ret
    }
}
RE_HOOK(0x4a59c0, fn_4a59c0, "83 ec 4c 8b 44 24 64");

// Wie 0x4a59c0 mit anderer Reihenfolge: len == 0: 0. flags & 1: Knotengitter (0x489650) merken; Szene (0x549500, flags
// & 2 verwirft +0xc8 == ignore); dann Hüllen (0x54a280): Treffer gibt hit und Normale (0x543f60), 1. Sonst
// Szenentreffer (hit, *hit_obj), 1. Sonst Knotentreffer: hit, normal = (0, 0, 1), 1. Sonst 0. x87 1:1.
// FUNCTION: STTA 0x4a5c00
__declspec(naked) int __cdecl ray_cast_bounds_4a5c00(const float* /*pos*/, const float* /*dir*/, float /*len*/,
                                                     float* /*hit*/, float* /*normal*/, int* /*hit_obj*/, int /*flags*/,
                                                     int /*ignore*/) {
    __asm {
        sub esp, 0x38
        mov eax, dword ptr [esp + 0x50]
        xor ecx, ecx
        cmp eax, ecx
        mov dword ptr [esp], ecx
        mov dword ptr [esp + 0x4], ecx
        jz L_4a5c17
        mov dword ptr [eax], ecx
    L_4a5c17:
        mov eax, dword ptr [esp + 0x40]
        push esi
        fld dword ptr [esp + 0x48]
        mov ecx, dword ptr [eax]
        push edi
        fcomp dword ptr ds:[0x55c324]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x20], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x48], ecx
        mov dword ptr [esp + 0x24], eax
        fnstsw ax
        test ah, 0x40
        jnz L_4a5ddb
        push ebx
        mov bl, byte ptr [esp + 0x60]
        push ebp
        mov ebp, dword ptr [esp + 0x4c]
        test bl, 0x1
        jz L_4a5c84
        lea edx, [esp + 0x18]
        lea eax, [esp + 0x14]
        push edx
        lea ecx, [esp + 0x54]
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        lea edx, [esp + 0x2c]
        push ecx
        push edx
        push ebp
        push eax
        mov eax, 0x489650
        call eax  // FUN_00489650
        add esp, 0x18
        mov dword ptr [esp + 0x10], eax
    L_4a5c84:
        mov esi, dword ptr [esp + 0x5c]
        mov eax, dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x50]
        lea ecx, [esp + 0x54]
        push esi
        lea edx, [esp + 0x40]
        push ecx
        push edx
        lea ecx, [esp + 0x30]
        fstp dword ptr [esp + 0x60]
        push eax
        push ecx
        push ebp
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x549500
        call eax  // FUN_00549500
        add esp, 0x1c
        mov edi, eax
        test bl, 0x2
        jz L_4a5cdb
        test edi, edi
        jz L_4a5cdb
        mov eax, dword ptr [edi + 0xc8]
        test eax, eax
        jz L_4a5cdb
        mov ecx, dword ptr [esp + 0x68]
        test ecx, ecx
        jz L_4a5cdb
        cmp eax, ecx
        jnz L_4a5cdb
        xor edi, edi
    L_4a5cdb:
        mov ecx, dword ptr [esp + 0x50]
        lea edx, [esp + 0x54]
        lea eax, [esp + 0x30]
        push edx
        push eax
        lea edx, [esp + 0x2c]
        push ecx
        push edx
        push ebp
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x54a280
        call eax  // FUN_0054a280
        add esp, 0x18
        cmp eax, 0x1
        pop ebp
        pop ebx
        jnz L_4a5d3c
        lea eax, [esp + 0x28]
        push esi
        push eax
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x543f60
        call eax  // FUN_00543f60
        mov ecx, dword ptr [esp + 0x5c]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        add esp, 0xc
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x30]
        pop edi
        pop esi
        mov dword ptr [ecx + 0x4], eax
        mov eax, 0x1
        mov dword ptr [ecx + 0x8], edx
        add esp, 0x38
        ret
    L_4a5d3c:
        test edi, edi
        jz L_4a5d6d
        mov eax, dword ptr [esp + 0x58]
        test eax, eax
        jz L_4a5d4a
        mov dword ptr [eax], edi
    L_4a5d4a:
        mov eax, dword ptr [esp + 0x50]
        mov ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x38]
        pop edi
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x38]
        pop esi
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, 0x1
        add esp, 0x38
        ret
    L_4a5d6d:
        cmp dword ptr [esp + 0x8], 0x1
        jnz L_4a5ddb
        mov edx, dword ptr [esp + 0x50]
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x14]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esp + 0xc]
        test eax, eax
        jz L_4a5dbc
        fld dword ptr [esp + 0x10]
        fsub dword ptr [eax + 0x10]
        push esi
        fstp dword ptr [esi]
        fld dword ptr [esp + 0x18]
        fsub dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0x8]
        mov eax, 0x53ca50
        call eax  // vec3_normalize_53ca50
        fstp st(0)
        add esp, 0x4
    L_4a5dbc:
        mov dword ptr [esi], 0x0
        mov dword ptr [esi + 0x4], 0x0
        mov dword ptr [esi + 0x8], 0x3f800000
        pop edi
        mov eax, 0x1
        pop esi
        add esp, 0x38
        ret
    L_4a5ddb:
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x38
        ret
    }
}
RE_HOOK(0x4a5c00, ray_cast_bounds_4a5c00, "83 ec 38 8b 44 24 50");

// Sichtlinie von origin (Richtung dir, Länge *len): Hülle getroffen (0x54a280): 0. Kein Szenentreffer (0x549420): 1.
// Treffer ist ein Eintrag der Liste ((self+0xf8)+0xc4)+0x9c)+0x28 mit Typname (+0xb4)+0x1c FORT_WALL oder
// FORT_WALL_DESTROYED: 1. Sonst nur bei +0xc8 des Treffers == target (!= 0) Trefferpunkt nach out (wird trotz const
// beschrieben) und 1, andernfalls 0. 1:1 aus dem Maschinencode.
// FUNCTION: STTA 0x4a6340
__declspec(naked) int __cdecl fn_4a6340(float* /*dir*/, float* /*len*/, const float* /*origin*/, const float* /*out*/,
                                        int /*target*/, int /*self*/) {
    __asm {
        sub esp, 0x18
        mov eax, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x1c]
        push ebx
        push ebp
        mov ecx, dword ptr [eax]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x8], eax
        mov ecx, dword ptr [edx + 0x4]
        push esi
        fld dword ptr [esp + 0x2c]
        mov edx, dword ptr [edx + 0x8]
        mov esi, dword ptr [esp + 0x2c]
        fmul dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x10], ecx
        lea eax, [esp + 0x28]
        push edi
        mov edi, dword ptr [esp + 0x34]
        lea ecx, [esp + 0x1c]
        mov dword ptr [esp + 0x18], edx
        fstp dword ptr [esp + 0x2c]
        push eax
        push ecx
        lea edx, [esp + 0x18]
        push esi
        push edx
        push edi
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x54a280
        call eax  // FUN_0054a280
        add esp, 0x18
        cmp eax, 0x1
        jnz L_4a63ab
    L_4a63a1:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x18
        ret
    L_4a63ab:
        lea eax, [esp + 0x2c]
        lea ecx, [esp + 0x1c]
        push eax
        push ecx
        lea edx, [esp + 0x18]
        push esi
        push edx
        push edi
        mov eax, 0x4f0080
        call eax  // global_5b7f14_get
        push eax
        mov eax, 0x549420
        call eax  // FUN_00549420
        mov esi, eax
        add esp, 0x18
        test esi, esi
        jz L_4a648a
        mov eax, dword ptr [esp + 0x40]
        mov eax, dword ptr [eax + 0xf8]
        test eax, eax
        jz L_4a6450
        mov eax, dword ptr [eax + 0xc4]
        test eax, eax
        jz L_4a6450
        mov ebp, dword ptr [eax + 0x9c]
        test ebp, ebp
        jz L_4a6450
        mov eax, dword ptr [ebp + 0x28]
        test eax, eax
        jz L_4a6450
        mov ecx, dword ptr [eax]
        xor edi, edi
        test ecx, ecx
        jbe L_4a6450
        mov ebx, 0x4
    L_4a640a:
        cmp dword ptr [ebx + eax*1], esi
        jnz L_4a6445
        mov ecx, dword ptr [esi + 0xb4]
        push 0x56bcec
        add ecx, 0x1c
        push ecx
        mov eax, 0x54e130
        call eax  // strcmpi_crt
        add esp, 0x8
        test eax, eax
        jz L_4a648a
        mov edx, dword ptr [esi + 0xb4]
        push 0x56bcd8
        add edx, 0x1c
        push edx
        mov eax, 0x54e130
        call eax  // strcmpi_crt
        add esp, 0x8
        test eax, eax
        jz L_4a648a
    L_4a6445:
        mov eax, dword ptr [ebp + 0x28]
        inc edi
        add ebx, 0x4
        cmp edi, dword ptr [eax]
        jc L_4a640a
    L_4a6450:
        mov esi, dword ptr [esi + 0xc8]
        test esi, esi
        jz L_4a63a1
        mov eax, dword ptr [esp + 0x3c]
        test eax, eax
        jz L_4a63a1
        cmp esi, eax
        jnz L_4a63a1
        mov eax, dword ptr [esp + 0x38]
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
    L_4a648a:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x4a6340, fn_4a6340, "83 ec 18 8b 44 24 20");

namespace {
auto* const fn_53a030 = re::orig<void* __cdecl(const char*, void*, int)>(0x53a030);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const list_58_advance_539fe0 = re::orig<void* __cdecl(void*, int)>(0x539fe0);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const row_slot_set_4b1180 = re::orig<int __cdecl(int, int, int)>(0x4b1180);

// Einen Icon-Block (0x34 Byte) aus src übernehmen: +8 = 100, +0xc und +0x10 auf 0.
void icon_entry_copy(uint8_t* e, const void* src) {
    std::memcpy(e, src, 0x34);
    at(e, 8) = 100;
    at(e, 0x10) = 0;
    at(e, 0xc) = 0;
}
}  // namespace

// Icon-Tabelle (0x3810 Byte, Heap 0x869f38) aus common/common.b2d (0x56665c) aufbauen: je Zeile der Typtabelle
// global_5b7b3c (214 zu 0x9c) das UnitTypeIcons-Kind mit Index +0x20 (0x539fe0, danach gelöscht) oder bei -1 +8 =
// 0xdeaddead, +0x30 = 0; dann RankIcons (9, Schlüssel 0..8), MiscIcons (8), InsigniaIcons (10, Schlüssel 1..10),
// TalkingHeadIcons (27), MedalIcons (8) über 0x405590. Je Eintrag 0x34 Byte, +0xc und +0x10 auf 0. Rückgabe Tabelle.
// FUNCTION: STTA 0x4ae7e0
void* __cdecl icon_tables_load_4ae7e0() {
    uint8_t* const t = static_cast<uint8_t*>(heap_alloc_zero(re::global<int>(0x869f38), 0x3810));
    void* const root = fn_53a030(str_at(0x56665c), reinterpret_cast<void*>(display_get(1, nullptr, 0)), 1);
    void* list = list_4_find_by_name_539ed0(root, str_at(0x56d448));
    uint8_t* e = t;
    for (int off = 0; off < 0x8268; off += 0x9c, e += 0x34) {
        const int idx = at(global_5b7b3c_get(), off + 0x20);
        if (idx == -1) {
            at<uint32_t>(e, 8) = 0xdeaddead;
            at(e, 0x30) = 0;
        } else {
            void* const src = list_58_advance_539fe0(list, idx);
            std::memcpy(e, src, 0x34);
            at(e, 8) = 100;
            list_delete(src);
        }
        at(e, 0x10) = 0;
        at(e, 0xc) = 0;
    }
    struct Group {
        uint32_t name;
        int count;
        int first_key;
    };
    static const Group groups[] = {
        {0x56d43c, 9, 0}, {0x56d430, 8, 0}, {0x56d420, 10, 1}, {0x56d40c, 27, 0}, {0x56d400, 8, 0}};
    for (const Group& g : groups) {
        list = list_4_find_by_name_539ed0(root, str_at(g.name));
        for (int i = 0; i < g.count; ++i, e += 0x34)
            icon_entry_copy(e, find_next_by_key_405590(reinterpret_cast<int>(list), g.first_key + i));
    }
    object_with_children_free_539ca0(root);
    return t;
}
RE_HOOK(0x4ae7e0, icon_tables_load_4ae7e0, "83 ec 0c a1 38 9f 86 00");

// Vorgefertigten Zug anlegen: which 0..3 wählt Name (Zeiger 0x59647c, 0x59660c, 0x5966d4, 0x596544) und
// Einheitentabelle (0x593060, 0x593310, 0x5935c0, 0x593870; Fälle aus der Sprungtabelle 0x4af398), sonst dient which
// selbst als Name und Tabelle. Je der 57 Einträge (Name, +0x54, +0x84) eine Einheit wie in 0x4af050; Führer aus
// 0x4affd0 nach +0x50, "OCS Team" (0x56d4c0) nach +0x90, +0xd4 = +0x84 des Führers, +0xd0 = 9. Bei which 1 und 3 die
// zwölf Slots +0x1f4..+0x220 über 0x4b1180 mit den Zeilen 0x73c8 (fünf), 0x6798, 0x65c4 (fünf), 0x6798 der Tabelle
// global_5b7b3c besetzen.
// FUNCTION: STTA 0x4af160
void* __cdecl platoon_new_preset_4af160(int which) {
    uint8_t* const pl = static_cast<uint8_t*>(platoon_new_4aedc0());
    const char* name;
    const uint32_t* e;
    switch (which) {
        case 0:
            name = *reinterpret_cast<const char* const*>(0x59647c);
            e = reinterpret_cast<const uint32_t*>(0x593060);
            break;
        case 1:
            name = *reinterpret_cast<const char* const*>(0x59660c);
            e = reinterpret_cast<const uint32_t*>(0x593310);
            break;
        case 2:
            name = *reinterpret_cast<const char* const*>(0x5966d4);
            e = reinterpret_cast<const uint32_t*>(0x5935c0);
            break;
        case 3:
            name = *reinterpret_cast<const char* const*>(0x596544);
            e = reinterpret_cast<const uint32_t*>(0x593870);
            break;
        default:
            name = reinterpret_cast<const char*>(which);
            e = reinterpret_cast<const uint32_t*>(which);
            break;
    }
    strncpy_crt(reinterpret_cast<char*>(pl + 0xd8), name, 0x40);
    for (int idx = 0; idx < 0x39; ++idx, e += 3) {
        at(pl, 0x164 + idx * 4) = 0;
        if (e[0] == 0) continue;
        uint8_t* const u = static_cast<uint8_t*>(unit_new_4aef70());
        at(pl, 0x164 + idx * 4) = reinterpret_cast<int>(u);
        at(u, 0x40) = idx;
        strncpy64_4aef50(reinterpret_cast<char*>(u), reinterpret_cast<const char*>(e[0]));
        at<uint32_t>(u, 0x84) = e[2];
        at<uint32_t>(u, 0x54) = e[1];
        if (u == nullptr) continue;
        const int mode = at(table_592488_entry(static_cast<int>(e[2])), 4) == 1 ? 0x7b : 0x7a;
        unit_slot_assign_4aeec0(reinterpret_cast<int>(pl), u, mode);
        block_5c_copy_scaled_4b04e0(u, 1);
        table_level_reset_4ae7b0(u);
    }
    const int lead = best_slot_le6_4affd0(pl);
    strncpy_crt(reinterpret_cast<char*>(pl + 0x50), reinterpret_cast<const char*>(lead), 0x40);
    strncpy_crt(reinterpret_cast<char*>(pl + 0x90), str_at(0x56d4c0), 0x40);
    at(pl, 0xd4) = at(lead, 0x84);
    at(pl, 0xd0) = 9;
    if (which == 1 || which == 3) {
        const int a = global_5b7b3c_get() + 0x73c8;
        const int b = global_5b7b3c_get() + 0x65c4;
        const int c = global_5b7b3c_get() + 0x6798;
        for (int i = 0; i < 5; ++i) row_slot_set_4b1180(at(pl, 0x1f4 + i * 4), a, 0);
        row_slot_set_4b1180(at(pl, 0x208), c, 0);
        for (int i = 0; i < 5; ++i) row_slot_set_4b1180(at(pl, 0x20c + i * 4), b, 0);
        row_slot_set_4b1180(at(pl, 0x220), c, 0);
    }
    return pl;
}
RE_HOOK(0x4af160, platoon_new_preset_4af160, "51 53 55 56 57 e8 56 fc ff ff");

// ---- Welle 16, Paket w16_4 (Adressen 0x4axxxx): Spurpunkte altern lassen, Schaden zufügen
// ----------------------------------
namespace {
const float& g_float_55c33c = re::global<const float>(0x55c33c);
const float& const_55c34c = re::global<const float>(0x55c34c);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c360 = re::global<const float>(0x55c360);
const float& g_const_55c4cc = re::global<const float>(0x55c4cc);
const float& const_55c514 = re::global<const float>(0x55c514);
// Tabellen aus units/ST_WeaponMods.txt (Lader 0x495d00): 48 Zeilen zu 51 Faktoren, Zeile je Typ der Quelle,
// Spalte je Typ des Ziels.
const float& g_weapon_mods_5cb020 = re::global<const float>(0x5cb020);
const int& g_weapon_mod_col_5cd660 = re::global<const int>(0x5cd660);
const int& g_weapon_mod_row_5cd9c0 = re::global<const int>(0x5cd9c0);
auto* const send_1314_4a4300 = re::orig<int __cdecl(void*)>(0x4a4300);
auto* const field260_of_dispatch_122_49ab20 = re::orig<int __cdecl()>(0x49ab20);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);

// __ftol (0x54dd50): abschneiden über 64 Bit, Ergebnis das untere Wort.
uint32_t trunc_ftol(float f) {
    return static_cast<uint32_t>(static_cast<int64_t>(f));
}
}  // namespace

// Spurpunkte (Liste p+0x18, Zeit +0x20) um dt altern lassen (Uhr +0x3c, +0x9c). Bei Lebensdauer +0x44 != 0: ohne Bit
// 0x40 in +0xd8 zu alte Punkte (Alter - +0x38 > +0x44) in die freie Liste +0x24 (0x4a4350); mit Bit 0x40 Punkte älter
// als +0x44 + 0x55c33c entfernen, sonst Anteil f = (Alter - +0x48) / (+0x44 - +0x48) (bei Abstand zum ersten Punkt
// unter 0x55c34c mindestens 1 - Abstand * 0x55c514), auf 1 begrenzt, und bei f > 0 Farbe +0x2c = gepackt (+0x54..+0x60
// + f * +0x64..+0x70, Alpha >= 0). Liste leer: 0x4a4300. Mit Bit 0x200 alle 0x55c360 Sekunden (+0x98) einen Punkt
// erzeugen (0x4a4770 bzw. 0x4a46f0), sonst bei Bit 1 in +0xd4 und Uhr über +0x40 + +0x38: 0x4a4300. Zweck aus dem
// Rechenmuster geschlossen. EAX beim RET ist meist das FPU-Statuswort, darum void.
// FUNCTION: STTA 0x4a4370
void __cdecl trail_points_update_4a4370(uint8_t* p, float dt) {
    at<float>(p, 0x3c) = dt + at<float>(p, 0x3c);
    at<float>(p, 0x9c) = dt + at<float>(p, 0x9c);
    void* const pts = p + 0x18;
    const float life = at<float>(p, 0x44);
    // FCOMP + TEST AH,0x40: gleich oder ungeordnet überspringt.
    if (life < g_volume_min || life > g_volume_min) {
        void* it = list_first(pts);
        if (at<uint8_t>(p, 0xd8) & 0x40) {
            while (it) {
                const float age = at<float>(p, 0x3c) - at<float>(it, 0x20);
                if (age > at<float>(p, 0x44) + g_float_55c33c) {
                    list_move_front_14_4a4350(at<void*>(p, 0x24), it);
                    it = list_first(pts);
                    continue;
                }
                float f = (age - at<float>(p, 0x48)) / (at<float>(p, 0x44) - at<float>(p, 0x48));
                const float gap = at<float>(at<void*>(p, 0x20), 0x20) - at<float>(it, 0x20);
                if (!(gap >= const_55c34c)) {
                    if (f > g_volume_min) {
                        const float h = g_float_one - gap * const_55c514;
                        if (h > f) f = h;
                    } else {
                        f = g_float_one - gap * const_55c514;
                    }
                }
                bool draw = true;
                if (f > g_float_one) {
                    f = g_float_one;
                } else if (!(f > g_volume_min)) {
                    draw = false;
                }
                if (draw) {
                    const float c0 = f * at<float>(p, 0x6c) + at<float>(p, 0x5c);
                    const float c1 = f * at<float>(p, 0x68) + at<float>(p, 0x58);
                    const float c2 = f * at<float>(p, 0x64) + at<float>(p, 0x54);
                    float c3 = f * at<float>(p, 0x70) + at<float>(p, 0x60);
                    if (!(c3 >= g_volume_min)) c3 = g_volume_min;
                    uint32_t v = trunc_ftol(c3) << 8;
                    v = (v | trunc_ftol(c2)) << 8;
                    v = (v | trunc_ftol(c1)) << 8;
                    v |= trunc_ftol(c0);
                    at<uint32_t>(it, 0x2c) = v;
                }
                it = list_next(pts, it);
            }
        } else {
            while (it && (at<float>(p, 0x3c) - at<float>(it, 0x20)) - at<float>(p, 0x38) > at<float>(p, 0x44)) {
                list_move_front_14_4a4350(at<void*>(p, 0x24), it);
                it = list_first(pts);
            }
        }
        if (!list_first(pts)) {
            send_1314_4a4300(p);
            return;
        }
    }
    if (at<uint32_t>(p, 0xd8) & 0x200) {
        const float acc = dt + at<float>(p, 0x98);
        at<float>(p, 0x98) = acc;
        if (!(acc > g_float_55c360)) return;
        do {
            at<float>(p, 0x98) = at<float>(p, 0x98) - g_float_55c360;
            if (at<void*>(p, 0xa0)) {
                if (!obj_pos_dir_add_pair_4a4770(p)) {
                    send_msg2_530c50(at<void*>(p, 0xa0));
                    at<void*>(p, 0xa0) = nullptr;
                }
            } else if (!(at<uint32_t>(p, 0xd4) & 2)) {
                float d[3] = {0.0f, 0.0f, 0.0f};
                uint8_t* const o = at<uint8_t*>(p, 0x20);
                if (o) {
                    d[0] = at<float>(p, 0xa4) - at<float>(o, 8);
                    d[1] = at<float>(p, 0xa8) - at<float>(o, 0xc);
                    d[2] = at<float>(p, 0xac) - at<float>(o, 0x10);
                }
                node_add_pos_pair_4a46f0(p, reinterpret_cast<const int*>(p + 0xa4), reinterpret_cast<const int*>(d));
                at<uint32_t>(p, 0xd4) |= 2;
            } else if (at<uint32_t>(p, 0xd4) & 1) {
                void* const first = list_first(p + 0x18);
                if (!first) {
                    send_1314_4a4300(p);
                    return;
                }
                list_move_front_14_4a4350(at<void*>(p, 0x24), first);
            }
            if (at<float>(p, 0x3c) > g_float_55c344) {
                if (at<void*>(p, 0xa0)) {
                    send_msg2_530c50(at<void*>(p, 0xa0));
                    at<void*>(p, 0xa0) = nullptr;
                }
                at<uint32_t>(p, 0xd4) |= 2;
            }
        } while (at<float>(p, 0x98) > g_float_55c360);
        return;
    }
    if ((at<uint8_t>(p, 0xd4) & 1) && !(at<float>(p, 0x40) + at<float>(p, 0x38) >= at<float>(p, 0x3c)))
        send_1314_4a4300(p);
}
RE_HOOK(0x4a4370, trail_points_update_4a4370, "d9 44 24 08 83 ec 14 53 55 56");

// Schaden von src an dst ("[InflictDamage]"): nur wenn dst ein Ziel (+0xcc) hat, src Bit 0x88 trägt, dst nicht, und
// 0x21a an dst 0 liefert. Stärke = 0x55c4cc / src+0x88 * amount + 1 (amount auf +0x88 begrenzt, ohne +0x88 1), Faktor
// aus der Waffentabelle (Typen +0x1c, negativ: 1). Werte src+0x84 / +0x80 mal Faktor und Stärke, ohne Bit 0x100 durch
// +0x90 bzw. mal Framezeit; ohne Schutz (0x49ab00 +0x80 Bit 0x40/0x80 gegen dst Bit 0x10000/0x20000) über 0x4a5660 an
// dst. Ort pos (sonst dst+0x20), Richtung dir (sonst normiert von src+0x20), Normale up (sonst 0,0,1); Nachrichten
// 0x1c15/0x1c14/0x1c13 bei gemeinsamen Bits 0x800/0x1000/0x2000, Rückgabe die Nachricht 0x219 an dst. Name nach dem
// Repo (fn_4a5280 in text_44/45/46_w161).
// FUNCTION: STTA 0x4a5280
int __cdecl fn_4a5280(uint8_t* src, uint8_t* dst, float amount, const float* pos, const float* dir, const int* up) {
    if (!at<int>(dst, 0xcc)) return 0;
    if (!(at<uint8_t>(src, 0x18) & 0x88)) {
        bt_log(str_at(0x56bc90), at<int>(src, 0x1c));
        return 0;
    }
    if (at<uint8_t>(dst, 0x18) & 0x88) return 0;
    if (input_dispatch(at<int>(dst, 0xcc), 0x21a, 0, 0)) return 0;
    float scale;
    if (!(at<float>(src, 0x88) > g_volume_min)) {
        scale = 1.0f;
    } else {
        if (amount > at<float>(src, 0x88)) {
            bt_log(str_at(0x56bc34));
            amount = at<float>(src, 0x88);
        }
        scale = g_const_55c4cc / at<float>(src, 0x88) * amount + g_float_one;
    }
    // Stapelbild des Originals ab +0x10: Nachricht für 0x1c13..0x1c15 und daran anschließend der Satz für 0x219.
    struct {
        float pos[3];
        float dir[3];
        int up[3];
        uint8_t* target;
        float one;
        float six;
        float tenth;
        float val_a;
        float val_b;
        int flag400;
        float push[3];
        float at_pos[3];
        float at_dir[3];
        int type;
        uint32_t flags;
    } m;
    const int row = (&g_weapon_mod_row_5cd9c0)[at<int>(src, 0x1c)];
    const int col = (&g_weapon_mod_col_5cd660)[at<int>(dst, 0x1c)];
    const float mod = (row < 0 || col < 0) ? 1.0f : (&g_weapon_mods_5cb020)[row * 0x33 + col];
    m.val_a = mod * at<float>(src, 0x84) * scale;
    m.val_b = mod * at<float>(src, 0x80) * scale;
    if (!(at<uint32_t>(src, 0x18) & 0x100)) {
        if (at<float>(src, 0x90) > g_volume_min) {
            m.val_a = m.val_a / at<float>(src, 0x90);
            m.val_b = m.val_b / at<float>(src, 0x90);
        } else {
            m.val_a = frame_seconds_avg() * m.val_a;
            m.val_b = frame_seconds_avg() * m.val_b;
        }
    }
    if (!((at<uint8_t>(send_122_49ab00(), 0x80) & 0x40) && (at<uint32_t>(dst, 0x18) & 0x10000)) &&
        !((at<uint8_t>(send_122_49ab00(), 0x80) & 0x80) && (at<uint32_t>(dst, 0x18) & 0x20000))) {
        float_pair_step_4a5660(dst, &m.val_a, 0);
    }
    m.type = at<int>(src, 0x1c);
    if (pos) {
        for (int i = 0; i < 3; ++i) at<uint32_t>(m.at_pos, 4 * i) = at<uint32_t>(const_cast<float*>(pos), 4 * i);
    } else {
        for (int i = 0; i < 3; ++i) at<uint32_t>(m.at_pos, 4 * i) = at<uint32_t>(dst, 0x20 + 4 * i);
    }
    if (dir) {
        for (int i = 0; i < 3; ++i) at<uint32_t>(m.at_dir, 4 * i) = at<uint32_t>(const_cast<float*>(dir), 4 * i);
    } else {
        m.at_dir[0] = m.at_pos[0] - at<float>(src, 0x20);
        m.at_dir[1] = m.at_pos[1] - at<float>(src, 0x24);
        m.at_dir[2] = m.at_pos[2] - at<float>(src, 0x28);
        vec3_normalize_53ca50(m.at_dir);
    }
    for (int i = 0; i < 3; ++i) {
        at<uint32_t>(m.pos, 4 * i) = at<uint32_t>(m.at_pos, 4 * i);
        at<uint32_t>(m.dir, 4 * i) = at<uint32_t>(m.at_dir, 4 * i);
    }
    if (up) {
        for (int i = 0; i < 3; ++i) m.up[i] = up[i];
    } else {
        m.up[0] = 0;
        m.up[1] = 0;
        m.up[2] = 0x3f800000;
    }
    const float k = scale * at<float>(src, 0x94);
    m.six = 6.0f;    // 0x40c00000
    m.tenth = 0.1f;  // 0x3dcccccd
    m.flag400 = 0;
    m.push[0] = k * m.at_dir[0];
    m.push[1] = k * m.at_dir[1];
    m.push[2] = k * m.at_dir[2];
    if ((at<uint32_t>(src, 0x18) & 0x400) && (at<uint32_t>(dst, 0x18) & 0x400)) m.flag400 = 1;
    m.target = dst;
    m.one = 1.0f;
    const int msg_ptr = reinterpret_cast<int>(&m);
    const int dst_a4 = reinterpret_cast<int>(dst + 0xa4);
    if ((at<uint32_t>(src, 0x18) & 0x800) && (at<uint32_t>(dst, 0x18) & 0x800)) {
        input_dispatch(field260_of_dispatch_122_49ab20(), 0x1c15, msg_ptr, dst_a4);
    }
    if ((at<uint32_t>(src, 0x18) & 0x1000) && (at<uint32_t>(dst, 0x18) & 0x1000)) {
        input_dispatch(field260_of_dispatch_122_49ab20(), 0x1c14, msg_ptr, dst_a4);
    }
    if ((at<uint32_t>(src, 0x18) & 0x2000) && (at<uint32_t>(dst, 0x18) & 0x2000)) {
        input_dispatch(field260_of_dispatch_122_49ab20(), 0x1c13, msg_ptr, dst_a4);
    }
    m.flags = at<uint32_t>(src, 0x18);
    return input_dispatch(at<int>(dst, 0xcc), 0x219, at<int>(src, 0x10), reinterpret_cast<int>(&m.val_a));
}
RE_HOOK(0x4a5280, fn_4a5280, "83 ec 74 56 57 8b bc 24 84 00 00 00");

// ---- Welle 17, Paket w17_3 (Adressen 0x4axxxx): Platoon-Datei schreiben
// ---------------------------------------------------
namespace {
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_fprintf = re::orig<int __cdecl(void*, const char*, ...)>(0x54e502);
auto* const crt_time = re::orig<int __cdecl(int*)>(0x54d80d);
auto* const crt_ctime_54d7f4 = re::orig<char* __cdecl(const int*)>(0x54d7f4);
auto* const guid_to_string_403970 = re::orig<char* __cdecl(void*)>(0x403970);
auto* const file_append_checksum = re::orig<int32_t __cdecl(const char*)>(0x403470);
auto* const unit_type_entry = re::orig<char** __cdecl(int)>(0x49b770);

void copy_bytes(char* dst, uint32_t src, int n) {
    for (int k = 0; k < n; ++k) dst[k] = reinterpret_cast<const char*>(src)[k];
}
}  // namespace

// Platoon in die Datei path schreiben (Modus 0x56dc60): leere Namen pl+0x10/+0x50/+0x90 melden und durch die Vorgaben
// 0x56d474, 0x56d7b4, 0x56d460 ersetzen; Kopf mit Zeit (ctime), [GUID] aus 0x55c830, [Platoon] mit Namen, +0xd4, +0xd0,
// Level +0xd8 und +0x158. Dann 57 Einheiten aus pl+0x164: leer, Bit 2 von +0x44 oder ohne Namen nur "Unit%d=", sonst
// +0x44 auf 0x21a maskieren, bei den Plätzen 54 bis 56 ohne +0x48 diesen aus 0x4aeab0 + 0x74 setzen, Typnamen der
// sieben Kennungen (0x49b770, -1 ergibt 0x56da1c, Prüfungen gegen 0x56da1c wie im Original) und alle Werte schreiben.
// [UPGRADES] mit allen Typen, deren Eintrag in pl+0x248 1 ist, [END], schließen, Prüfsumme anhängen (0x403470) und
// melden; Rückgabe das Ergebnis der Meldung.
// FUNCTION: STTA 0x4afa00
int __cdecl fn_4afa00(int pl, void* path_v) {
    const char* const path = static_cast<const char*>(path_v);
    void* const f = crt_fopen(path, str_at(0x56dc60));
    if (!f) reinterpret_cast<void(__cdecl*)(const char*, ...)>(bt_fatal)(str_at(0x56dc2c), path);
    char* const save = reinterpret_cast<char*>(pl + 0x10);
    if (!save[0]) {
        bt_fatal(str_at(0x56dc14));
        copy_bytes(save, 0x56d474, 7);
    }
    char* const lt = reinterpret_cast<char*>(pl + 0x50);
    if (!lt[0]) {
        bt_fatal(str_at(0x56dbf4));
        copy_bytes(lt, 0x56d7b4, 7);
    }
    char* const plat = reinterpret_cast<char*>(pl + 0x90);
    if (!plat[0]) {
        bt_fatal(str_at(0x56dbd8));
        copy_bytes(plat, 0x56d460, 9);
    }
    int now;
    crt_time(&now);
    crt_fprintf(f, str_at(0x56dbd0));
    crt_fprintf(f, str_at(0x56db6c));
    crt_fprintf(f, str_at(0x56db44));
    crt_fprintf(f, str_at(0x56db24), crt_ctime_54d7f4(&now));
    crt_fprintf(f, str_at(0x56dac0));
    crt_fprintf(f, str_at(0x56dab4), save);
    crt_fprintf(f, str_at(0x56daac));
    crt_fprintf(f, str_at(0x56daa0), guid_to_string_403970(reinterpret_cast<void*>(0x55c830)));
    crt_fprintf(f, str_at(0x56da94));
    crt_fprintf(f, str_at(0x56da84), lt);
    crt_fprintf(f, str_at(0x56da70), plat);
    crt_fprintf(f, str_at(0x56da64), at<int>(pl, 0xd4));
    crt_fprintf(f, str_at(0x56da54), at<int>(pl, 0xd0));
    crt_fprintf(f, str_at(0x56da40), reinterpret_cast<char*>(pl + 0xd8));
    crt_fprintf(f, str_at(0x56da38), at<int>(pl, 0x158));

    const char* const none = str_at(0x56da1c);
    for (int i = 0; i < 0x39; ++i) {
        uint8_t* const u = at<uint8_t*>(pl, 0x164 + 4 * i);
        if (!u || (at<uint8_t>(u, 0x44) & 4) || !u[0]) {
            crt_fprintf(f, str_at(0x56d968), i);
            continue;
        }
        if (!u[0]) bt_fatal(str_at(0x56da24));  // im Original nach derselben Prüfung, nie erreicht
        at<uint32_t>(u, 0x44) &= 0x21a;
        if (i >= 0x36 && i <= 0x38 && at<int>(u, 0x48) == -1) {
            at<int>(u, 0x48) = table_592488_field4_of_84_4aeab0(reinterpret_cast<int>(u)) + 0x74;
        }
        auto type_name = [&](int off) { return at<int>(u, off) != -1 ? *unit_type_entry(at<int>(u, off)) : none; };
        const char* const n48 = type_name(0x48);
        const char* const n4c = type_name(0x4c);
        const char* const n50 = type_name(0x50);
        const char* const n88 = type_name(0x88);
        const char* const n8c = type_name(0x8c);
        const char* const n90 = type_name(0x90);
        const char* const n94 = type_name(0x94);
        if (strcmpi_crt(n48, none) == 0 && strcmpi_crt(n4c, none) == 0 && strcmpi_crt(n50, none) == 0)
            bt_fatal(str_at(0x56d9f4));
        if (strcmpi_crt(n48, none) == 0) bt_fatal(str_at(0x56d9d8));
        crt_fprintf(f, str_at(0x56d974), i, reinterpret_cast<const char*>(u), at<uint32_t>(u, 0x44),
                    static_cast<double>(at<float>(u, 0x5c)), static_cast<double>(at<float>(u, 0x60)),
                    static_cast<double>(at<float>(u, 0x64)), static_cast<double>(at<float>(u, 0x68)),
                    static_cast<double>(at<float>(u, 0x6c)), static_cast<double>(at<float>(u, 0x70)),
                    static_cast<double>(at<float>(u, 0x74)), at<int>(u, 0x54), at<int>(u, 0x78), at<int>(u, 0x7c),
                    at<int>(u, 0x80), at<int>(u, 0x84), n48, n4c, n50, n88, n8c, n90, n94, at<int>(u, 0x98),
                    at<int>(u, 0x9c), at<int>(u, 0xa0), at<int>(u, 0xa4), at<int>(u, 0xa8), at<int>(u, 0xac),
                    at<int>(u, 0xb0), at<int>(u, 0xb4));
    }

    crt_fprintf(f, str_at(0x56d95c));
    int n = 0;
    for (int k = 0; k < 0xd6; ++k) {
        if (at<int>(pl, 0x248 + 4 * k) == 1) {
            const int idx = n++;
            crt_fprintf(f, str_at(0x56d950), idx, *unit_type_entry(k));
        }
    }
    crt_fprintf(f, str_at(0x56d948));
    crt_fclose(f);
    return bt_log(str_at(0x56d910), path, file_append_checksum(path));
}
RE_HOOK(0x4afa00, fn_4afa00, "55 8b ec 83 e4 f8 83 ec 24");

// ---- Welle 18, Paket 2: große Funktionen als naked asm 1:1 (Bytes gegen die Exe geprüft) ----
namespace {
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const dispatch_f15_493a60 = re::orig<int __cdecl()>(0x493a60);
auto* const counter_below_field_9c_4f22a0 = re::orig<int __cdecl()>(0x4f22a0);
auto* const quad_submit_rect_53a780 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53a780);
auto* const list_find_5b7ed8_496e00 = re::orig<void* __cdecl(int)>(0x496e00);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const crt_snprintf_54dcfe = re::orig<int __cdecl(char*, int, const char*, ...)>(0x54dcfe);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const unit_type_index_by_name_49b890 = re::orig<int __cdecl(const char*)>(0x49b890);
}  // namespace

// Sechs Dreiecke um pos, Kantenlängen aus obj+0x34 mal den Konstanten 0x55c3a8, 0x55c354, 0x55c3b0 und 0x55c3ac entlang
// v3, v4, v5. Je Fläche (5 Normalen: v4, -v4, Summen und Differenzen der Achsen) Licht über das Skalarprodukt mit
// 0x5b76f8..0x5b7700 (nach vec3_normalize_53ca50): > 0x55c324 behält die Farbe obj+0xbc, sonst (auch NaN) Mischung der
// Bytes von obj+0xbc und obj+0xc4 mit dem negierten Wert (höchstens 0x55c30c), je __ftol. Vorderseiten
// (Kreuzprodukt-Test > 0x55c324) gehen über die Gerätetabelle 0x5b7678 (+0xd4) an 0x5b78f0, 3 Ecken, Rückseiten nicht.
// Zwei Sprungtabellen (0x4a3048, 5 Fälle; 0x4a305c, 6 Fälle) als cmp/je-Ketten, Ziele gegen die Tabellenbytes geprüft.
// x87 1:1.
// FUNCTION: STTA 0x4a28f0
__declspec(naked) void __cdecl draw_shaded_tris6_4a28f0(void* /*obj*/, const float* /*pos*/, const float* /*v3*/,
                                                        const float* /*v4*/, const float* /*v5*/) {
    __asm {
        sub esp, 0x158
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x168]
        xor ebp, ebp
        push edi
        mov eax, dword ptr [esi + 0xbc]
        mov dword ptr [esp + 0x14], ebp
        mov ecx, eax
        mov edx, eax
        and ecx, 0xff
        mov dword ptr [esp + 0x54], ebp
        mov dword ptr [esp + 0x10], ecx
        mov ecx, eax
        fild qword ptr [esp + 0x10]
        shr edx, 0x8
        and edx, 0xff
        mov dword ptr [esp + 0x14], ebp
        fstp dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x5c], ebp
        fild qword ptr [esp + 0x10]
        shr ecx, 0x10
        and ecx, 0xff
        mov dword ptr [esp + 0x14], ebp
        fstp dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x4c], ebp
        fild qword ptr [esp + 0x10]
        shr eax, 0x18
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esi + 0xc4]
        fstp dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x14], ebp
        mov edx, eax
        fild qword ptr [esp + 0x10]
        and edx, 0xff
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x10], edx
        mov ecx, eax
        fstp dword ptr [esp + 0x68]
        fild qword ptr [esp + 0x10]
        shr ecx, 0x8
        and ecx, 0xff
        mov edx, eax
        fstp dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x50], ecx
        push 0x5d0760
        fild qword ptr [esp + 0x54]
        shr edx, 0x10
        and edx, 0xff
        mov dword ptr [esp + 0x154], ebp
        fstp dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x5c], edx
        mov dword ptr [esp + 0x158], ebp
        fild qword ptr [esp + 0x5c]
        shr eax, 0x18
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x15c], 0xbf800000
        fstp dword ptr [esp + 0x5c]
        fild qword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x4c]
        call dword ptr [stack_top_53c8f0]
        lea ecx, [esp + 0x160]
        lea edx, [esp + 0x154]
        push ecx
        push edx
        push eax
        call dword ptr [matrix_transform_vec3_53c7d0]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c3a8]
        mov ecx, dword ptr [esp + 0x184]
        add esp, 0x10
        fld st(0)
        fmul dword ptr [ecx]
        fstp dword ptr [esp + 0x3c]
        fld st(0)
        fmul dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x40]
        fmul dword ptr [ecx + 0x8]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c354]
        mov edi, dword ptr [esp + 0x178]
        mov eax, dword ptr [esp + 0x17c]
        fld st(0)
        fmul dword ptr [edi]
        fstp dword ptr [esp + 0x18]
        fld st(0)
        fmul dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x1c]
        fmul dword ptr [edi + 0x8]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c3b0]
        fld st(0)
        fmul dword ptr [eax]
        fstp dword ptr [esp + 0x30]
        fld st(0)
        fmul dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x34]
        fmul dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x170]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x7c]
        fld st(0)
        fadd st, st(2)
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x40]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x98]
        fld st(1)
        fsubrp st(1), st
        fld dword ptr [esp + 0x78]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x7c]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x94]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0x94]
        fld dword ptr [esp + 0x98]
        fadd dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0x98]
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0x9c]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c3ac]
        fld st(0)
        fmul dword ptr [ecx]
        fstp dword ptr [esp + 0x18]
        xor ebx, ebx
        fld st(0)
        fmul dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x1c]
        fmul dword ptr [ecx + 0x8]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [eax + 0x4]
        mov ecx, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0xcc], ecx
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [eax + 0x8]
        mov edx, dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0xd0], edx
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0xb0]
        fadd dword ptr [esp + 0x30]
        mov ecx, dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0xd4], ecx
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0xb8]
        fadd dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0xcc]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0xcc]
        fld dword ptr [esp + 0xd0]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0xd0]
        fld dword ptr [esp + 0xd4]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xd4]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c3ac]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c3ac]
        fstp dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c3ac]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0xe8]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0xec]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0xf0]
    L_4a2c4b:
        cmp ebx, 0x4
        ja L_4a2cf8
        cmp ebx, 0
        je L_4a2c5b
        cmp ebx, 1
        je L_4a2c76
        cmp ebx, 2
        je L_4a2c92
        cmp ebx, 3
        je L_4a2cb8
        jmp L_4a2cde  // Sprungtabelle 0x4a3048 (5 Einträge)
    L_4a2c5b:
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x24], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x28], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x2c], edx
        jmp L_4a2d0e
    L_4a2c76:
        fld dword ptr [edi]
        fchs
        fstp dword ptr [esp + 0x24]
        fld dword ptr [edi + 0x4]
        fchs
        fstp dword ptr [esp + 0x28]
        fld dword ptr [edi + 0x8]
        fchs
        fstp dword ptr [esp + 0x2c]
        jmp L_4a2d0e
    L_4a2c92:
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x2c]
        jmp L_4a2d0e
    L_4a2cb8:
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x2c]
        jmp L_4a2d0e
    L_4a2cde:
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x40]
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x24], eax
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x2c], edx
        jmp L_4a2d0e
    L_4a2cf8:
        mov eax, edi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x24], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x28], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], eax
    L_4a2d0e:
        lea ecx, [esp + 0x24]
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        fstp st(0)
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x5b7700]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x5b76fc]
        add esp, 0x4
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x5b76f8]
        faddp st(1), st
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a2d66
        mov eax, dword ptr [esi + 0xbc]
        lea edx, [ebx*8 + 0x0]
        sub edx, ebx
        fstp st(0)
        mov dword ptr [esp + edx*4 + 0x74], eax
        jmp L_4a2def
    L_4a2d66:
        fchs
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4a2d7d
        fstp st(0)
        fld dword ptr ds:[0x55c30c]
    L_4a2d7d:
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fld st(0)
        fmul dword ptr [esp + 0x68]
        fld st(2)
        fmul dword ptr [esp + 0x48]
        faddp st(1), st
        call dword ptr [__ftol]
        fld st(0)
        fmul dword ptr [esp + 0x64]
        fld st(2)
        fmul dword ptr [esp + 0x58]
        mov ebp, eax
        shl ebp, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        fld st(0)
        fmul dword ptr [esp + 0x60]
        fld st(2)
        fmul dword ptr [esp + 0x50]
        or ebp, eax
        shl ebp, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        fmul dword ptr [esp + 0x6c]
        fxch st(1)
        fmul dword ptr [esp + 0x10]
        or ebp, eax
        shl ebp, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        lea ecx, [ebx*8 + 0x0]
        or ebp, eax
        sub ecx, ebx
        mov dword ptr [esp + ecx*4 + 0x74], ebp
        xor ebp, ebp
    L_4a2def:
        inc ebx
        cmp ebx, 0x5
        jb L_4a2c4b
        xor ebx, ebx
    L_4a2dfb:
        cmp ebx, 0x5
        ja L_4a2f4a
        cmp ebx, 0
        je L_4a2e0b
        cmp ebx, 1
        je L_4a2e2e
        cmp ebx, 2
        je L_4a2e66
        cmp ebx, 3
        je L_4a2e9e
        cmp ebx, 4
        je L_4a2ed3
        jmp L_4a2f0b  // Sprungtabelle 0x4a305c (6 Einträge)
    L_4a2e0b:
        mov ecx, 0x7
        lea esi, [esp + 0x70]
        lea edi, [esp + 0xfc]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x8c]
        jmp L_4a2f2c
    L_4a2e2e:
        mov ecx, 0x7
        lea esi, [esp + 0x70]
        lea edi, [esp + 0xfc]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xc4]
        lea edi, [esp + 0x118]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x8c]
        jmp L_4a2f41
    L_4a2e66:
        mov ecx, 0x7
        lea esi, [esp + 0x70]
        lea edi, [esp + 0xfc]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xa8]
        lea edi, [esp + 0x118]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xe0]
        jmp L_4a2f41
    L_4a2e9e:
        mov ecx, 0x7
        lea esi, [esp + 0x70]
        lea edi, [esp + 0xfc]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xe0]
        lea edi, [esp + 0x118]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xc4]
        jmp L_4a2f41
    L_4a2ed3:
        mov ecx, 0x7
        lea esi, [esp + 0x8c]
        lea edi, [esp + 0xfc]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xc4]
        lea edi, [esp + 0x118]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xe0]
        jmp L_4a2f41
    L_4a2f0b:
        mov ecx, 0x7
        lea esi, [esp + 0x8c]
        lea edi, [esp + 0xfc]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xe0]
    L_4a2f2c:
        lea edi, [esp + 0x118]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xa8]
    L_4a2f41:
        lea edi, [esp + 0x134]
        rep movsd
    L_4a2f4a:
        fld dword ptr [esp + 0x120]
        fsub dword ptr [esp + 0x104]
        fld dword ptr [esp + 0x124]
        fsub dword ptr [esp + 0x108]
        fld dword ptr [esp + 0x128]
        fsub dword ptr [esp + 0x10c]
        fld dword ptr [esp + 0x13c]
        fsub dword ptr [esp + 0x104]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x140]
        fsub dword ptr [esp + 0x108]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x144]
        fsub dword ptr [esp + 0x10c]
        fld st(0)
        fmul st, st(3)
        fld dword ptr [esp + 0x1c]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x18]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x34]
        fstp st(0)
        fld dword ptr [esp + 0x1c]
        fmulp st(2), st
        fld dword ptr [esp + 0x18]
        fmul st, st(1)
        fsubp st(2), st
        fstp st(0)
        fmul dword ptr [esp + 0x10c]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x108]
        faddp st(1), st
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x104]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a3033
        mov ecx, dword ptr ds:[0x5b78f0]
        lea edx, [esp + 0x15c]
        push -1
        push edx
        mov edx, dword ptr ds:[0x5b7678]
        push ebp
        push 0x1
        lea eax, [esp + 0x10c]
        push 0x3
        push eax
        push ecx
        call dword ptr [edx + 0xd4]
        add esp, 0x1c
    L_4a3033:
        inc ebx
        cmp ebx, 0x6
        jb L_4a2dfb
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x158
        ret
    }
}
RE_HOOK(0x4a28f0, draw_shaded_tris6_4a28f0, "81 ec 58 01 00 00 53 55 56");

// Wie draw_shaded_tris6_4a28f0 mit sieben Dreiecken (Konstanten 0x55c3a8, 0x55c778, 0x55c340, Faktor 2 aus obj+0x34)
// und den Farben obj+0xb8 (Licht > 0) bzw. der Mischung der Gleitkommafarben obj+0x54..0x80. Am Ende drei Ecken zu je
// 0x1c Byte nach out_verts. Sprungtabellen 0x4a3748 und 0x4a3764 (je 7 Fälle) als cmp/je-Ketten, Ziele gegen die
// Tabellenbytes geprüft. x87 1:1.
// FUNCTION: STTA 0x4a3080
__declspec(naked) void __cdecl draw_shaded_tris7_4a3080(void* /*obj*/, void* /*out_verts*/, const float* /*pos*/,
                                                        const float* /*v4*/, const float* /*v5*/, const float* /*v6*/) {
    __asm {
        sub esp, 0x164
        push ebx
        push ebp
        push esi
        push edi
        push 0x5d0760
        mov dword ptr [esp + 0xb8], 0x0
        mov dword ptr [esp + 0xbc], 0x0
        mov dword ptr [esp + 0xc0], 0xbf800000
        call dword ptr [stack_top_53c8f0]
        lea ecx, [esp + 0x16c]
        lea edx, [esp + 0xb8]
        push ecx
        push edx
        push eax
        call dword ptr [matrix_transform_vec3_53c7d0]
        mov esi, dword ptr [esp + 0x188]
        mov edi, dword ptr [esp + 0x194]
        mov ecx, dword ptr [esp + 0x198]
        mov ebx, dword ptr [esp + 0x19c]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c3a8]
        add esp, 0x10
        fld st(0)
        fmul dword ptr [edi]
        fstp dword ptr [esp + 0x50]
        fld st(0)
        fmul dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x54]
        fmul dword ptr [edi + 0x8]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c778]
        fld st(0)
        fmul dword ptr [edi]
        fstp dword ptr [esp + 0x10]
        fld st(0)
        fmul dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x14]
        fmul dword ptr [edi + 0x8]
        fld dword ptr [esi + 0x34]
        fmul dword ptr [ecx]
        fld dword ptr [esi + 0x34]
        fmul dword ptr [ecx + 0x4]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esi + 0x34]
        fmul dword ptr [ecx + 0x8]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esi + 0x34]
        fmul dword ptr ds:[0x55c340]
        fld st(0)
        fmul dword ptr [ebx]
        fstp dword ptr [esp + 0x34]
        fld st(0)
        fmul dword ptr [ebx + 0x4]
        fstp dword ptr [esp + 0x38]
        fmul dword ptr [ebx + 0x8]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 0x34]
        fadd st(0), st
        fld st(0)
        fmul dword ptr [ebx]
        fstp dword ptr [esp + 0x44]
        fld st(0)
        fmul dword ptr [ebx + 0x4]
        fstp dword ptr [esp + 0x48]
        fmul dword ptr [ebx + 0x8]
        mov eax, dword ptr [esp + 0x180]
        fstp dword ptr [esp + 0x4c]
        fld st(0)
        fadd dword ptr [eax]
        fstp dword ptr [esp + 0xc8]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x4]
        fstp dword ptr [esp + 0xcc]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [esp + 0xd0]
        fld dword ptr [eax]
        fsub st, st(1)
        fstp dword ptr [esp + 0x1c]
        fstp st(0)
        fld dword ptr [eax + 0x4]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x8]
        fsub dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0xe4]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0xe8]
        fld dword ptr [esp + 0x24]
        fadd st, st(1)
        fstp dword ptr [esp + 0xec]
        fstp st(0)
        fld dword ptr [esp + 0xe4]
        fadd dword ptr [esp + 0x50]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0xe8]
        fadd dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x14]
        fadd dword ptr [esp + 0xec]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x11c]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x120]
        fld dword ptr [esp + 0x4c]
        fadd st, st(1)
        fstp dword ptr [esp + 0x124]
        fld dword ptr [esp + 0x10]
        fsub dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x100]
        fld dword ptr [esp + 0x14]
        fsub dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x104]
        fsub dword ptr [esp + 0x4c]
        fstp dword ptr [esp + 0x108]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x154]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x158]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x3c]
        xor ebp, ebp
        mov dword ptr [esp + 0x40], ebp
        fstp dword ptr [esp + 0x15c]
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x138]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x13c]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x140]
        jmp L_4a32d8
    L_4a32d1:
        mov ecx, dword ptr [esp + 0x188]
    L_4a32d8:
        cmp ebp, 0x6
        ja L_4a33b4
        cmp ebp, 0
        je L_4a33b4
        cmp ebp, 1
        je L_4a32e8
        cmp ebp, 2
        je L_4a3307
        cmp ebp, 3
        je L_4a3339
        cmp ebp, 4
        je L_4a3368
        cmp ebp, 5
        je L_4a3380
        jmp L_4a339c  // Sprungtabelle 0x4a3748 (7 Einträge)
    L_4a32e8:
        fld dword ptr [edi]
        fchs
        fstp dword ptr [esp + 0x10]
        fld dword ptr [edi + 0x4]
        fchs
        fstp dword ptr [esp + 0x14]
        fld dword ptr [edi + 0x8]
        fchs
        fstp dword ptr [esp + 0x18]
        jmp L_4a33c8
    L_4a3307:
        fld dword ptr [esp + 0x100]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x104]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x108]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x18]
        jmp L_4a33c8
    L_4a3339:
        fld dword ptr [esp + 0x11c]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x120]
        fsub dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x124]
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x18]
        jmp L_4a33c8
    L_4a3368:
        mov ecx, ebx
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x10], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x14], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x18], ecx
        jmp L_4a33c8
    L_4a3380:
        fld dword ptr [ebx]
        fchs
        fstp dword ptr [esp + 0x10]
        fld dword ptr [ebx + 0x4]
        fchs
        fstp dword ptr [esp + 0x14]
        fld dword ptr [ebx + 0x8]
        fchs
        fstp dword ptr [esp + 0x18]
        jmp L_4a33c8
    L_4a339c:
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x10], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x18], edx
        jmp L_4a33c8
    L_4a33b4:
        mov eax, dword ptr [ecx]
        mov dword ptr [esp + 0x10], eax
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4a33c8:
        lea ecx, [esp + 0x10]
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        fstp st(0)
        fld dword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x5b7700]
        fld dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x5b76fc]
        add esp, 0x4
        faddp st(1), st
        fld dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x5b76f8]
        faddp st(1), st
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a3423
        mov eax, dword ptr [esi + 0xb8]
        lea edx, [ebp*8 + 0x0]
        sub edx, ebp
        fstp st(0)
        mov dword ptr [esp + edx*4 + 0xc4], eax
        jmp L_4a34ae
    L_4a3423:
        fchs
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4a343a
        fstp st(0)
        fld dword ptr ds:[0x55c30c]
    L_4a343a:
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fld st(0)
        fmul dword ptr [esi + 0x60]
        fld st(2)
        fmul dword ptr [esi + 0x80]
        faddp st(1), st
        call dword ptr [__ftol]
        fld st(0)
        fmul dword ptr [esi + 0x54]
        fld st(2)
        fmul dword ptr [esi + 0x74]
        mov ebp, eax
        shl ebp, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        fld st(0)
        fmul dword ptr [esi + 0x58]
        fld st(2)
        fmul dword ptr [esi + 0x78]
        or ebp, eax
        shl ebp, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        fmul dword ptr [esi + 0x5c]
        fxch st(1)
        fmul dword ptr [esi + 0x7c]
        or ebp, eax
        shl ebp, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        or ebp, eax
        mov edx, ebp
        mov ebp, dword ptr [esp + 0x40]
        lea ecx, [ebp*8 + 0x0]
        sub ecx, ebp
        mov dword ptr [esp + ecx*4 + 0xc4], edx
    L_4a34ae:
        inc ebp
        cmp ebp, 0x6
        mov dword ptr [esp + 0x40], ebp
        jb L_4a32d1
        xor ebx, ebx
    L_4a34be:
        cmp ebx, 0x6
        ja L_4a362d
        cmp ebx, 0
        je L_4a34ce
        cmp ebx, 1
        je L_4a3503
        cmp ebx, 2
        je L_4a3538
        cmp ebx, 3
        je L_4a355b
        cmp ebx, 4
        je L_4a3590
        cmp ebx, 5
        je L_4a35c2
        jmp L_4a35f4  // Sprungtabelle 0x4a3764 (7 Einträge)
    L_4a34ce:
        mov ecx, 0x7
        lea esi, [esp + 0xc0]
        lea edi, [esp + 0x60]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xf8]
        lea edi, [esp + 0x7c]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xdc]
        jmp L_4a3624
    L_4a3503:
        mov ecx, 0x7
        lea esi, [esp + 0xc0]
        lea edi, [esp + 0x60]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xdc]
        lea edi, [esp + 0x7c]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x114]
        jmp L_4a3624
    L_4a3538:
        mov ecx, 0x7
        lea esi, [esp + 0xc0]
        lea edi, [esp + 0x60]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x130]
        jmp L_4a3612
    L_4a355b:
        mov ecx, 0x7
        lea esi, [esp + 0xc0]
        lea edi, [esp + 0x60]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x114]
        lea edi, [esp + 0x7c]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x14c]
        jmp L_4a3624
    L_4a3590:
        mov ecx, 0x7
        lea esi, [esp + 0x14c]
        lea edi, [esp + 0x60]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x114]
        lea edi, [esp + 0x7c]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xdc]
        jmp L_4a3624
    L_4a35c2:
        mov ecx, 0x7
        lea esi, [esp + 0x14c]
        lea edi, [esp + 0x60]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xdc]
        lea edi, [esp + 0x7c]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0x130]
        jmp L_4a3624
    L_4a35f4:
        mov ecx, 0x7
        lea esi, [esp + 0x130]
        lea edi, [esp + 0x60]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xdc]
    L_4a3612:
        lea edi, [esp + 0x7c]
        rep movsd
        mov ecx, 0x7
        lea esi, [esp + 0xf8]
    L_4a3624:
        lea edi, [esp + 0x98]
        rep movsd
    L_4a362d:
        fld dword ptr [esp + 0x84]
        fsub dword ptr [esp + 0x68]
        fld dword ptr [esp + 0x88]
        fsub dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x70]
        fld dword ptr [esp + 0xa0]
        fsub dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0xa4]
        fsub dword ptr [esp + 0x6c]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0xa8]
        fsub dword ptr [esp + 0x70]
        fld st(0)
        fmul st, st(3)
        fld dword ptr [esp + 0x2c]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x50]
        fld dword ptr [esp + 0x28]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x54]
        fstp st(0)
        fld dword ptr [esp + 0x2c]
        fmulp st(2), st
        fld dword ptr [esp + 0x28]
        fmul st, st(1)
        fsubp st(2), st
        fstp st(0)
        fmul dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x6c]
        faddp st(1), st
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x68]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a36f8
        mov edx, dword ptr ds:[0x5b78f0]
        lea eax, [esp + 0x168]
        push -1
        push eax
        mov eax, dword ptr ds:[0x5b7678]
        push 0x0
        push 0x1
        lea ecx, [esp + 0x70]
        push 0x3
        push ecx
        push edx
        call dword ptr [eax + 0xd4]
        add esp, 0x1c
    L_4a36f8:
        inc ebx
        cmp ebx, 0x7
        jb L_4a34be
        mov eax, dword ptr [esp + 0x17c]
        mov ecx, 0x7
        lea esi, [esp + 0xc0]
        mov edi, eax
        rep movsd
        lea edi, [eax + 0x1c]
        mov ecx, 0x7
        lea esi, [esp + 0x130]
        rep movsd
        lea edi, [eax + 0x38]
        mov ecx, 0x7
        lea esi, [esp + 0x14c]
        rep movsd
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x164
        ret
    }
}
RE_HOOK(0x4a3080, draw_shaded_tris7_4a3080, "81 ec 64 01 00 00 53 55 56 57");

// Knopfleiste des Panels für die gewählte Einheit (slot_by_field40_from_24_4b03e0 über
// global_5b7e90_field_94_4f0290(panel+0x30)). Ohne Einheit: alle 17 Knöpfe ab panel+0x1d20 mit Rechtecken aus ihrem
// Ziel (+0x64, 3 x 13 Dword) zurücksetzen und ausblenden. Sonst Masken über slot_flags_collect_4acf70, 13 Hauptknöpfe
// aus panel+0x2804 (Fälle 5, 9, 10, 11 über Sprungtabelle 0x4abd60), bis zu 4 Zusatzknöpfe aus panel+0x2aa8 (Fälle 6,
// 7, 12, 13, 15 über 0x4abd7c), Flags in panel+0x1c, Ziele nach panel+0x2e1c..0x2e28, bt_fatal bei mehr als 13 bzw. 4
// Knöpfen, danach Auswahl panel+0x2e38 nach panel+0x2e44 nachführen. Sprungtabellen als cmp/je-Ketten, Ziele gegen die
// Tabellenbytes geprüft. 1:1 aus der Disassembly.
// FUNCTION: STTA 0x4ab6f0
__declspec(naked) void __cdecl panel_slot_buttons_update_4ab6f0(int /*a1*/, int /*a2*/, void* /*panel*/) {
    __asm {
        sub esp, 0x28
        push ebx
        push ebp
        push esi
        push edi
        xor edi, edi
        mov dword ptr [esp + 0x2c], 0xd
        mov dword ptr [esp + 0x14], edi
        call dword ptr [global_5b7ed0_get]
        mov ebx, dword ptr [esp + 0x44]
        mov eax, dword ptr [eax + 0x2c]
        mov edx, dword ptr [ebx + 0x30]
        mov ecx, dword ptr [eax + 0x8]
        push edx
        mov dword ptr [esp + 0x38], ecx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov ecx, dword ptr [ebx + 0x1c]
        mov esi, eax
        add esp, 0x8
        and ch, 0xe1
        cmp esi, edi
        mov dword ptr [esp + 0x20], esi
        mov dword ptr [ebx + 0x1c], ecx
        mov dword ptr [ebx + 0x2e1c], edi
        mov dword ptr [ebx + 0x2e20], edi
        mov dword ptr [ebx + 0x2e24], edi
        mov dword ptr [ebx + 0x2e28], edi
        jz L_4abcf2
        lea eax, [esp + 0x18]
        lea ecx, [esp + 0x1c]
        push eax
        push ecx
        push ebx
        push esi
        call slot_flags_collect_4acf70
        mov eax, dword ptr [ebx + 0xdbc]
        add esp, 0x10
        cmp eax, esi
        jnz L_4ab782
        mov eax, dword ptr [esp + 0x18]
        or ah, 0x10
        mov dword ptr [esp + 0x18], eax
    L_4ab782:
        mov eax, dword ptr [ebx + 0x38]
        mov dword ptr [esp + 0x10], edi
        add eax, 0xb0
        lea edx, [eax + eax*4]
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [ebx + edx*4], eax
        mov eax, dword ptr [ebx + 0x38]
        mov edx, dword ptr [esp + 0x18]
        lea ecx, [eax + eax*4]
        lea eax, [ebx + 0x2804]
        mov dword ptr [esp + 0x28], eax
        lea eax, [ebx + 0x1d20]
        mov dword ptr [ebx + ecx*4 + 0xdc4], edx
        mov dword ptr [esp + 0x24], eax
    L_4ab7bd:
        mov ecx, dword ptr [esp + 0x24]
        mov esi, dword ptr [ecx]
        push esi
        mov dword ptr [esp + 0x48], esi
        call dword ptr [chain_405570]
        mov edx, dword ptr [esi + 0x64]
        mov ebp, eax
        mov al, byte ptr [esp + 0x20]
        add esp, 0x4
        test al, 0x1
        mov dword ptr [esp + 0x30], edx
        jz L_4ab89d
        cmp dword ptr [esp + 0x14], 0xd
        jnz L_4ab801
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [eax + 0x40]
        push ecx
        push 0x56cc58
        call dword ptr [bt_fatal]
        add esp, 0x8
    L_4ab801:
        mov esi, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x30]
        mov eax, dword ptr [esp + 0x10]
        inc esi
        mov dword ptr [esp + 0x14], esi
        mov esi, dword ptr [esp + 0x28]
        lea edi, [ebp + 0x2c]
        mov ecx, 0xd
        mov dword ptr [edx + 0x9c], eax
        rep movsd
        xor ecx, ecx
        mov dword ptr [ebp + 0x68], ecx
        mov dword ptr [ebp + 0x9c], ecx
        lea ecx, [eax + -5]
        cmp ecx, 0x6
        ja L_4ab894
        add eax, -5
        cmp eax, 0
        je L_4ab87c
        cmp eax, 1
        je L_4ab894
        cmp eax, 2
        je L_4ab894
        cmp eax, 3
        je L_4ab894
        cmp eax, 4
        je L_4ab843
        cmp eax, 5
        je L_4ab86a
        jmp L_4ab859  // Sprungtabelle 0x4abd60 (7 Einträge)
    L_4ab843:
        test byte ptr [ebx + 0x28], 0x80
        jz L_4ab855
        mov edx, dword ptr [esp + 0x44]
        push 0x0
        push edx
        jmp L_4ab8db
    L_4ab855:
        push 0x1
        jmp L_4ab8d6
    L_4ab859:
        mov eax, dword ptr [ebx + 0x28]
        test ah, 0x40
        jz L_4ab894
    L_4ab861:
        mov ecx, dword ptr [esp + 0x44]
        push 0x0
        push ecx
        jmp L_4ab8db
    L_4ab86a:
        test dword ptr [ebx + 0x28], 0x10000
        jnz L_4ab8d4
        mov ecx, dword ptr [esp + 0x44]
        push 0x1
        push ecx
        jmp L_4ab8db
    L_4ab87c:
        call dword ptr [global_5b7f28_addr]
        test byte ptr [eax + 0x5c], 0x80
        jz L_4ab861
        push ebx
        call slot_ready_bit10_4acf10
        add esp, 0x4
        test eax, eax
        jz L_4ab8d4
    L_4ab894:
        mov edx, dword ptr [esp + 0x44]
        push 0x1
        push edx
        jmp L_4ab8db
    L_4ab89d:
        mov eax, dword ptr [esp + 0x30]
        lea edi, [ebp + 0x2c]
        mov ecx, 0xd
        mov esi, eax
        mov dword ptr [eax + 0x9c], 0xffffffff
        rep movsd
        lea esi, [eax + 0x34]
        lea edi, [ebp + 0x60]
        mov ecx, 0xd
        rep movsd
        lea esi, [eax + 0x68]
        lea edi, [ebp + 0x94]
        mov ecx, 0xd
        rep movsd
    L_4ab8d4:
        push 0x0
    L_4ab8d6:
        mov eax, dword ptr [esp + 0x48]
        push eax
    L_4ab8db:
        call dword ptr [obj_set_flag4_4056e0]
        mov ebp, dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x18]
        mov esi, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x30]
        add esp, 0x8
        add esi, 0x4
        shr ebp, 0x1
        inc eax
        add edx, 0x34
        cmp eax, 0xd
        mov dword ptr [esp + 0x1c], ebp
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x24], esi
        mov dword ptr [esp + 0x28], edx
        jl L_4ab7bd
        xor eax, eax
        lea ecx, [ebx + 0x2aa8]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], eax
        lea eax, [ebx + 0x1d54]
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x30], eax
    L_4ab933:
        test byte ptr [esp + 0x18], 0x1
        jz L_4aba5f
        cmp dword ptr [esp + 0x14], 0x4
        jnz L_4ab95a
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0x40]
        push eax
        push 0x56cc00
        call dword ptr [bt_fatal]
        add esp, 0x8
    L_4ab95a:
        mov eax, dword ptr [esp + 0x30]
        mov edx, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x2c]
        inc edx
        mov ebp, dword ptr [eax]
        inc ecx
        add eax, 0x4
        push ebp
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esp + 0x34], eax
        call dword ptr [chain_405570]
        mov ecx, dword ptr [ebp + 0x64]
        mov edx, dword ptr [esp + 0x14]
        mov esi, dword ptr [esp + 0x2c]
        lea edi, [eax + 0x2c]
        mov dword ptr [ecx + 0x9c], edx
        mov ecx, 0xd
        rep movsd
        xor ecx, ecx
        add esp, 0x4
        mov dword ptr [eax + 0x68], ecx
        mov dword ptr [eax + 0x9c], ecx
        mov eax, edx
        add eax, -6
        cmp eax, 0x9
        ja L_4aba54
        mov ecx, edx
        add ecx, -6
        cmp ecx, 0
        je L_4abb47
        cmp ecx, 1
        je L_4ab9d5
        cmp ecx, 2
        je L_4aba54
        cmp ecx, 3
        je L_4aba54
        cmp ecx, 4
        je L_4aba54
        cmp ecx, 5
        je L_4aba54
        cmp ecx, 6
        je L_4ab9c2
        cmp ecx, 7
        je L_4aba0d
        cmp ecx, 8
        je L_4aba54
        jmp L_4aba42  // Sprungtabelle 0x4abd7c (10 Einträge)
    L_4ab9c2:
        mov eax, dword ptr [ebx + 0x28]
        test ah, 0x1
        jz L_4aba54
        push 0x0
        jmp L_4aba56
    L_4ab9d5:
        mov eax, dword ptr [ebx + 0x28]
        mov esi, 0x400
        test esi, eax
        jz L_4ab9e5
        push 0x0
        jmp L_4aba56
    L_4ab9e5:
        call dword ptr [dispatch_f15_493a60]
        test eax, eax
        jle L_4abbdd
        push 0x1
        push ebp
        call dword ptr [obj_set_flag4_4056e0]
        mov eax, dword ptr [ebx + 0x1c]
        add esp, 0x8
        or eax, esi
        mov dword ptr [ebx + 0x2e20], ebp
        mov dword ptr [ebx + 0x1c], eax
        jmp L_4aba5f
    L_4aba0d:
        mov eax, dword ptr [ebx + 0x28]
        test ah, 0x8
        jnz L_4abbdd
        call dword ptr [counter_below_field_9c_4f22a0]
        test eax, eax
        jz L_4abbdd
        push 0x1
        push ebp
        call dword ptr [obj_set_flag4_4056e0]
        mov eax, dword ptr [ebx + 0x1c]
        add esp, 0x8
        or ah, 0x2
        mov dword ptr [ebx + 0x2e1c], ebp
        mov dword ptr [ebx + 0x1c], eax
        jmp L_4aba5f
    L_4aba42:
        mov esi, dword ptr [ebx + 0x1c]
        mov dword ptr [ebx + 0x2e24], ebp
        or esi, 0x800
    L_4aba51:
        mov dword ptr [ebx + 0x1c], esi
    L_4aba54:
        push 0x1
    L_4aba56:
        push ebp
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_4aba5f:
        mov edi, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x28]
        shr edi, 0x1
        inc eax
        add edx, 0x34
        cmp eax, 0x11
        mov dword ptr [esp + 0x18], edi
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x28], edx
        jl L_4ab933
        mov ecx, dword ptr [esp + 0x2c]
        cmp ecx, 0x11
        jge L_4abb08
        lea eax, [ebx + ecx*4 + 0x1d20]
        mov dword ptr [esp + 0x44], eax
        mov eax, 0x11
        sub eax, ecx
        mov dword ptr [esp + 0x30], eax
    L_4abaa5:
        mov ecx, dword ptr [esp + 0x44]
        mov ebp, dword ptr [ecx]
        push ebp
        call dword ptr [chain_405570]
        mov edx, dword ptr [ebp + 0x64]
        lea edi, [eax + 0x2c]
        mov ecx, 0xd
        mov esi, edx
        mov dword ptr [edx + 0x9c], 0xffffffff
        push 0x0
        rep movsd
        lea esi, [edx + 0x34]
        lea edi, [eax + 0x60]
        mov ecx, 0xd
        push ebp
        rep movsd
        lea esi, [edx + 0x68]
        lea edi, [eax + 0x94]
        mov ecx, 0xd
        rep movsd
        call dword ptr [obj_set_flag4_4056e0]
        mov ecx, dword ptr [esp + 0x50]
        mov eax, dword ptr [esp + 0x3c]
        add esp, 0xc
        add ecx, 0x4
        dec eax
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0x30], eax
        jnz L_4abaa5
    L_4abb08:
        mov esi, dword ptr [esp + 0x34]
        mov eax, dword ptr [esi + 0x68]
        cmp eax, 0x9
        jnz L_4abbe4
        mov edx, dword ptr [esp + 0x20]
        push edx
        call send_11a_if_cc_4ae390
        mov eax, dword ptr [eax + 0x1c]
        add esp, 0x4
        cmp eax, 0x78
        jz L_4abc0d
        cmp eax, 0x79
        jz L_4abc0d
        xor edi, edi
        mov dword ptr [esi + 0x68], edi
        mov dword ptr [esi + 0x50], edi
        jmp L_4abc0f
    L_4abb47:
        lea eax, [ebx + 0xdbc]
        mov dword ptr [esp + 0x44], 0x0
        mov edi, eax
        mov dword ptr [esp + 0x24], 0x15
    L_4abb5f:
        mov esi, dword ptr [edi]
        push esi
        call send_11a_if_cc_4ae390
        add esp, 0x4
        test eax, eax
        jz L_4abbac
        test dword ptr [eax + 0x18], 0x800000
        jz L_4abbac
        mov edx, dword ptr [esi + 0x8c]
        mov ecx, dword ptr [esi + 0x88]
        push edx
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x247
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4abbac
        mov eax, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [esp + 0x44]
        cmp eax, ecx
        jle L_4abbac
        mov dword ptr [esp + 0x44], eax
    L_4abbac:
        mov eax, dword ptr [esp + 0x24]
        add edi, 0x14
        dec eax
        mov dword ptr [esp + 0x24], eax
        jnz L_4abb5f
        mov eax, dword ptr [esp + 0x44]
        test eax, eax
        jle L_4abbd6
        mov esi, dword ptr [ebx + 0x1c]
        mov dword ptr [ebx + 0x2e28], ebp
        or esi, 0x1000
        jmp L_4aba51
    L_4abbd6:
        and dword ptr [ebx + 0x1c], 0xffffefff
    L_4abbdd:
        push 0x0
        jmp L_4aba56
    L_4abbe4:
        cmp eax, 0xa
        jnz L_4abc0d
        mov eax, dword ptr [esp + 0x20]
        push eax
        call send_11a_if_cc_4ae390
        mov eax, dword ptr [eax + 0x1c]
        add esp, 0x4
        cmp eax, 0x74
        jz L_4abc0d
        cmp eax, 0x75
        jz L_4abc0d
        xor edi, edi
        mov dword ptr [esi + 0x68], edi
        mov dword ptr [esi + 0x50], edi
        jmp L_4abc0f
    L_4abc0d:
        xor edi, edi
    L_4abc0f:
        cmp dword ptr [ebx + 0x2e38], edi
        jz L_4abcac
        mov eax, dword ptr [ebx + 0x2e40]
        cmp eax, 0x19
        jl L_4abc63
        cmp eax, 0x25
        jg L_4abc63
        xor esi, esi
        lea ecx, [ebx + 0x1d20]
    L_4abc33:
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 0x64]
        cmp eax, edi
        jz L_4abc4c
        mov eax, dword ptr [eax + 0x9c]
        mov ebp, dword ptr [ebx + 0x2e44]
        cmp eax, ebp
        jz L_4abc9e
    L_4abc4c:
        inc esi
        add ecx, 0x4
        cmp esi, 0xd
        jl L_4abc33
        mov dword ptr [ebx + 0x2e38], edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4abc63:
        mov esi, 0xd
        lea ecx, [ebx + 0x1d54]
    L_4abc6e:
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 0x64]
        cmp eax, edi
        jz L_4abc87
        mov eax, dword ptr [eax + 0x9c]
        mov ebp, dword ptr [ebx + 0x2e44]
        cmp eax, ebp
        jz L_4abc9e
    L_4abc87:
        inc esi
        add ecx, 0x4
        cmp esi, 0x11
        jl L_4abc6e
        mov dword ptr [ebx + 0x2e38], edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4abc9e:
        pop edi
        pop esi
        mov dword ptr [ebx + 0x2e38], edx
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4abcac:
        mov esi, dword ptr [esi + 0x68]
        cmp esi, 0x9
        jz L_4abcbd
        cmp esi, 0xa
        jnz L_4abd57
    L_4abcbd:
        mov esi, 0xd
        lea ecx, [ebx + 0x1d54]
    L_4abcc8:
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 0x64]
        cmp eax, edi
        jz L_4abce1
        mov eax, dword ptr [eax + 0x9c]
        mov ebp, dword ptr [ebx + 0x2e44]
        cmp eax, ebp
        jz L_4abc9e
    L_4abce1:
        inc esi
        add ecx, 0x4
        cmp esi, 0x11
        jl L_4abcc8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4abcf2:
        add ebx, 0x1d20
        mov dword ptr [esp + 0x44], 0x11
    L_4abd00:
        mov ebp, dword ptr [ebx]
        push ebp
        call dword ptr [chain_405570]
        mov edx, dword ptr [ebp + 0x64]
        lea edi, [eax + 0x2c]
        mov ecx, 0xd
        mov esi, edx
        mov dword ptr [edx + 0x9c], 0xffffffff
        push 0x0
        rep movsd
        lea esi, [edx + 0x34]
        lea edi, [eax + 0x60]
        mov ecx, 0xd
        push ebp
        rep movsd
        lea esi, [edx + 0x68]
        lea edi, [eax + 0x94]
        mov ecx, 0xd
        rep movsd
        call dword ptr [obj_set_flag4_4056e0]
        mov eax, dword ptr [esp + 0x50]
        add esp, 0xc
        add ebx, 0x4
        dec eax
        mov dword ptr [esp + 0x44], eax
        jnz L_4abd00
    L_4abd57:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x4ab6f0, panel_slot_buttons_update_4ab6f0, "83 ec 28 53 55 56 57 33 ff");

// Zeichnet die 21 Felder ab panel+0xdbc (Schritt 0x14, Versätze aus 0x5b7918 und 0x5b786c): Icon, Lebens- bzw.
// Ladebalken (draw_quad_scaled_4ac4b0, draw_quad_scaled_flipv_4ac610), Markierungen über quad_submit_rect_53a780 und
// bei Bedarf eine Zahl (va_format(0x5610d4) mit string_glyphs_draw_minus_scaled_width_538e70). panel+0x3078 wird durch
// wiederholtes Abziehen von 0x55c308 begrenzt. x87 1:1.
// FUNCTION: STTA 0x4abe30
__declspec(naked) void __cdecl panel_draw_slot_icons_4abe30(int /*dev*/, void* /*panel*/, int /*a3*/, float /*x*/,
                                                            float /*y*/) {
    __asm {
        sub esp, 0x5c
        push ebx
        push ebp
        push esi
        push edi
        push 0x4
        call dword ptr [global_5b7ff0_get]
        push eax
        call dword ptr [table_entry_4aeb70]
        add esp, 0x8
        mov dword ptr [esp + 0x10], eax
        call dword ptr [dispatch_f15_493a60]
        xor ecx, ecx
        test eax, eax
        setg cl
        mov dword ptr [esp + 0x24], ecx
        call dword ptr [display_get]
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x4c], edx
        call dword ptr [display_get]
        mov ebx, dword ptr [esp + 0x74]
        mov eax, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x44], 0x0
        fld dword ptr [ebx + 0x3078]
        fcomp dword ptr ds:[0x55c418]
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x20], 0x1
        fnstsw ax
        test ah, 0x41
        jz L_4abeb2
        mov dword ptr [esp + 0x20], 0x0
    L_4abeb2:
        fld dword ptr [ebx + 0x3078]
        fcomp dword ptr ds:[0x55c308]
        fnstsw ax
        test ah, 0x41
        jnz L_4abee4
    L_4abec5:
        fld dword ptr [ebx + 0x3078]
        fsub dword ptr ds:[0x55c308]
        fst dword ptr [ebx + 0x3078]
        fcomp dword ptr ds:[0x55c308]
        fnstsw ax
        test ah, 0x41
        jz L_4abec5
    L_4abee4:
        mov edi, dword ptr [esp + 0x70]
        mov eax, 0x5b78fc
        sub eax, 0x90
        lea ecx, [ebx + 0xdbc]
        mov esi, 0x5b7918
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x18], ecx
    L_4abf05:
        mov edx, dword ptr [esp + 0x18]
        mov ebp, dword ptr [edx]
        push ebp
        mov dword ptr [esp + 0x18], ebp
        call send_11a_if_cc_4ae390
        add esp, 0x4
        mov dword ptr [esp + 0x70], eax
        test eax, eax
        jz L_4ac3ad
        test ebp, ebp
        jz L_4ac3ad
        test byte ptr [ebp + 0x44], 0x3
        jnz L_4ac3ad
        lea eax, [esp + 0x50]
        push eax
        push ebp
        call dword ptr [add_slot_block_4b1470]
        fld dword ptr [esp + 0x84]
        fadd dword ptr [esi]
        mov ecx, dword ptr [esp + 0x78]
        add esp, 0x8
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c31c]
        fnstsw ax
        test ah, 0x41
        jnz L_4abfa5
        fld dword ptr [ecx + 0x80]
        fdiv dword ptr [esp + 0x68]
        fst dword ptr [esp + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4abf99
        mov dword ptr [esp + 0x30], 0x3f800000
    L_4abf99:
        lea ecx, [esp + 0x30]
        push ecx
        push 0xffffff00
        jmp L_4ac008
    L_4abfa5:
        fld dword ptr [esp + 0x5c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4abfdb
        fld dword ptr [ecx + 0x84]
        fdiv dword ptr [esp + 0x5c]
        fst dword ptr [esp + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4abfe5
        mov dword ptr [esp + 0x30], 0x3f800000
        jmp L_4abffe
    L_4abfdb:
        mov dword ptr [esp + 0x30], 0x0
        jmp L_4abff6
    L_4abfe5:
        fld dword ptr [esp + 0x30]
        fcomp dword ptr ds:[0x55c408]
        fnstsw ax
        test ah, 0x41
        jz L_4abffe
    L_4abff6:
        mov eax, dword ptr [esp + 0x20]
        test eax, eax
        jz L_4ac022
    L_4abffe:
        lea ecx, [esp + 0x30]
        push ecx
        push 0xffd40000
    L_4ac008:
        mov eax, dword ptr [ebx + 0xf5c]
        lea edx, [esp + 0x30]
        push 0x3f800000
        push edx
        push eax
        push edi
        call draw_quad_scaled_4ac4b0
        add esp, 0x18
    L_4ac022:
        mov ecx, dword ptr [esp + 0x70]
        xor ebp, ebp
        mov eax, dword ptr [ecx + 0xcc]
        test eax, eax
        jz L_4ac0af
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [ecx + 0x8c]
        mov ecx, dword ptr [ecx + 0x88]
        push edx
        push ecx
        push 0x247
        push eax
        call dword ptr [input_dispatch]
        mov ebp, eax
        add esp, 0x10
        test ebp, ebp
        jz L_4ac0af
        mov eax, dword ptr [ebp + 0x24]
        test al, 0x2
        jz L_4ac069
        mov dword ptr [esp + 0x30], 0x0
        jmp L_4ac07d
    L_4ac069:
        test al, 0x1
        jz L_4ac076
        mov edx, dword ptr [ebp + 0xc]
        mov dword ptr [esp + 0x30], edx
        jmp L_4ac07d
    L_4ac076:
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esp + 0x30], eax
    L_4ac07d:
        fld dword ptr [esp + 0x2c]
        fadd dword ptr ds:[0x55c340]
        mov eax, dword ptr [ebx + 0xf5c]
        lea ecx, [esp + 0x30]
        push ecx
        push 0xff79bafd
        lea edx, [esp + 0x30]
        push 0x3f800000
        fstp dword ptr [esp + 0x38]
        push edx
        push eax
        push edi
        call draw_quad_scaled_4ac4b0
        add esp, 0x18
    L_4ac0af:
        mov ecx, dword ptr [esp + 0x1c]
        cmp ecx, 0x5b78fc
        jl L_4ac1b3
        mov edx, dword ptr [esp + 0x70]
        mov eax, dword ptr [edx + 0x1c]
        cmp eax, 0x7e
        jb L_4ac1b3
        cmp eax, 0x7f
        jbe L_4ac0df
        cmp eax, 0x84
        jnz L_4ac1b3
    L_4ac0df:
        fld dword ptr [esp + 0x64]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4ac1b3
        fld dword ptr [edx + 0x8c]
        fdiv dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [ecx + -4]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x80]
        fadd dword ptr [ecx]
        fstp dword ptr [esp + 0x2c]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4ac1b1
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4ac13c
        fstp st(0)
        fld dword ptr ds:[0x55c30c]
    L_4ac13c:
        fst dword ptr [esp + 0x3c]
        fld st(0)
        fmul dword ptr ds:[0x55c7b0]
        lea ecx, [esp + 0x38]
        mov dword ptr [esp + 0x38], 0x3f800000
        push ecx
        fadd dword ptr ds:[0x55c7ac]
        call dword ptr [__ftol]
        fmul dword ptr ds:[0x55c7a8]
        mov bl, al
        and ebx, 0xff
        fadd dword ptr ds:[0x55c7a4]
        or ebx, 0xffffff00
        shl ebx, 0x10
        call dword ptr [__ftol]
        and eax, 0xff
        lea edx, [esp + 0x2c]
        or ebx, eax
        mov eax, dword ptr [esp + 0x78]
        push ebx
        push 0x3f800000
        mov ecx, dword ptr [eax + 0xf60]
        push edx
        push ecx
        push edi
        call draw_quad_scaled_flipv_4ac610
        mov ebx, dword ptr [esp + 0x8c]
        add esp, 0x18
        jmp L_4ac1b3
    L_4ac1b1:
        fstp st(0)
    L_4ac1b3:
        fld dword ptr [ebx + 0x3078]
        fcomp dword ptr ds:[0x55c418]
        fnstsw ax
        test ah, 0x41
        jnz L_4ac231
        mov edx, dword ptr [esp + 0x70]
        push 0x0
        push 0x0
        push 0x237
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4ac231
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esi]
        push -1
        push 0x3f800000
        push ecx
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x8c]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x38]
        fsub dword ptr ds:[0x55c6c4]
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x34]
        fsub dword ptr ds:[0x55c568]
        push ecx
        mov ecx, dword ptr [ebx + 0xf64]
        fstp dword ptr [esp]
        push ecx
        push edi
        call dword ptr [quad_submit_rect_53a780]
        add esp, 0x18
    L_4ac231:
        test ebp, ebp
        jz L_4ac3a9
        cmp dword ptr [ebp], -1
        jz L_4ac354
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [ebp]
        mov eax, dword ptr [eax + 0xa0]
        lea edx, [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x40
        jnz L_4ac297
        cmp dword ptr [ebp + 0x4], -1
        jz L_4ac2dc
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [eax + 0xa0]
        lea edx, [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        fld dword ptr [eax + edx*4 + 0x30]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x40
        jz L_4ac2dc
    L_4ac297:
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esi]
        mov eax, dword ptr [ebx + 0xf68]
        push -1
        push 0x3f800000
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x88]
        fadd dword ptr [esi + 0x4]
        mov edx, dword ptr [esp + 0x30]
        fsub dword ptr ds:[0x55c380]
        fstp dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push edx
        push eax
        push edi
        call dword ptr [quad_submit_rect_53a780]
        add esp, 0x18
    L_4ac2dc:
        mov eax, dword ptr [ebx + 0x28]
        test ah, 0x2
        jnz L_4ac354
        mov eax, dword ptr [ebp + 0x24]
        test al, 0x2
        jnz L_4ac311
        test al, 0x1
        jz L_4ac301
        fld dword ptr [ebp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4ac354
        jmp L_4ac311
    L_4ac301:
        fld dword ptr [ebp + 0x8]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4ac354
    L_4ac311:
        fld dword ptr [esp + 0x7c]
        fadd dword ptr [esi]
        mov eax, dword ptr [esp + 0x10]
        push -1
        push 0x3f800000
        fsub dword ptr ds:[0x55c568]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x88]
        fadd dword ptr [esi + 0x4]
        mov edx, dword ptr [esp + 0x30]
        fsub dword ptr ds:[0x55c818]
        fstp dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        push edx
        push eax
        push edi
        call dword ptr [quad_submit_rect_53a780]
        add esp, 0x18
    L_4ac354:
        test byte ptr [ebp + 0x24], 0x8
        jz L_4ac3a9
        push 0x6
        call dword ptr [global_5b7ff0_get]
        push eax
        call dword ptr [table_entry_4aeb70]
        fld dword ptr [esp + 0x84]
        fadd dword ptr [esi]
        push -1
        push 0x3f800000
        fsub dword ptr ds:[0x55c568]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x90]
        fadd dword ptr [esi + 0x4]
        mov edx, dword ptr [esp + 0x38]
        fsub dword ptr ds:[0x55c818]
        fstp dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x3c]
        push ecx
        push edx
        push eax
        push edi
        call dword ptr [quad_submit_rect_53a780]
        add esp, 0x20
    L_4ac3a9:
        mov ebp, dword ptr [esp + 0x14]
    L_4ac3ad:
        mov eax, dword ptr [ebx + 0x28]
        test ah, 0x4
        jnz L_4ac478
        cmp dword ptr [esp + 0x24], 0x1
        jnz L_4ac478
        mov eax, dword ptr [esp + 0x70]
        test eax, eax
        jz L_4ac478
        test ebp, ebp
        jz L_4ac478
        mov eax, dword ptr [ebp + 0x44]
        test al, 0x40
        jz L_4ac478
        test al, 0x38
        jnz L_4ac478
        mov eax, dword ptr [ebp + 0x40]
        push eax
        call dword ptr [list_find_5b7ed8_496e00]
        mov ecx, eax
        add esp, 0x4
        test ecx, ecx
        jz L_4ac478
        fld dword ptr [ecx + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_4ac478
        fld dword ptr [ecx + 0x10]
        call dword ptr [__ftol]
        mov ecx, eax
        mov eax, 0x55555556
        fld dword ptr [esp + 0x80]
        imul ecx
        fadd dword ptr [esi + 0x4]
        fsub dword ptr ds:[0x55c758]
        lea eax, [esp + 0x40]
        mov ecx, edx
        push eax
        push 0x7fff0000
        shr ecx, 0x1f
        push 0x40000000
        push 0x3f800000
        push ecx
        add edx, ecx
        fstp dword ptr [esp]
        fld dword ptr [esp + 0x90]
        fadd dword ptr [esi]
        push ecx
        fstp dword ptr [esp]
        push edx
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push edi
        call dword ptr [string_glyphs_draw_minus_scaled_width_538e70]
        add esp, 0x24
    L_4ac478:
        mov eax, dword ptr [esp + 0x18]
        add esi, 0x8
        add eax, 0x14
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esp + 0x1c]
        add eax, 0x8
        cmp eax, 0x5b7914
        mov dword ptr [esp + 0x1c], eax
        jl L_4abf05
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x5c
        ret
    }
}
RE_HOOK(0x4abe30, panel_draw_slot_icons_4abe30, "83 ec 5c 53 55 56 57 6a 04");

// Zugdatei laden (Name fn_4af440 wie in text_52.cpp): Pfad über working_dir_copy_533c60, Prüfsumme
// (ini_uuid_check_4af3b0), platoon_new_4aedc0, GUID, Name, LtName, PlatoonName, Profile, Insignia, CurrentLevel und den
// Int-Wert 0x56d778 aus der INI, dann bis zu 57 Einheiten "Unit%d" (unit_new_4aef70, sscanf mit 29 Feldern, Typnamen
// über unit_type_index_by_name_49b890) und bis zu 214 Einträge aus [UPGRADES]. Rückgabe Zug oder 0 (bei Fehlern
// bt_fatal und obj_free_with_slots_4aee70). 1:1 aus der Disassembly.
// FUNCTION: STTA 0x4af440
__declspec(naked) void* __cdecl fn_4af440(const char* /*name*/) {
    __asm {
        sub esp, 0x770
        lea eax, [esp + 0xc8]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x780]
        push edi
        push esi
        push 0x0
        push eax
        call dword ptr [working_dir_copy_533c60]
        lea ecx, [esp + 0xe4]
        push ecx
        push esi
        push 0x56d8f0
        call dword ptr [bt_log]
        lea edx, [esp + 0xf0]
        push edx
        call ini_uuid_check_4af3b0
        add esp, 0x1c
        test eax, eax
        jnz L_4af4aa
        lea eax, [esp + 0xd8]
        push eax
        push 0x56d890
        call dword ptr [bt_fatal]
        add esp, 0x8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x770
        ret
    L_4af4aa:
        call platoon_new_4aedc0
        mov ebp, eax
        test ebp, ebp
        mov dword ptr [esp + 0x14], ebp
        jz L_4af9c8
        mov esi, dword ptr ds:[0x55c08c]
        lea ecx, [esp + 0xd8]
        push ecx
        lea edx, [esp + 0x320]
        push 0x40
        push edx
        push 0x5b188c
        push 0x56d4d4
        push 0x56d4cc
        call esi
        test eax, eax
        jnz L_4af515
        lea eax, [esp + 0xd8]
        push eax
        push 0x56d830
        call dword ptr [bt_fatal]
        add esp, 0x8
        push ebp
        call obj_free_with_slots_4aee70
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x770
        ret
    L_4af515:
        lea ecx, [esp + 0x31c]
        push ebp
        push ecx
        call dword ptr [uuid_from_string_4039d0]
        add esp, 0x8
        test eax, eax
        jz L_4af9bf
        push ebp
        push 0x55c830
        call dword ptr [uuid_equal]
        add esp, 0x8
        test eax, eax
        jnz L_4af56b
        lea edx, [esp + 0xd8]
        push edx
        push 0x56d7cc
        call dword ptr [bt_fatal]
        add esp, 0x8
        push ebp
        call obj_free_with_slots_4aee70
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x770
        ret
    L_4af56b:
        lea eax, [esp + 0xd8]
        lea ecx, [ebp + 0x10]
        push eax
        push 0x40
        push ecx
        push 0x56d7c4
        push 0x56afd4
        push 0x56d7bc
        call esi
        test eax, eax
        jz L_4af9bf
        lea edx, [esp + 0xd8]
        lea eax, [ebp + 0x50]
        push edx
        push 0x40
        push eax
        push 0x5b188c
        push 0x56d7b4
        push 0x56d7ac
        call esi
        test eax, eax
        jz L_4af9bf
        lea ecx, [esp + 0xd8]
        lea eax, [ebp + 0x90]
        push ecx
        push 0x40
        push eax
        push 0x5b188c
        push 0x56d7a0
        push 0x56d7ac
        call esi
        test eax, eax
        jz L_4af9bf
        mov ebx, dword ptr ds:[0x55c0a8]
        lea edx, [esp + 0xd8]
        push edx
        push -1
        push 0x56d798
        push 0x56d7ac
        call ebx
        cmp eax, -1
        mov dword ptr [ebp + 0xd4], eax
        jz L_4af9bf
        lea eax, [esp + 0xd8]
        push eax
        push -1
        push 0x56d78c
        push 0x56d7ac
        call ebx
        cmp eax, -1
        mov dword ptr [ebp + 0xd0], eax
        jz L_4af9bf
        lea ecx, [esp + 0xd8]
        lea edi, [ebp + 0xd8]
        push ecx
        push 0x40
        push edi
        push 0x5b188c
        push 0x56d77c
        push 0x56d7ac
        call esi
        test eax, eax
        jz L_4af9bf
        lea edx, [esp + 0xd8]
        push edx
        push -1
        push 0x56d778
        push 0x56d7ac
        call ebx
        cmp eax, -1
        mov dword ptr [ebp + 0x158], eax
        jz L_4af9bf
        push 0x56d764
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x158]
        push eax
        lea eax, [ebp + 0x90]
        push edi
        push eax
        lea eax, [ebp + 0x50]
        push eax
        push 0x56d70c
        call dword ptr [bt_log]
        push 0x56d764
        call dword ptr [bt_log]
        add esp, 0x1c
        xor edi, edi
        mov dword ptr [esp + 0x10], edi
        lea ebx, [ebp + 0x164]
    L_4af6c2:
        push edi
        push 0x56d704
        lea ecx, [esp + 0x1e4]
        push 0x40
        push ecx
        mov dword ptr [ebx], 0x0
        call dword ptr [crt_snprintf_54dcfe]
        add esp, 0x10
        lea edx, [esp + 0xd8]
        lea eax, [esp + 0x380]
        lea ecx, [esp + 0x1dc]
        push edx
        push 0x400
        push eax
        push 0x5b188c
        push ecx
        push 0x56d7ac
        call esi
        test eax, eax
        jz L_4af8fc
        call unit_new_4aef70
        mov esi, eax
        mov dword ptr [ebx], esi
        lea edx, [esi + 0xb4]
        lea eax, [esi + 0xb0]
        push edx
        lea ecx, [esi + 0xac]
        push eax
        lea edx, [esi + 0xa8]
        push ecx
        lea eax, [esi + 0xa4]
        push edx
        lea ecx, [esi + 0xa0]
        push eax
        lea edx, [esi + 0x9c]
        push ecx
        lea eax, [esi + 0x98]
        push edx
        lea ecx, [esp + 0x278]
        push eax
        lea edx, [esp + 0x2fc]
        push ecx
        lea eax, [esp + 0x2c0]
        push edx
        lea ecx, [esp + 0x244]
        push eax
        lea edx, [esp + 0xc4]
        push ecx
        lea eax, [esp + 0x48]
        push edx
        lea ecx, [esp + 0x8c]
        push eax
        lea edx, [esi + 0x84]
        push ecx
        lea eax, [esi + 0x80]
        lea ebp, [esi + 0x7c]
        push edx
        push eax
        lea ecx, [esi + 0x78]
        push ebp
        lea edx, [esi + 0x54]
        push ecx
        lea eax, [esi + 0x74]
        push edx
        lea ecx, [esi + 0x70]
        push eax
        lea edx, [esi + 0x6c]
        push ecx
        lea eax, [esi + 0x68]
        push edx
        lea ecx, [esi + 0x64]
        push eax
        lea edx, [esi + 0x60]
        push ecx
        lea eax, [esi + 0x5c]
        push edx
        lea ecx, [esi + 0x44]
        push eax
        push ecx
        push esi
        lea edx, [esp + 0x3f4]
        push 0x56d6a8
        push edx
        mov dword ptr [esi + 0x40], edi
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x7c
        cmp eax, 0x1d
        jnz L_4af973
        lea eax, [esp + 0x58]
        push eax
        call dword ptr [unit_type_index_by_name_49b890]
        lea ecx, [esp + 0x1c]
        mov dword ptr [esi + 0x48], eax
        push ecx
        call dword ptr [unit_type_index_by_name_49b890]
        lea edx, [esp + 0xa0]
        mov dword ptr [esi + 0x4c], eax
        push edx
        call dword ptr [unit_type_index_by_name_49b890]
        mov dword ptr [esi + 0x50], eax
        lea eax, [esp + 0x228]
        push eax
        call dword ptr [unit_type_index_by_name_49b890]
        lea ecx, [esp + 0x2ac]
        mov dword ptr [esi + 0x88], eax
        push ecx
        call dword ptr [unit_type_index_by_name_49b890]
        lea edx, [esp + 0x2f0]
        mov dword ptr [esi + 0x8c], eax
        push edx
        call dword ptr [unit_type_index_by_name_49b890]
        mov dword ptr [esi + 0x90], eax
        lea eax, [esp + 0x274]
        push eax
        call dword ptr [unit_type_index_by_name_49b890]
        mov ecx, dword ptr [esi + 0x48]
        mov dword ptr [esi + 0x94], eax
        or eax, 0xffffffff
        add esp, 0x1c
        cmp ecx, eax
        jnz L_4af8b6
        cmp dword ptr [esi + 0x4c], eax
        jnz L_4af892
        cmp dword ptr [esi + 0x50], eax
        jnz L_4af892
        lea ecx, [esp + 0x98]
        lea edx, [esp + 0x18]
        push ecx
        lea eax, [esp + 0x5c]
        push edx
        push eax
        push 0x56d644
        call dword ptr [bt_fatal]
        add esp, 0x10
        or eax, 0xffffffff
    L_4af892:
        cmp dword ptr [esi + 0x48], eax
        jnz L_4af8b6
        lea ecx, [esp + 0x98]
        lea edx, [esp + 0x18]
        push ecx
        lea eax, [esp + 0x5c]
        push edx
        push eax
        push 0x56d5e0
        call dword ptr [bt_fatal]
        add esp, 0x10
    L_4af8b6:
        mov ecx, dword ptr [esi + 0x50]
        mov edx, dword ptr [esi + 0x4c]
        mov eax, dword ptr [esi + 0x48]
        push ecx
        mov ecx, dword ptr [esi + 0x40]
        push edx
        push eax
        push esi
        lea edx, [esp + 0x1ec]
        push ecx
        push edx
        push edi
        push 0x56d5a4
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp]
        push eax
        call table_56cca8_by_threshold_4ae580
        mov ebp, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0x58], eax
        mov eax, dword ptr [esp + 0x34]
        mov esi, dword ptr ds:[0x55c08c]
        add esp, 0x24
        inc eax
        mov dword ptr [esp + 0x10], eax
    L_4af8fc:
        inc edi
        add ebx, 0x4
        cmp edi, 0x39
        jl L_4af6c2
        xor esi, esi
        mov edi, 0x1
    L_4af910:
        lea edx, [esp + 0xd8]
        lea eax, [esp + 0x380]
        push edx
        push 0x400
        push eax
        push 0x5b188c
        push esi
        push 0x56d59c
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        push 0x56d590
        call dword ptr ds:[0x55c08c]
        test eax, eax
        jz L_4af9d5
        lea ecx, [esp + 0x380]
        push ecx
        call dword ptr [unit_type_index_by_name_49b890]
        add esp, 0x4
        cmp eax, -1
        jz L_4af9a2
        inc esi
        mov dword ptr [ebp + eax*4 + 0x248], edi
        cmp esi, 0xd6
        jl L_4af910
        jmp L_4af9d5
    L_4af973:
        mov ecx, dword ptr [esp + 0x784]
        push ecx
        push 0x56d55c
        call dword ptr [bt_fatal]
        mov ebp, dword ptr [esp + 0x1c]
        add esp, 0x8
        push ebp
        call obj_free_with_slots_4aee70
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x770
        ret
    L_4af9a2:
        mov edx, dword ptr [esp + 0x784]
        lea eax, [esp + 0x380]
        push edx
        push eax
        push 0x56d50c
        call dword ptr [bt_fatal]
        add esp, 0xc
    L_4af9bf:
        push ebp
        call obj_free_with_slots_4aee70
        add esp, 0x4
    L_4af9c8:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x770
        ret
    L_4af9d5:
        mov ecx, dword ptr [esp + 0x784]
        mov edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x56d4dc
        call dword ptr [bt_log]
        add esp, 0xc
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x770
        ret
    }
}
RE_HOOK(0x4af440, fn_4af440, "81 ec 70 07 00 00");

// ---- Welle 19, Paket 2: große Funktionen als naked asm 1:1 ----
namespace {
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
}  // namespace
void __cdecl fn_4a0eb0(void*, void*, uint32_t, float, int, float*, int*, void*, int);

// Zeichnet die Spline-Knotenliste obj+0x18 (obj = drittes Argument): Gerät aus ctx+0x50 nach 0x5b78f0/0x5b7678, Phase
// obj+0x9c um 0x55c33c weiterzählen (obj+0xd0 modulo 4), je Knotenpaar Endpunkte nach
// g_spline_a_5b7688/g_spline_b_5b76c0 transformieren (Modus nach Flags obj+0xd8), Schrittzahl 0x4a2760 (Sprungtabelle
// 0x4a42a4, 8 Fälle, als cmp/je-Kette), Segmente über 0x4a0eb0, Endkappen über 0x4a3080/0x4a28f0, bei Flag 0x2000 am
// Ende 0x4a4300. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen;
// abweichend nur DS-Präfix und call über Zeiger).
// FUNCTION: STTA 0x4a3780
__declspec(naked) void __cdecl spline_draw_4a3780(void* /*ctx*/, int /*unused*/, void* /*obj*/) {
    __asm {
        sub esp, 0x35c
        mov eax, dword ptr [esp + 0x360]
        push ebx
        push ebp
        push esi
        mov ecx, dword ptr [eax + 0x54]
        mov edx, dword ptr [eax + 0x50]
        push edi
        push 0x5d0760
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr ds:[0x5b78f0], edx
        mov eax, dword ptr [eax + 0x50]
        mov edx, dword ptr [eax + 0x74]
        mov eax, dword ptr [edx + 0x8]
        mov dword ptr ds:[0x5b7678], eax
        fld dword ptr [ecx + 0x10]
        fld st
        fmul st, st(1)
        fstp dword ptr ds:[0x5b76ec]
        fstp st
        fld dword ptr [ecx + 0x14]
        fld st
        fmul st, st(1)
        fstp dword ptr ds:[0x5b7490]
        fstp st
        call dword ptr [stack_top_53c8f0]
        push 0x5cee40
        call dword ptr [stack_top_53c8f0]
        mov esi, dword ptr [esp + 0x380]
        mov ebx, eax
        add esp, 0x8
        mov dword ptr [esp + 0x48], ebx
        fld dword ptr [esi + 0x9c]
        fcomp dword ptr ds:[0x55c33c]
        fnstsw ax
        test ah, 0x41
        jnz L_4a3840
    L_4a3803:
        fld dword ptr [esi + 0x9c]
        mov ecx, dword ptr [esi + 0xd0]
        fsub dword ptr ds:[0x55c33c]
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0xd0], ecx
        cmp eax, 0x4
        fst dword ptr [esi + 0x9c]
        jc L_4a3833
        mov dword ptr [esi + 0xd0], 0x0
    L_4a3833:
        fcomp dword ptr ds:[0x55c33c]
        fnstsw ax
        test ah, 0x41
        jz L_4a3803
    L_4a3840:
        lea ebp, dword ptr [esi + 0x18]
        push ebp
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4a4299
        push edi
        push ebp
        call dword ptr [list_next]
        fld dword ptr [esi + 0x3c]
        fsub dword ptr [edi + 0x20]
        mov ebp, eax
        add esp, 0x8
        test ebp, ebp
        fmul dword ptr [esi + 0x50]
        mov dword ptr ds:[0x5b76f0], 0x0
        mov dword ptr [esp + 0x78], 0x1
        fstp dword ptr ds:[0x5b78e8]
        jz L_4a4285
        fld dword ptr ds:[0x55c30c]
        jmp L_4a389d
    L_4a3893:
        fld dword ptr ds:[0x55c30c]
        mov ebx, dword ptr [esp + 0x48]
    L_4a389d:
        mov eax, dword ptr [esi + 0xd8]
        test ah, 0x4
        jz L_4a38b7
        mov dword ptr ds:[0x5b78ec], 0x0
        jmp L_4a393b
    L_4a38b7:
        test al, 0x20
        jz L_4a38ea
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr ds:[0x5b78ec], 0x0
        fstp dword ptr ds:[0x5b78e8]
        test eax, eax
        jnz L_4a3941
        lea eax, dword ptr [esi + 0x18]
        push edi
        push eax
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jz L_4a4285
        jmp L_4a3941
    L_4a38ea:
        fld dword ptr [esi + 0x3c]
        fsub dword ptr [ebp + 0x20]
        fmul dword ptr [esi + 0x50]
        fst dword ptr ds:[0x5b78e8]
        fld dword ptr [esi + 0x38]
        fmul dword ptr [esi + 0x50]
        fsubr st, st(1)
        fst dword ptr ds:[0x5b78ec]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_4a391e
        mov dword ptr ds:[0x5b78ec], 0x0
    L_4a391e:
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jz L_4a393b
        test byte ptr [esi + 0xd4], 0x1
        fstp st
        jz L_4a3941
        fld dword ptr [esi + 0x40]
        fsub dword ptr [ebp + 0x20]
        fmul dword ptr [esi + 0x50]
    L_4a393b:
        fstp dword ptr ds:[0x5b78e8]
    L_4a3941:
        mov eax, dword ptr [esi + 0xd8]
        test al, 0x80
        jz L_4a3a0a
        cmp ebp, dword ptr [esi + 0x20]
        jnz L_4a39c6
        test ah, 0x10
        jnz L_4a39c6
        lea ecx, dword ptr [edi + 0x8]
        push 0x5b7688
        push ecx
        push ebx
        mov dword ptr [esp + 0xa0], 0x0
        mov dword ptr [esp + 0xa4], 0x0
        mov dword ptr [esp + 0xa8], 0x0
        call dword ptr [vec3_transform]
        lea edx, dword ptr [esp + 0xa0]
        push 0x5b7694
        push edx
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        lea eax, dword ptr [ebp + 0x8]
        push 0x5b76c0
        push eax
        push ebx
        call dword ptr [vec3_transform]
        lea ecx, dword ptr [esp + 0xb8]
        push 0x5b76cc
        push ecx
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        add esp, 0x30
        jmp L_4a3ab1
    L_4a39c6:
        lea edx, dword ptr [edi + 0x8]
        push 0x5b7688
        push edx
        push ebx
        call dword ptr [vec3_transform]
        lea eax, dword ptr [edi + 0x14]
        push 0x5b7694
        push eax
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        lea ecx, dword ptr [ebp + 0x8]
        push 0x5b76c0
        push ecx
        push ebx
        call dword ptr [vec3_transform]
        lea edx, dword ptr [ebp + 0x14]
        push 0x5b76cc
        push edx
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        add esp, 0x30
        jmp L_4a3ab1
    L_4a3a0a:
        lea eax, dword ptr [edi + 0x8]
        push 0x5b7688
        push eax
        push ebx
        call dword ptr [vec3_transform]
        lea ecx, dword ptr [edi + 0x14]
        push 0x5b7694
        push ecx
        push ebx
        call dword ptr [vec3_transform]
        mov edx, dword ptr [esp + 0x60]
        lea ebx, dword ptr [ebp + 0x8]
        push 0x5b76c0
        push ebx
        push edx
        call dword ptr [vec3_transform]
        fld dword ptr [ebx]
        fsub dword ptr [ebp + 0x14]
        mov ecx, dword ptr [esp + 0x6c]
        lea eax, dword ptr [esp + 0xa0]
        push 0x5b76cc
        push eax
        fstp dword ptr [esp + 0xa8]
        fld dword ptr [ebp + 0xc]
        fsub dword ptr [ebp + 0x18]
        push ecx
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [ebp + 0x10]
        fsub dword ptr [ebp + 0x1c]
        fstp dword ptr [esp + 0xb4]
        fld dword ptr [esp + 0xac]
        fadd dword ptr [ebx]
        fstp dword ptr [esp + 0xac]
        fld dword ptr [esp + 0xb0]
        fadd dword ptr [ebp + 0xc]
        fstp dword ptr [esp + 0xb0]
        fld dword ptr [esp + 0xb4]
        fadd dword ptr [ebp + 0x10]
        fstp dword ptr [esp + 0xb4]
        call dword ptr [vec3_transform]
        mov ebx, dword ptr [esp + 0x78]
        add esp, 0x30
    L_4a3ab1:
        mov eax, dword ptr [esi + 0xd8]
        test ah, 0x8
        jz L_4a3af9
        call dword ptr [global_5b7f14_get]
        add eax, 0x158
        push 0x5b76f8
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0xac], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0xb0], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0xac]
        push eax
        push ebx
        mov dword ptr [esp + 0xbc], edx
        call dword ptr [matrix_transform_vec3_53c7d0]
        add esp, 0xc
    L_4a3af9:
        push esi
        call spline_step_count_4a2760
        mov ebx, eax
        add esp, 0x4
        cmp ebx, 0x1
        mov dword ptr [esp + 0x74], ebx
        jnz L_4a3b51
        mov ecx, dword ptr ds:[0x5b7688]
        mov edx, dword ptr ds:[0x5b768c]
        mov eax, dword ptr ds:[0x5b7690]
        mov dword ptr ds:[0x5b7694], ecx
        mov ecx, dword ptr ds:[0x5b76c0]
        mov dword ptr ds:[0x5b7698], edx
        mov edx, dword ptr ds:[0x5b76c4]
        mov dword ptr ds:[0x5b769c], eax
        mov eax, dword ptr ds:[0x5b76c8]
        mov dword ptr ds:[0x5b76cc], ecx
        mov dword ptr ds:[0x5b76d0], edx
        mov dword ptr ds:[0x5b76d4], eax
    L_4a3b51:
        lea eax, dword ptr [ebx - 0x1]
        cmp eax, 0x7
        ja L_4a3bb0
        cmp eax, 0
        je L_4a3b60
        cmp eax, 1
        je L_4a3b6a
        cmp eax, 2
        je L_4a3b74
        cmp eax, 3
        je L_4a3b7e
        cmp eax, 4
        je L_4a3b88
        cmp eax, 5
        je L_4a3b92
        cmp eax, 6
        je L_4a3b9c
        cmp eax, 7
        je L_4a3ba6
        int 3  // Sprungtabelle 0x4a42a4 (8 Einträge), eax vorher geprüft
    L_4a3b60:
        mov dword ptr [esp + 0x10], 0x3f800000
        jmp L_4a3bd3
    L_4a3b6a:
        mov dword ptr [esp + 0x10], 0x3f000000
        jmp L_4a3bd3
    L_4a3b74:
        mov dword ptr [esp + 0x10], 0x3eaaaaab
        jmp L_4a3bd3
    L_4a3b7e:
        mov dword ptr [esp + 0x10], 0x3e800000
        jmp L_4a3bd3
    L_4a3b88:
        mov dword ptr [esp + 0x10], 0x3e4ccccd
        jmp L_4a3bd3
    L_4a3b92:
        mov dword ptr [esp + 0x10], 0x3e2aaaab
        jmp L_4a3bd3
    L_4a3b9c:
        mov dword ptr [esp + 0x10], 0x3e124925
        jmp L_4a3bd3
    L_4a3ba6:
        mov dword ptr [esp + 0x10], 0x3e000000
        jmp L_4a3bd3
    L_4a3bb0:
        mov dword ptr [esp + 0xa0], ebx
        mov dword ptr [esp + 0xa4], 0x0
        fild qword ptr [esp + 0xa0]
        fdivr dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x10]
    L_4a3bd3:
        fld dword ptr [ebp + 0x20]
        fsub dword ptr [edi + 0x20]
        fmul dword ptr [esp + 0x10]
        fstp dword ptr ds:[0x5b78e4]
        test byte ptr [esi + 0xd8], 0x40
        jz L_4a3c0a
        fld dword ptr [esi + 0x3c]
        fsub dword ptr [edi + 0x20]
        fmul dword ptr [esi + 0x50]
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fmul dword ptr [esi + 0x2c]
        fxch st(1)
        fmul dword ptr [esi + 0x30]
        faddp st(1), st
        fstp dword ptr [edi + 0x30]
    L_4a3c0a:
        mov eax, dword ptr [esp + 0x78]
        test eax, eax
        jz L_4a401c
        mov eax, dword ptr [esi + 0xd8]
        test ah, 0x10
        jz L_4a3ed1
        test ah, 0x2
        jz L_4a3c59
        mov ebx, dword ptr ds:[0x5b76c0]
        lea ecx, dword ptr [ebp + 0x14]
        mov edx, ecx
        mov dword ptr [esp + 0x88], ebx
        mov ebx, dword ptr ds:[0x5b76c4]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x8c], ebx
        mov ebx, dword ptr ds:[0x5b76c8]
        mov ecx, dword ptr [edx + 0x4]
        mov edx, dword ptr [edx + 0x8]
        jmp L_4a3c86
    L_4a3c59:
        mov ebx, dword ptr ds:[0x5b7688]
        lea eax, dword ptr [edi + 0x14]
        mov edx, eax
        mov dword ptr [esp + 0x88], ebx
        mov ebx, dword ptr ds:[0x5b768c]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x8c], ebx
        mov ebx, dword ptr ds:[0x5b7690]
        mov ecx, dword ptr [edx + 0x4]
        mov edx, dword ptr [edx + 0x8]
    L_4a3c86:
        mov dword ptr [esp + 0x14], eax
        lea eax, dword ptr [esp + 0x14]
        push eax
        mov dword ptr [esp + 0x94], ebx
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x20], edx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x20]
        fld st
        fmul dword ptr [esp + 0x18]
        lea ecx, dword ptr [esp + 0x30]
        push ecx
        fstp dword ptr [esp + 0x64]
        fld st
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x68]
        fmul dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x64]
        fchs
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x68]
        fchs
        fstp dword ptr [esp + 0x38]
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x3c]
        fstp st
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x40
        jz L_4a3deb
        fld dword ptr [esp + 0x14]
        fld st
        fmul dword ptr [esp + 0x14]
        lea edx, dword ptr [esp + 0x2c]
        push edx
        fstp dword ptr [esp + 0x60]
        fld st
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x64]
        fmul dword ptr [esp + 0x20]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x60]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x64]
        fchs
        fstp dword ptr [esp + 0x34]
        fchs
        fstp dword ptr [esp + 0x38]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a3deb
        fld dword ptr [esp + 0x18]
        fld st
        fmul dword ptr [esp + 0x14]
        lea eax, dword ptr [esp + 0x2c]
        push eax
        fstp dword ptr [esp + 0x60]
        fld st
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x64]
        fmul dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x60]
        fchs
        fstp dword ptr [esp + 0x30]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x64]
        fstp dword ptr [esp + 0x34]
        fchs
        fstp dword ptr [esp + 0x38]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a3deb
        fld dword ptr [esp + 0x1c]
        fld st
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x5c]
        fld st
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x60]
        fmul dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x5c]
        fchs
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x60]
        fchs
        fstp dword ptr [esp + 0x30]
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x34]
        fstp st
    L_4a3deb:
        mov ebx, dword ptr [esp + 0x48]
        lea ecx, dword ptr [esp + 0x14]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        lea eax, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esp + 0x38]
        push eax
        push ecx
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x4c]
        lea edx, dword ptr [esp + 0xd8]
        lea eax, dword ptr [esp + 0x44]
        push edx
        lea ecx, dword ptr [esp + 0x30]
        fsubp st(1), st
        push eax
        lea edx, dword ptr [esp + 0xa8]
        push ecx
        lea eax, dword ptr [esp + 0xf0]
        fstp dword ptr [esp + 0xe4]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x50]
        push edx
        push eax
        push esi
        fsubp st(1), st
        fstp dword ptr [esp + 0xf4]
        fld dword ptr [esp + 0x48]
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x44]
        fmul dword ptr [esp + 0x60]
        fsubp st(1), st
        fstp dword ptr [esp + 0xf8]
        call draw_shaded_tris7_4a3080
        mov al, byte ptr [esi + 0xd8]
        add esp, 0x30
        mov ecx, 0x3
        test al, 0x8
        mov dword ptr [esp + 0x44], ecx
        jz L_4a3ea2
        mov dword ptr [esp + 0x4c], 0x0
        jmp L_4a3eb3
    L_4a3ea2:
        push esi
        call clamped_ratio_bucket_4a2730
        mov ecx, dword ptr [esp + 0x48]
        add esp, 0x4
        mov dword ptr [esp + 0x4c], eax
    L_4a3eb3:
        mov edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x30]
        mov ebx, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x70], edx
        jmp L_4a3f38
    L_4a3ed1:
        mov edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x68]
        lea ecx, dword ptr [esp + 0x68]
        push eax
        push ecx
        push edx
        mov dword ptr [esp + 0x74], 0x0
        mov dword ptr [esp + 0x78], 0x3f800000
        mov dword ptr [esp + 0x7c], 0x0
        call dword ptr [matrix_transform_vec3_53c7d0]
        lea eax, dword ptr [esp + 0x74]
        push eax
        call dword ptr [vec3_normalize_53ca50]
        mov al, byte ptr [esi + 0xd8]
        add esp, 0x10
        test al, 0x8
        fstp st
        jz L_4a3f25
        mov dword ptr [esp + 0x4c], 0x0
        mov ecx, 0x3
        jmp L_4a3f34
    L_4a3f25:
        push esi
        call clamped_ratio_bucket_4a2730
        add esp, 0x4
        mov dword ptr [esp + 0x4c], eax
        mov ecx, eax
    L_4a3f34:
        mov dword ptr [esp + 0x44], ecx
    L_4a3f38:
        mov eax, dword ptr [esi + 0xd8]
        test ah, 0x2
        jnz L_4a4045
        cmp ebx, 0x1
        jz L_4a3fbc
        test al, 0x20
        jnz L_4a3fbc
        test ah, 0x10
        jz L_4a3f78
        lea ecx, dword ptr [esp + 0xcc]
        push 0x1
        lea edx, dword ptr [esp + 0x48]
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        lea eax, dword ptr [esp + 0x70]
        push edx
        mov edx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push edx
        jmp L_4a403a
    L_4a3f78:
        test ecx, ecx
        jbe L_4a3fb8
        lea eax, dword ptr [esp + 0xe0]
    L_4a3f83:
        mov ebx, dword ptr ds:[0x5b7688]
        lea edx, dword ptr [eax - 0xc]
        add eax, 0x1c
        dec ecx
        mov dword ptr [edx], ebx
        mov ebx, dword ptr ds:[0x5b768c]
        mov dword ptr [edx + 0x4], ebx
        mov ebx, dword ptr ds:[0x5b7690]
        mov dword ptr [edx + 0x8], ebx
        mov dword ptr [eax - 0x1c], 0x0
        mov dword ptr [eax - 0x18], 0x0
        jnz L_4a3f83
        mov ebx, dword ptr [esp + 0x74]
    L_4a3fb8:
        push 0x0
        jmp L_4a3ffe
    L_4a3fbc:
        test ecx, ecx
        jbe L_4a3ffc
        lea eax, dword ptr [esp + 0xd0]
    L_4a3fc7:
        mov ebx, dword ptr ds:[0x5b7688]
        lea edx, dword ptr [eax + 0x4]
        add eax, 0x1c
        mov dword ptr [edx], ebx
        mov ebx, dword ptr ds:[0x5b768c]
        mov dword ptr [edx + 0x4], ebx
        mov ebx, dword ptr ds:[0x5b7690]
        mov dword ptr [edx + 0x8], ebx
        mov edx, dword ptr [edi + 0x2c]
        mov dword ptr [eax - 0x1c], edx
        xor edx, edx
        mov dword ptr [eax - 0xc], edx
        mov dword ptr [eax - 0x8], edx
        dec ecx
        jnz L_4a3fc7
        mov ebx, dword ptr [esp + 0x74]
    L_4a3ffc:
        push 0x1
    L_4a3ffe:
        lea eax, dword ptr [esp + 0xd0]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        mov eax, dword ptr [esp + 0x54]
        lea edx, dword ptr [esp + 0x70]
        push ecx
        mov ecx, dword ptr [esp + 0x1c]
        push edx
        push eax
        push ecx
        jmp L_4a403a
    L_4a401c:
        lea edx, dword ptr [esp + 0xcc]
        push 0x1
        lea eax, dword ptr [esp + 0x48]
        push edx
        mov edx, dword ptr [esp + 0x54]
        lea ecx, dword ptr [esp + 0x70]
        push eax
        mov eax, dword ptr [esp + 0x1c]
        push ecx
        push edx
        push eax
    L_4a403a:
        push ebx
        push edi
        push esi
        call fn_4a0eb0
        add esp, 0x24
    L_4a4045:
        lea eax, dword ptr [esi + 0x18]
        push ebp
        push eax
        mov dword ptr [esp + 0x80], 0x0
        mov edi, ebp
        call dword ptr [list_next]
        mov ebp, eax
        add esp, 0x8
        test ebp, ebp
        jnz L_4a4271
        mov eax, dword ptr [esi + 0xd8]
        test ah, 0x10
        jz L_4a4271
        lea ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [edi + 0x14]
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x28], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x2c]
        fld st
        fmul dword ptr [esp + 0x24]
        lea eax, dword ptr [esp + 0x3c]
        push eax
        fstp dword ptr [esp + 0x58]
        fld st
        fmul dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x5c]
        fmul dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x58]
        fchs
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x5c]
        fchs
        fstp dword ptr [esp + 0x44]
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x48]
        fstp st
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x40
        jz L_4a41e2
        fld dword ptr [esp + 0x20]
        fld st
        fmul dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x38]
        push ecx
        fstp dword ptr [esp + 0x54]
        fld st
        fmul dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x58]
        fmul dword ptr [esp + 0x2c]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x58]
        fchs
        fstp dword ptr [esp + 0x40]
        fchs
        fstp dword ptr [esp + 0x44]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a41e2
        fld dword ptr [esp + 0x24]
        fld st
        fmul dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x38]
        push edx
        fstp dword ptr [esp + 0x54]
        fld st
        fmul dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x58]
        fmul dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x54]
        fchs
        fstp dword ptr [esp + 0x3c]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x40]
        fchs
        fstp dword ptr [esp + 0x44]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a41e2
        fld dword ptr [esp + 0x28]
        fld st
        fmul dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x50]
        fld st
        fmul dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x50]
        fchs
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x54]
        fchs
        fstp dword ptr [esp + 0x3c]
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fstp dword ptr [esp + 0x40]
        fstp st
    L_4a41e2:
        mov ebx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x20]
        push eax
        push ecx
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        lea edx, dword ptr [esp + 0x44]
        lea eax, dword ptr [esp + 0x44]
        push edx
        push eax
        push ebx
        call dword ptr [matrix_transform_vec3_53c7d0]
        fld dword ptr [esp + 0x40]
        fmul dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x58]
        lea ecx, dword ptr [esp + 0xcc]
        lea edx, dword ptr [esp + 0x50]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        fsubp st(1), st
        push edx
        push eax
        push 0x5b76c0
        push esi
        fstp dword ptr [esp + 0xe0]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x6c]
        fld dword ptr [esp + 0x54]
        fmul dword ptr [esp + 0x64]
        fsubp st(1), st
        fstp dword ptr [esp + 0xe4]
        fld dword ptr [esp + 0x50]
        fmul dword ptr [esp + 0x64]
        fld dword ptr [esp + 0x4c]
        fmul dword ptr [esp + 0x68]
        fsubp st(1), st
        fstp dword ptr [esp + 0xe8]
        call draw_shaded_tris6_4a28f0
        add esp, 0x2c
    L_4a4271:
        mov ecx, dword ptr ds:[0x5b76f0]
        test ebp, ebp
        mov dword ptr ds:[0x5b7674], ecx
        jnz L_4a3893
    L_4a4285:
        mov eax, dword ptr [esi + 0xd8]
        test ah, 0x20
        jz L_4a4299
        push esi
        call dword ptr [send_1314_4a4300]
        add esp, 0x4
    L_4a4299:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x35c
        ret
    }
}
RE_HOOK(0x4a3780, spline_draw_4a3780, "81 ec 5c 03 00 00");

// ---- Welle 20, Paket 3: große Funktion als naked asm 1:1 ----
// Spline-Segment für 0x4a3780: Vektor (0, 0, -1) mit der obersten Matrix von 0x5d0760 transformieren, dann arg3
// Schritte: Punkte über 0x4a0dd0/0x4a0cf0 auswerten, Zweige nach den Flags arg1+0xd8 (u. a. vec3_normalize,
// fpu_cos/fpu_sin; bei Maske 0x802 arg1+0x64 bis +0x70 und +0x84 bis +0x90 mal arg4, +0x54 bis +0x60 und +0x74 bis
// +0x80 unverändert), Farbe aus vier Kanälen per __ftol zu einem Wort packen und über die Gerätemethode +0xd4 ausgeben.
// *arg7 wird am Anfang gelesen und am Ende zurückgeschrieben. x87/Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl
// für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix und call über Zeiger). __ftol (Original über Zeiger)
// wird wie im Original mit bis zu 6 Werten auf dem FPU-Stapel gerufen.
// FUNCTION: STTA 0x4a0eb0
__declspec(naked) void __cdecl fn_4a0eb0(void*, void*, uint32_t, float, int, float*, int*, void*, int) {
    __asm {
        sub esp, 0x40c
        mov eax, dword ptr [esp + 0x428]
        push 0x5d0760
        mov dword ptr [esp + 0x164], 0x0
        mov dword ptr [esp + 0x168], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x16c], 0xbf800000
        mov dword ptr [esp + 0x38], ecx
        call dword ptr [stack_top_53c8f0]
        lea edx, dword ptr [esp + 0x11c]
        lea ecx, dword ptr [esp + 0x164]
        push edx
        push ecx
        push eax
        call dword ptr [matrix_transform_vec3_53c7d0]
        fld dword ptr ds:[0x5b78e8]
        fsub dword ptr ds:[0x5b78ec]
        mov eax, dword ptr ds:[0x5b768c]
        mov edx, dword ptr ds:[0x5b7688]
        mov ecx, dword ptr ds:[0x5b7690]
        mov dword ptr [esp + 0x11c], eax
        mov eax, dword ptr [esp + 0x420]
        mov dword ptr [esp + 0x118], edx
        fmul dword ptr [esp + 0x42c]
        mov edx, dword ptr [eax + 0xd8]
        add esp, 0x10
        test dl, 0x1
        mov dword ptr [esp + 0x110], ecx
        fstp dword ptr [esp + 0x12c]
        jz L_4a0f6f
        fld dword ptr [eax + 0x30]
        fsub dword ptr [eax + 0x2c]
        fmul dword ptr [esp + 0x41c]
        fstp dword ptr [esp + 0x114]
        jmp L_4a0f7a
    L_4a0f6f:
        mov dword ptr [esp + 0x114], 0x0
    L_4a0f7a:
        test edx, 0x802
        jz L_4a106d
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x6c]
        mov ecx, dword ptr [eax + 0x5c]
        mov dword ptr [esp + 0xa8], ecx
        mov ecx, dword ptr [eax + 0x58]
        mov dword ptr [esp + 0xb8], ecx
        mov ecx, dword ptr [eax + 0x54]
        fstp dword ptr [esp + 0x134]
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x68]
        mov dword ptr [esp + 0xb0], ecx
        mov ecx, dword ptr [eax + 0x60]
        mov dword ptr [esp + 0xbc], ecx
        mov ecx, dword ptr [eax + 0x7c]
        mov dword ptr [esp + 0xd0], ecx
        mov ecx, dword ptr [eax + 0x78]
        fstp dword ptr [esp + 0x13c]
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x64]
        mov dword ptr [esp + 0xe4], ecx
        mov ecx, dword ptr [eax + 0x74]
        mov dword ptr [esp + 0x104], ecx
        mov ecx, dword ptr [eax + 0x80]
        mov dword ptr [esp + 0xd4], ecx
        fstp dword ptr [esp + 0x124]
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x70]
        fstp dword ptr [esp + 0x144]
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x8c]
        fstp dword ptr [esp + 0x128]
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x88]
        fstp dword ptr [esp + 0x138]
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x84]
        fstp dword ptr [esp + 0x140]
        fld dword ptr [esp + 0x41c]
        fmul dword ptr [eax + 0x90]
        fstp dword ptr [esp + 0x130]
    L_4a106d:
        mov ecx, dword ptr ds:[0x5b78ec]
        test dl, 0x40
        mov dword ptr [esp + 0xb4], ecx
        jz L_4a1095
        mov eax, dword ptr [esp + 0x414]
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x94], ecx
        jmp L_4a10a5
    L_4a1095:
        mov ecx, dword ptr [eax + 0xb8]
        mov eax, dword ptr [eax + 0x2c]
        mov dword ptr [esp + 0x94], ecx
    L_4a10a5:
        mov dword ptr [esp + 0xc], eax
        lea eax, dword ptr [esp + 0x16c]
        mov ecx, 0x18
    L_4a10b5:
        mov dword ptr [eax], 0x0
        add eax, 0x1c
        dec ecx
        jnz L_4a10b5
        fld dword ptr ds:[0x5b7688]
        fsub dword ptr ds:[0x5b76c0]
        fabs
        fcomp qword ptr ds:[0x55c7c8]
        fnstsw ax
        test ah, 0x1
        jz L_4a1116
        fld dword ptr ds:[0x5b768c]
        fsub dword ptr ds:[0x5b76c4]
        fabs
        fcomp qword ptr ds:[0x55c7c8]
        fnstsw ax
        test ah, 0x1
        jz L_4a1116
        fld dword ptr ds:[0x5b7690]
        fsub dword ptr ds:[0x5b76c8]
        fabs
        fcomp qword ptr ds:[0x55c7c8]
        fnstsw ax
        test ah, 0x1
        jnz L_4a2480
    L_4a1116:
        fld dword ptr ds:[0x5b78ec]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a115b
        test dl, 0x80
        jz L_4a1144
        mov edx, dword ptr ds:[0x5b78ec]
        lea ecx, dword ptr [esp + 0x108]
        push ecx
        push edx
        call spline_eval_4a0dd0
        jmp L_4a1158
    L_4a1144:
        mov ecx, dword ptr ds:[0x5b78ec]
        lea eax, dword ptr [esp + 0x108]
        push eax
        push ecx
        call spline_eval_4a0cf0
    L_4a1158:
        add esp, 0x8
    L_4a115b:
        mov eax, dword ptr [esp + 0x430]
        test eax, eax
        jz L_4a1187
        mov ecx, dword ptr [esp + 0x418]
        mov edx, dword ptr [esp + 0x41c]
        inc ecx
        mov eax, 0x1
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x418], ecx
        jmp L_4a118d
    L_4a1187:
        xor eax, eax
        mov dword ptr [esp + 0x30], eax
    L_4a118d:
        mov ecx, dword ptr [esp + 0x418]
        mov dword ptr [esp + 0xac], eax
        cmp eax, ecx
        jnc L_4a2473
        push ebx
        push ebp
        push esi
        push edi
    L_4a11a7:
        fld dword ptr [esp + 0xc4]
        mov esi, dword ptr [esp + 0x420]
        fadd dword ptr [esp + 0x13c]
        test byte ptr [esi + 0xd8], 0x80
        fstp dword ptr [esp + 0xc4]
        jz L_4a11e3
        mov ecx, dword ptr [esp + 0xc4]
        lea eax, dword ptr [esp + 0xd4]
        push eax
        push ecx
        call spline_eval_4a0dd0
        jmp L_4a11f8
    L_4a11e3:
        mov eax, dword ptr [esp + 0xc4]
        lea edx, dword ptr [esp + 0xd4]
        push edx
        push eax
        call spline_eval_4a0cf0
    L_4a11f8:
        fld dword ptr [esp + 0xdc]
        fsub dword ptr [esp + 0x120]
        add esp, 0x8
        lea ecx, dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0xd8]
        fsub dword ptr [esp + 0x11c]
        push ecx
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0xe0]
        fsub dword ptr [esp + 0x124]
        fstp dword ptr [esp + 0x3c]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a125f
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esp + 0x42c]
        fstp dword ptr [esp + 0x40]
        jmp L_4a2451
    L_4a125f:
        mov ebp, dword ptr [esp + 0x434]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [ebp + 0x8]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [ebp + 0x4]
        push ebp
        faddp st(1), st
        fld dword ptr [esp + 0x34]
        fmul dword ptr [ebp]
        faddp st(1), st
        fld st
        fmul dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0xb0]
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xb4]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [ebp]
        fsub dword ptr [esp + 0xb0]
        fstp dword ptr [ebp]
        fld dword ptr [ebp + 0x4]
        fsub dword ptr [esp + 0xb4]
        fstp dword ptr [ebp + 0x4]
        fld dword ptr [ebp + 0x8]
        fsub st, st(1)
        fstp dword ptr [ebp + 0x8]
        fstp st
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a1402
        fld dword ptr [esp + 0x30]
        fld st
        fmul dword ptr [esp + 0x30]
        push ebp
        fstp dword ptr [esp + 0xb0]
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xb4]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0xb0]
        fstp dword ptr [ebp]
        fld dword ptr [esp + 0xb4]
        fchs
        fstp dword ptr [ebp + 0x4]
        fchs
        fstp dword ptr [ebp + 0x8]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a1402
        fld dword ptr [esp + 0x34]
        fld st
        fmul dword ptr [esp + 0x30]
        push ebp
        fstp dword ptr [esp + 0xb0]
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xb4]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0xb0]
        fchs
        fstp dword ptr [ebp]
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esp + 0xb4]
        fstp dword ptr [ebp + 0x4]
        fchs
        fstp dword ptr [ebp + 0x8]
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a1402
        fld dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x30]
        push ebp
        fstp dword ptr [esp + 0xb0]
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0xb4]
        fmul dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0xb0]
        fchs
        fstp dword ptr [ebp]
        fld dword ptr [esp + 0xb4]
        fchs
        fstp dword ptr [ebp + 0x4]
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fstp dword ptr [ebp + 0x8]
        fstp st
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jz L_4a1402
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esp + 0x42c]
        fstp dword ptr [esp + 0x40]
        jmp L_4a2451
    L_4a1402:
        fld dword ptr [esp + 0x34]
        fmul dword ptr [ebp + 0x8]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [ebp + 0x4]
        test byte ptr [esi + 0xd8], 0x10
        fsubp st(1), st
        fstp dword ptr [esp + 0xe8]
        fld dword ptr [esp + 0x38]
        fmul dword ptr [ebp]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [ebp + 0x8]
        fsubp st(1), st
        fstp dword ptr [esp + 0xec]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [ebp + 0x4]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [ebp]
        fsubp st(1), st
        fstp dword ptr [esp + 0xf0]
        jz L_4a1465
        mov edx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [esp + 0x40]
        push edx
        push eax
        call mix_curve_4a2490
        fstp dword ptr [esp + 0x24]
        add esp, 0x8
    L_4a1465:
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [ebp]
        mov ecx, ebp
        mov ebx, dword ptr [esp + 0x430]
        xor edi, edi
        fstp dword ptr [ebp]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [ebp + 0x4]
        cmp ebx, edi
        fstp dword ptr [ebp + 0x4]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [ebp + 0x8]
        fstp dword ptr [ebp + 0x8]
        fld dword ptr [esp + 0xe8]
        fmul dword ptr [esp + 0x1c]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0xf8], edx
        fstp dword ptr [esp + 0xe8]
        fld dword ptr [esp + 0xec]
        fmul dword ptr [esp + 0x1c]
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0xfc], eax
        fstp dword ptr [esp + 0xec]
        fld dword ptr [esp + 0xf0]
        fmul dword ptr [esp + 0x1c]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x100], ecx
        fstp dword ptr [esp + 0xf0]
        jnz L_4a14fc
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0xdc]
        push edx
        push eax
        call ratio_bucket_4a24e0
        add esp, 0x8
        mov ebx, eax
    L_4a14fc:
        mov eax, dword ptr [esi + 0xc8]
        mov dword ptr [esp + 0x48], ebx
        cmp ebx, eax
        jnc L_4a1510
        mov ebx, eax
        mov dword ptr [esp + 0x48], ebx
    L_4a1510:
        mov eax, dword ptr [esi + 0xcc]
        cmp ebx, eax
        jbe L_4a1520
        mov ebx, eax
        mov dword ptr [esp + 0x48], ebx
    L_4a1520:
        mov dword ptr [esp + 0x158], ebx
        mov dword ptr [esp + 0x15c], edi
        fild qword ptr [esp + 0x158]
        cmp ebx, edi
        mov dword ptr [esp + 0x104], 0x0
        fdivr dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x3c]
        jbe L_4a184a
        mov ecx, dword ptr [esp + 0x43c]
        lea esi, dword ptr [esp + 0x190]
        fld dword ptr [esp + 0xf8]
        fld dword ptr [esp + 0xfc]
        fld dword ptr [esp + 0x100]
        add ecx, 0x14
        mov dword ptr [esp + 0x20], ecx
    L_4a157c:
        test edi, edi
        mov dword ptr [esi - 0x14], 0x0
        jz L_4a1692
        fstp st
        fstp st
        cmp ebx, 0xc
        fstp st
        jnc L_4a15b5
        lea edx, dword ptr [ebx + ebx*2 - 0x9]
        lea eax, dword ptr [edi + edx*4]
        shl eax, 0x2
        mov ecx, dword ptr [eax + 0x5b7704]
        fld dword ptr [eax + 0x5b7494]
        mov dword ptr [esp + 0xd0], ecx
        jmp L_4a1607
    L_4a15b5:
        fld dword ptr [esp + 0x3c]
        fmul dword ptr ds:[0x55c47c]
        mov dword ptr [esp + 0x168], edi
        mov dword ptr [esp + 0x16c], 0x0
        fild qword ptr [esp + 0x168]
        fmul st, st(1)
        fstp dword ptr [esp + 0xa0]
        mov edx, dword ptr [esp + 0xa0]
        fstp st
        push edx
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esp + 0xa4]
        fstp dword ptr [esp + 0xd4]
        push eax
        call dword ptr [fpu_sin]
        add esp, 0x8
    L_4a1607:
        fld dword ptr [esp + 0xd0]
        fmul dword ptr [ebp]
        fstp dword ptr [esp + 0xf8]
        fld dword ptr [esp + 0xd0]
        fmul dword ptr [ebp + 0x4]
        fstp dword ptr [esp + 0xfc]
        fld dword ptr [esp + 0xd0]
        fmul dword ptr [ebp + 0x8]
        fstp dword ptr [esp + 0x100]
        fld st
        fmul dword ptr [esp + 0xe8]
        fstp dword ptr [esp + 0x108]
        fld st
        fmul dword ptr [esp + 0xec]
        fstp dword ptr [esp + 0x10c]
        fmul dword ptr [esp + 0xf0]
        fstp dword ptr [esp + 0x110]
        fld dword ptr [esp + 0x108]
        fadd dword ptr [esp + 0xf8]
        fld dword ptr [esp + 0x10c]
        fadd dword ptr [esp + 0xfc]
        fld dword ptr [esp + 0x110]
        fadd dword ptr [esp + 0x100]
    L_4a1692:
        fld st(2)
        fadd dword ptr [esp + 0xd4]
        fstp dword ptr [esp + 0x108]
        fld st(1)
        fadd dword ptr [esp + 0xd8]
        mov ecx, dword ptr [esp + 0x108]
        mov dword ptr [esi - 0xc], ecx
        fstp dword ptr [esp + 0x10c]
        mov edx, dword ptr [esp + 0x10c]
        fld st
        fadd dword ptr [esp + 0xdc]
        mov dword ptr [esi - 0x8], edx
        fstp dword ptr [esp + 0x110]
        mov eax, dword ptr [esp + 0x110]
        mov dword ptr [esi - 0x4], eax
        mov eax, dword ptr [esp + 0xbc]
        test eax, eax
        jnz L_4a16f5
        mov ecx, dword ptr ds:[0x5b76f0]
        mov dword ptr [esi], ecx
        jmp L_4a1709
    L_4a16f5:
        mov edx, dword ptr [esp + 0x20]
        fld dword ptr ds:[0x5b78e4]
        fadd dword ptr [edx]
        fst dword ptr [esi]
        fstp dword ptr ds:[0x5b7674]
    L_4a1709:
        fld dword ptr [esp + 0x3c]
        mov eax, dword ptr [esp + 0x104]
        mov ecx, dword ptr [esp + 0x420]
        fadd dword ptr [esp + 0x104]
        mov dword ptr [esi + 0x4], eax
        mov eax, dword ptr [ecx + 0xd8]
        test ah, 0x8
        fstp dword ptr [esp + 0x104]
        jnz L_4a1746
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [esi - 0x10], edx
        jmp L_4a182d
    L_4a1746:
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [esp + 0x1c]
        fld st
        fmulp st(4), st
        fld st
        fmulp st(3), st
        fmulp st(1), st
        fld st
        fmul dword ptr ds:[0x5b7700]
        fld st(2)
        fmul dword ptr ds:[0x5b76fc]
        faddp st(1), st
        fld st(3)
        fmul dword ptr ds:[0x5b76f8]
        faddp st(1), st
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a1794
        mov eax, dword ptr [esp + 0xa4]
        fstp st
        mov dword ptr [esi - 0x10], eax
        jmp L_4a182d
    L_4a1794:
        fchs
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4a17ab
        fstp st
        fld dword ptr ds:[0x55c30c]
    L_4a17ab:
        fld dword ptr ds:[0x55c30c]
        fsub st, st(1)
        fld st
        fmul dword ptr [esp + 0xcc]
        fld st(2)
        fmul dword ptr [esp + 0xe4]
        faddp st(1), st
        call dword ptr [__ftol]
        fld st
        fmul dword ptr [esp + 0xc0]
        fld st(2)
        fmul dword ptr [esp + 0x114]
        mov ebx, eax
        shl ebx, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        fld st
        fmul dword ptr [esp + 0xc8]
        fld st(2)
        fmul dword ptr [esp + 0xf4]
        or ebx, eax
        shl ebx, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        fmul dword ptr [esp + 0xb8]
        fxch st(1)
        fmul dword ptr [esp + 0xe0]
        or ebx, eax
        shl ebx, 0x8
        faddp st(1), st
        call dword ptr [__ftol]
        or ebx, eax
        mov dword ptr [esi - 0x10], ebx
        mov ebx, dword ptr [esp + 0x48]
    L_4a182d:
        mov edx, dword ptr [esp + 0x20]
        inc edi
        add edx, 0x1c
        add esi, 0x1c
        cmp edi, ebx
        mov dword ptr [esp + 0x20], edx
        jc L_4a157c
        fstp st
        fstp st
        fstp st
    L_4a184a:
        mov ecx, dword ptr [esp + 0x420]
        mov ebp, dword ptr [ecx + 0xd8]
        test ebp, 0x8000
        jz L_4a18fa
        fld dword ptr [esp + 0xdc]
        fadd dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0xdc]
        fsub dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x3c]
        fsub dword ptr [esp + 0x3c]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_4a18b3
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0x164], 0x0
        shr edx, 0x18
        mov dword ptr [esp + 0x160], edx
        fidivr dword ptr [esp + 0x160]
        jmp L_4a18bb
    L_4a18b3:
        fstp st
        fld dword ptr ds:[0x55c324]
    L_4a18bb:
        test ebx, ebx
        jbe L_4a18f8
        lea esi, dword ptr [esp + 0x180]
        mov edi, ebx
    L_4a18c8:
        fld dword ptr [esi + 0xc]
        fsub dword ptr [esp + 0x3c]
        fmul st, st(1)
        call dword ptr [__ftol]
        cmp eax, 0xff
        jbe L_4a18e2
        mov eax, 0xff
    L_4a18e2:
        mov ecx, dword ptr [esi]
        add esi, 0x1c
        and ecx, 0xffffff
        shl eax, 0x18
        or ecx, eax
        dec edi
        mov dword ptr [esi - 0x1c], ecx
        jnz L_4a18c8
    L_4a18f8:
        fstp st
    L_4a18fa:
        mov eax, dword ptr [esp + 0x44]
        cmp ebx, eax
        jnc L_4a1904
        mov eax, ebx
    L_4a1904:
        mov ecx, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0xa0], eax
        test ecx, ecx
        jz L_4a22e2
        test eax, eax
        jz L_4a22e2
        mov ecx, dword ptr [esp + 0x440]
        test ecx, ecx
        jnz L_4a1939
        test ebp, 0x200
        jnz L_4a22e2
    L_4a1939:
        dec eax
        test eax, eax
        jbe L_4a1b8d
        mov ecx, dword ptr [esp + 0x43c]
        lea ebp, dword ptr [esp + 0x198]
        mov dword ptr [esp + 0x3c], eax
        lea edx, dword ptr [ecx + 0x1c]
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x198]
        sub ecx, edx
        mov dword ptr [esp + 0xa8], ecx
    L_4a196b:
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x4c]
        lea ebx, dword ptr [eax + ebp*1]
        mov esi, ebx
        rep movsd
        lea esi, dword ptr [ebp - 0x1c]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x68]
        rep movsd
        mov ecx, 0x7
        mov esi, ebp
        lea edi, dword ptr [esp + 0x84]
        rep movsd
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x5c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a1a72
        mov eax, dword ptr [esp + 0x420]
        lea ecx, dword ptr [esp + 0x128]
        push -0x1
        push ecx
        mov edx, dword ptr [eax + 0xd0]
        lea ecx, dword ptr [esp + 0x54]
        mov eax, dword ptr [eax + edx*4 + 0x8]
        mov edx, dword ptr ds:[0x5b78f0]
        push eax
        mov eax, dword ptr ds:[0x5b7678]
        push 0x1
        push 0x3
        push ecx
        push edx
        call dword ptr [eax + 0xd4]
        add esp, 0x1c
    L_4a1a72:
        mov ecx, 0x7
        mov esi, ebx
        lea edi, dword ptr [esp + 0x4c]
        rep movsd
        mov ecx, 0x7
        mov esi, ebp
        lea edi, dword ptr [esp + 0x68]
        rep movsd
        mov esi, dword ptr [esp + 0x20]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x84]
        rep movsd
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x5c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a1b70
        mov eax, dword ptr [esp + 0x420]
        lea ecx, dword ptr [esp + 0x128]
        push -0x1
        push ecx
        mov edx, dword ptr [eax + 0xd0]
        lea ecx, dword ptr [esp + 0x54]
        mov eax, dword ptr [eax + edx*4 + 0x8]
        mov edx, dword ptr ds:[0x5b78f0]
        push eax
        mov eax, dword ptr ds:[0x5b7678]
        push 0x1
        push 0x3
        push ecx
        push edx
        call dword ptr [eax + 0xd4]
        add esp, 0x1c
    L_4a1b70:
        mov ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x3c]
        add ebp, 0x1c
        add ecx, 0x1c
        dec eax
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x3c], eax
        jnz L_4a196b
    L_4a1b8d:
        mov ebx, dword ptr [esp + 0x48]
        mov edx, dword ptr [esp + 0x44]
        cmp ebx, edx
        jnz L_4a1daa
        mov ecx, dword ptr [esp + 0xa0]
        lea edi, dword ptr [esp + 0x4c]
        lea eax, dword ptr [ecx*8]
        sub eax, ecx
        mov ecx, dword ptr [esp + 0x43c]
        shl eax, 0x2
        lea ebp, dword ptr [eax + ecx*1 - 0x1c]
        mov ecx, 0x7
        mov esi, ebp
        rep movsd
        lea esi, dword ptr [esp + eax*1 + 0x160]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x68]
        rep movsd
        mov ecx, 0x7
        lea esi, dword ptr [esp + 0x17c]
        lea edi, dword ptr [esp + 0x84]
        rep movsd
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x184]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x188]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18c]
        fsub dword ptr [esp + 0x5c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a1cc2
        mov eax, dword ptr [esp + 0x420]
        lea edx, dword ptr [esp + 0x128]
        push -0x1
        push edx
        mov ecx, dword ptr [eax + 0xd0]
        mov edx, dword ptr [eax + ecx*4 + 0x8]
        mov ecx, dword ptr ds:[0x5b78f0]
        push edx
        mov edx, dword ptr ds:[0x5b7678]
        push 0x1
        lea eax, dword ptr [esp + 0x5c]
        push 0x3
        push eax
        push ecx
        call dword ptr [edx + 0xd4]
        add esp, 0x1c
    L_4a1cc2:
        mov ecx, 0x7
        mov esi, ebp
        lea edi, dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x184]
        rep movsd
        mov ecx, 0x7
        lea esi, dword ptr [esp + 0x17c]
        lea edi, dword ptr [esp + 0x68]
        rep movsd
        mov esi, dword ptr [esp + 0x43c]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x84]
        rep movsd
        fsub dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x188]
        fsub dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x18c]
        fsub dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x5c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a22e2
        lea eax, dword ptr [esp + 0x128]
        push -0x1
        push eax
        jmp L_4a2010
    L_4a1daa:
        jbe L_4a2043
        lea eax, dword ptr [edx - 0x1]
        cmp eax, ebx
        jnc L_4a1f20
        mov esi, dword ptr [esp + 0x43c]
        lea ecx, dword ptr [edx*8]
        sub ecx, edx
        lea ecx, dword ptr [esi + ecx*4 - 0x1c]
        mov dword ptr [esp + 0xa8], ecx
        lea ecx, dword ptr [eax*8]
        sub ecx, eax
        lea ecx, dword ptr [esp + ecx*4 + 0x17c]
        mov dword ptr [esp + 0x20], ecx
    L_4a1dea:
        lea ebp, dword ptr [eax + 0x1]
        mov eax, ebp
        cmp eax, ebx
        jnz L_4a1df5
        xor eax, eax
    L_4a1df5:
        mov esi, dword ptr [esp + 0xa8]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x4c]
        rep movsd
        mov esi, dword ptr [esp + 0x20]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x68]
        rep movsd
        lea ecx, dword ptr [eax*8]
        lea edi, dword ptr [esp + 0x84]
        sub ecx, eax
        lea esi, dword ptr [esp + ecx*4 + 0x17c]
        mov ecx, 0x7
        rep movsd
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x5c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a1f0b
        mov eax, dword ptr [esp + 0x420]
        lea edx, dword ptr [esp + 0x128]
        push -0x1
        push edx
        mov ecx, dword ptr [eax + 0xd0]
        mov edx, dword ptr [eax + ecx*4 + 0x8]
        mov ecx, dword ptr ds:[0x5b78f0]
        push edx
        mov edx, dword ptr ds:[0x5b7678]
        push 0x1
        lea eax, dword ptr [esp + 0x5c]
        push 0x3
        push eax
        push ecx
        call dword ptr [edx + 0xd4]
        mov edx, dword ptr [esp + 0x60]
        add esp, 0x1c
    L_4a1f0b:
        mov esi, dword ptr [esp + 0x20]
        mov eax, ebp
        add esi, 0x1c
        cmp eax, ebx
        mov dword ptr [esp + 0x20], esi
        jc L_4a1dea
    L_4a1f20:
        mov eax, dword ptr [esp + 0x43c]
        lea ecx, dword ptr [edx*8]
        sub ecx, edx
        lea edi, dword ptr [esp + 0x4c]
        fld dword ptr [esp + 0x184]
        lea esi, dword ptr [eax + ecx*4 - 0x1c]
        mov ecx, 0x7
        rep movsd
        mov ecx, 0x7
        lea esi, dword ptr [esp + 0x17c]
        lea edi, dword ptr [esp + 0x68]
        rep movsd
        mov ecx, 0x7
        mov esi, eax
        lea edi, dword ptr [esp + 0x84]
        rep movsd
        fsub dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x188]
        fsub dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x18c]
        fsub dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x5c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a22e2
        lea edx, dword ptr [esp + 0x128]
        push -0x1
        push edx
    L_4a2010:
        mov eax, dword ptr [esp + 0x428]
        mov ecx, dword ptr [eax + 0xd0]
        mov edx, dword ptr [eax + ecx*4 + 0x8]
        mov ecx, dword ptr ds:[0x5b78f0]
        push edx
        mov edx, dword ptr ds:[0x5b7678]
        push 0x1
        lea eax, dword ptr [esp + 0x5c]
        push 0x3
        push eax
        push ecx
        call dword ptr [edx + 0xd4]
        jmp L_4a22df
    L_4a2043:
        lea eax, dword ptr [ebx - 0x1]
        cmp eax, edx
        jnc L_4a21ab
        lea ecx, dword ptr [ebx*8]
        sub ecx, ebx
        lea edx, dword ptr [esp + ecx*4 + 0x160]
        lea ecx, dword ptr [eax*8]
        mov dword ptr [esp + 0xa8], edx
        mov edx, dword ptr [esp + 0x43c]
        sub ecx, eax
        lea ebp, dword ptr [edx + ecx*4]
    L_4a2078:
        mov ecx, dword ptr [esp + 0x44]
        lea ebx, dword ptr [eax + 0x1]
        mov eax, ebx
        cmp eax, ecx
        jnz L_4a2087
        xor eax, eax
    L_4a2087:
        mov edx, dword ptr [esp + 0x43c]
        lea ecx, dword ptr [eax*8]
        sub ecx, eax
        lea edi, dword ptr [esp + 0x4c]
        lea esi, dword ptr [edx + ecx*4]
        mov ecx, 0x7
        rep movsd
        mov ecx, 0x7
        mov esi, ebp
        lea edi, dword ptr [esp + 0x68]
        rep movsd
        mov esi, dword ptr [esp + 0xa8]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x84]
        rep movsd
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x54]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x58]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x5c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fmul dword ptr [esp + 0x5c]
        fld dword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x58]
        faddp st(1), st
        fld dword ptr [esp + 0x24]
        fmul dword ptr [esp + 0x54]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a219a
        lea eax, dword ptr [esp + 0x128]
        push -0x1
        push eax
        mov eax, dword ptr [esp + 0x428]
        mov ecx, dword ptr [eax + 0xd0]
        mov edx, dword ptr [eax + ecx*4 + 0x8]
        mov ecx, dword ptr ds:[0x5b78f0]
        push edx
        mov edx, dword ptr ds:[0x5b7678]
        push 0x1
        lea eax, dword ptr [esp + 0x5c]
        push 0x3
        push eax
        push ecx
        call dword ptr [edx + 0xd4]
        add esp, 0x1c
    L_4a219a:
        mov ecx, dword ptr [esp + 0x44]
        mov eax, ebx
        add ebp, 0x1c
        cmp eax, ecx
        jc L_4a2078
    L_4a21ab:
        mov ebx, dword ptr [esp + 0x48]
        mov ecx, 0x7
        lea esi, dword ptr [esp + 0x17c]
        lea edi, dword ptr [esp + 0x4c]
        rep movsd
        mov esi, dword ptr [esp + 0x43c]
        lea eax, dword ptr [ebx*8]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x68]
        sub eax, ebx
        rep movsd
        lea esi, dword ptr [esp + eax*4 + 0x160]
        mov ecx, 0x7
        lea edi, dword ptr [esp + 0x84]
        rep movsd
        fld dword ptr [esp + 0x70]
        fsub dword ptr [esp + 0x184]
        fld dword ptr [esp + 0x74]
        fsub dword ptr [esp + 0x188]
        fld dword ptr [esp + 0x78]
        fsub dword ptr [esp + 0x18c]
        fld dword ptr [esp + 0x8c]
        fsub dword ptr [esp + 0x184]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x90]
        fsub dword ptr [esp + 0x188]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x94]
        fsub dword ptr [esp + 0x18c]
        fld st
        fmul st, st(3)
        fld dword ptr [esp + 0x14]
        fmul st, st(3)
        fsubp st(1), st
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x10]
        fmul st, st(2)
        fxch st(1)
        fmul st, st(4)
        fsubp st(1), st
        fstp dword ptr [esp + 0x28]
        fstp st
        fld dword ptr [esp + 0x14]
        fmulp st(2), st
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fsubp st(2), st
        fstp st
        fld dword ptr [esp + 0x18c]
        fmul st, st(1)
        fld dword ptr [esp + 0x188]
        fmul dword ptr [esp + 0x28]
        faddp st(1), st
        fld dword ptr [esp + 0x184]
        fmul dword ptr [esp + 0x24]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        fstp st
        jnz L_4a22e2
        mov eax, dword ptr [esp + 0x420]
        lea ecx, dword ptr [esp + 0x128]
        push -0x1
        push ecx
        mov edx, dword ptr [eax + 0xd0]
        lea ecx, dword ptr [esp + 0x54]
        mov eax, dword ptr [eax + edx*4 + 0x8]
        mov edx, dword ptr ds:[0x5b78f0]
        push eax
        mov eax, dword ptr ds:[0x5b7678]
        push 0x1
        push 0x3
        push ecx
        push edx
        call dword ptr [eax + 0xd4]
    L_4a22df:
        add esp, 0x1c
    L_4a22e2:
        test ebx, ebx
        jbe L_4a2305
        mov edi, dword ptr [esp + 0x43c]
        lea ecx, dword ptr [ebx*8]
        sub ecx, ebx
        lea esi, dword ptr [esp + 0x17c]
        shl ecx, 0x2
        shr ecx, 0x2
        rep movsd
    L_4a2305:
        fld dword ptr [esp + 0x40]
        mov ecx, dword ptr [esp + 0x420]
        mov dword ptr [esp + 0x44], ebx
        fadd dword ptr [esp + 0x42c]
        test dword ptr [ecx + 0xd8], 0x802
        fstp dword ptr [esp + 0x40]
        jz L_4a2418
        fld dword ptr [esp + 0x134]
        fadd dword ptr [esp + 0xc0]
        fstp dword ptr [esp + 0xc0]
        fld dword ptr [esp + 0x14c]
        fadd dword ptr [esp + 0xc8]
        fstp dword ptr [esp + 0xc8]
        fld dword ptr [esp + 0x144]
        fadd dword ptr [esp + 0xb8]
        fstp dword ptr [esp + 0xb8]
        fld dword ptr [esp + 0x154]
        fadd dword ptr [esp + 0xcc]
        fst dword ptr [esp + 0xcc]
        call dword ptr [__ftol]
        fld dword ptr [esp + 0xc0]
        mov esi, eax
        shl esi, 0x8
        call dword ptr [__ftol]
        fld dword ptr [esp + 0xc8]
        or esi, eax
        shl esi, 0x8
        call dword ptr [__ftol]
        fld dword ptr [esp + 0xb8]
        or esi, eax
        shl esi, 0x8
        call dword ptr [__ftol]
        fld dword ptr [esp + 0x150]
        fadd dword ptr [esp + 0x114]
        or esi, eax
        mov dword ptr [esp + 0xa4], esi
        fstp dword ptr [esp + 0x114]
        fld dword ptr [esp + 0x148]
        fadd dword ptr [esp + 0xf4]
        fstp dword ptr [esp + 0xf4]
        fld dword ptr [esp + 0x138]
        fadd dword ptr [esp + 0xe0]
        fstp dword ptr [esp + 0xe0]
        fld dword ptr [esp + 0x140]
        fadd dword ptr [esp + 0xe4]
        fstp dword ptr [esp + 0xe4]
    L_4a2418:
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x124]
        mov edx, dword ptr [esp + 0xd4]
        mov eax, dword ptr [esp + 0xd8]
        mov ecx, dword ptr [esp + 0xdc]
        mov dword ptr [esp + 0x118], edx
        mov dword ptr [esp + 0x11c], eax
        mov dword ptr [esp + 0x120], ecx
        fstp dword ptr [esp + 0x1c]
    L_4a2451:
        mov eax, dword ptr [esp + 0xbc]
        mov ecx, dword ptr [esp + 0x428]
        inc eax
        cmp eax, ecx
        mov dword ptr [esp + 0xbc], eax
        jc L_4a11a7
        pop edi
        pop esi
        pop ebp
        pop ebx
    L_4a2473:
        mov eax, dword ptr [esp + 0x428]
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [eax], edx
    L_4a2480:
        add esp, 0x40c
        ret
    }
}
RE_HOOK(0x4a0eb0, fn_4a0eb0, "81 ec 0c 04 00 00");
