// Nachbauten aus dem Adressbereich 0x430000 bis 0x43ffff (Paket w15_1, Welle 15), Beleg ghidra/dump.py <adresse>.
// Bewegungs- und Zielzustände der Einheiten-KI (Zustand +0xf8, Ziel +0x60/+0x64, Richtung +0x9c..+0xa4).
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
float* fptr(void* p, int offset) {
    return &at<float>(p, offset);
}
void* bytes(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
int ptr_to_int(const void* p) {
    return static_cast<int>(reinterpret_cast<uintptr_t>(p));
}
void* as_ptr(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(static_cast<uint32_t>(v)));
}

auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const approach_step_430800 = re::orig<int __cdecl(void*, void*)>(0x430800);
auto* const approach_params_4308a0 = re::orig<int __cdecl(void*)>(0x4308a0);
auto* const set_defaults_4309b0 = re::orig<void* __cdecl(void*)>(0x4309b0);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const timer_delete = re::orig<int __cdecl(void*)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, uint32_t, void*, int)>(0x538140);
auto* const heap_alloc = re::orig<void* __cdecl(int heap, int size)>(0x532310);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const fpu_cos = re::orig<double __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<double __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const fld_arg_jump_54e1c0_53c580 = re::orig<double __cdecl(float)>(0x53c580);  // ST0 rein/raus über 0x54e1c0
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, void*, void*, void*, void*, void*, int*, int)>(0x49fc60);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, const void*)>(0x488dc0);
auto* const random_point_in_rect_4a5930 = re::orig<int __cdecl(void*, float*)>(0x4a5930);
auto* const spray_random_dir_4a6600 =
    re::orig<int __cdecl(const float*, const float*, float, float, int, int, void*, float*)>(0x4a6600);
auto* const grid_visit_cells_4a6e40 = re::orig<int __cdecl(void* cb, void* ctx, int grid, void* a4, const void* pos,
                                                           float radius, uint32_t want, uint32_t skip)>(0x4a6e40);
auto* const object_sample_rgb_4970c0 = re::orig<int __cdecl(void*)>(0x4970c0);
auto* const rotation_quat_update_431170 = re::orig<void __cdecl(void*, void*, int)>(0x431170);
auto* const submit_tri_prim_4312b0 = re::orig<int __cdecl(void*, void*, void*, void*, void*)>(0x4312b0);
auto* const list_init_439190 = re::orig<int __cdecl(void*)>(0x439190);
auto* const list_delete_wrapped_4392a0 = re::orig<int __cdecl(void*)>(0x4392a0);
auto* const list_update_unset_4392d0 = re::orig<int __cdecl(void*, int(__cdecl*)(int))>(0x4392d0);
auto* const list_delete_by_field_c_4393c0 = re::orig<int __cdecl(void*, int)>(0x4393c0);
auto* const field_dc_get_434d20 = re::orig<int __cdecl(void*)>(0x434d20);
auto* const dispatch_22b_clear_dc_434c90 = re::orig<int __cdecl(void*)>(0x434c90);
auto* const replace_id_434cd0 = re::orig<int __cdecl(void*, int)>(0x434cd0);
auto* const dispatch_by_10c_434d30 = re::orig<int __cdecl(void*, void*)>(0x434d30);
auto* const nearest_by_class_prio_435a30 = re::orig<int __cdecl(void*, void*, void*)>(0x435a30);
auto* const nearest_by_class_435af0 = re::orig<int __cdecl(void*, void*, void*)>(0x435af0);
auto* const count_bucket_4364e0 = re::orig<int* __cdecl(void*, float, int*, float, int, float*)>(0x4364e0);
auto* const target_pick_loop_437a00 = re::orig<void __cdecl(void*)>(0x437a00);
auto* const input_dispatch_23f_43d500 = re::orig<int __cdecl(void*, int)>(0x43d500);
auto* const dc_target_validate_43d6b0 = re::orig<void* __cdecl(void*, int)>(0x43d6b0);
auto* const candidate_valid_43e5d0 = re::orig<int __cdecl(void*, void*, int)>(0x43e5d0);
auto* const fn_43e730 = re::orig<int __cdecl(void*, const void*)>(0x43e730);
auto* const target_stop_43e890 = re::orig<void __cdecl(void*)>(0x43e890);
auto* const send_316_to_entries_43e950 = re::orig<unsigned __cdecl(void*)>(0x43e950);
auto* const offer_target_clear_43ea10 = re::orig<int __cdecl(void*)>(0x43ea10);
auto* const targets_start_43f070 = re::orig<uint32_t __cdecl(void*, int)>(0x43f070);
auto* const targets_notify_43f190 = re::orig<int __cdecl(void*, void*)>(0x43f190);
auto* const table_index_48_43f910 = re::orig<int __cdecl(void*, int)>(0x43f910);

void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
int& g_main_heap = re::global<int>(0x869d3c);
const float& x7_const_55c308 = re::global<const float>(0x55c308);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c320 = re::global<const float>(0x55c320);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c340 = re::global<const float>(0x55c340);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& const_55c34c = re::global<const float>(0x55c34c);
const float& g_float_55c358 = re::global<const float>(0x55c358);
const float& g_const_55c388 = re::global<const float>(0x55c388);
const float& g_float_55c3bc = re::global<const float>(0x55c3bc);
const float& g_float_55c424 = re::global<const float>(0x55c424);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& g_float_55c4a0 = re::global<const float>(0x55c4a0);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c4e4 = re::global<const float>(0x55c4e4);
const float& g_float_55c510 = re::global<const float>(0x55c510);
const float& const_55c514 = re::global<const float>(0x55c514);
const float& g_float_55c548 = re::global<const float>(0x55c548);

// p+off..off+8 = t+toff..toff+8 minus Position (+0x20..+0x28) des Objekts p+0x2c.
void delta_from_obj(void* p, int off, void* t, int toff) {
    void* o = at<void*>(p, 0x2c);
    at<float>(p, off) = at<float>(t, toff) - at<float>(o, 0x20);
    at<float>(p, off + 4) = at<float>(t, toff + 4) - at<float>(o, 0x24);
    at<float>(p, off + 8) = at<float>(t, toff + 8) - at<float>(o, 0x28);
}

// Suchradius der Rasterabfrage: Tabelle aus Antwort 0x122 (+0xa0), Eintrag Typ (+0x1c des Objekts) * 0x9c + 0x48, mal
// +0x13c.
float search_radius(void* p, void* o) {
    void* tbl = at<void*>(send_122_49ab00(), 0xa0);
    return at<float>(tbl, at<int>(o, 0x1c) * 0x9c + 0x48) * at<float>(p, 0x13c);
}

// x87-Teil der Richtungsberechnung: Winkel a -> (-sin a, cos a, 0). Die verworfenen fpu_cos/fpu_sin-Aufrufe wie im
// Original.
void heading_from_angle(float a, float* dir) {
    fpu_cos(a);
    dir[0] = static_cast<float>(-fpu_sin(a));
    fpu_sin(a);
    dir[1] = static_cast<float>(fpu_cos(a));
    dir[2] = 0.0f;
}
}  // namespace

// Bewegungsart +0xbc einrichten: +0xb4 = 10.0, Bits 0x0f00 (und außer bei Art 2 auch 0x38) in *p löschen, dann je Art
// Geschwindigkeiten +0xa4/+0xac/+0xb0 und +0x50/+0x54 setzen; Art 2 übernimmt Position des Objekts aus Antwort 0x11a
// (+0x8c), Art 7 und 8 rufen 0x4308a0 bzw. 0x4309b0. Rückgabe: EAX des Originals.
// FUNCTION: STTA 0x4309e0
int __cdecl fn_4309e0(void* p) {
    uint32_t f = at<uint32_t>(p, 0) & 0xfffff0ffu;
    const uint32_t mode = at<uint32_t>(p, 0xbc);
    at<uint32_t>(p, 0xb4) = 0x41200000;  // 10.0f
    at<uint32_t>(p, 0) = f;
    if (mode != 2) {
        f &= 0xffffffc7u;
        at<uint32_t>(p, 0) = f;
    }
    switch (mode) {
        case 0:
            at<int>(p, 0xa4) = 0;
            at<uint32_t>(p, 0xac) = 0x3f99999a;
            at<uint32_t>(p, 0xb0) = 0x3f99999a;
            return 0x3f99999a;
        case 2: {
            void* e = send_11a_49ad60(at<int>(p, 0x8c));
            if (!e) return 0;
            at<int>(p, 0x90) = at<int>(e, 0x20);
            at<int>(p, 0x94) = at<int>(e, 0x24);
            at<int>(p, 0xa4) = 0;
            at<int>(p, 0x98) = at<int>(e, 0x28);
            at<float>(p, 0x98) = at<float>(p, 0x98) + g_float_55c358;
            return approach_step_430800(p, e);
        }
        case 3:
            at<uint32_t>(p, 0xa4) = 0x3f800000;
            at<uint32_t>(p, 0xac) = 0x3f99999a;
            at<uint32_t>(p, 0xb0) = 0x3f99999a;
            at<int>(p, 0x50) = 0;
            return 0x3f99999a;
        case 4:
            at<uint32_t>(p, 0) |= 0x100;
            at<uint32_t>(p, 0xac) = 0x3f99999a;
            at<uint32_t>(p, 0xb0) = 0x3f99999a;
            at<int>(p, 0xa4) = 0;
            at<int>(p, 0x50) = 0;
            return 0x3f99999a;
        case 5:
        case 6:
            at<uint32_t>(p, 0xac) = 0x3f99999a;
            at<uint32_t>(p, 0xb0) = 0x3f99999a;
            at<int>(p, 0xa4) = 0;
            at<int>(p, 0x50) = 0;
            at<uint32_t>(p, 0x54) = mode == 5 ? 0xbe99999au : 0x3e99999au;
            return 0x3f99999a;
        case 7:
            return approach_params_4308a0(p);
        case 8:
            return ptr_to_int(set_defaults_4309b0(p));
        default:
            return static_cast<int>(f);
    }
}
RE_HOOK(0x4309e0, fn_4309e0, "56 8b 74 24 08 57 8b 3e");

// Nachrichtenbehandlung eines Objekts mit Knotenliste (Daten +0x2c -> +8: Liste +0, Freiliste +8, Knoten +0x10,
// Zeitgeber +0x14). 1: anlegen, 2: abbauen, 8: alle Knoten über 0x431170, 0x10: alle Knoten über 0x4312b0 zeichnen,
// 0x1c13: Knoten (0xa8 Byte) aus der Freiliste oder dem Heap holen und zurückgeben, 0x1c14: Knoten in die Freiliste.
// Sonst und danach 0x538140.
// FUNCTION: STTA 0x430f90
int __cdecl msg_handler_node_pool_430f90(void* obj, int a2, uint32_t msg, void* a4, int a5) {
    void* d = at<void*>(at<void*>(obj, 0x2c), 8);
    switch (msg) {
        case 1:
            list_init(d);
            list_init(bytes(d, 8));
            {
                const int list = global_5b7f1c_get();
                at<void*>(d, 0x10) = node_acquire_491fa0(list, ptr_to_int(obj), nullptr, 1, 1);
            }
            at<int>(d, 0x14) = timer_add_537610(obj, 1, 0, 1);
            break;
        case 2:
            timer_delete(at<void*>(d, 0x14));
            if (at<void*>(d, 0x10)) {
                node_release_492030(at<void*>(d, 0x10));
                at<int>(d, 0x10) = 0;
            }
            for (void* n = list_first(d); n; n = list_first(d)) input_dispatch(ptr_to_int(obj), 0x1c14, n, nullptr);
            list_free_all(bytes(d, 8));
            break;
        case 8:
            for (void* n = list_first(d); n; n = list_next(d, n)) rotation_quat_update_431170(d, n, ptr_to_int(obj));
            break;
        case 0x10:
            if (a4) {
                void* b = at<void*>(at<void*>(at<void*>(a4, 8), 0x10), 0x50);
                void* dev = at<void*>(at<void*>(b, 0x74), 8);
                for (void* n = list_first(d); n; n = list_next(d, n)) submit_tri_prim_4312b0(d, a4, b, dev, n);
            }
            break;
        case 0x1c13: {
            void* n = list_take_first(bytes(d, 8));
            if (!n) {
                n = heap_alloc(g_main_heap, 0xa8);
                if (!n) return 0;
            }
            list_push_back(d, n);
            return ptr_to_int(n);
        }
        case 0x1c14:
            if (a4) {
                list_remove(a4);
                list_push_front(bytes(d, 8), a4);
            }
            break;
        default:
            break;
    }
    return message_on_2_release_notify_538140(obj, a2, msg, a4, a5);
}
RE_HOOK(0x430f90, msg_handler_node_pool_430f90, "53 8b 5c 24 08 55 8b 6c 24 14");

// Ringe um den Mittelpunkt +0x10 mit Radius +0x1c abtasten: je 15 Winkel (i * 0x55c510 + Startwinkel, Startwinkel ab
// 2pi/15 je Ring mal 0x55c424), bis zu 4 Ringe; Strahltest 0x49fc60 vom Mittelpunkt, Endpunkte ohne Treffer nach +0x74
// (Zähler +0x30), mit Treffer nach +0x128 (Zähler +0x34), je höchstens 15. +0x28 = kleinerer Zähler. Rückgabe: Zähler
// +0x30 (EAX).
// FUNCTION: STTA 0x431940
uint32_t __cdecl ring_probe_431940(void* p) {
    int i = 0;
    int ring = 0;
    float start = std::bit_cast<float>(0x3ed67750u);
    int hit = 0;  // im Original nicht vorbelegt, wird von 0x49fc60 geschrieben
    while (at<uint32_t>(p, 0x30) < 15 && at<uint32_t>(p, 0x34) < 15 && ring < 4) {
        const float a = static_cast<float>(i) * g_float_55c510 + start;
        float dir[3];
        heading_from_angle(a, dir);
        const float r = at<float>(p, 0x1c);
        float pt[3];
        pt[0] = r * dir[0] + at<float>(p, 0x10);
        pt[1] = r * dir[1] + at<float>(p, 0x14);
        pt[2] = r * dir[2] + at<float>(p, 0x18);
        int out[3];
        uint8_t extra[12];
        fn_49fc60(g_node_5d20fc, at<int>(p, 8), 0x3f800000, 5, fptr(p, 0x10), pt, dir, out, extra, &hit, 3);
        const int cnt_off = hit == 0 ? 0x30 : 0x34;
        const int arr_off = hit == 0 ? 0x74 : 0x128;
        const uint32_t n = at<uint32_t>(p, cnt_off);
        if (n < 15) {
            int* q = &at<int>(p, arr_off + static_cast<int>(n) * 12);
            q[0] = out[0];
            q[1] = out[1];
            q[2] = out[2];
            at<uint32_t>(p, cnt_off) = at<uint32_t>(p, cnt_off) + 1;
        }
        ++i;
        if (i >= 15) {
            start = start * g_float_55c424;
            i = 0;
            ++ring;
        }
    }
    const uint32_t a = at<uint32_t>(p, 0x30);
    const uint32_t b = at<uint32_t>(p, 0x34);
    at<uint32_t>(p, 0x28) = a < b ? a : b;
    return a;
}
RE_HOOK(0x431940, ring_probe_431940, "83 ec 3c 53 55 56 8b 74 24 4c");

// Zustand eines KI-Objekts vollständig zurücksetzen (Felder in Originalreihenfolge), +0xc8 kurz rand % 15, Liste
// 0x439190, Aktualisierung 0x4392d0 mit 0x43d030, Bereich 0x488dc0 nach +0x34, Nachricht 0x13, Zeitgeber 200 ms nach
// +0xc4, 0x4970c0. Rückgabe: EAX von 0x4970c0.
// FUNCTION: STTA 0x433750
int __cdecl state_reset_433750(void* p, int a2, int timer_owner) {
    at<int>(p, 0x100) = a2;
    at<int>(p, 0x118) = 0;
    at<int>(p, 0x114) = 0;
    at<int>(p, 0x11c) = 0;
    at<int>(p, 0x78) = 0;
    at<int>(p, 0x7c) = 0;
    at<int>(p, 0x80) = 0;
    at<int>(p, 0x84) = 0;
    at<int>(p, 0x88) = 0;
    at<int>(p, 0xb4) = 0;
    at<int>(p, 0x34) = 0;
    at<int>(p, 0x120) = 0;
    at<int>(p, 0x124) = 0;
    at<int>(p, 0x3c) = 0;
    at<int>(p, 0x40) = 0;
    at<int>(p, 0x44) = 0;
    at<uint32_t>(p, 0x48) = 0x5bb1a2bc;
    at<int>(p, 0x4c) = 0;
    at<int>(p, 0x50) = 0;
    at<int>(p, 0x54) = 1;
    at<int>(p, 0x58) = 0;
    at<int>(p, 0x5c) = 0;
    at<int>(p, 0xb8) = 0;
    at<uint32_t>(p, 0xbc) = 0x43610000;  // 225.0f
    at<int>(at<void*>(p, 0x2c), 0x3c) = 0x1000008;
    at<int>(p, 0x9c) = 0;
    at<uint32_t>(p, 0xa0) = 0x3f800000;
    at<int>(p, 0xa4) = 0;
    at<int>(p, 0x6c) = 0;
    at<int>(p, 0x70) = 0;
    at<int>(p, 0x74) = 0;
    at<int>(p, 0x8c) = 0;
    const int rnd = crt_rand_54e0bf();
    at<int>(p, 0xdc) = 0;
    at<int>(p, 0xe0) = 0;
    at<int>(p, 0xf8) = 1;
    at<int>(p, 0xc8) = rnd % 15;
    at<int>(p, 0xe8) = 0;
    at<int>(p, 0xe4) = 0;
    list_init_439190(p);
    const int v18 = at<int>(p, 0x18);
    at<int>(p, 0x14) = v18;
    at<int>(at<void*>(p, 0x2c), 0xfc) = v18;
    at<int>(p, 0x38) = 0x2d;
    list_update_unset_4392d0(p, reinterpret_cast<int(__cdecl*)(int)>(0x43d030));
    at<void*>(p, 0x34) = find_entry_containing_point_488dc0(g_node_5d20fc, fptr(at<void*>(p, 0x2c), 0x20));
    at<int>(p, 0x30) = 0;
    at<uint32_t>(p, 0xd8) = 0x3f800000;
    at<int>(p, 0xfc) = 0;
    at<int>(p, 0x104) = 0;
    at<int>(p, 0x108) = 0;
    at<int>(p, 0x10c) = 0;
    at<int>(p, 0x110) = 0;
    at<int>(p, 0x20) = 0;
    at<int>(p, 0x24) = 0;
    at<uint32_t>(p, 0x28) = 0x3f800000;
    at<uint32_t>(at<void*>(p, 0x2c), 0x88) = 0x41700000;  // 15.0f
    at<int>(p, 0x128) = 0;
    at<int>(p, 0x12c) = 0;
    at<uint32_t>(at<void*>(p, 0x1c), 0x128) = 0x437f0000;  // 255.0f
    at<uint32_t>(at<void*>(p, 0x1c), 0x12c) = 0x437f0000;
    at<uint32_t>(at<void*>(p, 0x1c), 0x130) = 0x437f0000;
    at<uint32_t>(at<void*>(p, 0x1c), 0x134) = 0x437f0000;
    at<uint32_t>(p, 0x130) = 0x42c80000;  // 100.0f
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
    void* o = at<void*>(p, 0x2c);
    input_dispatch(at<int>(o, 0xc8), 0x13, bytes(o, 0x20), nullptr);
    at<int>(p, 0x134) = 0;
    at<int>(p, 0x138) = 0;
    at<uint32_t>(p, 0x13c) = 0x3f800000;
    at<void*>(p, 0xc4) = timer_ms_add_e0_537530(timer_owner, 200, nullptr, 1);
    at<int>(p, 0xc8) = 0;
    at<int>(p, 0x144) = 0;
    const int r = object_sample_rgb_4970c0(at<void*>(p, 0x1c));
    at<int>(p, 0x148) = 0;
    at<int>(p, 0x14c) = 0;
    at<int>(p, 0x150) = 0;
    at<int>(p, 0x140) = 0;
    return r;
}
RE_HOOK(0x433750, state_reset_433750, "8b 44 24 08 53 55 56 8b 74 24 10");

// Zweitziel ctx[1] aus der Rasterabfrage von 0x435830: ohne Zweitziel 0x434d30. Sonst (ohne Bit 0x10000) waagrechte
// Richtung zum Ziel normieren (+0x9c..+0xa4, Bit 4); länger als 0x55c3bc: Punkt über 0x4a6600 vom Ziel entgegen dieser
// Richtung (15.0/1.0) nach +0xec und anlaufen, sonst stoppen und zufällig Bit 0x2000000. +0x60/+0x64 = 1. Rückgabe: EAX
// des Originals.
// FUNCTION: STTA 0x434d60
int __cdecl spray_from_target_434d60(void* p, int* ctx, void* node) {
    if (ctx[1] == 0) return dispatch_by_10c_434d30(p, node);
    if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
        void* o = at<void*>(p, 0x2c);
        at<float>(p, 0x9c) = at<float>(as_ptr(ctx[1]), 0x20) - at<float>(o, 0x20);
        const float dy = at<float>(as_ptr(ctx[1]), 0x24) - at<float>(o, 0x24);
        at<int>(p, 0xa4) = 0;
        at<float>(p, 0xa0) = dy;
        const double len = vec3_normalize_53ca50(fptr(p, 0x9c));
        at<uint32_t>(p, 0x58) |= 4;
        if (len > static_cast<double>(g_float_55c3bc)) {
            float nd[3];
            nd[0] = -at<float>(p, 0x9c);
            nd[1] = -at<float>(p, 0xa0);
            nd[2] = -at<float>(p, 0xa4);
            const int k = input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x21, nullptr, nullptr);
            void* area = find_entry_containing_point_488dc0(g_node_5d20fc, fptr(as_ptr(ctx[1]), 0x20));
            void* o2 = at<void*>(p, 0x2c);
            float pos[3];
            pos[0] = at<float>(o2, 0x20);
            pos[1] = at<float>(o2, 0x24);
            pos[2] = at<float>(o2, 0x28);
            spray_random_dir_4a6600(fptr(as_ptr(ctx[1]), 0x20), nd, 15.0f, 1.0f, k, at<int>(o2, 0xa4), area, pos);
            at<float>(p, 0xec) = pos[0];
            at<float>(p, 0xf0) = pos[1];
            at<float>(p, 0xf4) = pos[2];
            fn_43e730(p, bytes(p, 0xec));
            at<int>(p, 0x60) = 1;
            at<int>(p, 0x64) = 1;
            return 1;
        }
        target_stop_43e890(p);
        const float r = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac;
        if (frame_seconds_avg() * g_const_55c388 > r) at<uint32_t>(p, 0x58) |= 0x2000000;
    }
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
    return 1;
}
RE_HOOK(0x434d60, spray_from_target_434d60, "83 ec 18 53 56 57 8b 7c 24 2c");

// Ziel per Rasterabfrage suchen (Modus 0: 0x435af0, 1: 0x435a30; Modus 1 erzwungen, wenn +0xfc gesetzt). Gefunden:
// Kennung übernehmen (0x434cd0), bei Wechsel Bit 0x2000000, Zielposition nach +0x3c..+0x44, Nachricht 0x22a an das neue
// und 0x22b an das alte Ziel. Nichts gefunden: 0x434c90 und 0x434d60 mit dem Zweitziel. Abbruch bei Bit 8 in +0x5c.
// FUNCTION: STTA 0x435830
void __cdecl fn_435830(void* p, int, int mode, void* node) {
    if (at<uint32_t>(p, 0x5c) & 8) return;
    int m = 1;
    if (at<int>(p, 0xfc) == 0) m = mode;
    at<uint32_t>(p, 0x5c) |= 0x100;
    int ctx[7];
    ctx[2] = 0x5bb1a2bc;
    ctx[3] = 0x5bb1a2bc;
    ctx[4] = 99999;
    ctx[0] = 0;
    ctx[1] = 0;
    ctx[5] = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
    ctx[6] = ptr_to_int(p);
    const int old = field_dc_get_434d20(p);
    dispatch_22b_clear_dc_434c90(p);
    if (m == 0 || m == 1) {
        void* o = at<void*>(p, 0x2c);
        const float radius = search_radius(p, o);
        const int grid = global_5b7ff4_get();
        void* cb = m == 0 ? reinterpret_cast<void*>(nearest_by_class_435af0)
                          : reinterpret_cast<void*>(nearest_by_class_prio_435a30);
        grid_visit_cells_4a6e40(cb, ctx, grid, o, fptr(o, 0x20), radius, 0x400000, 0x10040c8);
    }
    if (ctx[0] == 0) {
        dispatch_22b_clear_dc_434c90(p);
        spray_from_target_434d60(p, ctx, node);
        return;
    }
    void* best = as_ptr(ctx[0]);
    replace_id_434cd0(p, at<int>(best, 0x10));
    if (field_dc_get_434d20(p) != at<int>(p, 0xe0)) {
        at<uint32_t>(p, 0x58) |= 0x2000000;
        at<int>(p, 0xe0) = field_dc_get_434d20(p);
    }
    at<int>(p, 0x50) = 0;
    at<int>(p, 0x4c) = field_dc_get_434d20(p);
    best = as_ptr(ctx[0]);
    at<int>(p, 0x48) = 0;
    at<int>(p, 0x3c) = at<int>(best, 0x20);
    at<int>(p, 0x40) = at<int>(best, 0x24);
    at<int>(p, 0x44) = at<int>(best, 0x28);
    input_dispatch(at<int>(best, 0xcc), 0x22a, nullptr, nullptr);
    if (old) {
        void* e = send_11a_49ad60(old);
        if (e) input_dispatch(at<int>(e, 0xcc), 0x22b, nullptr, nullptr);
    }
}
RE_HOOK(0x435830, fn_435830, "83 ec 1c 53 55 56 8b 74 24 2c");

// Richtung zum Objekt t normiert. Zustand 1: Richtung setzen, ohne Ziel 4 und ohne Treffer (0x43d500) zu t+0x20 laufen
// (Ziel 2), sonst Ziel 4 und stoppen. Zustand 2/3: Ziel 0x11/0x10 mit dieser Richtung.
// FUNCTION: STTA 0x435cc0
void __cdecl face_entity_435cc0(void* p, void* t) {
    void* o = at<void*>(p, 0x2c);
    float v[3];
    v[0] = at<float>(t, 0x20) - at<float>(o, 0x20);
    v[1] = at<float>(t, 0x24) - at<float>(o, 0x24);
    v[2] = at<float>(t, 0x28) - at<float>(o, 0x28);
    vec3_normalize_53ca50(v);
    const int s = at<int>(p, 0xf8);
    if (s == 1) {
        at<float>(p, 0x9c) = v[0];
        at<float>(p, 0xa0) = v[1];
        at<float>(p, 0xa4) = v[2];
        at<uint32_t>(p, 0x58) |= 4;
        if (at<int>(p, 0x60) != 4 && input_dispatch_23f_43d500(p, ptr_to_int(t)) != 1) {
            fn_43e730(p, fptr(t, 0x20));
            at<int>(p, 0x60) = 2;
            at<int>(p, 0x64) = 1;
            return;
        }
        at<int>(p, 0x60) = 4;
        at<int>(p, 0x64) = 1;
        target_stop_43e890(p);
        return;
    }
    if (s != 2 && s != 3) return;
    at<int>(p, 0x60) = s == 2 ? 0x11 : 0x10;
    at<int>(p, 0x64) = 1;
    at<float>(p, 0x9c) = v[0];
    at<float>(p, 0xa0) = v[1];
    at<float>(p, 0xa4) = v[2];
    at<uint32_t>(p, 0x58) |= 4;
}
RE_HOOK(0x435cc0, face_entity_435cc0, "83 ec 0c 53 55 56 8b 74 24 1c");

// Stufen +0xf8 (1 bis 5): 1 bis auf Reichweite (+0xc4->+0x10 + t+0xa4 + 0x55c320) an t heranlaufen, sonst weiter zu 2;
// 2/3 stoppen mit Ziel 0x14/4 und Bit 0x2000; 4 Zufallspunkt vor dem Objekt (Bereich 0x488dc0 oder 0x4a5930) anlaufen
// und Bit 0x400, beim nächsten Mal Bit löschen und weiter, ohne Punkt zurück auf 1 und Knotenliste 8 löschen; 5 stoppen
// (0x14).
// FUNCTION: STTA 0x435e00
void __cdecl approach_or_wander_435e00(void* p, void* t) {
    for (;;) {
        switch (at<int>(p, 0xf8)) {
            case 1: {
                void* o = at<void*>(p, 0x2c);
                const float r = at<float>(at<void*>(o, 0xc4), 0x10) + at<float>(t, 0xa4) + g_float_55c320;
                const double d = vec3_dist_sq_53c960(fptr(o, 0x20), fptr(t, 0x20));
                const float rr = r * r;
                if (!(rr > d)) {
                    delta_from_obj(p, 0x9c, t, 0x20);
                    at<uint32_t>(p, 0x58) |= 4;
                    fn_43e730(p, fptr(t, 0x20));
                    at<int>(p, 0x60) = 2;
                    at<int>(p, 0x64) = 1;
                    return;
                }
                at<int>(p, 0xf8) = at<int>(p, 0xf8) + 1;
                break;
            }
            case 2:
                target_stop_43e890(p);
                at<int>(p, 0x60) = 0x14;
                at<uint32_t>(p, 0x58) = (at<uint32_t>(p, 0x58) & 0xfffffffbu) | 0x2000;
                return;
            case 3:
                target_stop_43e890(p);
                at<int>(p, 0x60) = 4;
                at<uint32_t>(p, 0x58) = (at<uint32_t>(p, 0x58) & 0xfffffffbu) | 0x2000;
                return;
            case 4: {
                const uint32_t f = at<uint32_t>(p, 0x58);
                if (f & 0x10000) return;
                if (f & 0x400) {
                    at<uint32_t>(p, 0x58) = f & 0xfffffbffu;
                    at<int>(p, 0xf8) = at<int>(p, 0xf8) + 1;
                    return;
                }
                const int rnd = crt_rand_54e0bf();
                void* o = at<void*>(p, 0x2c);
                void* q = at<void*>(o, 0xc4);
                const float s = static_cast<float>(rnd) * g_float_55c4ac * g_float_55c4e4 + g_float_55c344;
                float pt[3];
                pt[0] = s * at<float>(q, 0x54) + at<float>(o, 0x20);
                pt[1] = s * at<float>(q, 0x58) + at<float>(o, 0x24);
                pt[2] = s * at<float>(q, 0x5c) + at<float>(o, 0x28);
                bool ok = find_entry_containing_point_488dc0(g_node_5d20fc, pt) != nullptr;
                if (!ok) {
                    void* area = find_entry_containing_point_488dc0(g_node_5d20fc, fptr(at<void*>(p, 0x2c), 0x20));
                    ok = area && random_point_in_rect_4a5930(area, pt) != 0;
                }
                if (ok) {
                    fn_43e730(p, pt);
                    at<int>(p, 0x60) = 1;
                    at<int>(p, 0x64) = 1;
                    at<uint32_t>(p, 0x58) |= 0x400;
                    return;
                }
                at<int>(p, 0xf8) = 1;
                dispatch_22b_clear_dc_434c90(p);
                list_delete_by_field_c_4393c0(p, 8);
                return;
            }
            case 5:
                target_stop_43e890(p);
                at<uint32_t>(p, 0x58) &= 0xffffdffbu;
                at<int>(p, 0x60) = 0x14;
                return;
            default:
                return;
        }
    }
}
RE_HOOK(0x435e00, approach_or_wander_435e00, "83 ec 18 56 8b 74 24 20 57");

