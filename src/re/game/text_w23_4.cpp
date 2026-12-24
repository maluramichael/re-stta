// Nachbauten aus Welle 23, Paket 4: Rückrufe, die in der Exe nur als Direktwert vorkommen (Nachrichtenfunktionen von
// Tabelleneinträgen, Ereignis-Rückrufe, Zeichenrückrufe), 1:1 als naked asm. Beleg ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const cargoship_on_message_510080 =
    re::orig<int __cdecl(uint8_t* obj, int a2, uint32_t msg, int a4, int* a5)>(0x510080);
auto* const ds10ship_message_514780 = re::orig<int __cdecl(void*, int, uint32_t, void*, void*)>(0x514780);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quad_submit_53a900 = re::orig<int __cdecl(int, void*, int, int, int, int)>(0x53a900);
auto* const text_draw_until_width_538c40 =
    re::orig<int __cdecl(int, int, int, float, float, float, float, float, uint32_t)>(0x538c40);
}  // namespace

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const table_mark_1dc_4314d0 = re::orig<uint32_t __cdecl(void* p, int id)>(0x4314d0);
auto* const toggle_state_1c_433c90 = re::orig<int __cdecl(void* p, int on)>(0x433c90);
auto* const field_c_20_clear_433ce0 = re::orig<void* __cdecl(void* p)>(0x433ce0);
auto* const state_toggle_f8_433d10 = re::orig<void __cdecl(void* p)>(0x433d10);
auto* const state_7_random_advance_433d70 = re::orig<int __cdecl(void* p)>(0x433d70);
auto* const state_name_index_434410 = re::orig<int __cdecl(const char* name)>(0x434410);
auto* const offer_target_clear_43ea10 = re::orig<int __cdecl(void*)>(0x43ea10);
auto* const flags58_clear_43ea80 = re::orig<void* __cdecl(void* p)>(0x43ea80);
auto* const point_visible_45b250 = re::orig<int __cdecl(void* a, const float* pt)>(0x45b250);
auto* const id_list_add_45b4a0 = re::orig<int __cdecl(void* p, void* q)>(0x45b4a0);
auto* const timers_age_45b500 = re::orig<void __cdecl(void* p)>(0x45b500);
auto* const counters_differ_47a590 = re::orig<int __cdecl()>(0x47a590);
auto* const generic_flame_emit_48f550 =
    re::orig<int __cdecl(uint8_t* p, const float* pos, const float* vel, int ignore)>(0x48f550);
auto* const generic_flame_on_message_48f8b0 =
    re::orig<int __cdecl(uint8_t* obj, int a2, uint32_t msg, uint8_t* data, int a5)>(0x48f8b0);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const last_not_minus1_of3_at48_4aea90 = re::orig<int __cdecl(int)>(0x4aea90);
auto* const row_value_by_type_bit_4b1100 = re::orig<int __cdecl(void* p)>(0x4b1100);
auto* const row_field14_4b12d0 = re::orig<int __cdecl(void* obj)>(0x4b12d0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const index_by_name_59647c_4f0380 = re::orig<int __cdecl(const char*)>(0x4f0380);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const entry_find_or_create_511c10 = re::orig<int __cdecl(int, int*, int)>(0x511c10);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x51d490);
auto* const slot_counts_draw_523830 = re::orig<int __cdecl(uint8_t* target, uint8_t* p)>(0x523830);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const dynamic_object_create_arg7_540120 =
    re::orig<void* __cdecl(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g)>(
        0x540120);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace
