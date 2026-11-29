// Nachbauten aus dem Adressbereich 0x430000 bis 0x43ffff, Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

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
void* as_ptr(int v) { return reinterpret_cast<void*>(static_cast<intptr_t>(v)); }
}  // namespace

// Ambush-Zone: setzt Bit 4 in +0xc, sobald alle Einträge ab +0x1dc (Anzahl +0x2c) Bit 1 haben; fehlt einer und +0x24 > Schwelle, wird geloggt.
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

// Vektor aus dem Objekt +0xc4 (ab +0x54) nach +0x9c kopieren, +0xac an +0x84 des Objekts +0xc4 und Bit 4 in +0x58 löschen.
// FUNCTION: STTA 0x434960
void* __cdecl copy_vec_434960(void* obj) {
    void* o = at<void*>(obj, 0x2c);
    void* src = at<uint8_t*>(at<void*>(o, 0xc4), 0x54);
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

// 1, wenn eines der Objekte der Zeigerliste (+0xf0, Anzahl +0xf4) des Objekts bei +0x2c weder Bits aus other+0x18 in +0x14,
// noch Bits 0xc8 oder 0x4000 in +0x18 trägt.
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
        input_dispatch(at<int>(n, 0xcc), 0x23f, as_ptr(arg), at<uint8_t*>(at<void*>(o, 0xc4), 0x54)));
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

// Wert val in die Liste ab +0x48 (Anzahl +0x98, höchstens 20) aufnehmen, wenn noch nicht enthalten. Ergebnis das Objekt, 0 bei voll oder val 0.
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

// Klasse nach Kennung +0x1c: 2 für 0x14, 1 für 0x10, 0x11, 0x13, 0x17, 0x18, 0x1a, sonst 0 (nur bei Bit 0x20000 in +0x18).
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