// Sprung/Satz nach vorn: Weite = Abstand (+0xc4: +0x28 zu +0x1c) * 0x55c4e4 entlang +0x54..+0x5c, Strahltest 0x49fc60
// nach +0xec, dann +0xc4: +0x48 = Weite * 0x55c308, +0x50 = 2.0, +0x44 = +0x90 * 0x55c4a0, Ziel 2/2, anlaufen. 0 ohne
// Bereich.
// FUNCTION: STTA 0x436080
int __cdecl leap_forward_436080(void* p) {
    void* area = find_entry_containing_point_488dc0(g_node_5d20fc, fptr(at<void*>(p, 0x2c), 0x20));
    if (!area) return 0;
    void* q = at<void*>(at<void*>(p, 0x2c), 0xc4);
    const float d = static_cast<float>(vec3_dist_sq_53c960(fptr(q, 0x28), fptr(q, 0x1c)));
    const float len = static_cast<float>(sqrt_guarded_53c9f0(d)) * g_float_55c4e4;
    const int k = input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x21, nullptr, nullptr);
    void* o = at<void*>(p, 0x2c);
    float dir[3];
    dir[0] = len * at<float>(at<void*>(o, 0xc4), 0x54);
    dir[1] = len * at<float>(at<void*>(o, 0xc4), 0x58);
    dir[2] = len * at<float>(at<void*>(o, 0xc4), 0x5c);
    float pt[3];
    pt[0] = dir[0] + at<float>(o, 0x20);
    pt[1] = dir[1] + at<float>(o, 0x24);
    pt[2] = dir[2] + at<float>(o, 0x28);
    uint8_t extra[12];
    int hit = 0;
    fn_49fc60(g_node_5d20fc, ptr_to_int(area), at<int>(o, 0xa4), k, fptr(o, 0x20), pt, dir, bytes(p, 0xec), extra, &hit,
              3);
    at<float>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x48) = len * x7_const_55c308;
    at<uint32_t>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x50) = 0x40000000;  // 2.0f
    o = at<void*>(p, 0x2c);
    at<float>(at<void*>(o, 0xc4), 0x44) = at<float>(o, 0x90) * g_float_55c4a0;
    at<int>(p, 0x60) = 2;
    at<int>(p, 0x64) = 2;
    fn_43e730(p, bytes(p, 0xec));
    return 1;
}
RE_HOOK(0x436080, leap_forward_436080, "83 ec 28 8b 0d fc 20 5d 00");

// Alle Ziele des Objekts (+0xf0/+0xf4), die 0x43e5d0 annimmt, einordnen: Abstand, Winkel zur Blickrichtung (+0xc4
// +0x54.., über 0x54e1c0, hinter der Seitenachse +0x6c.. gespiegelt um 0x55c47c), Zählung über 0x4364e0 in a (Treffer
// 0x43d500) oder b.
// FUNCTION: STTA 0x436590
void __cdecl fn_436590(void* p, int* a, int* b, void*) {
    float best = std::bit_cast<float>(0x5bb1a2bcu);
    for (int k = 0; k < 5; ++k) a[k] = 0;
    for (int k = 0; k < 5; ++k) b[k] = 0;
    void* o = at<void*>(p, 0x2c);
    uint32_t i = 0;
    if (at<uint32_t>(o, 0xf4) == 0) return;
    do {
        void* c = at<void**>(o, 0xf0)[i];
        if (candidate_valid_43e5d0(p, c, 1)) {
            void* o1 = at<void*>(p, 0x2c);
            void* q = at<void*>(o1, 0xc4);
            const float dx = at<float>(c, 0x20) - at<float>(o1, 0x20);
            const float dy = at<float>(c, 0x24) - at<float>(o1, 0x24);
            const float dz = at<float>(c, 0x28) - at<float>(o1, 0x28);
            const float hx = at<float>(q, 0x54);
            const float hy = at<float>(q, 0x58);
            const float hz = at<float>(q, 0x5c);
            const float len = static_cast<float>(sqrt_guarded_53c9f0(dz * dz + dy * dy + dx * dx));
            float ang = static_cast<float>(fld_arg_jump_54e1c0_53c580((hz * dz + hy * dy + hx * dx) / len));
            void* o2 = at<void*>(p, 0x2c);
            void* q2 = at<void*>(o2, 0xc4);
            const float side = (at<float>(c, 0x28) - at<float>(o2, 0x28)) * at<float>(q2, 0x74) +
                               (at<float>(c, 0x24) - at<float>(o2, 0x24)) * at<float>(q2, 0x70) +
                               (at<float>(c, 0x20) - at<float>(o2, 0x20)) * at<float>(q2, 0x6c);
            if (!(side >= g_volume_min)) ang = g_float_55c47c - ang;
            int* counts = input_dispatch_23f_43d500(p, ptr_to_int(c)) == 1 ? a : b;
            count_bucket_4364e0(p, ang, counts, len, at<int>(c, 0x10), &best);
        }
        o = at<void*>(p, 0x2c);
        ++i;
    } while (i < at<uint32_t>(o, 0xf4));
}
RE_HOOK(0x436590, fn_436590, "83 ec 2c 53 8b 5c 24 38");

// Hinterhalt-Angriff: ohne +0x108 Fehlermeldung und Knoten löschen. Ziel über 0x43d6b0 (sonst Suche 0x435830; weiter
// ohne Ziel: Bit 0x2000 löschen, Ziel 2/2). Richtung zum Ziel, bei Bit 0x2000 oder Treffer (0x43d500) Ziel 4/4 und
// stoppen, sonst zum Ziel laufen (2/2). Danach Nachricht 0x335 (0x1b).
// FUNCTION: STTA 0x436b20
void __cdecl ambush_attack_436b20(void* p, void* node) {
    if (at<int>(p, 0x108) == 0) {
        bt_message(reinterpret_cast<const char*>(0x563970));
        list_delete_wrapped_4392a0(node);
        return;
    }
    void* t = dc_target_validate_43d6b0(p, 1);
    if (!t) {
        const int id = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
        fn_435830(p, id, 0, node);
        t = dc_target_validate_43d6b0(p, 1);
        if (!t) {
            at<uint32_t>(p, 0x58) &= 0xffffdfffu;
            at<int>(p, 0x60) = 2;
            at<int>(p, 0x64) = 2;
            return;
        }
    }
    at<uint32_t>(p, 0x5c) &= 0xffffffefu;
    delta_from_obj(p, 0x9c, t, 0x20);
    const uint32_t f = at<uint32_t>(p, 0x58) | 4;
    at<uint32_t>(p, 0x58) = f;
    if (f & 0x2000) {
        at<int>(p, 0x60) = 4;
        at<int>(p, 0x64) = 4;
        target_stop_43e890(p);
    } else if (input_dispatch_23f_43d500(p, ptr_to_int(t)) == 1) {
        at<int>(p, 0x60) = 4;
        at<uint32_t>(p, 0x58) |= 0x2000;
        at<int>(p, 0x64) = 4;
        target_stop_43e890(p);
    } else {
        fn_43e730(p, fptr(t, 0x20));
        at<int>(p, 0x60) = 2;
        at<int>(p, 0x64) = 2;
    }
    input_dispatch(at<int>(at<void*>(p, 0x2c), 0xcc), 0x335, as_ptr(0x1b), nullptr);
}
RE_HOOK(0x436b20, ambush_attack_436b20, "56 8b 74 24 08 8b 86 08 01 00 00");

// Ohne Ziel (+0xdc) per Rasterabfrage 0x435af0 eines suchen. Zielobjekt (0x11a): Stufe 1 bis auf Reichweite
// (+0xc4->+0x10 + Ziel +0xa4 + 1.0) heranlaufen (Ziel 2/1), in Reichweite oder bei Bit 0x1000 in +0x5c weiter zu 2;
// Stufe 2 stoppen (Ziel 5).
// FUNCTION: STTA 0x436e90
void __cdecl seek_target_436e90(void* p) {
    if (field_dc_get_434d20(p) == 0) {
        int ctx[7] = {};  // ctx[1], ctx[3], ctx[4] im Original unbelegt; 0x435af0 liest davon nur ctx[3] für ctx[1]
        ctx[0] = 0;
        ctx[2] = 0x5bb1a2bc;
        ctx[5] = input_dispatch(global_5b7ec4_get(), 0x123, as_ptr(at<int>(at<void*>(p, 0x2c), 0x14)), nullptr);
        ctx[6] = ptr_to_int(p);
        void* o = at<void*>(p, 0x2c);
        const float radius = search_radius(p, o);
        const int grid = global_5b7ff4_get();
        grid_visit_cells_4a6e40(reinterpret_cast<void*>(nearest_by_class_435af0), ctx, grid, o, fptr(o, 0x20), radius,
                                0x400000, 0x10040c8);
        if (ctx[0])
            replace_id_434cd0(p, at<int>(as_ptr(ctx[0]), 0x10));
        else
            dispatch_22b_clear_dc_434c90(p);
    }
    void* t = send_11a_49ad60(field_dc_get_434d20(p));
    if (!t) return;
    const int s = at<int>(p, 0xf8);
    if (s == 1) {
        void* o = at<void*>(p, 0x2c);
        const float r = at<float>(at<void*>(o, 0xc4), 0x10) + at<float>(t, 0xa4) + g_float_one;
        const double d = vec3_dist_sq_53c960(fptr(o, 0x20), fptr(t, 0x20));
        const float rr = r * r;
        if (!(rr > d)) {
            delta_from_obj(p, 0x9c, t, 0x20);
            at<uint32_t>(p, 0x58) |= 4;
            fn_43e730(p, fptr(t, 0x20));
            at<int>(p, 0x60) = 2;
            at<int>(p, 0x64) = 1;
            if (!(at<uint32_t>(p, 0x5c) & 0x1000)) return;
        }
        at<int>(p, 0xf8) = at<int>(p, 0xf8) + 1;
    } else if (s == 2) {
        target_stop_43e890(p);
        at<int>(p, 0x60) = 5;
        at<uint32_t>(p, 0x58) = (at<uint32_t>(p, 0x58) & 0xfffffffbu) | 0x2000;
    }
}
RE_HOOK(0x436e90, seek_target_436e90, "83 ec 1c 53 56 8b 74 24 28");

// Patrouillenzone +0x10c: kleinste Geschwindigkeit (+0xc4 +0x44) der Mitglieder (+0x48.., Anzahl +0x98) übernehmen.
// Stufe 1: Index des Objekts in der Zone (0x43f910), Winkel daraus (gerade/ungerade), Punkt auf dem Kreis (Radius +0x34
// * 0x55c424) um +0x28 per Strahltest 0x49fc60 anlaufen, Richtung nach +0x9c. Stufe 2: zurück auf 1, ohne Bit 0x10000
// stoppen. Immer Ziel 1/1 und Bit 0x10000000 (außer bei ungültigem Index).
// FUNCTION: STTA 0x437130
void __cdecl fn_437130(void* p, void*) {
    float mn = at<float>(at<void*>(p, 0x2c), 0x90);
    void* t = at<void*>(p, 0x10c);
    for (int i = 0; i < at<int>(t, 0x98); ++i) {
        void* e = send_11a_49ad60(at<int>(t, 0x48 + i * 4));
        if (e) {
            void* q = at<void*>(e, 0xc4);
            if (q && !(at<float>(q, 0x44) >= mn)) mn = at<float>(q, 0x44);
        }
        t = at<void*>(p, 0x10c);
    }
    at<float>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x44) = mn;
    const int s = at<int>(p, 0xf8);
    if (s == 1) {
        int hit = 1;
        const int idx = table_index_48_43f910(at<void*>(p, 0x10c), at<int>(at<void*>(p, 0x2c), 0x10));
        if (idx == -1) {
            bt_message(reinterpret_cast<const char*>(0x563a20));
            return;
        }
        float a;
        if (idx % 2 == 0)
            a = static_cast<float>(idx) * x7_const_55c308 * const_55c34c;
        else
            a = (static_cast<float>(idx) + g_float_one) * x7_const_55c308 * g_float_55c548;
        const int k = input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x21, nullptr, nullptr);
        float dir[3];
        heading_from_angle(a, dir);
        void* z = at<void*>(p, 0x10c);
        const float r = at<float>(z, 0x34) * g_float_55c424;
        float pt[3];
        pt[0] = r * dir[0] + at<float>(z, 0x28);
        pt[1] = r * dir[1] + at<float>(z, 0x2c);
        pt[2] = r * dir[2] + at<float>(z, 0x30);
        int out[3];
        uint8_t extra[12];
        fn_49fc60(g_node_5d20fc, at<int>(z, 0x24), at<int>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x10), k, fptr(z, 0x28),
                  pt, dir, out, extra, &hit, 3);
        fn_43e730(p, out);
        void* o = at<void*>(p, 0x2c);
        at<int>(at<void*>(o, 0xc4), 0x50) = at<int>(o, 0xb8);
        at<float>(p, 0x9c) = dir[0];
        at<float>(p, 0xa0) = dir[1];
        at<float>(p, 0xa4) = dir[2];
        at<uint32_t>(p, 0x58) |= 4;
    } else if (s == 2) {
        const uint32_t f = at<uint32_t>(p, 0x58);
        at<int>(p, 0xf8) = 1;
        if (!(f & 0x10000)) target_stop_43e890(p);
    }
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
    at<uint32_t>(p, 0x58) |= 0x10000000;
}
RE_HOOK(0x437130, fn_437130, "83 ec 34 53 55 56 8b 74 24 44");

// Zufälliger Punkt im Kreis der Zone +0x10c (Radius +0x34 um +0x28): Stufe 1 bis zu zwei Strahltests (0x49fc60 vom
// Objekt aus, wiederholt solange Treffer 1), anlaufen, +0xc4 +0x50 = +0xb8, Stufe 2. Stufe 2: ohne Bit 0x10000 Stufe 3
// mit Bit 0x40 in +0x5c, mit Bit 0x1000 in +0x5c zurück auf 1. Stufe 3: stoppen, ohne Bit 0x40 zurück auf 1. Immer Ziel
// 1/1.
// FUNCTION: STTA 0x4373b0
void __cdecl fn_4373b0(void* p, void*) {
    const int s = at<int>(p, 0xf8);
    if (s == 1) {
        int hit = 1;
        int out[3];
        uint8_t extra[12];
        int n = 0;
        do {
            if (n >= 2) break;
            const float a = static_cast<float>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c47c;
            const int k = input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x21, nullptr, nullptr);
            float dir[3];
            heading_from_angle(a, dir);
            void* z = at<void*>(p, 0x10c);
            void* o = at<void*>(p, 0x2c);
            const float r = at<float>(z, 0x34);
            float pt[3];
            pt[0] = r * dir[0] + at<float>(z, 0x28);
            pt[1] = r * dir[1] + at<float>(z, 0x2c);
            pt[2] = r * dir[2] + at<float>(z, 0x30);
            fn_49fc60(g_node_5d20fc, at<int>(z, 0x24), at<int>(at<void*>(o, 0xc4), 0x10), k, fptr(o, 0x20), pt, dir,
                      out, extra, &hit, 3);
            ++n;
        } while (hit == 1);
        fn_43e730(p, out);
        void* o = at<void*>(p, 0x2c);
        at<int>(at<void*>(o, 0xc4), 0x50) = at<int>(o, 0xb8);
        at<int>(p, 0xf8) = 2;
    } else if (s == 2) {
        if (!(at<uint32_t>(p, 0x58) & 0x10000)) {
            at<uint32_t>(p, 0x5c) |= 0x40;
            at<int>(p, 0xf8) = 3;
        } else if (at<uint32_t>(p, 0x5c) & 0x1000) {
            at<int>(p, 0xf8) = 1;
        }
    } else if (s == 3) {
        target_stop_43e890(p);
        if (!(at<uint8_t>(p, 0x5c) & 0x40)) at<int>(p, 0xf8) = 1;
    }
    at<int>(p, 0x60) = 1;
    at<int>(p, 0x64) = 1;
}
RE_HOOK(0x4373b0, fn_4373b0, "83 ec 34 56 8b 74 24 3c");

