// Nachbauten aus Welle 23, Paket 3: Rückrufe, die nur als Direktwert vorkommen (Nachrichtenfunktionen von
// Tabelleneinträgen, Raster-, Listen-, Ereignis- und Zeichenrückrufe), Beleg ghidra/dump.py <adresse>. Drei
// Nachrichtenfunktionen (0x501d10, 0x501ec0, 0x508520) in C++ wie ihre Geschwister in text_50.cpp, der Rest als naked
// asm 1:1 aus der Disassembly (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen; abweichend nur
// DS-Präfix, Aufrufe über re::orig-Zeiger, Sprunglängen, Sprungtabellen als cmp/je-Kette). Grund für asm: x87-Werte
// bleiben zwischen den Befehlen im Register, Sprungtabellen, Aufrufe über Funktionszeiger mit EAX beim RET als
// Ergebnis. Direktwerte mit Codeadressen (push 0x41b480, Bytetabelle 0x42e6d8) bleiben Exe-Adressen.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const fn_54e710 = re::orig<void __cdecl()>(0x54e710);
auto* const entry_fade_42f2b0 = re::orig<void __cdecl(void*)>(0x42f2b0);
auto* const rotate_and_notify_4349b0 = re::orig<void __cdecl(void*, float)>(0x4349b0);
auto* const fn_4a59c0 =
    re::orig<int __cdecl(const float*, const float*, float, float*, float*, int, int, int)>(0x4a59c0);
auto* const sqrt_guarded_53c9f0 = re::orig<float __cdecl(float)>(0x53c9f0);
auto* const vec3_dist_sq_53c960 = re::orig<float __cdecl(const float*, const float*)>(0x53c960);
auto* const vec3_normalize_53ca50 = re::orig<float __cdecl(float*)>(0x53ca50);
auto* const matrix_to_quat_53cc50 = re::orig<void __cdecl(const float*, float*)>(0x53cc50);
auto* const quad_submit_53a900 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53a900);
auto* const text_draw_until_width_538c40 =
    re::orig<int __cdecl(void*, int*, int, int, float, int, float, int, float)>(0x538c40);
}  // namespace

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const id_in_set_41f9f0 = re::orig<int __cdecl(int)>(0x41f9f0);
auto* const entity_create_7b_41fc80 = re::orig<int __cdecl(int, void*)>(0x41fc80);
auto* const table_entry_at_423040 = re::orig<int __cdecl(void*, int)>(0x423040);
auto* const reset_state_424f30 = re::orig<int __cdecl(void*)>(0x424f30);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const gib_blood_spawn_42e760 = re::orig<void __cdecl(void*, const float*, int, int, int)>(0x42e760);
auto* const effect_entry_spawn_42eae0 = re::orig<void* __cdecl(int, void*)>(0x42eae0);
auto* const gib_fire_part_create_42eb90 = re::orig<void __cdecl(void*, void*, float)>(0x42eb90);
auto* const gib_sprite_spawn_42ef10 = re::orig<void __cdecl(void*, const float*, int, float, int)>(0x42ef10);
auto* const state_toggle_f8_433d10 = re::orig<void __cdecl(void* p)>(0x433d10);
auto* const state_8_random_advance_433de0 = re::orig<int __cdecl(void*)>(0x433de0);
auto* const state_24_random_advance_433ee0 = re::orig<void __cdecl(void*)>(0x433ee0);
auto* const ballistic_launch_434680 = re::orig<void __cdecl(void*)>(0x434680);
auto* const copy_vec_434960 = re::orig<void* __cdecl(void* obj)>(0x434960);
auto* const candidate_valid_43e5d0 = re::orig<int __cdecl(void*, void*, int)>(0x43e5d0);
auto* const offer_target_clear_43ea10 = re::orig<int __cdecl(void*)>(0x43ea10);
auto* const flags58_clear_43ea80 = re::orig<void* __cdecl(void* p)>(0x43ea80);
auto* const spw_reset_164_44fa80 = re::orig<int __cdecl(void*)>(0x44fa80);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const generic_flame_emit_48f550 = re::orig<int __cdecl(uint8_t*, const float*, const float*, int)>(0x48f550);
auto* const generic_flame_on_message_48f8b0 = re::orig<int __cdecl(uint8_t*, int, uint32_t, uint8_t*, int)>(0x48f8b0);
auto* const send_122_49ab00 = re::orig<int __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<uint8_t* __cdecl(int)>(0x49ad60);
auto* const fn_4a5280 =
    re::orig<int __cdecl(uint8_t*, uint8_t*, float, const float*, const float*, const int*)>(0x4a5280);
auto* const float_pair_step_4a5660 = re::orig<void __cdecl(void*, const float*, int)>(0x4a5660);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const renderer_view_reset_4aebb0 = re::orig<int __cdecl(int, void*, int)>(0x4aebb0);
auto* const entry_kind_check_4aeca0 = re::orig<int __cdecl(void*)>(0x4aeca0);
auto* const best_slot_le6_4affd0 = re::orig<int __cdecl(void*)>(0x4affd0);
auto* const table_592488_entry = re::orig<void* __cdecl(int)>(0x4b0040);
auto* const send_cmd_35fff_4cdac0 = re::orig<int __cdecl(void*, void*)>(0x4cdac0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7e88_get = re::orig<int __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<int __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7ff0_get = re::orig<int __cdecl()>(0x4f00c0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const global_5b7ff8_get = re::orig<int __cdecl()>(0x4f0ca0);
auto* const global_5b7ffc_get = re::orig<int __cdecl()>(0x4f0cb0);
auto* const node_foreach_others_set_flag31_4f15d0 = re::orig<int __cdecl(void*, int)>(0x4f15d0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, int)>(0x4f4870);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const table_5bb148_float = re::orig<float __cdecl(int)>(0x4fec10);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t*, uint8_t*)>(0x51d490);
auto* const send_35fff_table560990_0_52c2a0 = re::orig<int __cdecl(uint8_t*, uint8_t*)>(0x52c2a0);
auto* const bt_log = re::orig<int __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const system_get = re::orig<void* __cdecl(int)>(0x533fe0);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const profile_begin = re::orig<void __cdecl(void*, int)>(0x534a80);
auto* const profile_end = re::orig<void __cdecl(void*, int)>(0x534ab0);
auto* const timer_delete = re::orig<int __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<void* __cdecl(int, int, int*, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, uint32_t, int, int)>(0x538140);
auto* const input_dispatch = re::orig<int __cdecl(int, int, int, int)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(uint32_t, int, const char*, uint32_t, uint32_t, uint32_t, uint32_t)>(0x5386e0);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(uint32_t, int, const char*, uint32_t, uint32_t, uint32_t, uint32_t)>(0x5387f0);
auto* const string_draw_minus_width_shadow_538860 =
    re::orig<int __cdecl(uint32_t, int, const char*, uint32_t, uint32_t, uint32_t, uint32_t)>(0x538860);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(uint8_t*, uint8_t*, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_58_find_next_by_key_539f20 = re::orig<void* __cdecl(uint8_t*, void*, int)>(0x539f20);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_init = re::orig<int __cdecl(void*)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void*)>(0x53bf50);
auto* const list_remove = re::orig<int __cdecl(void*)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const matrix3_matrix4_identity_53d720 = re::orig<void* __cdecl(uint32_t*)>(0x53d720);
auto* const objects_frustum_cull_540ce0 = re::orig<void __cdecl(uint8_t*, uint32_t)>(0x540ce0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(uint8_t*, const char*, int, int)>(0x541a60);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
void*& g_node_5d20fc = re::global<void*>(0x5d20fc);
}  // namespace

// Nachrichtenempfänger C2M6SS4 (Zustand in (+0x2c)+8): 1 setzt Feld +4, löst die Tabelle 0x587df8 (2 Paare) auf, holt
// die Einheit aus +0x14 (0x51cb40, zweiter Wert nach +0x10) und hängt "Sgt Kursov" an sie (+0x90, Bits +0x40, Meldung
// 0x228); 2 löscht den Zustand mit Logzeile; 0xc13 meldet 0x27f an die Einheit und reiht Nachricht 2 ein. Danach weiter
// an 0x538140. Rückgabe wie EAX: dessen Ergebnis. Das Original legt den zweiten Wert (+0x18) von 0x51cb40 im
// Stapelplatz von a0 ab, hier lokal (0x51cb40 schreibt beide Werte immer).
// FUNCTION: STTA 0x501d10
int __cdecl c2m6_ss4_on_message_501d10(void* a0, int a1, uint32_t code, int a3, int a4) {
    int* const st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (code == 0xc13) {
        if (uint8_t* u = send_11a_49ad60(st[4])) input_dispatch(at<int>(u, 0xcc), 0x27f, 0, 0);
        message_queue_add_norc_5381f0(reinterpret_cast<int>(a0), 2, 0, 0);
    } else if (code == 1) {
        st[1] = a3;
        entries_resolve_type8_pairs_51ca70(a3, 0x587df8, 2);
        st[4] = 0;
        int v14 = 0, v18 = 0;
        obj_inner_get_14_18_51cb40(at<void*>(a0, 0x14), &v14, &v18);
        st[4] = v18;
        if (uint8_t* u = send_11a_49ad60(v18)) {
            if (char* e = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]),
                                                     reinterpret_cast<const char*>(0x587e30))) {
                at<uint8_t*>(e, 0x90) = u;
                at<uint32_t>(e, 0x40) = (at<uint32_t>(e, 0x40) & ~3u) | 4;
                input_dispatch(at<int>(u, 0xcc), 0x228, 1, 0);
            }
        }
    } else if (code == 2) {
        if (st[0] != 0) st[0] = 0;
        bt_log(reinterpret_cast<const char*>(0x587e3c));
    }
    return message_on_2_release_notify_538140(a0, a1, code, a3, a4);
}
RE_HOOK(0x501d10, c2m6_ss4_on_message_501d10, "51 53 8b 5c 24 0c 55");

// Nachrichtenempfänger C2M6SS5, wie 0x501d10 mit Feld +0xc statt +0x10, Tabelle 0x587e50 (3 Paare) und "Col Chaplin";
// zusätzlich 0xc14 mit Daten+0xc == 1: Meldung 0x93d an global_5b7ec8. Danach weiter an 0x538140, Rückgabe dessen
// Ergebnis.
// FUNCTION: STTA 0x501ec0
int __cdecl c2m6_ss5_on_message_501ec0(void* a0, int a1, uint32_t code, int a3, int a4) {
    int* const st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (code > 0xc13) {
        if (code == 0xc14 && at<int>(reinterpret_cast<void*>(a4), 0xc) == 1)
            input_dispatch(global_5b7ec8_get(), 0x93d, 0, 0);
    } else if (code == 0xc13) {
        if (uint8_t* u = send_11a_49ad60(st[3])) input_dispatch(at<int>(u, 0xcc), 0x27f, 0, 0);
        message_queue_add_norc_5381f0(reinterpret_cast<int>(a0), 2, 0, 0);
    } else if (code == 1) {
        st[1] = a3;
        entries_resolve_type8_pairs_51ca70(a3, 0x587e50, 3);
        st[3] = 0;
        int v14 = 0, v18 = 0;
        obj_inner_get_14_18_51cb40(at<void*>(a0, 0x14), &v14, &v18);
        st[3] = v18;
        if (uint8_t* u = send_11a_49ad60(v18)) {
            if (char* e = table_entry_by_name_51bb70(reinterpret_cast<uint8_t*>(st[1]),
                                                     reinterpret_cast<const char*>(0x587ea0))) {
                at<uint8_t*>(e, 0x90) = u;
                at<uint32_t>(e, 0x40) = (at<uint32_t>(e, 0x40) & ~3u) | 4;
                input_dispatch(at<int>(u, 0xcc), 0x228, 1, 0);
            }
        }
    } else if (code == 2) {
        if (st[0] != 0) st[0] = 0;
        bt_log(reinterpret_cast<const char*>(0x587eac));
    }
    return message_on_2_release_notify_538140(a0, a1, code, a3, a4);
}
RE_HOOK(0x501ec0, c2m6_ss5_on_message_501ec0, "51 53 8b 5c 24 0c 55");

// Nachrichtenempfänger C2M7SS5 (Zustand in (+0x2c)+8): 1 setzt +8 = a3, +0xc = a4[0], löst die Tabelle 0x588e78 (2
// Paare) auf und legt die beiden Werte aus 0x51cb40 (Objekt +0x14) in +0x1c und +0x10 ab; 2 schreibt eine Logzeile;
// 0xc13 reiht Nachricht 2 ein; 0xc14 je nach a4[3]: 0 meldet 0x1c17 an die Einheit aus +0x1c und setzt Flag 31 an den
// Knoten "bNode" (0x4f15d0), 1 meldet 0x93d an global_5b7ec8; danach Logzeile "[%s]" mit a4[6]. Weiter an 0x538140,
// Rückgabe dessen Ergebnis. Das Original legt den ersten Wert von 0x51cb40 im Stapelplatz von a0 ab, hier lokal
// (0x51cb40 schreibt beide).
// FUNCTION: STTA 0x508520
int __cdecl c2m7_ss5_on_message_508520(void* a0, int a1, uint32_t code, int a3, int* a4) {
    int* const st = at<int*>(at<void*>(a0, 0x2c), 8);
    if (code > 0xc13) {
        if (code == 0xc14) {
            const int kind = a4[3];
            if (kind == 0) {
                if (uint8_t* u = send_11a_49ad60(st[7])) input_dispatch(at<int>(u, 0xcc), 0x1c17, 0, 0);
                node_foreach_others_set_flag31_4f15d0(g_node_5d20fc, 0x571830);
            } else if (kind == 1) {
                input_dispatch(global_5b7ec8_get(), 0x93d, 0, 0);
            }
            bt_log(reinterpret_cast<const char*>(0x5872a0), a4[6]);
        }
    } else if (code == 0xc13) {
        message_queue_add_norc_5381f0(reinterpret_cast<int>(a0), 2, 0, 0);
    } else if (code == 1) {
        st[2] = a3;
        st[3] = a4[0];
        entries_resolve_type8_pairs_51ca70(a3, 0x588e78, 2);
        int v14 = 0, v18 = 0;
        obj_inner_get_14_18_51cb40(at<void*>(a0, 0x14), &v14, &v18);
        st[7] = v14;
        st[4] = v18;
    } else if (code == 2) {
        bt_log(reinterpret_cast<const char*>(0x588e94));
    }
    return message_on_2_release_notify_538140(a0, a1, code, a3, reinterpret_cast<int>(a4));
}
RE_HOOK(0x508520, c2m7_ss5_on_message_508520, "51 53 8b 5c 24 14 55");
