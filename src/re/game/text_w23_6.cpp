// Nachbauten aus Welle 23, Paket 6: Rückrufe, die nur als Direktwert vorkommen (Nachrichtenfunktionen von
// Tabelleneinträgen, Zeichen-, Raster- und Zustandsrückrufe), alle als naked asm 1:1 aus dem Listing. Beleg
// ghidra/dump.py <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>

// Original code in the player's exe (RST-4031).
namespace {
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const spawn_random_debris_4722c0 = re::orig<void __cdecl(const float*, int, int, float)>(0x4722c0);
auto* const c3m4_dropship_create_50baf0 = re::orig<int __cdecl(void*, float*, int)>(0x50baf0);
auto* const unit_stats_screen_draw_51f080 = re::orig<int __cdecl(int view, uint8_t* p)>(0x51f080);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const vec3_rotate_toward_53c3e0 = re::orig<void __cdecl(const float*, const float*, float, float*)>(0x53c3e0);
auto* const fld_arg_jump_54e390_53c570 = re::orig<float __cdecl(float)>(0x53c570);
}  // namespace

namespace {
template <class T = int>
T& at(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8_t*>(p) + offset);
}

auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const display_get = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const global_5b1908_get = re::orig<int __cdecl()>(0x402d40);
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const build_version = re::orig<const char* __cdecl()>(0x4042c0);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const state_toggle_f8_433d10 = re::orig<void __cdecl(void* p)>(0x433d10);
auto* const state_name_index_434410 = re::orig<int __cdecl(const char* name)>(0x434410);
auto* const dispatch_22b_clear_dc_434c90 = re::orig<int __cdecl(void*)>(0x434c90);
auto* const list_delete_by_field_c_4393c0 = re::orig<int __cdecl(void*, int)>(0x4393c0);
auto* const list_reset_set_14_439510 = re::orig<int __cdecl(void*, int, uint32_t)>(0x439510);
auto* const flags58_clear_43ea80 = re::orig<void* __cdecl(void* p)>(0x43ea80);
auto* const vectors_copy_446b80 = re::orig<int __cdecl(void* p)>(0x446b80);
auto* const copy_vec3_to_14_4554b0 = re::orig<int __cdecl(void* p, const int* q)>(0x4554b0);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const global_5b1c30_get = re::orig<int __cdecl()>(0x47a290);
auto* const text_lines_format_at_481a40 = re::orig<int __cdecl(int, int, const char*, int)>(0x481a40);
auto* const draw_marker_quad_label_48c810 =
    re::orig<int __cdecl(int dev, int vt, const float* m, uint8_t* e, int t0, int t1, int t2, int t3)>(0x48c810);
auto* const call_e4_with_flags_48cd20 = re::orig<int __cdecl(int a, void* b, int c, int d)>(0x48cd20);
auto* const link_draw_48cd60 = re::orig<int __cdecl(int ctx, uint8_t* drv, float* l)>(0x48cd60);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const fn_4f2740 =
    re::orig<int __cdecl(int, int, int, const char*, const void*, const void*, const void*, int, int, int)>(0x4f2740);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const ground_height_max_50ba30 = re::orig<float __cdecl(const float* p)>(0x50ba30);
auto* const spw_fields_init_flag10_50bce0 = re::orig<uint32_t __cdecl(uint8_t* p)>(0x50bce0);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const stss_set_terran_mode_51a9b0 = re::orig<int __cdecl(void*, void*)>(0x51a9b0);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(uint8_t* p1, uint8_t* p2)>(0x51d490);
auto* const draw_list_rects_51ef50 = re::orig<int __cdecl(int a0, void* p)>(0x51ef50);
auto* const rows_14_draw_51fdd0 = re::orig<int __cdecl(void* view, uint8_t* p)>(0x51fdd0);
auto* const count_slots_or_matching_529280 = re::orig<int __cdecl(int, void* a, int idx)>(0x529280);
auto* const entry_count_reached_5292c0 = re::orig<int __cdecl(uint8_t* a, int b, int c)>(0x5292c0);
auto* const level_select_list_draw_52a280 = re::orig<float __cdecl(void* p1, void* surface)>(0x52a280);
auto* const table_58cd38_entry = re::orig<void* __cdecl(int)>(0x52b940);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_sum_table_1c_5384b0 = re::orig<int __cdecl(int, const char*)>(0x5384b0);
auto* const global_5bcb18_set = re::orig<void __cdecl(int value)>(0x538540);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const string_draw_minus_width_538730 =
    re::orig<int __cdecl(int, int, int, float, float, float, uint32_t)>(0x538730);
auto* const string_draw_with_shadow_538780 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x538780);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x5387f0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_delete_safe = re::orig<int __cdecl(int)>(0x539000);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
}  // namespace