// Wegpunkt der Zone +0x10c: Stufe 1 Wegpunkt +0x10 (Position +0x28, Wert +0x34 nach +0xc4 +0x50) oder Objekt zu Kennung
// +0x14 anlaufen (Ziel 2/2), Stufe 2 bis Bit 0x10000 warten, dann 3; Stufe 3 Richtung zum Objekt nach +0xec, stoppen,
// Ziel 8/1, Bits 0x11 und 0x40 in +0x5c; Stufe 4 nach Ende von Bit 0x40: Ziele starten (0x43f070), Nachricht 0x315,
// Knoten löschen.
// FUNCTION: STTA 0x4375c0
void __cdecl follow_waypoint_4375c0(void* p, void* node) {
    void* t = at<void*>(p, 0x10c);
    if (!t) {
        list_delete_wrapped_4392a0(node);
        return;
    }
    for (;;) {
        switch (at<int>(p, 0xf8)) {
            case 1: {
                void* w = at<void*>(t, 0x10);
                if (w) {
                    fn_43e730(p, fptr(w, 0x28));
                    at<int>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x50) =
                        at<int>(at<void*>(at<void*>(p, 0x10c), 0x10), 0x34);
                    at<int>(p, 0x60) = 2;
                    at<int>(p, 0x64) = 2;
                    at<int>(p, 0xf8) = 2;
                    return;
                }
                void* e = send_11a_49ad60(at<int>(t, 0x14));
                if (!e) {
                    list_delete_wrapped_4392a0(node);
                    return;
                }
                fn_43e730(p, fptr(e, 0x20));
                void* q = at<void*>(at<void*>(p, 0x2c), 0xc4);
                at<float>(q, 0x50) = at<float>(q, 0x10) + at<float>(e, 0x88) + g_float_55c340;
                at<int>(p, 0x60) = 2;
                at<int>(p, 0x64) = 2;
                at<int>(p, 0xf8) = 2;
                return;
            }
            case 2:
                at<int>(p, 0x60) = 2;
                at<int>(p, 0x64) = 2;
                if (at<uint32_t>(p, 0x58) & 0x10000) return;
                at<int>(p, 0xf8) = 3;
                continue;
            case 3: {
                void* e = send_11a_49ad60(at<int>(t, 0x14));
                if (e) {
                    delta_from_obj(p, 0xec, e, 0x20);
                    at<uint32_t>(p, 0x58) |= 4;
                }
                target_stop_43e890(p);
                at<uint32_t>(p, 0x58) |= 0x11;
                at<uint32_t>(p, 0x5c) |= 0x40;
                at<int>(p, 0xf8) = 4;
                at<int>(p, 0x60) = 8;
                at<int>(p, 0x64) = 1;
                return;
            }
            case 4: {
                if (at<uint8_t>(p, 0x5c) & 0x40) return;
                void* e = send_11a_49ad60(at<int>(t, 0x14));
                void* w = at<void*>(at<void*>(p, 0x10c), 0x10);
                if (w) targets_start_43f070(w, 0);
                if (e) {
                    const int k = at<int>(e, 0xcc);
                    if (k) input_dispatch(k, 0x315, nullptr, nullptr);
                }
                list_delete_wrapped_4392a0(node);
                return;
            }
            default:
                return;
        }
    }
}
RE_HOOK(0x4375c0, follow_waypoint_4375c0, "53 56 8b 74 24 0c 57");

// Wie 0x4375c0, aber mit Wegknoten t (Position +0x28, Wert +0x34, Folgeknoten +0x10): Stufe 4 sucht ab t+0x10 den
// letzten Knoten der Kette (bis Bit 1 in +0x20, Schleifenschutz mit Meldung), löscht Bits 0x3c in +0x58 und meldet ihn
// (0x43f190).
// FUNCTION: STTA 0x437790
void __cdecl follow_node_437790(void* p, void* node, void* t) {
    if (t) {
        while (at<int>(t, 0x10) != 0) {
            switch (at<int>(p, 0xf8)) {
                case 1:
                    if (fn_43e730(p, fptr(t, 0x28)) == 0) {
                        list_delete_wrapped_4392a0(node);
                        return;
                    }
                    at<int>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x50) = at<int>(t, 0x34);
                    at<int>(p, 0x60) = 2;
                    at<int>(p, 0x64) = 2;
                    at<int>(p, 0xf8) = 2;
                    return;
                case 2:
                    at<int>(p, 0x60) = 2;
                    at<int>(p, 0x64) = 2;
                    if (at<uint32_t>(p, 0x58) & 0x10000) return;
                    at<int>(p, 0xf8) = 3;
                    continue;
                case 3:
                    delta_from_obj(p, 0x9c, t, 0x28);
                    target_stop_43e890(p);
                    at<uint32_t>(p, 0x58) |= 0x11;
                    at<uint32_t>(p, 0x5c) |= 0x40;
                    at<int>(p, 0x60) = 8;
                    at<int>(p, 0x64) = 1;
                    at<int>(p, 0xf8) = 4;
                    return;
                case 4: {
                    if (at<uint8_t>(p, 0x5c) & 0x40) return;
                    if (at<uint8_t>(t, 0x20) & 1) {
                        list_delete_wrapped_4392a0(node);
                        return;
                    }
                    void* e = at<void*>(t, 0x10);
                    void* n = at<void*>(e, 0x10);
                    while (n) {
                        if (at<uint8_t>(e, 0x20) & 1) break;
                        if (e == n) {
                            bt_message(reinterpret_cast<const char*>(0x563a74));
                            break;
                        }
                        e = n;
                        n = at<void*>(e, 0x10);
                    }
                    at<uint32_t>(p, 0x58) &= 0xffffffc3u;
                    at<int>(p, 0x70) = 0;
                    // ABWEICHUNG (#3989): Bleiben Ziele übrig (Gruppe voll), bleibt der Befehl in Stufe 4 stehen.
                    if (targets_notify_43f190(t, e) != 0) {
                        at<int>(p, 0xf8) = 4;  // ein angenommenes 0x337 kann sie auf 1 zurückgesetzt haben
                        return;
                    }
                    list_delete_wrapped_4392a0(node);
                    return;
                }
                default:
                    return;
            }
        }
    }
    list_delete_wrapped_4392a0(node);
}
RE_HOOK(0x437790, follow_node_437790, "53 8b 5c 24 10 56 57");

// Objekt mit Kennung id verfolgen: Stufe 1 anlaufen, +0xc4 +0x50 = Summe der Radien + 0x55c514, Stufe 2; Stufe 2
// außerhalb (Abstandsquadrat > +0x50 im Quadrat) weiterlaufen, sonst stoppen und Stufe 3; Stufe 3 Richtung, Ziel 8/1,
// Bit 0x40, Stufe 4; Stufe 4 nach Ende von Bit 0x40: +0x74 = Kennung des Objekts, 0x43ea10, Knoten löschen. Ohne Objekt
// Knoten löschen.
// FUNCTION: STTA 0x437af0
void __cdecl follow_entity_437af0(void* p, void* node, int id) {
    void* e = send_11a_49ad60(id);
    while (e) {
        switch (at<int>(p, 0xf8)) {
            case 1: {
                fn_43e730(p, fptr(e, 0x20));
                void* q = at<void*>(at<void*>(p, 0x2c), 0xc4);
                at<float>(q, 0x50) = at<float>(at<void*>(e, 0xc4), 0x10) + at<float>(q, 0x10) + const_55c514;
                at<int>(p, 0xf8) = 2;
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                return;
            }
            case 2: {
                const double d = vec3_dist_sq_53c960(fptr(at<void*>(p, 0x2c), 0x20), fptr(e, 0x20));
                const float r = at<float>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x50);
                const float rr = r * r;
                if (d > rr) {
                    fn_43e730(p, fptr(e, 0x20));
                    return;
                }
                at<int>(p, 0xf8) = 3;
                target_stop_43e890(p);
                e = send_11a_49ad60(id);
                continue;
            }
            case 3:
                delta_from_obj(p, 0x9c, e, 0x20);
                at<uint32_t>(p, 0x5c) |= 0x40;
                at<uint32_t>(p, 0x58) |= 4;
                at<int>(p, 0x60) = 8;
                at<int>(p, 0x64) = 1;
                target_stop_43e890(p);
                at<int>(p, 0xf8) = 4;
                return;
            case 4:
                target_stop_43e890(p);
                if (at<uint8_t>(p, 0x5c) & 0x40) return;
                at<int>(p, 0x74) = at<int>(e, 0x10);
                offer_target_clear_43ea10(p);
                list_delete_wrapped_4392a0(node);
                return;
            default:
                return;
        }
    }
    list_delete_wrapped_4392a0(node);
}
RE_HOOK(0x437af0, follow_entity_437af0, "53 8b 5c 24 10 56 57 53");

