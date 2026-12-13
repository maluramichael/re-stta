// Nachbauten aus dem Adressbereich 0x430000 bis 0x43ffff (Paket w15_2), Beleg ghidra/dump.py <adresse>.
// Gleitkomma wie im Original: Zwischenwerte auf dem x87-Stapel als double, Speichern (FSTP float) als float.
#include "re.h"

#include <windows.h>

#include <bit>
#include <cstdint>
#include <cstring>

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}
uint8_t* bytes_at(void* p, int offset) {
    return static_cast<uint8_t*>(p) + offset;
}
int ip(const void* p) {
    return static_cast<int>(reinterpret_cast<intptr_t>(p));
}
void* vp(int v) {
    return reinterpret_cast<void*>(static_cast<intptr_t>(v));
}
int fbits(float f) {
    return std::bit_cast<int>(f);
}
float bitsf(int v) {
    return std::bit_cast<float>(v);
}
void copy3(void* dst, const void* src) {
    at<int>(dst, 0) = static_cast<const int*>(src)[0];
    at<int>(dst, 4) = static_cast<const int*>(src)[1];
    at<int>(dst, 8) = static_cast<const int*>(src)[2];
}

auto* const input_dispatch = re::orig<int __cdecl(int target, int kind, int a, int b)>(0x5381c0);
auto* const list_delete_wrapped_4392a0 = re::orig<int __cdecl(void*)>(0x4392a0);
auto* const list_delete_by_field_c_4393c0 = re::orig<int __cdecl(void*, int)>(0x4393c0);
auto* const field8_of_field2c_of_dispatch_43fb00 = re::orig<int __cdecl()>(0x43fb00);
auto* const path_name_collect_43fbd0 = re::orig<int __cdecl(int, void*, int)>(0x43fbd0);
auto* const foreach_others_collect_43fb90 = re::orig<int __cdecl(int, int, int)>(0x43fb90);
auto* const target_stop_43e890 = re::orig<void __cdecl(void*)>(0x43e890);
auto* const targets_start_43f070 = re::orig<uint32_t __cdecl(void*, int)>(0x43f070);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const global_5b851c_below_limit = re::orig<int __cdecl()>(0x4f15a0);
auto* const weighted_pick_439bd0 = re::orig<int __cdecl(void*)>(0x439bd0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const add_target_439b00 = re::orig<int __cdecl(void*, void*)>(0x439b00);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, const void*, const void*, const void*, void*, void*, int*, int)>(
        0x49fc60);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const toggle_flag_1000000_43ade0 = re::orig<void __cdecl(void*, int)>(0x43ade0);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const list_first = re::orig<void* __cdecl(void*)>(0x53c140);
auto* const list_next = re::orig<void* __cdecl(void*, void*)>(0x53bf90);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const fn_43c3a0 = re::orig<void __cdecl(void*, int)>(0x43c3a0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const list_remove_all_by_owner_494c30 = re::orig<int __cdecl(int)>(0x494c30);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const query_541970_ctx2_43b920 = re::orig<int __cdecl(void*, int)>(0x43b920);
auto* const fn_541430 = re::orig<int __cdecl(int handle, int a, int b, int c, void* out, int* scratch)>(0x541430);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const fn_54e2c2 = re::orig<int __cdecl(int)>(0x54e2c2);
auto* const strlen_or_0 = re::orig<uint32_t __cdecl(const char*)>(0x5454d0);
auto* const strncmp_545470 = re::orig<int __cdecl(const char*, const char*, uint32_t)>(0x545470);
auto* const bughole_read_key_43bae0 = re::orig<int __cdecl(int, int, int, const char*)>(0x43bae0);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const file_load_dispatch_wrapper_545d20 = re::orig<int __cdecl(const char*, void*, int*, uint32_t)>(0x545d20);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const dynamic_object_create_5400b0 = re::orig<void* __cdecl(int, int, int, int, void*, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const event_insert_type_field_5421a0 = re::orig<int __cdecl(void*, int, int, uint32_t, void*)>(0x5421a0);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, const void*)>(0x488dc0);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const grid_object_cells_update_4a6ca0 = re::orig<void __cdecl(int, void*)>(0x4a6ca0);
auto* const dispatch_a13_4918e0 = re::orig<void* __cdecl(const void*, int)>(0x4918e0);
auto* const reset_state_434800 = re::orig<int __cdecl(void*)>(0x434800);
auto* const reset_state_4345f0 = re::orig<unsigned __cdecl(void*)>(0x4345f0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const dispatch_22b_clear_dc_434c90 = re::orig<int __cdecl(void*)>(0x434c90);
auto* const list_reset_set_14_439510 = re::orig<int __cdecl(void*, int, uint32_t)>(0x439510);
auto* const keyed_list_add_49b340 = re::orig<int __cdecl(void*, int, int)>(0x49b340);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const draw_line_3d_4a61c0 = re::orig<int __cdecl(const void*, const void*, int, int, int)>(0x4a61c0);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const list_init = re::orig<void __cdecl(void*)>(0x53bf30);
auto* const list_push_back = re::orig<int __cdecl(void*, void*)>(0x53c0e0);
auto* const nearest_assign_43f650 = re::orig<void __cdecl(void*)>(0x43f650);

void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
void*& g_869d64 = re::global<void*>(0x869d64);
const float& g_float_one = re::global<const float>(0x55c30c);
const float& g_float_55c318 = re::global<const float>(0x55c318);
const float& g_volume_min = re::global<const float>(0x55c324);
const float& g_float_55c344 = re::global<const float>(0x55c344);
const float& g_float_55c3a8 = re::global<const float>(0x55c3a8);
const float& g_float_55c3ec = re::global<const float>(0x55c3ec);
const float& g_float_55c464 = re::global<const float>(0x55c464);
const float& g_float_55c47c = re::global<const float>(0x55c47c);
const float& g_float_55c4ac = re::global<const float>(0x55c4ac);
const float& g_float_55c554 = re::global<const float>(0x55c554);
const float& g_float_55c560 = re::global<const float>(0x55c560);
const float& g_float_55c570 = re::global<const float>(0x55c570);
const char* const& g_ptr_bugholeexplode_563b34 = re::global<const char* const>(0x563b34);
const char* const (&g_keyword_table_563b40)[22] = re::global<const char* const[22]>(0x563b40);

const char* const s_5604e8 = &re::global<const char>(0x5604e8);
const char* const s_BUGHOLE_Errupt_message_sent_to_563ea0 = &re::global<const char>(0x563ea0);
const char* const s_BUGHOLE_Errupt_message_sent_to_563ed8 = &re::global<const char>(0x563ed8);
const char* const s_BUGHOLE_Fail_to_recognise_stri_563f64 = &re::global<const char>(0x563f64);
const char* const s_fmt_s_eq_i_564344 = &re::global<const char>(0x564344);  // "%s = %i"
const char* const s_fmt_s_eq_f_564378 = &re::global<const char>(0x564378);  // "%s = %f"
const char* const s_fmt_s_eq_d_5643c8 = &re::global<const char>(0x5643c8);  // "%s = %d"
const char* const s_Export_Pows_bugholeexplode2_pow_5644fc = &re::global<const char>(0x5644fc);
const char* const s_BUGHOLE_Bughole_created_outsid_564604 = &re::global<const char>(0x564604);
const char* const s_BUG_UNIT_Failed_to_parse_line_5646bc = &re::global<const char>(0x5646bc);
const char* const s_BUG_UNIT_Bug_text_file_contain_5646e4 = &re::global<const char>(0x5646e4);
const char* const s_PATROLZONES_Error_adding_patro_564788 = &re::global<const char>(0x564788);
const char* const s_PATROLZONES_Error_Unable_to_a_5647c8 = &re::global<const char>(0x5647c8);
const char* const s_PATROLZONES_Error_Attempted_t_564810 = &re::global<const char>(0x564810);

constexpr uint32_t cb_53f5d0 = 0x53f5d0;
}  // namespace

int __cdecl fn_43e730(void* p, const void* q);
void __cdecl place_at_random_ring_439810(void* n, void* e);
void __cdecl spawn_pos_random_439940(void* p, void* e, float* out);

// Weg über die Knoten +0x120 (aktuell) und +0x124 (vorher): Blickfeld aus +0x2c übernehmen, beim ersten Aufruf
// (+0xf8 == 1) den Knoten anlaufen (fn_43e730 mit der Position +0x10), dann den nächsten Knoten suchen. Ohne Nachfolger
// Rückruf +0x128 (bei Bit 0 in +0x12c) und Eintrag 0x29 löschen. Rückgabe: EAX des Originals.
// FUNCTION: STTA 0x438b00
int __cdecl path_node_advance_438b00(void* p, void* node) {
    if (at<int>(p, 0x120) == 0) return list_delete_wrapped_4392a0(node);
    const uint32_t f58 = at<uint32_t>(p, 0x58);
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    at<int>(at<void*>(o, 0xc4), 0x50) = at<int>(o, 0xb8);
    o = at<uint8_t*>(p, 0x2c);
    void* c4 = at<void*>(o, 0xc4);
    at<float>(c4, 0x44) = static_cast<float>(static_cast<double>(at<float>(o, 0x90)) * g_float_55c554);
    int r = ip(c4);
    const int mode = (f58 & 0x8000000) ? 2 : 1;
    at<int>(p, 0x60) = mode;
    at<int>(p, 0x64) = mode;
    if (at<int>(p, 0xf8) == 1) {
        copy3(bytes_at(p, 0xec), at<uint8_t*>(p, 0x120) + 0x10);
        r = fn_43e730(p, bytes_at(p, 0xec));
        at<int>(p, 0xf8) = 2;
    }
    if (at<uint32_t>(p, 0x58) & 0x10000) return r;
    int next;
    if (at<int>(p, 0x124) == 0) {
        next = path_name_collect_43fbd0(field8_of_field2c_of_dispatch_43fb00(), at<void*>(p, 0x120), 1);
    } else {
        next =
            foreach_others_collect_43fb90(field8_of_field2c_of_dispatch_43fb00(), at<int>(p, 0x120), at<int>(p, 0x124));
    }
    if (next == 0) {
        if (at<uint8_t>(p, 0x12c) & 1) {
            auto cb = at<void(__cdecl*)(int, int)>(p, 0x128);
            if (cb) cb(at<int>(p, 0x2c), 1);
        }
        return list_delete_by_field_c_4393c0(p, 0x29);
    }
    if (next != at<int>(p, 0x120)) {
        at<int>(p, 0x124) = at<int>(p, 0x120);
        at<int>(p, 0x120) = next;
    }
    copy3(bytes_at(p, 0xec), static_cast<uint8_t*>(vp(next)) + 0x10);
    r = fn_43e730(p, bytes_at(p, 0xec));
    at<int>(at<void*>(at<void*>(p, 0x2c), 0xc4), 0x48) = 0;
    return r;
}
RE_HOOK(0x438b00, path_node_advance_438b00, "53 56 8b 74 24 0c 57");

// Zustandsmaschine in st[0] (1 bis 7) für den Knoten st[1] und das Ziel +0x10c: anlaufen (fn_43e730), warten,
// anhalten, zum Elternknoten (+0x10) weiter, Abstand zum Ziel prüfen, am Ende targets_start_43f070 bei st[2].
// Bit 0x40000000 in +0x58 setzt die Zustände 2/4/7 auf 1/3/6 zurück. Rückgabe: EAX des Originals.
// FUNCTION: STTA 0x438e40
int __cdecl node_walk_state_438e40(void* p, void* node, int* st) {
    if (!st) return list_delete_wrapped_4392a0(node);
    for (;;) {
        if (st[1] == 0 || at<int>(p, 0x10c) == 0) return list_delete_wrapped_4392a0(node);
        if (at<uint32_t>(p, 0x58) & 0x40000000) {
            if (st[0] == 2) {
                st[0] = 1;
            } else if (st[0] == 4) {
                st[0] = 3;
            } else if (st[0] == 7) {
                st[0] = 6;
            }
            at<uint32_t>(p, 0x58) &= 0xbfffffffu;
        }
        switch (st[0]) {
            case 1: {
                if (fn_43e730(p, static_cast<uint8_t*>(vp(st[1])) + 0x28) == 0) return list_delete_wrapped_4392a0(node);
                uint8_t* o = at<uint8_t*>(p, 0x2c);
                at<int>(at<void*>(o, 0xc4), 0x50) = at<int>(vp(st[1]), 0x34);
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                st[0] = 2;
                return ip(o);
            }
            case 2: {
                const uint32_t f = at<uint32_t>(p, 0x58);
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                if (!(f & 0x10000)) st[0] = 3;
                return static_cast<int>(f);
            }
            case 3: {
                target_stop_43e890(p);
                const uint32_t f = at<uint32_t>(p, 0x5c) | 0x40;
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                at<uint32_t>(p, 0x5c) = f;
                st[0] = 4;
                return static_cast<int>(f);
            }
            case 4: {
                if (at<uint8_t>(p, 0x5c) & 0x40) return 3;
                void* n = vp(st[1]);
                st[2] = 0;
                if (at<int>(n, 0x98) > 1) {
                    if (at<uint8_t>(n, 0x20) & 1) st[2] = 1;
                    st[0] = 5;
                    return ip(n);
                }
                const int up = at<int>(n, 0x10);
                if (up == 0) {
                    st[0] = 5;
                    return 0;
                }
                st[1] = up;
                st[0] = 1;
                return up;
            }
            case 5: {
                at<uint32_t>(p, 0x58) &= 0xfffffff7u;
                const double d =
                    vec3_dist_sq_53c960(&at<float>(at<void*>(p, 0x2c), 0x20), &at<float>(at<void*>(p, 0x10c), 0x28));
                const double r = at<float>(at<void*>(p, 0x10c), 0x34);
                if (!(d > r * r)) {
                    st[0] = 6;
                    continue;
                }
                if (fn_43e730(p, at<uint8_t*>(p, 0x10c) + 0x28) == 0) return list_delete_wrapped_4392a0(node);
                uint8_t* o = at<uint8_t*>(p, 0x2c);
                const int v = at<int>(o, 0xb8);
                at<int>(at<void*>(o, 0xc4), 0x50) = v;
                at<int>(p, 0x60) = 1;
                at<int>(p, 0x64) = 1;
                return v;
            }
            case 6: {
                target_stop_43e890(p);
                const uint32_t f58 = at<uint32_t>(p, 0x58) | 0x11;
                const uint32_t f5c = at<uint32_t>(p, 0x5c) | 0x40;
                at<int>(p, 0x60) = 8;
                at<int>(p, 0x64) = 1;
                at<uint32_t>(p, 0x58) = f58;
                at<uint32_t>(p, 0x5c) = f5c;
                st[0] = 7;
                return static_cast<int>(f5c);
            }
            case 7:
                if (at<uint8_t>(p, 0x5c) & 0x40) return 6;
                if (st[2] != 0) targets_start_43f070(at<void*>(p, 0x10c), 0);
                return list_delete_wrapped_4392a0(node);
            default:
                return st[0] - 1;
        }
    }
}
RE_HOOK(0x438e40, node_walk_state_438e40, "53 56 57 8b 7c 24 18 85 ff");

// Objekt erzeugen (Nachricht 0x113 an global_5b7ec4 mit Art, Position von *p und +0x58 bis +0x60), Art aus dem
// Argument, sonst aus weighted_pick_439bd0/+0x74 (Zähler +0x140) oder 0x1b. Danach Ziel eintragen, Startposition
// setzen (place_at_random_ring_439810 oder spawn_pos_random_439940 und 0x266) und Rückruf +0x14. 1 bei Erfolg.
// FUNCTION: STTA 0x4395c0
int __cdecl fn_4395c0(void* p, int kind_arg) {
    const int spare = 0;  // [esp+0xc]
    float buf[3];         // [esp+0x10]
    int s[15];            // [esp+0x1c], Nachricht 0x113
    if (!global_5b851c_below_limit()) return 0;
    if (at<int>(p, 0x144) >= 0x28) return 0;
    int kind;
    if (kind_arg != 0) {
        kind = kind_arg;
    } else {
        const bool room =
            at<int>(p, 0x128) < at<int>(p, 0x12c) || at<int>(p, 0x130) < at<int>(p, 0x134 + at<int>(p, 0x90) * 4);
        if (room && at<int>(p, 0x140) != 0 && !(at<uint32_t>(p, 0x18) & 0x1000000)) {
            const uint32_t f = at<uint32_t>(p, 0x18);
            const int left = at<int>(p, 0x140);
            if (!(f & 0x1000) && left > 0) at<int>(p, 0x140) = left - 1;
            kind = (f & 0x200) ? at<int>(p, 0x74) : weighted_pick_439bd0(p);
        } else {
            if (at<int>(p, 0x120) >= at<int>(p, 0x124)) return 0;
            kind = 0x1b;
        }
    }
    void* o = at<void*>(p, 0);
    s[0] = kind;
    s[1] = at<int>(o, 0x14);
    copy3(&s[2], bytes_at(o, 0x20));
    s[5] = 0;
    s[6] = 0;
    s[7] = 0;
    s[8] = 0;
    s[9] = 0;
    s[10] = 1;
    copy3(&s[11], bytes_at(p, 0x58));
    s[14] = 1;
    const int obj = input_dispatch(global_5b7ec4_get(), 0x113, ip(s), 0);
    if (obj == 0) return 0;
    void* e = vp(obj);
    add_target_439b00(p, e);
    int r;
    if (at<int>(e, 0x1c) == 0x1b) {
        input_dispatch(at<int>(e, 0xcc), 0x360, 0, 0);
        r = spare;
    } else {
        r = at<int>(p, 0xc8) != 0 ? input_dispatch(at<int>(e, 0xcc), 0x337, at<int>(p, 0xc8), 1) : spare;
        input_dispatch(at<int>(e, 0xcc), 0x31a, 6, 0);
    }
    const uint32_t f = at<uint32_t>(p, 0x18);
    if (!(f & 0x100000)) {
        if ((f & 0x1000) && r != 0) {
            place_at_random_ring_439810(vp(r), e);
        } else {
            spawn_pos_random_439940(p, e, buf);
            input_dispatch(at<int>(e, 0xcc), 0x266, ip(buf), 0);
        }
    }
    if (at<int>(e, 0x1c) == 0x13) input_dispatch(at<int>(e, 0xcc), 0x33c, 0, 0);
    auto cb = at<void(__cdecl*)(int, int, void*)>(p, 0x14);
    if (cb) cb(at<int>(p, 0), at<int>(p, 4), e);
    return 1;
}
RE_HOOK(0x4395c0, fn_4395c0, "83 ec 50 53 56 57");

// Zufallswinkel, Punkt auf dem Kreis um n+0x28 mit Radius n+0x34 (Richtung (-sin, cos, 0)), über fn_49fc60 gegen
// die Welt prüfen und das Ergebnis per Nachricht 0x13 an e+0xc8 als Position setzen.
// FUNCTION: STTA 0x439810
void __cdecl place_at_random_ring_439810(void* n, void* e) {
    if (!n || !e) return;
    const float ang = static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c47c);
    const int h = input_dispatch(at<int>(e, 0xc8), 0x21, 0, 0);
    float dir[3];
    dir[0] = -fpu_sin(ang);
    dir[1] = fpu_cos(ang);
    dir[2] = 0.0f;
    const double r = at<float>(n, 0x34);
    float pos[3];
    pos[0] = static_cast<float>(r * dir[0] + at<float>(n, 0x28));
    pos[1] = static_cast<float>(static_cast<double>(static_cast<float>(r * dir[1])) + at<float>(n, 0x2c));
    pos[2] = static_cast<float>(static_cast<double>(static_cast<float>(r * dir[2])) + at<float>(n, 0x30));
    int out[3] = {};
    int out2[3] = {};
    int slot = ip(e);  // Stapelplatz des zweiten Arguments, dient fn_49fc60 als Ausgabe
    fn_49fc60(g_node_5d20fc, at<int>(n, 0x24), at<int>(at<void*>(e, 0xc4), 0x10), h, bytes_at(n, 0x28), pos, dir, out,
              out2, &slot, 3);
    input_dispatch(at<int>(e, 0xc8), 0x13, ip(out), 0);
}
RE_HOOK(0x439810, place_at_random_ring_439810, "83 ec 30 53 56 8b 74 24 3c");

// Startpunkt für ein neues Objekt: Basis p+0x64 (Modus 2) oder *p+0x20, Richtung (+0x58, +0x5c) um einen Zufallswinkel
// (Streuung pi, Modus 1: 0.5) gedreht, Zufallsabstand (doppelt bei Bit 0x4000). Mit Gelände +0x70 über fn_49fc60,
// sonst die Basis.
// FUNCTION: STTA 0x439940
void __cdecl spawn_pos_random_439940(void* p, void* e, float* out) {
    float spread = 0.0f;  // im Original bei Modus > 2 nicht gesetzt
    const int mode = at<int>(p, 0x10);
    if (mode == 0 || mode == 2) {
        spread = bitsf(0x40490fdb);
    } else if (mode == 1) {
        spread = 0.5f;
    }
    float dist =
        static_cast<float>(static_cast<double>(crt_rand_54e0bf()) * g_float_55c4ac * g_float_55c344 + g_float_55c3ec);
    if (at<uint32_t>(p, 0x18) & 0x4000) dist = static_cast<float>(static_cast<double>(dist) + dist);
    const int h = input_dispatch(at<int>(e, 0xc8), 0x21, 0, 0);
    float base[3];
    if (at<int>(p, 0x10) == 2) {
        copy3(base, bytes_at(p, 0x64));
    } else {
        copy3(base, at<uint8_t*>(p, 0) + 0x20);
    }
    const float ang =
        static_cast<float>((static_cast<double>(crt_rand_54e0bf()) * g_float_55c4ac * 2.0 - g_float_one) * spread);
    const float t1 = static_cast<float>(static_cast<double>(fpu_cos(ang)) * at<float>(p, 0x58));
    const float dx = static_cast<float>(t1 - static_cast<double>(fpu_sin(ang)) * at<float>(p, 0x5c));
    const float t2 = static_cast<float>(static_cast<double>(fpu_cos(ang)) * at<float>(p, 0x5c));
    const float dy = static_cast<float>(static_cast<double>(fpu_sin(ang)) * at<float>(p, 0x58) + t2);
    float dir[3] = {dx, dy, 0.0f};
    float pos[3];
    pos[0] = static_cast<float>(static_cast<double>(dx) * dist + base[0]);
    pos[1] = static_cast<float>(static_cast<double>(dy) * dist + base[1]);
    pos[2] = base[2];  // ein Wort wie im Original (00439A54/69), kein copy3 auf ein Element mit Index > 0
    const int ground = at<int>(p, 0x70);
    if (ground != 0) {
        int scratch = 0;  // [esp+0x10]
        int out2[3] = {};
        fn_49fc60(g_node_5d20fc, ground, at<int>(at<void*>(e, 0xc4), 0x10), h, base, pos, dir, out, out2, &scratch, 3);
        return;
    }
    copy3(out, base);
}
RE_HOOK(0x439940, spawn_pos_random_439940, "83 ec 38 53 55 56 8b 74 24 48");

// Bei Ziel +0xc8: Zeitzähler +0xdc (ohne Bit 0x1000000) bis g_float_55c3ec hochzählen, dann prüfen, ob der Punkt aus
// global_5b7f18 oder eine passende Einheit (Bit 0x400000, Antwort 0 auf 0x21c) in Reichweite von +0xcc liegt:
// toggle_flag_1000000_43ade0(p, 0) bei Treffer, sonst (p, 1).
// FUNCTION: STTA 0x43ac00
void __cdecl near_check_toggle_43ac00(void* p) {
    if (at<int>(p, 0xc8) == 0) return;
    if (!(at<uint32_t>(p, 0x18) & 0x1000000)) {
        const double t = static_cast<double>(frame_seconds_avg()) + at<float>(p, 0xdc);
        at<float>(p, 0xdc) = static_cast<float>(t);
        if (!(t >= g_float_55c3ec)) return;
    }
    at<int>(p, 0xdc) = 0;
    float v[3];
    copy3(v, static_cast<uint8_t*>(vp(global_5b7f18_get())) + 0x18);
    const float range = at<float>(global_5b7f28_addr(), 0x58);
    const double d = vec3_dist_sq_53c960(v, &at<float>(p, 0xcc));
    const double s = static_cast<double>(range) + at<float>(p, 0xd8);
    if (!(d > s * s)) {
        toggle_flag_1000000_43ade0(p, 0);
        return;
    }
    void* list = static_cast<uint8_t*>(send_122_49ab00()) + 0xc;
    void* who = vp(input_dispatch(global_5b7ec4_get(), 0x123, at<int>(at<void*>(p, 0), 0x14), 0));
    for (void* g = list_first(list); g; g = list_next(list, g)) {
        if ((at<uint32_t>(who, 0x18) & at<uint32_t>(g, 8)) == 0) continue;
        void* sub = bytes_at(g, 0xc);
        for (void* u = list_first(sub); u; u = list_next(sub, u)) {
            const uint32_t f = at<uint32_t>(u, 0x18);
            if (!(f & 0x400000) || (f & 0x10040c8)) continue;
            if (input_dispatch(at<int>(u, 0xcc), 0x21c, 0, 0) != 0) continue;
            const double du = vec3_dist_sq_53c960(&at<float>(u, 0x20), &at<float>(p, 0xcc));
            float rad = g_float_55c318;
            if (at<float>(u, 0x88) > g_float_55c318) rad = at<float>(u, 0x88);
            const double su = static_cast<double>(rad) + at<float>(p, 0xd8);
            if (!(du > su * su)) {
                toggle_flag_1000000_43ade0(p, 0);
                return;
            }
        }
    }
    toggle_flag_1000000_43ade0(p, 1);
}
RE_HOOK(0x43ac00, near_check_toggle_43ac00, "83 ec 10 53 55 8b 6c 24 1c");

// Ausbruch des Bugholes (nur Modus +0x10 == 1 und Zustand +0xc == 0, sonst Logeintrag): fn_43c3a0, Bit 0x400000 am
// Objekt, Animation +0x48 (a3 != 0, Zustand 2) oder +0x44 mit Effekt 0x637 und Klang 0x219 (Zustand 1).
// Rückgabe: Ergebnis von list_remove_all_by_owner_494c30 (nach dem Logeintrag 0).
// FUNCTION: STTA 0x43afc0
int __cdecl erupt_start_43afc0(void* p, int a2, int a3) {
    if (at<int>(p, 0x10) != 1) {
        bt_log(s_BUGHOLE_Errupt_message_sent_to_563ed8);
        return 0;
    }
    if (at<int>(p, 0xc) != 0) {
        bt_log(s_BUGHOLE_Errupt_message_sent_to_563ea0);
        return 0;
    }
    fn_43c3a0(p, a2);
    if (!(at<uint32_t>(p, 0x18) & 0x10000000)) at<uint32_t>(at<void*>(p, 0), 0x18) |= 0x400000;
    if (a3 != 0) {
        spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x34), at<int>(p, 0x48), 0xffffffffu, cb_53f5d0, 0, 9, 0);
        spw_field_set_float_scaled_5402d0(at<void*>(p, 0x34), at<uint32_t>(p, 0x48), 0.0f);
        at<int>(p, 0xc) = 2;
        at<int>(p, 0x38) = 0;
        return list_remove_all_by_owner_494c30(at<int>(at<void*>(p, 0), 0x10));
    }
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x34), at<int>(p, 0x44), 0xffffffffu, cb_53f5d0, 0, 9, 0x3e99999a);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x34), at<uint32_t>(p, 0x44), 0.0f);
    at<int>(p, 0xc) = 1;
    at<uint32_t>(p, 0x38) = 0x41000000;  // 8.0
    int s[8];
    copy3(s, at<uint8_t*>(p, 0) + 0x20);
    s[3] = 0x3f333333;  // 0.7
    s[4] = 0x40400000;  // 3.0
    s[5] = 1;
    s[6] = 0x428c0000;  // 70.0
    s[7] = 0x32;
    input_dispatch(global_5b7ecc_get(), 0x637, ip(s), 0);
    sound_play_slot_plain_4f4870(0x219, at<uint8_t*>(p, 0) + 0x20);
    return list_remove_all_by_owner_494c30(at<int>(at<void*>(p, 0), 0x10));
}
RE_HOOK(0x43afc0, erupt_start_43afc0, "83 ec 20 56 8b 74 24 28 83 7e 10 01");

// Zufälliges Kind (1 bis +0x3c) über query_541970_ctx2_43b920 wählen, dessen Lage per fn_541430 holen und Effekt 0x1c13
// an global_5b7ee4 schicken. Rahmen wie im Original (Puffer, Nachricht, Ergebnis hintereinander), Lücken 0.
// Rückgabe: Ergebnis der Nachricht, sonst 0.
// FUNCTION: STTA 0x43b130
int __cdecl random_child_effect_43b130(void* p) {
    if (at<int>(p, 0x34) == 0) return 0;
    if (at<uint32_t>(p, 0x3c) == 0) return 0;
    const int idx = static_cast<int>(static_cast<uint32_t>(crt_rand_54e0bf()) % at<uint32_t>(p, 0x3c) + 1);
    const int id = query_541970_ctx2_43b920(p, idx);
    if (id == 0) return 0;
    int f[0x2e] = {};  // [esp+4] bis [esp+0xbc]
    int* const out = &f[0x1e];
    if (fn_541430(at<int>(p, 0x34), id, 0, -1, out, &f[0]) == 0) return 0;
    int* const s = &f[1];
    s[0] = 0x12f6;
    s[1] = out[12];
    s[2] = out[13];
    s[3] = out[14];
    s[7] = out[0];
    s[8] = out[1];
    s[9] = out[2];
    s[10] = 0x3dcccccd;  // 0.1
    s[11] = 0x41100000;  // 9.0
    s[12] = 0x3ecccccd;  // 0.4
    s[13] = 0x3f333333;  // 0.7
    s[14] = 0x3e99999a;  // 0.3
    s[16] = table_5bb148_int(0xd);
    s[17] = 0xe;
    s[18] = 0x41c80000;                     // 25.0
    s[19] = 0x40200000;                     // 2.5
    s[23] = 0x3f800000;                     // 1.0
    s[25] = static_cast<int>(0xc0800000u);  // -4.0
    s[26] = 0x40800000;                     // 4.0
    s[27] = 0x3f4ccccd;                     // 0.8
    s[28] = 0x3f800000;                     // 1.0
    return input_dispatch(global_5b7ee4_get(), 0x1c13, ip(s), 0);
}
RE_HOOK(0x43b130, random_child_effect_43b130, "81 ec b8 00 00 00 56");

// Text (cfg+0x114, Länge cfg+0x110) zeilenweise in Kleinbuchstaben lesen; Zeilen über 2 Zeichen, die nicht gleich
// dem String 0x5604e8 sind, gegen die 22 Schlüsselwörter der Tabelle 0x563b40 prüfen und bughole_read_key_43bae0(a1,
// a2, Index, Zeile) aufrufen (vor dem ersten Index 4 einmal Nachricht 0x34a an a1), sonst Logeintrag.
// FUNCTION: STTA 0x43b990
void __cdecl bughole_text_parse_43b990(int a1, int a2, void* cfg) {
    const char* text = at<const char*>(cfg, 0x114);
    char buf[1024];
    bool sent = false;
    uint32_t len = 0;
    uint32_t i = 0;
    do {
        buf[len] = static_cast<char>(fn_54e2c2(static_cast<uint8_t>(*text)));
        ++len;
        if (*text == '\n' || i == at<uint32_t>(cfg, 0x110)) {
            buf[len - 1] = 0;
            if (len > 2 && std::strcmp(buf, s_5604e8) != 0) {
                int k = 0;
                while (k < 22) {
                    const char* key = g_keyword_table_563b40[k];
                    if (strncmp_545470(buf, key, strlen_or_0(key)) == 0) break;
                    ++k;
                }
                if (k < 22) {
                    if (k == 4 && !sent) {
                        input_dispatch(a1, 0x34a, 0, 0);
                        sent = true;
                    }
                    bughole_read_key_43bae0(a1, a2, k, buf);
                } else {
                    bt_log(s_BUGHOLE_Fail_to_recognise_stri_563f64, buf);
                }
                len = 0;
            }
        }
        ++text;
        ++i;
    } while (i <= at<uint32_t>(cfg, 0x110));
}
RE_HOOK(0x43b990, bughole_text_parse_43b990, "81 ec 08 04 00 00");

// Explosionsobjekt des Bugholes anlegen: bugholeexplode2.pow laden, Objekt bei *p+0x20 (z - 1) erzeugen (+0x4c), Spur
// "bugholeexplode" (+0x40) mit Rückruf 0x439540, Animation starten, Bits in +0xc setzen, +0x7c = 100, die vier Worte
// ab global_5b7f14+0x138 nach Objekt+0x128 und p+0x80 kopieren. Rückgabe: +0x4c.
// FUNCTION: STTA 0x43c8b0
int __cdecl bughole_explode_create_43c8b0(void* p) {
    int h = 0;  // [esp+8], vom Laden geschrieben
    file_load_dispatch_wrapper_545d20(s_Export_Pows_bugholeexplode2_pow_5644fc, display_get(), &h, 0x3f800000);
    int a[8] = {};
    void* o = at<void*>(p, 0);
    a[0] = at<int>(o, 0x20);
    a[1] = at<int>(o, 0x24);
    a[2] = fbits(static_cast<float>(static_cast<double>(at<float>(o, 0x28)) - g_float_one));
    a[5] = 0x3f800000;
    a[7] = 0x3f800000;
    void* obj = dynamic_object_create_5400b0(global_5b7f14_get(), h, 0, 0, a, 0);
    at<void*>(p, 0x4c) = obj;
    const int tr = spw_find_trace_by_name_5401a0(obj, g_ptr_bugholeexplode_563b34);
    at<int>(p, 0x40) = tr;
    int ctx[2] = {ip(p), 0};  // ctx[1] ist im Original nicht gesetzt
    event_insert_type_field_5421a0(at<void*>(p, 0x4c), 0, tr, 0x439540, ctx);
    spw_entries_set_fields_flags_5405b0(at<void*>(p, 0x4c), at<int>(p, 0x40), 0xffffffffu, cb_53f5d0, 0, 9, 0);
    spw_field_set_float_scaled_5402d0(at<void*>(p, 0x4c), at<uint32_t>(p, 0x40), 0.0f);
    at<uint32_t>(at<void*>(p, 0x4c), 0xc) |= 0x8000000;
    at<uint32_t>(at<void*>(p, 0x4c), 0xc) |= 0x40;
    at<uint32_t>(at<void*>(p, 0x4c), 0xc) |= 0x200;
    at<uint32_t>(at<void*>(p, 0x4c), 0xc) |= 0x2000000;
    at<uint32_t>(p, 0x7c) = 0x42c80000;  // 100.0
    for (int off = 0x128; off < 0x138; off += 4) {
        const int g = global_5b7f14_get();
        at<int>(at<void*>(p, 0x4c), off) = at<int>(vp(g), off + 0x10);
        at<int>(p, off - 0xa8) = at<int>(at<void*>(p, 0x4c), off);
    }
    return at<int>(p, 0x4c);
}
RE_HOOK(0x43c8b0, bughole_explode_create_43c8b0, "83 ec 2c 56 57 8d 44 24 08");

// Bughole anlegen: Gelände unter *p+0x20 suchen (+0x70, sonst Logeintrag), Zeitgeber (+0x24), Nachrichten 0x34a/0x34b
// an target, Zähler und Grenzen aus global_5b7f28 (+0xac bis +0xc0), Rasterzellen, Markierung +0x50 über
// dispatch_a13_4918e0 an *p+0x20 (z + g_float_55c560) mit Farben. Rückgabe: +0x50.
// FUNCTION: STTA 0x43cba0
int __cdecl bughole_init_43cba0(void* p, int target) {
    at<int>(p, 0x34) = 0;
    at<int>(p, 0xc8) = 0;
    at<int>(p, 0x70) = 0;
    if (!(at<uint32_t>(p, 0x18) & 0x100000)) {
        void* n = find_entry_containing_point_488dc0(g_node_5d20fc, at<uint8_t*>(p, 0) + 0x20);
        at<void*>(p, 0x70) = n;
        if (!n) {
            void* o = at<void*>(p, 0);
            bt_message(s_BUGHOLE_Bughole_created_outsid_564604, static_cast<double>(at<float>(o, 0x20)),
                       static_cast<double>(at<float>(o, 0x24)));
        }
    }
    at<int>(p, 0x20) = 0;
    at<void*>(p, 0x24) = timer_ms_add_e0_537530(target, 2000, nullptr, 1);
    at<int>(p, 0xb0) = 0;
    at<int>(p, 0xb4) = 0;
    at<int>(p, 0xb8) = 0;
    at<uint32_t>(p, 0xc0) = 0x3f800000;
    at<int>(p, 0xc4) = 0;
    input_dispatch(target, 0x34a, 0, 0);
    input_dispatch(target, 0x34b, 0xd, 100);
    at<int>(p, 0x120) = 0;
    at<int>(p, 0x128) = 0;
    at<int>(p, 0x130) = 0;
    at<int>(p, 0x144) = 0;
    at<int>(p, 0x124) = 0;
    if (!(at<uint32_t>(p, 0x18) & 0x100000) && at<int>(p, 0x10) == 0) {
        at<int>(p, 0x124) = at<int>(global_5b7f28_addr(), 0xac);
    }
    at<int>(p, 0x12c) = 0;
    const int lv = at<int>(global_5b7f28_addr(), 0xb0) - 1;
    at<int>(p, 0x1f4) = lv;
    if (lv < 1) at<int>(p, 0x1f4) = 1;
    at<int>(p, 0x134) = 0;
    const int v138 = at<int>(global_5b7f28_addr(), 0xb4);
    at<int>(p, 0x13c) = 0;
    at<int>(p, 0x138) = v138;
    at<int>(p, 0x140) = at<int>(global_5b7f28_addr(), 0xc0);
    at<int>(p, 0x1e8) = at<int>(global_5b7f28_addr(), 0xb8);
    at<int>(p, 0x1ec) = at<int>(global_5b7f28_addr(), 0xbc);
    void* o = at<void*>(p, 0);
    at<int>(p, 0x1f0) = 20000;
    at<int>(p, 4) = 0;
    at<int>(p, 0x74) = 0x1b;
    at<uint32_t>(p, 0x78) = 0x3f800000;
    at<int>(p, 0x14) = 0;
    at<int>(p, 0xac) = 0;
    at<int>(p, 0xa8) = 0;
    at<uint32_t>(p, 0xa4) = 0x5bb1a2bc;  // 1e17
    at<int>(p, 0x98) = 0;
    at<int>(p, 0x9c) = 0;
    at<int>(p, 0xa0) = 0;
    at<int>(p, 0x90) = 0;
    grid_object_cells_update_4a6ca0(at<int>(send_122_49ab00(), 0x25c), o);
    o = at<void*>(p, 0);
    int v[3];
    v[0] = at<int>(o, 0x20);
    v[1] = at<int>(o, 0x24);
    v[2] = fbits(static_cast<float>(static_cast<double>(at<float>(o, 0x28)) + g_float_55c560));
    void* m = dispatch_a13_4918e0(v, 0);
    at<void*>(p, 0x50) = m;
    at<uint32_t>(m, 8) = 0xff000000u;
    at<uint32_t>(at<void*>(p, 0x50), 0x10) = 0xff000000u;
    at<uint32_t>(at<void*>(p, 0x50), 0xc) = 0xff000000u;
    at<uint32_t>(at<void*>(p, 0x50), 0x14) = 0xff00ff00u;
    at<uint32_t>(at<void*>(p, 0x50), 0x18) = 0xffff0000u;
    at<int>(p, 0x38) = 0;
    at<int>(p, 0x3c) = 0;
    at<int>(p, 0xdc) = 0;
    at<int>(p, 0x1f8) = 0;
    at<int>(p, 8) = 0;
    at<uint32_t>(p, 0xbc) = 0x41200000;  // 10.0
    return at<int>(p, 0x50);
}
RE_HOOK(0x43cba0, bughole_init_43cba0, "83 ec 0c 56 8b 74 24 14 57 33 ff");

// Bewegungsschritt mit Zeit dt: Position +0x90 aus +0x2c+0x20, Schub +0xa8..+0xb0 (Faktor +0xb4) gegen das Gelände
// prüfen und per 0x13 setzen, dann Geschwindigkeit +0x80..+0x88 (bei +0x8c): fallen (Bit 0x4000, g_float_55c464)
// oder auf Länge g_float_55c3a8 normieren, +0x9c..+0xa4 nachführen, Höhe aus +0x2c+0xc4 übernehmen bzw. begrenzen.
// FUNCTION: STTA 0x43d890
void __cdecl velocity_step_43d890(void* p, float dt) {
    uint8_t* o = at<uint8_t*>(p, 0x2c);
    copy3(bytes_at(p, 0x90), o + 0x20);
    const int st = at<int>(p, 0x60);
    if ((st == 0xc || st == 0xb) && !(at<uint32_t>(p, 0x58) & 0x4000)) {
        copy3(bytes_at(p, 0x90), o + 0x20);
        return;
    }
    if (at<float>(p, 0xb4) > g_volume_min) {
        const double k = at<float>(p, 0xb4);
        float v[3];
        v[0] = static_cast<float>(static_cast<double>(at<float>(p, 0xa8)) * k * dt + at<float>(p, 0x90));
        v[1] = static_cast<float>(static_cast<double>(at<float>(p, 0xac)) * k * dt + at<float>(p, 0x94));
        v[2] = static_cast<float>(static_cast<double>(at<float>(p, 0xb0)) * k * dt + at<float>(p, 0x98));
        if (find_entry_containing_point_488dc0(g_node_5d20fc, v)) {
            copy3(bytes_at(p, 0x90), v);
            input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x13, ip(bytes_at(p, 0x90)), ip(bytes_at(p, 0x9c)));
        }
    }
    const int c8 = at<int>(at<void*>(p, 0x2c), 0xc8);
    if (c8 != 0) input_dispatch(c8, 0x1b, 0, 0);
    if (at<int>(p, 0x8c) != 0) {
        const uint32_t f = at<uint32_t>(p, 0x58);
        if (at<int>(p, 0x60) == 0x18) {
            if (f & 0x4000) {
                at<float>(p, 0x88) = static_cast<float>(at<float>(p, 0x88) - static_cast<double>(dt) * g_float_55c464);
            } else {
                reset_state_434800(p);
            }
        } else {
            if (f & 0x4000) {
                at<float>(p, 0x88) = static_cast<float>(at<float>(p, 0x88) - static_cast<double>(dt) * g_float_55c464);
            } else {
                const double x = at<float>(p, 0x80);
                const double y = at<float>(p, 0x84);
                const double z = at<float>(p, 0x88);
                const double len = sqrt_guarded_53c9f0(static_cast<float>(x * x + y * y + z * z));
                if (len >= g_float_one) {
                    const double s = g_float_55c3a8 / len;
                    const float t0 = static_cast<float>(s * at<float>(p, 0x80));
                    const float t1 = static_cast<float>(s * at<float>(p, 0x84));
                    const double t2 = s * at<float>(p, 0x88);
                    at<float>(p, 0x80) = static_cast<float>(static_cast<double>(t0) + at<float>(p, 0x80));
                    at<float>(p, 0x84) = static_cast<float>(static_cast<double>(t1) + at<float>(p, 0x84));
                    at<float>(p, 0x88) = static_cast<float>(t2 + at<float>(p, 0x88));
                } else {
                    reset_state_4345f0(p);
                }
            }
            at<float>(p, 0x9c) = static_cast<float>(static_cast<double>(at<float>(p, 0x80)) * g_float_55c3a8);
            at<float>(p, 0xa0) = static_cast<float>(static_cast<double>(at<float>(p, 0x84)) * g_float_55c3a8);
            at<float>(p, 0xa4) = static_cast<float>(static_cast<double>(at<float>(p, 0x88)) * g_float_55c3a8);
        }
        at<float>(p, 0x98) = static_cast<float>(static_cast<double>(dt) * at<float>(p, 0x88) + at<float>(p, 0x98));
    }
    o = at<uint8_t*>(p, 0x2c);
    at<int>(p, 0x90) = at<int>(at<void*>(o, 0xc4), 0x1c);
    at<int>(p, 0x94) = at<int>(at<void*>(o, 0xc4), 0x20);
    const uint32_t f = at<uint32_t>(p, 0x58);
    if (f & 0x4000) {
        void* c4 = at<void*>(o, 0xc4);
        if (at<float>(c4, 0x24) > at<float>(p, 0x98)) {
            at<int>(p, 0x98) = at<int>(c4, 0x24);
            at<uint32_t>(p, 0x58) = f & ~0x4000u;
        }
    } else {
        at<int>(p, 0x98) = at<int>(at<void*>(o, 0xc4), 0x24);
    }
}
RE_HOOK(0x43d890, velocity_step_43d890, "83 ec 0c 53 56 8b 74 24 18 57");

// Eine Zeile der Bug-Textdatei nach Index auswerten ("%s = %d/%f/%i"): 1 Art +0x18 (1 oder 2) mit Liste, 2 Schlüssel
// +0xb8 (keyed_list_add_49b340), 3 Radius +0xbc (quadriert), 4/5 Stufe +0x54 (5: höchstens 5, Werte am Objekt +0x100),
// 6 Wert +0x30c am Objekt +0x100 (nur Typ 0xd/0xe).
// FUNCTION: STTA 0x43dec0
void __cdecl fn_43dec0(void* p, int idx, const char* line) {
    int val = 0;  // im Original ohne Vorbelegung
    char name[1024];
    switch (idx) {
        case 1:
            crt_sscanf_54d6d9(line, s_fmt_s_eq_d_5643c8, name, &val);
            if (static_cast<uint32_t>(val) < 3 && val != 0) {
                at<int>(p, 0x18) = val;
                dispatch_22b_clear_dc_434c90(p);
                list_reset_set_14_439510(p, val, 0x43d030);
            }
            return;
        case 2:
            crt_sscanf_54d6d9(line, s_fmt_s_eq_d_5643c8, name, &val);
            at<int>(p, 0xb8) = val;
            keyed_list_add_49b340(send_122_49ab00(), at<int>(p, 0x2c), val);
            return;
        case 3: {
            float* r = &at<float>(p, 0xbc);
            crt_sscanf_54d6d9(line, s_fmt_s_eq_f_564378, name, r);
            *r = static_cast<float>(static_cast<double>(*r) * *r);
            return;
        }
        case 4:
            crt_sscanf_54d6d9(line, s_fmt_s_eq_i_564344, name, &at<int>(p, 0x54));
            return;
        case 5: {
            void* q = at<void*>(p, 0x100);
            crt_sscanf_54d6d9(line, s_fmt_s_eq_i_564344, name, &val);
            if (val > 5) val = 5;
            at<int>(p, 0x54) = val;
            if (q) {
                const int t = static_cast<int>(at<float>(at<void*>(p, 0x2c), 0x8c));  // __ftol
                at<int>(q, 0x1fc) = t;
                const int v = t + at<int>(p, 0x54) * 5;
                at<int>(q, 0x1fc) = v;
                at<int>(q, 0x200) = v;
            }
            return;
        }
        case 6: {
            const int type = at<int>(at<void*>(p, 0x2c), 0x1c);
            if (type != 0xd && type != 0xe) {
                bt_log(s_BUG_UNIT_Bug_text_file_contain_5646e4);
                return;
            }
            if (crt_sscanf_54d6d9(line, s_fmt_s_eq_d_5643c8, name, &val) == 2) {
                void* q = at<void*>(p, 0x100);
                if (q) at<int>(q, 0x30c) = val;
            } else {
                bt_log(s_BUG_UNIT_Failed_to_parse_line_5646bc, line);
            }
            return;
        }
        default:
            return;
    }
}
RE_HOOK(0x43dec0, fn_43dec0, "8b 44 24 08 81 ec 04 04 00 00");

// Ziel q anlaufen: Nachricht 0x15 an +0x2c+0xc8, Blickrichtung (Bit 4: 0x1f mit normierter (+0x9c, +0xa0, 0), sonst
// 0x1e), Bit 0x10000 in +0x58, bei Debugbit 0x20 Linien zeichnen. Mit Bit 0x20000 nur target_stop_43e890 und 0.
// Rückgabe: Antwort auf 0x15.
// FUNCTION: STTA 0x43e730
int __cdecl fn_43e730(void* p, const void* q) {
    if (at<uint32_t>(p, 0x58) & 0x20000) {
        target_stop_43e890(p);
        return 0;
    }
    const int r = input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x15, ip(q), 0);
    if (at<uint8_t>(p, 0x58) & 4) {
        int v[3] = {at<int>(p, 0x9c), at<int>(p, 0xa0), 0};
        vec3_normalize_53ca50(reinterpret_cast<float*>(v));
        input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x1f, ip(v), 0);
    } else {
        input_dispatch(at<int>(at<void*>(p, 0x2c), 0xc8), 0x1e, 0, 0);
    }
    at<uint32_t>(p, 0x58) |= 0x10000;
    void* s = send_122_49ab00();
    if (s && (at<uint8_t>(s, 0x80) & 0x20)) {
        const int* qi = static_cast<const int*>(q);
        int a[3] = {qi[0], qi[1], qi[2]};
        int b[3] = {qi[0], qi[1], fbits(static_cast<float>(static_cast<double>(bitsf(qi[2])) + g_float_55c570))};
        draw_line_3d_4a61c0(a, b, 0xc8, 0, 0);
        copy3(a, at<uint8_t*>(p, 0x2c) + 0x20);
        draw_line_3d_4a61c0(a, b, 0xff, 0, 0);
    }
    return r;
}
RE_HOOK(0x43e730, fn_43e730, "83 ec 18 56 8b 74 24 20");

// Knoten (0xa4 Byte) für eine Patrouillenzone an pos anlegen: Gelände suchen (a10 == 0, sonst Höhe aus dem Raster),
// Felder setzen, Richtung a9 (sonst (0, 1, 0)), Liste +8, in die Liste des Elternknotens hängen, ohne Bit 8 in +0x20
// nearest_assign_43f650. Fehler: Logeintrag und 0.
// FUNCTION: STTA 0x43eb90
void* __cdecl fn_43eb90(void* parent, int a2, const float* pos, uint32_t a4, int a5, int a6, int a7, int a8,
                        const int* a9, int a10) {
    int v[3];
    copy3(v, pos);
    void* cell = nullptr;
    if (a10 == 0) {
        cell = find_entry_containing_point_488dc0(g_node_5d20fc, v);
        if (!cell) {
            bt_message(s_PATROLZONES_Error_Attempted_t_564810, static_cast<double>(bitsf(v[0])),
                       static_cast<double>(bitsf(v[1])), static_cast<double>(bitsf(v[2])));
            return nullptr;
        }
    } else {
        grid_tri_height_544540(global_5b7f14_get(), reinterpret_cast<float*>(v));
    }
    void* n = heap_alloc(g_869d64, 0xa4);
    if (!n) {
        bt_message(s_PATROLZONES_Error_Unable_to_a_5647c8);
        return nullptr;
    }
    std::memset(n, 0, 0xa4);
    at<int>(n, 0x14) = a2;
    at<void*>(n, 0x10) = parent;
    copy3(bytes_at(n, 0x28), v);
    at<int>(n, 0x98) = 0;
    at<int>(n, 0x20) = a6;
    at<uint32_t>(n, 0x34) = a4;
    at<int>(n, 0xa0) = a8;
    at<void*>(n, 0x24) = cell;
    at<int>(n, 0x38) = 0;
    at<int>(n, 0x1c) = a5;
    at<int>(n, 0x9c) = a7;
    if (!a9) {
        at<int>(n, 0x3c) = 0;
        at<uint32_t>(n, 0x40) = 0x3f800000;
        at<int>(n, 0x44) = 0;
    } else {
        copy3(bytes_at(n, 0x3c), a9);
    }
    list_init(bytes_at(n, 8));
    if (parent && list_push_back(bytes_at(parent, 8), n) == 0) bt_message(s_PATROLZONES_Error_adding_patro_564788);
    if (!(at<uint8_t>(n, 0x20) & 8)) nearest_assign_43f650(n);
    return n;
}
RE_HOOK(0x43eb90, fn_43eb90, "83 ec 0c 8b 44 24 18 53 55 33 ed");
