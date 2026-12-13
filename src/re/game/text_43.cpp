// Nachbauten aus dem Adressbereich 0x430000 bis 0x43ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>
#include <cstring>
#include "switch_tables.h"

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const list_delete = re::orig<int __cdecl(void*)>(0x53c010);
}  // namespace

// FUNCTION: STTA 0x4309b0
void* __cdecl set_defaults_4309b0(void* p) {
    uint32_t flags = at<uint32_t>(p, 0);
    at<uint32_t>(p, 0x50) = 0xbe4ccccd;
    flags |= 0x400;
    at<uint32_t>(p, 0x54) = 0x3e99999a;
    at<uint32_t>(p, 0) = flags;
    at<int>(p, 0xa4) = 0;
    return p;
}
RE_HOOK(0x4309b0, set_defaults_4309b0, "8b 44 24 04 8b 08");

// Zähler +0xf8 bei Typ 0x21 um 1 erhöhen, ab 4 zurück auf 1.
// FUNCTION: STTA 0x433e80
void* __cdecl cycle_counter_433e80(void* p) {
    if (at<int>(p, 0x38) == 0x21) {
        int v = at<int>(p, 0xf8) + 1;
        at<int>(p, 0xf8) = v;
        if (v >= 4) at<int>(p, 0xf8) = 1;
    }
    return p;
}
RE_HOOK(0x433e80, cycle_counter_433e80, "8b 44 24 04 83 78 38 21");

// FUNCTION: STTA 0x4392a0
int __cdecl list_delete_wrapped_4392a0(void* node) {
    engine_noop();
    int r = list_delete(node);
    engine_noop();
    return r;
}
RE_HOOK(0x4392a0, list_delete_wrapped_4392a0, "56 e8 1a 63 10 00");

// Gibt *p zurück (EAX nach dem Original).
// FUNCTION: STTA 0x43ce30
int __cdecl reset_state_43ce30(int* p) {
    p[0xb] = 0;
    p[0xc] = 0;
    p[3] = 0;
    at<float>(reinterpret_cast<void*>(p[0]), 0x88) = 60.0f;  // 0x42700000
    at<uint32_t>(reinterpret_cast<void*>(p[0]), 0x18) &= 0xffbfffff;
    return p[0];
}
RE_HOOK(0x43ce30, reset_state_43ce30, "8b 44 24 04 33 c9");

// FUNCTION: STTA 0x43d690
int __cdecl input_dispatch_21c_43d690(int, void* b) {
    return input_dispatch(at<int>(b, 0xcc), 0x21c, nullptr, nullptr);
}
RE_HOOK(0x43d690, input_dispatch_21c_43d690, "8b 44 24 08 6a 00");

namespace {
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
float& g_volume_min = re::global<float>(0x55c324);
}  // namespace

// Differenz b - a, auf einen Wertebereich um 0 gefaltet (x87 bitgleich, Rückgabe in ST0).
// FUNCTION: STTA 0x430360
__declspec(naked) float __cdecl delta_wrap_430360(float a, float b) {
    __asm {
        fld dword ptr [esp + 8]
        fsub dword ptr [esp + 4]
        mov ecx, 0x55c324
        fcom dword ptr [ecx]
        fnstsw ax
        test ah, 1
        jnz Lneg
        mov ecx, 0x55c338
        fcom dword ptr [ecx]
        fnstsw ax
        test ah, 0x41
        jnz Ldone
        mov ecx, 0x55c47c
        fsub dword ptr [ecx]
        ret
    Lneg:
        mov ecx, 0x55c4e8
        fcom dword ptr [ecx]
        fnstsw ax
        test ah, 1
        jz Ldone
        mov ecx, 0x55c47c
        fadd dword ptr [ecx]
    Ldone:
        ret
    }
}
RE_HOOK(0x430360, delta_wrap_430360, "d9 44 24 08 d8 64 24 04");

// Drei Werte von q nach p+0x90 kopieren, +0xbc = 2.
// FUNCTION: STTA 0x430e90
void* __cdecl copy_vec3_to_90_430e90(void* p, const int* q) {
    at<int>(p, 0x90) = q[0];
    at<int>(p, 0x94) = q[1];
    at<int>(p, 0xbc) = 2;
    at<int>(p, 0x98) = q[2];
    return p;
}
RE_HOOK(0x430e90, copy_vec3_to_90_430e90, "8b 44 24 04 8b 54 24 08 56 8b 32");

// Eintrag zu id: Tabelle der Kennungen ab +0x38 (Anzahl +0x2c), Ergebnis Adresse +0x128 + 12 * Index, sonst 0.
// FUNCTION: STTA 0x431450
void* __cdecl table_entry_128_431450(void* p, int id) {
    uint32_t count = at<uint32_t>(p, 0x2c);
    for (uint32_t i = 0; i < count; ++i)
        if ((&at<int>(p, 0x38))[i] == id) return &at<uint8_t>(p, 0x128 + static_cast<int>(i) * 12);
    return nullptr;
}
RE_HOOK(0x431450, table_entry_128_431450, "56 8b 74 24 08 33 c0 57 8b 56 2c");

// FUNCTION: STTA 0x431490
void* __cdecl table_entry_74_431490(void* p, int id) {
    uint32_t count = at<uint32_t>(p, 0x2c);
    for (uint32_t i = 0; i < count; ++i)
        if ((&at<int>(p, 0x38))[i] == id) return &at<uint8_t>(p, 0x74 + static_cast<int>(i) * 12);
    return nullptr;
}
RE_HOOK(0x431490, table_entry_74_431490, "56 8b 74 24 08 33 c0 57 8b 56 2c");

// Bei Treffer Bit 0 im Eintrag +0x1dc setzen und +0x24 = 0. Ergebnis: Index (bzw. Anzahl, wenn nicht gefunden).
// FUNCTION: STTA 0x4314d0
uint32_t __cdecl table_mark_1dc_4314d0(void* p, int id) {
    uint32_t count = at<uint32_t>(p, 0x2c);
    uint32_t i = 0;
    for (; i < count; ++i) {
        if ((&at<int>(p, 0x38))[i] == id) {
            (&at<uint32_t>(p, 0x1dc))[i] |= 1;
            at<int>(p, 0x24) = 0;
            return i;
        }
    }
    return i;
}
RE_HOOK(0x4314d0, table_mark_1dc_4314d0, "56 8b 74 24 08 33 c0 57 8b 56 2c");

// Ziel +0xdc: Nachricht 0x22b, danach +0xdc = 0.
// FUNCTION: STTA 0x434c90
int __cdecl dispatch_22b_clear_dc_434c90(void* p) {
    int r = 0;
    void* t = send_11a_49ad60(at<int>(p, 0xdc));
    if (t) r = input_dispatch(at<int>(t, 0xcc), 0x22b, nullptr, nullptr);
    at<int>(p, 0xdc) = 0;
    return r;
}
RE_HOOK(0x434c90, dispatch_22b_clear_dc_434c90, "56 8b 74 24 08 8b 86 dc 00 00 00");

// Nachricht 0x123; Ergebnis 1, wenn +0xb4 größer als +0xc0.
// FUNCTION: STTA 0x43b3c0
int __cdecl dispatch_123_cmp_43b3c0(void* p) {
    input_dispatch(global_5b7ec4_get(), 0x123, at<void*>(at<void*>(p, 0), 0x14), nullptr);
    return at<float>(p, 0xb4) > at<float>(p, 0xc0) ? 1 : 0;
}
RE_HOOK(0x43b3c0, dispatch_123_cmp_43b3c0, "56 8b 74 24 08 6a 00 8b 06");

// Zustand 0xb setzen (Bit 0 in +0x58), wenn nicht schon 0xb/0xc und (+0x2c)->+0x84 nicht über g_volume_min liegt.
// FUNCTION: STTA 0x43dce0
int __cdecl enter_state_b_43dce0(void* p) {
    int st = at<int>(p, 0x60);
    if (st == 0xb || st == 0xc) return 0;
    if (at<float>(at<void*>(p, 0x2c), 0x84) > g_volume_min) return 0;
    at<uint32_t>(p, 0x58) |= 1;
    at<int>(p, 0x60) = 0xb;
    return 1;
}
RE_HOOK(0x43dce0, enter_state_b_43dce0, "8b 4c 24 04 8b 41 60 83 f8 0b");

// Einer der 25 Einträge ab (+0x100)->+0x234 ungleich 0.
// FUNCTION: STTA 0x43e200
int __cdecl any_nonzero_234_43e200(void* p) {
    int* q = &at<int>(at<void*>(p, 0x100), 0x234);
    for (int i = 0; i < 0x19; ++i)
        if (q[i] != 0) return 1;
    return 0;
}
RE_HOOK(0x43e200, any_nonzero_234_43e200, "8b 44 24 04 8b 88 00 01 00 00");

// Index von v in der Tabelle ab +0x48 (Anzahl +0x98), sonst -1.
// FUNCTION: STTA 0x43f910
int __cdecl table_index_48_43f910(void* p, int v) {
    int n = at<int>(p, 0x98);
    for (int i = 0; i < n; ++i)
        if ((&at<int>(p, 0x48))[i] == v) return i;
    return -1;
}
RE_HOOK(0x43f910, table_index_48_43f910, "8b 4c 24 04 33 c0 56");

namespace {
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_first_slot_439440 = re::orig<void* __cdecl(void*, int)>(0x439440);
auto* const list_next_slot_439460 = re::orig<void* __cdecl(void*, void*, int)>(0x439460);
const float& g_float_55c310 = re::global<const float>(0x55c310);
const float& g_float_55c3b0 = re::global<const float>(0x55c3b0);
const float& g_float_55c3bc = re::global<const float>(0x55c3bc);
void* as_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
}  // namespace

// Ambush-Zone: setzt Bit 4 in +0xc, sobald alle Einträge ab +0x1dc (Anzahl +0x2c) Bit 1 haben; fehlt einer und +0x24 >
// Schwelle, wird geloggt.
// FUNCTION: STTA 0x431cd0
void __cdecl ambush_zone_check_431cd0(void* obj) {
    unsigned flags = at<unsigned>(obj, 0xc);
    if (flags & 4) return;
    unsigned n = at<unsigned>(obj, 0x2c);
    for (unsigned i = 0; i < n; ++i) {
        if (!(at<uint8_t>(obj, 0x1dc + 4 * i) & 1)) {
            if (!(at<float>(obj, 0x24) > g_float_55c310)) return;
            bt_log(reinterpret_cast<const char*>(0x5636e4));
            at<unsigned>(obj, 0xc) |= 4;
            return;
        }
    }
    at<unsigned>(obj, 0xc) = flags | 4;
}
RE_HOOK(0x431cd0, ambush_zone_check_431cd0, "53 56 8b 74 24 0c 8b 5e 0c");

// Nachricht 0x335 an das Objekt jeder Kennung ab +0x38 (Anzahl +0x2c), ohne Objekt wird geloggt.
// FUNCTION: STTA 0x431d30
void __cdecl ambush_zone_send_335_431d30(void* obj, int arg) {
    unsigned n = at<unsigned>(obj, 0x2c);
    for (unsigned i = 0; i < n; ++i) {
        void* u = send_11a_49ad60(at<int>(obj, 0x38 + 4 * i));
        if (u && at<int>(u, 0xcc)) {
            input_dispatch(at<int>(u, 0xcc), 0x335, as_ptr(arg), nullptr);
        } else {
            bt_log(reinterpret_cast<const char*>(0x563748));
        }
        n = at<unsigned>(obj, 0x2c);
    }
}
RE_HOOK(0x431d30, ambush_zone_send_335_431d30, "53 8b 5c 24 08 57 33 ff");

// Vektor aus dem Objekt +0xc4 (ab +0x54) nach +0x9c kopieren, +0xac an +0x84 des Objekts +0xc4 und Bit 4 in +0x58
// löschen.
// FUNCTION: STTA 0x434960
void* __cdecl copy_vec_434960(void* obj) {
    void* o = at<void*>(obj, 0x2c);
    void* src = &at<uint8_t>(at<void*>(o, 0xc4), 0x54);  // Adresse, nicht der Zeiger dort (ADD EDX,0x54)
    at<int>(obj, 0x9c) = at<int>(src, 0);
    at<int>(obj, 0xa0) = at<int>(src, 4);
    at<int>(obj, 0xa4) = at<int>(src, 8);
    at<int>(at<void*>(o, 0xc4), 0x84) = at<int>(o, 0xac);
    at<unsigned>(obj, 0x58) &= 0xfffffffb;
    return obj;
}
RE_HOOK(0x434960, copy_vec_434960, "8b 44 24 04 56 57 8b 48 2c");

// Nachricht 0x22b an das Objekt der alten Kennung bei +0xdc, danach +0xdc = neu. Ergebnis: Antwort bzw. neue Kennung.
// FUNCTION: STTA 0x434cd0
int __cdecl replace_id_434cd0(void* obj, int new_id) {
    void* u = send_11a_49ad60(at<int>(obj, 0xdc));
    if (u) {
        int r = input_dispatch(at<int>(u, 0xcc), 0x22b, nullptr, nullptr);
        at<int>(obj, 0xdc) = new_id;
        return r;
    }
    at<int>(obj, 0xdc) = new_id;
    return new_id;
}
RE_HOOK(0x434cd0, replace_id_434cd0, "56 8b 74 24 08 8b 86 dc 00 00 00");

// Eintrag der Liste mit dem größten Float bei +0x14 (mindestens -10.0), bei Gleichstand der spätere.
// FUNCTION: STTA 0x439320
void* __cdecl list_max_f14_439320(void* list) {
    void* best_node = nullptr;
    float best = -10.0f;
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<float>(n, 0x14) >= best) {
            best = at<float>(n, 0x14);
            best_node = n;
        }
    }
    return best_node;
}
RE_HOOK(0x439320, list_max_f14_439320, "51 56 57 8b 7c 24 10 33 f6");

// Eintrag mit +8 == val zuerst in Fach 0, dann im Fach aus +0x14 suchen.
// FUNCTION: STTA 0x4394b0
void* __cdecl find_in_slots_4394b0(void* obj, int val) {
    for (void* n = list_first_slot_439440(obj, 0); n; n = list_next_slot_439460(obj, n, 0)) {
        if (at<int>(n, 8) == val) return n;
    }
    for (void* n = list_first_slot_439440(obj, at<int>(obj, 0x14)); n;
         n = list_next_slot_439460(obj, n, at<int>(obj, 0x14))) {
        if (at<int>(n, 8) == val) return n;
    }
    return nullptr;
}
RE_HOOK(0x4394b0, find_in_slots_4394b0, "56 8b 74 24 08 57 6a 00 56");

// Wert +0xb4 solange +0xb8 unter der Schwelle 0x55c4c4 liegt: +0xb8 wächst um frame_seconds_avg, sonst sinkt +0xb4
// um frame_seconds_avg * 0x55c32c, nicht unter +0xb0.
// FUNCTION: STTA 0x43cf80
__declspec(naked) void __cdecl timer_step_43cf80(void*) {
    __asm {
        push esi
        mov esi, [esp + 8]
        fld dword ptr [esi + 0xb8]
        fcomp dword ptr ds:[0x55c4c4]
        fnstsw ax
        test ah, 1
        jnz Lelse
        mov edx, 0x533f10
        call edx
        fmul dword ptr ds:[0x55c32c]
        fsubr dword ptr [esi + 0xb4]
        fst dword ptr [esi + 0xb4]
        fcomp dword ptr [esi + 0xb0]
        fnstsw ax
        test ah, 1
        jz Ldone
        mov eax, [esi + 0xb0]
        mov [esi + 0xb4], eax
        pop esi
        ret
    Lelse:
        mov edx, 0x533f10
        call edx
        fadd dword ptr [esi + 0xb8]
        fstp dword ptr [esi + 0xb8]
    Ldone:
        pop esi
        ret
    }
}
RE_HOOK(0x43cf80, timer_step_43cf80, "56 8b 74 24 08 d9 86 b8 00 00 00");

// 1, wenn eines der Objekte der Zeigerliste (+0xf0, Anzahl +0xf4) des Objekts bei +0x2c weder Bits aus other+0x18 in
// +0x14, noch Bits 0xc8 oder 0x4000 in +0x18 trägt.
// FUNCTION: STTA 0x43d260
int __cdecl any_free_entry_43d260(void* obj, void* other) {
    void* o = at<void*>(obj, 0x2c);
    unsigned n = at<unsigned>(o, 0xf4);
    unsigned mask = at<unsigned>(other, 0x18);
    unsigned* p = at<unsigned*>(o, 0xf0);
    for (unsigned i = 0; i < n; ++i, ++p) {
        void* e = reinterpret_cast<void*>(*p);
        if ((at<unsigned>(e, 0x14) & mask) == 0 && (at<unsigned>(e, 0x18) & 0xc8) == 0 &&
            (at<unsigned>(e, 0x18) & 0x4000) == 0)
            return 1;
    }
    return 0;
}
RE_HOOK(0x43d260, any_free_entry_43d260, "8b 44 24 04 56 33 d2 8b 40 2c");

// Nachricht 0x23f an das Objekt des ersten Listeneintrags bei +0x2c/+0xd0, Ergebnis Bit 0.
// FUNCTION: STTA 0x43d500
int __cdecl input_dispatch_23f_43d500(void* obj, int arg) {
    if (!arg) return 0;
    void* o = at<void*>(obj, 0x2c);
    void* n = list_first(&at<int>(o, 0xd0));
    if (!n) return 0;
    unsigned r = static_cast<unsigned>(
        input_dispatch(at<int>(n, 0xcc), 0x23f, as_ptr(arg), &at<uint8_t>(at<void*>(o, 0xc4), 0x54)));
    return (r & 1) ? 1 : 0;
}
RE_HOOK(0x43d500, input_dispatch_23f_43d500, "56 57 8b 7c 24 10 85 ff");

// FUNCTION: STTA 0x43dd40
void __cdecl flags_update_43dd40(void* p) {
    if (at<int>(p, 0x18) == 1) {
        int v = at<int>(p, 0x54) - 1;
        at<int>(p, 0x54) = v;
        if (v < 0) at<int>(p, 0x54) = 0;
    }
    const float limit = (at<int>(p, 0x4c) == 0 || at<int>(p, 0x50) != 0) ? g_float_55c3bc : g_float_55c3b0;
    if (at<float>(p, 0x70) > limit) at<unsigned>(p, 0x58) |= 8;
    if (!(at<uint8_t>(p, 0x5c) & 0x80)) at<unsigned>(p, 0x58) |= 0x180000;
}
RE_HOOK(0x43dd40, flags_update_43dd40, "8b 4c 24 04 83 79 18 01");

// Wert val in die Liste ab +0x48 (Anzahl +0x98, höchstens 20) aufnehmen, wenn noch nicht enthalten. Ergebnis das
// Objekt, 0 bei voll oder val 0.
// FUNCTION: STTA 0x43edf0
void* __cdecl array_add_unique_43edf0(void* obj, int val) {
    int count = at<int>(obj, 0x98);
    for (int i = 0; i < count; ++i) {
        if (at<int>(obj, 0x48 + 4 * i) == val) return obj;
    }
    if (count < 0x14 && val != 0) {
        at<int>(obj, 0x48 + 4 * count) = val;
        at<int>(obj, 0x98) = at<int>(obj, 0x98) + 1;
        return obj;
    }
    return nullptr;
}
RE_HOOK(0x43edf0, array_add_unique_43edf0, "8b 44 24 04 56 33 c9");

// Klasse nach Kennung +0x1c: 2 für 0x14, 1 für 0x10, 0x11, 0x13, 0x17, 0x18, 0x1a, sonst 0 (nur bei Bit 0x20000 in
// +0x18).
// FUNCTION: STTA 0x43ef00
int __cdecl kind_class_43ef00(void* obj) {
    if (at<unsigned>(obj, 0x18) & 0x20000) {
        int id = at<int>(obj, 0x1c);
        if (id == 0x14) return 2;
        if (id == 0x1a || id == 0x17 || id == 0x10 || id == 0x11 || id == 0x18 || id == 0x13) return 1;
    }
    return 0;
}
RE_HOOK(0x43ef00, kind_class_43ef00, "8b 44 24 04 f7 40 18 00 00 02 00");

// Baum (Kinderliste bei +8): das direkte Kind von a, unter dem b liegt; a == b liefert a, nichts gefunden 0.
// FUNCTION: STTA 0x43f600
void* __cdecl tree_child_containing_43f600(void* a, void* b) {
    if (a == b) return a;
    void* list = &at<int>(a, 8);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (tree_child_containing_43f600(n, b)) return n;
    }
    return nullptr;
}
RE_HOOK(0x43f600, tree_child_containing_43f600, "8b 44 24 04 53 8b 5c 24 0c 56 3b c3");

// Summe von +0x9c über den Baum (Kinderliste bei +8).
// FUNCTION: STTA 0x43f780
int __cdecl tree_sum_9c_43f780(void* obj) {
    int sum = 0;
    void* list = &at<int>(obj, 8);
    for (void* n = list_first(list); n; n = list_next(list, n)) sum += tree_sum_9c_43f780(n);
    return at<int>(obj, 0x9c) + sum;
}
RE_HOOK(0x43f780, tree_sum_9c_43f780, "53 55 8b 6c 24 0c 56 57 33 db");

namespace {
auto* const frame_start_seconds = re::orig<float __cdecl()>(0x533ec0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const heap_alloc = re::orig<void* __cdecl(int heap, int size)>(0x532310);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
const float& g_float_55c4e4 = re::global<const float>(0x55c4e4);
const float& g_float_55c4b0 = re::global<const float>(0x55c4b0);
int& g_869d64 = re::global<int>(0x869d64);
uint8_t* bytes_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
}  // namespace

// 25 Slots ab +0x234 des Unterobjekts +0x100: Slot leeren, wenn sein Zeitstempel (+0x64) mehr als die Konstante
// 0x55c4e4 zurückliegt oder das Ziel (send_11a) die Antwort 1 auf Nachricht 0x21c gibt.
// FUNCTION: STTA 0x434a80
void __cdecl slots_expire_434a80(void* p) {
    const float now = frame_start_seconds();
    void* sub = at<void*>(p, 0x100);
    if (!sub) return;
    int* slot = &at<int>(sub, 0x234);
    for (int i = 0; i < 0x19; ++i, ++slot) {
        if (*slot == 0) continue;
        bool clear = (now - at<float>(slot, 0x64)) > g_float_55c4e4;
        if (!clear) {
            void* target = send_11a_49ad60(*slot);
            if (!target) continue;
            clear = input_dispatch(at<int>(target, 0xcc), 0x21c, nullptr, nullptr) == 1;
        }
        if (clear) *slot = 0;
    }
}
RE_HOOK(0x434a80, slots_expire_434a80, "51 e8 3a f4 0f 00 8b 44 24 08");

// Zwei Fünfertupel a und b (vorzeichenbehaftet): Klasse 0 bis 5 nach den Größenverhältnissen der Einträge.
// FUNCTION: STTA 0x436780
int __cdecl classify_436780(const int* a, const int* b) {
    if (a[0] > 0) {
        if (a[1] < 4 && a[2] < 4) return 0;
        return (a[2] < a[1]) + 1;
    }
    if (a[3] > 0 || a[4] > 0) return (a[4] < a[3]) + 1;
    if (b[0] < 1 && b[1] < 1 && b[2] < 1 && b[3] < 1 && b[4] < 1) return 4;
    return 5;
}
RE_HOOK(0x436780, classify_436780, "8b 44 24 04 56 83 38 00 7e 21");

// Knoten vorn in die Liste setzen: Größe der Nutzdaten kommt aus size_fn(src[3]), Knoten hat 0x1c Byte Kopf
// (+8 = src[2], +0xc = src[3], +0x10 = src[4], +0x14 = float(src[5]), +0x18 = 1), Rest wird mit 0 gefüllt.
// FUNCTION: STTA 0x439220
void* __cdecl list_alloc_front_439220(void* list, void* src, int(__cdecl* size_fn)(int)) {
    if (!size_fn) return nullptr;
    const uint32_t size = static_cast<uint32_t>(size_fn(at<int>(src, 0xc)));
    void* n = heap_alloc(g_869d64, static_cast<int>(size + 0x1c));
    if (!n) return nullptr;
    at<int>(n, 8) = at<int>(src, 8);
    at<int>(n, 0xc) = at<int>(src, 0xc);
    at<float>(n, 0x14) = static_cast<float>(at<int>(src, 0x14));
    at<int>(n, 0x18) = 1;
    at<int>(n, 0x10) = at<int>(src, 0x10);
    list_push_front(list, n);
    std::memset(bytes_at(n, 0x1c), 0, size);
    return n;
}
RE_HOOK(0x439220, list_alloc_front_439220, "8b 44 24 0c 53 56 57 85 c0");

// Wert +0xb4 auf die Konstante 0x55c380 begrenzen, mal (Tabelleneintrag +0x134[+0x90] + +0x12c) mal Konstante 0x55c55c,
// über __ftol nach +0xc4. Bit 0x40000 in +0x18 setzen/löschen, je nachdem ob +0xc4 über +0x128 + +0x120 liegt. x87
// bitgleich.
// FUNCTION: STTA 0x439c20
__declspec(naked) void __cdecl limit_scale_439c20(void* p) {
    __asm {
        push esi
        mov esi, [esp + 8]
        push edi
        fld dword ptr [esi + 0xb4]
        fcom dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz Lkeep
        fstp st(0)
        fld dword ptr ds:[0x55c380]
    Lkeep:
        mov eax, [esi + 0x90]
        fild dword ptr [esi + eax * 4 + 0x134]
        fiadd dword ptr [esi + 0x12c]
        fxch st(1)
        fmul dword ptr ds:[0x55c55c]
        fmulp st(1), st(0)
        mov eax, 0x54dd50
        call eax
        mov ecx, [esi + 0x18]
        mov edx, [esi + 0x128]
        mov edi, [esi + 0x120]
        mov [esi + 0xc4], eax
        test ecx, 0x40000
        jz Lclear
        add edx, edi
        cmp edx, eax
        jl Lend
        and ecx, 0xfffbffff
        pop edi
        or ecx, 0x20000
        mov [esi + 0x18], ecx
        pop esi
        ret
    Lclear:
        add edx, edi
        cmp edx, eax
        jge Lend
        or ecx, 0x60000
        mov [esi + 0x18], ecx
    Lend:
        pop edi
        pop esi
        ret
    }
}
RE_HOOK(0x439c20, limit_scale_439c20, "56 8b 74 24 08 57 d9 86 b4 00 00 00");

// Allen Zielen (Zähler +0x144, Ids ab +0x148, über send_11a) Nachricht 0x32c mit Wert c schicken, wenn a gesetzt
// ist oder (Typ 0x1b und b gesetzt).
// FUNCTION: STTA 0x43b310
void __cdecl send_32c_to_targets_43b310(void* obj, int a, int b, void* c) {
    for (int i = 0; i < at<int>(obj, 0x144); ++i) {
        void* target = send_11a_49ad60(at<int>(obj, 0x148 + i * 4));
        if (target && at<int>(target, 0xcc) != 0 && ((at<int>(target, 0x1c) == 0x1b && b != 0) || a != 0)) {
            input_dispatch(at<int>(target, 0xcc), 0x32c, c, nullptr);
        }
    }
}
RE_HOOK(0x43b310, send_32c_to_targets_43b310, "53 8b 5c 24 08 57 33 ff");

// Für Einträge vom Typ 0x22 der Liste (Antwort von global_5b7ec4 auf 0x123) mit Antwort v auf 0x34e die Nachricht 0x344
// schicken.
// FUNCTION: STTA 0x43e170
void __cdecl send_344_if_match_43e170(void* a, int v) {
    if (v == 0) return;
    const int x = at<int>(at<void*>(a, 0x2c), 0x14);
    const int owner =
        input_dispatch(global_5b7ec4_get(), 0x123, reinterpret_cast<void*>(static_cast<intptr_t>(x)), nullptr);
    void* list = bytes_at(reinterpret_cast<void*>(static_cast<intptr_t>(owner)), 0xc);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 0x1c) == 0x22 && input_dispatch(at<int>(n, 0xcc), 0x34e, nullptr, nullptr) == v) {
            input_dispatch(at<int>(n, 0xcc), 0x344, nullptr, nullptr);
        }
    }
}
RE_HOOK(0x43e170, send_344_if_match_43e170, "53 8b 5c 24 0c 56 57 85 db 74 79");

// Zeit +0x150 um die Frame-Zeit erhöhen, solange Bit 0xc00 in +0x5c gesetzt ist (sonst 0). Ab Konstante 0x55c4b0:
// +0x150 = 6.0, Bit 0x1000 setzen, sonst löschen; Bits 0xc00 immer löschen. Rückgabe: neue Flags.
// FUNCTION: STTA 0x43eb20
unsigned __cdecl timer_flags_43eb20(void* p) {
    if ((at<uint32_t>(p, 0x5c) & 0xc00) == 0) {
        at<uint32_t>(p, 0x150) = 0;
    } else {
        at<float>(p, 0x150) = frame_seconds_get() + at<float>(p, 0x150);
    }
    uint32_t flags = at<uint32_t>(p, 0x5c);
    if (at<float>(p, 0x150) >= g_float_55c4b0) {
        at<uint32_t>(p, 0x150) = 0x40c00000;
        flags |= 0x1000;
    } else {
        flags &= ~0x1000u;
    }
    flags &= ~0xc00u;
    at<uint32_t>(p, 0x5c) = flags;
    return flags;
}
RE_HOOK(0x43eb20, timer_flags_43eb20, "56 8b 74 24 08 8b 46 5c f6 c4 0c");

// Wert v aus der Liste (+0x48, Zähler +0x98, höchstens 0x14 Einträge) entfernen und nachrücken; 1 bei Treffer, sonst 0.
// FUNCTION: STTA 0x43ee40
int __cdecl array_remove_43ee40(void* p, int v) {
    const int n = at<int>(p, 0x98);
    for (int i = 0; i < n; ++i) {
        if (at<int>(p, 0x48 + i * 4) != v) continue;
        int j = i;
        int* e = &at<int>(p, 0x48 + i * 4);
        do {
            ++j;
            if (j < 0x14) {
                *e = e[1];
            } else {
                *e = 0;
            }
            ++e;
        } while (j < at<int>(p, 0x98));
        at<int>(p, 0x98) -= 1;
        return 1;
    }
    return 0;
}
RE_HOOK(0x43ee40, array_remove_43ee40, "56 8b 74 24 08 33 c0 57");

// ---- Paket w8_1 (Funktionen bis 250 Byte)
namespace {
auto* const field264_of_dispatch_122_49ab50 = re::orig<void* __cdecl()>(0x49ab50);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, int, void*, void*)>(0x48d950);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const flags10_set20_4a0720 = re::orig<void* __cdecl(void*)>(0x4a0720);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const flag7c_bit10_update_49ebc0 = re::orig<int __cdecl(void*, int)>(0x49ebc0);
auto* const dispatch_a14_491910 = re::orig<int __cdecl(int)>(0x491910);
auto* const is_33_36_or_39_3b_4a5730 = re::orig<int __cdecl(int)>(0x4a5730);
auto* const global_5b851c_next = re::orig<int __cdecl()>(0x4f1570);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
const float& g_float_55c558 = re::global<const float>(0x55c558);
const float& g_float_55c534 = re::global<const float>(0x55c534);
const float& g_float_55c56c = re::global<const float>(0x55c56c);
const float& g_float_55c544 = re::global<const float>(0x55c544);
const float& g_float_55c540 = re::global<const float>(0x55c540);
const float& g_float_55c53c = re::global<const float>(0x55c53c);
const float& g_float_55c338 = re::global<const float>(0x55c338);
const float& g_float_55c538 = re::global<const float>(0x55c538);
float float_from_bits(uint32_t bits) {
    float f;
    std::memcpy(&f, &bits, sizeof f);
    return f;
}
}  // namespace

// Feld +8 des Objekts, auf das Feld +0x2c der Antwort von Nachricht 0x122 (Feld +0x264) zeigt.
// FUNCTION: STTA 0x43fb00
int __cdecl field8_of_field2c_of_dispatch_43fb00() {
    return at<int>(at<void*>(field264_of_dispatch_122_49ab50(), 0x2c), 8);
}
RE_HOOK(0x43fb00, field8_of_field2c_of_dispatch_43fb00, "e8 4b b0 05 00 8b 40 2c");

// Direktes Kind von a, unter dem b liegt, sonst Feld +0x10 von a.
// FUNCTION: STTA 0x43f5e0
void* __cdecl tree_child_or_field10_43f5e0(void* a, void* b) {
    void* r = tree_child_containing_43f600(a, b);
    return r ? r : at<void*>(a, 0x10);
}
RE_HOOK(0x43f5e0, tree_child_or_field10_43f5e0, "8b 44 24 08 56 8b 74 24 08");

// Ruft pro Knoten ab g_node_5d20fc die Rückruffunktion 0x43f9d0 mit einem Vier-Wort-Kontext (c in Wort 1, Ergebnis in
// Wort 3).
// FUNCTION: STTA 0x43fb90
int __cdecl foreach_others_collect_43fb90(int, int b, int c) {
    int ctx[4] = {0, c, 0, 0};
    list_foreach_others_48d950(g_node_5d20fc, b, reinterpret_cast<void*>(0x43f9d0), ctx);
    return ctx[3];
}
RE_HOOK(0x43fb90, foreach_others_collect_43fb90, "83 ec 14 8b 44 24 20 8b 54 24 1c");

// Knoten mit Feld +0xc == v aus der Liste löschen, 0 wenn keiner passt.
// FUNCTION: STTA 0x4393c0
int __cdecl list_delete_by_field_c_4393c0(void* list, int v) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 0xc) == v) return list_delete_wrapped_4392a0(n);
    }
    return 0;
}
RE_HOOK(0x4393c0, list_delete_by_field_c_4393c0, "56 8b 74 24 08 57 56 e8 74 2d 10 00");

// FUNCTION: STTA 0x439400
int __cdecl list_delete_by_field_8_439400(void* list, int v) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if (at<int>(n, 8) == v) return list_delete_wrapped_4392a0(n);
    }
    return 0;
}
RE_HOOK(0x439400, list_delete_by_field_8_439400, "56 8b 74 24 08 57 56 e8 34 2d 10 00");

// Float +0x14 jedes Listenknotens um frame_seconds_avg * (+0x10) senken, Knoten unter der Schwelle 0x55c558 löschen.
// EAX am Ende ist immer 0 (letzter Aufruf list_first/list_next liefert 0).
// FUNCTION: STTA 0x439370
int __cdecl list_decay_f14_439370(void* list) {
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        const double v = static_cast<double>(at<float>(n, 0x14)) -
                         static_cast<double>(frame_seconds_avg()) * static_cast<double>(at<float>(n, 0x10));
        at<float>(n, 0x14) = static_cast<float>(v);
        if (!(v >= g_float_55c558)) list_delete_wrapped_4392a0(n);
    }
    return 0;
}
RE_HOOK(0x439370, list_decay_f14_439370, "56 57 8b 7c 24 0c 57 e8 c4 2d 10 00");

// Nächster der 30 Einträge (Zeigerfeld, Position bei +0x10) zu pos, Abstandsquadrat unter 1e8.
// FUNCTION: STTA 0x43fb30
void* __cdecl nearest_in_array30_43fb30(void** arr, const float* pos) {
    float best = float_from_bits(0x4cbebc20);
    void* res = nullptr;
    for (int i = 0; i < 0x1e; ++i) {
        void* e = arr[i];
        if (!e) continue;
        const double d = vec3_dist_sq_53c960(pos, &at<float>(e, 0x10));
        if (!(d >= best)) {
            best = static_cast<float>(d);
            res = e;
        }
    }
    return res;
}
RE_HOOK(0x43fb30, nearest_in_array30_43fb30, "51 53 55 8b 6c 24 14 56 8b 74 24 14");

// Zustand zurücksetzen (Gegenstück 0x4345f0). Ergebnis: Antwort der Nachricht 0x336.
// FUNCTION: STTA 0x434800
int __cdecl reset_state_434800(void* p) {
    if (at<int>(p, 0x8c)) {
        flags10_set20_4a0720(at<void*>(p, 0x8c));
        at<int>(p, 0x8c) = 0;
    }
    at<int>(p, 0x80) = 0;
    at<int>(p, 0x84) = 0;
    at<int>(p, 0x88) = 0;
    at<uint32_t>(p, 0x58) &= 0xffffbffb;
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0x2c), 0xc4), 1);
    flag7c_bit10_update_49ebc0(at<void*>(at<void*>(p, 0x2c), 0xc4), 1);
    return input_dispatch(at<int>(at<void*>(p, 0x2c), 0xcc), 0x336, nullptr, nullptr);
}
RE_HOOK(0x434800, reset_state_434800, "56 8b 74 24 08 57 33 ff");

// Wie 0x434800, statt Nachricht Bit 0 in +0x58 löschen und +0x84 des Unterobjekts +0xc4 aus +0xac setzen. Ergebnis:
// neue Flags.
// FUNCTION: STTA 0x4345f0
unsigned __cdecl reset_state_4345f0(void* p) {
    if (at<int>(p, 0x8c)) {
        flags10_set20_4a0720(at<void*>(p, 0x8c));
        at<int>(p, 0x8c) = 0;
    }
    at<int>(p, 0x80) = 0;
    at<uint32_t>(p, 0x58) &= 0xffffbffb;
    at<int>(p, 0x84) = 0;
    at<int>(p, 0x88) = 0;
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0x2c), 0xc4), 1);
    flag7c_bit10_update_49ebc0(at<void*>(at<void*>(p, 0x2c), 0xc4), 1);
    const uint32_t flags = at<uint32_t>(p, 0x58) & 0xfffffffe;
    at<uint32_t>(p, 0x58) = flags;
    void* o = at<void*>(p, 0x2c);
    at<int>(at<void*>(o, 0xc4), 0x84) = at<int>(o, 0xac);
    return flags;
}
RE_HOOK(0x4345f0, reset_state_4345f0, "56 8b 74 24 08 57 33 ff");

// Neue Position q übernehmen, wenn sie weiter als g_volume_min von +0x28 entfernt ist, und allen Zielen der Liste ab
// +0x48 (Zähler +0x98) Nachricht 0x33e schicken.
// FUNCTION: STTA 0x43f940
void __cdecl move_position_43f940(void* p, const int* q) {
    const double d =
        vec3_dist_sq_53c960(reinterpret_cast<const float*>(&at<int>(p, 0x28)), reinterpret_cast<const float*>(q));
    if (!(d > g_volume_min)) return;
    at<int>(p, 0x28) = q[0];
    at<int>(p, 0x2c) = q[1];
    at<int>(p, 0x30) = q[2];
    if (at<int>(p, 0x98) > 0) {
        int i = 0;
        do {
            void* t = send_11a_49ad60(at<int>(p, 0x48 + i * 4));
            if (t && at<int>(t, 0xcc)) input_dispatch(at<int>(t, 0xcc), 0x33e, nullptr, nullptr);
            ++i;
        } while (i < at<int>(p, 0x98));
    }
}
RE_HOOK(0x43f940, move_position_43f940, "53 8b 5c 24 08 56 57 8b 7c 24 14");

// Eintrag mit der größten freien Kapazität (+0x9c - +0x98, +0x98 < 0x14, Bit 4 in +0x20 aus) unter den Kindern (Liste
// bei +8), absteigend, bis der Eintrag Bit 1 in +0x20 trägt oder keiner besser ist; dann 0x43edf0 (v hinzufügen).
// FUNCTION: STTA 0x43ef50
void* __cdecl array_add_in_best_child_43ef50(void* p, int v) {
    uint8_t flags = at<uint8_t>(p, 0x20);
    for (;;) {
        if (flags & 1) return array_add_unique_43edf0(p, v);
        int best_free = 0;
        void* best = nullptr;
        void* list = &at<int>(p, 8);
        void* n = list_first(list);
        if (!n) break;
        do {
            const int free_slots = at<int>(n, 0x9c) - at<int>(n, 0x98);
            if (best_free < free_slots && at<int>(n, 0x98) < 0x14 && !(at<uint8_t>(n, 0x20) & 4)) {
                best_free = free_slots;
                best = n;
            }
            n = list_next(list, n);
        } while (n);
        if (!best) break;
        flags = at<uint8_t>(best, 0x20);
        p = best;
    }
    return array_add_unique_43edf0(p, v);
}
RE_HOOK(0x43ef50, array_add_in_best_child_43ef50, "53 8b 5c 24 08 55 56 8a 43 20 57");

// Kind mit der kleinsten Belegung +0x98 (unter 0x15 und 0x14) und Bit 4 in +0x20, sofern p weder Bit 1 noch Bit 4
// trägt; dann 0x43edf0.
// FUNCTION: STTA 0x43efe0
void* __cdecl array_add_in_least_child_43efe0(void* p, int v) {
    if (at<uint8_t>(p, 0x20) & 5) return array_add_unique_43edf0(p, v);
    void* best = nullptr;
    int best_count = 0x15;
    void* list = &at<int>(p, 8);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        const int c = at<int>(n, 0x98);
        if (c < best_count && c < 0x14 && (at<uint8_t>(n, 0x20) & 4)) {
            best_count = c;
            best = n;
        }
    }
    return array_add_unique_43edf0(best ? best : p, v);
}
RE_HOOK(0x43efe0, array_add_in_least_child_43efe0, "53 8b 5c 24 08 55 56 8a 43 20 57");

// Knoten mit Bit 0 in +0xc und +0x2c < +0x28, dessen Position (+0x10) am nächsten an pos liegt; bei Gleichstand der mit
// kleinerem +0x2c.
// FUNCTION: STTA 0x4318a0
void* __cdecl nearest_flagged_in_list_4318a0(void* list, const float* pos) {
    void* best = nullptr;
    float best_d = float_from_bits(0x5bb1a2bc);
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        if ((at<uint8_t>(n, 0xc) & 1) && at<uint32_t>(n, 0x2c) < at<uint32_t>(n, 0x28)) {
            const double d = vec3_dist_sq_53c960(pos, &at<float>(n, 0x10));
            if (!(d >= best_d)) {
                best_d = static_cast<float>(d);
                best = n;
            } else if (d == best_d && at<uint32_t>(n, 0x2c) < at<uint32_t>(best, 0x2c)) {
                best_d = static_cast<float>(d);
                best = n;
            }
        }
    }
    return best;
}
RE_HOOK(0x4318a0, nearest_flagged_in_list_4318a0, "51 55 8b 6c 24 0c 56 57 55 33 ff");

// Zählt a in einen von fünf Eimern von counts (Grenzen 0x55c544, 0x55c540, 0x55c53c, 0x55c338, 0x55c538) und ersetzt
// bei b < *best die Kennung des Objekts (0x434cd0) durch new_id. Ergebnis: counts.
// FUNCTION: STTA 0x4364e0
int* __cdecl count_bucket_4364e0(void* obj, float a, int* counts, float b, int new_id, float* best) {
    if (!(b >= *best)) {
        replace_id_434cd0(obj, new_id);
        *best = b;
    }
    if (!(a >= g_float_55c544) || a > g_float_55c540) {
        counts[0]++;
    } else if (!(a >= g_float_55c53c)) {
        counts[2]++;
    } else if (!(a >= g_float_55c338)) {
        counts[4]++;
    } else if (!(a >= g_float_55c538)) {
        counts[3]++;
    } else {
        counts[1]++;
    }
    return counts;
}
RE_HOOK(0x4364e0, count_bucket_4364e0, "d9 44 24 10 56 8b 74 24 1c d8 1e");

// x87 wie im Original (Rundung der Zwischenwerte). v = clamp(a - 0x55c3bc, min g_volume_min) * 0x55c4ec, höchstens 1.0;
// bei b < 0x55c4e4: +0x50 = 0x55c398 - v, +0xa4 = 1.0, Bit 1 in *p gesetzt, wenn (+0x28 - +0x34) * frame_rate_avg <
// 0x55c358; sonst +0x50 = 0.1, +0xa4 = v * 0x55c308.
// FUNCTION: STTA 0x4303a0
__declspec(naked) void __cdecl blend_params_4303a0(void*, float, int, float) {
    __asm {
        fld dword ptr [esp + 8]
        fsub dword ptr ds:[0x55c3bc]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz L1
        fstp st(0)
        fld dword ptr ds:[0x55c324]
    L1:
        fmul dword ptr ds:[0x55c4ec]
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L2
        fstp st(0)
        fld dword ptr ds:[0x55c30c]
    L2:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c4e4]
        push esi
        fnstsw ax
        test ah, 1
        jz L3
        fld dword ptr ds:[0x55c398]
        mov esi, [esp + 8]
        fsub st(0), st(1)
        mov dword ptr [esi + 0xa4], 0x3f800000
        fstp dword ptr [esi + 0x50]
        fstp st(0)
        fld dword ptr [esi + 0x28]
        fsub dword ptr [esi + 0x34]
        fstp dword ptr [esp + 8]
        mov eax, 0x533f20
        call eax
        fmul dword ptr [esp + 8]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 1
        jz Lend
        mov eax, [esi]
        or al, 2
        mov [esi], eax
        pop esi
        ret
    L3:
        fmul dword ptr ds:[0x55c308]
        mov eax, [esp + 8]
        mov dword ptr [eax + 0x50], 0x3dcccccd
        fstp dword ptr [eax + 0xa4]
    Lend:
        pop esi
        ret
    }
}
RE_HOOK(0x4303a0, blend_params_4303a0, "d9 44 24 08 d8 25 bc c3 55 00");

// 1, wenn das Abstandsquadrat von a zu b (nur x/y bei Typ 0x13, sonst x/y/z) nicht größer ist als (Tabellenwert *
// Antwort 0x250)^2.
// FUNCTION: STTA 0x43d730
int __cdecl within_range_43d730(void* a, void* b) {
    const int kind = at<int>(a, 0x1c);
    const double dx = static_cast<double>(at<float>(b, 0x20)) - at<float>(a, 0x20);
    const double dy = static_cast<double>(at<float>(b, 0x24)) - at<float>(a, 0x24);
    const double dz = static_cast<double>(at<float>(b, 0x28)) - at<float>(a, 0x28);
    const float d2 =
        (kind == 0x13) ? static_cast<float>(dy * dy + dx * dx) : static_cast<float>(dz * dz + dy * dy + dx * dx);
    void* tbl = at<void*>(send_122_49ab00(), 0xa0);
    const float base = at<float>(tbl, 0x48 + kind * 0x9c);
    const int r = input_dispatch(at<int>(b, 0xcc), 0x250, nullptr, nullptr);
    const double v =
        static_cast<double>(base) * static_cast<double>(*reinterpret_cast<float*>(static_cast<intptr_t>(r)));
    return (static_cast<double>(d2) > v * v) ? 0 : 1;
}
RE_HOOK(0x43d730, within_range_43d730, "56 8b 74 24 08 57 8b 7c 24 10");

// Zwei Zeitgeber (+0x118 bei Bit 0x800000, +0x11c bei Bit 0x1000000 in +0x58) um frame_seconds_avg senken; bei Ablauf
// Bit löschen, beim ersten zusätzlich +0x14 des Unterobjekts +0x2c aus +0x114 setzen, +0x134 freigeben und Nachricht
// 0x321 schicken.
// FUNCTION: STTA 0x43d7e0
void __cdecl timers_43d7e0(void* p) {
    if (at<uint32_t>(p, 0x58) & 0x800000) {
        const double v = static_cast<double>(at<float>(p, 0x118)) - static_cast<double>(frame_seconds_avg());
        at<float>(p, 0x118) = static_cast<float>(v);
        if (!(v >= g_volume_min)) {
            at<uint32_t>(p, 0x58) &= 0xff7fffff;
            at<int>(at<void*>(p, 0x2c), 0x14) = at<int>(p, 0x114);
            if (at<int>(p, 0x134)) {
                dispatch_a14_491910(at<int>(p, 0x134));
                at<int>(p, 0x134) = 0;
            }
            input_dispatch(at<int>(at<void*>(p, 0x2c), 0xcc), 0x321, nullptr, nullptr);
        }
    }
    if (at<uint32_t>(p, 0x58) & 0x1000000) {
        const double v = static_cast<double>(at<float>(p, 0x11c)) - static_cast<double>(frame_seconds_avg());
        at<float>(p, 0x11c) = static_cast<float>(v);
        if (!(v >= g_volume_min)) at<uint32_t>(p, 0x58) &= 0xfeffffff;
    }
}
RE_HOOK(0x43d7e0, timers_43d7e0, "56 8b 74 24 08 f7 46 58 00 00 80 00");

// Allen passenden Einträgen (Liste +0xf0/+0xf4 des Unterobjekts +0x2c) Nachricht 0x316 schicken, wenn 0x43d690 0
// liefert. Danach +0x70 = 0, Bits 2 bis 5 in +0x58 löschen. Ergebnis: neue Flags.
// FUNCTION: STTA 0x43e950
unsigned __cdecl send_316_to_entries_43e950(void* p) {
    const int owner = input_dispatch(global_5b7ec4_get(), 0x11b, nullptr, nullptr);
    at<uint32_t>(p, 0x58) &= 0xfdffffff;
    void* o = at<void*>(p, 0x2c);
    if (at<uint32_t>(o, 0xf4) == 0) {
        at<int>(p, 0x70) = 0;
        at<uint32_t>(p, 0x58) &= 0xffffffc3;
        return at<uint32_t>(p, 0x58);
    }
    uint32_t i = 0;
    do {
        void* e = at<void**>(o, 0xf0)[i];
        if (e && !(at<uint32_t>(as_ptr(owner), 0x18) & at<uint32_t>(e, 0x14))) {
            const uint32_t f = at<uint32_t>(e, 0x18);
            if (!(f & 0xc8) && !(f & 0x4000) && (f & 0x20000) &&
                input_dispatch_21c_43d690(reinterpret_cast<int>(p), e) == 0) {
                input_dispatch(at<int>(e, 0xcc), 0x316, as_ptr(at<int>(at<void*>(p, 0x2c), 0x10)), &at<int>(p, 0x3c));
            }
        }
        o = at<void*>(p, 0x2c);
        ++i;
    } while (i < at<uint32_t>(o, 0xf4));
    at<int>(p, 0x70) = 0;
    at<uint32_t>(p, 0x58) &= 0xffffffc3;
    return at<uint32_t>(p, 0x58);
}
RE_HOOK(0x43e950, send_316_to_entries_43e950, "53 55 33 db 56 53 53 68 1b 01 00 00");

// Kennung des nächsten Eintrags (Liste +0xf0/+0xf4 des Unterobjekts +0x2c) innerhalb range, der keine Bits aus
// other+0x18 in +0x14 und weder 0xc8 noch 0x4000 in +0x18 trägt und eine andere Kennung als das Unterobjekt hat.
// Abstand auf x/y in +0x1c/+0x20 von +0xc4.
// FUNCTION: STTA 0x43d2b0
int __cdecl nearest_entity_43d2b0(void* obj, void* other, float range) {
    float best = float_from_bits(0x49742400);
    int result = 0;
    void* o = at<void*>(obj, 0x2c);
    uint32_t n = at<uint32_t>(o, 0xf4);
    if (n == 0) return 0;
    const uint32_t mask = at<uint32_t>(other, 0x18);
    void** arr = at<void**>(o, 0xf0);
    const double r2 = static_cast<double>(range) * static_cast<double>(range);
    for (; n; --n, ++arr) {
        void* e = *arr;
        if (at<uint32_t>(e, 0x14) & mask) continue;
        if (at<uint32_t>(e, 0x18) & 0xc8) continue;
        if (at<uint32_t>(e, 0x18) & 0x4000) continue;
        const int id = at<int>(e, 0x10);
        if (id == at<int>(o, 0x10)) continue;
        void* ce = at<void*>(e, 0xc4);
        void* co = at<void*>(o, 0xc4);
        const double dx = static_cast<double>(at<float>(ce, 0x1c)) - at<float>(co, 0x1c);
        const double dy = static_cast<double>(at<float>(ce, 0x20)) - at<float>(co, 0x20);
        const double s = dx * dx + dy * dy;
        if (!(s > r2) && best > s) {
            best = static_cast<float>(s);
            result = id;
        }
    }
    return result;
}
RE_HOOK(0x43d2b0, nearest_entity_43d2b0, "83 ec 08 8b 44 24 0c 33 c9");

// Schalter über q+0xc (Sprungtabelle 0x43d654, Indextabelle 0x43d66c): 0 und 0x19 prüfen das jeweilige Flagbit in +0x58
// auf "nicht gesetzt", 0x16 immer 1, 0x1c Bit 6 des Low-Bytes von +0x58, 0x23 Ziel +0xe4 weg (dann Nachricht 0x91e,
// +0xe4 = 0, Bit 0 in +0x190 von +0x100 löschen). Sonst 0.
// FUNCTION: STTA 0x43d590
int __cdecl check_case_43d590(void* p, void* q) {
    switch (at<uint32_t>(q, 0xc)) {
        case 0:
            return (~at<uint32_t>(p, 0x58) >> 0x10) & 1;
        case 0x16:
            return 1;
        case 0x19:
            return (~at<uint32_t>(p, 0x58) >> 0x19) & 1;
        case 0x1c:
            return ((at<uint32_t>(p, 0x58) & 0xff) >> 6) & 1;
        case 0x23:
            if (send_11a_49ad60(at<int>(p, 0xe4)) == nullptr) {
                input_dispatch(global_5b7e88_get(), 0x91e, as_ptr(at<int>(at<void*>(p, 0x2c), 0x10)), nullptr);
                at<int>(p, 0xe4) = 0;
                if (at<int>(at<void*>(p, 0x2c), 0x1c) == 0x13 && (at<uint32_t>(p, 0x58) & 0x400000)) {
                    at<uint32_t>(at<void*>(p, 0x100), 0x190) &= 0xfffffffe;
                }
                return 1;
            }
            return 0;
        default:
            return 0;
    }
}
RE_HOOK(0x43d590, check_case_43d590, "8b 44 24 08 56 8b 40 0c 83 f8 23");

// Ziel q in die Liste ab +0x148 (Zähler +0x144, höchstens 0x28) aufnehmen, wenn die Zähler +0x120/+0x124 (Typ 0x1b)
// bzw. +0x128/+0x12c oder +0x130 und die Tabelle +0x134 Platz lassen. Schickt Nachricht 0x23b, Ergebnis: Kennung
// (**p)+0x10, sonst 0.
// FUNCTION: STTA 0x439b00
int __cdecl add_target_439b00(void* p, void* q) {
    if (!q || !at<int>(q, 0xcc)) return 0;
    if (at<int>(p, 0x144) >= 0x28) return 0;
    if (at<int>(q, 0x1c) == 0x1b) {
        if (at<int>(p, 0x120) >= at<int>(p, 0x124)) return 0;
        at<int>(p, 0x120) += 1;
    } else {
        if (at<int>(p, 0x128) < at<int>(p, 0x12c)) {
            at<int>(p, 0x128) += 1;
        } else {
            if (at<int>(p, 0x130) >= at<int>(p, 0x134 + at<int>(p, 0x90) * 4)) return 0;
            at<int>(p, 0x130) += 1;
        }
        global_5b851c_next();
    }
    at<int>(p, 0x148 + at<int>(p, 0x144) * 4) = at<int>(q, 0x10);
    at<int>(p, 0x144) += 1;
    input_dispatch(at<int>(q, 0xcc), 0x23b, as_ptr(at<int>(at<void*>(p, 0), 0x10)), nullptr);
    return at<int>(at<void*>(p, 0), 0x10);
}
RE_HOOK(0x439b00, add_target_439b00, "56 57 8b 7c 24 10 85 ff");

// Position +0x54 des Unterobjekts +0xc4 um den Winkel a drehen (x87 wie im Original), Ergebnis nach +0x9c, +0x84 des
// Unterobjekts = a / b (a < g_volume_min: negiert), Bit 2 in +0x58.
// FUNCTION: STTA 0x434880
__declspec(naked) void __cdecl rotate_set_434880(void*, float, float) {
    __asm {
        sub esp, 0x10
        push ebx
        push esi
        mov esi, [esp + 0x1c]
        push edi
        mov edi, [esp + 0x24]
        mov eax, [esi + 0x2c]
        push edi
        mov ecx, [eax + 0xc4]
        add ecx, 0x54
        mov edx, [ecx]
        mov [esp + 0x14], edx
        mov eax, [ecx + 4]
        mov [esp + 0x18], eax
        mov ebx, [ecx + 8]
        mov eax, 0x53c9d0
        call eax
        fmul dword ptr [esp + 0x14]
        push edi
        fstp dword ptr [esp + 0x28]
        mov eax, 0x53c9e0
        call eax
        fmul dword ptr [esp + 0x1c]
        push edi
        fsubr dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x18]
        mov eax, 0x53c9d0
        call eax
        fmul dword ptr [esp + 0x20]
        push edi
        fstp dword ptr [esp + 0x30]
        mov eax, 0x53c9e0
        call eax
        fmul dword ptr [esp + 0x20]
        mov ecx, [esp + 0x1c]
        lea edx, [esi + 0x9c]
        mov eax, ecx
        mov [esp + 0x20], ecx
        fadd dword ptr [esp + 0x30]
        mov [edx], eax
        add esp, 0x10
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fcomp dword ptr ds:[0x55c324]
        mov ecx, [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fdiv dword ptr [esp + 0x28]
        mov [edx + 4], ecx
        mov [edx + 8], ebx
        fnstsw ax
        test ah, 1
        jnz Lneg
        mov edx, [esi + 0x2c]
        pop edi
        mov eax, [edx + 0xc4]
        fstp dword ptr [eax + 0x84]
        mov eax, [esi + 0x58]
        or al, 4
        mov [esi + 0x58], eax
        pop esi
        pop ebx
        add esp, 0x10
        ret
    Lneg:
        mov ecx, [esi + 0x2c]
        pop edi
        fchs
        mov edx, [ecx + 0xc4]
        fstp dword ptr [edx + 0x84]
        mov eax, [esi + 0x58]
        or al, 4
        mov [esi + 0x58], eax
        pop esi
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x434880, rotate_set_434880, "83 ec 10 53 56 8b 74 24 1c 57");

// Kennung des nächsten Eintrags (Liste +0xf0/+0xf4) vom Typ 1 (0x4a5730), nicht 0x3a, ohne Bit 0x1000000 in +0x18,
// der von +0x30 (Ziel über send_11a) mindestens 0x55c534 entfernt ist und innerhalb des Radius +0x88 des Unterobjekts
// liegt.
// FUNCTION: STTA 0x43d380
int __cdecl nearest_target_43d380(void* obj) {
    float best = float_from_bits(0x49742400);
    int result = 0;
    void* t = send_11a_49ad60(at<int>(obj, 0x30));
    void* o = at<void*>(obj, 0x2c);
    if (at<uint32_t>(o, 0xf4) == 0) return 0;
    uint32_t i = 0;
    do {
        void* e = at<void**>(o, 0xf0)[i];
        if (is_33_36_or_39_3b_4a5730(at<int>(e, 0x1c)) == 1 && at<int>(e, 0x1c) != 0x3a &&
            !(at<uint32_t>(e, 0x18) & 0x1000000) &&
            (!t || vec3_dist_sq_53c960(&at<float>(e, 0x20), &at<float>(t, 0x20)) >= g_float_55c534)) {
            const double d = vec3_dist_sq_53c960(&at<float>(at<void*>(obj, 0x2c), 0x20), &at<float>(e, 0x20));
            const double r = at<float>(at<void*>(obj, 0x2c), 0x88);
            if (!(d > r * r) && best > d) {
                result = at<int>(e, 0x10);
                best = static_cast<float>(d);
            }
        }
        o = at<void*>(obj, 0x2c);
        ++i;
    } while (i < at<uint32_t>(o, 0xf4));
    return result;
}
RE_HOOK(0x43d380, nearest_target_43d380, "83 ec 08 53 55 56 57 8b 7c 24 1c");

// Wählt aus der Liste (+0xc der Antwort von Nachricht 0x123) den nächsten Eintrag vom Typ 0xd oder 0xe innerhalb
// 0x55c56c als Ziel +0xfc. Bleibt, wenn der Eintrag schon das Ziel ist; Bit 0x40000 in +0x58 sperrt die Wahl.
// FUNCTION: STTA 0x43ddc0
void __cdecl pick_nearest_43ddc0(void* p) {
    float best = float_from_bits(0x5bb1a2bc);
    void* sel = nullptr;
    const int owner = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
    if (at<uint32_t>(p, 0x58) & 0x40000) return;
    if (owner) {
        void* list = bytes_at(as_ptr(owner), 0xc);
        for (void* n = list_first(list); n; n = list_next(list, n)) {
            const int type = at<int>(n, 0x1c);
            if (type != 0xd && type != 0xe) continue;
            void* o = at<void*>(p, 0x2c);
            const double dx = static_cast<double>(at<float>(n, 0x20)) - at<float>(o, 0x20);
            const double dy = static_cast<double>(at<float>(n, 0x24)) - at<float>(o, 0x24);
            const double dz = static_cast<double>(at<float>(n, 0x28)) - at<float>(o, 0x28);
            const double d = dz * dz + dy * dy + dx * dx;
            if (d > g_float_55c56c) continue;
            if (at<int>(n, 0x10) == at<int>(p, 0xfc)) return;
            if (!(d >= best)) {
                best = static_cast<float>(d);
                sel = n;
            }
        }
        if (sel) {
            at<int>(p, 0xfc) = at<int>(sel, 0x10);
            return;
        }
    }
    at<int>(p, 0xfc) = 0;
}
RE_HOOK(0x43ddc0, pick_nearest_43ddc0, "51 53 56 8b 74 24 10 33 db 57 53");

// ---- Funktionen bis 300 Byte (Paket w9_11)
namespace {
auto* const timer_delete = re::orig<int __cdecl(void*)>(0x537560);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const list_node_add_33_4a0630 = re::orig<void* __cdecl(void*, int, int, uint32_t)>(0x4a0630);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
float& g_float_55c3a8 = re::global<float>(0x55c3a8);
const float& g_float_55c33c = re::global<const float>(0x55c33c);

struct TableEntry {
    int w[13];
};
auto* const table_entry_set_537960 = re::orig<int __cdecl(TableEntry)>(0x537960);

// Tabelleneintrag (Kennung, Callback, 4, Größe, 0, tail ab Wort 5) über 0x537960 eintragen.
int table_entry_call(int id, uint32_t callback, int size, const void* tail, size_t tail_len) {
    TableEntry e = {};
    e.w[0] = id;
    e.w[1] = static_cast<int>(callback);
    e.w[2] = 4;
    e.w[3] = size;
    e.w[4] = 0;
    if (tail) std::memcpy(&e.w[5], tail, tail_len);
    return table_entry_set_537960(e);
}
const char* game_str(uint32_t addr) {
    return &re::global<const char>(addr);
}
}  // namespace

// Zeiger *t (Timer) löschen, bei interval != 0 neuen Timer (0x537530) eintragen, sonst "[BUGHOLE] Timer interval set to
// 0". Rückgabe: der neue Timer (sonst unbestimmt, hier 0).
// FUNCTION: STTA 0x43b2c0
void* __cdecl timer_restart_43b2c0(int a, int* t, int interval) {
    if (!t) return nullptr;
    if (*t) {
        timer_delete(as_ptr(*t));
        *t = 0;
    }
    if (interval) {
        void* n = timer_ms_add_e0_537530(a, interval, nullptr, 1);
        *t = reinterpret_cast<intptr_t>(n);
        return n;
    }
    bt_log(game_str(0x563f10));
    return nullptr;
}
RE_HOOK(0x43b2c0, timer_restart_43b2c0, "56 8b 74 24 0c 85 f6 74 40");

// Tabelleneinträge (Kennung, Callback, Größe, Name aus Daten), Rückgabe: Ergebnis != 0.
// FUNCTION: STTA 0x439cb0
int __cdecl table_entry_set_b5_439cb0() {
    return table_entry_call(0xb5, 0x439d20, 0x1fc, &re::global<uint8_t>(0x563dd8), 8) != 0;
}
RE_HOOK(0x439cb0, table_entry_set_b5_439cb0, "83 ec 34 8b 0d dc 3d 56 00");

// FUNCTION: STTA 0x43fa90
int __cdecl table_entry_set_85_43fa90() {
    return table_entry_call(0x85, 0x43fcc0, 0xf0, &re::global<uint8_t>(0x564884), 8) != 0;
}
RE_HOOK(0x43fa90, table_entry_set_85_43fa90, "83 ec 34 8b 0d 88 48 56 00");

// FUNCTION: STTA 0x4313e0
int __cdecl table_entry_set_86_4313e0() {
    return table_entry_call(0x86, 0x431510, 0xc, &re::global<uint8_t>(0x563620), 12) != 0;
}
RE_HOOK(0x4313e0, table_entry_set_86_4313e0, "83 ec 34 8b 0d 24 36 56 00");

// Name "Triangles" (10 Byte ab 0x563614) im Eintrag.
// FUNCTION: STTA 0x430f20
int __cdecl table_entry_set_80_430f20() {
    return table_entry_call(0x80, 0x430f90, 0x18, &re::global<uint8_t>(0x563614), 10) != 0;
}
RE_HOOK(0x430f20, table_entry_set_80_430f20, "83 ec 34 8b 0d 18 36 56 00");

// Wenn +0x130 größer als der Wert bei +0x134 + Index +0x90 * 4 ist: Nachricht 0x32c an das Ziel von +0xc8 (über +0x48);
// bei Index == 1 zusätzlich 0x32c an alle Ziele (0x43b310).
// FUNCTION: STTA 0x43b450
void __cdecl check_32c_43b450(void* p) {
    if (at<int>(p, 0x130) > at<int>(p, 0x134 + at<int>(p, 0x90) * 4) && at<int>(p, 0xc8)) {
        void* t = send_11a_49ad60(at<int>(at<void*>(p, 0xc8), 0x48));
        if (t && at<int>(t, 0xcc)) input_dispatch(at<int>(t, 0xcc), 0x32c, nullptr, nullptr);
    }
    if (at<int>(p, 0x90) == 1) send_32c_to_targets_43b310(p, 0, 1, nullptr);
}
RE_HOOK(0x43b450, check_32c_43b450, "56 8b 74 24 08 8b 86 90 00 00 00");

// Eintrag mit gleichem Schlüssel (+8, +0xc) in der Liste suchen: setzen (+0x14 = float(src+0x14), +0x18 = 1) oder neu
// anlegen (0x439220). Rückgabe: der Knoten bzw. das Ergebnis von 0x439220.
// FUNCTION: STTA 0x4391a0
void* __cdecl list_update_or_add_4391a0(void* list, void* src, int(__cdecl* size_fn)(int)) {
    void* n = list_first(list);
    while (n) {
        if (at<int>(n, 8) == at<int>(src, 8) && at<int>(n, 0xc) == at<int>(src, 0xc)) {
            at<float>(n, 0x14) = static_cast<float>(at<int>(src, 0x14));
            at<int>(n, 0x18) = 1;
            return n;
        }
        n = list_next(list, n);
    }
    return list_alloc_front_439220(list, src, size_fn);
}
RE_HOOK(0x4391a0, list_update_or_add_4391a0, "56 57 8b 7c 24 0c 57");

// Knoten +0x8c anlegen (0x4a0630 am Objekt +0x2c+0xc4), +0x58 |= 0x4005, Bits 8/0x10 in +0x7c löschen, +0x9c..+0xa4 =
// +0x80..+0x88 * 0x55c3a8, im Objekt +0xc4 den Wert +0x84 = 2.0.
// FUNCTION: STTA 0x434540
void __cdecl node_init_434540(void* p) {
    if (!at<int>(p, 0x8c)) {
        at<void*>(p, 0x8c) = list_node_add_33_4a0630(at<void*>(at<void*>(p, 0x2c), 0xc4), 1, 0, 0);
    }
    at<uint32_t>(p, 0x58) |= 0x4005;
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    flag7c_bit10_update_49ebc0(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    at<float>(p, 0x9c) = at<float>(p, 0x80) * g_float_55c3a8;
    at<float>(p, 0xa0) = at<float>(p, 0x84) * g_float_55c3a8;
    at<float>(p, 0xa4) = at<float>(p, 0x88) * g_float_55c3a8;
    at<uint32_t>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x84) = 0x40000000;
}
RE_HOOK(0x434540, node_init_434540, "56 8b 74 24 08 8b 86 8c 00 00 00");

// Ziel des Objekts +0x2c: Nachricht 0x15 (Position +0x20), dann bei Bit 4 in +0x58 Nachricht 0x1f mit normierter
// Richtung
// (+0x9c, +0xa0, 0), sonst 0x1e; Bit 0x10000 löschen, Nachricht 0x17.
// FUNCTION: STTA 0x43e890
void __cdecl target_stop_43e890(void* p) {
    void* obj = at<void*>(p, 0x2c);
    input_dispatch(at<int>(obj, 0xc8), 0x15, &at<int>(obj, 0x20), nullptr);
    if (at<uint8_t>(p, 0x58) & 4) {
        float dir[3];
        dir[0] = at<float>(p, 0x9c);
        dir[1] = at<float>(p, 0xa0);
        dir[2] = 0;
        vec3_normalize_53ca50(dir);
        input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x1f, dir, nullptr);
    } else {
        input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x1e, nullptr, nullptr);
    }
    at<uint32_t>(p, 0x58) &= 0xfffeffffu;
    input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x17, nullptr, nullptr);
}
RE_HOOK(0x43e890, target_stop_43e890, "83 ec 0c 56 8b 74 24 14 6a 00");

// Baum abbauen: Nachricht 0x365 an +0x18, alle Ziele (+0x48, Zähler +0x98) mit 0x338 benachrichtigen oder aus der Liste
// nehmen, alle Kinder (Liste +8) rekursiv, danach den Knoten löschen, wenn +0x10 gesetzt ist.
// FUNCTION: STTA 0x43ed30
int __cdecl tree_release_43ed30(void* p) {
    void* t = send_11a_49ad60(at<int>(p, 0x18));
    if (t && at<int>(t, 0xcc)) {
        input_dispatch(at<int>(t, 0xcc), 0x365, p, nullptr);
        at<int>(p, 0x18) = 0;
    }
    while (at<int>(p, 0x98) > 0) {
        t = send_11a_49ad60(at<int>(p, 0x48));
        if (t && at<int>(t, 0xcc)) {
            input_dispatch(at<int>(t, 0xcc), 0x338, nullptr, nullptr);
        } else {
            array_remove_43ee40(p, at<int>(p, 0x48));
        }
    }
    void* c = list_first(&at<uint8_t>(p, 8));
    while (c) {
        tree_release_43ed30(c);
        c = list_first(&at<uint8_t>(p, 8));
    }
    if (at<int>(p, 0x10)) return list_delete(p);
    return 0;
}
RE_HOOK(0x43ed30, tree_release_43ed30, "56 8b 74 24 08 8b 46 18 50");

// Die Kinder (Liste +8) ohne Bit 1 in +0x20 und mit +0x98 > 0 bekommen Nachricht 0x33a an je ein Ziel (+0x48, ...);
// danach die übrigen Ziele 0x337 mit q oder aus der Liste. Rückgabe: +0x98 (letzter Stand von EAX).
// FUNCTION: STTA 0x43f190
int __cdecl targets_notify_43f190(void* p, void* q) {
    int count = 0;
    void* n = list_first(&at<uint8_t>(p, 8));
    if (n) {
        int* slot = &at<int>(p, 0x48);
        do {
            if (at<int>(p, 0x98) <= count) break;
            if (!(at<uint8_t>(n, 0x20) & 1) && at<int>(n, 0x98) > 0) {
                void* t = send_11a_49ad60(*slot);
                if (t && at<int>(t, 0xcc)) {
                    input_dispatch(at<int>(t, 0xcc), 0x33a, n, nullptr);
                    ++count;
                    ++slot;
                }
            }
            n = list_next(&at<uint8_t>(p, 8), n);
        } while (n);
    }
    while (at<int>(p, 0x98) > 0) {
        const int before = at<int>(p, 0x98);
        void* t = send_11a_49ad60(at<int>(p, 0x48));
        if (t && at<int>(t, 0xcc)) {
            input_dispatch(at<int>(t, 0xcc), 0x337, q, nullptr);
        } else {
            array_remove_43ee40(p, at<int>(p, 0x44 + at<int>(p, 0x98) * 4));
        }
        // ABWEICHUNG (#3989): Das Original (0x43f212) dreht sich endlos, wenn die Zielgruppe mit 20 Plätzen voll ist
        // und 0x337 ablehnt. Ohne Fortschritt aufhören, der Befehl kommt im nächsten Takt wieder (0x437790).
        if (at<int>(p, 0x98) >= before) break;
    }
    return at<int>(p, 0x98);
}
RE_HOOK(0x43f190, targets_notify_43f190, "53 8b 5c 24 08 55 56 8d 43 08");

// Wenn +0x98 > +0x9c: unter den Kindern mit Bit 1 in +0x20 das mit größtem (+0x9c - +0x98) wählen und ab Ziel Index 3
// Nachricht 0x337 (oder Listenaustrag) schicken.
// FUNCTION: STTA 0x43f500
void __cdecl targets_overflow_43f500(void* p) {
    void* best = nullptr;
    int best_v = -9999;
    if (!(at<int>(p, 0x98) > at<int>(p, 0x9c))) return;
    void* n = list_first(&at<uint8_t>(p, 8));
    if (!n) return;
    do {
        if (at<uint8_t>(n, 0x20) & 1) {
            const int d = at<int>(n, 0x9c) - at<int>(n, 0x98);
            if (d > best_v) {
                best_v = d;
                best = n;
            }
        }
        n = list_next(&at<uint8_t>(p, 8), n);
    } while (n);
    if (!best) return;
    if (at<int>(best, 0x98) == 0 && at<int>(p, 0x98) < 6) return;
    if (!(at<int>(p, 0x98) > 3)) return;
    int i = 3;
    int* slot = &at<int>(p, 0x54);
    do {
        void* t = send_11a_49ad60(*slot);
        if (t && at<int>(t, 0xcc)) {
            input_dispatch(at<int>(t, 0xcc), 0x337, best, nullptr);
        } else {
            array_remove_43ee40(p, at<int>(p, 0x44 + at<int>(p, 0x98) * 4));
        }
        ++i;
        ++slot;
    } while (i < at<int>(p, 0x98));
}
RE_HOOK(0x43f500, targets_overflow_43f500, "53 55 56 57 8b 7c 24 14 33 ed");

// +0x38 = 0, Ziele und Kinder benachrichtigen (0x339 an Ziel 0, 0x33a an je ein Ziel der Kinder), +0x20 |= 1 (mit q: |=
// 3). Rückgabe: neuer Wert von +0x20.
// FUNCTION: STTA 0x43f070
uint32_t __cdecl targets_start_43f070(void* p, int q) {
    int count = 0;
    at<int>(p, 0x38) = 0;
    bool first = false;
    if (!(at<uint8_t>(p, 0x20) & 1)) {
        first = true;
    } else {
        void* parent = at<void*>(p, 0x10);
        if (parent && !(at<uint8_t>(parent, 0x20) & 1)) first = true;
    }
    if (first) {
        if (at<int>(p, 0xa0) != 0) goto done;
        if (at<int>(p, 0x98) > 0) {
            void* t = send_11a_49ad60(at<int>(p, 0x48));
            if (t && at<int>(t, 0xcc)) {
                input_dispatch(at<int>(t, 0xcc), 0x339, nullptr, nullptr);
                count = 1;
            }
        }
    }
    if (at<int>(p, 0xa0) == 0 && !(at<uint8_t>(p, 0x20) & 1)) {
        void* n = list_first(&at<uint8_t>(p, 8));
        if (n) {
            int* slot = &at<int>(p, 0x48 + count * 4);
            do {
                if (at<int>(p, 0x98) <= count) break;
                if (!(at<uint8_t>(n, 0x20) & 1) && at<int>(n, 0x98) > 0) {
                    void* t = send_11a_49ad60(*slot);
                    if (t && at<int>(t, 0xcc)) {
                        input_dispatch(at<int>(t, 0xcc), 0x33a, n, nullptr);
                        ++count;
                        ++slot;
                    }
                }
                n = list_next(&at<uint8_t>(p, 8), n);
            } while (n);
        }
    }
done:
    uint32_t flags = at<uint32_t>(p, 0x20) | 1;
    at<uint32_t>(p, 0x20) = flags;
    if (q) {
        flags |= 2;
        at<uint32_t>(p, 0x20) = flags;
    }
    return flags;
}
RE_HOOK(0x43f070, targets_start_43f070, "53 56 57 8b 7c 24 10 33 db");

// Kandidat q (Typ: +0x14 == 1 oder nicht) in das Ziel p übernehmen: Entfernung +0xc, Position +0, Kennung +0x10.
// Bei Typ 0xd/0xe des Objekts +0x2c nur Nachricht 0x360.
// FUNCTION: STTA 0x433fc0
void __cdecl candidate_offer_433fc0(void* p, void* q) {
    if (!q || !at<int>(q, 0x10)) return;
    void* obj = at<void*>(p, 0x2c);
    const int type = at<int>(obj, 0x1c);
    if (type == 0xd || type == 0xe) {
        input_dispatch(at<int>(obj, 0xcc), 0x360, as_ptr(at<int>(obj, 0x10)), q);
        return;
    }
    const double dist = static_cast<double>(at<float>(q, 0xc));
    const double cur = static_cast<double>(at<float>(p, 0x48));
    if (at<int>(q, 0x14) == 1) {
        if (!(cur - static_cast<double>(g_float_55c33c) >= dist) && cur + static_cast<double>(g_float_55c33c) > dist &&
            at<int>(q, 0x10) == at<int>(p, 0x4c)) {
            at<int>(p, 0x50) = 1;
        }
        return;
    }
    if (!(dist >= cur) || at<int>(p, 0x4c) == 0) {
        at<int>(p, 0x48) = at<int>(q, 0xc);
        at<int>(p, 0x3c) = at<int>(q, 0);
        at<int>(p, 0x40) = at<int>(q, 4);
        at<int>(p, 0x44) = at<int>(q, 8);
        at<int>(p, 0x4c) = at<int>(q, 0x10);
        at<int>(p, 0x50) = 0;
        if (at<int>(p, 0xfc) && (at<uint32_t>(p, 0x58) & 0x40000)) {
            void* t = send_11a_49ad60(at<int>(p, 0xfc));
            if (t) input_dispatch(at<int>(t, 0xcc), 0x360, as_ptr(at<int>(at<void*>(p, 0x2c), 0x10)), q);
        }
    }
}
RE_HOOK(0x433fc0, candidate_offer_433fc0, "56 57 8b 7c 24 10 85 ff");

// Wie 0x43ddc0-Muster: die Kinder-Einträge der Antwort auf 0x123 mit Typ 0xd/0xe und +0xcc != 0 nach Abstand (+0x28
// gegen +0x20) wählen, die Zuordnung +0x18 wechseln (0x365 an den alten, 0x364 an den neuen), sonst +0x18 = 0; rekursiv
// für alle Kinder (Liste +8).
// FUNCTION: STTA 0x43f650
void __cdecl nearest_assign_43f650(void* p) {
    void* best = nullptr;
    float best_d = 0.0f;
    const uint32_t big = 0x5bb1a2bc;
    std::memcpy(&best_d, &big, 4);
    void* r = as_ptr(input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(p, 0x1c)), nullptr));
    if (!r) return;
    void* head = &at<uint8_t>(r, 0xc);
    void* n = list_first(head);
    bool found = false;
    if (n) {
        do {
            const int type = at<int>(n, 0x1c);
            if ((type == 0xd || type == 0xe) && at<int>(n, 0xcc)) {
                const double d = vec3_dist_sq_53c960(&at<float>(p, 0x28), &at<float>(n, 0x20));
                if (!(d >= static_cast<double>(best_d))) {
                    best_d = static_cast<float>(d);
                    best = n;
                }
            }
            n = list_next(head, n);
        } while (n);
        if (best) {
            if (at<int>(best, 0x10) != at<int>(p, 0x18)) {
                void* t = send_11a_49ad60(at<int>(p, 0x18));
                if (t && at<int>(t, 0xcc)) input_dispatch(at<int>(t, 0xcc), 0x365, p, nullptr);
                input_dispatch(at<int>(best, 0xcc), 0x364, p, nullptr);
                at<int>(p, 0x18) = at<int>(best, 0x10);
            }
            at<int>(p, 0x18) = at<int>(best, 0x10);
            found = true;
        }
    }
    if (!found) at<int>(p, 0x18) = 0;
    void* child_list = &at<uint8_t>(p, 8);
    for (void* c = list_first(child_list); c; c = list_next(child_list, c)) nearest_assign_43f650(c);
}
RE_HOOK(0x43f650, nearest_assign_43f650, "51 55 56 57 8b 7c 24 14 33 ed");

// Index des Namens in einer Tabelle von 25 Zuständen (Groß-/Kleinschreibung zählt), sonst -1.
// FUNCTION: STTA 0x434410
int __cdecl state_name_index_434410(const char* name) {
    static const uint32_t names[25] = {0x563968, 0x563960, 0x563954, 0x563940, 0x563934, 0x563920, 0x563914,
                                       0x563908, 0x5638f8, 0x5638e8, 0x5638d8, 0x5638d0, 0x56326c, 0x5638c4,
                                       0x5638b0, 0x5638a4, 0x563898, 0x563888, 0x56387c, 0x563870, 0x563868,
                                       0x56385c, 0x563850, 0x563844, 0x563838};
    for (int i = 0; i < 25; ++i) {
        if (std::strcmp(name, game_str(names[i])) == 0) return i;
    }
    return -1;
}
RE_HOOK(0x434410, state_name_index_434410, "83 ec 64 8b 44 24 68 53");

// ---- Paket w10_1 (Zustandsfunktionen, Zeitglättung, Einfluss-Summe) ----
namespace {
auto* const field_dc_get_434d20 = re::orig<int __cdecl(void*)>(0x434d20);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const keyed_list_broadcast_49b460 = re::orig<int __cdecl(void*, int, int, int, int, int)>(0x49b460);
auto* const vec_accum_clamp_4a66f0 = re::orig<void __cdecl(float*, const float*, float, float, float)>(0x4a66f0);
auto* const classify_float_4a58f0 = re::orig<int __cdecl(float)>(0x4a58f0);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_volume_scale = re::global<const float>(0x55c314);
const float& g_float_55c2f0 = re::global<const float>(0x55c2f0);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_float_55c354 = re::global<const float>(0x55c354);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_float_55c37c = re::global<const float>(0x55c37c);
const float& g_float_55c380 = re::global<const float>(0x55c380);
const float& g_float_55c43c = re::global<const float>(0x55c43c);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& g_float_55c4c0 = re::global<const float>(0x55c4c0);
const float& g_float_55c4e8 = re::global<const float>(0x55c4e8);
int ptr_to_int(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
}  // namespace

// FUNCTION: STTA 0x435810
void __cdecl set_state_1_stop_435810(void* p) {
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
    target_stop_43e890(p);
}
RE_HOOK(0x435810, set_state_1_stop_435810, "8b 44 24 04 b9 01 00 00 00 50");

// FUNCTION: STTA 0x438170
void __cdecl set_state_f_stop_438170(void* p) {
    at<int>(p, 0x60) = 0xf;
    at<int>(p, 0x64) = 1;
    target_stop_43e890(p);
}
RE_HOOK(0x438170, set_state_f_stop_438170, "8b 44 24 04 50 c7 40 60 0f 00 00 00");

// 0x43ddc0 nur aufrufen, wenn der Typ des Unterobjekts (+0x2c, +0x1c) nicht 0xd oder 0xe ist.
// FUNCTION: STTA 0x43dda0
void __cdecl pick_nearest_unless_43dda0(void* p) {
    const int t = at<int>(at<void*>(p, 0x2c), 0x1c);
    if (t != 0xd && t != 0xe) pick_nearest_43ddc0(p);
}
RE_HOOK(0x43dda0, pick_nearest_unless_43dda0, "8b 4c 24 04 8b 41 2c 8b 40 1c");

// FUNCTION: STTA 0x439480
void* __cdecl find_and_update_439480(void* a, int b, int(__cdecl* c)(int)) {
    void* r = find_in_slots_4394b0(a, b);
    if (!r) return nullptr;
    return list_update_or_add_4391a0(a, r, c);
}
RE_HOOK(0x439480, find_and_update_439480, "8b 44 24 08 56 8b 74 24 08 50 56");

// Index in +0x90 merken, Timer (+0x20) mit dem Intervall aus Tabelle +0x1e8 neu starten.
// FUNCTION: STTA 0x43b390
void* __cdecl timer_restart_slot_43b390(void* p, int idx) {
    at<int>(p, 0x90) = idx;
    const int interval = at<int>(p, 0x1e8 + idx * 4);
    return timer_restart_43b2c0(at<int>(at<void*>(p, 0), 0xcc), &at<int>(p, 0x20), interval);
}
RE_HOOK(0x43b390, timer_restart_slot_43b390, "8b 44 24 04 8b 4c 24 08");

// FUNCTION: STTA 0x43d560
void __cdecl delete_if_case_43d560(void* a) {
    void* n = list_max_f14_439320(a);
    if (n && check_case_43d590(a, n) == 1) list_delete_wrapped_4392a0(n);
}
RE_HOOK(0x43d560, delete_if_case_43d560, "56 57 8b 7c 24 0c 57");

// Rückgabe: Flags (+0x190 | 1) im ersten Zweig, sonst 4.
// FUNCTION: STTA 0x4382a0
int __cdecl state_4_stop_or_flag_4382a0(void* p) {
    if (at<int>(at<void*>(p, 0x2c), 0x1c) == 0x13 && (at<uint32_t>(p, 0x58) & 0x400000)) {
        void* q = at<void*>(p, 0x100);
        const uint32_t v = at<uint32_t>(q, 0x190) | 1;
        at<uint32_t>(q, 0x190) = v;
        return static_cast<int>(v);
    }
    target_stop_43e890(p);
    at<int>(p, 0x60) = 4;
    at<int>(p, 0x64) = 4;
    return 4;
}
RE_HOOK(0x4382a0, state_4_stop_or_flag_4382a0, "56 8b 74 24 08 8b 46 2c 83 78 1c 13");

// FUNCTION: STTA 0x43eeb0
void* __cdecl array_add_by_kind_43eeb0(void* a, int b) {
    void* r = send_11a_49ad60(b);
    if (!r) return nullptr;
    switch (kind_class_43ef00(r)) {
        case 1:
            return array_add_in_best_child_43ef50(a, b);
        case 2:
            return array_add_in_least_child_43efe0(a, b);
        default:
            return nullptr;
    }
}
RE_HOOK(0x43eeb0, array_add_by_kind_43eeb0, "56 8b 74 24 0c 56");

// Alle Knoten der Liste (a + 8 + [a+0x14]*4) mit +8 == 0 an 0x4391a0 geben. Rückgabe immer 0 (EAX = letztes list_next).
// FUNCTION: STTA 0x4392d0
int __cdecl list_update_unset_4392d0(void* a, int(__cdecl* size_fn)(int)) {
    void* n = list_first(at<void*>(a, 8 + at<int>(a, 0x14) * 4));
    while (n) {
        if (at<int>(n, 8) == 0) list_update_or_add_4391a0(a, n, size_fn);
        n = list_next(at<void*>(a, 8 + at<int>(a, 0x14) * 4), n);
    }
    return 0;
}
RE_HOOK(0x4392d0, list_update_unset_4392d0, "56 57 8b 7c 24 0c 8b 47 14");

// Richtungsvektor (0,-1,0) mit dem Quaternion b+0xc drehen und als Nachricht 0x14 senden.
// FUNCTION: STTA 0x43e110
int __cdecl dispatch_14_dir_43e110(void* a, void* b) {
    const float v[3] = {0.0f, -1.0f, 0.0f};
    float out[3];
    quat_rotate_vec3_53d050(&at<float>(b, 0xc), v, out);
    return input_dispatch(at<int>(at<void*>(a, 0x2c), 0xc8), 0x14, b, out);
}
RE_HOOK(0x43e110, dispatch_14_dir_43e110, "83 ec 18 56 8b 74 24 24 8d 44 24 10");

// Rückgabe: neuer Wert von +0x58.
// FUNCTION: STTA 0x43ea10
int __cdecl offer_target_clear_43ea10(void* p) {
    if (!(at<uint8_t>(p, 0x58) & 0x20)) {
        void* n = list_max_f14_439320(p);
        if (n && at<int>(n, 0xc) == 0x1a) {
            void* o = send_11a_49ad60(at<int>(n, 0x1c));
            if (o) {
                const int r = input_dispatch(at<int>(o, 0xcc), 0x315, as_ptr(at<int>(at<void*>(p, 0x2c), 0x10)),
                                             &at<uint8_t>(p, 0x3c));
                candidate_offer_433fc0(p, as_ptr(r));
            }
        }
    }
    at<int>(p, 0x70) = 0;
    const uint32_t f = at<uint32_t>(p, 0x58) & 0xffffffd3;
    at<uint32_t>(p, 0x58) = f;
    return static_cast<int>(f);
}
RE_HOOK(0x43ea10, offer_target_clear_43ea10, "56 8b 74 24 08 f6 46 58 20");

// EAX am Ende ist nicht belegt (Reste von Aufrufen), daher void.
// FUNCTION: STTA 0x437a80
void __cdecl state_f8_step_437a80(void* p) {
    target_stop_43e890(p);
    const int s = at<int>(p, 0xf8);
    if (s == 1) {
        const uint32_t a = at<uint32_t>(p, 0x58) | 0x10;
        const uint32_t b = at<uint32_t>(p, 0x5c) | 0x40;
        at<int>(p, 0x60) = 8;
        at<int>(p, 0x64) = 1;
        at<uint32_t>(p, 0x58) = a;
        at<uint32_t>(p, 0x5c) = b;
        at<int>(p, 0xf8) = 2;
    } else if (s == 2 && !(at<uint8_t>(p, 0x5c) & 0x40)) {
        send_316_to_entries_43e950(p);
        void* q = at<void*>(p, 0x10c);
        if (q) targets_start_43f070(q, 1);
    }
}
RE_HOOK(0x437a80, state_f8_step_437a80, "56 8b 74 24 08 56");

// Gültiges Ziel (Eintrag zu +0xdc) liefern, sonst +0xdc löschen (0x434c90) und 0.
// FUNCTION: STTA 0x43d6b0
void* __cdecl dc_target_validate_43d6b0(void* a, int b) {
    if (field_dc_get_434d20(a) != 0) {
        void* t = send_11a_49ad60(field_dc_get_434d20(a));
        if (t) {
            const uint32_t f = at<uint32_t>(t, 0x18);
            if ((f & 0x400000) && !(f & 0x1000000)) {
                if (input_dispatch_21c_43d690(ptr_to_int(a), t) != 1) {
                    if (within_range_43d730(at<void*>(a, 0x2c), t) != 0 || b != 1) return t;
                }
            }
        }
        dispatch_22b_clear_dc_434c90(a);
    }
    return nullptr;
}
RE_HOOK(0x43d6b0, dc_target_validate_43d6b0, "56 57 8b 7c 24 0c 57");

// FUNCTION: STTA 0x438190
void __cdecl state_by_f8_stop_438190(void* p) {
    const int s = at<int>(p, 0xf8);
    if (s == 1) {
        const uint32_t v = at<uint32_t>(p, 0x58) & 4;
        at<int>(p, 0x60) = 4;
        at<int>(p, 0x64) = 1;
        at<uint32_t>(p, 0x58) = v;
        target_stop_43e890(p);
    } else if (s == 2) {
        const uint32_t v = at<uint32_t>(p, 0x58) & 4;
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 0x12;
        at<uint32_t>(p, 0x58) = v;
        target_stop_43e890(p);
    } else if (s == 3) {
        const uint32_t v = at<uint32_t>(p, 0x58) | 4;
        at<int>(p, 0x60) = 0x12;
        at<int>(p, 0x64) = 4;
        at<uint32_t>(p, 0x58) = v;
        target_stop_43e890(p);
    }
}
RE_HOOK(0x438190, state_by_f8_stop_438190, "8b 44 24 04 8b 88 f8 00 00 00 49");

// Ersten Eintrag der Liste (+0x2c: +0xf0 / +0xf4) liefern, dessen +0x14 mit c+0x18 überlappt; Rückgabe +0x10 des
// Eintrags.
// FUNCTION: STTA 0x43d480
int __cdecl find_entry_set_flag8_43d480(void* a, int, void* c) {
    for (uint32_t i = 0; i < at<uint32_t>(at<void*>(a, 0x2c), 0xf4); ++i) {
        void* e = at<void**>(at<void*>(a, 0x2c), 0xf0)[i];
        const uint32_t f = at<uint32_t>(e, 0x18);
        if ((at<uint32_t>(c, 0x18) & at<uint32_t>(e, 0x14)) != 0 && (f & 0xc8) == 0 && (f & 0x4000) == 0 &&
            input_dispatch_21c_43d690(ptr_to_int(a), e) == 1 && within_range_43d730(at<void*>(a, 0x2c), e) == 1) {
            at<uint32_t>(a, 0x58) |= 8;
            return at<int>(e, 0x10);
        }
    }
    return 0;
}
RE_HOOK(0x43d480, find_entry_set_flag8_43d480, "53 55 56 57 8b 7c 24 14 33 db");

// FUNCTION: STTA 0x43e5d0
int __cdecl candidate_valid_43e5d0(void* a, void* b, int c) {
    const int r = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(a, 0x2c), 0x14)), nullptr);
    if (at<int>(at<void*>(a, 0x2c), 0x10) != at<int>(b, 0x10)) {
        const uint32_t m = at<uint32_t>(as_ptr(r), 0x18);
        const bool ok = (at<uint32_t>(b, 0x14) & m) != 0 || (at<uint32_t>(a, 0x5c) & 1) != 0 ||
                        ((at<uint32_t>(a, 0x5c) & 4) != 0 && at<int>(b, 0x1c) == 0x12);
        if (ok) {
            const uint32_t f = at<uint32_t>(b, 0x18);
            if ((f & 0xc8) == 0 && (f & 0x1004000) == 0 && (f & 0x400000) != 0) {
                if (input_dispatch_21c_43d690(ptr_to_int(a), b) == 0 && c == 1 &&
                    within_range_43d730(at<void*>(a, 0x2c), b) == 1)
                    return 1;
            }
        }
    }
    return 0;
}
RE_HOOK(0x43e5d0, candidate_valid_43e5d0, "56 57 8b 7c 24 0c 6a 00");

// Rückgabe: der neue Wert von +0x60 (7, 6 oder 1).
// FUNCTION: STTA 0x438020
int __cdecl state_enter_f8_438020(void* p) {
    target_stop_43e890(p);
    at<uint32_t>(p, 0x58) |= 0x100;
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    flag7c_bit10_update_49ebc0(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xffbfffff;
    at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xffdfffff;
    const int s = at<int>(p, 0xf8);
    if (s == 1) {
        at<int>(p, 0x60) = 7;
        at<int>(p, 0x64) = 7;
        return 7;
    }
    void* w = at<void*>(p, 0x1c);
    if (s == 0x11) {
        at<uint32_t>(w, 0xc) &= 0xffffffbf;
        at<int>(p, 0x60) = 6;
        at<int>(p, 0x64) = 6;
        return 6;
    }
    at<uint32_t>(w, 0xc) |= 0x40;
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
    return 1;
}
RE_HOOK(0x438020, state_enter_f8_438020, "56 8b 74 24 08 56");

// Drei Eckpunkte (je 0x1c Byte ab obj+0xc, Position bei +8 mit Quaternion obj+0x94 gedreht, um obj+0x60 verschoben und
// mit der Matrix 0x5cee40 transformiert, Byte 7 = Alpha aus +0x7c/+0x78 falls obj+8 Bit 0) an die Methode dev+0xd4
// geben.
// FUNCTION: STTA 0x4312b0
int __cdecl submit_tri_prim_4312b0(int, int, int a3, void* dev, void* obj) {
    float vec[3] = {0.0f, 0.0f, 1.0f};
    const float* top = static_cast<const float*>(stack_top_53c8f0(reinterpret_cast<void*>(0x5cee40)));
    uint8_t elems[3 * 0x1c];
    for (int i = 0; i < 3; ++i) {
        uint8_t* el = elems + i * 0x1c;
        std::memcpy(el, &at<uint8_t>(obj, 0xc + i * 0x1c), 0x1c);
        float* pos = reinterpret_cast<float*>(el + 8);
        quat_rotate_vec3_53d050(&at<float>(obj, 0x94), &at<float>(obj, 0x14 + i * 0x1c), pos);
        pos[0] = at<float>(obj, 0x60) + pos[0];
        pos[1] = at<float>(obj, 0x64) + pos[1];
        pos[2] = pos[2] + at<float>(obj, 0x68);
        float t[3];
        vec3_transform(top, pos, t);
        pos[0] = t[0];
        pos[1] = t[1];
        pos[2] = t[2];
        if (at<uint8_t>(obj, 8) & 1) {
            const double d = (static_cast<double>(g_float_one) -
                              static_cast<double>(at<float>(obj, 0x7c)) / static_cast<double>(at<float>(obj, 0x78))) *
                             static_cast<double>(g_volume_scale);
            el[7] = static_cast<uint8_t>(static_cast<int>(d));
        }
    }
    using DrawFn = int(__cdecl*)(int, void*, int, int, int, const float*, int);
    DrawFn fn = at<DrawFn>(dev, 0xd4);
    return fn(a3, elems, 3, 1, at<int>(obj, 0xa4), vec, -1);
}
RE_HOOK(0x4312b0, submit_tri_prim_4312b0, "83 ec 78 53 55 56 57 68 40 ee 5c 00");

// Schwerpunkt aus Eintrag +0x28 und den Listeneinträgen (+8), Radius = größter Abstand + Eintragsradius (+0x34).
// out_center und out_radius müssen gesetzt sein, sonst passiert nichts.
// FUNCTION: STTA 0x43f7d0
void __cdecl group_center_radius_43f7d0(void* p1, float p2, int mode, float* out_center, float* out_radius) {
    if (!out_center || !out_radius) return;
    int count = 1;
    float best = 0.0f;
    void* list = &at<uint8_t>(p1, 8);
    const float* own = &at<float>(p1, 0x28);
    out_center[0] = own[0];
    out_center[1] = own[1];
    out_center[2] = own[2];
    for (void* n = list_first(list); n; n = list_next(list, n)) {
        ++count;
        out_center[0] = at<float>(n, 0x28) + out_center[0];
        out_center[1] = at<float>(n, 0x2c) + out_center[1];
        out_center[2] = at<float>(n, 0x30) + out_center[2];
    }
    const double s = 1.0 / static_cast<double>(count);
    out_center[0] = static_cast<float>(s * out_center[0]);
    out_center[1] = static_cast<float>(s * out_center[1]);
    out_center[2] = static_cast<float>(s * out_center[2]);
    double d = vec3_distance_53c990(out_center, own);
    d += (mode == 1) ? static_cast<double>(p2) : static_cast<double>(at<float>(p1, 0x34));
    if (d > static_cast<double>(g_volume_min)) best = static_cast<float>(d);
    for (void* e = list_first(list); e; e = list_next(list, e)) {
        const double dd =
            vec3_distance_53c990(out_center, &at<float>(e, 0x28)) + static_cast<double>(at<float>(e, 0x34));
        if (dd > static_cast<double>(best)) best = static_cast<float>(dd);
    }
    *out_radius = best;
}
RE_HOOK(0x43f7d0, group_center_radius_43f7d0, "83 ec 08 55 56 8b 74 24 20");

// Rückgabe: +0 (Flags) nach dem Setzen, im letzten Zweig unbestimmt (hier ebenfalls die Flags).
// FUNCTION: STTA 0x430450
uint32_t __cdecl state_blend_430450(void* p, float t, void* dev) {
    const float f = at<float>(p, 0x28) - at<float>(p, 0x98);
    at<uint32_t>(p, 0) &= 0xffffff5f;
    const double e_ext = static_cast<double>(f) * static_cast<double>(g_float_55c3b0);
    float e = static_cast<float>(e_ext);
    float d = f;
    if (!(f >= g_float_55c380)) d = 8.0f;
    if (!(e_ext >= static_cast<double>(g_float_55c43c))) e = 25.0f;
    float c = delta_wrap_430360(at<float>(p, 0x4c), at<float>(p, 0x54));
    if (!(c >= g_volume_min)) c = c * g_float_55c3a8;
    if (input_dispatch(at<int>(dev, 0xcc), 0x21d, nullptr, nullptr) != 0) {
        at<uint32_t>(p, 0) |= 0x10;
        return at<uint32_t>(p, 0);
    }
    if (f > g_float_55c4e4 && t > d && !(t >= e) && !(c >= x7_const_55c308)) {
        at<uint32_t>(p, 0) |= 0x10;
        return at<uint32_t>(p, 0);
    }
    blend_params_4303a0(p, t, std::bit_cast<int>(e), f);
    const double u = static_cast<double>(g_float_55c358) - static_cast<double>(c) * static_cast<double>(g_float_55c4c0);
    at<float>(p, 0xac) =
        static_cast<float>(u * u - static_cast<double>(g_float_one) + static_cast<double>(g_float_55c37c));
    return at<uint32_t>(p, 0);
}
RE_HOOK(0x430450, state_blend_430450, "83 ec 0c 56 8b 74 24 14 d9 46 28");

// Zwei Winkel (+0x38/+0x3c) mit der Rate g_float_55c3b0 * Framezeit auf ihre Ziele (+0x40/+0x44, begrenzt durch
// +0xb0/+0xac) zubewegen und in +0x48/+0x4c aufsummieren (gefaltet).
// FUNCTION: STTA 0x430030
void __cdecl ease_angles_430030(void* p) {
    const double dt = frame_seconds_avg();
    float a = at<float>(p, 0x40);
    if (a > at<float>(p, 0xb0)) a = at<float>(p, 0xb0);
    float b = at<float>(p, 0x44);
    if (b > at<float>(p, 0xac)) b = at<float>(p, 0xac);
    const double step = dt * static_cast<double>(g_float_55c3b0);
    float& r38 = at<float>(p, 0x38);
    if (a > r38) {
        const double x = step + static_cast<double>(r38);
        r38 = static_cast<float>(x);
        if (x > static_cast<double>(a)) r38 = a;
    } else if (!(a >= r38)) {
        const double y = static_cast<double>(r38) - step;
        r38 = static_cast<float>(y);
        if (!(y >= static_cast<double>(a))) r38 = a;
    }
    float& r3c = at<float>(p, 0x3c);
    if (b > r3c) {
        const double x = step + static_cast<double>(r3c);
        r3c = static_cast<float>(x);
        if (x > static_cast<double>(b)) r3c = b;
    } else if (!(b >= r3c)) {
        const double y = static_cast<double>(r3c) - step;
        r3c = static_cast<float>(y);
        if (!(y >= static_cast<double>(b))) r3c = b;
    }
    float& r48 = at<float>(p, 0x48);
    const double s1 = dt * static_cast<double>(r38) + static_cast<double>(r48);
    r48 = static_cast<float>(s1);
    if (s1 > static_cast<double>(g_float_55c338)) r48 = static_cast<float>(s1 - static_cast<double>(g_float_55c47c));
    if (!(r48 >= g_float_55c4e8)) r48 = r48 + g_float_55c47c;
    float& r4c = at<float>(p, 0x4c);
    const double s2 = dt * static_cast<double>(r3c) + static_cast<double>(r4c);
    r4c = static_cast<float>(s2);
    if (s2 > static_cast<double>(g_float_55c338)) r4c = static_cast<float>(s2 - static_cast<double>(g_float_55c47c));
    if (!(r4c >= g_float_55c4e8)) r4c = r4c + g_float_55c47c;
}
RE_HOOK(0x430030, ease_angles_430030, "e8 db 3e 10 00 8b 4c 24 04 d9 41 40");

// Nachricht 0x335 (Wert q[0]) auf das Objekt anwenden: Zähler +0x54 erhöhen, +0x78 verringern, Zustand 10 oder 9
// setzen.
// FUNCTION: STTA 0x43db70
int __cdecl msg_335_handle_43db70(void* p, int, float* q) {
    const int t = at<int>(p, 0x60);
    if (t == 0xb || t == 0xc || !q || (at<uint32_t>(p, 0x58) & 0x200000)) return 0;
    at<uint32_t>(p, 0x5c) &= 0xffffff7f;
    at<int>(p, 0x54) += static_cast<int>(q[0]);
    input_dispatch(at<int>(at<void*>(p, 0x2c), 0xcc), 0x335, as_ptr(0x12), nullptr);
    if (at<int>(p, 0xb8) != 0) {
        keyed_list_broadcast_49b460(send_122_49ab00(), at<int>(p, 0xb8), 0x335, 0x12, 0, at<int>(p, 0x2c));
    }
    at<float>(p, 0x78) = at<float>(p, 0x78) - q[0];
    if (at<int>(q, 8) == 1) {
        vec_accum_clamp_4a66f0(&at<float>(p, 0x80), &q[3], at<float>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x14), 10.0f,
                               2.0f);
        const uint32_t f = (at<uint32_t>(p, 0x58) & 0xffffdfff) | 1;
        at<int>(p, 0x60) = 0xa;
        at<uint32_t>(p, 0x58) = f;
        at<int>(p, 0xf8) = 1;
        at<int>(p, 0x6c) = 0;
        return enter_state_b_43dce0(p);
    }
    if (at<float>(p, 0x6c) > g_float_55c354 || !(at<float>(at<void*>(p, 0x2c), 0x84) > g_volume_min)) {
        const int r = classify_float_4a58f0(at<float>(p, 0x7c));
        at<int>(p, 0x68) = r;
        if (r >= 1) {
            const uint32_t f = (at<uint32_t>(p, 0x58) & 0xffffdfff) | 1;
            at<int>(p, 0x60) = 9;
            at<int>(p, 0x6c) = 0;
            at<uint32_t>(p, 0x58) = f;
        }
    }
    return enter_state_b_43dce0(p);
}
RE_HOOK(0x43db70, msg_335_handle_43db70, "53 55 56 8b 74 24 10 57 8b 46 60");

// Bughole-Objekt p aus dem Knoten q einrichten: Richtung (+0x58) vom Knoten aus der Liste zu q, Unterobjekte "Bug_Hole"
// (+0x2c) und "BugHoleClosed" (+0x30) in der Liste q+0x28 suchen. Rückgabe 1, wenn beide gefunden.
// FUNCTION: STTA 0x43ca20
int __cdecl bughole_init_43ca20(void* p, void* q) {
    void* found = nullptr;
    if (q) list_foreach_others_48d950(g_node_5d20fc, ptr_to_int(q), reinterpret_cast<void*>(0x43ce00), &found);
    if (!q || !found) {
        bt_log(game_str(0x5645b8));
        at<int>(p, 0x58) = 0;
        at<int>(p, 0x5c) = 0;
        at<uint32_t>(p, 0x60) = 0x3f800000;
        at<int>(p, 0x64) = at<int>(q, 0x10);
        at<int>(p, 0x68) = at<int>(q, 0x14);
        at<int>(p, 0x6c) = at<int>(q, 0x18);
        at<uint32_t>(p, 0x18) |= 0x100000;
    } else {
        at<int>(p, 0x64) = at<int>(found, 0x10);
        at<int>(p, 0x68) = at<int>(found, 0x14);
        at<int>(p, 0x6c) = at<int>(found, 0x18);
        at<float>(p, 0x58) = at<float>(p, 0x64) - at<float>(q, 0x10);
        at<int>(p, 0x60) = 0;
        at<float>(p, 0x5c) = at<float>(p, 0x68) - at<float>(q, 0x14);
        vec3_normalize_53ca50(&at<float>(p, 0x58));
    }
    if (!q) return 0;
    at<int>(p, 0x2c) = 0;
    at<int>(p, 0x30) = 0;
    uint32_t* arr = at<uint32_t*>(q, 0x28);
    if (!arr) return 0;
    for (uint32_t i = 0; i < arr[0]; ++i) {
        const int obj = static_cast<int>(arr[1 + i]);
        const char* name = &at<char>(at<void*>(as_ptr(obj), 0xb4), 0x1c);
        if (strcmpi_crt(name, game_str(0x5645ac)) == 0) at<int>(p, 0x2c) = obj;
        if (strcmpi_crt(name, game_str(0x56459c)) == 0) at<int>(p, 0x30) = obj;
        arr = at<uint32_t*>(q, 0x28);
    }
    if ((at<int>(p, 0x2c) != 0) != (at<int>(p, 0x30) != 0)) bt_message(game_str(0x56451c));
    return (at<int>(p, 0x2c) != 0 && at<int>(p, 0x30) != 0) ? 1 : 0;
}
RE_HOOK(0x43ca20, bughole_init_43ca20, "51 53 8b 5c 24 10 55 56 57 33 ff");

// Summe der Einflüsse der Objekte im Radius c um die Position b für das Objekt mit Kennung a (Antwort auf 0x123).
// Rückgabe in ST0; ohne Antwort g_volume_min.
// FUNCTION: STTA 0x434b00
float __cdecl influence_sum_434b00(int a, const float* b, float c) {
    void* owner = send_122_49ab00();
    bool first_done = false;
    float acc = 0.0f;
    const int r = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(a), nullptr);
    if (r == 0) return g_volume_min;
    void* outer = &at<uint8_t>(owner, 0xc);
    for (void* n = list_first(outer); n; n = list_next(outer, n)) {
        if ((at<uint32_t>(as_ptr(r), 0x18) & at<uint32_t>(n, 8)) == 0) continue;
        void* inner = &at<uint8_t>(n, 0xc);
        for (void* m = list_first(inner); m; m = list_next(inner, m)) {
            const uint32_t f = at<uint32_t>(m, 0x18);
            if (!(f & 0x400000) || (f & 0x10040c8)) continue;
            if (input_dispatch(at<int>(m, 0xcc), 0x21c, nullptr, nullptr) != 0) continue;
            const double d2 = vec3_dist_sq_53c960(b, &at<float>(m, 0x20));
            const float d2f = static_cast<float>(d2);
            const float c2 = c * c;
            if (d2 > static_cast<double>(c2)) continue;
            const float e =
                static_cast<float>((static_cast<double>(at<float>(m, 0x9c)) * static_cast<double>(g_float_55c2f0) +
                                    static_cast<double>(g_float_one)) *
                                   2.0);
            const float* pf = reinterpret_cast<const float*>(
                static_cast<intptr_t>(input_dispatch(at<int>(m, 0xcc), 0x250, nullptr, nullptr)));
            double v = static_cast<double>(e) * static_cast<double>(*pf) *
                       (static_cast<double>(g_float_one) - static_cast<double>(d2f) / static_cast<double>(c2));
            if (!first_done) {
                v += static_cast<double>(g_float_one);
                first_done = true;
            }
            acc = static_cast<float>(v + static_cast<double>(acc));
        }
    }
    return acc;
}
RE_HOOK(0x434b00, influence_sum_434b00, "83 ec 14 53 55 56 e8 f5 5f 06 00");

// ---- Paket w11_9

namespace {
auto* const list_init = re::orig<int __cdecl(void* list)>(0x53bf30);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
void*& g_main_heap = re::global<void*>(0x869d3c);
const float& g_float_55c4c4 = re::global<const float>(0x55c4c4);
const float& g_float_55c370 = re::global<const float>(0x55c370);

// Knoten (0x20 Byte) aus dem Hauptheap vorn in die Liste einhängen; Felder +8 bis +0x1c.
void list_add_entry_43fe40(void* list, int f8, int fc, int f10, int f14) {
    void* n = heap_alloc(static_cast<int>(reinterpret_cast<intptr_t>(g_main_heap)), 0x20);
    if (!n) return;
    at<int>(n, 8) = f8;
    at<int>(n, 0xc) = fc;
    at<int>(n, 0x10) = f10;
    at<int>(n, 0x14) = f14;
    at<int>(n, 0x18) = 0;
    at<int>(n, 0x1c) = 0;
    list_push_front(list, n);
}
}  // namespace

// Zeitgesteuertes Abklingen von +0x7c (um frame_seconds_avg * 0x55c4c4); bei Wert <= g_volume_min (oder NaN) Objekt
// bei +0x4c freigeben, +0x7c auf 0 und Bit 0x400 in +0x18 löschen, sonst die vier Floats ab +0x80 skaliert in das
// Objekt +0x4c ab +0x128 schreiben.
// FUNCTION: STTA 0x43b4c0
void __cdecl fade_step_43b4c0(void* p) {
    const float avg = frame_seconds_avg();
    const double v =
        static_cast<double>(at<float>(p, 0x7c)) - static_cast<double>(avg) * static_cast<double>(g_float_55c4c4);
    at<float>(p, 0x7c) = static_cast<float>(v);
    void* o = at<void*>(p, 0x4c);
    if (!(v > static_cast<double>(g_volume_min))) {
        if (o) {
            spw_object_free_53f970(o);
            at<void*>(p, 0x4c) = nullptr;
        }
        at<int>(p, 0x7c) = 0;
        at<uint32_t>(p, 0x18) &= 0xfffffbffu;
        return;
    }
    if (o) {
        for (int off = 0x128; off < 0x138; off += 4) {
            at<float>(at<void*>(p, 0x4c), off) =
                static_cast<float>(static_cast<double>(at<float>(p, off - 0xa8)) *
                                   static_cast<double>(at<float>(p, 0x7c)) * static_cast<double>(g_float_55c370));
        }
    }
}
RE_HOOK(0x43b4c0, fade_step_43b4c0, "56 8b 74 24 08 e8 46 8a 0f 00");

// Listen bei +8: sucht je Gruppe (Bit 4 in +0x20) das Element mit größtem (+0x9c - +0x98), meldet es per 0x337 an den
// Empfänger aus dem Array bei +0x44 (Zähler +0x98); entfernt tote Empfänger.
// FUNCTION: STTA 0x43f340
void __cdecl list_dispatch_43f340(void* p) {
    int best_plain = 0;
    int best_flag4 = 0;
    void* plain = nullptr;
    void* flag4 = nullptr;
    void* const lst = &at<uint8_t>(p, 8);
    void* n = list_first(lst);
    if (n) {
        do {
            const int d = at<int>(n, 0x9c) - at<int>(n, 0x98);
            const uint32_t fl = at<uint32_t>(n, 0x20);
            if (fl & 4) {
                if (d > best_flag4) {
                    best_flag4 = d;
                    flag4 = n;
                }
            } else if (d > best_plain) {
                best_plain = d;
                plain = n;
            }
            if (fl & 1) return;
            n = list_next(lst, n);
        } while (n);
        if (flag4 && !(at<uint8_t>(p, 0x20) & 4) && at<int>(p, 0x98) > 0) {
            for (int i = 0; i < at<int>(p, 0x98); ++i) {
                void* o = send_11a_49ad60(at<int>(p, 0x48 + i * 4));
                if (!o || !at<int>(o, 0xcc)) {
                    array_remove_43ee40(p, at<int>(p, 0x44 + at<int>(p, 0x98) * 4));
                } else if (kind_class_43ef00(o) == 2) {
                    input_dispatch(at<int>(o, 0xcc), 0x337, flag4, nullptr);
                    break;
                }
            }
        }
        if (plain) {
            void* o = send_11a_49ad60(at<int>(p, 0x44 + at<int>(p, 0x98) * 4));
            if (o && at<int>(o, 0xcc)) {
                input_dispatch(at<int>(o, 0xcc), 0x337, plain, nullptr);
                return;
            }
            array_remove_43ee40(p, at<int>(p, 0x44 + at<int>(p, 0x98) * 4));
            return;
        }
    }
    if (at<int>(p, 0x10) != 0 && at<int>(p, 0x9c) < at<int>(p, 0x98)) {
        void* o = send_11a_49ad60(at<int>(p, 0x44 + at<int>(p, 0x98) * 4));
        if (o && at<int>(o, 0xcc)) {
            input_dispatch(at<int>(o, 0xcc), 0x337, reinterpret_cast<void*>(static_cast<intptr_t>(at<int>(p, 0x10))),
                           nullptr);
            return;
        }
        array_remove_43ee40(p, at<int>(p, 0x44 + at<int>(p, 0x98) * 4));
    }
}
RE_HOOK(0x43f340, list_dispatch_43f340, "83 ec 08 53 55 56 57 8b 7c 24 1c");

// Zwei Listen (+0 und +8) mit festen Einträgen füllen, dritte Liste bei +0x10 initialisieren. Rückgabe: Ergebnis des
// letzten list_init.
// FUNCTION: STTA 0x43fe40
int __cdecl lists_init_43fe40(void* p) {
    list_init(p);
    list_add_entry_43fe40(p, 0x1f, 0x1d, 0, 0);
    list_add_entry_43fe40(p, 0x1c, 0, 0, 0xb);
    list_add_entry_43fe40(p, 0x1d, 1, 0, 0xb);
    list_add_entry_43fe40(p, 0x1e, 0x25, 0, 0xa);
    list_add_entry_43fe40(p, 0x16, 0x23, 0, 0x15);
    void* l2 = &at<uint8_t>(p, 8);
    list_init(l2);
    list_add_entry_43fe40(l2, 0, 0xf, 0, -10);
    list_add_entry_43fe40(l2, 0x18, 0x29, 0, -5);
    list_add_entry_43fe40(l2, 6, 0x10, 0x40200000, 6);
    return list_init(&at<uint8_t>(p, 0x10));
}
RE_HOOK(0x43fe40, lists_init_43fe40, "53 8b 5c 24 08 56 57 53 e8 e3 c0 0f 00");

// ---- Paket w13_1 (Funktionen bis 800 Byte)
namespace {
auto* const list_free_all_4392c0 = re::orig<int __cdecl(void*)>(0x4392c0);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const node_recycle_to_pool_493de0 = re::orig<int __cdecl(void*)>(0x493de0);
auto* const tess_node_recycle_53e5b0 = re::orig<int __cdecl(void*)>(0x53e5b0);
auto* const global_5b8000_addr = re::orig<void* __cdecl()>(0x4f15c0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7ebc_getf = re::orig<float __cdecl()>(0x4edaf0);
auto* const flags20_clear_43f180 = re::orig<void* __cdecl(void*)>(0x43f180);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const fpu_sin = re::orig<double __cdecl(float)>(0x53c9e0);
auto* const fpu_cos = re::orig<double __cdecl(float)>(0x53c9d0);
auto* const fpu_tan = re::orig<double __cdecl(float)>(0x53c5b0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
// Rasterzellen-Besucher: ruft cb(self, Kandidat, ctx) für Objekte in Reichweite; want/skip sind Typmasken.
auto* const grid_visit_cells_4a6e40 = re::orig<void __cdecl(void* cb, void* ctx, int grid, void* self, const float* pos,
                                                            float radius, uint32_t want, uint32_t skip)>(0x4a6e40);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_const_55c32c = re::global<const float>(0x55c32c);
const float& g_float_55c550 = re::global<const float>(0x55c550);
const double& g_double_55c508 = re::global<const double>(0x55c508);
const double& g_double_55c500 = re::global<const double>(0x55c500);

// Ruft 0x54e29a (Rest von __cintrindisp2, x87-Operanden ST1 = a, ST0 = b) und liefert ST0 als float.
float call_cintrindisp2_54e29a(float a, double b) {
    float r;
    __asm {
        fld a
        fld b
        mov eax, 0x54e29a
        call eax
        fstp r
    }
    return r;
}

// Suchradius der Rasterabfrage: Tabellenwert (Typ +0x1c des Objekts o, Eintragsgröße 0x9c, Feld +0x48) mal Feld +0x13c.
float query_radius_scaled_13c(void* p, void* o) {
    void* t = send_122_49ab00();
    const float tbl = at<float>(at<void*>(t, 0xa0), 0x48 + at<int>(o, 0x1c) * 0x9c);
    return static_cast<float>(static_cast<double>(tbl) * static_cast<double>(at<float>(p, 0x13c)));
}

// Annahmetabelle der Switch-Tabelle bei 0x43e564 (Bytetabelle 0x43e578): welche Typen den Modus ersetzen dürfen.
bool group_prio_accepts_43e2e0(int mode, int t) {
    switch (mode) {
        case 0x9e:
            return t == 0xad || t == 0xac || t == 0xab || t == 0xaa || t == 0x9f;
        case 0x9f:
            return t == 0xad || t == 0xac || t == 0xab || t == 0xaa;
        case 0xaa:
            return t == 0xad || t == 0xac || t == 0xab;
        case 0xab:
            return t == 0xad || t == 0xac;
        default:
            return t == 0xad || t == 0xac || t == 0xab || t == 0xaa || t == 0x9f || t == 0x9e;
    }
}
}  // namespace

// Liste leeren, Index +0x14 setzen, danach 0x4392d0 mit der Größenfunktion size_fn.
// FUNCTION: STTA 0x439510
int __cdecl list_reset_set_14_439510(void* h, int idx, int(__cdecl* size_fn)(int)) {
    list_free_all_4392c0(h);
    at<int>(h, 0x14) = idx;
    return list_update_unset_4392d0(h, size_fn);
}
RE_HOOK(0x439510, list_reset_set_14_439510, "56 8b 74 24 08 56 e8 a5 fd ff ff");

// Einträge mit Feld +0xc == 0x20 löschen, Bits außer 0x3b im Low-Byte von +0x58 löschen, dann 0x439480 mit Kennung
// 0x10.
// FUNCTION: STTA 0x433ce0
void* __cdecl field_c_20_clear_433ce0(void* p) {
    list_delete_by_field_c_4393c0(p, 0x20);
    at<uint32_t>(p, 0x58) &= 0xffffff3bu;
    return find_and_update_439480(p, 0x10, reinterpret_cast<int(__cdecl*)(int)>(0x43d030));
}
RE_HOOK(0x433ce0, field_c_20_clear_433ce0, "56 8b 74 24 08 6a 20 56");

// Zufallswert 0..5: 0 gibt 1, 1 bis 3 geben 2, 4 gibt 5, 5 gibt 6.
// FUNCTION: STTA 0x433eb0
int __cdecl random_pick_1_2_5_6_433eb0() {
    const int r = crt_rand_54e0bf() % 6;
    if (r < 1) return 1;
    if (r < 4) return 2;
    return (r >= 5) + 5;
}
RE_HOOK(0x433eb0, random_pick_1_2_5_6_433eb0, "e8 0a a2 11 00 99 b9 06 00 00 00");

// Gewichtete Zufallsauswahl: 15 Gewichte ab +0xe0, Summe bis zum Zufallswert (mod +0x11c) überschritten; Ergebnis Index
// + 0xd (0x1b wird zu 0x1c), 0x1a wenn keines passt.
// FUNCTION: STTA 0x439bd0
int __cdecl weighted_pick_439bd0(void* p) {
    const uint32_t m = static_cast<uint32_t>(crt_rand_54e0bf()) % at<uint32_t>(p, 0x11c);
    int sum = 0;
    for (int i = 0; i < 15; ++i) {
        sum += at<int>(p, 0xe0 + i * 4);
        if (sum > static_cast<int>(m)) {
            const int v = i + 0xd;
            return v == 0x1b ? 0x1c : v;
        }
    }
    return 0x1a;
}
RE_HOOK(0x439bd0, weighted_pick_439bd0, "56 57 33 f6 33 ff e8 e4 44 11 00");

// on != 0: Einträge mit Feld +0xc == 0x1c löschen, +0x58 Low-Byte &= 0x7b, |= 0x40, 0x439480 mit Kennung 0xd;
// sonst +0x58 &= 0xffffff3b und Einträge löschen.
// FUNCTION: STTA 0x433c90
int __cdecl toggle_state_1c_433c90(void* p, int on) {
    if (on) {
        list_delete_by_field_c_4393c0(p, 0x1c);
        uint32_t v = at<uint32_t>(p, 0x58);
        v = (v & 0xffffff7bu) | 0x40u;
        at<uint32_t>(p, 0x58) = v;
        return ptr_to_int(find_and_update_439480(p, 0xd, reinterpret_cast<int(__cdecl*)(int)>(0x43d030)));
    }
    at<uint32_t>(p, 0x58) &= 0xffffff3bu;
    return list_delete_by_field_c_4393c0(p, 0x1c);
}
RE_HOOK(0x433c90, toggle_state_1c_433c90, "8b 44 24 08 56 85 c0 74 28");

// Zeitgeber-Slot nachziehen: Modus +0x90 == 0 und Ziel +0xc8 hat Bit 1 in +0x20 -> Slot 1; Modus 1 ohne das Bit -> Slot
// 0. Rückgabe sonst p.
// FUNCTION: STTA 0x43b400
int __cdecl timer_slot_sync_43b400(void* p) {
    const int mode = at<int>(p, 0x90);
    void* o = at<void*>(p, 0xc8);
    if (mode == 0) {
        if (o && (at<uint8_t>(o, 0x20) & 1)) return ptr_to_int(timer_restart_slot_43b390(p, 1));
    } else if (mode == 1) {
        if (o && !(at<uint8_t>(o, 0x20) & 1)) return ptr_to_int(timer_restart_slot_43b390(p, 0));
    }
    return ptr_to_int(p);
}
RE_HOOK(0x43b400, timer_slot_sync_43b400, "8b 44 24 04 8b 88 90 00 00 00");

// Zustand +0x38 == 7: Stufe +0xf8 zufällig weiterschalten (1 -> 2, 2 -> 3, 3 -> 1 mit Bit 4 in +0x58 löschen).
// FUNCTION: STTA 0x433d70
int __cdecl state_7_random_advance_433d70(void* p) {
    if (at<int>(p, 0x38) != 7) return 0;
    const int f = at<int>(p, 0xf8);
    if (f == 1) {
        at<int>(p, 0xf8) = 2;
        return 0;
    }
    if (f == 2) {
        const int r = crt_rand_54e0bf();
        if (r % 3 == 1) at<int>(p, 0xf8) = 3;
        return r / 3;
    }
    if (f == 3) {
        const int r = crt_rand_54e0bf();
        if (r % 3 == 1) {
            const uint32_t v = at<uint32_t>(p, 0x58) & 0xfffffffbu;
            at<int>(p, 0xf8) = 1;
            at<uint32_t>(p, 0x58) = v;
            return static_cast<int>(v);
        }
        return r / 3;
    }
    return f - 3;
}
RE_HOOK(0x433d70, state_7_random_advance_433d70, "56 8b 74 24 08 83 7e 38 07");

// Zustand +0x38 == 8: Stufe +0xf8 (2 bis 5) weiterschalten, bei 5 zurück auf 1 mit Ziel +0xdc löschen und Einträge 8
// löschen.
// FUNCTION: STTA 0x433de0
int __cdecl state_8_random_advance_433de0(void* p) {
    if (at<int>(p, 0x38) != 8) return 0;
    const int f = at<int>(p, 0xf8);
    switch (f) {
        case 2:
            at<int>(p, 0xf8) = f + 1;
            return f + 1;
        case 3: {
            const int r = crt_rand_54e0bf();
            if (r % 3 == 0) {
                at<uint32_t>(p, 0x58) &= 0xffffdfffu;
                const int v = at<int>(p, 0xf8) + 1;
                at<int>(p, 0xf8) = v;
                return v;
            }
            return r / 3;
        }
        case 4: {
            const int r = crt_rand_54e0bf();
            if (r % 6 == 0) {
                const int v = at<int>(p, 0xf8) + 1;
                at<int>(p, 0xf8) = v;
                return v;
            }
            return r / 6;
        }
        case 5:
            at<int>(p, 0xf8) = 1;
            dispatch_22b_clear_dc_434c90(p);
            return list_delete_by_field_c_4393c0(p, 8);
        default:
            return f;
    }
}
RE_HOOK(0x433de0, state_8_random_advance_433de0, "56 8b 74 24 08 83 7e 38 08");

// Zufälligen Eintrag vom Typ 0x22 aus der Liste (Besitzer = Antwort von global_5b7ec4 auf 0x123), höchstens 10
// Kandidaten.
// FUNCTION: STTA 0x43eaa0
void* __cdecl random_type_22_entry_43eaa0(int owner_id) {
    const int owner = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(owner_id), nullptr);
    if (!owner) return nullptr;
    void* list = bytes_at(as_ptr(owner), 0xc);
    void* cand[10];
    int n = 0;
    for (void* e = list_first(list); e; e = list_next(list, e)) {
        if (at<int>(e, 0x1c) == 0x22) {
            cand[n++] = e;
            if (n >= 10) break;
        }
    }
    if (n == 0) return nullptr;
    return cand[crt_rand_54e0bf() % n];
}
RE_HOOK(0x43eaa0, random_type_22_entry_43eaa0, "8b 44 24 04 83 ec 28 53 56 33 f6");

// Rasterabfrage-Rückruf: nächstes Ziel je Klasse (Antwort auf 0x229, bis 2 und darüber) nach Abstandsquadrat; ctx +0/+4
// Ziele, +8/+0xc Abstände, +0x18 Prüfobjekt. Gibt immer 1 zurück.
// FUNCTION: STTA 0x435af0
int __cdecl nearest_by_class_435af0(void* self, void* cand, void* ctx) {
    if (candidate_valid_43e5d0(at<void*>(ctx, 0x18), cand, 1)) {
        const uint32_t cls = static_cast<uint32_t>(input_dispatch(at<int>(cand, 0xcc), 0x229, nullptr, nullptr));
        const double d = vec3_dist_sq_53c960(&at<float>(self, 0x20), &at<float>(cand, 0x20));
        if (cls <= 2) {
            if (!(d >= static_cast<double>(at<float>(ctx, 8)))) {
                at<float>(ctx, 8) = static_cast<float>(d);
                at<void*>(ctx, 0) = cand;
            }
        } else if (!(d >= static_cast<double>(at<float>(ctx, 0xc)))) {
            at<float>(ctx, 0xc) = static_cast<float>(d);
            at<void*>(ctx, 4) = cand;
        }
    }
    return 1;
}
RE_HOOK(0x435af0, nearest_by_class_435af0, "56 8b 74 24 0c 57 8b 7c 24 14 6a 01");

// Allen Zielen des Objekts +0x2c (Liste +0xf0, Anzahl +0xf4), die 0x43e5d0 annimmt, Nachricht 0x362 mit ihrer Kennung
// (+0x10) an das Ziel schicken (Typ 0xd/0xe: das Objekt selbst, sonst Objekt zu +0xfc).
// FUNCTION: STTA 0x43e230
void __cdecl send_362_to_targets_43e230(void* p) {
    void* o = at<void*>(p, 0x2c);
    const int owner = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(o, 0x14)), nullptr);
    o = at<void*>(p, 0x2c);
    void* tgt = o;
    const int type = at<int>(o, 0x1c);
    if (type != 0xd && type != 0xe) tgt = send_11a_49ad60(at<int>(p, 0xfc));
    if (!tgt || !owner) return;
    o = at<void*>(p, 0x2c);
    uint32_t i = 0;
    if (at<uint32_t>(o, 0xf4) == 0) return;
    do {
        void* e = at<void*>(at<void*>(o, 0xf0), static_cast<int>(i * 4));
        if (candidate_valid_43e5d0(p, e, 1)) {
            input_dispatch(at<int>(tgt, 0xcc), 0x362, as_ptr(at<int>(e, 0x10)), nullptr);
        }
        o = at<void*>(p, 0x2c);
        ++i;
    } while (i < at<uint32_t>(o, 0xf4));
}
RE_HOOK(0x43e230, send_362_to_targets_43e230, "53 55 56 57 8b 7c 24 14 6a 00");

// Ziel-Effekte freigeben: Knoten +0x144 und +0x104 recyceln, Bits löschen, Ziel stoppen, Nachricht 0x91c. Rückgabe:
// Adresse von 0x5b8000.
// FUNCTION: STTA 0x433f10
void* __cdecl release_target_effects_433f10(void* p) {
    if (at<void*>(p, 0x144)) {
        tess_node_recycle_53e5b0(at<void*>(p, 0x144));
        at<int>(p, 0x144) = 0;
    }
    at<uint32_t>(p, 0x58) &= 0xfffbffffu;
    if (at<void*>(p, 0x104)) {
        node_recycle_to_pool_493de0(at<void*>(p, 0x104));
        at<int>(p, 0x104) = 0;
    }
    at<uint32_t>(at<void*>(p, 0x2c), 0x18) &= 0xffbfffffu;
    dispatch_22b_clear_dc_434c90(p);
    target_stop_43e890(p);
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    flag7c_bit10_update_49ebc0(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    void* o = at<void*>(p, 0x2c);
    input_dispatch(global_5b7e88_get(), 0x91c, as_ptr(at<int>(o, 0x10)), as_ptr(at<int>(o, 0x1c)));
    return global_5b8000_addr();
}
RE_HOOK(0x433f10, release_target_effects_433f10, "56 8b 74 24 08 8b 86 44 01 00 00");

// Rasterabfrage-Rückruf: Kandidat annehmen, wenn 0x43e5d0 zustimmt und (ctx +8 == 0 oder er vor dem Objekt liegt,
// Skalarprodukt mit +0x54..+0x5c des Unterobjekts +0xc4 mindestens g_volume_min). Dann ctx +4 = 1, Ziel ctx[0] bekommt
// Position und Kennung. Rückgabe -1 bei Treffer (Abbruch), sonst 1.
// FUNCTION: STTA 0x43d1b0
int __cdecl query_pick_in_front_43d1b0(void* self, void* cand, void* ctx) {
    input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(self, 0x14)), nullptr);
    if (!candidate_valid_43e5d0(at<void*>(ctx, 0), cand, 1)) return 1;
    if (at<int>(ctx, 8) != 0) {
        void* q = at<void*>(self, 0xc4);
        const double dot = (static_cast<double>(at<float>(cand, 0x28)) - static_cast<double>(at<float>(self, 0x28))) *
                               at<float>(q, 0x5c) +
                           (static_cast<double>(at<float>(cand, 0x24)) - static_cast<double>(at<float>(self, 0x24))) *
                               at<float>(q, 0x58) +
                           (static_cast<double>(at<float>(cand, 0x20)) - static_cast<double>(at<float>(self, 0x20))) *
                               at<float>(q, 0x54);
        if (!(dot >= static_cast<double>(g_volume_min))) return 1;
    }
    void* t = at<void*>(ctx, 0);
    at<int>(ctx, 4) = 1;
    at<int>(t, 0x48) = 0;
    at<int>(t, 0x3c) = at<int>(cand, 0x20);
    at<int>(t, 0x40) = at<int>(cand, 0x24);
    at<int>(t, 0x44) = at<int>(cand, 0x28);
    at<int>(t, 0x4c) = at<int>(cand, 0x10);
    return -1;
}
RE_HOOK(0x43d1b0, query_pick_in_front_43d1b0, "53 8b 5c 24 08 56 57 8b 43 14 6a 00");

// Rasterabfrage-Rückruf: wie 0x435af0, aber mit Rang: kleinere Klasse (0 bis 2) gewinnt, bei gleicher Klasse der nähere
// Kandidat (ctx +0x10 Klasse, +8 Abstand); Klassen über 2 nur nach Abstand (ctx +4/+0xc). Gibt immer 1 zurück.
// FUNCTION: STTA 0x435a30
int __cdecl nearest_by_class_prio_435a30(void* self, void* cand, void* ctx) {
    if (!candidate_valid_43e5d0(at<void*>(ctx, 0x18), cand, 1)) return 1;
    const float d = static_cast<float>(vec3_dist_sq_53c960(&at<float>(self, 0x20), &at<float>(cand, 0x20)));
    const uint32_t cls = static_cast<uint32_t>(input_dispatch(at<int>(cand, 0xcc), 0x229, nullptr, nullptr));
    if (cls <= 2) {
        const uint32_t cur = at<uint32_t>(ctx, 0x10);
        if (cls < cur) {
            at<uint32_t>(ctx, 0x10) = cls;
            at<void*>(ctx, 0) = cand;
            at<float>(ctx, 8) = d;
            return 1;
        }
        if (cls != cur) return 1;
        if (!(d >= at<float>(ctx, 8))) {
            at<void*>(ctx, 0) = cand;
            at<uint32_t>(ctx, 0x10) = cls;
            at<float>(ctx, 8) = d;
        }
        return 1;
    }
    if (!(d >= at<float>(ctx, 0xc))) {
        at<void*>(ctx, 4) = cand;
        at<float>(ctx, 0xc) = d;
    }
    return 1;
}
RE_HOOK(0x435a30, nearest_by_class_prio_435a30, "56 8b 74 24 10 57 8b 7c 24 10");

// Ziel suchen: Rasterabfrage um das Objekt +0x2c mit Rückruf 0x435010; bei Treffer Kennung des Ziels per 0x434cd0
// setzen. Nur, wenn Bit 8 in +0x5c fehlt.
// FUNCTION: STTA 0x435180
void __cdecl pick_target_435180(void* p) {
    if (at<uint8_t>(p, 0x5c) & 8) return;
    struct Ctx {
        void* best;
        int unused;
        float dist;
        int owner;
        void* self;
    } ctx = {nullptr, 0, std::bit_cast<float>(0x5bb1a2bcu), 0, p};
    ctx.owner = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
    void* o = at<void*>(p, 0x2c);
    const float radius = query_radius_scaled_13c(p, o);
    grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x435010), &ctx, global_5b7ff4_get(), o, &at<float>(o, 0x20),
                            radius, 0x400000, 0x10040c8);
    if (ctx.best) replace_id_434cd0(p, at<int>(ctx.best, 0x10));
}
RE_HOOK(0x435180, pick_target_435180, "83 ec 14 56 8b 74 24 1c f6 46 5c 08");

// Rekursive Zeitfortschreibung eines Baums: +0x38 um die Frame-Zeit erhöhen; Bits 1 und 2 in +0x20 nach Ablauf
// (Schwelle 0x55c4c4, Anzahl +0x98 > 0) zurücknehmen; Zustandsfunktion je nach Bit 1/2; dann alle Kinder (Liste +8)
// ebenso. Rückgabe 0.
// FUNCTION: STTA 0x43f270
int __cdecl tree_time_update_43f270(void* p) {
    const double t = static_cast<double>(frame_seconds_avg()) + static_cast<double>(at<float>(p, 0x38));
    at<float>(p, 0x38) = static_cast<float>(t);
    const uint32_t fl = at<uint32_t>(p, 0x20);
    if ((fl & 2) && t > static_cast<double>(g_float_55c4c4) && at<int>(p, 0x98) > 0)
        at<uint32_t>(p, 0x20) = fl & 0xfffffffdu;
    if ((at<uint8_t>(p, 0x20) & 1) && t > static_cast<double>(g_float_55c4c4) && at<int>(p, 0x98) > 0) {
        void* lst = bytes_at(p, 8);
        bool found = false;
        for (void* n = list_first(lst); n; n = list_next(lst, n)) {
            if (at<uint8_t>(n, 0x20) & 1) {
                found = true;
                break;
            }
        }
        if (!found) flags20_clear_43f180(p);
    }
    const uint32_t f = at<uint32_t>(p, 0x20);
    if (!(f & 1)) {
        list_dispatch_43f340(p);
    } else if (!(f & 2)) {
        targets_overflow_43f500(p);
    }
    void* lst = bytes_at(p, 8);
    for (void* n = list_first(lst); n;) {
        tree_time_update_43f270(n);
        n = list_next(lst, n);
    }
    return 0;
}
RE_HOOK(0x43f270, tree_time_update_43f270, "56 8b 74 24 08 57 e8 95 4c 0f 00");

// Zielmodus des Unterobjekts +0x100 (+0x24c) wählen: mit Ziel +0x10c Modus 7 und Zielposition ab +0x220 (Höhe +
// 0x55c310), sonst nach Stufe +0xf8 Modus 3 (Höhenprüfung per 0x544540, ab 60 Einheiten über Boden Stufe 2) oder 8.
// Setzt +0x60/+0x64 = 1.
// FUNCTION: STTA 0x438990
void __cdecl mode_select_438990(void* p) {
    void* st = at<void*>(p, 0x100);
    if (at<void*>(p, 0x10c)) {
        at<int>(st, 0x24c) = 7;
        void* t = at<void*>(p, 0x10c);
        at<int>(st, 0x220) = at<int>(t, 0x28);
        at<int>(st, 0x224) = at<int>(t, 0x2c);
        at<int>(st, 0x228) = at<int>(t, 0x30);
        at<float>(st, 0x228) =
            static_cast<float>(static_cast<double>(at<float>(st, 0x228)) + static_cast<double>(g_float_55c310));
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        return;
    }
    const int f = at<int>(p, 0xf8);
    if (f == 1) {
        at<int>(st, 0x24c) = 3;
        void* o = at<void*>(p, 0x2c);
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        uint32_t raw[3] = {at<uint32_t>(o, 0x20), at<uint32_t>(o, 0x24), at<uint32_t>(o, 0x28)};
        float* v = reinterpret_cast<float*>(raw);
        grid_tri_height_544540(global_5b7f14_get(), v);
        if (!(static_cast<double>(v[2]) + static_cast<double>(g_float_55c550) >=
              static_cast<double>(at<float>(at<void*>(p, 0x2c), 0x28)))) {
            at<int>(p, 0xf8) = 2;
        }
    } else if (f == 2) {
        at<int>(st, 0x24c) = 8;
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
    }
}
RE_HOOK(0x438990, mode_select_438990, "83 ec 0c 56 8b 74 24 14");

// Ziel suchen (Rasterabfrage mit Rückruf 0x435a30), Ziel-Nachricht 0x344 einmalig (Bit 8 in +0x204) auslösen; bei
// Treffer Kennung per 0x434cd0 setzen, +0x60 = 0x15, Bit 0x2000 in +0x58, +0x64 = 1. Nur mit Unterobjekt +0x100.
// FUNCTION: STTA 0x436d80
void __cdecl acquire_target_436d80(void* p) {
    void* st = at<void*>(p, 0x100);
    if (!st) return;
    // ctx +4 und +0xc (zweites Ziel und Abstand) sind im Original uninitialisiert und hier ohne Wirkung auf das
    // Ergebnis.
    struct Ctx {
        void* best;
        void* best2;
        float dist;
        float dist2;
        uint32_t cls;
        int owner;
        void* self;
    } ctx = {nullptr, nullptr, std::bit_cast<float>(0x5bb1a2bcu), 0.0f, 99999u, 0, p};
    ctx.owner = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
    dispatch_22b_clear_dc_434c90(p);
    if (!(at<uint8_t>(st, 0x204) & 8) && at<int>(st, 0x30c) != 0) {
        send_344_if_match_43e170(p, at<int>(st, 0x30c));
        at<uint32_t>(st, 0x204) |= 8;
    }
    void* o = at<void*>(p, 0x2c);
    const float radius = query_radius_scaled_13c(p, o);
    grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x435a30), &ctx, global_5b7ff4_get(), o, &at<float>(o, 0x20),
                            radius, 0x400000, 0x10040c8);
    if (ctx.best) {
        replace_id_434cd0(p, at<int>(ctx.best, 0x10));
        at<uint32_t>(p, 0x58) |= 0x2000;
        at<int>(p, 0x60) = 0x15;
        at<int>(p, 0x64) = 1;
    }
}
RE_HOOK(0x436d80, acquire_target_436d80, "83 ec 1c 56 8b 74 24 24 57");

// Ziel suchen ohne Bit 8 in +0x5c: mit Bit 0x80000 in +0x58 Rasterabfrage mit Rückruf 0x43d1b0 (Bit löschen, Rückgabe
// ctx +4), sonst das erste Ziel aus der Liste +0xf0 des Objekts +0x2c nehmen, das 0x43e5d0 annimmt (Position nach
// +0x3c, Kennung nach +0x4c, +0x48 = 0). Rückgabe 1 bei Fund, sonst 0.
// FUNCTION: STTA 0x43d090
int __cdecl target_find_43d090(void* p) {
    if (at<uint8_t>(p, 0x5c) & 8) return 0;
    void* o = at<void*>(p, 0x2c);
    struct Ctx {
        void* self;
        int found;
        int flag;
    } ctx = {p, 0, 0};
    if (at<int>(o, 0x1c) == 0x16 && !(at<uint8_t>(p, 0x5d) & 1)) ctx.flag = 1;
    if (at<uint32_t>(p, 0x58) & 0x80000) {
        o = at<void*>(p, 0x2c);
        const float radius = query_radius_scaled_13c(p, o);
        grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x43d1b0), &ctx, global_5b7ff4_get(), o, &at<float>(o, 0x20),
                                radius, 0x400000, 0x10000c8);
        at<uint32_t>(p, 0x58) &= 0xfff7ffffu;
        return ctx.found;
    }
    if (at<uint32_t>(o, 0xf4) == 0) return 0;
    uint32_t i = 0;
    do {
        void* e = at<void*>(at<void*>(o, 0xf0), static_cast<int>(i * 4));
        if (candidate_valid_43e5d0(p, e, 1)) {
            at<int>(p, 0x48) = 0;
            at<int>(p, 0x3c) = at<int>(e, 0x20);
            at<int>(p, 0x40) = at<int>(e, 0x24);
            at<int>(p, 0x44) = at<int>(e, 0x28);
            at<int>(p, 0x4c) = at<int>(e, 0x10);
            return 1;
        }
        o = at<void*>(p, 0x2c);
        ++i;
    } while (i < at<uint32_t>(o, 0xf4));
    return 0;
}
RE_HOOK(0x43d090, target_find_43d090, "83 ec 0c 53 56 8b 74 24 18 57");

// Drehung als Quaternion fortschreiben: Zeit +0x7c um die Frame-Zeit erhöhen (über +0x78: Nachricht 0x1c14 an
// msg_target), sonst Geschwindigkeit +0x74 um Schwerkraft verringern, +0x60/+0x64/+0x68 fortschreiben, Winkel +0x8c um
// dt*+0x90 erhöhen und auf 0 bis 2 Pi bringen (0x54e29a), Quaternion (sin(a/2) * Achse +0x80, cos(a/2)) nach +0x94 bis
// +0xa0 schreiben.
// FUNCTION: STTA 0x431170
void __cdecl rotation_quat_update_431170(void*, void* p, int msg_target) {
    const float dt = frame_seconds_avg();
    const double t = static_cast<double>(dt) + static_cast<double>(at<float>(p, 0x7c));
    at<float>(p, 0x7c) = static_cast<float>(t);
    if (t > static_cast<double>(at<float>(p, 0x78))) {
        message_queue_add_norc_5381f0(msg_target, 0x1c14, ptr_to_int(p), 0);
        return;
    }
    const double g = static_cast<double>(global_5b7ebc_getf());
    const double v = static_cast<double>(at<float>(p, 0x74)) - g * static_cast<double>(dt);
    at<float>(p, 0x74) = static_cast<float>(v);
    at<float>(p, 0x60) = static_cast<float>(static_cast<double>(dt) * at<float>(p, 0x6c) + at<float>(p, 0x60));
    at<float>(p, 0x64) = static_cast<float>(static_cast<double>(dt) * at<float>(p, 0x70) + at<float>(p, 0x64));
    at<float>(p, 0x68) = static_cast<float>(v * static_cast<double>(dt) + at<float>(p, 0x68));
    const double a = static_cast<double>(dt) * at<float>(p, 0x90) + at<float>(p, 0x8c);
    at<float>(p, 0x8c) = static_cast<float>(a);
    if (!(a >= static_cast<double>(g_volume_min)))
        at<float>(p, 0x8c) = call_cintrindisp2_54e29a(static_cast<float>(a), g_double_55c508);
    if (at<float>(p, 0x8c) > g_float_55c47c)
        at<float>(p, 0x8c) = call_cintrindisp2_54e29a(at<float>(p, 0x8c), g_double_55c500);
    const double s =
        fpu_sin(static_cast<float>(static_cast<double>(at<float>(p, 0x8c)) * static_cast<double>(x7_const_55c308)));
    at<float>(p, 0x94) = static_cast<float>(s * at<float>(p, 0x80));
    at<float>(p, 0x98) = static_cast<float>(s * at<float>(p, 0x84));
    at<float>(p, 0x9c) = static_cast<float>(s * at<float>(p, 0x88));
    at<float>(p, 0xa0) = static_cast<float>(
        fpu_cos(static_cast<float>(static_cast<double>(at<float>(p, 0x8c)) * static_cast<double>(x7_const_55c308))));
}
RE_HOOK(0x431170, rotation_quat_update_431170, "51 56 e8 99 2d 10 00 d9 5c 24 04");

// Ambush-Zone: Rasterabfrage (Rückruf 0x431c60) liefert den kleinsten Abstand ctx[2]. Mit Bit 2 in +0xc: außerhalb des
// Radius
// (+0x1c) alles zurücksetzen, sonst 0x431d30(p, 0x1a). Ohne Bit 2: Abstand nachführen (+0x20), bei Nähe (unter 25 oder
// innerhalb von 8 Einheiten Zuwachs und im Radius) Nachricht 0x335 an alle Mitglieder (+0x38, Anzahl +0x2c) und Bit 2
// setzen.
// FUNCTION: STTA 0x431b00
void __cdecl ambush_zone_update_431b00(void* p) {
    struct Ctx {
        void* self;
        int owner_field8;
        float dist;
    } ctx;
    const int r = input_dispatch(global_5b7ec4_get(), 0x11b, nullptr, nullptr);
    ctx.self = p;
    ctx.owner_field8 = at<int>(as_ptr(r), 8);
    ctx.dist = std::bit_cast<float>(0x5bb1a2bcu);
    grid_visit_cells_4a6e40(reinterpret_cast<void*>(0x431c60), &ctx, global_5b7ff4_get(), nullptr, &at<float>(p, 0x10),
                            at<float>(p, 0x1c), 0x400000, 0x10040c8);
    const float dist = ctx.dist;
    const uint32_t flags = at<uint32_t>(p, 0xc);
    const double rr = static_cast<double>(at<float>(p, 0x1c)) * static_cast<double>(at<float>(p, 0x1c));
    if (flags & 2) {
        if (rr < static_cast<double>(dist)) {
            at<uint32_t>(p, 0x20) = 0x5bb1a2bcu;
            at<uint32_t>(p, 0xc) = flags & 0xfffffff9u;
            for (int i = 0; i < 15; ++i) at<uint32_t>(p, 0x1dc + i * 4) &= 0xfffffffeu;
            return;
        }
        ambush_zone_send_335_431d30(p, 0x1a);
        return;
    }
    const float d20 = at<float>(p, 0x20);
    if (!(dist >= d20)) {
        at<float>(p, 0x20) = dist;
        return;
    }
    bool send = !(d20 >= g_float_55c43c);
    if (!send && !(static_cast<double>(d20) + static_cast<double>(g_float_55c380) >= static_cast<double>(dist))) {
        if (!(static_cast<double>(d20) >= rr)) send = true;
    }
    if (!send) return;
    for (uint32_t i = 0; i < at<uint32_t>(p, 0x2c); ++i) {
        void* m = send_11a_49ad60(at<int>(p, 0x38 + static_cast<int>(i) * 4));
        if (m && at<int>(m, 0xcc) != 0) input_dispatch(at<int>(m, 0xcc), 0x335, as_ptr(0x1a), nullptr);
    }
    at<uint32_t>(p, 0xc) |= 2;
}
RE_HOOK(0x431b00, ambush_zone_update_431b00, "83 ec 0c 56 57 6a 00 6a 00");

// Wurfgeschwindigkeit zu dem Ziel aus 0x43d6b0 berechnen (Abschusswinkel 0x3e19999a, Schwerkraft 0x5b7ebc, Abstand und
// Höhenunterschied), Richtung aus dem Blickvektor des Unterobjekts +0xc4 (+0x54), nach +0x80 schreiben und nach +0x9c
// kopieren; Bits 0x4005 in +0x58, Knoten +0x8c anlegen, wenn nötig.
// FUNCTION: STTA 0x434680
void __cdecl ballistic_launch_434680(void* p) {
    void* tgt = dc_target_validate_43d6b0(p, 1);
    if (!tgt) return;
    const float g = global_5b7ebc_getf();
    void* o = at<void*>(p, 0x2c);
    const float dist = static_cast<float>(vec3_distance_53c990(&at<float>(o, 0x20), &at<float>(tgt, 0x20)));
    o = at<void*>(p, 0x2c);
    const float h =
        static_cast<float>(static_cast<double>(at<float>(tgt, 0x28)) - static_cast<double>(at<float>(o, 0x28)));
    void* q = at<void*>(o, 0xc4);
    uint32_t raw[3] = {at<uint32_t>(q, 0x54), at<uint32_t>(q, 0x58), 0};
    float* v = reinterpret_cast<float*>(raw);
    const float angle = std::bit_cast<float>(0x3e19999au);
    vec3_normalize_53ca50(v);
    v[2] = static_cast<float>(fpu_tan(angle));
    vec3_normalize_53ca50(v);
    const float s0 = static_cast<float>(static_cast<double>(dist) * static_cast<double>(dist) * static_cast<double>(g));
    const double tn = fpu_tan(angle);
    const float k = static_cast<float>(tn * static_cast<double>(dist) - static_cast<double>(h));
    const double cs = fpu_cos(angle);
    double den = cs * static_cast<double>(k);
    den = den + den;
    const float arg = static_cast<float>(static_cast<double>(s0) / den);
    const double r = sqrt_guarded_53c9f0(arg);
    at<float>(p, 0x80) = static_cast<float>(static_cast<double>(v[0]) * r);
    at<float>(p, 0x84) = static_cast<float>(static_cast<double>(v[1]) * r);
    at<float>(p, 0x88) = static_cast<float>(r * static_cast<double>(v[2]));
    if (at<int>(p, 0x8c) == 0) {
        at<void*>(p, 0x8c) = list_node_add_33_4a0630(at<void*>(at<void*>(p, 0x2c), 0xc4), 1, 0, 0);
    }
    at<uint32_t>(p, 0x58) |= 0x4005;
    flag7c_bit8_update_49eb90(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    flag7c_bit10_update_49ebc0(at<void*>(at<void*>(p, 0x2c), 0xc4), 0);
    at<int>(p, 0x9c) = at<int>(p, 0x80);
    at<int>(p, 0xa0) = at<int>(p, 0x84);
    at<int>(p, 0xa4) = at<int>(p, 0x88);
}
RE_HOOK(0x434680, ballistic_launch_434680, "83 ec 14 56 8b 74 24 1c 57 6a 01 56");

// Zufälliges Schwanken der Winkel: Bit 0x40 in +0 kippt zufällig, Drift +0xa8 (begrenzt auf +-+0xac) wandert,
// Zielwinkel +0x4c/+0x54 und +0x48/+0x50 werden über 0x430360 (Winkeldifferenz) in +0x40, +0x44 eingemischt (Gewicht
// +0xa4).
// FUNCTION: STTA 0x430b70
void __cdecl wander_angle_update_430b70(void* p) {
    const int r1 = crt_rand_54e0bf();
    const float u = static_cast<float>(static_cast<double>(r1) * static_cast<double>(g_float_55c4ac));
    const double half_dt = static_cast<double>(frame_seconds_avg()) * static_cast<double>(x7_const_55c308);
    if (half_dt > static_cast<double>(u)) at<uint32_t>(p, 0) ^= 0x40u;
    const int r2 = crt_rand_54e0bf();
    const double step =
        static_cast<double>(r2) * static_cast<double>(g_float_55c4ac) * static_cast<double>(g_const_55c32c);
    double a8;
    if (at<uint8_t>(p, 0) & 0x40) {
        a8 = step + static_cast<double>(at<float>(p, 0xa8));
    } else {
        a8 = static_cast<double>(at<float>(p, 0xa8)) - step;
    }
    at<float>(p, 0xa8) = static_cast<float>(a8);
    if (at<float>(p, 0xa8) > at<float>(p, 0xac)) at<float>(p, 0xa8) = at<float>(p, 0xac);
    const float nac = -at<float>(p, 0xac);
    if (nac > at<float>(p, 0xa8)) at<float>(p, 0xa8) = nac;
    const double sum = static_cast<double>(at<float>(p, 0xa8)) + static_cast<double>(at<float>(p, 0x54));
    float y = static_cast<float>(sum);
    if (sum > static_cast<double>(g_float_55c338))
        y = static_cast<float>(static_cast<double>(y) - static_cast<double>(g_float_55c47c));
    if (!(y >= g_float_55c4e8)) y = static_cast<float>(static_cast<double>(y) + static_cast<double>(g_float_55c47c));
    const double dw1 = delta_wrap_430360(at<float>(p, 0x4c), y);
    float w = static_cast<float>(dw1);
    if (dw1 > static_cast<double>(at<float>(p, 0xac))) w = at<float>(p, 0xac);
    const float nac2 = -at<float>(p, 0xac);
    if (!(w >= nac2)) w = nac2;
    const double dw2 = delta_wrap_430360(at<float>(p, 0x4c), at<float>(p, 0x54));
    double e = dw2;
    if (dw2 > static_cast<double>(at<float>(p, 0xac))) e = at<float>(p, 0xac);
    const float nac3 = -at<float>(p, 0xac);
    if (!(e >= static_cast<double>(nac3))) e = nac3;
    const double om = static_cast<double>(g_float_one) - static_cast<double>(at<float>(p, 0xa4));
    const double comb = om * e + static_cast<double>(w) * static_cast<double>(at<float>(p, 0xa4));
    at<float>(p, 0x44) = static_cast<float>(comb + static_cast<double>(at<float>(p, 0x44)));
    const double dw3 = delta_wrap_430360(at<float>(p, 0x48), at<float>(p, 0x50));
    at<float>(p, 0x40) = static_cast<float>(dw3 + static_cast<double>(at<float>(p, 0x40)));
}
RE_HOOK(0x430b70, wander_angle_update_430b70, "51 56 e8 48 d5 11 00 89 44 24 04");

// Aus den 25 Slots ab +0x234 des Unterobjekts +0x100 den Anführer wählen: nur Objekte vom Typ 0x7a/0x7b, deren Antwort
// auf 0x413 nicht Zustand 0xf hat; höchster Wert +0x64 gewinnt, bei Gleichstand Rangfolge der Typen der ersten
// Listeneinträge
// (+0xd0, Typen 0x9e bis 0xad). Ergebnis: erstes übrig gebliebenes Objekt oder 0.
// FUNCTION: STTA 0x43e2e0
void* __cdecl select_group_member_43e2e0(void* p) {
    void* A[25];
    void* B[25];
    std::memset(B, 0, sizeof B);
    int mode = 0;
    uint32_t maxv = 0;
    uint32_t cnt = 0;
    void* st = at<void*>(p, 0x100);
    for (int i = 0; i < 25; ++i) A[i] = send_11a_49ad60(at<int>(st, 0x234 + i * 4));
    for (int i = 0; i < 25; ++i) {
        if (!A[i]) continue;
        B[i] = as_ptr(input_dispatch(at<int>(A[i], 0xcc), 0x413, nullptr, nullptr));
        if (!B[i] || at<int>(B[i], 0x3c) == 0xf) A[i] = nullptr;
    }
    for (int i = 0; i < 25; ++i) {
        if (!A[i]) continue;
        const int t = at<int>(A[i], 0x1c);
        if (t != 0x7a && t != 0x7b) A[i] = nullptr;
    }
    for (int i = 0; i < 25; ++i) {
        if (A[i] && B[i]) {
            const uint32_t v = at<uint32_t>(B[i], 0x64);
            ++cnt;
            if (v > maxv) maxv = v;
        }
    }
    if (cnt == 0) return nullptr;
    if (cnt > 1) {
        for (int i = 0; i < 25; ++i) {
            if (A[i] && B[i] && at<uint32_t>(B[i], 0x64) < maxv) {
                --cnt;
                A[i] = nullptr;
            }
        }
        if (cnt > 1) {
            for (int i = 0; i < 25; ++i) {
                if (!A[i]) continue;
                void* first = list_first(bytes_at(A[i], 0xd0));
                if (!first) continue;
                const int t = at<int>(first, 0x1c);
                if (group_prio_accepts_43e2e0(mode, t)) mode = t;
            }
            for (int i = 0; i < 25; ++i) {
                if (!A[i]) continue;
                void* first = list_first(bytes_at(A[i], 0xd0));
                if (first && at<int>(first, 0x1c) != mode) A[i] = nullptr;
            }
        }
    }
    for (int i = 0; i < 25; ++i) {
        if (A[i]) return A[i];
    }
    return nullptr;
}
RE_HOOK(0x43e2e0, select_group_member_43e2e0, "81 ec d0 00 00 00");

// ---- Paket w14_1 (Welle 14) ----
namespace {
auto* const fn_4395c0 = re::orig<int __cdecl(void*, int)>(0x4395c0);
auto* const spw_visit_named_children_541970 =
    re::orig<int __cdecl(void*, const void*, void*, void*, const void*, void*)>(0x541970);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const fn_43e730 = re::orig<int __cdecl(void*, const void*)>(0x43e730);
auto* const fn_4309e0 = re::orig<void __cdecl(void*)>(0x4309e0);
auto* const move_probe_rays_42f3a0 = re::orig<void __cdecl(void*)>(0x42f3a0);
auto* const bounce_step_42fe10 = re::orig<void __cdecl(void*)>(0x42fe10);
auto* const orientation_update_42f860 = re::orig<void* __cdecl(void*)>(0x42f860);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const find_or_load_by_name_487470 = re::orig<void* __cdecl(const char*)>(0x487470);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const list_foreach_name_prefix_4881d0 = re::orig<int __cdecl(void*, const void*, void*, void*, int)>(0x4881d0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, const void*)>(0x488dc0);
auto* const random_point_in_rect_4a5930 = re::orig<int __cdecl(void*, float*)>(0x4a5930);
auto* const net_object_add_489930 = re::orig<void* __cdecl(void*, const void*, float, const void*)>(0x489930);
auto* const tree_rebuild_4897a0 = re::orig<void __cdecl(void*)>(0x4897a0);
auto* const fn_43eb90 = re::orig<void* __cdecl(void*, int, const void*, float, int, int, int, int, int, int)>(0x43eb90);
auto* const strlen_or_0 = re::orig<uint32_t __cdecl(const char*)>(0x5454d0);
auto* const strncmp_545470 = re::orig<int __cdecl(const char*, const char*, uint32_t)>(0x545470);
auto* const fn_54e2c2 = re::orig<int __cdecl(int)>(0x54e2c2);
auto* const fn_43dec0 = re::orig<void __cdecl(void*, int, const char*)>(0x43dec0);
auto* const fn_4373b0 = re::orig<void __cdecl(void*, void*)>(0x4373b0);
auto* const fn_437130 = re::orig<void __cdecl(void*, void*)>(0x437130);
auto* const fn_55ba20 = re::orig<int __cdecl(const char*, const char*, int)>(0x55ba20);
auto* const fn_436590 = re::orig<void __cdecl(void*, int*, int*, void*)>(0x436590);
auto* const fn_435830 = re::orig<void __cdecl(void*, int, int, void*)>(0x435830);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const matrix4_euler_xyz_53d3b0 = re::orig<float* __cdecl(const float*, float*)>(0x53d3b0);
auto* const grid_tri_vec3_543f60 = re::orig<int __cdecl(int, const float*, float*)>(0x543f60);
auto* const list_find_byte_e_488520 = re::orig<void* __cdecl(void*, uint32_t)>(0x488520);
auto* const next_same_byte_488560 = re::orig<void* __cdecl(void*, void*)>(0x488560);
const float& const_55c34c = re::global<const float>(0x55c34c);
const float& g_const_55c3b8 = re::global<const float>(0x55c3b8);

// x87-Block aus 0x438740: Summe der drei Abstandsquadrate (v - c+0x20) in Registerbreite, FCOMP gegen 0x55c54c.
// Ergebnis: Bedingungsbits C0 oder C3 gesetzt (Summe <= Grenze oder unordentlich).
bool dist3_sq_le_limit_438740(const float* v, const void* c) {
    unsigned short sw;
    __asm {
        mov edx, v
        mov ecx, c
        fld dword ptr [edx]
        fsub dword ptr [ecx + 0x20]
        fld dword ptr [edx + 4]
        fsub dword ptr [ecx + 0x24]
        fld dword ptr [edx + 8]
        fsub dword ptr [ecx + 0x28]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        faddp st(1), st(0)
        fld st(3)
        fmul st(0), st(4)
        faddp st(1), st(0)
        fcomp dword ptr ds:[0x55c54c]
        fstp st(0)
        fnstsw ax
        fstp st(0)
        fstp st(0)
        mov sw, ax
    }
    return (sw & 0x41) != 0;
}
}  // namespace

// Nachbauten weiter unten in dieser Datei (Paket w17_1).
void __cdecl fn_433260(void* a, void* b, void* c, void* e);
int __cdecl fn_43c3a0(void* p, float scale);

// Richtung zum Ziel: acos-artiger Hilfsaufruf 0x54e1c0 auf (y * Konstante / len), Ergebnis nach *out; liegt z des Ziels
// über dem von +0x20..+0x28 abgeleiteten Wert, wird *out mit 0x55c3a8 multipliziert. 0, wenn len gleich der Untergrenze
// ist.
// FUNCTION: STTA 0x4301a0
__declspec(naked) int __cdecl angle_to_point_4301a0(void* p, const float* q, float* out, float len) {
    __asm {
        sub esp, 0x18
        mov eax, [esp + 0x1c]
        push esi
        fld dword ptr [eax + 0x90]
        fsub dword ptr [eax + 0x20]
        lea esi, [eax + 0x20]
        fstp dword ptr [esp + 4]
        fld dword ptr [eax + 0x94]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 8]
        fld dword ptr [esp + 0x2c]
        fst dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L1
        xor eax, eax
        pop esi
        add esp, 0x18
        ret
    L1:
        fld dword ptr [esp + 8]
        fmul dword ptr ds:[0x55c3a8]
        fdiv dword ptr [esp + 0x20]
        mov eax, 0x54e1c0
        call eax
        mov ecx, [esp + 0x28]
        fstp dword ptr [ecx]
        mov eax, [esi]
        mov edx, [esi + 4]
        mov [esp + 0x10], eax
        mov eax, [esi + 8]
        mov [esp + 0x14], edx
        mov edx, [esp + 0x24]
        mov [esp + 0x18], eax
        mov eax, [edx]
        mov [esp + 4], eax
        fld dword ptr [esp + 4]
        fsub dword ptr [esp + 0x10]
        mov eax, [edx + 4]
        mov [esp + 8], eax
        mov edx, [edx + 8]
        fcomp dword ptr ds:[0x55c324]
        mov [esp + 0xc], edx
        fnstsw ax
        test ah, 0x41
        jnz L2
        fld dword ptr [ecx]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [ecx]
    L2:
        mov eax, 1
        pop esi
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x4301a0, angle_to_point_4301a0, "83 ec 18 8b 44 24 1c 56");

// Wie 0x4301a0, aber mit Winkel über Skalarprodukt aus +0x74/+0x78 und dem Abstand (x87 wie im Original).
// FUNCTION: STTA 0x430250
__declspec(naked) int __cdecl angle_from_velocity_430250(void* p, const float* q, float* out, float len) {
    __asm {
        sub esp, 0x18
        mov eax, [esp + 0x1c]
        push esi
        fld dword ptr [eax + 0x90]
        fsub dword ptr [eax + 0x20]
        lea esi, [eax + 0x20]
        lea ecx, [eax + 0x74]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [eax + 0x94]
        fsub dword ptr [eax + 0x24]
        mov edx, [ecx]
        mov [esp + 4], edx
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x98]
        fsub dword ptr [eax + 0x28]
        mov edx, [ecx + 4]
        mov [esp + 8], edx
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 8]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 4]
        mov ecx, [ecx + 8]
        push ecx
        mov [esp + 0x10], ecx
        faddp st(1), st(0)
        fstp dword ptr [esp]
        mov eax, 0x53c9f0
        call eax
        fmul dword ptr [esp + 0x30]
        add esp, 4
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L1
        fstp st(0)
        xor eax, eax
        pop esi
        add esp, 0x18
        ret
    L1:
        fld dword ptr [esp + 8]
        fmul dword ptr [esp + 0x14]
        fld dword ptr [esp + 4]
        fmul dword ptr [esp + 0x10]
        push ecx
        faddp st(1), st(0)
        fdiv st(0), st(1)
        fstp dword ptr [esp]
        fstp st(0)
        mov eax, 0x53c580
        call eax
        mov ecx, [esp + 0x2c]
        add esp, 4
        fld st(0)
        fstp dword ptr [ecx]
        mov edx, [esi]
        mov eax, [esi + 4]
        mov [esp + 4], edx
        mov edx, [esi + 8]
        mov [esp + 8], eax
        mov eax, [esp + 0x24]
        mov [esp + 0xc], edx
        mov edx, [eax]
        mov [esp + 0x10], edx
        mov edx, [eax + 4]
        mov [esp + 0x14], edx
        mov eax, [eax + 8]
        mov [esp + 0x18], eax
        fld dword ptr [esp + 0x18]
        fsub dword ptr [esp + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz L2
        fmul dword ptr ds:[0x55c3a8]
        mov eax, 1
        pop esi
        fstp dword ptr [ecx]
        add esp, 0x18
        ret
    L2:
        fstp st(0)
        mov eax, 1
        pop esi
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x430250, angle_from_velocity_430250, "83 ec 18 8b 44 24 1c 56");

// Abstand zum Ziel +0x90/+0x94 bestimmen, +0xac/+0xb0 = 1.2, Winkel über 0x4301a0 holen und bei Bit 0x10 in *p
// 0x4305a0, sonst 0x430450 ausführen (x87 wie im Original).
// FUNCTION: STTA 0x430800
__declspec(naked) void __cdecl approach_step_430800(void* p, void* b) {
    __asm {
        push ecx
        push ebx
        push esi
        mov esi, [esp + 0x10]
        push edi
        push ecx
        mov eax, 0x3f99999a
        fld dword ptr [esi + 0x90]
        fsub dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x94]
        lea edi, [esi + 0x90]
        mov [esi + 0xac], eax
        fsub dword ptr [esi + 0x24]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        mov [esi + 0xb0], eax
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fstp dword ptr [esp + 0x18]
        mov ebx, [esp + 0x18]
        lea eax, [esp + 0x10]
        push ebx
        push eax
        push edi
        push esi
        mov eax, 0x4301a0
        call eax
        add esp, 0x14
        test eax, eax
        jz Lend
        mov al, [esi]
        mov ecx, [esp + 0xc]
        test al, 0x10
        mov [esi + 0x54], ecx
        jz L2
        mov edx, [esp + 0x18]
        push edx
        push esi
        mov eax, 0x4305a0
        call eax
        add esp, 8
        pop edi
        pop esi
        pop ebx
        pop ecx
        ret
    L2:
        mov eax, [esp + 0x18]
        push eax
        push ebx
        push esi
        mov eax, 0x430450
        call eax
        add esp, 0xc
    Lend:
        pop edi
        pop esi
        pop ebx
        pop ecx
        ret
    }
}
RE_HOOK(0x430800, approach_step_430800, "51 53 56 8b 74 24 10 57 51");

// Wie 0x430800, aber ohne Parameter b: Abstand begrenzen und mit Faktoren (0x55c3bc, 0x55c4ec, 0x55c30c) in +0x50/+0xa4
// abbilden, Bit 2 in *p bei kleiner Restzeit (x87 wie im Original).
// FUNCTION: STTA 0x4308a0
__declspec(naked) void __cdecl approach_params_4308a0(void* p) {
    __asm {
        push ecx
        push esi
        mov esi, [esp + 0xc]
        push edi
        push ecx
        fld dword ptr [esi + 0x90]
        fsub dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x94]
        lea edi, [esi + 0x90]
        mov eax, 0x3f99999a
        fsub dword ptr [esi + 0x24]
        fld st(0)
        fmul st(0), st(1)
        fld st(2)
        fmul st(0), st(3)
        mov [esi + 0xac], eax
        mov [esi + 0xb0], eax
        faddp st(1), st(0)
        fstp dword ptr [esp]
        fstp st(0)
        fstp st(0)
        mov eax, 0x53c9f0
        call eax
        fstp dword ptr [esp + 0x14]
        mov eax, [esp + 0x14]
        lea ecx, [esp + 0xc]
        push eax
        push ecx
        push edi
        push esi
        mov eax, 0x4301a0
        call eax
        add esp, 0x14
        test eax, eax
        jz Lend
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x55c3bc]
        mov edx, [esp + 8]
        mov [esi + 0x54], edx
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 1
        jz L1
        fstp st(0)
        fld dword ptr ds:[0x55c324]
    L1:
        fmul dword ptr ds:[0x55c4ec]
        fcom dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L2
        fstp st(0)
        fld dword ptr ds:[0x55c30c]
    L2:
        fld dword ptr [esi + 0x28]
        fcomp dword ptr [esi + 0x98]
        fnstsw ax
        test ah, 1
        jz L3
        fld dword ptr ds:[0x55c398]
        fsub st(0), st(1)
        mov dword ptr [esi + 0xa4], 0x3f800000
        fstp dword ptr [esi + 0x50]
        fstp st(0)
        fld dword ptr [esi + 0x28]
        fsub dword ptr [esi + 0x34]
        fstp dword ptr [esp + 0x10]
        mov eax, 0x533f20
        call eax
        fmul dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 1
        jz Lend
        mov eax, [esi]
        pop edi
        or al, 2
        mov [esi], eax
        pop esi
        pop ecx
        ret
    L3:
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esi + 0x50], 0x3dcccccd
        fstp dword ptr [esi + 0xa4]
    Lend:
        pop edi
        pop esi
        pop ecx
        ret
    }
}
RE_HOOK(0x4308a0, approach_params_4308a0, "51 56 8b 74 24 0c 57 51");

// Vektor aus +0x54 um den Winkel drehen (x/y), nach +0x9c bis +0xa4 und per Nachricht 0x13 an das Ziel von +0xc8,
// danach 0x43d890(p, 0) und 0x4340e0(p). x87 wie im Original.
// FUNCTION: STTA 0x4349b0
__declspec(naked) void __cdecl rotate_and_notify_4349b0(void* p, float angle) {
    __asm {
        sub esp, 0xc
        push esi
        mov esi, [esp + 0x14]
        push edi
        mov edi, [esp + 0x1c]
        mov eax, [esi + 0x2c]
        push edi
        mov ecx, [eax + 0xc4]
        add ecx, 0x54
        mov edx, [ecx]
        mov [esp + 0xc], edx
        mov eax, [ecx + 4]
        mov [esp + 0x10], eax
        mov ecx, [ecx + 8]
        mov [esp + 0x14], ecx
        mov eax, 0x53c9d0
        call eax
        fmul dword ptr [esp + 0xc]
        push edi
        fstp dword ptr [esp + 0x20]
        mov eax, 0x53c9e0
        call eax
        fmul dword ptr [esp + 0x14]
        push edi
        fsubr dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x28]
        mov eax, 0x53c9d0
        call eax
        fmul dword ptr [esp + 0x18]
        push edi
        fstp dword ptr [esp + 0x28]
        mov eax, 0x53c9e0
        call eax
        fmul dword ptr [esp + 0x18]
        mov edx, [esp + 0x2c]
        lea eax, [esi + 0x9c]
        mov ecx, edx
        mov [esp + 0x18], edx
        fadd dword ptr [esp + 0x28]
        mov [eax], ecx
        mov ecx, [esp + 0x20]
        fstp dword ptr [esp + 0x1c]
        mov edx, [esp + 0x1c]
        mov [eax + 4], edx
        lea edx, [esp + 0x18]
        push edx
        mov [eax + 8], ecx
        mov eax, [esi + 0x2c]
        mov ecx, [eax + 0xc4]
        mov edx, [eax + 0xc8]
        add ecx, 0x1c
        push ecx
        push 0x13
        push edx
        mov eax, 0x5381c0
        call eax
        push 0
        push esi
        mov eax, 0x43d890
        call eax
        push esi
        mov eax, 0x4340e0
        call eax
        add esp, 0x2c
        pop edi
        pop esi
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x4349b0, rotate_and_notify_4349b0, "83 ec 0c 56 8b 74 24 14 57");

// Zustand 0x24: Bit 0x200 in +0x58 löschen, +0xf8 per Zufallsauswahl 1/2/5/6 (0x433eb0) setzen.
// FUNCTION: STTA 0x433ee0
void __cdecl state_24_random_advance_433ee0(void* p) {
    if (at<int>(p, 0x38) == 0x24) {
        at<uint32_t>(p, 0x58) &= 0xfffffdffu;
        at<int>(p, 0xf8) = random_pick_1_2_5_6_433eb0();
    }
}
RE_HOOK(0x433ee0, state_24_random_advance_433ee0, "56 8b 74 24 08 83 7e 38 24");

// Typ 0x15/0x16/3: +0xf8 von 1 auf 2; sonst bei Bit 0x200 in +0x58 Ziel +0xec anlaufen, Bit löschen und +0xf8 = 1.
// FUNCTION: STTA 0x433d10
void __cdecl state_toggle_f8_433d10(void* p) {
    const int t = at<int>(p, 0x38);
    if (t == 0x15 || t == 0x16 || t == 3) {
        if (at<int>(p, 0xf8) == 1) {
            at<int>(p, 0xf8) = 2;
            return;
        }
        if (at<uint32_t>(p, 0x58) & 0x200) {
            fn_43e730(p, bytes_at(p, 0xec));
            at<uint32_t>(p, 0x58) &= 0xfffffdffu;
            at<int>(p, 0xf8) = 1;
        }
    }
}
RE_HOOK(0x433d10, state_toggle_f8_433d10, "56 8b 74 24 08 8b 46 38 83 f8 15");

// Für jeden Eintrag in Slot 0 und in Slot +0x14 der Liste c: 0x433260(a, b, c, Eintrag).
// FUNCTION: STTA 0x4336d0
void __cdecl slots_foreach_4336d0(void* a, void* b, void* list) {
    for (void* e = list_first_slot_439440(list, 0); e; e = list_next_slot_439460(list, e, 0)) fn_433260(a, b, list, e);
    for (void* e = list_first_slot_439440(list, at<int>(list, 0x14)); e;
         e = list_next_slot_439460(list, e, at<int>(list, 0x14)))
        fn_433260(a, b, list, e);
}
RE_HOOK(0x4336d0, slots_foreach_4336d0, "53 55 56 8b 74 24 18 57 6a 00 56");

// Bit 0x1000 in +0x18 setzen, 0x4395c0(p, 0) wiederholen bis 0, Bit löschen. Rückgabe: neuer Wert von +0x18.
// FUNCTION: STTA 0x43b280
uint32_t __cdecl drain_with_flag_1000_43b280(void* p) {
    at<uint32_t>(p, 0x18) |= 0x1000;
    while (fn_4395c0(p, 0) != 0) {
    }
    const uint32_t f = at<uint32_t>(p, 0x18) & 0xffffefffu;
    at<uint32_t>(p, 0x18) = f;
    return f;
}
RE_HOOK(0x43b280, drain_with_flag_1000_43b280, "56 8b 74 24 08 6a 00 56");

// Bit 0x1000000 in +0x18 an/aus: einschalten (mode 1) schickt 0x32c an alle Ziele, ausschalten ruft 0x43b280.
// FUNCTION: STTA 0x43ade0
void __cdecl toggle_flag_1000000_43ade0(void* p, int mode) {
    const uint32_t f = at<uint32_t>(p, 0x18);
    const uint32_t on = f & 0x1000000;
    if (on && mode == 1) return;
    if (!on && mode == 0) return;
    if (mode == 1) {
        at<uint32_t>(p, 0x18) = f | 0x1000000;
        send_32c_to_targets_43b310(p, 1, 0, as_ptr(1));
        return;
    }
    at<uint32_t>(p, 0x18) = f & 0xfeffffffu;
    drain_with_flag_1000_43b280(p);
}
RE_HOOK(0x43ade0, toggle_flag_1000000_43ade0, "8b 4c 24 04 56 8b 74 24 0c 8b 41 18");

// Gruppenmitglied wählen (0x43e2e0), dessen Kennung (+0x10) übernehmen, +0x60 = 0x16, Bit 0x2000 in +0x58, +0x64 = 1.
// FUNCTION: STTA 0x43e590
uint32_t __cdecl group_replace_id_43e590(void* p) {
    void* m = select_group_member_43e2e0(p);
    if (!m) return 0;
    replace_id_434cd0(p, at<int>(m, 0x10));
    const uint32_t f = at<uint32_t>(p, 0x58) | 0x2000;
    at<int>(p, 0x60) = 0x16;
    at<uint32_t>(p, 0x58) = f;
    at<int>(p, 0x64) = 1;
    return f;
}
RE_HOOK(0x43e590, group_replace_id_43e590, "56 8b 74 24 08 56");

// +0x60 = +0x64 = 1; bei Eintrag in der 0x234-Tabelle (0x43e200) 0x43e590 ausführen.
// FUNCTION: STTA 0x436d50
void __cdecl state_set_1_then_group_436d50(void* p) {
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
    if (any_nonzero_234_43e200(p) == 1) group_replace_id_43e590(p);
}
RE_HOOK(0x436d50, state_set_1_then_group_436d50, "56 8b 74 24 08 56");

// Abfrage 0x541970 über die Tabelle des Objekts +0x34 (Tabelle 0x563f60, Rückruf 0x449a20); Ergebnis steht im letzten
// Wort.
// FUNCTION: STTA 0x43c870
int __cdecl query_541970_ctx1_43c870(void* p) {
    int ctx = ptr_to_int(p);
    int scratch;
    int result = 0;
    spw_visit_named_children_541970(at<void*>(p, 0x34), as_ptr(0x563f60), &scratch, &ctx, as_ptr(0x449a20), &result);
    return result;
}
RE_HOOK(0x43c870, query_541970_ctx1_43c870, "83 ec 08 8d 44 24 00 8d 4c 24 0c");

// Wie 0x43c870 mit Rückruf 0x43b970 und zwei Kontextwerten (p, b); Ergebnis steht im dritten Wort des letzten
// Arguments.
// FUNCTION: STTA 0x43b920
int __cdecl query_541970_ctx2_43b920(void* p, int b) {
    int args[2] = {ptr_to_int(p), b};
    int res[3] = {0, b, 0};
    spw_visit_named_children_541970(at<void*>(p, 0x34), as_ptr(0x563f60), &args[0], &args[1], as_ptr(0x43b970), res);
    return res[2];
}
RE_HOOK(0x43b920, query_541970_ctx2_43b920, "83 ec 0c 33 c0 8d 4c 24 00");

// Bei gesetzten Bits 0xe000000 in +0x18: 0x43c3a0(p, 0), Einträge +0x44 des Objekts +0x34 zurücksetzen (Bits 9, Wert
// 0).
// FUNCTION: STTA 0x43cfe0
int __cdecl entries_reset_if_flags_43cfe0(void* p) {
    if (!(at<uint32_t>(p, 0x18) & 0x0e000000)) return 0;
    fn_43c3a0(p, 0);
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x34), at<int>(p, 0x44), 0xffffffffu, 0x53f5d0, 0, 9, 0);
    return spw_field_set_float_scaled_5402d0(at<void*>(p, 0x34), at<uint32_t>(p, 0x44), 0.0f);
}
RE_HOOK(0x43cfe0, entries_reset_if_flags_43cfe0, "56 8b 74 24 08 f7 46 18 00 00 00 0e");

// Bewegung neu starten: Nachricht 0x122 holen, +0x40/+0x44 = 0, +0x50/+0x54 aus +0x48/+0x4c; ohne Bit 1 in *p die Ziele
// a, b setzen und die Stufen 0x4309e0, 0x430b70, 0x42f3a0, 0x430030, 0x42f860, 0x42fe10 ausführen.
// FUNCTION: STTA 0x430ec0
void __cdecl motion_init_430ec0(void* p, int a, int b) {
    send_122_49ab00();
    at<int>(p, 0x40) = 0;
    at<int>(p, 0x44) = 0;
    at<int>(p, 0x50) = at<int>(p, 0x48);
    at<int>(p, 0x54) = at<int>(p, 0x4c);
    if (!(at<uint8_t>(p, 0) & 1)) {
        at<int>(p, 0x40) = a;
        at<int>(p, 0x44) = b;
        fn_4309e0(p);
        wander_angle_update_430b70(p);
        move_probe_rays_42f3a0(p);
        ease_angles_430030(p);
        orientation_update_42f860(p);
        bounce_step_42fe10(p);
    }
}
RE_HOOK(0x430ec0, motion_init_430ec0, "56 e8 3a 9c 06 00 8b 74 24 08");

// Mission-Textdatei "missions/<Mission>/bh_<Name>.txt" für den Namen ab +0x44 laden und als Nachricht 0x12c an target
// schicken.
// FUNCTION: STTA 0x43cf10
void __cdecl send_300_mission_text_43cf10(int, void* obj, int target) {
    if (!obj) return;
    const char* name = reinterpret_cast<const char*>(bytes_at(obj, 0x44));
    if (std::strlen(name) == 0) return;
    char path[260];
    void* g = global_5b7f28_addr();
    crt_sprintf(path, game_str(0x564640), at<const char*>(g, 4), name);
    void* r = find_or_load_by_name_487470(path);
    if (r) input_dispatch(target, 0x12c, r, nullptr);
}
RE_HOOK(0x43cf10, send_300_mission_text_43cf10, "8b 44 24 08 81 ec 04 01 00 00");

// Nachricht 0x1d (Wert 1) an das Ziel von +0xc8, bis zu 10 Versuche; Treffer: 0x43e730(p, Treffer), sonst 0x43e890.
// FUNCTION: STTA 0x437a00
void __cdecl target_pick_loop_437a00(void* p) {
    if (at<uint32_t>(p, 0x58) & 0x10000) {
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        return;
    }
    unsigned i = 0;
    do {
        void* o = at<void*>(p, 0x2c);
        const int r = input_dispatch(at<int>(o, 0xc8), 0x1d, as_ptr(1), bytes_at(o, 0x20));
        ++i;
        if (r != 0) {
            fn_43e730(p, as_ptr(r));
            at<int>(p, 0x60) = 1;
            at<int>(p, 0x64) = 1;
            return;
        }
    } while (i < 10);
    target_stop_43e890(p);
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x437a00, target_pick_loop_437a00, "53 56 8b 74 24 0c 57");

// Wie 0x437a00, aber mit Bit 0x800 in +0x58 am Ende; bei Bit 0x40 stattdessen 0x439480(p, 0x13, 0x43d030). Rückgabe:
// +0x58.
// FUNCTION: STTA 0x435b80
uint32_t __cdecl target_pick_loop_flag800_435b80(void* p) {
    if (at<uint8_t>(p, 0x58) & 0x40) {
        find_and_update_439480(p, 0x13, reinterpret_cast<int(__cdecl*)(int)>(0x43d030));
        const uint32_t f = at<uint32_t>(p, 0x58) | 0x800;
        at<uint32_t>(p, 0x58) = f;
        return f;
    }
    if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
        unsigned i = 0;
        for (;;) {
            void* o = at<void*>(p, 0x2c);
            const int r = input_dispatch(at<int>(o, 0xc8), 0x1d, as_ptr(1), bytes_at(o, 0x20));
            ++i;
            if (r != 0) {
                fn_43e730(p, as_ptr(r));
                break;
            }
            if (i >= 10) {
                target_stop_43e890(p);
                break;
            }
        }
    }
    uint32_t f = at<uint32_t>(p, 0x58);
    at<int>(p, 0x60) = 1;
    f |= 0x800;
    at<int>(p, 0x64) = 1;
    at<uint32_t>(p, 0x58) = f;
    return f;
}
RE_HOOK(0x435b80, target_pick_loop_flag800_435b80, "56 8b 74 24 08 8b 46 58 a8 40");

// Pfad "PS_<n>" lesen: Knoten in Tabelle (Index n, höchstens 30) eintragen, sonst Fehlermeldung. Immer 1.
// FUNCTION: STTA 0x43fd40
int __cdecl path_start_node_43fd40(int, void* node, int, int* table) {
    int num = ptr_to_int(node);
    if (crt_sscanf_54d6d9(reinterpret_cast<const char*>(bytes_at(node, 0x44)), game_str(0x564918), &num) < 1) {
        bt_log(game_str(0x5648e0));
        return 1;
    }
    if (num > 0x1e) {
        bt_log(game_str(0x5648a8));
        return 1;
    }
    table[num] = ptr_to_int(node);
    bt_log(game_str(0x56488c), num);
    return 1;
}
RE_HOOK(0x43fd40, path_start_node_43fd40, "56 8b 74 24 0c 8d 44 24 0c 50");

// Wie 0x43fd40 für "PE_<n>", Tabelle ab +0x78.
// FUNCTION: STTA 0x43fdc0
int __cdecl path_end_node_43fdc0(int, void* node, int, int* table) {
    int num = ptr_to_int(node);
    if (crt_sscanf_54d6d9(reinterpret_cast<const char*>(bytes_at(node, 0x44)), game_str(0x564990), &num) < 1) {
        bt_log(game_str(0x56495c));
        return 1;
    }
    if (num > 0x1e) {
        bt_log(game_str(0x564920));
        return 1;
    }
    at<int>(table, 0x78 + num * 4) = ptr_to_int(node);
    bt_log(game_str(0x56488c), num);
    return 1;
}
RE_HOOK(0x43fdc0, path_end_node_43fdc0, "56 8b 74 24 0c 8d 44 24 0c 50");

// Tabelleneintrag-Rückruf (Kennung 0x85): bei mode 1 Pfadtabelle (30 Wörter ab Zeiger +8 des Unterobjekts +0x2c) leeren
// und die Knoten "PS_" (0x43fd40) und "PE_" (0x43fdc0) einsammeln; danach weiter an 0x538140.
// FUNCTION: STTA 0x43fcc0
int __cdecl path_table_callback_43fcc0(void* p, int a, int mode, int c, int d) {
    if (mode == 1) {
        void* tbl = at<void*>(at<void*>(p, 0x2c), 8);
        std::memset(tbl, 0, 0x78);
        list_foreach_name_prefix_4881d0(g_node_5d20fc, as_ptr(0x56487c), as_ptr(0x43fd40), tbl, 3);
        list_foreach_name_prefix_4881d0(g_node_5d20fc, as_ptr(0x564880), as_ptr(0x43fdc0), tbl, 3);
    }
    return message_on_2_release_notify_538140(p, a, mode, c, d);
}
RE_HOOK(0x43fcc0, path_table_callback_43fcc0, "53 8b 5c 24 08 55 8b 6c 24 14");

// Kennzeichen "PS_"/"PE_" im Namen ab +0x44 prüfen (mode 1: PS zuerst, mode 0: PE zuerst); Treffer der ersten Art
// sammeln (Rückruf 0x43f9d0), Treffer der zweiten Art: 0, sonst Rückruf 0x43f9f0 mit Kontext (p, 0, p, 0, mode).
// Rückgabe: Ergebnis.
// FUNCTION: STTA 0x43fbd0
int __cdecl path_name_collect_43fbd0(int, void* p, int mode) {
    const char* name = reinterpret_cast<const char*>(bytes_at(p, 0x44));
    int ctx[5] = {0, 0, 0, 0, 0};
    bool plain = false;
    if (mode == 1) {
        if (fn_55ba20(name, game_str(0x56487c), 3) == 0) {
            plain = true;
        } else if (fn_55ba20(name, game_str(0x564880), 3) == 0) {
            return 0;
        }
    } else if (mode == 0) {
        if (fn_55ba20(name, game_str(0x564880), 3) == 0) {
            plain = true;
        } else if (fn_55ba20(name, game_str(0x56487c), 3) == 0) {
            return 0;
        }
    }
    if (plain) {
        list_foreach_others_48d950(g_node_5d20fc, ptr_to_int(p), as_ptr(0x43f9d0), ctx);
        return ctx[3];
    }
    ctx[0] = ptr_to_int(p);
    ctx[2] = ptr_to_int(p);
    ctx[4] = mode;
    list_foreach_others_48d950(g_node_5d20fc, ptr_to_int(p), as_ptr(0x43f9f0), ctx);
    return ctx[3];
}
RE_HOOK(0x43fbd0, path_name_collect_43fbd0, "83 ec 14 53 8b 5c 24 24 55 33 ed");

// Ziel (Eintrag aus Tabelle 0x431450 zum Objekt +0x108) als Wegpunkt +0xec übernehmen; ohne Eintrag Fehlermeldung und
// Knoten löschen.
// FUNCTION: STTA 0x438210
void __cdecl stand_ambush_point_438210(void* p, void* node) {
    void* point = at<void*>(p, 0x108);
    if (!point) {
        bt_message(game_str(0x563ad4));
        list_delete_wrapped_4392a0(node);
        return;
    }
    if (!(at<uint32_t>(p, 0x58) & 0x8000)) {
        void* e = table_entry_128_431450(point, at<int>(at<void*>(p, 0x2c), 0x10));
        if (e) {
            at<int>(p, 0xec) = at<int>(e, 0);
            at<int>(p, 0xf0) = at<int>(e, 4);
            at<int>(p, 0xf4) = at<int>(e, 8);
            fn_43e730(p, bytes_at(p, 0xec));
            at<uint32_t>(p, 0x58) |= 0x8000;
            at<uint32_t>(p, 0x5c) |= 8;
        }
    }
    at<uint32_t>(p, 0x5c) |= 0x10;
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x438210, stand_ambush_point_438210, "56 8b 74 24 08 8b 86 08 01 00 00");

// Wie 0x438210 mit Tabelle 0x431490; bei Bit 0x10000 in +0x58 fertig, sonst Eintrag markieren (0x4314d0) und zum Punkt
// laufen.
// FUNCTION: STTA 0x436c60
void __cdecl ambush_goal_436c60(void* p, void* node) {
    void* point = at<void*>(p, 0x108);
    if (!point) {
        bt_message(game_str(0x5639cc));
        list_delete_wrapped_4392a0(node);
        return;
    }
    if (!(at<uint32_t>(p, 0x58) & 0x8000)) {
        void* e = table_entry_74_431490(point, at<int>(at<void*>(p, 0x2c), 0x10));
        at<int>(p, 0xec) = at<int>(e, 0);
        at<int>(p, 0xf0) = at<int>(e, 4);
        at<int>(p, 0xf4) = at<int>(e, 8);
        fn_43e730(p, bytes_at(p, 0xec));
        at<uint32_t>(p, 0x58) |= 0x8000;
    }
    at<uint32_t>(p, 0x5c) |= 0x10;
    if (at<uint32_t>(p, 0x58) & 0x10000) {
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        return;
    }
    table_mark_1dc_4314d0(at<void*>(p, 0x108), at<int>(at<void*>(p, 0x2c), 0x10));
    void* t = at<void*>(p, 0x108);
    void* o = at<void*>(p, 0x2c);
    const uint32_t flags = at<uint32_t>(p, 0x58) | 4;
    at<float>(p, 0x9c) = at<float>(t, 0x10) - at<float>(o, 0x20);
    at<float>(p, 0xa0) = at<float>(t, 0x14) - at<float>(o, 0x24);
    at<float>(p, 0xa4) = at<float>(t, 0x18) - at<float>(o, 0x28);
    at<uint32_t>(p, 0x58) = flags;
    at<int>(p, 0x60) = 8;
    at<int>(p, 0x64) = 8;
    target_stop_43e890(p);
}
RE_HOOK(0x436c60, ambush_goal_436c60, "56 8b 74 24 08 8b 86 08 01 00 00");

// Ziel +0x34 (oder Knoten der Welt an +0x20 des Objekts): Zufallspunkt nach +0xec, Bit 0x200; danach Bewegung
// beenden/anlaufen.
// FUNCTION: STTA 0x4380d0
void __cdecl ambush_target_4380d0(void* p, void* q) {
    if (at<int>(q, 0x18) == 1) {
        void* t = at<void*>(p, 0x34);
        if (!t) t = find_entry_containing_point_488dc0(g_node_5d20fc, bytes_at(at<void*>(p, 0x2c), 0x20));
        if (t) {
            float v[3];
            if (random_point_in_rect_4a5930(t, v) == 1) {
                at<uint32_t>(p, 0x58) |= 0x200;
                fn_43e730(p, v);
                at<int>(q, 0x18) = 0;
            }
        }
    }
    if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
        target_stop_43e890(p);
        at<int>(p, 0x60) = 0xf;
        at<int>(p, 0x64) = 1;
        return;
    }
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x4380d0, ambush_target_4380d0, "83 ec 0c 53 56 8b 74 24 18 57");

// Wenn q+0x18 == 1: Zustände auf 1, q+0x18 = 0; je nach Bit 0x400000 und Typ 0x13 Wegpunkt +0xec setzen oder zu
// +0x100+0x190 kopieren; bei Typ 0xf Bit 0x10 in +0x5c; bei Bit 0x1000 in +0x5c den Knoten löschen.
// FUNCTION: STTA 0x435770
void __cdecl pursue_done_435770(void* p, void* q) {
    if (at<int>(q, 0x18) == 1) {
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        at<int>(q, 0x18) = 0;
        uint32_t f = at<uint32_t>(p, 0x58);
        if ((f & 0x400000) && at<int>(at<void*>(p, 0x2c), 0x1c) == 0x13) {
            f |= 0x10000;
            at<uint32_t>(p, 0x58) = f;
            copy_vec3_to_90_430e90(bytes_at(at<void*>(p, 0x100), 0x190), &at<int>(p, 0xec));
        } else {
            if (fn_43e730(p, bytes_at(p, 0xec)) == 0) list_delete_wrapped_4392a0(q);
        }
        if (at<int>(at<void*>(p, 0x2c), 0x1c) == 0xf) at<uint32_t>(p, 0x5c) |= 0x10;
    }
    if (at<uint32_t>(p, 0x5c) & 0x1000) list_delete_wrapped_4392a0(q);
}
RE_HOOK(0x435770, pursue_done_435770, "56 8b 74 24 08 57 8b 7c 24 10");

// Nächsten Wegpunkt der Art 7 suchen (kleinster Abstand zu pos), dessen Nachbar per Rückruf 0x438c70 holen,
// Zufallspunkt nach out_pos, Richtung (Wegpunkt - Nachbar, z = 0) normiert nach dir. Rückgabe 1 bei Erfolg.
// FUNCTION: STTA 0x438c90
int __cdecl nearest_type7_waypoint_438c90(const float* pos, float* out_pos, float* dir) {
    void* best = nullptr;
    float best_d = std::bit_cast<float>(0x5bb1a2bcu);
    for (void* n = list_find_byte_e_488520(g_node_5d20fc, 7); n; n = next_same_byte_488560(g_node_5d20fc, n)) {
        void* cand = at<void*>(n, 8);
        const double d = vec3_dist_sq_53c960(pos, &at<float>(cand, 0x10));
        if (!(d >= static_cast<double>(best_d))) {
            best_d = static_cast<float>(d);
            best = cand;
        }
    }
    if (!best) return 0;
    void* found = nullptr;
    list_foreach_others_48d950(g_node_5d20fc, ptr_to_int(best), as_ptr(0x438c70), &found);
    if (!found) return 0;
    if (!random_point_in_rect_4a5930(found, out_pos)) return 0;
    dir[0] = at<float>(best, 0x10) - at<float>(found, 0x10);
    at<int>(dir, 8) = 0;
    dir[1] = at<float>(best, 0x14) - at<float>(found, 0x14);
    vec3_normalize_53ca50(dir);
    return 1;
}
RE_HOOK(0x438c90, nearest_type7_waypoint_438c90, "83 ec 08 a1 fc 20 5d 00 56 57");

// Zielobjekt (Nachricht 0x11a über +0xdc) verfolgen: Richtung nach +0x9c..+0xa4, Bit 4 in +0x58, bei Bit 0x2000
// stoppen, sonst Nachricht 0x23f: Treffer -> Zustand 4 und stoppen, sonst Weg zu t+0x20 anlaufen.
// FUNCTION: STTA 0x434f10
void __cdecl chase_target_434f10(void* p, void* b) {
    dc_target_validate_43d6b0(p, 1);
    if (field_dc_get_434d20(p) == 0) {
        const int id = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
        fn_435830(p, id, 0, b);
        if (field_dc_get_434d20(p) == 0) return;
    }
    void* t = send_11a_49ad60(field_dc_get_434d20(p));
    if (!t) return;
    void* o = at<void*>(p, 0x2c);
    at<float>(p, 0x9c) = at<float>(t, 0x20) - at<float>(o, 0x20);
    at<float>(p, 0xa0) = at<float>(t, 0x24) - at<float>(o, 0x24);
    at<float>(p, 0xa4) = at<float>(t, 0x28) - at<float>(o, 0x28);
    const uint32_t flags = at<uint32_t>(p, 0x58) | 4;
    at<uint32_t>(p, 0x58) = flags;
    if (flags & 0x2000) {
        target_stop_43e890(p);
        return;
    }
    if (input_dispatch_23f_43d500(p, ptr_to_int(t)) == 1) {
        at<int>(p, 0x60) = 4;
        at<uint32_t>(p, 0x58) |= 0x2000;
        at<int>(p, 0x64) = 1;
        target_stop_43e890(p);
        return;
    }
    fn_43e730(p, bytes_at(t, 0x20));
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x434f10, chase_target_434f10, "56 8b 74 24 08 57 6a 01 56");

// Bit 0x400000 in +0x58 überspringt; sonst Abstand-Schwelle aus der Tabelle (Antwort 0x122, +0xa0, Typ * 0x9c + 0x44,
// mal 0x55c34c) gegen +0x84 des Objekts +0x2c prüfen: unterschritten -> +0x60 = 0x17 und stoppen, sonst 0x434f10.
// FUNCTION: STTA 0x438a90
void __cdecl check_stop_or_chase_438a90(void* p, void* b) {
    if (at<uint32_t>(p, 0x58) & 0x400000) return;
    void* unit = at<void*>(p, 0x2c);
    void* g = send_122_49ab00();
    const int idx = at<int>(unit, 0x1c);
    const double prod =
        static_cast<double>(at<float>(at<void*>(g, 0xa0), 0x44 + idx * 0x9c)) * static_cast<double>(const_55c34c);
    if (!(prod >= static_cast<double>(at<float>(unit, 0x84)))) {
        at<int>(p, 0x60) = 0x17;
        target_stop_43e890(p);
        return;
    }
    chase_target_434f10(p, b);
}
RE_HOOK(0x438a90, check_stop_or_chase_438a90, "56 8b 74 24 08 f7 46 58 00 00 40 00");

// Wanderziel: ohne +0x10c den Knoten +0xec ansteuern oder per 0x438c90 den nächsten Wegpunkt; mit +0x10c 0x438a90.
// FUNCTION: STTA 0x438d90
void __cdecl wander_438d90(void* p, void* b) {
    if (at<int>(p, 0x10c)) {
        check_stop_or_chase_438a90(p, b);
        return;
    }
    if (at<uint32_t>(p, 0x58) & 0x40000000) at<uint32_t>(p, 0x58) &= 0xfffffdffu;
    if (!(at<uint32_t>(p, 0x58) & 0x200)) {
        if (nearest_type7_waypoint_438c90(&at<float>(at<void*>(p, 0x2c), 0x20), &at<float>(p, 0xec),
                                          &at<float>(p, 0x9c)) == 1) {
            at<uint32_t>(p, 0x58) |= 4;
            fn_43e730(p, bytes_at(p, 0xec));
            at<int>(p, 0x60) = 1;
            at<uint32_t>(p, 0x58) |= 0x200;
            at<int>(p, 0x64) = 1;
            return;
        }
        target_stop_43e890(p);
    }
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x438d90, wander_438d90, "56 8b 74 24 08 8b 86 0c 01 00 00");

// Zwei Objekte (+0x2c, +0x30) koppeln: Bit 4 in +0x20 des ersten löschen, des zweiten setzen, +0xc8 = *p, Position nach
// *p+0x20, +0xc = 2, +0x88 = 150.0, Bit 0x400000 in +0x18, Eintrag 0x489930 (Größe 4.0, Name 0x563788) nach +0x28,
// danach 0x4897a0.
// FUNCTION: STTA 0x43ce60
void __cdecl link_pair_43ce60(void* p) {
    at<uint32_t>(at<void*>(p, 0x2c), 0x20) &= 0xfffffffbu;
    at<void*>(at<void*>(p, 0x2c), 0xc8) = at<void*>(p, 0);
    at<uint32_t>(at<void*>(p, 0x30), 0x20) |= 4;
    at<void*>(at<void*>(p, 0x30), 0xc8) = at<void*>(p, 0);
    at<int>(at<void*>(p, 0), 0x20) = at<int>(at<void*>(p, 0x2c), 0x5c);
    at<int>(at<void*>(p, 0), 0x24) = at<int>(at<void*>(p, 0x2c), 0x60);
    at<int>(at<void*>(p, 0), 0x28) = at<int>(at<void*>(p, 0x2c), 0x64);
    at<int>(p, 0xc) = 2;
    at<uint32_t>(at<void*>(p, 0), 0x88) = 0x43160000;
    at<uint32_t>(at<void*>(p, 0), 0x18) |= 0x400000;
    void* h = net_object_add_489930(g_node_5d20fc, bytes_at(at<void*>(p, 0), 0x20), 4.0f, as_ptr(0x563788));
    at<void*>(p, 0x28) = h;
    if (h) tree_rebuild_4897a0(g_node_5d20fc);
}
RE_HOOK(0x43ce60, link_pair_43ce60, "56 8b 74 24 08 68 88 37 56 00");

// Richtung zum Ziel t (+0x9c..+0xa4), Bit 4 in +0x58; bei Bit 0x2000 stoppen, sonst Nachricht 0x23f: Treffer -> Zustand
// 4 und stoppen, sonst Weg zu t+0x20 aufnehmen (löscht den Knoten, wenn das scheitert).
// FUNCTION: STTA 0x435c10
void __cdecl approach_target_435c10(void* p, void* node, void* t) {
    void* o = at<void*>(p, 0x2c);
    at<float>(p, 0x9c) = at<float>(t, 0x20) - at<float>(o, 0x20);
    at<float>(p, 0xa0) = at<float>(t, 0x24) - at<float>(o, 0x24);
    at<float>(p, 0xa4) = at<float>(t, 0x28) - at<float>(o, 0x28);
    const uint32_t f = at<uint32_t>(p, 0x58) | 4;
    at<uint32_t>(p, 0x58) = f;
    if (f & 0x2000) {
        target_stop_43e890(p);
        return;
    }
    if (input_dispatch_23f_43d500(p, ptr_to_int(t)) == 1) {
        at<uint32_t>(p, 0x58) |= 0x2000;
        at<int>(p, 0x60) = 4;
        at<int>(p, 0x64) = 1;
        target_stop_43e890(p);
        return;
    }
    if (fn_43e730(p, bytes_at(t, 0x20)) == 0) {
        list_delete_wrapped_4392a0(node);
        return;
    }
    at<int>(p, 0x60) = 2;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x435c10, approach_target_435c10, "8b 4c 24 0c 56 8b 74 24 08 57");

// Marker erzeugen: 0x43eb90 (Radius 25.0, Bit 20 in +0x18) nach +0xc8; mit Knoten q alle anderen Marker (0x43af00)
// abgleichen, Position und Radius (+0x88) nach +0xcc/+0xd8 merken und Gruppenmitte/-radius 0x43f7d0 bestimmen.
// FUNCTION: STTA 0x43ae40
void __cdecl spawn_marker_43ae40(void* p, int q) {
    void* o = at<void*>(p, 0);
    at<int>(p, 0xc8) = 0;
    void* h = fn_43eb90(nullptr, at<int>(o, 0x10), bytes_at(o, 0x20), 25.0f, at<int>(o, 0x14), 0, at<int>(p, 0x1f4), 0,
                        0, static_cast<int>((at<uint32_t>(p, 0x18) >> 20) & 1));
    at<void*>(p, 0xc8) = h;
    if (h && q) {
        list_foreach_others_48d950(g_node_5d20fc, q, as_ptr(0x43af00), h);
        o = at<void*>(p, 0);
        at<int>(p, 0xcc) = at<int>(o, 0x20);
        at<int>(p, 0xd0) = at<int>(o, 0x24);
        at<int>(p, 0xd4) = at<int>(o, 0x28);
        at<int>(p, 0xd8) = at<int>(o, 0x88);
        group_center_radius_43f7d0(at<void*>(p, 0xc8), at<float>(o, 0x88), 1, &at<float>(p, 0xcc), &at<float>(p, 0xd8));
    }
}
RE_HOOK(0x43ae40, spawn_marker_43ae40, "56 8b 74 24 08 8b 4e 18 8b 06");

// Rückruf zu 0x43ae40: für Knoten der Art 0xe (Bits 0xff0000 == 0xe0000) ohne Bit 1 einen Marker erzeugen (Name
// "..._<n>" aus +0x44, sonst Vorgabe aus +0xb0 der Weltstruktur) und rekursiv alle Nachbarn abarbeiten. Immer 1.
// FUNCTION: STTA 0x43af00
int __cdecl spawn_marker_cb_43af00(int, void* n, int, void* d) {
    const uint32_t fl = at<uint32_t>(n, 0xc);
    if ((fl & 0xff0000) == 0xe0000 && !(fl & 1)) {
        const int kind = (fl & 0x4000000) ? 4 : 0;
        int val = ptr_to_int(n);
        if (crt_sscanf_54d6d9(reinterpret_cast<const char*>(bytes_at(n, 0x44)), game_str(0x563e9c), &val) != 1)
            val = at<int>(global_5b7f28_addr(), 0xb0);
        void* h = fn_43eb90(d, 0, bytes_at(n, 0x10), 15.0f, at<int>(d, 0x1c), kind, val, 0, 0, at<int>(d, 0x24) == 0);
        at<uint32_t>(n, 0xc) |= 1;
        list_foreach_others_48d950(g_node_5d20fc, ptr_to_int(n), as_ptr(0x43af00), h);
        at<uint32_t>(n, 0xc) &= 0xfffffffeu;
    }
    return 1;
}
RE_HOOK(0x43af00, spawn_marker_cb_43af00, "56 8b 74 24 0c 57 33 ff 8b 46 0c");

// Zielwahl: gültiges Ziel (0x43d6b0) oder neu wählen (0x435180); Ziel in +0x100+0x21c, Zustand 2; ohne Ziel Zielpunkt
// aus der Nachricht 0x11a (Zustand 7, z + Konstante) oder Knoten löschen.
// FUNCTION: STTA 0x436930
void __cdecl pick_or_follow_436930(void* p, void* node) {
    void* d = at<void*>(p, 0x100);
    void* t = dc_target_validate_43d6b0(p, 0);
    if (!t) {
        pick_target_435180(p);
        t = dc_target_validate_43d6b0(p, 0);
        if (!t) {
            void* e = send_11a_49ad60(at<int>(p, 0x4c));
            if (!e) {
                list_delete_wrapped_4392a0(node);
                return;
            }
            at<int>(d, 0x24c) = 7;
            at<int>(d, 0x220) = at<int>(e, 0x20);
            at<int>(d, 0x224) = at<int>(e, 0x24);
            at<int>(d, 0x228) = at<int>(e, 0x28);
            at<float>(d, 0x228) = at<float>(d, 0x228) + g_float_55c4c4;
            at<int>(p, 0x60) = 1;
            at<int>(p, 0x64) = 1;
            return;
        }
    }
    at<int>(d, 0x21c) = field_dc_get_434d20(p);
    at<int>(d, 0x24c) = 2;
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x436930, pick_or_follow_436930, "56 8b 74 24 08 57 6a 00");

// Zeilen aus dem Textpuffer (+0x114, Länge +0x110) zerlegen (Kleinschreibung über 0x54e2c2), je Zeile Schlüssel aus der
// Tabelle 0x564658 (7 Einträge) suchen und 0x43dec0(a, Index, Zeile) aufrufen, sonst loggen.
// FUNCTION: STTA 0x43e670
void __cdecl parse_state_lines_43e670(void* a, void* b) {
    const char* cur = at<const char*>(b, 0x114);
    char buf[1024];
    unsigned i = 0;
    int len = 0;
    for (;;) {
        buf[len] = static_cast<char>(fn_54e2c2(static_cast<unsigned char>(*cur)));
        const unsigned char c = static_cast<unsigned char>(*cur);
        ++len;
        if (c == 0xa || i == at<uint32_t>(b, 0x110)) {
            buf[len - 1] = 0;
            const char* const* names = reinterpret_cast<const char* const*>(0x564658);
            int k = 0;
            for (; k < 7; ++k) {
                if (strncmp_545470(buf, names[k], strlen_or_0(names[k])) == 0) break;
            }
            if (k < 7)
                fn_43dec0(a, k, buf);
            else
                bt_log(game_str(0x564734), buf);
            len = 0;
        }
        ++cur;
        ++i;
        if (i > at<uint32_t>(b, 0x110)) return;
    }
}
RE_HOOK(0x43e670, parse_state_lines_43e670, "81 ec 00 04 00 00 53 55 56 57");

// Zustand +0xf8 (1: Ziel über 0x11a oder zufälliger Eintrag 0x43eaa0 anlaufen, Radius 15.0; 2: zurücksetzen).
// FUNCTION: STTA 0x437c80
void __cdecl state_f8_ambush_437c80(void* p, void* node, void* q) {
    const int s = at<int>(p, 0xf8);
    if (s != 1) {
        if (s == 2 && !(at<uint32_t>(p, 0x58) & 0x10000)) {
            at<int>(q, 4) = 0;
            at<int>(p, 0xf8) = 1;
        }
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        return;
    }
    void* t = send_11a_49ad60(at<int>(q, 4));
    if (!t) t = random_type_22_entry_43eaa0(at<int>(at<void*>(p, 0x2c), 0x14));
    if (t) {
        at<int>(q, 4) = at<int>(t, 0x10);
        fn_43e730(p, bytes_at(t, 0x20));
        at<uint32_t>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x50) = 0x41700000;
    } else {
        at<int>(q, 4) = 0;
        target_stop_43e890(p);
    }
    at<int>(p, 0xf8) = 2;
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x437c80, state_f8_ambush_437c80, "56 8b 74 24 08 8b 86 f8 00 00 00");

// Zielpunkt +0x3c erreicht (Abstandsquadrat <= Grenze 0x55c54c)? Nein: weiter anlaufen. Ja: Nachricht 0x123 holen,
// neues Ziel suchen (0x43d090); ohne Fund +0x50 = 1, Nachricht 0x315 an +0x30 und Knoten (Art 0x25) löschen.
// FUNCTION: STTA 0x438740
void __cdecl chase_to_point_438740(void* p) {
    if (at<int>(p, 0x4c) == 0) return;
    void* o = at<void*>(p, 0x2c);
    float* v = &at<float>(p, 0x3c);
    if (!dist3_sq_le_limit_438740(v, o)) {
        fn_43e730(p, v);
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        return;
    }
    input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(o, 0x14)), nullptr);
    if (target_find_43d090(p) == 0) {
        at<int>(v, 0x14) = 1;
        if (at<int>(p, 0x30) != 0) {
            void* t = send_11a_49ad60(at<int>(p, 0x30));
            if (t) input_dispatch(at<int>(t, 0xcc), 0x315, as_ptr(at<int>(at<void*>(p, 0x2c), 0x10)), v);
        }
        list_delete_by_field_c_4393c0(p, 0x25);
        return;
    }
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x438740, chase_to_point_438740, "56 8b 74 24 08 57 8b 46 4c 85 c0");

// Ziel bewegen: Richtung +0x9c..+0xa4 zu tgt, Bit 4 in +0x58; Nachricht 0x240 an das erste Listenobjekt (+0xd0); ohne
// Sperre Weg anlaufen (0x43e730), sonst Zustand 4, Bit 0x2000 und stoppen. Ohne tgt Knoten löschen.
// FUNCTION: STTA 0x4390a0
void __cdecl move_to_point_4390a0(void* p, void* node, const float* tgt) {
    if (!tgt) {
        list_delete_wrapped_4392a0(node);
        return;
    }
    void* o = at<void*>(p, 0x2c);
    at<float>(p, 0x9c) = tgt[0] - at<float>(o, 0x20);
    at<float>(p, 0xa0) = tgt[1] - at<float>(o, 0x24);
    const uint32_t flags = at<uint32_t>(p, 0x58) | 4;
    at<uint32_t>(p, 0x58) = flags;
    at<float>(p, 0xa4) = tgt[2] - at<float>(o, 0x28);
    if (flags & 0x2000) {
        target_stop_43e890(p);
        return;
    }
    uint32_t r = 0x100;
    void* first = list_first(bytes_at(o, 0xd0));
    if (first)
        r = static_cast<uint32_t>(input_dispatch(at<int>(first, 0xcc), 0x240, const_cast<float*>(tgt),
                                                 bytes_at(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x54)));
    if (!(r & 1)) {
        if (fn_43e730(p, tgt) != 0) {
            at<int>(p, 0x60) = 2;
            at<int>(p, 0x64) = 1;
            return;
        }
    }
    at<uint32_t>(p, 0x58) |= 0x2000;
    at<int>(p, 0x60) = 4;
    at<int>(p, 0x64) = 1;
    target_stop_43e890(p);
}
RE_HOOK(0x4390a0, move_to_point_4390a0, "53 56 57 8b 7c 24 18 85 ff 75 11");

// Pfadzustand folgen: Ziel +0x110 gegen +0x10c, Zwischenknoten über 0x43f5e0 anlaufen; erreicht je nach Art (+0xa0)
// 0x4373b0 oder 0x437130. Ohne +0x10c oder +0x24 Knoten löschen.
// FUNCTION: STTA 0x437030
void __cdecl follow_path_437030(void* p, void* node) {
    void* t = at<void*>(p, 0x10c);
    if (!t || !at<int>(t, 0x24)) {
        list_delete_wrapped_4392a0(node);
        return;
    }
    if (at<void*>(p, 0x110) != t) {
        if (!at<void*>(p, 0x110)) at<void*>(p, 0x110) = t;
        if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
            void* c = tree_child_or_field10_43f5e0(at<void*>(p, 0x110), t);
            if (!c) {
                at<void*>(p, 0x110) = at<void*>(p, 0x10c);
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                return;
            }
            fn_43e730(p, bytes_at(c, 0x28));
            at<int>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x50) = at<int>(c, 0x34);
            at<void*>(p, 0x110) = c;
        }
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        return;
    }
    if (at<uint8_t>(t, 0x20) & 0x10) {
        at<int>(p, 0xf8) = 1;
        at<uint32_t>(t, 0x20) &= 0xffffffefu;
    }
    const int kind = at<int>(at<void*>(p, 0x10c), 0xa0);
    if (kind == 0)
        fn_4373b0(p, node);
    else if (kind == 1)
        fn_437130(p, node);
}
RE_HOOK(0x437030, follow_path_437030, "56 8b 74 24 08 8b 86 0c 01 00 00");

// Ziel erreicht (Zustand +0xf8 == 1: Weg zu +0xec oder 0x433d10; sonst Zufallspunkt aus +0x34, stoppen, Zustand 8/1 je
// nach b).
// FUNCTION: STTA 0x437920
void __cdecl goal_reached_437920(void* p, int b) {
    if (at<int>(p, 0x34) == 0) return;
    if (at<int>(p, 0xf8) == 1) {
        if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
            state_toggle_f8_433d10(p);
            return;
        }
        fn_43e730(p, bytes_at(p, 0xec));
        at<int>(p, 0x64) = 1;
        at<int>(p, 0x60) = (b == 1) ? 2 : 1;
        return;
    }
    if (!(at<uint32_t>(p, 0x58) & 0x200)) {
        float v[3];
        if (random_point_in_rect_4a5930(at<void*>(p, 0x34), v) == 1) {
            at<uint32_t>(p, 0x58) |= 0x200;
            at<float>(p, 0xec) = v[0];
            at<float>(p, 0xf0) = v[1];
            at<float>(p, 0xf4) = v[2];
        }
    }
    target_stop_43e890(p);
    at<int>(p, 0x64) = 1;
    at<int>(p, 0x60) = (b == 1) ? 8 : 1;
    if (b == 1) at<uint32_t>(p, 0x58) |= 0x10;
}
RE_HOOK(0x437920, goal_reached_437920, "83 ec 0c 56 8b 74 24 14 8b 46 34");

// Mit +0x10c den Pfad folgen (0x437030), sonst Ziel erreicht (0x437920, 1).
// FUNCTION: STTA 0x434d30
void __cdecl dispatch_by_10c_434d30(void* p, void* b) {
    if (at<int>(p, 0x10c))
        follow_path_437030(p, b);
    else
        goal_reached_437920(p, 1);
}
RE_HOOK(0x434d30, dispatch_by_10c_434d30, "8b 44 24 04 8b 88 0c 01 00 00");

// Reaktion auf Lage (0x436590 + Einordnung 0x436780): Zustand 4 / 0x13 / 0x12 mit Bit 0x2000, Weg zum Ziel +0xdc oder
// stoppen.
// FUNCTION: STTA 0x436800
void __cdecl react_436800(void* p, void* node) {
    if (at<uint8_t>(p, 0x5c) & 0x20) {
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        target_stop_43e890(p);
        return;
    }
    if (!(at<uint32_t>(p, 0x58) & 0x2000)) {
        int a[5];
        int b[5];
        fn_436590(p, b, a, node);
        switch (classify_436780(b, a)) {
            case 0:
                target_stop_43e890(p);
                at<int>(p, 0x60) = 4;
                at<int>(p, 0x64) = 4;
                at<uint32_t>(p, 0x58) |= 0x2000;
                break;
            case 1:
                target_stop_43e890(p);
                at<int>(p, 0x60) = 0x13;
                at<int>(p, 0x64) = 0x13;
                at<uint32_t>(p, 0x58) |= 0x2000;
                break;
            case 2:
                target_stop_43e890(p);
                at<int>(p, 0x60) = 0x12;
                at<int>(p, 0x64) = 0x12;
                at<uint32_t>(p, 0x58) |= 0x2000;
                break;
            case 4:
                target_stop_43e890(p);
                at<int>(p, 0x64) = 1;
                at<int>(p, 0x60) = 1;
                break;
            case 5: {
                void* t = send_11a_49ad60(field_dc_get_434d20(p));
                if (t)
                    fn_43e730(p, bytes_at(t, 0x20));
                else
                    target_stop_43e890(p);
                at<int>(p, 0x64) = 1;
                at<int>(p, 0x60) = 1;
                break;
            }
            default:
                break;
        }
    }
    if (!(at<uint32_t>(p, 0x58) & 0x10000)) target_stop_43e890(p);
}
RE_HOOK(0x436800, react_436800, "83 ec 28 56 8b 74 24 30 f6 46 5c 20");

// Zustand +0xf8 (1: Ziel prüfen und Zustand 2 oder 3 wählen; 2: auf das Ziel richten; 3: 0x435c10).
// FUNCTION: STTA 0x4369f0
void __cdecl pursue_4369f0(void* p, void* node) {
    int s;
    while ((s = at<int>(p, 0xf8)) == 1) {
        void* t = dc_target_validate_43d6b0(p, 1);
        if (!t) {
            list_delete_wrapped_4392a0(node);
            return;
        }
        const float d =
            static_cast<float>(vec3_dist_sq_53c960(&at<float>(at<void*>(p, 0x2c), 0x20), &at<float>(t, 0x20)));
        const uint32_t u = static_cast<uint32_t>(input_dispatch(at<int>(t, 0xcc), 0x229, nullptr, nullptr));
        at<int>(p, 0xf8) = (u > 1 || !(d > g_const_55c3b8)) ? 3 : 2;
    }
    if (s == 2) {
        void* t = dc_target_validate_43d6b0(p, 1);
        if (!t) {
            list_delete_wrapped_4392a0(node);
            return;
        }
        if (!(at<uint32_t>(p, 0x58) & 0x4000)) {
            target_stop_43e890(p);
            void* o = at<void*>(p, 0x2c);
            at<float>(p, 0x9c) = at<float>(t, 0x20) - at<float>(o, 0x20);
            at<float>(p, 0xa0) = at<float>(t, 0x24) - at<float>(o, 0x24);
            at<float>(p, 0xa4) = at<float>(t, 0x28) - at<float>(o, 0x28);
            at<uint32_t>(p, 0x58) |= 4;
        }
        at<int>(p, 0x60) = 0x18;
        return;
    }
    if (s == 3) {
        void* t = dc_target_validate_43d6b0(p, 1);
        if (!t) {
            list_delete_wrapped_4392a0(node);
            return;
        }
        approach_target_435c10(p, node, t);
    }
}
RE_HOOK(0x4369f0, pursue_4369f0, "56 8b 74 24 08 57 8b 86 f8 00 00 00");

// Objekt anlegen: Quaternion q -> Matrix -> Euler (+0x48..+0x54), Position pos nach +0x20 und +0x2c, Höhe/Skalierung
// (x10) von +0x10..+0x18, Ausgangswerte setzen, bei Zufall unter 0x55c308 Bit 0x40 in *p.
// FUNCTION: STTA 0x430d60
void __cdecl entity_init_430d60(void* p, const float* q, const float* pos) {
    float m[16];
    quat_to_matrix4_53cb90(m, q);
    float e[3];
    matrix4_euler_xyz_53d3b0(m, e);
    at<float>(p, 0x4c) = e[2];
    at<float>(p, 0x48) = e[0];
    at<float>(p, 0x50) = e[0];
    at<float>(p, 0x54) = e[2];
    at<int>(p, 0x38) = 0;
    at<int>(p, 0x3c) = 0;
    at<float>(p, 0x20) = pos[0];
    at<float>(p, 0x24) = pos[1];
    at<float>(p, 0x28) = pos[2];
    orientation_update_42f860(p);
    at<uint32_t>(p, 0x1c) = 0x41200000;
    grid_tri_vec3_543f60(global_5b7f14_get(), pos, &at<float>(p, 0x10));
    at<float>(p, 0x10) = at<float>(p, 0x1c) * at<float>(p, 0x10);
    at<int>(p, 0x2c) = at<int>(p, 0x20);
    at<int>(p, 0xbc) = 0;
    at<int>(p, 0) = 0;
    at<float>(p, 0x14) = at<float>(p, 0x1c) * at<float>(p, 0x14);
    at<int>(p, 0x30) = at<int>(p, 0x24);
    at<int>(p, 0xa4) = 0;
    at<int>(p, 0xa8) = 0;
    at<uint32_t>(p, 0x9c) = 0x461c4000;
    at<int>(p, 0x34) = at<int>(p, 0x28);
    at<float>(p, 0x18) = at<float>(p, 0x1c) * at<float>(p, 0x18);
    at<uint32_t>(p, 0xac) = 0x3f99999a;
    at<uint32_t>(p, 0xb0) = 0x3f99999a;
    const int r = crt_rand_54e0bf();
    if (static_cast<double>(r) * static_cast<double>(g_float_55c4ac) < static_cast<double>(x7_const_55c308))
        at<uint32_t>(p, 0) |= 0x40;
    at<uint32_t>(p, 0xb4) = 0x41200000;
    at<int>(p, 0xb8) = 0;
}
RE_HOOK(0x430d60, entity_init_430d60, "83 ec 4c 8b 44 24 54 53 55 56 57");

namespace {
const float& g_float_55c320 = re::global<const float>(0x55c320);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c36c = re::global<const float>(0x55c36c);
const float& g_float_55c3d0 = re::global<const float>(0x55c3d0);
const float& g_float_55c4f0 = re::global<const float>(0x55c4f0);
const float& g_float_55c4f4 = re::global<const float>(0x55c4f4);
}  // namespace

// Abstand +0x20 zu +0x90 und Winkeldifferenz (+0x4c gegen +0x54, 0x430360) auswerten: nah (unter 0x55c380) Flag 0x20,
// außerhalb von p2+0xa4..+0x9c einmalig Flag 0x80 und Nachricht 0x21b. Kleiner Winkel: Flag 0x200, Wert über 0x430250
// nach +0x50 (um die Höhe +0x28 - +0x98 gemindert, in ein Band geklemmt); sonst +0x50 = 0 und +0xac aus dem Winkel.
// Danach +0xb0 nach Flag 8, Flag 0x80 bei großem Abstand zurück (Nachricht 0x2c), +0x9c = Abstand; antwortet p2+0xcc
// auf 0x21d mit 1, Flag 0x800 und Werte zurücksetzen. Rückgabe wie EAX.
// FUNCTION: STTA 0x4305a0
int __cdecl dist_flags_update_4305a0(uint32_t* p1, void* p2) {
    at<uint32_t>(p1, 0xb4) = 0x40000000;
    const float dist = static_cast<float>(vec3_distance_53c990(&at<float>(p1, 0x20), &at<float>(p1, 0x90)));
    float w = delta_wrap_430360(at<float>(p1, 0x4c), at<float>(p1, 0x54));
    if (!(w >= g_volume_min)) w = w * g_float_55c3a8;
    if (!(dist >= g_float_55c380)) {
        const uint32_t f = *p1 | 0x20;
        *p1 = f;
        if ((!(dist >= at<float>(p2, 0xa4)) || dist > at<float>(p1, 0x9c)) && !(f & 0x80)) {
            *p1 = f | 0x80;
            input_dispatch(at<int>(at<void*>(p1, 0xa0), 0xcc), 0x21b, nullptr, nullptr);
        }
    }
    if (!(w >= g_float_55c320)) {
        *p1 |= 0x200;
        float out;
        if (!angle_from_velocity_430250(p1, &at<float>(p1, 0x90), &out, dist)) return 0;
        at<float>(p1, 0x50) = out;
        float h = at<float>(p1, 0x28) - at<float>(p1, 0x98) - g_float_55c344;
        if (!(h >= g_volume_min)) h = g_volume_min;
        float hc = h * g_float_55c36c;
        if (hc > g_float_one) hc = g_float_one;
        const float v = out - hc * g_float_55c3d0;
        at<float>(p1, 0x50) = v;
        if (!(v >= g_float_55c4f4) && v > g_float_55c4f0)
            at<uint32_t>(p1, 0x50) = 0xbf96cbe4;
        else if (!(v >= g_float_55c4f0))
            at<uint32_t>(p1, 0x50) = 0;
    } else {
        at<uint32_t>(p1, 0x50) = 0;
        const float q = g_float_55c358 - w * g_float_55c4c0;
        at<float>(p1, 0xac) = q * q - g_float_one + g_float_55c37c;
    }
    const uint32_t f = *p1;
    if (f & 8) {
        at<uint32_t>(p1, 0xb0) = 0x40666667;
        at<uint32_t>(p1, 0x38) = at<uint32_t>(p1, 0x40);
        at<uint32_t>(p1, 0x3c) = at<uint32_t>(p1, 0x44);
    } else {
        at<uint32_t>(p1, 0xb0) = 0x3f99999a;
    }
    if ((f & 0x80) && dist > g_float_55c4e4) {
        *p1 = f & 0xffffff4f;
        input_dispatch(at<int>(at<void*>(p1, 0xa0), 0xcc), 0x2c, nullptr, nullptr);
    }
    at<float>(p1, 0x9c) = dist;
    const int target = at<int>(p2, 0xcc);
    if (!target) return 0;
    const int r = input_dispatch(target, 0x21d, nullptr, nullptr);
    if (r != 1) return r;
    const uint32_t nf = *p1 | 0x800;
    *p1 = nf;
    at<uint32_t>(p1, 0x38) = 0;
    at<uint32_t>(p1, 0x40) = 0;
    at<uint32_t>(p1, 0x3c) = 0;
    at<uint32_t>(p1, 0x44) = 0;
    at<uint32_t>(p1, 0x48) = at<uint32_t>(p1, 0x50);
    at<uint32_t>(p1, 0x4c) = at<uint32_t>(p1, 0x54);
    return static_cast<int>(nf);
}
RE_HOOK(0x4305a0, dist_flags_update_4305a0, "83 ec 08 53 55 56 8b 74 24 18");

// ---- Paket w16_1 (Welle 16)
namespace {
const float& g_float_55c31c = re::global<const float>(0x55c31c);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& g_float_55c438 = re::global<const float>(0x55c438);
const float& g_float_55c4a0 = re::global<const float>(0x55c4a0);
const float& g_float_55c528 = re::global<const float>(0x55c528);
const float& const_55c52c = re::global<const float>(0x55c52c);
const float& x7_const_55c530 = re::global<const float>(0x55c530);
auto* const dispatch_a15_491930 = re::orig<int __cdecl(void*, float)>(0x491930);
auto* const dispatch_a19_491960 = re::orig<int __cdecl(void*, const float*)>(0x491960);
auto* const obj_fade_497250 = re::orig<int __cdecl(void*, int)>(0x497250);
auto* const quat_from_vectors_53c310 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c310);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const list_delete_safe = re::orig<int __cdecl(void*)>(0x539000);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const fn_53e0d0 = re::orig<int __cdecl(void*, float, int, int, int, int, int, int, int, float, float)>(0x53e0d0);
auto* const leap_forward_436080 = re::orig<int __cdecl(void*)>(0x436080);
auto* const list_entry_add_4f9b40 = re::orig<int __cdecl(void*, int, int, uint32_t, uint32_t, int)>(0x4f9b40);
auto* const spawn_random_debris_4722c0 = re::orig<void __cdecl(const float*, int, int, float)>(0x4722c0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
int int_of_w161(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
void* ptr_of_w161(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
}  // namespace

// Nachbau weiter unten in dieser Datei (Paket w17_1).
void __cdecl fn_435240(void* p, void* a2, void* a3);

// Pro Bild: Zustand b prüfen, Liste abklingen lassen, Zeiten +0x70/+0x6c und +0x48 fortschreiben, Anzeige +0x134
// (Farben und Wert aus Tabelle send_122+0xa0, Position über dem Objekt) aktualisieren, dann je nach Bits in +0x58
// Abklingzeit +0x138, Zeit +0x140 (Nachricht 0x260 an a3) oder die normale Folge (0x4336d0, 0x435240, 0x43d560,
// 0x43d7e0). Rückgabe: +0x58 nach Löschen von Bit 0x40000000 (EAX beim RET).
// FUNCTION: STTA 0x433970
uint32_t __cdecl unit_tick_433970(void* p, void* a2, void* a3) {
    enter_state_b_43dce0(p);
    list_decay_f14_439370(p);
    at<float>(p, 0x70) = static_cast<float>(static_cast<double>(frame_seconds_avg()) + at<float>(p, 0x70));
    at<float>(p, 0x6c) = static_cast<float>(static_cast<double>(frame_seconds_avg()) + at<float>(p, 0x6c));
    const int kind = at<int>(at<void*>(p, 0x2c), 0x1c);
    if (kind != 0xd && kind != 0xe) {
        if (!(at<float>(p, 0x48) >= g_float_55c438)) {
            at<float>(p, 0x48) = static_cast<float>(static_cast<double>(frame_seconds_avg()) + at<float>(p, 0x48));
        }
        if (at<float>(p, 0x48) > re::global<const float>(0x55c524)) {  // Name "add" kollidiert mit __asm-Blöcken
            at<int>(p, 0x4c) = 0;
            at<uint32_t>(p, 0x48) = 0x5bb1a2bc;
            at<int>(p, 0x50) = 0;
        }
    }
    if (at<void*>(p, 0x134)) {
        uint8_t* d = static_cast<uint8_t*>(send_122_49ab00());
        auto q = [&]() { return at<uint8_t*>(p, 0x134); };
        uint8_t* o = at<uint8_t*>(p, 0x2c);
        float v;
        if (at<float>(o, 0x80) > g_float_55c31c) {
            at<uint32_t>(q(), 0x8) = 0xff000000;
            at<uint32_t>(q(), 0x10) = 0xffffff00;
            at<uint32_t>(q(), 0xc) = 0xffff0000;
            at<uint32_t>(q(), 0x14) = 0xff0000ff;
            at<uint32_t>(q(), 0x18) = 0xff00ff00;
            o = at<uint8_t*>(p, 0x2c);
            uint8_t* tbl = at<uint8_t*>(d, 0xa0);
            v = static_cast<float>(static_cast<double>(at<float>(o, 0x80)) /
                                   at<float>(tbl, at<int>(o, 0x1c) * 0x9c + 0x40));
        } else {
            at<uint32_t>(q(), 0x8) = 0xff000000;
            at<uint32_t>(q(), 0x10) = 0xff000000;
            at<uint32_t>(q(), 0xc) = 0xff000000;
            at<uint32_t>(q(), 0x14) = 0xffffff00;
            at<uint32_t>(q(), 0x18) = 0xffff0000;
            o = at<uint8_t*>(p, 0x2c);
            uint8_t* tbl = at<uint8_t*>(d, 0xa0);
            v = static_cast<float>(static_cast<double>(at<float>(o, 0x84)) /
                                   at<float>(tbl, at<int>(o, 0x1c) * 0x9c + 0x44));
        }
        dispatch_a15_491930(q(), v);
        o = at<uint8_t*>(p, 0x2c);
        float pos[3];
        pos[0] = at<float>(o, 0x20);
        pos[1] = at<float>(o, 0x24);
        pos[2] = static_cast<float>(static_cast<double>(at<float>(o, 0x28)) + at<float>(o, 0xa4) + g_float_55c344);
        dispatch_a19_491960(q(), pos);
    }
    const uint32_t f58 = at<uint32_t>(p, 0x58);
    if (f58 & 0x80000000u) {
        const double v = static_cast<double>(at<float>(p, 0x138)) - frame_seconds_avg();
        at<float>(p, 0x138) = static_cast<float>(v);
        const int s = at<int>(p, 0x60);
        if (v > g_volume_min && s != 0xc && s != 0xb) {
            at<uint32_t>(at<void*>(p, 0x1c), 0xc) |= 0x200;
            at<int>(p, 0x60) = 0x19;
        } else {
            at<int>(p, 0x138) = 0;
            at<uint32_t>(at<void*>(p, 0x1c), 0xc) &= ~0x200u;
            at<uint32_t>(p, 0x58) &= 0x7fffffffu;
        }
        target_stop_43e890(p);
        return at<uint32_t>(p, 0x58) &= 0xbfffffffu;
    }
    const int s = at<int>(p, 0x60);
    if (s == 0xc || s == 0xb || (f58 & 1)) {
        target_stop_43e890(p);
        return at<uint32_t>(p, 0x58) &= 0xbfffffffu;
    }
    if (at<uint8_t>(p, 0x5c) & 0x20) {
        if (at<float>(p, 0x140) > g_volume_min) {
            const double v = static_cast<double>(at<float>(p, 0x140)) - frame_seconds_avg();
            at<float>(p, 0x140) = static_cast<float>(v);
            if (!(v > g_volume_min)) input_dispatch(int_of_w161(a3), 0x260, nullptr, nullptr);
        }
        if (at<uint32_t>(p, 0x5c) & 0x2000) {
            target_stop_43e890(p);
            at<int>(p, 0x64) = 1;
        }
        return at<uint32_t>(p, 0x58) &= 0xbfffffffu;
    }
    if (at<int>(p, 0xfc) != 0 && (f58 & 0x40000)) send_362_to_targets_43e230(p);
    timer_flags_43eb20(p);
    slots_foreach_4336d0(a2, a3, p);
    fn_435240(p, a2, a3);
    delete_if_case_43d560(p);
    timers_43d7e0(p);
    return at<uint32_t>(p, 0x58) &= 0xbfffffffu;
}
RE_HOOK(0x433970, unit_tick_433970, "83 ec 0c 53 56 8b 74 24 18");

// Blickrichtung +0x20 um den Vektor aus Nachricht 0x1a verschieben und normieren, Quaternion (aus (0,0,1) dorthin,
// gedreht um den Winkel aus [+0x2c]+0xc4) nach [+0x1c]+0x24, Position übernehmen, Bit 0x800 nach Gleichheit von
// +0x40/+0x14. Altes Leuchtobjekt +0x144 freigeben; bei Bit 0x40000 in +0x58 und Nähe zu 0x5b7f18 neues anlegen
// (Tabelleneintrag 0x2a, fn_53e0d0), Alpha nach Abstand in +0xdc. Rückgabe nicht genutzt (void).
// FUNCTION: STTA 0x4340e0
void __cdecl orient_and_glow_4340e0(void* p) {
    float up[3] = {0.0f, 0.0f, 1.0f};
    float q[4];
    float z[4];
    float r[4];
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    const int k = at<int>(o, 0x1c);
    obj_fade_497250(o, (k == 0x15 || k == 0x19) ? 0 : 1);
    const float* d = static_cast<const float*>(
        ptr_of_w161(input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x1a, nullptr, nullptr)));
    const float d0 = d[0];
    const float d1 = d[1];
    const float d2 = d[2];
    float* v = &at<float>(p, 0x20);
    v[0] = static_cast<float>(static_cast<double>(d0) + v[0]);
    v[1] = static_cast<float>(static_cast<double>(d1) + v[1]);
    v[2] = static_cast<float>(static_cast<double>(d2) + v[2]);
    vec3_normalize_53ca50(v);
    if (at<float>(p, 0x28) > g_float_55c31c) {
        quat_from_vectors_53c310(up, v, q);
    } else {
        q[0] = 0.0f;
        q[1] = 0.0f;
        q[2] = 0.0f;
        q[3] = 1.0f;
    }
    uint8_t* c4 = at<uint8_t*>(at<void*>(p, 0x2c), 0xc4);
    const float ang =
        static_cast<float>((fpu_atan2(-at<float>(c4, 0x54), at<float>(c4, 0x58)) + g_float_55c338) * x7_const_55c308);
    z[0] = 0.0f;
    z[1] = 0.0f;
    z[2] = static_cast<float>(fpu_sin(ang));
    z[3] = static_cast<float>(fpu_cos(ang));
    quat_mul_53cef0(q, z, r);
    std::memcpy(at<uint8_t*>(p, 0x1c) + 0x24, r, sizeof r);
    o = at<uint8_t*>(p, 0x2c);
    uint8_t* n = at<uint8_t*>(p, 0x1c);
    at<int>(n, 0x18) = at<int>(o, 0x20);
    at<int>(n, 0x1c) = at<int>(o, 0x24);
    at<int>(n, 0x20) = at<int>(o, 0x28);
    at<uint32_t>(at<void*>(p, 0x1c), 0x34) = 0x3f800000;
    o = at<uint8_t*>(p, 0x2c);
    if (at<int>(o, 0x40) == at<int>(o, 0x14)) {
        at<uint32_t>(at<void*>(p, 0x1c), 0xc) |= 0x800;
    } else {
        at<uint32_t>(at<void*>(p, 0x1c), 0xc) &= ~0x800u;
    }
    if (void* e = at<void*>(p, 0x144)) {
        if (void* l = at<void*>(e, 8)) list_delete_safe(l);
        tess_node_recycle_53e5b0(at<void*>(p, 0x144));
        at<void*>(p, 0x144) = nullptr;
    }
    if (!(at<uint32_t>(p, 0x58) & 0x40000) || at<void*>(p, 0x144)) return;
    uint8_t* g = static_cast<uint8_t*>(ptr_of_w161(global_5b7f18_get()));
    const double dist =
        vec3_dist_sq_53c960(reinterpret_cast<const float*>(g + 0x18), &at<float>(at<void*>(p, 0x2c), 0x20));
    if (dist >= x7_const_55c530) return;  // FCOMP/TEST AH,1: NaN geht weiter
    const float s = static_cast<float>(sqrt_guarded_53c9f0(static_cast<float>(dist)));
    o = at<uint8_t*>(p, 0x2c);
    int src[7] = {at<int>(o, 0x20), at<int>(o, 0x24), at<int>(o, 0x28), 0, 0, 0, 0x40800000};
    const int t = table_5bb148_int(0x2a);
    void* obj =
        list_d0_add_entry_538f00(global_5b7f14_get(), t, src, 0x40800000, 0x40800000, 0x3f800000, nullptr, 0x1000);
    const double dv = static_cast<double>(s) - const_55c52c;
    float a = static_cast<float>(dv);
    if (!(dv > g_volume_min)) a = 0.0f;
    if (obj) at<int>(p, 0x144) = fn_53e0d0(obj, 2.0f, 0x108, 2, -1, 0, 0, 5, 0x10, 1.0f, 1.0f);
    if (uint8_t* e = at<uint8_t*>(p, 0x144)) {
        const int i = static_cast<int>(static_cast<double>(a) * g_float_55c528);  // __ftol schneidet ab
        at<uint32_t>(e, 0xdc) = (static_cast<uint32_t>(i) & 0xff) << 24;
    }
}
RE_HOOK(0x4340e0, orient_and_glow_4340e0, "83 ec 64 56 8b 74 24 6c");

// Zustandsautomat +0xf8 (1 bis 4, Tabelle 0x4364cc) zum Ziel aus dc_target_validate_43d6b0: 1 wählt nach Abstand
// Zustand 2 oder 4 und setzt Bewegungswerte, 2 nähert sich an (Minimum +0x100->+0x17c, Sprung über 0x436080 oder
// Ankunft mit Nachricht 0x21b), 3 wartet auf Bit 0x10000, 4 ruft approach_target_435c10. Ohne Ziel wird der Knoten
// gelöscht. Rückgabe: EAX beim RET (meist Ergebnis des letzten Aufrufs).
// FUNCTION: STTA 0x4361e0
int __cdecl target_state_step_4361e0(void* p, void* node) {
    for (;;) {
        uint8_t* b = at<uint8_t*>(p, 0x100);
        const uint32_t s = at<uint32_t>(p, 0xf8) - 1;
        if (s > 3) return static_cast<int>(s);
        if (s == 0) {
            uint8_t* t = static_cast<uint8_t*>(dc_target_validate_43d6b0(p, 1));
            if (!t) return list_delete_wrapped_4392a0(node);
            const double d =
                vec3_dist_sq_53c960(&at<float>(at<void*>(p, 0x2c), 0x20), reinterpret_cast<const float*>(t + 0x20));
            at<int>(p, 0xf8) = d > g_float_55c438 ? 2 : 4;
            uint8_t* o = at<uint8_t*>(p, 0x2c);
            at<int>(at<void*>(o, 0xc4), 0x48) = at<int>(o, 0xc0);
            o = at<uint8_t*>(p, 0x2c);
            at<int>(at<void*>(o, 0xc4), 0x50) = at<int>(o, 0xb8);
            o = at<uint8_t*>(p, 0x2c);
            at<float>(at<void*>(o, 0xc4), 0x44) =
                static_cast<float>(static_cast<double>(at<float>(o, 0x90)) * g_float_55c4a0);
            o = at<uint8_t*>(p, 0x2c);
            at<int>(at<void*>(o, 0xc4), 0x40) = at<int>(o, 0xa0);
            at<uint32_t>(b, 0x17c) = 0x5bb1a2bc;
            continue;
        }
        if (s == 1) {
            uint8_t* t = static_cast<uint8_t*>(dc_target_validate_43d6b0(p, 1));
            if (!t) return list_delete_wrapped_4392a0(node);
            const double d =
                vec3_dist_sq_53c960(&at<float>(at<void*>(p, 0x2c), 0x20), reinterpret_cast<const float*>(t + 0x20));
            const double rr =
                static_cast<double>(at<float>(at<void*>(p, 0x2c), 0xa4)) + at<float>(t, 0xa4) + g_float_55c3ec;
            if (!(d >= at<float>(b, 0x17c))) at<float>(b, 0x17c) = static_cast<float>(d);
            bool arrive;
            if (!(d >= rr * rr)) {
                arrive = false;
            } else if (!(d > at<float>(b, 0x17c))) {
                arrive = true;
            } else {
                const double r2 = rr + g_float_55c380;
                arrive = d >= r2 * r2;  // NaN: kein Ankommen
            }
            if (!arrive) {
                if (leap_forward_436080(p) == 0) {
                    at<int>(p, 0xf8) = 1;
                    return 0;
                }
                at<int>(p, 0xf8) = 3;
                continue;
            }
            float* dst = &at<float>(p, 0xec);
            dst[0] = at<float>(t, 0x20);
            dst[1] = at<float>(t, 0x24);
            dst[2] = at<float>(t, 0x28);
            fn_43e730(p, dst);
            at<int>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x48) = 0;
            at<int>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x50) = 0;
            uint8_t* o = at<uint8_t*>(p, 0x2c);
            at<float>(at<void*>(o, 0xc4), 0x44) =
                static_cast<float>(static_cast<double>(at<float>(o, 0x90)) * g_float_55c4a0 * g_float_55c3b0);
            o = at<uint8_t*>(p, 0x2c);
            at<float>(at<void*>(o, 0xc4), 0x40) = static_cast<float>(static_cast<double>(at<float>(o, 0xa0)) * 2.0);
            at<int>(p, 0x60) = 2;
            at<int>(p, 0x64) = 2;
            return input_dispatch(at<int>(at<void*>(p, 0x2c), 0xcc), 0x21b, ptr_of_w161(2), nullptr);
        }
        if (s == 2) {
            if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
                at<int>(p, 0xf8) = 1;
                return static_cast<int>(s);
            }
            uint8_t* c4 = at<uint8_t*>(at<void*>(p, 0x2c), 0xc4);
            const double d = vec3_dist_sq_53c960(reinterpret_cast<const float*>(c4 + 0x28),
                                                 reinterpret_cast<const float*>(c4 + 0x1c));
            const double len = sqrt_guarded_53c9f0(static_cast<float>(d));
            if (len >= x7_const_55c308) {  // FCOMP/TEST AH,1: NaN hält an
                at<int>(p, 0x60) = 2;
                at<int>(p, 0x64) = 2;
                return input_dispatch(at<int>(at<void*>(p, 0x2c), 0xcc), 0x21b, ptr_of_w161(2), nullptr);
            }
            target_stop_43e890(p);
            at<int>(p, 0xf8) = 1;
            return 0;
        }
        void* t = dc_target_validate_43d6b0(p, 1);
        if (!t) return list_delete_wrapped_4392a0(node);
        approach_target_435c10(p, node, t);
        return 0;
    }
}
RE_HOOK(0x4361e0, target_state_step_4361e0, "53 56 8b 74 24 0c 57");

// Abbau mit Effekten: Listeneintrag (Typ 5) für (*p), Bit 0x400000 löschen, Anzeige +0x50 und Zeitgeber +0x20/+0x24
// freigeben, Nachricht 0x918 an 0x5b7e88, Zustand +0xc = 3. Mit effects: drei Einträge (Tabelle 0xa/0x21/0x21) in
// Liste 0xd0, Bits an +0x2c/+0x30 bzw. Spuren +0x34/+0x4c, Trümmer (0x4722c0), Partikel 0x1c13 an 0x5b7ee4,
// Klang 0x21a und Nachricht 0x637 an 0x5b7ecc. Rückgabe: Ergebnis der letzten Nachricht bzw. 0.
// FUNCTION: STTA 0x43b540
int __cdecl cleanup_spawn_effects_43b540(void* p, int effects) {
    if (p && at<void*>(p, 0)) {
        uint8_t* o = at<uint8_t*>(p, 0);
        list_entry_add_4f9b40(o + 0x20, at<int>(o, 0x10), 5, 0, 0, 1);
    }
    at<uint32_t>(at<void*>(p, 0), 0x18) &= 0xffbfffffu;
    if (at<int>(p, 0x50) != 0) {
        dispatch_a14_491910(at<int>(p, 0x50));
        at<int>(p, 0x50) = 0;
    }
    global_5b8000_addr();
    const int a4 = at<int>(p, 4);
    const int a10 = at<int>(at<void*>(p, 0), 0x10);
    input_dispatch(global_5b7e88_get(), 0x918, ptr_of_w161(a4), ptr_of_w161(a10));
    at<int>(p, 0xc) = 3;
    if (void* t = at<void*>(p, 0x20)) {
        timer_delete(t);
        at<int>(p, 0x20) = 0;
    }
    if (void* t = at<void*>(p, 0x24)) {
        timer_delete(t);
        at<int>(p, 0x24) = 0;
    }
    at<int>(p, 0xb4) = 0;
    at<int>(p, 0xb0) = 0;
    at<int>(p, 0xc4) = 0;
    if (!effects) return 0;
    uint8_t* o = at<uint8_t*>(p, 0);
    int src[7] = {at<int>(o, 0x20), at<int>(o, 0x24), 0, 0, 0, 0, 0x3f800000};
    float z = static_cast<float>(static_cast<double>(at<float>(o, 0x28)) + g_float_55c344);
    std::memcpy(&src[2], &z, sizeof z);
    int t = table_5bb148_int(0xa);
    list_d0_add_entry_538f00(global_5b7f14_get(), t, src, 0x41200000, 0x41200000, 0x3f800000, nullptr, 0x180888);
    t = table_5bb148_int(0x21);
    list_d0_add_entry_538f00(global_5b7f14_get(), t, src, 0x41200000, 0x41200000, 0x3f800000, nullptr, 0x180888);
    std::memcpy(&z, &src[2], sizeof z);
    z = static_cast<float>(static_cast<double>(z) + g_float_55c340);
    std::memcpy(&src[2], &z, sizeof z);
    t = table_5bb148_int(0x21);
    list_d0_add_entry_538f00(global_5b7f14_get(), t, src, 0x41600000, 0x41600000, 0x3f800000, nullptr, 0x180888);
    if (at<int>(p, 0x10) == 0) {
        if (uint8_t* a = at<uint8_t*>(p, 0x2c)) {
            at<uint32_t>(a, 0x20) |= 4;
            at<int>(at<void*>(p, 0x2c), 0xc8) = 0;
        }
        if (uint8_t* a = at<uint8_t*>(p, 0x30)) {
            at<uint32_t>(a, 0x20) &= ~4u;
            at<int>(at<void*>(p, 0x30), 0xc8) = 0;
        }
    } else if (at<void*>(p, 0x34)) {
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x34), at<int>(p, 0x48), 0xffffffffu, 0x53f5d0, 0, 9,
                                            0x3f4ccccd);
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x34), at<uint32_t>(p, 0x48), 0.0f);
    }
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x4c), at<int>(p, 0x40), 0xffffffffu, 0x53f5d0, 0, 9, 0x3f000000);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x4c), at<uint32_t>(p, 0x40), 0.0f);
    at<uint32_t>(at<void*>(p, 0x4c), 0xc) &= ~0x40u;
    at<uint32_t>(at<void*>(p, 0x4c), 0xc) &= ~0x200u;
    spawn_random_debris_4722c0(reinterpret_cast<const float*>(at<uint8_t*>(p, 0) + 0x20), 7, 0x33, 7000.0f);
    o = at<uint8_t*>(p, 0);
    uint32_t part[28] = {};  // Stapel ab esp+0x44; nicht gesetzte Wörter sind im Original unbestimmt
    part[0] = 0x2f2;
    part[1] = at<uint32_t>(o, 0x20);
    part[2] = at<uint32_t>(o, 0x24);
    part[3] = at<uint32_t>(o, 0x28);
    part[7] = 0;
    part[8] = 0;
    part[9] = 0x3f800000;
    part[10] = 0x3dcccccd;
    part[11] = 0x41100000;
    part[12] = 0x3ecccccd;
    part[13] = 0x3fc00000;
    part[14] = 0x3e99999a;
    part[16] = static_cast<uint32_t>(table_5bb148_int(6));
    part[17] = 0x10;
    part[18] = 0x41c80000;
    part[19] = 0x3fc00000;
    part[23] = 0x3f800000;
    part[25] = 0xc0800000;
    part[26] = 0x40800000;
    part[27] = 0x3f4ccccd;
    input_dispatch(global_5b7ee4_get(), 0x1c13, part, nullptr);
    sound_play_slot_plain_4f4870(0x21a, at<uint8_t*>(p, 0) + 0x20);
    o = at<uint8_t*>(p, 0);
    uint32_t msg[8] = {at<uint32_t>(o, 0x20),
                       at<uint32_t>(o, 0x24),
                       at<uint32_t>(o, 0x28),
                       0x3f333333,
                       0x3f99999a,
                       1,
                       0x428c0000,
                       0x32};
    return input_dispatch(global_5b7ecc_get(), 0x637, msg, nullptr);
}
RE_HOOK(0x43b540, cleanup_spawn_effects_43b540, "81 ec b0 00 00 00 56");

// ---- Paket w17_1 (Welle 17)
namespace {
auto* const global_5b7f04_get = re::orig<int __cdecl()>(0x4effa0);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, const void*, const void*, const void*, void*, void*, int*, int)>(
        0x49fc60);
auto* const list_collect_others_48d7c0 = re::orig<uint32_t __cdecl(void*, void*, void**, uint32_t)>(0x48d7c0);
auto* const face_entity_435cc0 = re::orig<void __cdecl(void*, void*)>(0x435cc0);
auto* const approach_or_wander_435e00 = re::orig<void __cdecl(void*, void*)>(0x435e00);
auto* const ambush_attack_436b20 = re::orig<void __cdecl(void*, void*)>(0x436b20);
auto* const seek_target_436e90 = re::orig<void __cdecl(void*)>(0x436e90);
auto* const follow_waypoint_4375c0 = re::orig<void __cdecl(void*, void*)>(0x4375c0);
auto* const follow_node_437790 = re::orig<void __cdecl(void*, void*, void*)>(0x437790);
auto* const follow_entity_437af0 = re::orig<void __cdecl(void*, void*, int)>(0x437af0);
auto* const follow_target_e8_437d50 = re::orig<void __cdecl(void*, int, int)>(0x437d50);
auto* const follow_target_30_437e80 = re::orig<void __cdecl(void*, void*)>(0x437e80);
auto* const follow_target_fc_438810 = re::orig<void __cdecl(void*, void*)>(0x438810);
auto* const fields60_64_set_437a70 = re::orig<void* __cdecl(void*)>(0x437a70);
auto* const path_node_advance_438b00 = re::orig<int __cdecl(void*, void*)>(0x438b00);
auto* const node_walk_state_438e40 = re::orig<int __cdecl(void*, void*, int*)>(0x438e40);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, uint32_t)>(0x545d20);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, void*, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const event_insert_type_field_5421a0 = re::orig<int __cdecl(void*, int, int, uint32_t, void*)>(0x5421a0);
auto* const event_insert_scaled_542160 =
    re::orig<int __cdecl(void* obj, float key, uint32_t a, int idx, uint32_t b, const void* src)>(0x542160);
auto* const object_sample_rgb_4970c0 = re::orig<int __cdecl(void*)>(0x4970c0);
const float& g_float_55c520 = re::global<const float>(0x55c520);
const float& g_float_55c51c = re::global<const float>(0x55c51c);
const float& g_float_55c564 = re::global<const float>(0x55c564);
const float& g_scale_55c568 = re::global<const float>(0x55c568);
const float& const_55c514 = re::global<const float>(0x55c514);
const char* const& g_ptr_bugholeopen_563b38 =
    re::global<const char* const>(0x563b38);  // zwei Namen: bugholeopen, close
const char* const s_BUG_563788 = &re::global<const char>(0x563788);
const char* const s_Export_Pows_c2m7bugcage_pdo_5644e0 = &re::global<const char>(0x5644e0);
const char* const s_Export_Pows_c2m7hoppercage_pdo_5644c0 = &re::global<const char>(0x5644c0);
const char* const s_Export_Pows_c1m1_simbughole_pdo_5644a0 = &re::global<const char>(0x5644a0);
const char* const s_Export_Pows_c3m5queenbughole_pdo_56447c = &re::global<const char>(0x56447c);
const char* const s_Export_Pows_dynamicbughole_pow_56445c = &re::global<const char>(0x56445c);
int(__cdecl* const size_fn_43d030)(int) = reinterpret_cast<int(__cdecl*)(int)>(0x43d030);
}  // namespace

// Bedingung des Listeneintrags e (Art +8, 2 bis 0x19) am Objekt c prüfen; trifft sie zu, e per
// list_update_or_add_4391a0 in die Liste c übernehmen (Art 0xc/0x11 zusätzlich Ziel nach +0x1c des Ergebnisses, Art 8
// pflegt Bit 0x1000 in +0x58 über den Abstand zum Ziel, Art 0x17 löscht ohne Bit 0x400000 alle Einträge der Art 0x17).
// FUNCTION: STTA 0x433260
void __cdecl fn_433260(void* a, void* b, void* c, void* e) {
    switch (at<int>(e, 8)) {
        case 2:
            if (at<int>(c, 0x10c) != 0) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 5:
            if (at<int>(c, 0x34) != 0) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 6:
            // Original übergibt a als zweites Argument, 0x43d090 liest es nicht.
            if (target_find_43d090(c) == 1) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 7:
            // FILD/FCOMP/TEST AH,0x41: nur bei echt größer weiter, NaN nicht.
            if (at<int>(c, 0x4c) != 0 && at<int>(c, 0x50) == 0 &&
                static_cast<double>(at<int>(e, 0x18)) > static_cast<double>(at<float>(c, 0x48)))
                list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 8: {
            if (field_dc_get_434d20(c) == 0) break;
            void* t = send_11a_49ad60(field_dc_get_434d20(c));
            if (!t) break;
            list_update_or_add_4391a0(c, e, size_fn_43d030);
            if (at<int>(e, 0x18) != 1) break;
            void* o = at<void*>(c, 0x34);
            if (!o) break;
            const float dx = at<float>(t, 0x20) - at<float>(o, 0x10);
            const float dy = at<float>(t, 0x24) - at<float>(o, 0x14);
            const float d2 = dy * dy + dx * dx;
            if (at<uint32_t>(c, 0x58) & 0x1000) {
                const float v = (static_cast<float>(crt_rand_54e0bf()) * g_float_55c520 + g_float_one) * g_float_55c51c;
                at<float>(c, 0xc0) = v * v;
            }
            // TEST AH,0x41: kleiner, gleich oder NaN löscht das Bit.
            if (d2 > at<float>(c, 0xc0)) {
                at<uint32_t>(c, 0x58) |= 0x1000u;
            } else {
                at<uint32_t>(c, 0x58) &= ~0x1000u;
            }
            break;
        }
        case 9:
            if (at<uint32_t>(c, 0x58) & 0x2000000) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 0xa:
            if (any_free_entry_43d260(c, a) == 1) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 0xb:
            if (find_entry_set_flag8_43d480(c, ptr_to_int(b), a) != 0) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 0xc: {
            if (at<uint8_t>(c, 0x58) & 0x40) break;
            const int t = nearest_target_43d380(c);
            if (t == 0) break;
            void* r = list_update_or_add_4391a0(c, e, size_fn_43d030);
            if (r && at<int>(e, 0xc) == 0x1c) at<int>(r, 0x1c) = t;
            break;
        }
        case 0x11: {
            const uint32_t f = at<uint32_t>(c, 0x58);
            if (!(f & 8) || (f & 0x10000000)) break;
            const int t = nearest_entity_43d2b0(c, a, 10.0f);
            if (t == 0 || t == at<int>(c, 0x74)) break;
            at<uint32_t>(c, 0x58) &= ~8u;
            void* r = list_update_or_add_4391a0(c, e, size_fn_43d030);
            if (r && at<int>(e, 0xc) == 0x1a) at<int>(r, 0x1c) = t;
            break;
        }
        case 0x14:
            if (at<uint32_t>(c, 0x58) & 0x1000) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 0x15: {
            void* o = at<void*>(c, 0x2c);
            void* g = send_122_49ab00();
            const float s = at<float>(at<uint8_t*>(g, 0xa0) + at<int>(o, 0x1c) * 0x9c, 0x44);
            const float prod = static_cast<float>(at<int>(e, 0x18)) * s * g_float_55c370;
            // FCOMPP/TEST AH,1: weiter bei +0x84 < prod oder NaN.
            if (!(at<float>(o, 0x84) >= prod)) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        }
        case 0x16:
            if (at<int>(c, 0xe4) != 0) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 0x17:
            if (at<uint32_t>(c, 0x58) & 0x400000) {
                list_update_or_add_4391a0(c, e, size_fn_43d030);
            } else {
                list_delete_by_field_8_439400(c, 0x17);
            }
            break;
        case 0x18:
            if (at<int>(c, 0x120) != 0) list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        case 0x19:
            if (at<int>(c, 0x108) == 0) {
                const int v =
                    input_dispatch(global_5b7f04_get(), 0x1c15, as_ptr(at<int>(at<void*>(c, 0x2c), 0x10)), nullptr);
                at<int>(c, 0x108) = v;
                if (v == 0) break;
            }
            list_update_or_add_4391a0(c, e, size_fn_43d030);
            break;
        default:
            break;
    }
}
RE_HOOK(0x433260, fn_433260, "53 56 8b 74 24 18 57");

// Zustand +0xf8 (1 bis 6): 1/5/6 anhalten und +0x60/+0x64 setzen; 2 Fluchtrichtung weg von Typ-0x16-Objekten (sonst
// zufällig gedrehte Blickrichtung) bestimmen, Zielpunkt per 0x49fc60 prüfen und ansteuern (Erfolg: Zustand 3); 3 auf
// Bit 0x10000 warten; 4 zufälligen Punkt in einer Nachbarzelle wählen. Fehlschläge gehen an 0x433ee0.
// FUNCTION: STTA 0x4382f0
void __cdecl state_f8_step_away_4382f0(void* p) {
    switch (at<int>(p, 0xf8)) {
        case 1:
            target_stop_43e890(p);
            at<int>(p, 0x60) = 1;
            at<int>(p, 0x64) = 1;
            return;
        case 2: {
            void* o = at<void*>(p, 0x2c);
            float acc[3] = {0.0f, 0.0f, 0.0f};
            const float* d = &at<float>(at<void*>(o, 0xc4), 0x54);
            const float dir[3] = {d[0], d[1], d[2]};
            at<int>(p, 0x60) = 1;
            at<int>(p, 0x64) = 1;
            float v[3] = {};
            int n = 0;
            if (at<int>(o, 0xf4) > 0) {
                int i = 0;
                do {
                    void* e = at<void**>(o, 0xf0)[i];
                    if (at<int>(e, 0x1c) == 0x16 && at<int>(e, 0xc4) != 0 && at<int>(e, 0x10) != at<int>(o, 0x10)) {
                        v[0] = at<float>(o, 0x20) - at<float>(e, 0x20);
                        v[1] = at<float>(o, 0x24) - at<float>(e, 0x24);
                        v[2] = 0.0f;
                        vec3_normalize_53ca50(v);
                        acc[0] = v[0] + acc[0];
                        ++n;
                        acc[1] = v[1] + acc[1];
                        acc[2] = v[2] + acc[2];
                    }
                    o = at<void*>(p, 0x2c);
                    ++i;
                } while (i < at<int>(o, 0xf4));
            }
            if (n > 0) {
                const float s = g_float_one / static_cast<float>(n);
                v[0] = s * acc[0];
                v[1] = s * acc[1];
                v[2] = s * acc[2];
            } else {
                const float ang = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c47c;
                const float t1 = static_cast<float>(fpu_cos(ang) * dir[0]);
                v[0] = t1 - static_cast<float>(fpu_sin(ang) * dir[1]);
                const float t2 = static_cast<float>(fpu_cos(ang) * dir[1]);
                v[1] = static_cast<float>(fpu_sin(ang) * dir[0]) + t2;
                v[2] = 0.0f;
            }
            const float dist = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c310 + g_float_55c3bc;
            const int h = input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x21, nullptr, nullptr);
            o = at<void*>(p, 0x2c);
            float tgt[3];
            tgt[0] = dist * v[0] + at<float>(o, 0x20);
            tgt[1] = dist * v[1] + at<float>(o, 0x24);
            tgt[2] = dist * v[2] + at<float>(o, 0x28);
            void* c4 = at<void*>(o, 0xc4);
            float out[3] = {};  // [esp+0x40]
            int extra[5] = {};  // [esp+0x4c]
            int hit = 0;        // [esp+0xc]
            fn_49fc60(g_node_5d20fc, at<int>(c4, 0x9c), at<int>(c4, 0x10), h, &at<float>(o, 0x20), tgt, v, out, extra,
                      &hit, 3);
            if (fn_43e730(p, out) == 0) {
                state_24_random_advance_433ee0(p);
                return;
            }
            at<int>(p, 0xf8) = 3;
            return;
        }
        case 3:
            at<int>(p, 0x60) = 1;
            at<int>(p, 0x64) = 1;
            if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
                state_24_random_advance_433ee0(p);
                return;
            }
            break;
        case 4: {
            const uint32_t f = at<uint32_t>(p, 0x58);
            if (f & 0x200) {
                if (!(f & 0x10000)) {
                    void* o = at<void*>(p, 0x2c);
                    at<int>(at<void*>(o, 0xc4), 0x50) = at<int>(o, 0xb8);
                    state_24_random_advance_433ee0(p);
                    return;
                }
                break;
            }
            void* cell = find_entry_containing_point_488dc0(g_node_5d20fc, &at<uint8_t>(at<void*>(p, 0x2c), 0x20));
            if (!cell) {
                state_24_random_advance_433ee0(p);
                return;
            }
            void* arr[5] = {};
            uint32_t cnt = list_collect_others_48d7c0(g_node_5d20fc, cell, arr, 5);
            if (cnt != 0) {
                if (cnt > 5) cnt = 5;
                cell = arr[static_cast<uint32_t>(crt_rand_54e0bf()) % cnt];
            }
            float pt[3] = {};
            if (random_point_in_rect_4a5930(cell, pt) != 1) {
                target_stop_43e890(p);
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                return;
            }
            at<uint32_t>(p, 0x58) |= 0x200u;
            fn_43e730(p, pt);
            at<int>(p, 0x60) = 1;
            at<int>(p, 0x64) = 1;
            void* o = at<void*>(p, 0x2c);
            const float a4 = at<float>(o, 0xa4);
            at<float>(at<void*>(o, 0xc4), 0x50) = (a4 + a4) + g_float_one;
            return;
        }
        case 5:
            target_stop_43e890(p);
            at<int>(p, 0x60) = 3;
            at<int>(p, 0x64) = 3;
            return;
        case 6:
            target_stop_43e890(p);
            at<int>(p, 0x60) = 8;
            at<int>(p, 0x64) = 8;
            return;
        default:
            return;
    }
    // Fälle 3 und 4 bei gesetztem Bit 0x10000
    if (at<uint32_t>(p, 0x5c) & 0x1000) state_24_random_advance_433ee0(p);
}
RE_HOOK(0x4382f0, state_f8_step_away_4382f0, "83 ec 54 53 56 8b 74 24 60");

// Höchsten Eintrag der Liste p (list_max_f14_439320) holen; bei neuer Art (+0xc != +0x38) Zustand zurücksetzen
// (+0xf8 = 1, Bits in +0x58/+0x5c, Werte im Objekt +0x2c->+0xc4), dann nach Art (0 bis 0x2c) den Handler aufrufen und
// die Art nach +0x38 übernehmen. Das dritte Argument wird nicht gelesen.
// FUNCTION: STTA 0x435240
void __cdecl fn_435240(void* p, void* a2, void*) {
    void* q = list_max_f14_439320(p);
    if (!q) return;
    if (at<int>(q, 0xc) != at<int>(p, 0x38)) {
        if (!(at<uint32_t>(p, 0x5c) & 0x20)) at<uint32_t>(p, 0x5c) &= ~8u;
        const uint32_t f58 = at<uint32_t>(p, 0x58);
        at<int>(p, 0xf8) = 1;
        at<uint32_t>(p, 0x5c) &= 0xffffffafu;
        at<uint32_t>(p, 0x58) = (f58 & 0xffff55fbu) | 0x40000000u;
        at<int>(p, 0xb4) = 0;
        void* o = at<void*>(p, 0x2c);
        at<int>(at<void*>(o, 0xc4), 0x50) = at<int>(o, 0xb8);
        o = at<void*>(p, 0x2c);
        at<float>(at<void*>(o, 0xc4), 0x44) = at<float>(o, 0x90) * g_float_55c4a0;
        o = at<void*>(p, 0x2c);
        at<int>(at<void*>(o, 0xc4), 0x48) = at<int>(o, 0xc0);
        o = at<void*>(p, 0x2c);
        at<int>(at<void*>(o, 0xc4), 0x84) = at<int>(o, 0xac);
    }
    switch (at<uint32_t>(q, 0xc)) {
        case 0:
            pursue_done_435770(p, q);
            break;
        case 2:
            set_state_1_stop_435810(p);
            break;
        case 3: {
            void* r = find_in_slots_4394b0(p, at<int>(q, 8));
            if (r) fn_435830(p, ptr_to_int(a2), at<int>(r, 0x18), q);
            break;
        }
        case 4:
            target_pick_loop_flag800_435b80(p);
            break;
        case 6: {
            void* t = dc_target_validate_43d6b0(p, 1);
            if (t) {
                approach_target_435c10(p, q, t);
            } else {
                list_delete_wrapped_4392a0(q);
            }
            break;
        }
        case 7: {
            void* t = dc_target_validate_43d6b0(p, 1);
            if (t) {
                face_entity_435cc0(p, t);
            } else {
                list_delete_wrapped_4392a0(q);
            }
            break;
        }
        case 8: {
            void* t = dc_target_validate_43d6b0(p, 1);
            if (t) {
                approach_or_wander_435e00(p, t);
            } else {
                list_delete_wrapped_4392a0(q);
            }
            break;
        }
        case 9:
            target_state_step_4361e0(p, q);
            break;
        case 0xa:
            react_436800(p, a2);
            break;
        case 0xb:
            pick_or_follow_436930(p, q);
            break;
        case 0xc:
            pursue_4369f0(p, q);
            break;
        case 0xd:
            ambush_attack_436b20(p, q);
            break;
        case 0xe:
            ambush_goal_436c60(p, q);
            break;
        case 0xf:
            state_set_1_then_group_436d50(p);
            break;
        case 0x10:
            acquire_target_436d80(p);
            break;  // Original übergibt a2 zusätzlich, 0x436d80 liest es nicht
        case 0x11:
            seek_target_436e90(p);
            break;
        case 0x12:
            follow_path_437030(p, q);
            break;
        case 0x13:
            follow_waypoint_4375c0(p, q);
            break;
        case 0x14:
            // LEA EAX,[EDI+0x1c] / TEST EAX,EAX
            if (reinterpret_cast<uintptr_t>(q) + 0x1c != 0) follow_node_437790(p, q, as_ptr(at<int>(q, 0x1c)));
            break;
        case 0x15:
            goal_reached_437920(p, 0);
            break;
        case 0x16:
            goal_reached_437920(p, 1);
            break;
        case 0x17:
            target_pick_loop_437a00(p);
            break;
        case 0x18:
            fields60_64_set_437a70(p);
            break;  // Original übergibt q zusätzlich
        case 0x19:
            state_f8_step_437a80(p);
            break;  // Original übergibt q zusätzlich
        case 0x1a:
            follow_entity_437af0(p, q, at<int>(q, 0x1c));
            break;
        case 0x1b:
            state_f8_ambush_437c80(p, q, &at<uint8_t>(q, 0x1c));
            break;
        case 0x1c:
            follow_target_e8_437d50(p, ptr_to_int(q), at<int>(q, 0x1c));
            break;
        case 0x1d:
            follow_target_30_437e80(p, q);
            break;
        case 0x1e:
            state_enter_f8_438020(p);
            break;  // Original übergibt q zusätzlich
        case 0x1f:
            ambush_target_4380d0(p, q);
            break;
        case 0x20:
            set_state_f_stop_438170(p);
            break;
        case 0x21:
            state_by_f8_stop_438190(p);
            break;
        case 0x22:
            stand_ambush_point_438210(p, q);
            break;
        case 0x23:
            state_4_stop_or_flag_4382a0(p);
            break;
        case 0x24:
            state_f8_step_away_4382f0(p);
            break;
        case 0x25:
            chase_to_point_438740(p);
            break;
        case 0x26:
            follow_target_fc_438810(p, q);
            break;
        case 0x27:
            mode_select_438990(p);
            break;
        case 0x28:
            check_stop_or_chase_438a90(p, q);
            break;
        case 0x29:
            path_node_advance_438b00(p, q);
            break;
        case 0x2a:
            wander_438d90(p, q);
            break;
        case 0x2b:
            node_walk_state_438e40(p, q, &at<int>(q, 0x1c));
            break;
        case 0x2c:
            move_to_point_4390a0(p, q, &at<float>(q, 0x1c));
            break;
        default:
            break;
    }
    at<int>(p, 0x38) = at<int>(q, 0xc);
}
RE_HOOK(0x435240, fn_435240, "56 8b 74 24 08 57 56");

// Bughole oder Käfig anlegen, falls +0x34 noch leer: Ausrichtung aus Bodennormale und Richtung (+0x58/+0x5c), bei Bit
// 0x4000 in +0x18 Begleitobjekt per Nachricht 0x113 erzeugen, Modell je nach Bits 0x2000000 bis 0x10000000 laden (die
// beiden letzten Varianten mit Netzobjekt +0x28), Objekt +0x34 erzeugen, Spuren "bugholeopen"/"close" (+0x44/+0x48) mit
// Rückruf 0x439550 verknüpfen, +0x3c = 0x43c870(p).
// FUNCTION: STTA 0x43c3a0
int __cdecl fn_43c3a0(void* p, float scale) {
    const float up[3] = {0.0f, 0.0f, 1.0f};
    if (at<int>(p, 0x34) != 0) return at<int>(p, 0x34);
    float nrm[3] = {};  // [esp+0xb4], von 0x543f60 geschrieben
    grid_tri_vec3_543f60(global_5b7f14_get(), &at<float>(at<void*>(p, 0), 0x20), nrm);
    grid_tri_height_544540(global_5b7f14_get(), &at<float>(at<void*>(p, 0), 0x20));
    float q[4];
    // FCOMP/TEST AH,0x41: nur bei z echt größer als g_volume_min (nicht NaN) die Drehung aus den Vektoren.
    if (nrm[2] > g_volume_min) {
        quat_from_vectors_53c310(up, nrm, q);
    } else {
        q[0] = 0.0f;
        q[1] = 0.0f;
        q[2] = 0.0f;
        q[3] = 1.0f;
    }
    const float sum =
        static_cast<float>(fpu_atan2(-at<float>(p, 0x58), at<float>(p, 0x5c)) + static_cast<double>(g_float_55c338));
    const float ang = sum * x7_const_55c308;
    float rot[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    rot[2] = static_cast<float>(fpu_sin(ang));
    rot[3] = static_cast<float>(fpu_cos(ang));
    float q2[4];
    quat_mul_53cef0(q, rot, q2);
    if (at<uint32_t>(p, 0x18) & 0x4000) {
        void* o = at<void*>(p, 0);
        uint32_t msg[16] = {};  // Stapel ab esp+0x54; Wörter 5 bis 7 und 15 sind im Original nicht gesetzt
        msg[0] = 0x19;
        msg[1] = at<uint32_t>(o, 0x14);
        msg[2] = std::bit_cast<uint32_t>(at<float>(p, 0x58) * g_scale_55c568 + at<float>(o, 0x20));
        msg[3] = std::bit_cast<uint32_t>(at<float>(p, 0x5c) * g_scale_55c568 + at<float>(o, 0x24));
        msg[4] = std::bit_cast<uint32_t>(at<float>(p, 0x60) * g_scale_55c568 + at<float>(o, 0x28));
        msg[8] = 0;
        msg[9] = 0;
        msg[10] = 1;
        msg[11] = at<uint32_t>(p, 0x58);
        msg[12] = at<uint32_t>(p, 0x5c);
        msg[13] = at<uint32_t>(p, 0x60);
        msg[14] = 2;
        const int r = input_dispatch(global_5b7ec4_get(), 0x113, msg, nullptr);
        if (r != 0) {
            void* ro = as_ptr(r);
            input_dispatch(at<int>(ro, 0xcc), 0x34d, ro, nullptr);
            input_dispatch(at<int>(ro, 0xcc), 0x31a, as_ptr(6), nullptr);
            input_dispatch(at<int>(ro, 0xcc), 0x316, as_ptr(at<int>(at<void*>(p, 0), 0x10)), &at<uint8_t>(p, 0x98));
            at<int>(p, 0x1f8) = at<int>(ro, 0x10);
        }
    }
    void* o = at<void*>(p, 0);
    const float s = scale + g_float_one;
    float t[8];  // Position, Drehung, 1.0
    t[0] = at<float>(o, 0x20);
    t[1] = at<float>(o, 0x24);
    t[2] = at<float>(o, 0x28);
    t[3] = q2[0];
    t[4] = q2[1];
    t[5] = q2[2];
    t[6] = q2[3];
    t[7] = 1.0f;
    const uint32_t flags = at<uint32_t>(p, 0x18);
    int h = 0;  // [esp+0xc], vom Laden geschrieben
    if (flags & 0x2000000) {
        file_load_dispatch_wrapper_545d20(s_Export_Pows_c2m7bugcage_pdo_5644e0, display_get(), &h,
                                          std::bit_cast<uint32_t>(s));
    } else if (flags & 0x4000000) {
        file_load_dispatch_wrapper_545d20(s_Export_Pows_c2m7hoppercage_pdo_5644c0, display_get(), &h,
                                          std::bit_cast<uint32_t>(s));
    } else if (flags & 0x8000000) {
        file_load_dispatch_wrapper_545d20(s_Export_Pows_c1m1_simbughole_pdo_5644a0, display_get(), &h,
                                          std::bit_cast<uint32_t>(s));
    } else if (flags & 0x10000000) {
        file_load_dispatch_wrapper_545d20(s_Export_Pows_c3m5queenbughole_pdo_56447c, display_get(), &h,
                                          std::bit_cast<uint32_t>(s * const_55c514));
        void* n =
            net_object_add_489930(g_node_5d20fc, &at<uint8_t>(at<void*>(p, 0), 0x20), s * g_float_55c564, s_BUG_563788);
        at<void*>(p, 0x28) = n;
        if (n) tree_rebuild_4897a0(g_node_5d20fc);
    } else {
        file_load_dispatch_wrapper_545d20(s_Export_Pows_dynamicbughole_pow_56445c, display_get(), &h,
                                          std::bit_cast<uint32_t>(s));
        void* n =
            net_object_add_489930(g_node_5d20fc, &at<uint8_t>(at<void*>(p, 0), 0x20), s * g_float_55c4b0, s_BUG_563788);
        at<void*>(p, 0x28) = n;
        if (n) tree_rebuild_4897a0(g_node_5d20fc);
    }
    at<void*>(p, 0x34) = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, t, 0);
    const char* const* names = &g_ptr_bugholeopen_563b38;
    for (int i = 0; i < 2; ++i) at<int>(p, 0x44 + 4 * i) = spw_find_trace_by_name_5401a0(at<void*>(p, 0x34), names[i]);
    void* node = list_take_first_14_497330(send_122_49ab00());
    if (node) {
        at<int>(node, 8) = at<int>(p, 0x34);
        list_push_back(&at<uint8_t>(at<void*>(p, 0), 0x30), node);
    }
    int ctx[2] = {ptr_to_int(p), 0};
    for (int i = 0; i < 2; ++i) {
        ctx[1] = i;
        event_insert_type_field_5421a0(at<void*>(p, 0x34), 0, at<int>(p, 0x44 + 4 * i), 0x439550, ctx);
    }
    ctx[1] = 3;
    event_insert_scaled_542160(at<void*>(p, 0x34), 26.0f, 0, at<int>(p, 0x44), 0x439550, ctx);
    at<int>(p, 0x3c) = query_541970_ctx1_43c870(p);
    return object_sample_rgb_4970c0(at<void*>(p, 0x34));
}
RE_HOOK(0x43c3a0, fn_43c3a0, "81 ec b8 00 00 00 55 56");

// ---- Paket w19_0
namespace {
auto* const strcmp_5454f0 = re::orig<int __cdecl(const char*, const char*)>(0x5454f0);
auto* const erupt_start_43afc0 = re::orig<int __cdecl(void*, int, int)>(0x43afc0);
const float& g_float_55c560 = re::global<const float>(0x55c560);
const char* const s_fmt_s_eq_i_d_564450 = &re::global<const char>(0x564450);  // "%s = %i %d"
const char* const s_fmt_s_eq_s_d_564444 = &re::global<const char>(0x564444);  // "%s = %s %d"
const char* const s_worker_56443c = &re::global<const char>(0x56443c);
const char* const s_BUGHOLE_Worker_bug_found_5643e8 = &re::global<const char>(0x5643e8);
const char* const& g_brain_level_names_563b98 = re::global<const char* const>(0x563b98);  // 15 Einträge zu 8 Byte
const char* const s_fmt_s_eq_s_5643e0 = &re::global<const char>(0x5643e0);                // "%s = %s"
const char* const s_true_5643d8 = &re::global<const char>(0x5643d8);
const char* const s_false_5643d0 = &re::global<const char>(0x5643d0);
const char* const s_fmt_s_eq_d_5643c8 = &re::global<const char>(0x5643c8);  // "%s = %d"
const char* const s_BUGHOLE_Cannot_make_a_feature_564380 = &re::global<const char>(0x564380);
const char* const s_fmt_s_eq_f_564378 = &re::global<const char>(0x564378);  // "%s = %f"
const char* const s_BUGHOLE_Failed_to_read_thresho_56434c = &re::global<const char>(0x56434c);
const char* const s_fmt_s_eq_i_564344 = &re::global<const char>(0x564344);  // "%s = %i"
const char* const s_BUGHOLE_Failed_to_read_NumWork_564318 = &re::global<const char>(0x564318);
const char* const s_BUGHOLE_Failed_to_read_CentreB_5642ec = &re::global<const char>(0x5642ec);
const char* const s_BUGHOLE_Failed_to_read_TotalBu_5642c0 = &re::global<const char>(0x5642c0);
const char* const s_BUGHOLE_Designator_cage_not_564268 = &re::global<const char>(0x564268);
const char* const s_BUGHOLE_Designator_cage_used_564228 = &re::global<const char>(0x564228);
const char* const s_BUGHOLE_Designator_hopper_cage_not_5641c8 = &re::global<const char>(0x5641c8);
const char* const s_BUGHOLE_Designator_hopper_cage_used_564180 = &re::global<const char>(0x564180);
const char* const s_BUGHOLE_Designator_training_cage_not_564120 = &re::global<const char>(0x564120);
const char* const s_BUGHOLE_Designator_training_cage_used_5640d8 = &re::global<const char>(0x5640d8);
const char* const s_BUGHOLE_Designator_queen_not_564080 = &re::global<const char>(0x564080);
const char* const s_BUGHOLE_Designator_queen_used_564040 = &re::global<const char>(0x564040);
const char* const s_BUGHOLE_Bughole_text_file_cont_563fec = &re::global<const char>(0x563fec);
const char* const s_BUGHOLE_Identifier_wall_used_563f8c = &re::global<const char>(0x563f8c);

// Designator 'cage' / 'hopper cage' (0x43bff3, 0x43c091): Lage des Objekts +0x20 mit z + 10 an dispatch_a19_491960.
void bughole_cage_dispatch(void* p) {
    uint8_t* obj = at<uint8_t*>(p, 0);
    float v[3];
    std::memcpy(v, obj + 0x20, sizeof v);
    v[2] = v[2] + g_float_55c3ec;
    dispatch_a19_491960(at<void*>(p, 0x50), v);
}
}  // namespace

// Eine Zeile der Bughole-Textdatei auswerten (Schlüsselnummer key 1 bis 21 aus dem Aufrufer 0x43b990, Sprungtabelle
// 0x43c348 aus der Exe gelesen: Fall n springt auf den n-ten Block in Adressreihenfolge). line wird per sscanf mit dem
// Format des Schlüssels gelesen; Ergebnisse gehen an input_dispatch (Nachrichten 0x345/0x346/0x34b), in Felder von p
// oder in Bits von p+0x18. Fehler und doppelte Designatoren melden bt_log/bt_message. Das Original lässt in EAX je nach
// Pfad Zufälliges stehen, darum void.
// FUNCTION: STTA 0x43bae0
void __cdecl bughole_read_key_43bae0(int target, void* p, int key, const char* line) {
    char name[1024];
    char text[1024];
    int a = 0;
    int b = 0;
    switch (key) {
        case 1:
        case 2:
        case 3:
            // 0x43bafd, 0x43bb6c, 0x43bbdb: zwei Werte, Nachricht 0x346 mit dem ersten, 0x345 mit dem zweiten (wenn !=
            // 0)
            if (crt_sscanf_54d6d9(line, s_fmt_s_eq_i_d_564450, name, &a, &b) != 3) return;
            input_dispatch(target, 0x346, as_ptr(a), as_ptr(key - 1));
            if (b != 0) input_dispatch(target, 0x345, as_ptr(b), as_ptr(key - 1));
            return;
        case 4: {  // 0x43bc4a: Gehirnstufe per Namenspräfix aus der Tabelle 0x563b98
            crt_sscanf_54d6d9(line, s_fmt_s_eq_s_d_564444, name, text, &a);
            if (strcmp_5454f0(text, s_worker_56443c) == 0) {
                bt_message(s_BUGHOLE_Worker_bug_found_5643e8);
                return;
            }
            const char* const* e = &g_brain_level_names_563b98;
            for (int i = 0; i < 15; ++i, e += 2) {
                if (strncmp_545470(text, *e, strlen_or_0(*e)) == 0) {
                    input_dispatch(target, 0x34b, as_ptr(i), as_ptr(a));
                    return;
                }
            }
            return;
        }
        case 5:  // 0x43bcfd: "true" löscht Bit 0 von +0x18, "false" setzt es
            crt_sscanf_54d6d9(line, s_fmt_s_eq_s_5643e0, name, text);
            if (strncmp_545470(text, s_true_5643d8, 4) == 0) {
                at<uint32_t>(p, 0x18) &= 0xfffffffe;
                return;
            }
            if (strncmp_545470(text, s_false_5643d0, 5) == 0) at<uint32_t>(p, 0x18) |= 1;
            return;
        case 6:  // 0x43bd75
            crt_sscanf_54d6d9(line, s_fmt_s_eq_d_5643c8, name, &at<int>(p, 4));
            return;
        case 7:  // 0x43bda3: nur Werte 0 bis 2 (vorzeichenlos geprüft)
            if (crt_sscanf_54d6d9(line, s_fmt_s_eq_d_5643c8, name, &a) == 2 && static_cast<uint32_t>(a) < 3)
                at<int>(p, 0x90) = a;
            return;
        case 8: {  // 0x43bdee
            if (at<int>(p, 0x10) == 0) {
                bt_log(s_BUGHOLE_Cannot_make_a_feature_564380);
                return;
            }
            at<int>(p, 0x10) = 2;
            at<int>(p, 0xc) = 2;
            at<uint32_t>(at<void*>(p, 0x50), 0x40) |= 1;
            int f = at<int>(p, 0x50);
            at<int>(p, 0x124) = 0;
            if (f == 0) return;
            dispatch_a14_491910(f);
            at<int>(p, 0x50) = 0;
            return;
        }
        case 9:  // 0x43be5a
            at<uint32_t>(p, 0x18) |= 0x4000;
            return;
        case 10:  // 0x43be73
            at<uint32_t>(p, 0x18) |= 0x8000;
            return;
        case 11: {  // 0x43be8c
            float f = 0.0f;
            if (crt_sscanf_54d6d9(line, s_fmt_s_eq_f_564378, name, &f) != 2) {
                bt_log(s_BUGHOLE_Failed_to_read_thresho_56434c);
                return;
            }
            at<float>(p, 0xc0) = f;
            return;
        }
        case 12:  // 0x43bee0
            at<uint32_t>(p, 0x18) |= 0x80000;
            return;
        case 13:  // 0x43bef7
            if (crt_sscanf_54d6d9(line, s_fmt_s_eq_i_564344, name, &a) != 2) {
                bt_log(s_BUGHOLE_Failed_to_read_NumWork_564318);
                return;
            }
            at<int>(p, 0x124) = a;
            return;
        case 14:  // 0x43bf4b
            if (crt_sscanf_54d6d9(line, s_fmt_s_eq_i_564344, name, &a) != 2) {
                bt_log(s_BUGHOLE_Failed_to_read_CentreB_5642ec);
                return;
            }
            at<int>(p, 0x1f4) = a;
            return;
        case 15:  // 0x43bf9f
            if (crt_sscanf_54d6d9(line, s_fmt_s_eq_i_564344, name, &a) != 2) {
                bt_log(s_BUGHOLE_Failed_to_read_TotalBu_5642c0);
                return;
            }
            at<int>(p, 0x140) = a;
            return;
        case 16: {  // 0x43bff3: 'cage', Größe +0x84 des Objekts verdoppeln
            if (at<int>(p, 0x10) != 1) {
                bt_message(s_BUGHOLE_Designator_cage_not_564268);
                return;
            }
            uint32_t fl = at<uint32_t>(p, 0x18);
            if (fl & 0x2000000) {
                bt_message(s_BUGHOLE_Designator_cage_used_564228);
                return;
            }
            at<uint32_t>(p, 0x18) = fl | 0x2000000;
            float& s = at<float>(at<void*>(p, 0), 0x84);
            s = s + s;
            bughole_cage_dispatch(p);
            return;
        }
        case 17: {  // 0x43c091: 'hopper cage', Größe +0x84 mal 1,5
            if (at<int>(p, 0x10) != 1) {
                bt_message(s_BUGHOLE_Designator_hopper_cage_not_5641c8);
                return;
            }
            uint32_t fl = at<uint32_t>(p, 0x18);
            if (fl & 0x4000000) {
                bt_message(s_BUGHOLE_Designator_hopper_cage_used_564180);
                return;
            }
            at<uint32_t>(p, 0x18) = fl | 0x4000000;
            float& s = at<float>(at<void*>(p, 0), 0x84);
            s = s * g_float_55c354;
            bughole_cage_dispatch(p);
            return;
        }
        case 18: {  // 0x43c133: 'training cage'
            if (at<int>(p, 0x10) != 1) {
                bt_message(s_BUGHOLE_Designator_training_cage_not_564120);
                return;
            }
            uint32_t fl = at<uint32_t>(p, 0x18);
            if (fl & 0x8000000) {
                bt_message(s_BUGHOLE_Designator_training_cage_used_5640d8);
                return;
            }
            at<uint32_t>(p, 0x18) = fl | 0x8000000;
            return;
        }
        case 19: {  // 0x43c187: 'queen'
            if (at<int>(p, 0x10) != 1) {
                bt_message(s_BUGHOLE_Designator_queen_not_564080);
                return;
            }
            uint32_t fl = at<uint32_t>(p, 0x18);
            if (fl & 0x10000000) {
                bt_message(s_BUGHOLE_Designator_queen_used_564040);
                return;
            }
            at<uint32_t>(p, 0x18) = fl | 0x10000000;
            return;
        }
        case 20:  // 0x43c1db
            if (at<int>(p, 0x10) != 1) {
                bt_log(s_BUGHOLE_Bughole_text_file_cont_563fec);
                return;
            }
            erupt_start_43afc0(p, 0, 1);
            return;
        case 21: {  // 0x43c214: 'wall', Objekt um das Doppelte der Einheitsrichtung zu p+0x64 verschieben (z + 5,5)
            uint8_t* obj = at<uint8_t*>(p, 0);
            if (at<int>(p, 0x10) != 0) {
                bt_message(s_BUGHOLE_Identifier_wall_used_563f8c, static_cast<double>(at<float>(obj, 0x20)),
                           static_cast<double>(at<float>(obj, 0x24)));
                return;
            }
            at<uint32_t>(p, 0x18) |= 0x20000000;
            float d[3];
            d[0] = at<float>(p, 0x64) - at<float>(obj, 0x20);
            d[1] = at<float>(p, 0x68) - at<float>(obj, 0x24);
            d[2] = at<float>(p, 0x6c) - at<float>(obj, 0x28);
            vec3_normalize_53ca50(d);  // Länge in ST0, verworfen
            obj = at<uint8_t*>(p, 0);
            float t[3];
            t[0] = d[0] * g_float_55c4b0;
            t[1] = d[1] * g_float_55c4b0;
            t[2] = d[2] * g_float_55c4b0;
            t[0] = t[0] + at<float>(obj, 0x20);
            t[1] = t[1] + at<float>(obj, 0x24);
            t[2] = t[2] + at<float>(obj, 0x28);
            dispatch_a19_491960(at<void*>(p, 0x50), t);
            obj = at<uint8_t*>(p, 0);
            const float x = d[0] + d[0];
            const float y = d[1] + d[1];
            const float z2 = d[2] + d[2];
            const float ox = x + at<float>(obj, 0x20);
            const float oy = y + at<float>(obj, 0x24);
            const float oz = at<float>(obj, 0x28);
            const float k = g_float_55c560;
            float rz;
            __asm {// (z2 + oz) + 5,5 ohne Rundung dazwischen, wie 0x43c2f0
                fld z2
                fadd oz
                fadd k
                fstp rz
            }
            at<float>(obj, 0x20) = ox;
            at<float>(obj, 0x24) = oy;
            at<float>(obj, 0x28) = rz;
            return;
        }
        default:
            return;
    }
}
RE_HOOK(0x43bae0, bughole_read_key_43bae0, "8b 44 24 0c 81 ec 34 08 00 00");

// ---- Welle 20, Paket 1: große Funktion als naked asm 1:1 ----
namespace {
auto* const keyed_list_remove_49b3d0 = re::orig<int __cdecl(void* owner, int value, int key)>(0x49b3d0);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const field78_shift_43dd20 = re::orig<void* __cdecl(void* p)>(0x43dd20);
auto* const velocity_step_43d890 = re::orig<void __cdecl(void* p, float dt)>(0x43d890);
auto* const dispatch_a13_4918e0 = re::orig<void* __cdecl(const void*, int)>(0x4918e0);
auto* const send_a16_a18_491990 = re::orig<int __cdecl(int a)>(0x491990);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);  // Argument in ST0, Ergebnis in EDX:EAX
}  // namespace

// Nachrichtenfunktion eines Bugs (Daten in self+0x2c -> +0x8, Meldungen "[PLASMA_OR_OTHER_BUG] Destructor" über
// bt_log): verzweigt nach msg (Vergleichskette und fünf Sprungtabellen, hier als cmp/je-Ketten); unbehandelte
// Nachrichten gehen an 0x538140. Rückgabe: EAX wie im Original. Ablauf als naked asm 1:1 (mit cl übersetzt und Befehl
// für Befehl gegen die Exe verglichen; abweichend nur DS-Präfix, call über Zeiger und Sprungtabellen als cmp/je-Kette).
// FUNCTION: STTA 0x431da0
__declspec(naked) int __cdecl bug_message_431da0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*p1*/,
                                                 void* /*p2*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x50
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x64]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x70]
        cmp ebp, 0x31a
        ja L_4329dd
        cmp ebp, 0x31a
        jz L_4329c1
        cmp ebp, 0x23c
        ja L_43248e
        jz L_432483
        cmp ebp, 0x216
        ja L_432285
        jz L_43225f
        cmp ebp, 0x30
        ja L_43212a
        jz L_4320d6
        lea eax, dword ptr [ebp - 0x2]
        cmp eax, 0x2d
        ja L_431fbd
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_432ffc]
        cmp edx, 0
        je L_431e1f
        cmp edx, 1
        je L_431feb
        cmp edx, 2
        je L_432050
        cmp edx, 3
        je L_432068
        cmp edx, 4
        je L_431fbd
        int 3  // Sprungtabelle dword ptr [EDX*0x4 + 0x432fe8] (5 Einträge), vorher geprüft
    L_431e1f:
        mov eax, dword ptr [esi + 0x144]
        xor ebx, ebx
        cmp eax, ebx
        jz L_431e3a
        push eax
        call dword ptr [tess_node_recycle_53e5b0]
        add esp, 0x4
        mov dword ptr [esi + 0x144], ebx
    L_431e3a:
        mov eax, dword ptr [esi + 0xe8]
        cmp eax, ebx
        jz L_431e7e
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebp, eax
        add esp, 0x4
        cmp ebp, ebx
        jz L_431e7e
        mov eax, dword ptr [ebp + 0x1c]
        push eax
        call dword ptr [is_33_36_or_39_3b_4a5730]
        add esp, 0x4
        test eax, eax
        jz L_431e7e
        push ebx
        push ebp
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0xe8], ebx
    L_431e7e:
        push esi
        call dispatch_22b_clear_dc_434c90
        mov eax, dword ptr [esi + 0x134]
        add esp, 0x4
        cmp eax, ebx
        jz L_431ea0
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x134], ebx
    L_431ea0:
        mov eax, dword ptr [esi + 0x104]
        cmp eax, ebx
        jz L_431eb9
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x104], ebx
    L_431eb9:
        call dword ptr [send_122_49ab00]
        mov ebp, eax
        mov eax, dword ptr [esi + 0xb8]
        cmp eax, ebx
        jz L_431ed8
        mov ecx, dword ptr [esi + 0x2c]
        push eax
        push ecx
        push ebp
        call dword ptr [keyed_list_remove_49b3d0]
        add esp, 0xc
    L_431ed8:
        mov edx, dword ptr [esi + 0x2c]
        push ebx
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x1c16
        call dword ptr [global_5b7f04_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x74]
        push ebx
        push ebx
        push 0x338
        push ecx
        call dword ptr [input_dispatch]
        push esi
        call reset_state_4345f0
        mov eax, dword ptr [esi + 0x30]
        add esp, 0x24
        cmp eax, ebx
        jz L_431f3d
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_431f3d
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [ecx + 0x1c]
        mov ecx, dword ptr [ecx + 0x10]
        push edx
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x349
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_431f3d:
        push esi
        call dword ptr [list_free_all_4392c0]
        mov eax, dword ptr [esi + 0xc4]
        add esp, 0x4
        cmp eax, ebx
        jz L_431f59
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_431f59:
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push 0x5637ec
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0xc
        cmp eax, ebx
        jz L_431fb9
    L_431f7d:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        mov ecx, dword ptr [esi + 0x2c]
        mov eax, dword ptr [edi + 0x10]
        push eax
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x56378c
        call dword ptr [bt_log]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x1c
        cmp eax, ebx
        jnz L_431f7d
        mov edi, dword ptr [esp + 0x70]
    L_431fb9:
        mov ebp, dword ptr [esp + 0x6c]
    L_431fbd:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x80]
        mov edx, esp
        mov ecx, dword ptr [esp + 0x74]
        push ecx
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x74]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_431feb:
        mov eax, dword ptr [esi + 0x60]
        cmp eax, 0xc
        jz L_432043
        cmp eax, 0xb
        jz L_432043
        mov ecx, dword ptr [esi + 0xc8]
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0xc8], ecx
        cmp eax, 0xf
        jl L_43201f
        push esi
        mov dword ptr [esi + 0xc8], 0x0
        call pick_nearest_unless_43dda0
        add esp, 0x4
    L_43201f:
        mov eax, dword ptr [esi + 0xc8]
        mov ecx, 0x5
        cdq
        idiv ecx
        test edx, edx
        jnz L_43203a
        push esi
        call flags_update_43dd40
        add esp, 0x4
    L_43203a:
        push esi
        call dword ptr [field78_shift_43dd20]
        add esp, 0x4
    L_432043:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432050:
        mov eax, dword ptr [esi + 0x58]
        and eax, 0xfffeffff
        mov dword ptr [esi + 0x58], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432068:
        mov edx, dword ptr [esp + 0x74]
        xor ebx, ebx
        push ebx
        push ebx
        mov eax, dword ptr [edx + 0x8]
        push 0x118
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x5c]
        add esp, 0x10
        or dh, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0x5c], edx
        jz L_432d96
        mov ecx, dword ptr [esi + 0x60]
        cmp ecx, 0x1
        jz L_4320a6
        cmp ecx, 0x2
        jnz L_432d96
    L_4320a6:
        cmp dword ptr [esi + 0xe4], ebx
        jnz L_432d96
        mov edx, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x9c]
        fcomp dword ptr [edx + 0x9c]
        fnstsw ax
        test ah, 0x1
        jnz L_432d96
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4320d6:
        mov eax, dword ptr [esi + 0x5c]
        test ah, 0x40
        jz L_4320eb
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4320eb:
        mov eax, dword ptr [esp + 0x74]
        test eax, eax
        jz L_432117
        push 0x3
        add eax, 0x44
        push 0x563788
        push eax
        call dword ptr [strncmp_545470]
        add esp, 0xc
        test eax, eax
        jnz L_432117
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432117:
        mov eax, dword ptr [esi + 0x5c]
        or ah, 0x4
        mov dword ptr [esi + 0x5c], eax
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43212a:
        cmp ebp, 0x12c
        ja L_4321b6
        jz L_43219b
        cmp ebp, 0x35
        jz L_432154
        cmp ebp, 0x118
        jnz L_431fbd
        mov eax, dword ptr [esi + 0x2c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432154:
        mov ecx, dword ptr [esp + 0x70]
        mov eax, dword ptr [ecx + 0x8]
        dec eax
        jz L_43216b
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43216b:
        fld dword ptr [esi + 0x80]
        fmul dword ptr [ecx + 0x18]
        mov eax, dword ptr [esp + 0x74]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x84]
        fmul dword ptr [ecx + 0x18]
        mov dword ptr [eax + 0x1c], 0x0
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43219b:
        mov eax, dword ptr [esp + 0x70]
        push eax
        push esi
        call parse_state_lines_43e670
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4321b6:
        cmp ebp, 0x214
        jnz L_431fbd
        test dword ptr [esi + 0x58], 0x400000
        jz L_43223f
        mov ecx, dword ptr [esi + 0x2c]
        cmp dword ptr [ecx + 0x1c], 0x13
        jnz L_43223f
        mov edi, dword ptr [esi + 0x100]
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x2c]
        test dword ptr [edx + 0x18], 0x800000
        jz L_432202
        mov ecx, dword ptr [eax + 0x88]
        mov edx, dword ptr [eax + 0x84]
        push ecx
        lea eax, dword ptr [edi + 0x190]
        push edx
        push eax
        jmp L_43220d
    L_432202:
        xor ebx, ebx
        lea ecx, dword ptr [edi + 0x190]
        push ebx
        push ebx
        push ecx
    L_43220d:
        call motion_init_430ec0
        add esp, 0xc
        add edi, 0x1b0
        lea edx, dword ptr [esi + 0x90]
        mov eax, dword ptr [edi]
        mov dword ptr [edx], eax
        mov ecx, dword ptr [edi + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [edi + 0x8]
        mov dword ptr [edx + 0x8], eax
        lea eax, dword ptr [esi + 0x90]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43223f:
        call dword ptr [frame_seconds_avg]
        push ecx
        fstp dword ptr [esp]
        push esi
        call dword ptr [velocity_step_43d890]
        add esp, 0x8
        lea eax, dword ptr [esi + 0x90]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43225f:
        mov ecx, dword ptr [esi + 0x2c]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jnz L_43227a
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43227a:
        mov eax, dword ptr [eax + 0x8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432285:
        lea eax, dword ptr [ebp - 0x218]
        cmp eax, 0x23
        ja L_431fbd
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_433050]
        cmp edx, 0
        je L_4322a3
        cmp edx, 1
        je L_4322d0
        cmp edx, 2
        je L_4322eb
        cmp edx, 3
        je L_432472
        cmp edx, 4
        je L_43241f
        cmp edx, 5
        je L_43244b
        cmp edx, 6
        je L_43236d
        cmp edx, 7
        je L_432324
        cmp edx, 8
        je L_431fbd
        int 3  // Sprungtabelle dword ptr [EDX*0x4 + 0x43302c] (9 Einträge), vorher geprüft
    L_4322a3:
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esp + 0x70]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov eax, 0x1
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4322d0:
        mov edx, dword ptr [esp + 0x74]
        mov eax, dword ptr [esp + 0x70]
        push edx
        push eax
        push esi
        call msg_335_handle_43db70
        add esp, 0xc
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4322eb:
        mov ecx, dword ptr [esi + 0x2c]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_432d96
        mov esi, dword ptr [esi + 0x60]
        cmp esi, 0xb
        jz L_432d96
        cmp esi, 0xc
        jz L_432d96
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432324:
        mov eax, dword ptr [esi + 0x30]
        xor ebx, ebx
        cmp eax, ebx
        jz L_432359
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_432359
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [ecx + 0x1c]
        mov ecx, dword ptr [ecx + 0x10]
        push edx
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x349
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_432359:
        mov eax, dword ptr [esp + 0x70]
        mov dword ptr [esi + 0x30], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43236d:
        mov ecx, dword ptr [esp + 0x64]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x321
        push ecx
        call dword ptr [input_dispatch]
        mov dword ptr [esp + 0x20], edi
        mov dword ptr [esp + 0x24], ebx
        fild qword ptr [esp + 0x20]
        mov eax, dword ptr [esi + 0x58]
        mov edx, 0x800000
        add esp, 0x10
        fadd dword ptr [esi + 0x118]
        test eax, edx
        fstp dword ptr [esi + 0x118]
        jnz L_431fbd
        mov eax, dword ptr [esi + 0x2c]
        mov ebp, dword ptr [esp + 0x74]
        mov ecx, dword ptr [eax + 0x14]
        cmp ebp, ecx
        jz L_431fb9
        mov dword ptr [esi + 0x114], ecx
        mov dword ptr [eax + 0x14], ebp
        mov ecx, dword ptr [esi + 0x58]
        or ecx, edx
        mov dword ptr [esi + 0x58], ecx
        mov eax, dword ptr [esi + 0x134]
        cmp eax, ebx
        jnz L_431fb9
        mov edx, dword ptr [esi + 0x2c]
        push ebx
        add edx, 0x20
        push edx
        call dword ptr [dispatch_a13_4918e0]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0x134], eax
        jz L_431fb9
        lea ecx, dword ptr [esp + 0x18]
        push 0x3
        push ecx
        push eax
        mov dword ptr [esp + 0x24], 0x41300000
        mov dword ptr [esp + 0x28], 0x3f333333
        call dword ptr [send_a16_a18_491990]
        add esp, 0xc
        jmp L_431fb9
    L_43241f:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esp + 0x18], edi
        mov dword ptr [esp + 0x1c], 0x0
        or eax, 0x1000000
        fild qword ptr [esp + 0x18]
        mov dword ptr [esi + 0x58], eax
        fadd dword ptr [esi + 0x11c]
        fstp dword ptr [esi + 0x11c]
        jmp L_431fbd
    L_43244b:
        mov edx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0xe4], edi
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x91d
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_431fbd
    L_432472:
        mov eax, dword ptr [esi + 0x58]
        shr eax, 0xe
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432483:
        mov eax, dword ptr [esi + 0x30]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43248e:
        lea eax, dword ptr [ebp - 0x24a]
        cmp eax, 0xcf
        ja L_431fbd
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4330bc]
        cmp ecx, 0
        je L_432d96
        cmp ecx, 1
        je L_432717
        cmp ecx, 2
        je L_432725
        cmp ecx, 3
        je L_43257c
        cmp ecx, 4
        je L_432824
        cmp ecx, 5
        je L_4328eb
        cmp ecx, 6
        je L_432503
        cmp ecx, 7
        je L_4324ae
        cmp ecx, 8
        je L_432541
        cmp ecx, 9
        je L_43287f
        cmp ecx, 10
        je L_432832
        cmp ecx, 11
        je L_432864
        cmp ecx, 12
        je L_4325fe
        cmp ecx, 13
        je L_432644
        cmp ecx, 14
        je L_43265d
        cmp ecx, 15
        je L_432671
        cmp ecx, 16
        je L_4326f4
        cmp ecx, 17
        je L_431fbd
        int 3  // Sprungtabelle dword ptr [ECX*0x4 + 0x433074] (18 Einträge), vorher geprüft
    L_4324ae:
        mov eax, dword ptr [esp + 0x70]
        mov edx, dword ptr [eax]
        mov dword ptr [esi + 0xec], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esi + 0xf0], ecx
        fld dword ptr [eax + 0x8]
        mov eax, dword ptr [esi + 0x58]
        fst dword ptr [esi + 0xf4]
        test eax, 0x400000
        jz L_4324e4
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esi + 0xf4]
        jmp L_4324e6
    L_4324e4:
        fstp st
    L_4324e6:
        push 0x43d030
        push 0x1c
        push esi
        call find_and_update_439480
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432503:
        push edi
        push esi
        call replace_id_434cd0
        push esi
        call dword ptr [field_dc_get_434d20]
        mov ecx, dword ptr [esi + 0xe0]
        add esp, 0xc
        cmp eax, ecx
        jz L_431fbd
        mov ebx, dword ptr [esi + 0x58]
        push esi
        or ebx, 0x2000000
        mov dword ptr [esi + 0x58], ebx
        call dword ptr [field_dc_get_434d20]
        add esp, 0x4
        mov dword ptr [esi + 0xe0], eax
        jmp L_431fbd
    L_432541:
        mov eax, dword ptr [esp + 0x70]
        push 0x43d030
        push 0x1d
        push esi
        mov edx, dword ptr [eax]
        mov dword ptr [esi + 0xec], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esi + 0xf0], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0xf4], edx
        call find_and_update_439480
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43257c:
        mov eax, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esi + 0x58]
        cmp eax, 0x1
        jnz L_4325c3
        or ecx, 0x4001
        xor ebx, ebx
        mov dword ptr [esi + 0x58], ecx
        mov eax, dword ptr [esi + 0x2c]
        push ebx
        mov ecx, dword ptr [eax + 0xc4]
        push ecx
        call dword ptr [flag7c_bit8_update_49eb90]
        mov edx, dword ptr [esi + 0x2c]
        push ebx
        mov eax, dword ptr [edx + 0xc4]
        push eax
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x10
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4325c3:
        and ecx, 0xffffbffe
        push 0x1
        mov dword ptr [esi + 0x58], ecx
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [ecx + 0xc4]
        push edx
        call dword ptr [flag7c_bit8_update_49eb90]
        mov eax, dword ptr [esi + 0x2c]
        push 0x1
        mov ecx, dword ptr [eax + 0xc4]
        push ecx
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x10
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4325fe:
        mov edx, dword ptr [esp + 0x74]
        push edx
        push esi
        call candidate_offer_433fc0
        mov ecx, dword ptr [esi + 0x58]
        add esp, 0x8
        or ecx, 0x20
        mov eax, ecx
        mov dword ptr [esi + 0x58], ecx
        test eax, 0x10000000
        jnz L_432639
        push 0x43d030
        push 0x11
        push esi
        call find_and_update_439480
        add esp, 0xc
        test eax, eax
        jz L_432639
        mov ecx, dword ptr [esp + 0x70]
        mov dword ptr [eax + 0x1c], ecx
    L_432639:
        lea eax, dword ptr [esi + 0x3c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432644:
        mov edx, dword ptr [esp + 0x74]
        push edx
        push esi
        call candidate_offer_433fc0
        add esp, 0x8
    L_432652:
        lea eax, dword ptr [esi + 0x3c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43265d:
        mov eax, dword ptr [esp + 0x70]
        mov dword ptr [esi + 0x34], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432671:
        mov edi, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esi + 0x1c]
        push edi
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov ebx, dword ptr [esi + 0x58]
        mov edx, dword ptr [esi + 0x1c]
        or ebx, 0x1
        mov ebp, eax
        mov dword ptr [esi + 0x58], ebx
        xor ebx, ebx
        push ebx
        push ebp
        push edx
        mov dword ptr [esi + 0x60], ebx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [edi + 0x24]
        add esp, 0x14
        cmp eax, ebx
        jz L_4326cc
        mov eax, dword ptr [edi + 0x20]
        mov ecx, dword ptr [esi + 0x1c]
        push eax
        push 0x1
        push ebx
        push 0x53f5d0
        push -0x1
        push ebp
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4326cc:
        mov edx, dword ptr [edi + 0x20]
        mov eax, dword ptr [esi + 0x1c]
        push edx
        push 0x9
        push ebx
        push 0x53f5d0
        push -0x1
        push ebp
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4326f4:
        mov ecx, dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x74]
        mov dword ptr [esi + 0x60], ecx
        mov eax, dword ptr [esi + 0x58]
        or al, 0x3
        mov dword ptr [esi + 0x64], edx
        mov dword ptr [esi + 0x58], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432717:
        mov eax, dword ptr [esi + 0xe4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432725:
        mov eax, dword ptr [esi + 0x2c]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0x70]
        mov edx, eax
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [edx + 0x1c]
        add ecx, -0xd
        cmp ecx, 0xe
        ja L_43280b
        cmp ecx, 0
        je L_43275c
        cmp ecx, 1
        je L_43275c
        cmp ecx, 2
        je L_432775
        cmp ecx, 3
        je L_4327f2
        cmp ecx, 4
        je L_4327a7
        cmp ecx, 5
        je L_43278e
        cmp ecx, 6
        je L_43280b
        cmp ecx, 7
        je L_4327a7
        cmp ecx, 8
        je L_4327c0
        cmp ecx, 9
        je L_43278e
        cmp ecx, 10
        je L_43280b
        cmp ecx, 11
        je L_4327a7
        cmp ecx, 12
        je L_4327c0
        cmp ecx, 13
        je L_4327d9
        cmp ecx, 14
        je L_4327f2
        int 3  // Sprungtabelle dword ptr [ECX*0x4 + 0x43318c] (15 Einträge), vorher geprüft
    L_43275c:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c4b0]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432775:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c518]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43278e:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c3b0]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4327a7:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4327c0:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4327d9:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c514]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4327f2:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43280b:
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c340]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432824:
        lea eax, dword ptr [esi + 0xd8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432832:
        xor ebx, ebx
        cmp edi, ebx
        jnz L_43284e
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0xfc], ebx
        and eax, 0xfffbffff
        mov dword ptr [esi + 0x58], eax
        jmp L_431fbd
    L_43284e:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0xfc], edi
        or eax, 0x40000
        mov dword ptr [esi + 0x58], eax
        jmp L_431fbd
    L_432864:
        test dword ptr [esi + 0x58], 0x40000
        jz L_432d2c
        mov eax, dword ptr [esi + 0xfc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_43287f:
        mov edi, dword ptr [esp + 0x70]
        xor ebx, ebx
        mov dword ptr [esi + 0x50], ebx
        mov edx, edi
        mov eax, dword ptr [edi + 0x10]
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x4c], eax
        mov eax, dword ptr [edx]
        lea ecx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
    L_4328a7:
        mov eax, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x64]
        lea edx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push 0x563784
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_432d2c
        mov eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esp + 0x50]
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [edi + 0x8], eax
        mov dword ptr [edi], ecx
        mov dword ptr [edi + 0x4], edx
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4328eb:
        mov eax, dword ptr [esi + 0x5c]
        cmp edi, 0x1
        jnz L_4329ad
        or al, 0x28
        push esi
        mov dword ptr [esi + 0x5c], eax
        call dispatch_22b_clear_dc_434c90
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [esi + 0x58]
        xor ebx, ebx
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x20], ebx
        and ch, 0xdf
        fild qword ptr [esp + 0x1c]
        mov dword ptr [esi + 0x58], ecx
        mov eax, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0xf8], 0x1
        push esi
        fstp dword ptr [esi + 0x140]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xb8]
        mov dword ptr [ecx + 0x50], edx
        mov eax, dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x90]
        fmul dword ptr ds:[0x55c4a0]
        mov eax, dword ptr [eax + 0xc4]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xc0]
        mov dword ptr [ecx + 0x48], edx
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [eax + 0xac]
        mov dword ptr [ecx + 0x84], edx
        call target_stop_43e890
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        cmp dword ptr [eax + 0x1c], 0x13
        jnz L_431fbd
        mov esi, dword ptr [esi + 0x100]
        cmp esi, ebx
        jz L_431fbd
        mov dword ptr [esi + 0x21c], ebx
        jmp L_431fbd
    L_4329ad:
        and al, 0xd7
        mov dword ptr [esi + 0x140], 0x0
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_4329c1:
        mov ecx, dword ptr [esp + 0x70]
        mov eax, 0x1
        mov dword ptr [esi + 0x60], ecx
        mov ecx, dword ptr [esi + 0x58]
        or ecx, eax
        mov dword ptr [esi + 0x58], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4329dd:
        cmp ebp, 0xc15
        ja L_431fbd
        jz L_432fc7
        lea eax, dword ptr [ebp - 0x31b]
        cmp eax, 0x25
        ja L_431fbd
        cmp eax, 0
        je L_432a44
        cmp eax, 1
        je L_431fbd
        cmp eax, 2
        je L_432652
        cmp eax, 3
        je L_432a85
        cmp eax, 4
        je L_432a27
        cmp eax, 5
        je L_4328a7
        cmp eax, 6
        je L_432ab1
        cmp eax, 7
        je L_432ad0
        cmp eax, 8
        je L_432ae4
        cmp eax, 9
        je L_432b13
        cmp eax, 10
        je L_432b21
        cmp eax, 11
        je L_432b2f
        cmp eax, 12
        je L_432b3a
        cmp eax, 13
        je L_432b45
        cmp eax, 14
        je L_432b79
        cmp eax, 15
        je L_432b90
        cmp eax, 16
        je L_432bb2
        cmp eax, 17
        je L_432a05
        cmp eax, 18
        je L_432bd4
        cmp eax, 19
        je L_432c01
        cmp eax, 20
        je L_432c14
        cmp eax, 21
        je L_432c29
        cmp eax, 22
        je L_432c7a
        cmp eax, 23
        je L_432c96
        cmp eax, 24
        je L_432cb2
        cmp eax, 25
        je L_432cc3
        cmp eax, 26
        je L_432cdf
        cmp eax, 27
        je L_431fbd
        cmp eax, 28
        je L_432cfc
        cmp eax, 29
        je L_432d6e
        cmp eax, 30
        je L_432da3
        cmp eax, 31
        je L_432de5
        cmp eax, 32
        je L_432e32
        cmp eax, 33
        je L_432e89
        cmp eax, 34
        je L_432ecb
        cmp eax, 35
        je L_432f2a
        cmp eax, 36
        je L_432f43
        cmp eax, 37
        je L_432fa9
        int 3  // Sprungtabelle dword ptr [EAX*0x4 + 0x4331c8] (38 Einträge), vorher geprüft
    L_432a05:
        cmp edi, 0x1
        jnz L_432a12
        mov eax, dword ptr [esi + 0x5c]
        or al, 0x2
        mov dword ptr [esi + 0x5c], eax
    L_432a12:
        push 0x43d030
        push 0x1f
        push esi
        call find_and_update_439480
        add esp, 0xc
        jmp L_431fbd
    L_432a27:
        push 0x43d030
        push 0x1e
        push esi
        call find_and_update_439480
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432a44:
        mov ecx, dword ptr [esi + 0x58]
        mov edi, 0x1
        and ecx, 0xfffffffc
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi + 0x58], ecx
        mov dword ptr [esi + 0x60], edi
        mov edx, dword ptr [esi + 0x2c]
        push edi
        mov eax, dword ptr [edx + 0xc4]
        push eax
        call dword ptr [flag7c_bit8_update_49eb90]
        mov ecx, dword ptr [esi + 0x2c]
        push edi
        mov edx, dword ptr [ecx + 0xc4]
        push edx
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x10
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432a85:
        test dword ptr [esi + 0x58], 0x40000
        jz L_432d2c
        mov eax, dword ptr [esi + 0xfc]
        mov ecx, dword ptr [esp + 0x70]
        cmp eax, ecx
        jnz L_432d2c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432ab1:
        push esi
        call dword ptr [list_free_all_4392c0]
        push 0x43d030
        push esi
        call list_update_unset_4392d0
        push esi
        call dispatch_22b_clear_dc_434c90
        add esp, 0x10
        jmp L_431fbd
    L_432ad0:
        mov ecx, dword ptr [esp + 0x74]
        mov dword ptr [esi + 0x120], edi
        mov dword ptr [esi + 0x124], ecx
        test edi, edi
        jmp L_432b01
    L_432ae4:
        mov edx, dword ptr [esi + 0x2c]
        add edx, 0x20
        push edx
        call field8_of_field2c_of_dispatch_43fb00
        push eax
        call nearest_in_array30_43fb30
        add esp, 0x8
        mov dword ptr [esi + 0x120], eax
        test eax, eax
    L_432b01:
        jz L_431fbd
        or dword ptr [esi + 0x58], 0x4000000
        jmp L_431fbd
    L_432b13:
        mov eax, dword ptr [esi + 0x120]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432b21:
        mov eax, dword ptr [esi + 0x124]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432b2f:
        mov dword ptr [esi + 0x128], edi
        jmp L_431fbd
    L_432b3a:
        mov dword ptr [esi + 0x12c], edi
        jmp L_431fbd
    L_432b45:
        mov ecx, dword ptr [esi + 0x58]
        cmp edi, 0x1
        jnz L_432b63
        mov eax, dword ptr [esi + 0x5c]
        or ecx, 0x8000000
        or al, 0x80
        mov dword ptr [esi + 0x58], ecx
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432b63:
        mov eax, dword ptr [esi + 0x5c]
        and ecx, 0xf7ffffff
        and al, 0x7f
        mov dword ptr [esi + 0x58], ecx
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432b79:
        push 0x43d030
        push edi
        push esi
        mov dword ptr [esi + 0x18], edi
        call list_reset_set_14_439510
        add esp, 0xc
        jmp L_431fbd
    L_432b90:
        mov eax, dword ptr [esi + 0x58]
        cmp edi, 0x1
        jnz L_432ba5
        or eax, 0x10000000
        mov dword ptr [esi + 0x58], eax
        jmp L_431fbd
    L_432ba5:
        and eax, 0xefffffff
        mov dword ptr [esi + 0x58], eax
        jmp L_431fbd
    L_432bb2:
        mov eax, dword ptr [esi + 0x58]
        cmp edi, 0x1
        jnz L_432bc7
        or eax, 0x20000000
        mov dword ptr [esi + 0x58], eax
        jmp L_431fbd
    L_432bc7:
        and eax, 0xdfffffff
        mov dword ptr [esi + 0x58], eax
        jmp L_431fbd
    L_432bd4:
        xor ebx, ebx
        push 0x43d030
        mov dword ptr [esi + 0x30], ebx
        mov eax, dword ptr [esi + 0x58]
        or al, 0x20
        push 0x11
        push esi
        mov dword ptr [esi + 0x58], eax
        call find_and_update_439480
        add esp, 0xc
        cmp eax, ebx
        jz L_431fbd
        mov dword ptr [eax + 0x1c], ebx
        jmp L_431fbd
    L_432c01:
        fld dword ptr [esi + 0x13c]
        call dword ptr [__ftol]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432c14:
        test edi, edi
        jz L_431fbd
        mov eax, dword ptr [edi]
        mov dword ptr [esi + 0x13c], eax
        jmp L_431fbd
    L_432c29:
        mov eax, dword ptr [esi + 0x60]
        cmp eax, 0xb
        jz L_431fbd
        cmp eax, 0xc
        jz L_431fbd
        test edi, edi
        jz L_431fbd
        mov ecx, dword ptr [esi + 0x2c]
        fld dword ptr [edi]
        fdiv dword ptr [ecx + 0x9c]
        fadd dword ptr [esi + 0x138]
        fst dword ptr [esi + 0x138]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_431fbd
        or dword ptr [esi + 0x58], 0x80000000
        jmp L_431fbd
    L_432c7a:
        mov eax, dword ptr [esi + 0x5c]
        cmp edi, 0x1
        jnz L_432c8c
        or al, 0x1
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432c8c:
        and al, 0xfe
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432c96:
        mov eax, dword ptr [esi + 0x5c]
        cmp edi, 0x1
        jnz L_432ca8
        or al, 0x4
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432ca8:
        and al, 0xfb
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432cb2:
        mov eax, dword ptr [esi + 0x5c]
        shr eax, 0x2
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432cc3:
        mov eax, dword ptr [esi + 0x5c]
        cmp edi, 0x1
        jnz L_432cd5
        or al, 0x2
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432cd5:
        and al, 0xfd
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432cdf:
        mov edx, dword ptr [esp + 0x70]
        push 0x43d030
        push edx
        push esi
        call find_and_update_439480
        add esp, 0xc
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432cfc:
        mov eax, dword ptr [esp + 0x74]
        mov edx, dword ptr [esp + 0x70]
        mov ebp, 0x1
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x2c]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push edx
        jnz L_432d1c
        call array_add_by_kind_43eeb0
        jmp L_432d21
    L_432d1c:
        call array_add_unique_43edf0
    L_432d21:
        mov edi, eax
        xor ebx, ebx
        add esp, 0x8
        cmp edi, ebx
        jnz L_432d36
    L_432d2c:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432d36:
        mov eax, dword ptr [esi + 0x10c]
        cmp eax, ebx
        jz L_432d50
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push eax
        call array_remove_43ee40
        add esp, 0x8
    L_432d50:
        mov eax, dword ptr [esi + 0x5c]
        mov dword ptr [esi + 0x10c], edi
        and al, 0xbf
        mov dword ptr [esi + 0xf8], ebp
        mov dword ptr [esi + 0x5c], eax
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432d6e:
        mov eax, dword ptr [esi + 0x10c]
        xor ebx, ebx
        cmp eax, ebx
        jz L_432d2c
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x110], eax
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push eax
        call array_remove_43ee40
        add esp, 0x8
        mov dword ptr [esi + 0x10c], ebx
    L_432d96:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_432da3:
        lea eax, dword ptr [esp + 0x20]
        push 0x43d030
        xor ebx, ebx
        push eax
        push esi
        mov dword ptr [esp + 0x34], 0x3
        mov dword ptr [esp + 0x38], 0x13
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x40], 0xf
        call list_update_or_add_4391a0
        add esp, 0xc
        jmp L_431fbd
    L_432de5:
        lea ecx, dword ptr [esp + 0x20]
        push 0x43d030
        xor ebx, ebx
        push ecx
        push esi
        mov dword ptr [esp + 0x34], 0x4
        mov dword ptr [esp + 0x38], 0x14
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x40], 0xf
        call list_update_or_add_4391a0
        add esp, 0xc
        cmp eax, ebx
        jz L_431fbd
        mov dword ptr [eax + 0x1c], edi
        jmp L_431fbd
    L_432e32:
        lea edx, dword ptr [esp + 0x20]
        push 0x43d030
        xor ebx, ebx
        push edx
        push esi
        mov dword ptr [esp + 0x34], 0x20
        mov dword ptr [esp + 0x38], 0x2b
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x40], 0x6
        call list_update_or_add_4391a0
        add esp, 0xc
        cmp eax, ebx
        jz L_431fbd
        mov dword ptr [eax + 0x20], edi
        mov dword ptr [eax + 0x1c], 0x1
        mov dword ptr [eax + 0x24], ebx
        jmp L_431fbd
    L_432e89:
        lea eax, dword ptr [esp + 0x20]
        push 0x43d030
        xor ebx, ebx
        push eax
        push esi
        mov dword ptr [esp + 0x34], 0x6
        mov dword ptr [esp + 0x38], 0x28
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x40], 0xb
        call list_update_or_add_4391a0
        add esp, 0xc
        jmp L_431fbd
    L_432ecb:
        xor ebx, ebx
        cmp edi, ebx
        jz L_431fbd
        lea ecx, dword ptr [esp + 0x20]
        push 0x43d030
        push ecx
        push esi
        mov dword ptr [esp + 0x34], ebx
        mov dword ptr [esp + 0x38], 0x2c
        mov dword ptr [esp + 0x3c], ebx
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x40], 0x4
        call list_update_or_add_4391a0
        add esp, 0xc
        cmp eax, ebx
        jz L_431fbd
        mov edx, edi
        add eax, 0x1c
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        jmp L_431fbd
    L_432f2a:
        cmp dword ptr [esi + 0x38], 0x12
        jnz L_431fbd
        mov dword ptr [esi + 0xf8], 0x1
        jmp L_431fbd
    L_432f43:
        cmp edi, 0x1
        jnz L_432f8f
        mov edx, dword ptr [esi + 0x58]
        mov ebx, dword ptr [esi + 0x5c]
        or edx, 0x10
        or ebx, 0x2028
        mov dword ptr [esi + 0x58], edx
        push esi
        mov dword ptr [esi + 0x5c], ebx
        mov dword ptr [esi + 0x60], 0x8
        mov dword ptr [esi + 0x64], edi
        call dispatch_22b_clear_dc_434c90
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x1c], eax
        add esp, 0x4
        fild qword ptr [esp + 0x18]
        fstp dword ptr [esi + 0x140]
        jmp L_431fbd
    L_432f8f:
        mov eax, dword ptr [esi + 0x5c]
        mov dword ptr [esi + 0x140], 0x0
        and eax, 0xffffdfd7
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432fa9:
        mov eax, dword ptr [esi + 0x5c]
        cmp edi, 0x1
        jnz L_432fbc
        or ah, 0x40
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432fbc:
        and ah, 0xbf
        mov dword ptr [esi + 0x5c], eax
        jmp L_431fbd
    L_432fc7:
        mov ecx, dword ptr [esp + 0x70]
        add ecx, 0x44
        push ecx
        push esi
        call dispatch_14_dir_43e110
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x431da0, bug_message_431da0, "8b 44 24 04 83 ec 50 8b 48 2c");