// Ziel +0xe8 (ohne Bit 0x80 in +0x58 auf id gesetzt) verfolgen: normierte Richtung nach +0x9c, waagrechter Abstand
// größer als +0xb8 + Ziel +0x2c und kein Bit 0x80: anlaufen (Ziel 1/1), sonst Bit 0x80, stoppen, Ziel 0xd/1.
// FUNCTION: STTA 0x437d50
void __cdecl follow_target_e8_437d50(void* p, int, int id) {
    if (!(at<uint8_t>(p, 0x58) & 0x80)) at<int>(p, 0xe8) = id;
    void* e = send_11a_49ad60(at<int>(p, 0xe8));
    if (!e) return;
    void* o = at<void*>(p, 0x2c);
    float v[3];
    v[0] = at<float>(e, 0x20) - at<float>(o, 0x20);
    v[1] = at<float>(e, 0x24) - at<float>(o, 0x24);
    v[2] = at<float>(e, 0x28) - at<float>(o, 0x28);
    const float h = v[1] * v[1] + v[0] * v[0];
    vec3_normalize_53ca50(v);
    const float r = at<float>(at<void*>(p, 0x2c), 0xb8) + at<float>(e, 0x2c);
    const float rr = r * r;
    if (h > rr && !(at<uint8_t>(p, 0x58) & 0x80)) {
        fn_43e730(p, fptr(e, 0x20));
        at<float>(p, 0x9c) = v[0];
        at<float>(p, 0xa0) = v[1];
        at<uint32_t>(p, 0x58) |= 4;
        at<int>(p, 0x60) = 1;
        at<int>(p, 0x64) = 1;
        at<float>(p, 0xa4) = v[2];
        return;
    }
    at<uint32_t>(p, 0x58) |= 0x80;
    target_stop_43e890(p);
    at<int>(p, 0x60) = 0xd;
    at<int>(p, 0x64) = 1;
    at<float>(p, 0x9c) = v[0];
    at<float>(p, 0xa0) = v[1];
    at<float>(p, 0xa4) = v[2];
    at<uint32_t>(p, 0x58) |= 4;
}
RE_HOOK(0x437d50, follow_target_e8_437d50, "83 ec 0c 55 56 8b 74 24 18");

// Ziel +0x30 verfolgen: Stufe 1 anlaufen, Stufe 2; Stufe 2 nach Ankunft (Bit 0x10000) mit Bit 2 in +0x5c: liegt die
// Kamera (0x5b7f18 +0x18) näher als 0x5b7f28 +0x58, Stufe 3 und sofort erneut; sonst Ziel 1/1. Stufe 3: Typ 0x1b Ziel
// 7, Bit 0x40, stoppen, Stufe 4; sonst Stufe 5. Stufe 4 nach Ende von Bit 0x40 Stufe 5. Stufe 5: Nachricht 0x114 in die
// Warteschlange.
// FUNCTION: STTA 0x437e80
void __cdecl follow_target_30_437e80(void* p, void* node) {
    void* e = send_11a_49ad60(at<int>(p, 0x30));
    while (e) {
        switch (at<int>(p, 0xf8)) {
            case 1:
                fn_43e730(p, fptr(e, 0x20));
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                at<int>(p, 0xf8) = 2;
                return;
            case 2:
                if (at<uint32_t>(p, 0x58) & 0x10000) {
                    if (at<uint8_t>(p, 0x5c) & 2) {
                        void* g = as_ptr(global_5b7f18_get());
                        float v[3];
                        v[0] = at<float>(g, 0x18);
                        v[1] = at<float>(g, 0x1c);
                        v[2] = at<float>(g, 0x20);
                        const float r = at<float>(global_5b7f28_addr(), 0x58);
                        const double d = vec3_dist_sq_53c960(v, fptr(at<void*>(p, 0x2c), 0x20));
                        const float rr = r * r;
                        if (rr > d) {
                            at<int>(p, 0xf8) = 3;
                            follow_target_30_437e80(p, node);
                            return;
                        }
                    }
                    at<int>(p, 0x60) = 1;
                    at<int>(p, 0x64) = 1;
                    return;
                }
                at<int>(p, 0xf8) = 3;
                break;
            case 3:
                if (at<int>(at<void*>(p, 0x2c), 0x1c) == 0x1b) {
                    at<int>(p, 0x60) = 7;
                    at<uint32_t>(p, 0x5c) |= 0x40;
                    target_stop_43e890(p);
                    at<int>(p, 0xf8) = 4;
                    return;
                }
                at<int>(p, 0xf8) = 5;
                break;
            case 4:
                target_stop_43e890(p);
                if (at<uint8_t>(p, 0x5c) & 0x40) return;
                at<int>(p, 0xf8) = 5;
                break;
            case 5:
                message_queue_add_norc_5381f0(global_5b7ec4_get(), 0x114, ptr_to_int(at<void*>(p, 0x2c)), 0);
                return;
            default:
                return;
        }
        e = send_11a_49ad60(at<int>(p, 0x30));
    }
    list_delete_wrapped_4392a0(node);
}
RE_HOOK(0x437e80, follow_target_30_437e80, "83 ec 0c 56 8b 74 24 14 57");

// Ziel +0xfc verfolgen (ohne Ziel 0x437a00): Stufe 1 außerhalb der Radiensumme + 0x55c340 anlaufen (Ziel 1/1, sonst
// Knoten löschen), innerhalb Stufe 2; Stufe 2 Richtung, stoppen, Ziel 8/1, Bits 0x11/0x40, Stufe 3; Stufe 3 nach Ende
// von Bit 0x40: Bits 0x14 löschen, +0x74 = +0xfc, Nachricht 0x316 an die Einträge, Ziele der Zone starten, Knoten
// löschen.
// FUNCTION: STTA 0x438810
void __cdecl follow_target_fc_438810(void* p, void* node) {
    void* e = send_11a_49ad60(at<int>(p, 0xfc));
    while (e) {
        const int s = at<int>(p, 0xf8);
        if (s == 1) {
            const double d = vec3_dist_sq_53c960(fptr(at<void*>(p, 0x2c), 0x20), fptr(e, 0x20));
            const float r = at<float>(at<void*>(e, 0xc4), 0x10) + at<float>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x10) +
                            g_float_55c340;
            const float rr = r * r;
            if (!(d < rr)) {
                if (fn_43e730(p, fptr(e, 0x20)) == 0) {
                    list_delete_wrapped_4392a0(node);
                    return;
                }
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                return;
            }
            at<int>(p, 0xf8) = 2;
            e = send_11a_49ad60(at<int>(p, 0xfc));
            continue;
        }
        if (s == 2) {
            delta_from_obj(p, 0x9c, e, 0x20);
            at<uint32_t>(p, 0x58) |= 4;
            target_stop_43e890(p);
            at<uint32_t>(p, 0x58) |= 0x11;
            at<uint32_t>(p, 0x5c) |= 0x40;
            at<int>(p, 0x60) = 8;
            at<int>(p, 0x64) = 1;
            at<int>(p, 0xf8) = 3;
        } else if (s == 3) {
            if (at<uint8_t>(p, 0x5c) & 0x40) return;
            at<uint32_t>(p, 0x58) &= 0xffffffebu;
            at<int>(p, 0x74) = at<int>(p, 0xfc);
            send_316_to_entries_43e950(p);
            void* z = at<void*>(p, 0x10c);
            if (z) targets_start_43f070(z, 0);
            list_delete_wrapped_4392a0(node);
        }
        return;
    }
    target_pick_loop_437a00(p);
}
RE_HOOK(0x438810, follow_target_fc_438810, "56 8b 74 24 08 57 8b 86 fc 00 00 00");
