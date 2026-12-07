// Nachbauten aus Welle 24, Paket 9 (0x4edb00 bis 0x5028d0): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const terrain_render_setup_get = re::orig<int __cdecl()>(0x4014e0);
auto* const terrain_render_get = re::orig<int __cdecl()>(0x4014f0);
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const frame_step_402410 = re::orig<int __cdecl()>(0x402410);
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const unk_5b18a8_set = re::orig<void __cdecl(int)>(0x402470);
auto* const terrain_precache_4024e0 = re::orig<int __cdecl(const char* name)>(0x4024e0);
auto* const obj_5b18f4_field58_exchange = re::orig<int __cdecl(int v)>(0x402d50);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const global_5b191c_get = re::orig<int __cdecl()>(0x402e70);
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);
auto* const global_56078c_get = re::orig<int __cdecl()>(0x403020);
auto* const options_apply_56078c_403040 = re::orig<int __cdecl()>(0x403040);
auto* const terrain_lod_set_403070 = re::orig<int __cdecl(int mode)>(0x403070);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const names_lists_create_403610 =
    re::orig<void* __cdecl(int p1, int p2, void* p3, uint8_t* p4, int p5, int count)>(0x403610);
auto* const names_lists_free_403730 = re::orig<int __cdecl(void* s)>(0x403730);
auto* const input_dispatch_1014_p4_404210 = re::orig<int __cdecl(int, int, int, int, int)>(0x404210);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const chain_405570 = re::orig<int __cdecl(int)>(0x405570);
auto* const find_next_by_key_405590 = re::orig<void* __cdecl(int, int)>(0x405590);
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const rect_update_all_405600 = re::orig<int __cdecl(void*, float, float)>(0x405600);
auto* const list_set_obj_48_405670 = re::orig<int __cdecl(void*, int)>(0x405670);
auto* const obj_set_flag4_list_4056a0 = re::orig<int __cdecl(void*, int)>(0x4056a0);
auto* const node_reparent_list_405710 = re::orig<int __cdecl(void*, int)>(0x405710);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const state_name_index_434410 = re::orig<int __cdecl(const char* name)>(0x434410);
auto* const pow_slots_alloc_458780 = re::orig<int __cdecl(int* pp, unsigned count)>(0x458780);
auto* const pow_slot_set_first_free_4587e0 = re::orig<int __cdecl(int, const void*, unsigned)>(0x4587e0);
auto* const pow_slots_call_458ff0_458830 = re::orig<int __cdecl(int* p, unsigned n)>(0x458830);
auto* const pow_slots_call_459260_458870 = re::orig<int __cdecl(int* p, unsigned n)>(0x458870);
auto* const free_array_4588f0 = re::orig<int __cdecl(void** pp, uint32_t n)>(0x4588f0);
auto* const send_15_479fc0 = re::orig<int __cdecl(int)>(0x479fc0);
auto* const input_dispatch_14_479fe0 = re::orig<int __cdecl(uint32_t)>(0x479fe0);
auto* const global_5b1c30_get = re::orig<int __cdecl()>(0x47a290);
auto* const call_47a170_47a510 = re::orig<int __cdecl(int a)>(0x47a510);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const swap_5b1cd4_47a540 = re::orig<int __cdecl(int)>(0x47a540);
auto* const state_reset_47ca20 = re::orig<int __cdecl(void*)>(0x47ca20);
auto* const pick_ground_point_47fd70 = re::orig<int __cdecl(const float* screen, float* out)>(0x47fd70);
auto* const min_dist_4811e0 = re::orig<float __cdecl()>(0x4811e0);
auto* const message_queue_create_481b70 = re::orig<int __cdecl()>(0x481b70);
auto* const free_lists_and_post_2_481ba0 = re::orig<int __cdecl()>(0x481ba0);
auto* const placement_file_import_487a90 = re::orig<int __cdecl(const char* /*mission*/)>(0x487a90);
auto* const object_free_48d9e0 = re::orig<int __cdecl(void* p)>(0x48d9e0);
auto* const net_construct_48da00 =
    re::orig<void* __cdecl(int heap_arg, int size, int arg3, const char* mission)>(0x48da00);
auto* const fn_48f060 = re::orig<int __cdecl(int, int, int, int, int, int, int, int)>(0x48f060);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const callback_entry_new_4920a0 = re::orig<void* __cdecl(int a, int b)>(0x4920a0);
auto* const list_release_all_492130 = re::orig<void __cdecl(void* p)>(0x492130);
auto* const vec3_store_5b3be4_493a80 = re::orig<int __cdecl(void* p)>(0x493a80);
auto* const text_slot_set_493aa0 = re::orig<int __cdecl(uint32_t idx, const char* s)>(0x493aa0);
auto* const text_slots_init_493b70 =
    re::orig<int __cdecl(int a1, int a2, const int* a3, int a4, int a5, int a6, int a7, int a8)>(0x493b70);
auto* const pools_and_slots_clear_493c10 = re::orig<int __cdecl()>(0x493c10);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_125_49ab80 = re::orig<int __cdecl(int, int, int)>(0x49ab80);
auto* const send_126_computer_49ac80 = re::orig<int __cdecl(int, int, int)>(0x49ac80);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const send_137_49b2f0 = re::orig<int __cdecl(int arg)>(0x49b2f0);
auto* const obj_new_40_4a0920 = re::orig<void* __cdecl(void* h, int a2, void* obj, float f)>(0x4a0920);
auto* const obj_free_with_lists_4a0a30 = re::orig<int __cdecl(void* p)>(0x4a0a30);
auto* const grid_visit_radius_cb4a6060_4a6010 = re::orig<void __cdecl(void* p, float radius, int c)>(0x4a6010);
auto* const grid_visit_radius_sq_cb4a6900_4a6970 =
    re::orig<void __cdecl(void* p, float radius, int c, uint32_t want, uint32_t skip)>(0x4a6970);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const send_714_4a71d0 = re::orig<int __cdecl()>(0x4a71d0);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const dispatch_state_refresh_4adfb0 = re::orig<int __cdecl()>(0x4adfb0);
auto* const icon_tables_load_4ae7e0 = re::orig<void* __cdecl()>(0x4ae7e0);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const obj_free_with_slots_4aee70 = re::orig<int __cdecl(int)>(0x4aee70);
auto* const fn_4af440 = re::orig<uint8_t* __cdecl(const char*)>(0x4af440);
auto* const fn_4afa00 = re::orig<int __cdecl(int, void*)>(0x4afa00);
auto* const best_slot_le6_4affd0 = re::orig<int __cdecl(void*)>(0x4affd0);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const slot_by_field40_from_24_4b03e0 = re::orig<int __cdecl(int, int)>(0x4b03e0);
auto* const any_slot_field_ac_is_1_4b16d0 = re::orig<int __cdecl(void* p)>(0x4b16d0);
auto* const send_cmd_35fff_4cdac0 = re::orig<int __cdecl(int, int, int)>(0x4cdac0);
auto* const global_5b86bc_exchange = re::orig<int __cdecl(int v)>(0x4edad0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ebc_getf = re::orig<float __cdecl()>(0x4edaf0);
auto* const terrain_load_4efc80 = re::orig<int __cdecl(void* p)>(0x4efc80);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7ed0_get = re::orig<void* __cdecl()>(0x4f0040);
auto* const global_5b7efc_get = re::orig<int __cdecl()>(0x4f0060);
auto* const global_5b7f00_get = re::orig<int __cdecl()>(0x4f0070);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7ff0_get = re::orig<int __cdecl()>(0x4f00c0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const misscont_create_units_4f00e0 = re::orig<int __cdecl(uint8_t* obj)>(0x4f00e0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const table_596478_entry_by_name_4f03e0 = re::orig<void* __cdecl(const char*)>(0x4f03e0);
auto* const init_globals_5b7ba0_4f0b40 =
    re::orig<uint8_t* __cdecl(int a, uint32_t b, int c, int d, int e, float f)>(0x4f0b40);
auto* const slots_5b86c8_recycle_4f0bf0 = re::orig<int __cdecl()>(0x4f0bf0);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const send_926_4f0cd0 = re::orig<int __cdecl(int)>(0x4f0cd0);
auto* const mission_object_callbacks_register_4f0df0 = re::orig<int __cdecl()>(0x4f0df0);
auto* const first_nonzero_field_c8_4f0fc0 = re::orig<int __cdecl(void* p)>(0x4f0fc0);
auto* const random_angle_init_4f1000 = re::orig<int __cdecl(void* p)>(0x4f1000);
auto* const random_angle_update_4f10b0 = re::orig<void __cdecl(void* p)>(0x4f10b0);
auto* const copy_global_block_5b82a4_4f12b0 = re::orig<int* __cdecl(int*, float*)>(0x4f12b0);
auto* const misscont_spawn_uber_bugholes_4f1330 = re::orig<int __cdecl()>(0x4f1330);
auto* const feature_class_lookup_4f2070 = re::orig<void __cdecl()>(0x4f2070);
auto* const table_instance_new_35_4f2100 = re::orig<uint8_t* __cdecl(int a)>(0x4f2100);
auto* const input_dispatch_1014_5b7e88_4f2140 = re::orig<int __cdecl(int a)>(0x4f2140);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const misscont_add_retrieval_icon_4f2360 = re::orig<int __cdecl(int, void* unit, void* mc)>(0x4f2360);
auto* const entries_7a0_recycle_4f2530 = re::orig<int __cdecl()>(0x4f2530);
auto* const global_5b7e90_set77c = re::orig<int __cdecl(int v)>(0x4f2590);
auto* const unit_copy_all_blocks_4f26b0 = re::orig<void __cdecl(uint8_t* a)>(0x4f26b0);
auto* const zone_reset_4f29c0 = re::orig<int __cdecl(uint8_t* p)>(0x4f29c0);
auto* const rzone_table_update_4f2b10 = re::orig<void __cdecl(void*, void*, int)>(0x4f2b10);
auto* const table_entry_flag4_set_4f2d00 = re::orig<int __cdecl(int)>(0x4f2d00);
auto* const table_entries_update_4f2ea0 = re::orig<int __cdecl()>(0x4f2ea0);
auto* const misscont_lock_rzone_4f3290 = re::orig<void __cdecl(uint8_t*)>(0x4f3290);
auto* const table_active_id_4f3350 = re::orig<int __cdecl()>(0x4f3350);
auto* const camera_control_timer_4f3950 = re::orig<void __cdecl(int /*unused*/, uint8_t* p)>(0x4f3950);
auto* const global_5b7e84_exchange = re::orig<int __cdecl(int)>(0x4f3a20);
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const sound_table_597c80_by_mask_4f4550 = re::orig<int __cdecl(uint32_t)>(0x4f4550);
auto* const sample_free_by_mask_4f4590 = re::orig<void __cdecl(uint32_t)>(0x4f4590);
auto* const voice_samples_load_4f45d0 = re::orig<int __cdecl(int)>(0x4f45d0);
auto* const sample_free_ranges_0_to_9_4f47f0 = re::orig<int __cdecl()>(0x4f47f0);
auto* const sound_table_592498_each_4f4810 = re::orig<int __cdecl()>(0x4f4810);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_all_4f4d60 = re::orig<void __cdecl()>(0x4f4d60);
auto* const sound_buffer_get = re::orig<int __cdecl()>(0x4f4f20);
auto* const sound_listener_update_4f4f60 = re::orig<int __cdecl(int* state, const float* m, int flag)>(0x4f4f60);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_stream_play_4f5260 = re::orig<int __cdecl(int)>(0x4f5260);
auto* const sound_say_channel_4f5350 = re::orig<int __cdecl(int a, int b, int c)>(0x4f5350);
auto* const in_view_range_4f5900 = re::orig<int __cdecl(int, int)>(0x4f5900);
auto* const send_b14_via_5b7f00_4f5980 = re::orig<int __cdecl()>(0x4f5980);
auto* const send_b13_via_5b7f00_4f59a0 = re::orig<int __cdecl()>(0x4f59a0);
auto* const tacmap_load_and_copy_4f6bb0 = re::orig<void __cdecl(uint8_t* p, int second)>(0x4f6bb0);
auto* const quad_draw_4f7260 =
    re::orig<void __cdecl(uint8_t* a, uint8_t* b, float x, float y, int z, const float* uv, const float* wh)>(0x4f7260);
auto* const point_add_scaled_4f7440 = re::orig<int __cdecl(uint8_t* p, const float* v, int c, int d, int e)>(0x4f7440);
auto* const list_points_add_scaled_4f75c0 = re::orig<int __cdecl(uint8_t* p)>(0x4f75c0);
auto* const slots_points_add_scaled_4f7670 = re::orig<int __cdecl(uint8_t* p)>(0x4f7670);
auto* const send_b14_via_5b7efc_4f7870 = re::orig<int __cdecl()>(0x4f7870);
auto* const send_b13_via_5b7efc_4f7890 = re::orig<int __cdecl()>(0x4f7890);
auto* const send_b2a_via_5b7efc_4f78b0 = re::orig<int __cdecl(int)>(0x4f78b0);
auto* const send_b17_via_5b7efc_4f78d0 = re::orig<int __cdecl()>(0x4f78d0);
auto* const slots_points_add_clipped_4f7b80 = re::orig<int __cdecl(uint8_t* p)>(0x4f7b80);
auto* const list_points_add_clipped_4f7c10 = re::orig<int __cdecl(uint8_t* p)>(0x4f7c10);
auto* const tacmap_load_4f9280 = re::orig<void __cdecl(uint8_t* p, int second)>(0x4f9280);
auto* const quad_draw_textured_4f9780 =
    re::orig<int __cdecl(uint8_t* a, uint8_t* b, uint8_t* c, float x, float y, uint32_t z)>(0x4f9780);
auto* const rotated_quad_draw_4f98e0 = re::orig<void __cdecl(int, int, float, float, int, int, float)>(0x4f98e0);
auto* const set_view_params_4f9ce0 = re::orig<int __cdecl(int, int, int, int, int)>(0x4f9ce0);
auto* const sound_get_volume_4f9dd0 = re::orig<double __cdecl()>(0x4f9dd0);
auto* const send_b23_then_b1f_1_4f9e00 = re::orig<int __cdecl()>(0x4f9e00);
auto* const send_b29_via_5b7efc_4f9f00 = re::orig<int __cdecl()>(0x4f9f00);
auto* const sphere_quads_draw_4f9f60 =
    re::orig<int __cdecl(uint8_t* dev, void* mstack, uint8_t* obj, int, int, int, float rx, float rz, uint32_t n_around,
                         uint32_t n_rings, int a10, uint32_t color)>(0x4f9f60);
auto* const nodes_type_c_cwarm_spawn_4fabd0 = re::orig<int __cdecl()>(0x4fabd0);
auto* const nodes_type_8_params_msg_4fe6e0 = re::orig<int __cdecl()>(0x4fe6e0);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const table_instance_new_1e_51ac20 = re::orig<int __cdecl(void* a)>(0x51ac20);
auto* const send_2_and_clear_5bb1a0_51ac50 = re::orig<int __cdecl()>(0x51ac50);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const obj_inner_get_14_18_51cb40 = re::orig<int __cdecl(void*, int*, int*)>(0x51cb40);
auto* const field30_exchangef_51cbf0 = re::orig<float __cdecl(void*, int)>(0x51cbf0);
auto* const global_5bb1a8_addr = re::orig<void* __cdecl()>(0x52b930);
auto* const table_58cd38_entry = re::orig<void* __cdecl(int)>(0x52b940);
auto* const table_58cd38_get4 = re::orig<int __cdecl(int)>(0x52b950);
auto* const send_1115_to_5b191c_52c990 = re::orig<int __cdecl(int a, int b)>(0x52c990);
auto* const send_1117_to_5b191c_52c9c0 = re::orig<int __cdecl(int a)>(0x52c9c0);
auto* const send_1118_to_5b191c_52c9f0 = re::orig<int __cdecl(int a)>(0x52c9f0);
auto* const send_1213_to_5b7ffc_52cf50 = re::orig<int __cdecl(int, int)>(0x52cf50);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const table_instance_new_20_530c30 = re::orig<uint8_t* __cdecl(uint8_t* a, int b)>(0x530c30);
auto* const send_msg2_530c50 = re::orig<int __cdecl(void*)>(0x530c50);
auto* const input_dispatch_1714_530c90 = re::orig<int __cdecl(void* a)>(0x530c90);
auto* const input_dispatch_1718_530d00 = re::orig<int __cdecl(int)>(0x530d00);
auto* const registry_read_struct = re::orig<int __cdecl(const char* name, void* data, DWORD size)>(0x5317f0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const heap_reset = re::orig<int __cdecl(int)>(0x5322c0);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const spw_types_recreate_532c90 = re::orig<void* __cdecl()>(0x532c90);
auto* const table280_bit7_533480 = re::orig<int __cdecl(void*, uint32_t)>(0x533480);
auto* const table_284_not_280_5334a0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334a0);
auto* const input_device_at = re::orig<uint32_t* __cdecl(int)>(0x5337a0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const global_5bca60_exchange = re::orig<int __cdecl(int v)>(0x534490);
auto* const atan_ratio_tan_tan_535640 = re::orig<float __cdecl(int, float)>(0x535640);
auto* const view_create_535680 = re::orig<void* __cdecl(
    uint8_t* a, int p2, int p3, uint8_t* p4, int p5, const int* p6, const int* p7, int p8, int p9, int p10, int* p11,
    float p12, float p13, int p14, int p15, int p16, float p17, float p18, int p19)>(0x535680);
auto* const view_node_release_535950 = re::orig<int __cdecl(uint8_t* p)>(0x535950);
auto* const fieldc_clear_535c40 = re::orig<int __cdecl(int)>(0x535c40);
auto* const fieldc_set_535c50 = re::orig<int __cdecl(int)>(0x535c50);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const node_delete_535cc0 = re::orig<int __cdecl(void*)>(0x535cc0);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const field58_exchange_5365d0 = re::orig<int __cdecl(void* p, int v)>(0x5365d0);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const field1c_get_537550 = re::orig<int __cdecl(void* p)>(0x537550);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const object_cleanup_by_key_538120 = re::orig<int __cdecl(int key)>(0x538120);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const table_500_find_by_key_5382c0 = re::orig<void* __cdecl(int)>(0x5382c0);
auto* const receivers_block_538320 = re::orig<int __cdecl(void* p)>(0x538320);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const object_remove_by_key_5391e0 = re::orig<int __cdecl(int)>(0x5391e0);
auto* const objects_remove_all_539b00 = re::orig<int __cdecl()>(0x539b00);
auto* const object_with_children_free_539ca0 = re::orig<void __cdecl(void*)>(0x539ca0);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(int, int)>(0x53a010);
auto* const quad_submit_53a900 = re::orig<int __cdecl(int, void*, int, int, int, int)>(0x53a900);
auto* const quad_submit_offset_53ad60 = re::orig<int __cdecl(void*, int, float, float, float, uint32_t)>(0x53ad60);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const sprite_quad_clipped_centered_53b3e0 =
    re::orig<int __cdecl(void* /*view*/, void* /*sprite*/, float /*x*/, float /*y*/, int /*color_a*/, int /*color_b*/,
                         const float* /*clip*/)>(0x53b3e0);
auto* const sprite_quad_clipped_scaled_53b680 =
    re::orig<int __cdecl(void* /*view*/, void* /*sprite*/, float /*x*/, float /*y*/, int /*color_a*/, int /*color_b*/,
                         const float* /*clip*/, float /*scale*/)>(0x53b680);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const pack_floats_to_rgba_53c640 = re::orig<int __cdecl(const float*, uint32_t*)>(0x53c640);
auto* const vec3_transform = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c760);
auto* const stack_top_53c8f0 = re::orig<void* __cdecl(void*)>(0x53c8f0);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const tess_node_recycle_53e5b0 = re::orig<int __cdecl(void*)>(0x53e5b0);
auto* const object_create_53ea20 = re::orig<uint8_t* __cdecl(int a, int b, int c, int d)>(0x53ea20);
auto* const object_destroy_53ec50 = re::orig<int __cdecl(uint8_t* p)>(0x53ec50);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const copy3_to_28_53f260 = re::orig<void* __cdecl(void*, const int*)>(0x53f260);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const set_value_and_square_540cb0 = re::orig<float __cdecl(float v)>(0x540cb0);
auto* const global_5c6b98_exchangef = re::orig<float __cdecl(float v)>(0x540cd0);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const spw_types_release_all_546fc0 = re::orig<int __cdecl()>(0x546fc0);
auto* const tree_mask_collect_field_ec_54a480 = re::orig<uint32_t __cdecl(uint8_t* p)>(0x54a480);
auto* const global_5ad720_exchange = re::orig<int __cdecl(int)>(0x54a4a0);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const crt_acos_54e1c0 = re::orig<double()>(0x54e1c0);
}  // namespace

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4e.cpp, c1m1d_deploy_squads_4ec690).
// Ruft u. a. options_get, renderer_table, sub_402450, global_5b86bc_exchange; Texte "ObjectCull", "ObjectRadius"; 5
// Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x4edb00
__declspec(naked) int __cdecl fn_4edb00() {
    __asm {
        sub esp, 0x7c
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x88]
        push esi
        mov esi, dword ptr [esp + 0x98]
        push edi
        mov edi, dword ptr [esp + 0x98]
        cmp edi, 0x10
        ja L_4ef1a2
        cmp edi, 0x10
        jz L_4ef17f
        lea eax, dword ptr [edi - 0x1]
        cmp eax, 0x7
        ja L_4eea0f
        cmp eax, 0
        je L_4edb41
        cmp eax, 1
        je L_4eea3c
        cmp eax, 2
        je L_4eea0f
        cmp eax, 3
        je L_4eea0f
        cmp eax, 4
        je L_4eef28
        cmp eax, 5
        je L_4ef0d8
        cmp eax, 6
        je L_4eea0f
        cmp eax, 7
        je L_4eeff0
        int 3  // Sprungtabelle 0x4ef958 (8 Einträge), eax vorher geprüft
    L_4edb41:
        mov ecx, 0x205
        xor eax, eax
        mov edi, 0x5b7e90
        mov dword ptr ds:[0x5b7e88], ebp
        rep stosd
        call dword ptr [options_get]
        mov eax, dword ptr [eax + 0x10]
        xor ebx, ebx
        sub eax, ebx
        jz L_4edb90
        dec eax
        jz L_4edb86
        dec eax
        jnz L_4edbb6
        call dword ptr [renderer_table]
        push ebx
        mov esi, eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [esi + 0x98]
        push ebx
        call dword ptr [global_5b86bc_exchange]
        push ebx
        jmp L_4edbae
    L_4edb86:
        call dword ptr [renderer_table]
        mov esi, eax
        push ebx
        jmp L_4edb99
    L_4edb90:
        call dword ptr [renderer_table]
        mov esi, eax
        push 0x1
    L_4edb99:
        call dword ptr [sub_402450]
        push eax
        call dword ptr [esi + 0x98]
        push 0x1
        call dword ptr [global_5b86bc_exchange]
        push 0x1
    L_4edbae:
        call dword ptr [global_5bca60_exchange]
        add esp, 0x10
    L_4edbb6:
        call dword ptr [options_apply_56078c_403040]
        call dword ptr [engine_noop]
        lea eax, dword ptr [esp + 0x10]
        push 0x4
        push eax
        push 0x585388
        call dword ptr [registry_read_struct]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4edbef
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x1c], ebx
        mov dword ptr [esp + 0x18], ecx
        fild qword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        jmp L_4edbf7
    L_4edbef:
        mov dword ptr [esp + 0x18], 0x431d0000
    L_4edbf7:
        mov edx, dword ptr [esp + 0x18]
        push edx
        call dword ptr [set_value_and_square_540cb0]
        lea eax, dword ptr [esp + 0x14]
        push 0x4
        push eax
        push 0x585378
        fstp st
        call dword ptr [registry_read_struct]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4edc32
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x1c], ebx
        mov dword ptr [esp + 0x18], ecx
        fild qword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        jmp L_4edc3a
    L_4edc32:
        mov dword ptr [esp + 0x18], 0x40800000
    L_4edc3a:
        mov edx, dword ptr [esp + 0x18]
        push edx
        call dword ptr [global_5c6b98_exchangef]
        fstp st
        call dword ptr [engine_noop]
        mov ecx, 0x28
        xor eax, eax
        mov edi, 0x5b82cc
        push 0x1
        rep stosd
        mov dword ptr ds:[0x5b836c], ebx
        mov dword ptr ds:[0x5b8370], ebx
        mov dword ptr ds:[0x5b8614], ebx
        mov dword ptr ds:[0x5b8618], ebx
        call dword ptr [global_5b7e84_exchange]
        push 0x2
        call dword ptr [global_5b7e90_set77c]
        mov dword ptr ds:[0x5cee08], ebx
        call dword ptr [engine_noop]
        push 0x1
        push ebx
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        mov dword ptr ds:[0x5b7e90], eax
        call dword ptr [engine_noop]
        push 0xa
        call dword ptr [send_1117_to_5b191c_52c9c0]
        push ebx
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x24
        push -0x1
        push 0x415
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [fn_4af440]
        mov dword ptr ds:[0x5b7f24], eax
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f24]
        add eax, 0xd8
        push eax
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov ecx, 0x32
        mov esi, eax
        mov edi, 0x5b7f28
        rep movsd
        mov ecx, dword ptr ds:[0x5b7f24]
        push ecx
        call dword ptr [any_slot_field_ac_is_1_4b16d0]
        add esp, 0x14
        cmp eax, 0x1
        jnz L_4edd16
        inc dword ptr ds:[0x5b7fc0]
    L_4edd16:
        mov edx, dword ptr ds:[0x5b7f30]
        push ebx
        push edx
        push 0x1116
        call dword ptr [global_5b191c_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [frame_step_402410]
        call dword ptr [engine_noop]
        push 0x5b7e90
        mov dword ptr ds:[0x5be668], 0x2
        mov dword ptr ds:[0x5b7ebc], 0x411ccccd
        mov dword ptr ds:[0x5b7ec0], 0x3dd0fac6
        call dword ptr [random_angle_init_4f1000]
        push 0x1
        push ebx
        push 0x64
        push ebp
        call dword ptr [timer_ms_add_e0_537530]
        push ebx
        push 0x1
        push 0x3f800000
        push ebx
        mov dword ptr ds:[0x5b82c0], eax
        call dword ptr [object_create_53ea20]
        mov dword ptr ds:[0x5b7f14], eax
        call dword ptr [engine_noop]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x58]
        push ebx
        rep stosd
        mov ecx, dword ptr ds:[0x5b7f14]
        mov dword ptr [esp + 0x68], eax
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x70], eax
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x60], eax
        lea eax, dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0x74], 0x3f800000
        push eax
        push -0x1
        push ebx
        push 0x2bb
        push ecx
        mov dword ptr [esp + 0x78], 0x42480000
        mov dword ptr [esp + 0x8c], 0x3f800000
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x4c
        mov dword ptr ds:[0x5b7f18], eax
        call dword ptr [engine_noop]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x28]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x30]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x14]
        push 0x3f32b8c2
        call dword ptr [sub_402450]
        push eax
        call dword ptr [atan_ratio_tan_tan_535640]
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr ds:[0x5b7f80]
        add esp, 0x8
        push 0x3f
        push 0x3f32b8c2
        push edx
        push 0x3f800000
        push 0x3f800000
        push ebx
        push eax
        push 0x6
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax]
        add esp, 0x4
        push ecx
        push ebx
        push ebx
        push 0x6
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0xc]
        add esp, 0x4
        push edx
        push 0x6
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        lea ecx, dword ptr [esp + 0x3c]
        lea edx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push edx
        push 0x6
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr ds:[0x5b7f18]
        mov edx, dword ptr ds:[0x5b7f14]
        add esp, 0x4
        push eax
        push ebx
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        call dword ptr [view_create_535680]
        mov dword ptr ds:[0x5b7e94], eax
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f4c]
        mov ecx, dword ptr ds:[0x5b7e94]
        push eax
        push ecx
        call dword ptr [field58_exchange_5365d0]
        mov eax, dword ptr ds:[0x5b7e94]
        add esp, 0x54
        mov ecx, dword ptr [eax + 0x34]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0x34], ecx
        mov edx, dword ptr ds:[0x5b7f4c]
        push edx
        call dword ptr [obj_5b18f4_field58_exchange]
        call dword ptr [engine_noop]
        call dword ptr [global_5b7f28_addr]
        fld dword ptr [eax + 0x4c]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [global_5b7f28_addr]
        fld dword ptr [eax + 0x50]
        fchs
        fstp dword ptr [esp + 0x20]
        call dword ptr [global_5b7f28_addr]
        fld dword ptr [eax + 0x54]
        fchs
        fstp dword ptr [esp + 0x24]
        lea eax, dword ptr [esp + 0x1c]
        push eax
        call dword ptr [vec3_normalize_53ca50]
        add esp, 0x8
        lea ecx, dword ptr [esp + 0x18]
        fstp st
        push 0x428c0000
        push 0x41a00000
        push 0x41200000
        push 0x40800000
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr ds:[0x869d3c]
        push eax
        push edx
        call dword ptr [text_slots_init_493b70]
        push 0x585354
        push ebx
        call dword ptr [text_slot_set_493aa0]
        push 0x585330
        push 0x1
        call dword ptr [text_slot_set_493aa0]
        push 0x58530c
        push 0x2
        call dword ptr [text_slot_set_493aa0]
        push 0x5852ec
        push 0x3
        call dword ptr [text_slot_set_493aa0]
        add esp, 0x40
        push 0x5852cc
        push 0x4
        call dword ptr [text_slot_set_493aa0]
        push 0x5852a8
        push 0x5
        call dword ptr [text_slot_set_493aa0]
        push 0x585288
        push 0x6
        call dword ptr [text_slot_set_493aa0]
        push 0x585264
        push 0x7
        call dword ptr [text_slot_set_493aa0]
        push 0x585244
        push 0x8
        call dword ptr [text_slot_set_493aa0]
        push 0x58521c
        push 0x9
        call dword ptr [text_slot_set_493aa0]
        call dword ptr [global_5b7f14_get]
        mov ecx, dword ptr ds:[0x5b7f5c]
        mov dword ptr [eax + 0x138], ecx
        call dword ptr [global_5b7f14_get]
        mov edx, dword ptr ds:[0x5b7f60]
        mov dword ptr [eax + 0x13c], edx
        call dword ptr [global_5b7f14_get]
        mov ecx, dword ptr ds:[0x5b7f64]
        mov dword ptr [eax + 0x140], ecx
        call dword ptr [global_5b7f14_get]
        lea edx, dword ptr [esp + 0x48]
        mov esi, 0x437f0000
        push edx
        mov dword ptr [eax + 0x144], esi
        call dword ptr [vec3_store_5b3be4_493a80]
        call dword ptr [global_5b7f14_get]
        mov ecx, dword ptr [esp + 0x4c]
        add eax, 0x158
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x50]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [global_5b7f14_get]
        mov edx, dword ptr ds:[0x5b7f68]
        mov dword ptr [eax + 0x148], edx
        call dword ptr [global_5b7f14_get]
        mov ecx, dword ptr ds:[0x5b7f6c]
        mov dword ptr [eax + 0x14c], ecx
        call dword ptr [global_5b7f14_get]
        mov edx, dword ptr ds:[0x5b7f70]
        mov dword ptr [eax + 0x150], edx
        call dword ptr [global_5b7f14_get]
        mov dword ptr [eax + 0x154], esi
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7e94]
        push ebx
        push 0x190
        push 0x402d00
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x44
        mov dword ptr ds:[0x5b7e98], eax
        call dword ptr [engine_noop]
        push ebx
        push 0x1a4
        call dword ptr [terrain_render_setup_get]
        mov ecx, dword ptr ds:[0x5b7e94]
        push eax
        push ecx
        call dword ptr [sorted_entry_add_38_535c60]
        mov dword ptr ds:[0x5b7ea0], eax
        call dword ptr [engine_noop]
        mov edx, dword ptr ds:[0x5b7e94]
        push ebx
        push 0x1b8
        push 0x494480
        push edx
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x20
        mov dword ptr ds:[0x5b7eb0], eax
        call dword ptr [engine_noop]
        push ebx
        push 0x1c2
        call dword ptr [terrain_render_get]
        push eax
        mov eax, dword ptr ds:[0x5b7e94]
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov dword ptr ds:[0x5b7e9c], eax
        call dword ptr [engine_noop]
        mov ecx, dword ptr ds:[0x5b7e94]
        push ebx
        push 0x1cc
        push 0x54c710
        push ecx
        call dword ptr [sorted_entry_add_38_535c60]
        mov dword ptr ds:[0x5b7ea4], eax
        call dword ptr [engine_noop]
        mov edx, dword ptr ds:[0x5b7e94]
        push ebx
        push 0x1e0
        push 0x540b50
        push edx
        call dword ptr [sorted_entry_add_38_535c60]
        mov dword ptr ds:[0x5b7ea8], eax
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7e94]
        push ebx
        push 0x1f4
        push 0x48d000
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x40
        mov dword ptr ds:[0x5b7eac], eax
        call dword ptr [engine_noop]
        mov ecx, dword ptr ds:[0x5b7e94]
        push 0x208
        push ecx
        call dword ptr [callback_entry_new_4920a0]
        mov dword ptr ds:[0x5b7f1c], eax
        call dword ptr [engine_noop]
        mov edx, dword ptr ds:[0x5b7e94]
        push ebx
        push 0x21c
        push 0x539b50
        push edx
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x18
        mov dword ptr ds:[0x5b7eb4], eax
        call dword ptr [engine_noop]
        push 0x1
        push 0x1
        push ebx
        push ebp
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr ds:[0x5b82c4], eax
        call dword ptr [engine_noop]
        call dword ptr [engine_noop]
        call dword ptr [global_56078c_get]
        test eax, eax
        jz L_4ee26b
        call dword ptr [global_5b7f28_addr]
        mov edi, eax
        mov eax, dword ptr [edi + 0x7c]
        add edi, 0x78
        mov dword ptr [esp + 0x18], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        mov eax, dword ptr [edi]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        mov esi, dword ptr [ecx + 0x8]
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [esi + 0x7c]
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [edi + 0x10]
        mov eax, dword ptr [edi + 0xc]
        push ecx
        mov ecx, dword ptr [edi + 0x8]
        push edx
        mov edx, dword ptr [esp + 0x30]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push eax
        call dword ptr [init_globals_5b7ba0_4f0b40]
        add esp, 0x28
        call dword ptr [engine_noop]
    L_4ee26b:
        mov ecx, dword ptr ds:[0x5b7e98]
        push ecx
        call dword ptr [fieldc_clear_535c40]
        mov edx, dword ptr ds:[0x5b7ea0]
        push edx
        call dword ptr [fieldc_clear_535c40]
        mov eax, dword ptr ds:[0x5b7eb0]
        push eax
        call dword ptr [fieldc_clear_535c40]
        mov ecx, dword ptr ds:[0x5b7e9c]
        push ecx
        call dword ptr [fieldc_clear_535c40]
        mov edx, dword ptr ds:[0x5b7ea4]
        push edx
        call dword ptr [fieldc_clear_535c40]
        mov eax, dword ptr ds:[0x5b7ea8]
        push eax
        call dword ptr [fieldc_clear_535c40]
        mov ecx, dword ptr ds:[0x5b7eac]
        push ecx
        call dword ptr [fieldc_clear_535c40]
        mov edx, dword ptr ds:[0x5b7eb4]
        push edx
        call dword ptr [fieldc_clear_535c40]
        mov eax, dword ptr ds:[0x5b7eb8]
        push eax
        call dword ptr [fieldc_clear_535c40]
        push 0x2
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x28
        push -0x1
        push 0x416
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        mov ecx, dword ptr ds:[0x5b7f2c]
        push ecx
        call dword ptr [terrain_precache_4024e0]
        call dword ptr [engine_noop]
        push 0x3
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x10
        push -0x1
        push 0x417
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        push 0x5b7e90
        call dword ptr [terrain_load_4efc80]
        call dword ptr [feature_class_lookup_4f2070]
        mov edx, dword ptr ds:[0x5b7f14]
        push edx
        call dword ptr [tree_mask_collect_field_ec_54a480]
        push 0x40
        call dword ptr [global_5ad720_exchange]
        call dword ptr [options_get]
        mov eax, dword ptr [eax + 0x14]
        push eax
        call dword ptr [terrain_lod_set_403070]
        call dword ptr [engine_noop]
        push 0x4
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x1c
        push -0x1
        push 0x418
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        mov ecx, dword ptr ds:[0x5b7f2c]
        mov edx, dword ptr ds:[0x5b7f14]
        mov eax, dword ptr ds:[0x869d3c]
        push ecx
        push edx
        push 0x16e360
        push eax
        call dword ptr [net_construct_48da00]
        call dword ptr [engine_noop]
        mov ecx, dword ptr ds:[0x5b7ebc]
        mov edx, dword ptr ds:[0x5d20fc]
        mov eax, dword ptr ds:[0x5b7f14]
        push ecx
        mov ecx, dword ptr ds:[0x869d3c]
        push edx
        push eax
        push ecx
        call dword ptr [obj_new_40_4a0920]
        mov dword ptr ds:[0x5b7f20], eax
        call dword ptr [engine_noop]
        call dword ptr [message_queue_create_481b70]
        call dword ptr [engine_noop]
        mov edx, dword ptr ds:[0x869d3c]
        push 0x5
        lea esi, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x54], 0x258
        mov dword ptr [esp + 0x58], 0x28a
        mov dword ptr [esp + 0x50], 0x7d0
        mov dword ptr [esp + 0x5c], 0x2
        mov dword ptr [esp + 0x60], edx
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x2c
        push -0x1
        push 0x419
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        push ebx
        push esi
        push ebx
        push ebp
        push 0x89
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7ec4], eax
        call dword ptr [engine_noop]
        push 0x1
        call dword ptr [table_58cd38_get4]
        add esp, 0x20
        cmp eax, 0x1
        jnz L_4ee459
        push ebx
        jmp L_4ee45b
    L_4ee459:
        push 0x1
    L_4ee45b:
        call dword ptr [send_137_49b2f0]
        mov eax, dword ptr ds:[0x5b7ec4]
        add esp, 0x4
        mov dword ptr ds:[0x5b7ff4], ebx
        push ebx
        push ebx
        push 0x122
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        jz L_4ee48e
        mov ecx, dword ptr [eax + 0x25c]
        mov dword ptr ds:[0x5b7ff4], ecx
    L_4ee48e:
        mov esi, dword ptr [esp + 0xa0]
        mov edi, dword ptr [esp + 0x9c]
        push esi
        push edi
        push ebx
        push ebp
        push 0x84
        call dword ptr [table_instance_new_5379f0]
        push esi
        push edi
        push ebx
        push ebp
        push 0x81
        mov dword ptr ds:[0x5b7ee8], eax
        call dword ptr [table_instance_new_5379f0]
        push esi
        push edi
        push ebx
        push ebp
        push 0x80
        mov dword ptr ds:[0x5b7ee4], eax
        call dword ptr [table_instance_new_5379f0]
        push esi
        push edi
        push ebx
        push ebp
        push 0xf3
        mov dword ptr ds:[0x5b7eec], eax
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x50
        mov dword ptr ds:[0x5b7ef0], eax
        push ebx
        push ebx
        push 0x1614
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        push edi
        push ebx
        push ebp
        push 0x86
        call dword ptr [table_instance_new_5379f0]
        push esi
        push edi
        push ebx
        push ebp
        push 0x82
        mov dword ptr ds:[0x5b7f04], eax
        call dword ptr [table_instance_new_5379f0]
        push 0x5b7e90
        mov dword ptr ds:[0x5b7ef8], eax
        call dword ptr [zone_reset_4f29c0]
        push esi
        push edi
        push ebx
        push ebp
        push 0xf2
        call dword ptr [table_instance_new_5379f0]
        mov edx, dword ptr ds:[0x869d3c]
        mov ecx, 0xff000000
        add esp, 0x50
        mov dword ptr ds:[0x5b7ef4], eax
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x44], edx
        mov dword ptr [esp + 0x58], 0x41a80000
        mov dword ptr [esp + 0x5c], 0x40c00000
        mov dword ptr [esp + 0x50], 0x41980000
        mov dword ptr [esp + 0x54], 0x40800000
        mov dword ptr [esp + 0x48], 0x41880000
        mov dword ptr [esp + 0x4c], 0x40000000
        mov dword ptr [esp + 0x80], 0x0
        mov dword ptr [esp + 0x88], 0x3d000000
        mov dword ptr [esp + 0x7c], 0x0
        mov dword ptr [esp + 0x84], 0x3f080000
        mov dword ptr [esp + 0x78], ebx
        mov dword ptr [esp + 0x60], 0xff0000ff
        mov dword ptr [esp + 0x64], ecx
        mov dword ptr [esp + 0x68], ecx
        or esi, 0xffffffff
        push ebx
        push eax
        push ebx
        push ebp
        push 0xd3
        mov dword ptr [esp + 0x80], esi
        mov dword ptr [esp + 0x84], esi
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7ed4], eax
        call dword ptr [engine_noop]
        push 0x6
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x18
        push esi
        push 0x41a
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        call dword ptr [engine_noop]
        push 0x4
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [engine_noop]
        call dword ptr [sound_table_592498_each_4f4810]
        mov eax, dword ptr ds:[0x5b7f40]
        push eax
        call dword ptr [voice_samples_load_4f45d0]
        add esp, 0x10
        test eax, eax
        jnz L_4ee653
        mov ecx, dword ptr ds:[0x5b7f40]
        push ecx
        push 0x5851f4
        call dword ptr [bt_fatal]
        add esp, 0x8
    L_4ee653:
        call dword ptr [engine_noop]
        push 0x7
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x4
        push -0x1
        push 0x41b
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ebx
        push ebp
        push 0xd6
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7ed8], eax
        call dword ptr [engine_noop]
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ebx
        push ebp
        push 0xe9
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7edc], eax
        call dword ptr [engine_noop]
        push 0x3c
        push ebx
        push 0x5b8524
        call dword ptr [fill_bytes_backward_5455a0]
        push 0x3c
        push ebx
        push 0x5b8560
        call dword ptr [fill_bytes_backward_5455a0]
        add esp, 0x48
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ebx
        push ebp
        push 0xe1
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7ee0], eax
        call dword ptr [engine_noop]
        xor edi, edi
        xor esi, esi
        push edi
        push esi
        push ebx
        push ebx
        push 0xcf
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7ecc], eax
        call dword ptr [engine_noop]
        push edi
        push esi
        push ebx
        push ebx
        push 0xd1
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7ed0], eax
        call dword ptr [engine_noop]
        mov edx, dword ptr ds:[0x5b7f2c]
        push edx
        call dword ptr [placement_file_import_487a90]
        add esp, 0x40
        call dword ptr [engine_noop]
        push 0x1
        call dword ptr [table_58cd38_get4]
        add esp, 0x4
        test eax, eax
        jz L_4ee754
        push 0x2
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        add esp, 0x4
        cmp ecx, ebx
        jnz L_4ee759
    L_4ee754:
        call dword ptr [mission_object_callbacks_register_4f0df0]
    L_4ee759:
        call dword ptr [nodes_type_8_params_msg_4fe6e0]
        call dword ptr [nodes_type_c_cwarm_spawn_4fabd0]
        mov eax, dword ptr ds:[0x5b7fec]
        mov dword ptr ds:[0x5b851c], ebx
        mov dword ptr ds:[0x5b8520], eax
        call dword ptr [misscont_spawn_uber_bugholes_4f1330]
        call dword ptr [engine_noop]
        push 0x8
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x4
        push -0x1
        push 0x41c
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        push 0x5b7e90
        call dword ptr [misscont_create_units_4f00e0]
        call dword ptr [engine_noop]
        call dword ptr [icon_tables_load_4ae7e0]
        mov dword ptr ds:[0x5b7ff0], eax
        call dword ptr [engine_noop]
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ebx
        push ebp
        push 0xc5
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b7f08], eax
        call dword ptr [send_714_4a71d0]
        call dword ptr [engine_noop]
        xor edi, edi
        xor esi, esi
        push edi
        push esi
        push ebx
        push ebp
        push 0xc6
        call dword ptr [table_instance_new_5379f0]
        push edi
        push esi
        push ebx
        push ebp
        push 0xc7
        mov dword ptr ds:[0x5b7efc], eax
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x48
        mov dword ptr ds:[0x5b7f00], eax
        push 0xff289cff
        push ebx
        push ebx
        push ebx
        push ebx
        call dword ptr [set_view_params_4f9ce0]
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        call dword ptr [engine_noop]
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ebx
        push ebp
        push 0x33
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x28
        mov dword ptr ds:[0x5b7ffc], eax
        call dword ptr [engine_noop]
        push 0x3
        push 0x584c20
        push 0x584bf8
        call dword ptr [global_5b1c30_get]
        push eax
        push ebp
        push 0x5851e4
        call dword ptr [names_lists_create_403610]
        add esp, 0x18
        mov dword ptr ds:[0x5b7ff8], eax
        call dword ptr [engine_noop]
        call dword ptr [engine_noop]
        call dword ptr [global_5b7ff0_get]
        push eax
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [table_instance_new_20_530c30]
        push ebp
        mov dword ptr ds:[0x5b82c8], eax
        call dword ptr [table_instance_new_1e_51ac20]
        call dword ptr [engine_noop]
        push 0x9
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x10
        push -0x1
        push 0x41d
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        push 0x2
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        add esp, 0xc
        cmp ecx, ebx
        jnz L_4ee8f5
        mov ecx, dword ptr ds:[0x5b7f28]
        push ecx
        call dword ptr [table_500_find_by_key_5382c0]
        add esp, 0x4
        test eax, eax
        jz L_4ee8f5
        mov edx, dword ptr ds:[0x5b7f28]
        xor eax, eax
        push ebx
        push eax
        push ebx
        push ebp
        push edx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr ds:[0x5b7ec8], eax
        jmp L_4ee90c
    L_4ee8f5:
        push 0x1
        mov dword ptr ds:[0x5b7ec8], ebx
        call dword ptr [send_926_4f0cd0]
        push 0x1
        call dword ptr [set_input_locked_52cfe0]
        add esp, 0x8
    L_4ee90c:
        call dword ptr [engine_noop]
        call dword ptr [engine_noop]
        push 0xa
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x4
        push -0x1
        push 0x41e
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        call dword ptr [frame_step_402410]
        call dword ptr [engine_noop]
        push 0x1
        call dword ptr [unk_5b18a8_set]
        call dword ptr [engine_noop]
        push ebp
        call dword ptr [receivers_block_538320]
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7e98]
        push eax
        call dword ptr [fieldc_set_535c50]
        mov ecx, dword ptr ds:[0x5b7ea0]
        push ecx
        call dword ptr [fieldc_set_535c50]
        mov edx, dword ptr ds:[0x5b7eb0]
        push edx
        call dword ptr [fieldc_set_535c50]
        mov eax, dword ptr ds:[0x5b7e9c]
        push eax
        call dword ptr [fieldc_set_535c50]
        mov ecx, dword ptr ds:[0x5b7ea4]
        push ecx
        call dword ptr [fieldc_set_535c50]
        mov edx, dword ptr ds:[0x5b7ea8]
        push edx
        call dword ptr [fieldc_set_535c50]
        mov eax, dword ptr ds:[0x5b7eb4]
        push eax
        call dword ptr [fieldc_set_535c50]
        mov ecx, dword ptr ds:[0x5b7eb8]
        push ecx
        call dword ptr [fieldc_set_535c50]
        add esp, 0x30
        call dword ptr [engine_noop]
        push 0x5
        push 0x1
        push 0x727
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [engine_noop]
        mov dword ptr ds:[0x5b8608], ebx
        mov dword ptr ds:[0x5b8688], 0xffffffff
        mov dword ptr ds:[0x5b7f10], 0x3f800000
        mov dword ptr ds:[0x5b869c], 0x0
        mov dword ptr ds:[0x5b86a0], ebx
    L_4eea01:
        mov esi, dword ptr [esp + 0x9c]
    L_4eea08:
        mov edi, dword ptr [esp + 0x98]
    L_4eea0f:
        mov ecx, dword ptr [esp + 0x94]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0xac]
        mov edx, esp
        push ecx
        push ebp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x7c
        ret
    L_4eea3c:
        push 0x5851c4
        call dword ptr [bt_log]
        add esp, 0x4
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b8610]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4eea68
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr ds:[0x5b8610], ebx
    L_4eea68:
        call dword ptr [engine_noop]
        push ebx
        call dword ptr [send_15_479fc0]
        add esp, 0x4
        call dword ptr [engine_noop]
        call dword ptr [entries_7a0_recycle_4f2530]
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ec8]
        cmp eax, ebx
        jz L_4eeaa1
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ec8], ebx
    L_4eeaa1:
        call dword ptr [engine_noop]
        call dword ptr [send_2_and_clear_5bb1a0_51ac50]
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b82c8]
        cmp eax, ebx
        jz L_4eeac8
        push eax
        call dword ptr [send_msg2_530c50]
        add esp, 0x4
        mov dword ptr ds:[0x5b82c8], ebx
    L_4eeac8:
        call dword ptr [engine_noop]
        mov edx, dword ptr ds:[0x5b7ff8]
        push edx
        call dword ptr [names_lists_free_403730]
        add esp, 0x4
        mov dword ptr ds:[0x5b7ff8], ebx
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ffc]
        cmp eax, ebx
        jz L_4eeb03
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ffc], ebx
    L_4eeb03:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f00]
        cmp eax, ebx
        jz L_4eeb24
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7f00], ebx
    L_4eeb24:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7efc]
        cmp eax, ebx
        jz L_4eeb45
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7efc], ebx
    L_4eeb45:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f08]
        cmp eax, ebx
        jz L_4eeb66
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7efc], ebx
    L_4eeb66:
        call dword ptr [sample_free_ranges_0_to_9_4f47f0]
        call dword ptr [engine_noop]
        push 0x4
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [engine_noop]
        call dword ptr [sound_stream_close_all_4f5230]
        call dword ptr [engine_noop]
        call dword ptr [sample_stop_all_4f4d60]
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ff0]
        cmp eax, ebx
        jz L_4eebab
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr ds:[0x5b7ff0], ebx
    L_4eebab:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ed0]
        cmp eax, ebx
        jz L_4eebcc
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ed0], ebx
    L_4eebcc:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ecc]
        cmp eax, ebx
        jz L_4eebed
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ecc], ebx
    L_4eebed:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ee0]
        cmp eax, ebx
        jz L_4eec0e
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ee0], ebx
    L_4eec0e:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f24]
        cmp eax, ebx
        jz L_4eec72
        cmp dword ptr ds:[0x5b7bd8], 0x1
        jnz L_4eec53
        push eax
        call dword ptr [unit_copy_all_blocks_4f26b0]
        push 0x58518c
        call dword ptr [bt_log]
        call dword ptr [global_5bb1a8_addr]
        push eax
        mov eax, dword ptr ds:[0x5b7f24]
        push eax
        call dword ptr [fn_4afa00]
        push 0x585150
        call dword ptr [bt_log]
        add esp, 0x14
    L_4eec53:
        push 0x585120
        call dword ptr [bt_log]
        mov ecx, dword ptr ds:[0x5b7f24]
        push ecx
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0x8
        mov dword ptr ds:[0x5b7f24], ebx
    L_4eec72:
        call dword ptr [engine_noop]
        push ebx
        call dword ptr [send_137_49b2f0]
        mov eax, dword ptr ds:[0x5b7ec4]
        add esp, 0x4
        cmp eax, ebx
        jz L_4eeca2
        push ebx
        push ebx
        push 0x2
        push eax
        mov dword ptr ds:[0x5b7ff4], ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ec4], ebx
    L_4eeca2:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ed8]
        cmp eax, ebx
        jz L_4eecc3
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ed8], ebx
    L_4eecc3:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7edc]
        cmp eax, ebx
        jz L_4eece4
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7edc], ebx
    L_4eece4:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ee4]
        cmp eax, ebx
        jz L_4eecff
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4eecff:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ef0]
        cmp eax, ebx
        jz L_4eed1a
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4eed1a:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f04]
        cmp eax, ebx
        jz L_4eed35
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4eed35:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ef8]
        cmp eax, ebx
        jz L_4eed50
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4eed50:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ed4]
        cmp eax, ebx
        jz L_4eed71
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ed4], ebx
    L_4eed71:
        mov eax, dword ptr ds:[0x5b7ef4]
        cmp eax, ebx
        jz L_4eed8d
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr ds:[0x5b7ef4], ebx
    L_4eed8d:
        call dword ptr [engine_noop]
        call dword ptr [free_lists_and_post_2_481ba0]
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f20]
        cmp eax, ebx
        jz L_4eedb4
        push eax
        call dword ptr [obj_free_with_lists_4a0a30]
        add esp, 0x4
        mov dword ptr ds:[0x5b7f20], ebx
    L_4eedb4:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5d20fc]
        cmp eax, ebx
        jz L_4eedd1
        push eax
        call dword ptr [object_free_48d9e0]
        add esp, 0x4
        mov dword ptr ds:[0x5d20fc], ebx
    L_4eedd1:
        call dword ptr [engine_noop]
        call dword ptr [slots_5b86c8_recycle_4f0bf0]
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b82c4]
        cmp eax, ebx
        jz L_4eedf8
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr ds:[0x5b82c4], ebx
    L_4eedf8:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f1c]
        cmp eax, ebx
        jz L_4eee15
        push eax
        call dword ptr [list_release_all_492130]
        add esp, 0x4
        mov dword ptr ds:[0x5b7f1c], ebx
    L_4eee15:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7e94]
        cmp eax, ebx
        jz L_4eee32
        push eax
        call dword ptr [view_node_release_535950]
        add esp, 0x4
        mov dword ptr ds:[0x5b7e94], ebx
    L_4eee32:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7f14]
        cmp eax, ebx
        jz L_4eee4f
        push eax
        call dword ptr [object_destroy_53ec50]
        add esp, 0x4
        mov dword ptr ds:[0x5b7f14], ebx
    L_4eee4f:
        call dword ptr [engine_noop]
        push 0xff000000
        call dword ptr [obj_5b18f4_field58_exchange]
        add esp, 0x4
        call dword ptr [spw_types_release_all_546fc0]
        call dword ptr [engine_noop]
        call dword ptr [spw_types_recreate_532c90]
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7e90]
        cmp eax, ebx
        jz L_4eee8d
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr ds:[0x5b7e90], ebx
    L_4eee8d:
        call dword ptr [engine_noop]
        push 0x585100
        call dword ptr [bt_log]
        push 0x5850e0
        call dword ptr [bt_log]
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        mov edi, dword ptr [edx + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0xc4]
        add esp, 0xc
        call dword ptr [renderer_table]
        push ebx
        mov edi, eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x98]
        push ebx
        call dword ptr [global_5b86bc_exchange]
        push ebx
        call dword ptr [global_5bca60_exchange]
        call dword ptr [engine_noop]
        call dword ptr [engine_noop]
        call dword ptr [pools_and_slots_clear_493c10]
        call dword ptr [engine_noop]
        call dword ptr [spw_types_release_all_546fc0]
        call dword ptr [objects_remove_all_539b00]
        mov eax, dword ptr ds:[0x869d64]
        push eax
        call dword ptr [heap_reset]
        push ebp
        call dword ptr [object_cleanup_by_key_538120]
        mov eax, dword ptr ds:[0x5b86c4]
        add esp, 0x18
        inc eax
        mov dword ptr ds:[0x5b7e88], ebx
        mov dword ptr ds:[0x5b86c4], eax
        jmp L_4eea08
    L_4eef28:
        call dword ptr [engine_noop]
        mov eax, dword ptr [esi + 0xc]
        sub eax, 0x34
        jz L_4eefa7
        dec eax
        jnz L_4ef7cb
        mov eax, dword ptr [esp + 0xa0]
        cmp eax, 0x5
        ja L_4ef7cb
        cmp eax, 0
        je L_4eef94
        cmp eax, 1
        je L_4ef7cb
        cmp eax, 2
        je L_4eef94
        cmp eax, 3
        je L_4eef94
        cmp eax, 4
        je L_4eef53
        cmp eax, 5
        je L_4eef76
        int 3  // Sprungtabelle 0x4ef978 (6 Einträge), eax vorher geprüft
    L_4eef53:
        xor ebx, ebx
        push ebx
        push 0x4
        push 0x924
        push ebp
        mov dword ptr ds:[0x5b8608], ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4eef76:
        push 0x5
        mov dword ptr ds:[0x5b8608], 0x0
        call dword ptr [input_dispatch_1014_5b7e88_4f2140]
        add esp, 0x4
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4eef94:
        push eax
        call dword ptr [input_dispatch_1014_5b7e88_4f2140]
        add esp, 0x4
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4eefa7:
        mov eax, dword ptr [esp + 0xa0]
        dec eax
        jz L_4eefd4
        dec eax
        jnz L_4ef7cb
        push 0x0
        push 0x4
        push 0x924
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4eefd4:
        xor ebx, ebx
        push ebx
        push ebx
        push 0x924
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4eeff0:
        call dword ptr [frame_seconds_get]
        fadd dword ptr ds:[0x5b7f0c]
        push 0x5b7e90
        push ebp
        fstp dword ptr ds:[0x5b7f0c]
        call dword ptr [camera_control_timer_4f3950]
        push 0x2
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        xor ebx, ebx
        add esp, 0xc
        cmp ecx, ebx
        jnz L_4ef0ce
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [eax + 0x1f4]
        mov edx, dword ptr [ecx + 0x40]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        mov dword ptr [esp + 0x18], eax
        jz L_4ef0ce
        mov eax, dword ptr [eax + 0xcc]
        cmp eax, ebx
        jz L_4ef0ce
        cmp dword ptr ds:[0x5b8618], ebx
        jnz L_4ef0ce
        push ebx
        push ebx
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4ef0ce
        mov ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [ecx + 0x1c]
        add eax, -0x5c
        cmp eax, 0xf
        ja L_4ef08a
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4ef998]
        cmp edx, 0
        je L_4ef0ce
        cmp edx, 1
        je L_4ef08a
        int 3  // Sprungtabelle 0x4ef990 (2 Einträge), edx vorher geprüft
    L_4ef08a:
        push ebx
        push ebx
        push 0x919
        mov dword ptr ds:[0x5b8618], 0x1
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push ebx
        push 0x3e
        call dword ptr [global_5b7f28_addr]
        mov eax, dword ptr [eax + 0x18]
        push eax
        call dword ptr [sound_say_channel_4f5350]
        call dword ptr [global_5b7ed0_get]
        mov ecx, dword ptr [eax + 0x2c]
        mov edx, dword ptr [ecx + 0x8]
        push edx
        call dword ptr [state_reset_47ca20]
        add esp, 0x10
    L_4ef0ce:
        call dword ptr [table_entries_update_4f2ea0]
        jmp L_4eea0f
    L_4ef0d8:
        push esi
        call dword ptr [field1c_get_537550]
        add esp, 0x4
        test eax, eax
        jnz L_4ef0f7
        push 0x5b7e90
        call dword ptr [random_angle_update_4f10b0]
        add esp, 0x4
        jmp L_4eea0f
    L_4ef0f7:
        mov eax, dword ptr [esp + 0x94]
        mov ecx, dword ptr [eax + 0x8]
        mov ebx, dword ptr [ecx]
        mov dword ptr [esp + 0x10], ebx
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c4f8]
        fadd dword ptr [ebx + 0x14]
        fcom dword ptr ds:[0x55c30c]
        fst dword ptr [ebx + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz L_4ef15e
        mov edx, ebx
        fstp st
        mov eax, dword ptr [edx + 0x10]
        push eax
        call dword ptr [timer_delete]
        mov eax, dword ptr [esp + 0x14]
        xor ebx, ebx
        add esp, 0x4
        mov dword ptr [eax + 0x10], ebx
        mov eax, dword ptr [eax + 0xc]
        cmp eax, ebx
        jz L_4eea0f
        push eax
        call dword ptr [tess_node_recycle_53e5b0]
        mov ecx, dword ptr [esp + 0x14]
        add esp, 0x4
        mov dword ptr [ecx + 0xc], ebx
        jmp L_4eea0f
    L_4ef15e:
        fmul dword ptr ds:[0x55c314]
        call dword ptr [__ftol]
        mov edx, dword ptr [ebx + 0xc]
        and eax, 0xff
        shl eax, 0x18
        mov dword ptr [edx + 0xdc], eax
        jmp L_4eea0f
    L_4ef17f:
        push 0x1
        push 0x5d0760
        call dword ptr [stack_top_53c8f0]
        add esp, 0x4
        push eax
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_listener_update_4f4f60]
        add esp, 0xc
        jmp L_4eea0f
    L_4ef1a2:
        cmp edi, 0xc13
        ja L_4ef7d5
        jz L_4ef798
        lea eax, dword ptr [edi - 0x913]
        cmp eax, 0x22
        ja L_4eea0f
        cmp eax, 0
        je L_4ef1ca
        cmp eax, 1
        je L_4ef236
        cmp eax, 2
        je L_4ef297
        cmp eax, 3
        je L_4ef3a3
        cmp eax, 4
        je L_4ef308
        cmp eax, 5
        je L_4ef3f1
        cmp eax, 6
        je L_4ef34a
        cmp eax, 7
        je L_4ef42a
        cmp eax, 8
        je L_4ef4dc
        cmp eax, 9
        je L_4ef27e
        cmp eax, 10
        je L_4ef4e7
        cmp eax, 11
        je L_4ef27e
        cmp eax, 12
        je L_4ef51f
        cmp eax, 13
        je L_4ef7e9
        cmp eax, 14
        je L_4ef27e
        cmp eax, 15
        je L_4ef7e9
        cmp eax, 16
        je L_4ef27e
        cmp eax, 17
        je L_4ef58c
        cmp eax, 18
        je L_4ef6ce
        cmp eax, 19
        je L_4ef6ea
        cmp eax, 20
        je L_4ef7e9
        cmp eax, 21
        je L_4ef395
        cmp eax, 22
        je L_4ef3df
        cmp eax, 23
        je L_4ef7e9
        cmp eax, 24
        je L_4ef7e9
        cmp eax, 25
        je L_4ef7e9
        cmp eax, 26
        je L_4ef27e
        cmp eax, 27
        je L_4eea0f
        cmp eax, 28
        je L_4eea0f
        cmp eax, 29
        je L_4ef2dd
        cmp eax, 30
        je L_4eea0f
        cmp eax, 31
        je L_4ef27e
        cmp eax, 32
        je L_4ef4c3
        cmp eax, 33
        je L_4ef27e
        cmp eax, 34
        je L_4ef712
        int 3  // Sprungtabelle 0x4ef9a8 (35 Einträge), eax vorher geprüft
    L_4ef1ca:
        mov esi, dword ptr [esp + 0x9c]
        push esi
        call dword ptr [first_nonzero_field_c8_4f0fc0]
        mov ebp, dword ptr [esp + 0xa4]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4ef20b
        mov edx, dword ptr [esp + 0x94]
        sub esp, 0xc
        mov eax, dword ptr [eax + 0xcc]
        mov ecx, esp
        push edx
        push eax
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], ebp
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4ef20b:
        push 0x1
    L_4ef20d:
        push ebp
        push esi
        call dword ptr [rzone_table_update_4f2b10]
        mov eax, dword ptr ds:[0x5b7ec8]
        add esp, 0xc
        cmp eax, ebx
        jz L_4ef33d
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], ebp
        jmp L_4ef32c
    L_4ef236:
        mov esi, dword ptr [esp + 0x9c]
        push esi
        call dword ptr [first_nonzero_field_c8_4f0fc0]
        mov ebp, dword ptr [esp + 0xa4]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4ef27b
        mov eax, dword ptr [eax + 0xcc]
        cmp eax, ebx
        jz L_4ef27b
        mov edx, dword ptr [esp + 0x94]
        sub esp, 0xc
        mov ecx, esp
        push edx
        push eax
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], ebp
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4ef27b:
        push ebx
        jmp L_4ef20d
    L_4ef27e:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4eea0f
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], edi
        jmp L_4ef775
    L_4ef297:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4ef33d
        mov edx, dword ptr [esp + 0x9c]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0xac]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xa0]
        push ecx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x7c
        ret
    L_4ef2dd:
        xor eax, eax
        cmp esi, 0xc4
        jnz L_4ef2ee
        mov eax, dword ptr [esp + 0xa0]
    L_4ef2ee:
        push eax
        push esi
        push 0x930
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4eea0f
    L_4ef308:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4ef33d
        mov ecx, dword ptr [esp + 0x9c]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0xac]
        mov dword ptr [edx + 0x8], ecx
    L_4ef32c:
        mov edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4ef33d:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x7c
        ret
    L_4ef34a:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ec8]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4ef37f
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xac]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4ef37f:
        push ebx
        push 0x3
        push 0x924
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4eea0f
    L_4ef395:
        call dword ptr [table_active_id_4f3350]
        push eax
        call dword ptr [misscont_lock_rzone_4f3290]
        add esp, 0x4
    L_4ef3a3:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4ef7cb
        sub esp, 0xc
        mov edx, dword ptr [esp + 0xac]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xa0]
        push ecx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4ef3df:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4ef7cb
        jmp L_4ef7a6
    L_4ef3f1:
        xor ebx, ebx
        cmp esi, ebx
        jbe L_4ef418
        cmp esi, 0x8
        ja L_4ef418
        mov ecx, dword ptr ds:[0x5b8378]
        dec ecx
        mov dword ptr ds:[0x5b8378], ecx
        mov eax, dword ptr [esi*4 + 0x5b8378]
        dec eax
        mov dword ptr [esi*4 + 0x5b8378], eax
    L_4ef418:
        mov eax, dword ptr ds:[0x5b7ec8]
        cmp eax, ebx
        jz L_4ef515
        jmp L_4ef4f0
    L_4ef42a:
        push esi
        call dword ptr [send_11a_49ad60]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4ef458
        mov ecx, dword ptr [eax + 0xc4]
        cmp ecx, ebx
        jz L_4ef458
        mov ecx, dword ptr [ecx + 0x9c]
        cmp ecx, ebx
        jz L_4ef458
        push ebx
        push eax
        push ecx
        call dword ptr [rzone_table_update_4f2b10]
        add esp, 0xc
    L_4ef458:
        push esi
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        add esp, 0x8
        cmp eax, ebx
        jz L_4ef46f
        or dword ptr [eax + 0x44], 0x2
    L_4ef46f:
        push esi
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        add esp, 0x8
        cmp eax, ebx
        jz L_4ef486
        or dword ptr [eax + 0x44], 0x2
    L_4ef486:
        mov eax, dword ptr ds:[0x5b7ec8]
        cmp eax, ebx
        jz L_4ef4b4
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xac]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4ef4b4:
        call dword ptr [dispatch_723_if_marked_4a7270]
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4ef4c3:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5b7e90
        push esi
        push eax
        call dword ptr [misscont_add_retrieval_icon_4f2360]
        add esp, 0xc
        jmp L_4eea0f
    L_4ef4dc:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4ef515
        jmp L_4ef4f0
    L_4ef4e7:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4ef515
    L_4ef4f0:
        sub esp, 0xc
        mov edx, dword ptr [esp + 0xac]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xa0]
        push ecx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4ef515:
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4ef51f:
        xor ebx, ebx
        cmp esi, ebx
        jle L_4eea0f
        mov eax, 0x5b8560
    L_4ef52e:
        cmp dword ptr [eax], esi
        jnz L_4ef534
        mov dword ptr [eax], ebx
    L_4ef534:
        add eax, 0x4
        cmp eax, 0x5b859c
        jl L_4ef52e
        cmp dword ptr [esp + 0xa0], ebx
        jz L_4eea0f
        xor ecx, ecx
        mov eax, 0x5b8524
    L_4ef552:
        cmp dword ptr [eax], ebx
        jz L_4ef573
        add eax, 0x4
        inc ecx
        cmp eax, 0x5b8560
        jl L_4ef552
        push 0x5850a8
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4eea0f
    L_4ef573:
        push 0x5850a8
        mov dword ptr [ecx*4 + 0x5b8524], esi
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4eea0f
    L_4ef58c:
        mov eax, dword ptr [esp + 0xa0]
        xor ebx, ebx
        cmp eax, 0x1
        jc L_4ef5ac
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x1c], ebx
        fild qword ptr [esp + 0x18]
        fstp dword ptr ds:[0x5b7f10]
    L_4ef5ac:
        cmp dword ptr ds:[0x5b8608], 0x1
        jz L_4eea0f
        push 0x3f000000
        push ebx
        mov dword ptr ds:[0x5b8608], 0x1
        call dword ptr [send_1213_to_5b7ffc_52cf50]
        push 0x1
        call dword ptr [swap_5b1cd4_47a540]
        mov eax, dword ptr ds:[0x5b7f08]
        push ebx
        push esi
        push 0x924
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr ds:[0x5b7efc]
        push ebx
        push esi
        push 0x924
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr ds:[0x5b7f00]
        push ebx
        push esi
        push 0x924
        push edx
        call dword ptr [input_dispatch]
        push 0x1
        call dword ptr [swap_5b1cd0_47a520]
        add esp, 0x40
        cmp esi, 0x4
        ja L_4ef6bb
        cmp esi, 0
        je L_4ef627
        cmp esi, 1
        je L_4ef63f
        cmp esi, 2
        je L_4ef658
        cmp esi, 3
        je L_4ef67d
        cmp esi, 4
        je L_4ef6a2
        int 3  // Sprungtabelle 0x4efa34 (5 Einträge), esi vorher geprüft
    L_4ef627:
        push 0x585048
        call dword ptr [bt_log]
        push ebx
        call dword ptr [input_dispatch_1014_5b7e88_4f2140]
        add esp, 0x8
        jmp L_4eea0f
    L_4ef63f:
        push 0x584fbc
        call dword ptr [bt_log]
        push 0x1
        call dword ptr [input_dispatch_1014_5b7e88_4f2140]
        add esp, 0x8
        jmp L_4eea0f
    L_4ef658:
        push 0x584f40
        call dword ptr [bt_log]
        push 0x2
        call dword ptr [table_instance_new_35_4f2100]
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x2
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0xc
        jmp L_4eea0f
    L_4ef67d:
        push 0x584ee0
        call dword ptr [bt_log]
        push 0x3
        call dword ptr [table_instance_new_35_4f2100]
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x2
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0xc
        jmp L_4eea0f
    L_4ef6a2:
        push 0x584e74
        call dword ptr [bt_log]
        push 0x4
        call dword ptr [input_dispatch_1014_5b7e88_4f2140]
        add esp, 0x8
        jmp L_4eea0f
    L_4ef6bb:
        push esi
        push 0x584e48
        call dword ptr [bt_fatal]
        add esp, 0x8
        jmp L_4eea0f
    L_4ef6ce:
        xor ebx, ebx
        xor eax, eax
        push ebx
        push eax
        push ebx
        push ebp
        push 0x34
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4ef6ea:
        cmp esi, 0x1
        push 0x3f000000
        jnz L_4ef703
        push 0x0
        call dword ptr [send_1213_to_5b7ffc_52cf50]
        add esp, 0x8
        jmp L_4eea0f
    L_4ef703:
        push 0x1
        call dword ptr [send_1213_to_5b7ffc_52cf50]
        add esp, 0x8
        jmp L_4eea0f
    L_4ef712:
        mov eax, dword ptr ds:[0x5b8684]
        xor ebx, ebx
        xor edi, edi
        cmp eax, ebx
        jle L_4ef753
        mov esi, 0x5b8624
    L_4ef724:
        test byte ptr [esi - 0x4], 0x1
        jz L_4ef746
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov ecx, dword ptr [esi]
        push ebx
        add ecx, 0x10
        push ecx
        push 0x24b
        call dword ptr [send_125_49ab80]
        add esp, 0x10
    L_4ef746:
        mov eax, dword ptr ds:[0x5b8684]
        inc edi
        add esi, 0x14
        cmp edi, eax
        jl L_4ef724
    L_4ef753:
        mov eax, dword ptr ds:[0x5b7ec8]
        cmp eax, ebx
        jz L_4eea01
        mov edi, dword ptr [esp + 0x98]
        mov esi, dword ptr [esp + 0x9c]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], edi
    L_4ef775:
        mov ecx, dword ptr [esp + 0xac]
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_4eea0f
    L_4ef798:
        call dword ptr [engine_noop]
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4ef7cb
    L_4ef7a6:
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xac]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4ef7cb:
        call dword ptr [engine_noop]
        jmp L_4eea0f
    L_4ef7d5:
        cmp edi, 0x1016
        jz L_4ef820
        cmp edi, 0x1717
        jnz L_4eea0f
    L_4ef7e9:
        mov eax, dword ptr ds:[0x5b7ec8]
        test eax, eax
        jz L_4eea0f
        sub esp, 0xc
        mov edx, dword ptr [esp + 0xac]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xa0]
        push ecx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_4eea0f
    L_4ef820:
        cmp dword ptr [esi + 0x8], 0x1
        jnz L_4eea0f
        mov eax, dword ptr [esi + 0xc]
        cmp eax, 0x5
        jnz L_4ef935
        mov edx, dword ptr ds:[0x5b7f24]
        xor ebx, ebx
        push edx
        mov dword ptr ds:[0x5b8618], ebx
        call dword ptr [best_slot_le6_4affd0]
        mov eax, dword ptr [eax + 0x40]
        push eax
        call dword ptr [unit_send_263_clear_flags_4f3a40]
        add esp, 0x8
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        mov eax, dword ptr ds:[0x5b7ec8]
        cmp eax, ebx
        jz L_4ef874
        push ebx
        push ebx
        push 0x939
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4ef874:
        push 0x1
        call dword ptr [set_input_locked_52cfe0]
        add esp, 0x4
        mov dword ptr [esp + 0x10], 0x1f4
    L_4ef886:
        mov ecx, dword ptr ds:[0x5b7f24]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + ecx*1]
        cmp eax, ebx
        jz L_4ef8c9
        test byte ptr [eax + 0x44], 0x2
        jnz L_4ef8c9
        mov eax, dword ptr [eax + 0x40]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_4ef8c9
        push ebx
        push 0x20000
        push 0x584bd8
        add eax, 0x20
        push 0x41700000
        push eax
        call dword ptr [grid_visit_radius_sq_cb4a6900_4a6970]
        add esp, 0x14
    L_4ef8c9:
        mov eax, dword ptr [esp + 0x10]
        add eax, 0x4
        cmp eax, 0x248
        mov dword ptr [esp + 0x10], eax
        jl L_4ef886
        push 0x5
        push 0x1
        push 0x260
        call dword ptr [send_126_computer_49ac80]
        add esp, 0xc
        call dword ptr [dispatch_state_refresh_4adfb0]
        cmp dword ptr ds:[0x5b7bac], 0x1
        jnz L_4ef90e
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1714_530c90]
        add esp, 0x4
        mov dword ptr ds:[0x5b7bac], ebx
    L_4ef90e:
        push 0x1
        call dword ptr [global_5b7e84_exchange]
        mov ecx, dword ptr ds:[0x5b7e88]
        push 0x3f800000
        push 0x3f800000
        push ebx
        push ebx
        push ecx
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x18
        jmp L_4eea0f
    L_4ef935:
        push 0x0
        push 0x5b7bd8
        push 0x2
        push ebp
        mov dword ptr ds:[0x5b7bd8], eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        call dword ptr [frame_stats_warmup]
        jmp L_4eea0f
    }
}
RE_HOOK(0x4edb00, fn_4edb00, "83 ec 7c 53 55 8b ac 24 88 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xc7 (eingetragen in text_4f.cpp, table_entry_set_c7_4f58a0), nur als
// Direktwert erreichbar. Ruft u. a. input_dispatch_82f_all_4055b0, object_with_children_free_539ca0, timer_delete,
// names_lists_free_403730; Texte "hud/big_tactmap.b2d", "Interface/FrontEndTacMaps.b2"; 1 Sprungtabelle als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4f5a10
__declspec(naked) int __cdecl entry_c7_message_4f5a10(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x28
        push ebx
        mov ebx, dword ptr [esp + 0x38]
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x38]
        cmp ebx, 0xb15
        push edi
        mov eax, dword ptr [esi + 0x2c]
        mov ebp, dword ptr [eax + 0x8]
        ja L_4f68bc
        jz L_4f6863
        cmp ebx, 0x821
        ja L_4f65a4
        jz L_4f6562
        cmp ebx, 0x7
        ja L_4f606d
        jz L_4f5f82
        mov eax, ebx
        dec eax
        jz L_4f5ad1
        dec eax
        jnz L_4f6b2f
        mov ecx, dword ptr [ebp + 0x1434]
        xor esi, esi
        and ch, 0xfb
        push esi
        mov dword ptr [ebp + 0x1434], ecx
        mov ecx, dword ptr [ebp + 0xc]
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebp + 0x10]
        add esp, 0x8
        cmp eax, esi
        jz L_4f5a95
        push eax
        call dword ptr [object_with_children_free_539ca0]
        add esp, 0x4
        mov dword ptr [ebp + 0x10], esi
    L_4f5a95:
        mov eax, dword ptr [ebp + 0x98]
        cmp eax, esi
        jz L_4f5aae
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebp + 0x98], esi
    L_4f5aae:
        mov edx, dword ptr [ebp + 0x8]
        push edx
        call dword ptr [names_lists_free_403730]
        mov eax, dword ptr [ebp + 0x4]
        push eax
        call dword ptr [node_delete_535cc0]
        mov ecx, dword ptr [ebp]
        push ecx
        call dword ptr [view_node_destroy_535f00]
        add esp, 0xc
        jmp L_4f6b33
    L_4f5ad1:
        push 0x14f0
        push 0x0
        push ebp
        call dword ptr [fill_bytes_backward_5455a0]
        add esp, 0xc
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x10], edx
        call dword ptr [sub_402450]
        fld dword ptr [esp + 0x10]
        mov eax, dword ptr [eax + 0x14]
        push 0x0
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esp + 0x1c], eax
        push 0x0
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        fst dword ptr [esp + 0x30]
        fld st
        fchs
        fstp dword ptr [esp + 0x38]
        fld st(1)
        mov ecx, dword ptr [esp + 0x30]
        fchs
        fstp dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x30], ecx
        fstp dword ptr [esp + 0x40]
        fst dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x34]
        push 0x0
        lea eax, dword ptr [esp + 0x40]
        push edx
        push eax
        push 0x41200000
        push 0x4
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        push 0x0
        push 0x0
        push 0x4f6c80
        push eax
        mov dword ptr [ebp], eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov ebx, dword ptr [esp + 0x74]
        mov dword ptr [ebp + 0x4], eax
        mov edx, dword ptr [ebp]
        push 0x4
        push 0x586e98
        push 0x586e68
        push edx
        push ebx
        push 0x586fd4
        call dword ptr [names_lists_create_403610]
        mov esi, eax
        add esp, 0x50
        mov dword ptr [ebp + 0x8], esi
        mov eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x10]
        push 0x1
        mov edi, dword ptr [eax]
        mov eax, dword ptr [ecx]
        push eax
        mov dword ptr [ebp + 0xc], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov edx, dword ptr [ebp + 0xc]
        push 0x1
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebp + 0xc]
        push 0x0
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        call dword ptr [sub_402450]
        fild dword ptr [edi + 0x4c]
        push 0x0
        fsubr dword ptr [eax + 0x10]
        mov dword ptr ds:[0x586e64], 0x0
        fstp dword ptr ds:[0x586e60]
        mov ecx, dword ptr ds:[0x586e60]
        mov edx, dword ptr [ebp + 0xc]
        push ecx
        push edx
        call dword ptr [rect_update_all_405600]
        mov eax, dword ptr [ebp + 0xc]
        push 0x3fc00000
        push eax
        call dword ptr [list_set_obj_48_405670]
        mov ecx, dword ptr [ebp + 0xc]
        push ebx
        push ecx
        call dword ptr [node_reparent_list_405710]
        push 0x1
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [ebp + 0x70], eax
        mov edx, dword ptr [esi + 0xc]
        add esp, 0x40
        xor edi, edi
        mov eax, dword ptr [edx + 0x4]
        lea ebx, dword ptr [ebp + 0x1c]
        mov dword ptr [esp + 0x10], eax
    L_4f5c32:
        mov ecx, dword ptr [esp + 0x10]
        push edi
        push ecx
        call dword ptr [find_next_by_key_405590]
        add esp, 0x8
        mov dword ptr [ebx], eax
        inc edi
        add ebx, 0x4
        cmp edi, 0x14
        jl L_4f5c32
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [edx + 0x8]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [ebp + 0x6c], eax
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x4
        xor ebx, ebx
        mov ecx, dword ptr [eax + 0xc]
        xor esi, esi
        mov dword ptr [esp + 0x10], ecx
        lea edi, dword ptr [ebp + 0x74]
    L_4f5c71:
        mov edx, dword ptr [esp + 0x10]
        push esi
        push edx
        call dword ptr [find_next_by_key_405590]
        add esp, 0x8
        mov dword ptr [edi], eax
        inc esi
        add edi, 0x4
        cmp esi, 0x5
        jl L_4f5c71
        call dword ptr [sub_402450]
        push eax
        push 0x586fb4
        call dword ptr [call_53a030_zero_53a010]
        mov dword ptr [ebp + 0x10], eax
        call dword ptr [global_5b7f28_addr]
        mov eax, dword ptr [eax + 0x4]
        push eax
        push 0x586fa8
        call dword ptr [va_format]
        mov ecx, dword ptr [ebp + 0x10]
        push eax
        push ecx
        call dword ptr [list_4_find_by_name_539ed0]
        push ebx
        push eax
        mov dword ptr [ebp + 0x14], eax
        call dword ptr [find_next_by_key_405590]
        mov edx, dword ptr [ebp + 0xc]
        push ebx
        push edx
        mov dword ptr [ebp + 0x18], eax
        call dword ptr [list_find_obj_by_10_405530]
        push eax
        call dword ptr [chain_405570]
        mov esi, dword ptr [ebp + 0x18]
        lea edi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        add esp, 0x2c
        rep movsd
        mov dword ptr [eax + 0x68], ebx
        mov dword ptr [eax + 0x9c], ebx
        mov dword ptr [ebp + 0x8c], ebx
        mov dword ptr [ebp + 0x14d4], ebx
        call dword ptr [global_5b7f14_get]
        mov esi, eax
        cmp esi, ebx
        jz L_4f5ef2
        mov eax, dword ptr [ebp + 0x8]
        push ebx
        mov ecx, dword ptr [eax + 0xc]
        mov eax, dword ptr [ebp + 0xc]
        push eax
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x20], edx
        call dword ptr [list_find_obj_by_10_405530]
        mov edi, eax
        mov eax, dword ptr [esi + 0xe0]
        mov ecx, dword ptr [eax + 0x1da0]
        mov edx, dword ptr [eax + 0x1d9c]
        push ecx
        push edx
        push 0x586f84
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xe0]
        mov dword ptr [esp + 0x28], ebx
        mov ecx, dword ptr [eax + 0x1d9c]
        dec ecx
        mov dword ptr [esp + 0x24], ecx
        fild qword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], ebx
        fsubr dword ptr ds:[0x55c934]
        fmul dword ptr ds:[0x55c930]
        fstp dword ptr [ebp + 0x143c]
        mov edx, dword ptr [esi + 0xe0]
        mov eax, dword ptr [edx + 0x1da0]
        dec eax
        mov dword ptr [esp + 0x24], eax
        mov eax, 0x101
        fild qword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], ebx
        fsubr dword ptr ds:[0x55c934]
        fmul dword ptr ds:[0x55c92c]
        fstp dword ptr [ebp + 0x1440]
        mov ecx, dword ptr [esi + 0xe0]
        fld dword ptr [ecx + 0x1dac]
        fmul dword ptr ds:[0x55c384]
        fstp dword ptr [ebp + 0x1444]
        mov edx, dword ptr [esi + 0xe0]
        mov ecx, dword ptr [edx + 0x1d9c]
        mov edx, 0x101
        sub eax, ecx
        shr eax, 0x1
        mov dword ptr [esp + 0x24], eax
        fild qword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], ebx
        fmul dword ptr ds:[0x55c61c]
        fstp dword ptr [ebp + 0x14d8]
        mov ecx, dword ptr [esi + 0xe0]
        sub edx, dword ptr [ecx + 0x1da0]
        shr edx, 0x1
        mov dword ptr [esp + 0x24], edx
        fild qword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c61c]
        fstp dword ptr [ebp + 0x14dc]
        fld dword ptr [ebp + 0x14d8]
        fadd st, st
        fsubr dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c70c]
        fstp dword ptr [ebp + 0x14e0]
        fld dword ptr [ebp + 0x14dc]
        fadd st, st
        fsubr dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c70c]
        fstp dword ptr [ebp + 0x14e4]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x55c728]
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [ebp + 0x14ec], 0x41700000
        fsub dword ptr [ebp + 0x14e0]
        fstp dword ptr [ebp + 0x14e8]
        mov ecx, dword ptr [eax + 0x4c]
        sub ecx, 0xb
        mov dword ptr [esp + 0x2c], ecx
        fild dword ptr [esp + 0x2c]
        fsub dword ptr [ebp + 0x14e0]
        call dword ptr [__ftol]
        mov dword ptr [edi + 0x20], eax
        fld dword ptr [ebp + 0x14ec]
        call dword ptr [__ftol]
        mov dword ptr [edi + 0x24], eax
        fld dword ptr [ebp + 0x14e0]
        call dword ptr [__ftol]
        mov dword ptr [edi + 0x28], eax
        fld dword ptr [ebp + 0x14e4]
        call dword ptr [__ftol]
        mov dword ptr [edi + 0x2c], eax
        mov edx, dword ptr ds:[0x586e64]
        mov eax, dword ptr ds:[0x586e60]
        mov ecx, dword ptr [ebp + 0xc]
        push edx
        push eax
        push ecx
        call dword ptr [rect_update_all_405600]
        fld dword ptr [ebp + 0x14e8]
        add esp, 0x20
        fst dword ptr [ebp + 0x1448]
        fadd dword ptr [ebp + 0x14e0]
        fstp dword ptr [ebp + 0x1450]
        fld dword ptr [ebp + 0x14ec]
        fst dword ptr [ebp + 0x144c]
        fadd dword ptr [ebp + 0x14e4]
        fstp dword ptr [ebp + 0x1454]
    L_4f5ef2:
        mov eax, dword ptr [ebp + 0x8c]
        mov dword ptr [ebp + 0x90], ebx
        cmp eax, ebx
        mov dword ptr [ebp + 0x94], ebx
        mov dword ptr [ebp + 0x1438], 0xf
        jz L_4f5f1a
        mov edx, dword ptr [ebp + 0xc]
        push 0x1
        push edx
        jmp L_4f5f1f
    L_4f5f1a:
        mov eax, dword ptr [ebp + 0xc]
        push ebx
        push eax
    L_4f5f1f:
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x8
        push ebx
        push ebx
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        jz L_4f5f4b
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [ebp + 0x88], ecx
        jmp L_4f5f51
    L_4f5f4b:
        mov dword ptr [ebp + 0x88], ebx
    L_4f5f51:
        mov edx, dword ptr [esp + 0x3c]
        push 0x1
        push ebx
        push 0x1
        push edx
        mov dword ptr [ebp + 0x9c], 0x3e800000
        mov dword ptr [ebp + 0xa0], 0xff289cff
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr [ebp + 0x98], eax
        jmp L_4f6b2f
    L_4f5f82:
        call dword ptr [global_5b7ed0_get]
        mov eax, dword ptr [eax + 0x2c]
        mov edi, dword ptr [esp + 0x4c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [edi]
        cmp eax, 0x2
        jnz L_4f5fd0
        push 0x44
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_4f5fb4
        push 0x586f6c
        call dword ptr [bt_log]
        add esp, 0x4
    L_4f5fb4:
        push 0x44
        push edi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_4f5fd0
        push 0x586f54
        call dword ptr [bt_log]
        add esp, 0x4
    L_4f5fd0:
        cmp dword ptr [edi], 0x1
        jnz L_4f6b2f
        mov ecx, dword ptr [esi + 0x8]
        xor edi, edi
        mov dword ptr [esp + 0x24], edi
        push edi
        mov edx, dword ptr [ecx + 0x28c]
        mov dword ptr [esp + 0x24], edx
        fild qword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], edi
        fsub dword ptr [ebp + 0x14e8]
        fdiv dword ptr [ebp + 0x1444]
        fstp dword ptr [ebp + 0x1458]
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [eax + 0x290]
        mov dword ptr [esp + 0x24], ecx
        fild qword ptr [esp + 0x24]
        fsub dword ptr [ebp + 0x14ec]
        fsubr dword ptr [ebp + 0x14e4]
        fdiv dword ptr [ebp + 0x1444]
        fstp dword ptr [ebp + 0x145c]
        call dword ptr [input_device_at]
        add esp, 0x4
        cmp eax, edi
        jz L_4f6b2f
        test byte ptr [eax + 0x284], 0x1
        jz L_4f6b2f
        mov ebp, dword ptr [ebp + 0x90]
        mov eax, dword ptr [esp + 0x3c]
        cmp ebp, eax
        jz L_4f6b2f
        push ebp
        call dword ptr [send_15_479fc0]
        add esp, 0x4
        jmp L_4f6b33
    L_4f606d:
        cmp ebx, 0x8
        jz L_4f6117
        cmp ebx, 0x81f
        jnz L_4f6b2f
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [edx + 0x10]
        sub eax, 0x0
        jz L_4f60e6
        dec eax
        jz L_4f60bf
        dec eax
        jnz L_4f6b33
        push 0x586f3c
        call dword ptr [bt_log]
        push 0x0
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        call dword ptr [send_b14_via_5b7f00_4f5980]
        push 0x1
        call dword ptr [send_b2a_via_5b7efc_4f78b0]
        add esp, 0x10
        jmp L_4f6b33
    L_4f60bf:
        push 0x586f28
        call dword ptr [bt_log]
        push 0x0
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        call dword ptr [send_b14_via_5b7f00_4f5980]
        push 0x0
        call dword ptr [send_b2a_via_5b7efc_4f78b0]
        add esp, 0x10
        jmp L_4f6b33
    L_4f60e6:
        mov ecx, dword ptr [ebp + 0x1434]
        mov eax, dword ptr [ebp + 0x90]
        or ecx, 0x14
        cmp eax, esi
        mov dword ptr [ebp + 0x1434], ecx
        jz L_4f6b33
        push esi
        call dword ptr [send_15_479fc0]
        add esp, 0x4
        mov dword ptr [ebp + 0x90], eax
        jmp L_4f6b33
    L_4f6117:
        call dword ptr [global_5b7ed0_get]
        mov eax, dword ptr [eax + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [ebp + 0x1434]
        test ah, 0x8
        jz L_4f6137
        mov dword ptr [esp + 0x10], 0x0
        jmp L_4f6140
    L_4f6137:
        call dword ptr [frame_seconds_get]
        fstp dword ptr [esp + 0x10]
    L_4f6140:
        mov eax, dword ptr [ebp + 0x1434]
        xor edi, edi
        test ah, 0x10
        jnz L_4f61f5
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        cmp eax, 0x1
        mov eax, dword ptr [ebp + 0x1434]
        jnz L_4f61e4
        test al, 0x80
        jnz L_4f61f5
        or al, 0x80
        mov dword ptr [ebp + 0x1434], eax
        mov eax, dword ptr [ebp + 0x90]
        cmp eax, edi
        jz L_4f61a2
        cmp eax, dword ptr [esp + 0x3c]
        jz L_4f6193
        push eax
        call dword ptr [send_15_479fc0]
        add esp, 0x4
    L_4f6193:
        mov ecx, dword ptr [ebp + 0x94]
        push ecx
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x4
    L_4f61a2:
        cmp dword ptr [ebp + 0x8c], edi
        jz L_4f61b6
        mov dword ptr [ebp + 0x14d0], 0x1
        jmp L_4f61c0
    L_4f61b6:
        mov dword ptr [ebp + 0x14d0], 0x3
    L_4f61c0:
        mov ebx, dword ptr [ebp + 0x1434]
        mov edx, dword ptr [ebp + 0xc]
        and bh, 0xfb
        push edi
        push edx
        mov dword ptr [ebp + 0x8c], edi
        mov dword ptr [ebp + 0x1434], ebx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x8
        jmp L_4f61f5
    L_4f61e4:
        test al, 0x80
        jz L_4f61f5
        and al, 0x7f
        mov dword ptr [ebp + 0x1434], eax
        call dword ptr [send_b13_via_5b7f00_4f59a0]
    L_4f61f5:
        fld dword ptr [esp + 0x10]
        fadd dword ptr [ebp + 0x9c]
        fst dword ptr [ebp + 0x9c]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4f621c
        mov dword ptr [ebp + 0x9c], 0x3e800000
    L_4f621c:
        mov ecx, dword ptr [ebp + 0x1434]
        test cl, 0x20
        jz L_4f625d
        fld dword ptr [esp + 0x10]
        fadd dword ptr [ebp + 0xa4]
        fst dword ptr [ebp + 0xa4]
        fcomp dword ptr ds:[0x55c418]
        fnstsw ax
        test ah, 0x41
        jnz L_4f625d
        test cl, 0x40
        mov dword ptr [ebp + 0xa4], edi
        jz L_4f6254
        and ecx, 0xffffffbf
        jmp L_4f6257
    L_4f6254:
        or ecx, 0x40
    L_4f6257:
        mov dword ptr [ebp + 0x1434], ecx
    L_4f625d:
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [eax + 0x290]
        mov edx, dword ptr [eax + 0x28c]
        push ecx
        push edx
        call dword ptr [in_view_range_4f5900]
        add esp, 0x8
        cmp eax, 0x1
        mov ebx, 0x400
        jnz L_4f6291
        test dword ptr [ebp + 0x1434], ebx
        jnz L_4f629d
        push edi
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x4
    L_4f6291:
        test dword ptr [ebp + 0x1434], ebx
        jz L_4f631e
    L_4f629d:
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esp + 0x24], edi
        mov ecx, dword ptr [eax + 0x28c]
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x18]
        fild qword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], edi
        fsub dword ptr [ebp + 0x14e8]
        fdiv dword ptr [ebp + 0x1444]
        fstp dword ptr [esp + 0x18]
        mov edx, dword ptr [eax + 0x290]
        lea eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x20], edx
        push eax
        fild qword ptr [esp + 0x24]
        push ecx
        fsub dword ptr [ebp + 0x14ec]
        fsubr dword ptr [ebp + 0x14e4]
        fdiv dword ptr [ebp + 0x1444]
        fstp dword ptr [esp + 0x24]
        call dword ptr [pick_ground_point_47fd70]
        add esp, 0x8
        test eax, eax
        jz L_4f6314
        cmp dword ptr [esi + 0x68], 0x1c
        jnz L_4f6310
        cmp dword ptr [esi + 0x50], 0x4
        jnz L_4f6310
        push 0xe
        jmp L_4f6316
    L_4f6310:
        push 0x2
        jmp L_4f6316
    L_4f6314:
        push 0x3
    L_4f6316:
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x4
    L_4f631e:
        test byte ptr [ebp + 0x1434], 0x4
        jz L_4f64b7
        mov eax, dword ptr [esi + 0x50]
        cmp eax, 0x4
        jz L_4f6340
        cmp eax, 0x5
        jz L_4f6340
        cmp eax, edi
        jnz L_4f64b7
    L_4f6340:
        lea edx, dword ptr [esp + 0x28]
        lea eax, dword ptr [ebp + 0x1458]
        push edx
        push eax
        call dword ptr [pick_ground_point_47fd70]
        add esp, 0x8
        test eax, eax
        jz L_4f64b7
        mov eax, dword ptr [esi + 0x50]
        cmp eax, 0x4
        jnz L_4f63f2
        mov edx, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esi + 0x74]
        mov dword ptr [esi + 0x74], edx
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esi + 0x68]
        mov edx, dword ptr [esp + 0x30]
        dec eax
        mov dword ptr [ecx + 0x8], edx
        mov dword ptr [esi + 0x50], 0xb
        jz L_4f63b8
        dec eax
        jnz L_4f64b7
        push 0x1
        push edi
        push 0x1
        push edi
        lea eax, dword ptr [esp + 0x38]
        push edi
        push eax
        push 0x26e
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [fn_48f060]
        add esp, 0x20
        jmp L_4f64b7
    L_4f63b8:
        call dword ptr [min_dist_4811e0]
        fst dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c530]
        fnstsw ax
        test ah, 0x1
        jz L_4f63e1
        lea ecx, dword ptr [esp + 0x18]
        push edi
        push ecx
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4f63e1:
        push 0x1
        push edi
        push 0x1
        push edi
        lea edx, dword ptr [esp + 0x38]
        push edi
        push edx
        jmp L_4f6497
    L_4f63f2:
        cmp eax, 0x5
        jnz L_4f6462
        mov eax, dword ptr [esi + 0x70]
        cmp eax, 0x8
        jge L_4f6459
        mov eax, dword ptr [esi + eax*4 + 0xd4]
        mov ecx, dword ptr [esp + 0x28]
        add eax, 0x18
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x70]
        mov eax, dword ptr [esi + edx*4 + 0xd4]
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x70]
        mov edx, dword ptr [esp + 0x28]
        lea eax, dword ptr [eax + eax*2]
        lea ecx, dword ptr [esi + eax*4 + 0x74]
        mov dword ptr [esi + eax*4 + 0x74], edx
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [ecx + 0x8], edx
        mov eax, dword ptr [esi + 0x70]
        inc eax
        mov dword ptr [esi + 0x70], eax
        jmp L_4f64b7
    L_4f6459:
        mov dword ptr [esi + 0x50], 0xc
        jmp L_4f64b7
    L_4f6462:
        call dword ptr [min_dist_4811e0]
        fst dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c530]
        fnstsw ax
        test ah, 0x1
        jz L_4f648b
        lea eax, dword ptr [esp + 0x18]
        push edi
        push eax
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0xc
    L_4f648b:
        push 0x1
        push edi
        push 0x1
        push edi
        lea ecx, dword ptr [esp + 0x38]
        push edi
        push ecx
    L_4f6497:
        push 0x266
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [fn_48f060]
        push edi
        push 0x2
        push 0x283
        call dword ptr [send_125_49ab80]
        add esp, 0x2c
    L_4f64b7:
        mov eax, dword ptr [ebp + 0x1434]
        push ebp
        and al, 0xfb
        mov dword ptr [ebp + 0xa8], edi
        mov dword ptr [ebp + 0x1434], eax
        call dword ptr [slots_points_add_scaled_4f7670]
        mov eax, dword ptr [ebp + 0x1434]
        add esp, 0x4
        test al, 0x10
        jz L_4f6512
        cmp dword ptr [esi + 0x50], edi
        jnz L_4f64ed
        and al, 0xef
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6512
    L_4f64ed:
        cmp dword ptr [esi + 0x70], edi
        jle L_4f6512
        lea ebx, dword ptr [esi + 0x74]
    L_4f64f5:
        push -0x1
        push 0x0
        push 0xa
        push ebx
        push ebp
        call dword ptr [point_add_scaled_4f7440]
        mov eax, dword ptr [esi + 0x70]
        add esp, 0x14
        inc edi
        add ebx, 0xc
        cmp edi, eax
        jl L_4f64f5
        xor edi, edi
    L_4f6512:
        push ebp
        push 0x4f7380
        push 0x12b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        push ebp
        call dword ptr [list_points_add_scaled_4f75c0]
        add esp, 0x14
        call dword ptr [send_b17_via_5b7efc_4f78d0]
        cmp eax, 0x1
        jnz L_4f6b2f
        call dword ptr [send_b29_via_5b7efc_4f9f00]
        test eax, eax
        jnz L_4f6b2f
        cmp dword ptr [ebp + 0x8c], edi
        jz L_4f6b2f
        call dword ptr [send_b14_via_5b7f00_4f5980]
        jmp L_4f6b2f
    L_4f6562:
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [edx + 0x10]
        test eax, eax
        jnz L_4f6b2f
        mov eax, dword ptr [ebp + 0x1434]
        push 0x586f10
        or ah, 0x4
        mov dword ptr [ebp + 0x1434], eax
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x94]
        push eax
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x8
        mov dword ptr [ebp + 0x94], eax
        jmp L_4f6b33
    L_4f65a4:
        cmp ebx, 0x924
        ja L_4f6662
        jz L_4f6648
        mov eax, ebx
        sub eax, 0x822
        jz L_4f65f0
        sub eax, 0xc
        jnz L_4f6b2f
        mov ecx, dword ptr [esp + 0x48]
        mov eax, dword ptr [ecx + 0x10]
        test eax, eax
        jz L_4f6b2f
        push eax
        push 0x1ff
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_4f6b33
    L_4f65f0:
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [edx + 0x10]
        test eax, eax
        jnz L_4f6b2f
        mov ecx, dword ptr [ebp + 0x1434]
        push 0x586ef4
        and ch, 0xfb
        mov dword ptr [ebp + 0x1434], ecx
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x94]
        push eax
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x8
        call dword ptr [global_5b7ed0_get]
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [ecx + 0x8]
        test eax, eax
        jz L_4f6b2f
        mov ecx, dword ptr [eax + 0x5c]
        or cl, 0x80
        mov dword ptr [eax + 0x5c], ecx
        jmp L_4f6b33
    L_4f6648:
        mov eax, dword ptr [esp + 0x48]
        dec eax
        jnz L_4f6b2f
        mov dword ptr [ebp + 0x14d4], 0x1
        jmp L_4f6b33
    L_4f6662:
        mov eax, ebx
        sub eax, 0xb13
        jz L_4f6712
        dec eax
        jnz L_4f6b2f
        mov eax, dword ptr [ebp + 0x1434]
        test ah, 0x10
        jz L_4f6699
        mov ecx, dword ptr [ebp + 0x8c]
        test ecx, ecx
        jnz L_4f6699
        and ah, 0xfb
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f6699:
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        test eax, eax
        mov eax, dword ptr [ebp + 0x8c]
        jz L_4f66c9
        test eax, eax
        jnz L_4f66cd
        mov eax, dword ptr [ebp + 0x1434]
        and ah, 0xfb
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f66c9:
        test eax, eax
        jz L_4f66d9
    L_4f66cd:
        mov dword ptr [ebp + 0x14d0], 0x1
        jmp L_4f66e3
    L_4f66d9:
        mov dword ptr [ebp + 0x14d0], 0x3
    L_4f66e3:
        mov esi, dword ptr [ebp + 0x1434]
        mov edx, dword ptr [ebp + 0xc]
        and esi, 0xfffffbff
        push 0x0
        push edx
        mov dword ptr [ebp + 0x8c], 0x0
        mov dword ptr [ebp + 0x1434], esi
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x8
        jmp L_4f6b33
    L_4f6712:
        mov eax, dword ptr [ebp + 0x1434]
        test ah, 0x10
        jnz L_4f6b2f
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        test eax, eax
        jnz L_4f6b2f
        mov eax, dword ptr [esp + 0x48]
        xor ebx, ebx
        cmp eax, ebx
        mov edi, 0x1
        jz L_4f674c
        mov dword ptr [ebp + 0x14d0], edi
    L_4f674c:
        mov eax, dword ptr [ebp + 0x14d0]
        dec eax
        jz L_4f6794
        sub eax, 0x2
        jz L_4f677c
        mov eax, dword ptr [ebp + 0xc]
        push ebx
        push eax
        mov dword ptr [ebp + 0x14d0], 0x4
        mov dword ptr [ebp + 0x8c], ebx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x8
        jmp L_4f6b2f
    L_4f677c:
        mov ecx, dword ptr [ebp + 0xc]
        push ebx
        push ecx
        mov dword ptr [ebp + 0x8c], ebx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x8
        jmp L_4f6b2f
    L_4f6794:
        call dword ptr [global_5b7ed0_get]
        mov edx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [ebp + 0xc]
        push edi
        push eax
        mov esi, dword ptr [edx + 0x8]
        mov dword ptr [ebp + 0x8c], edi
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [eax + 0x290]
        mov edx, dword ptr [eax + 0x28c]
        push ecx
        push edx
        call dword ptr [in_view_range_4f5900]
        add esp, 0x10
        cmp eax, edi
        jnz L_4f6b2f
        mov esi, dword ptr [esi + 0x8]
        mov dword ptr [esp + 0x24], ebx
        mov eax, dword ptr [esi + 0x28c]
        mov dword ptr [esp + 0x20], eax
        fild qword ptr [esp + 0x20]
        fcom dword ptr [ebp + 0x14e8]
        fnstsw ax
        test ah, 0x1
        jnz L_4f6b2d
        fld dword ptr [ebp + 0x14e0]
        fadd dword ptr [ebp + 0x14e8]
        fcomp st(1)
        fnstsw ax
        test ah, 0x1
        fstp st
        jnz L_4f6b2f
        mov ecx, dword ptr [esi + 0x290]
        mov dword ptr [esp + 0x24], ebx
        mov dword ptr [esp + 0x20], ecx
        fild qword ptr [esp + 0x20]
        fcom dword ptr [ebp + 0x14ec]
        fnstsw ax
        test ah, 0x1
        jnz L_4f6b2d
        fld dword ptr [ebp + 0x14e4]
        fadd dword ptr [ebp + 0x14ec]
        fcomp st(1)
        fnstsw ax
        test ah, 0x1
        fstp st
        jnz L_4f6b2f
        mov eax, dword ptr [ebp + 0x1434]
        or ah, 0x4
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b2f
    L_4f6863:
        mov eax, dword ptr [ebp + 0x1434]
        test ah, 0x10
        jnz L_4f6b2f
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        test eax, eax
        jnz L_4f6b2f
        mov eax, dword ptr [ebp + 0x8c]
        push 0x0
        test eax, eax
        push 0x0
        jz L_4f68a9
        push 0xb14
        push esi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4f6b33
    L_4f68a9:
        push 0xb13
        push esi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4f6b33
    L_4f68bc:
        lea eax, dword ptr [ebx - 0xb16]
        cmp eax, 0x15
        ja L_4f6b2f
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4f6b90]
        cmp edx, 0
        je L_4f68da
        cmp edx, 1
        je L_4f68e8
        cmp edx, 2
        je L_4f690f
        cmp edx, 3
        je L_4f69a9
        cmp edx, 4
        je L_4f6936
        cmp edx, 5
        je L_4f699a
        cmp edx, 6
        je L_4f6a92
        cmp edx, 7
        je L_4f6ab7
        cmp edx, 8
        je L_4f6aff
        cmp edx, 9
        je L_4f6adb
        cmp edx, 10
        je L_4f6b2f
        int 3  // Sprungtabelle 0x4f6b64 (11 Einträge), edx vorher geprüft
    L_4f68da:
        mov eax, dword ptr [ebp + 0x8c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4f68e8:
        mov eax, dword ptr [ebp + 0x8c]
        test eax, eax
        jnz L_4f68fc
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4f68fc:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 0x50]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4f690f:
        mov eax, dword ptr [ebp + 0x8c]
        test eax, eax
        jnz L_4f6923
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4f6923:
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 0x4c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4f6936:
        mov eax, dword ptr [esp + 0x4c]
        test eax, eax
        jz L_4f6952
        mov eax, dword ptr [esp + 0x48]
        mov ecx, dword ptr [ebp + 0x1438]
        or ecx, eax
        mov dword ptr [ebp + 0x1438], ecx
        jmp L_4f6966
    L_4f6952:
        mov ecx, dword ptr [esp + 0x48]
        mov eax, dword ptr [ebp + 0x1438]
        not ecx
        and eax, ecx
        mov dword ptr [ebp + 0x1438], eax
    L_4f6966:
        test byte ptr [esp + 0x48], 0x4
        jz L_4f6b2f
        test byte ptr [ebp + 0x1438], 0x4
        jz L_4f698a
        push 0x1
        push ebp
        call dword ptr [tacmap_load_and_copy_4f6bb0]
        add esp, 0x8
        jmp L_4f6b33
    L_4f698a:
        push 0x0
        push ebp
        call dword ptr [tacmap_load_and_copy_4f6bb0]
        add esp, 0x8
        jmp L_4f6b33
    L_4f699a:
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [ebp + 0xa0], edx
        jmp L_4f6b33
    L_4f69a9:
        mov eax, dword ptr [ebp + 0x8]
        mov edx, dword ptr [ebp + 0xc]
        push 0x0
        push edx
        mov ecx, dword ptr [eax + 0xc]
        mov edi, dword ptr [ecx]
        call dword ptr [list_find_obj_by_10_405530]
        mov esi, eax
        call dword ptr [sub_402450]
        fild dword ptr [edi + 0x4c]
        fsubr dword ptr [eax + 0x10]
        mov dword ptr ds:[0x586e64], 0x0
        fstp dword ptr ds:[0x586e60]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x55c728]
        mov dword ptr [ebp + 0x14ec], 0x41700000
        fsub dword ptr [ebp + 0x14e0]
        fstp dword ptr [ebp + 0x14e8]
        mov eax, dword ptr [edi + 0x4c]
        sub eax, 0xb
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x20]
        fsub dword ptr [ebp + 0x14e0]
        call dword ptr [__ftol]
        mov dword ptr [esi + 0x20], eax
        fld dword ptr [ebp + 0x14ec]
        call dword ptr [__ftol]
        mov dword ptr [esi + 0x24], eax
        fld dword ptr [ebp + 0x14e0]
        call dword ptr [__ftol]
        mov dword ptr [esi + 0x28], eax
        fld dword ptr [ebp + 0x14e4]
        call dword ptr [__ftol]
        mov dword ptr [esi + 0x2c], eax
        mov ecx, dword ptr ds:[0x586e64]
        mov edx, dword ptr ds:[0x586e60]
        mov eax, dword ptr [ebp + 0xc]
        push ecx
        push edx
        push eax
        call dword ptr [rect_update_all_405600]
        fld dword ptr [ebp + 0x14e8]
        add esp, 0x14
        fst dword ptr [ebp + 0x1448]
        fadd dword ptr [ebp + 0x14e0]
        fstp dword ptr [ebp + 0x1450]
        fld dword ptr [ebp + 0x14ec]
        fst dword ptr [ebp + 0x144c]
        fadd dword ptr [ebp + 0x14e4]
        fstp dword ptr [ebp + 0x1454]
        jmp L_4f6b33
    L_4f6a92:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        mov eax, dword ptr [ebp + 0x1434]
        jz L_4f6aad
        or al, 0x20
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f6aad:
        and al, 0x9f
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f6ab7:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        mov eax, dword ptr [ebp + 0x1434]
        jz L_4f6ad0
        or ah, 0x2
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f6ad0:
        and ah, 0xfd
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f6adb:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        mov eax, dword ptr [ebp + 0x1434]
        jz L_4f6af4
        or ah, 0x8
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f6af4:
        and ah, 0xf7
        mov dword ptr [ebp + 0x1434], eax
        jmp L_4f6b33
    L_4f6aff:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        mov eax, dword ptr [ebp + 0x1434]
        jz L_4f6b1d
        or ah, 0x10
        mov dword ptr [ebp + 0x1434], eax
        call dword ptr [send_b14_via_5b7f00_4f5980]
        jmp L_4f6b33
    L_4f6b1d:
        and ah, 0xef
        mov dword ptr [ebp + 0x1434], eax
        call dword ptr [send_b13_via_5b7f00_4f59a0]
        jmp L_4f6b33
    L_4f6b2d:
        fstp st
    L_4f6b2f:
        mov ebx, dword ptr [esp + 0x44]
    L_4f6b33:
        mov edx, dword ptr [esp + 0x48]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x58]
        mov ecx, esp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x4c]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x4f5a10, entry_c7_message_4f5a10, "83 ec 28 53 8b 5c 24 38");

// Rückruf, nur als Direktwert erreichbar (Fundstelle laut work/x_inventory.txt eine andere Rückruffunktion).
// Ruft u. a. global_5b7f00_get, global_5b7e90_field_94_4f0290, send_122_49ab00, send_cmd_35fff_4cdac0; Texte
// "%02d:%02d". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4f6c80
__declspec(naked) int __cdecl fn_4f6c80() {
    __asm {
        sub esp, 0x10
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [global_5b7f00_get]
        mov esi, eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        xor ebp, ebp
        cmp esi, ebp
        mov dword ptr [esp + 0x1c], ebp
        mov dword ptr [esp + 0x18], ebp
        jz L_4f7253
        mov eax, dword ptr [esi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, 0x1
        mov ecx, dword ptr [esi + 0x14d4]
        mov edi, dword ptr [esi + 0x8]
        cmp ecx, eax
        jz L_4f7258
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x28]
        mov ebx, dword ptr [esp + 0x24]
        push ecx
        push edx
        push ebx
        call dword ptr [send_cmd_35fff_4cdac0]
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x10
        cmp eax, 0x1
        jz L_4f7253
        mov eax, dword ptr [esi + 0x1434]
        test ah, 0x10
        jnz L_4f7253
        cmp dword ptr [esi + 0x8c], ebp
        jz L_4f7253
        mov eax, dword ptr [edi + 0xc]
        mov ecx, dword ptr ds:[0x586e60]
        mov edx, dword ptr ds:[0x586e64]
        mov dword ptr [esp + 0x14], ecx
        mov ebp, dword ptr [eax]
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        mov dword ptr [esp + 0x10], edx
        jz L_4f6ee2
        mov eax, dword ptr [esi + 0x74]
        push -0x1
        push 0x40000000
        push ecx
        fild dword ptr [eax + 0x18]
        fsubr dword ptr [esi + 0x14ec]
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x14]
        push ecx
        fsubr dword ptr [esi + 0x14e8]
        fstp dword ptr [esp]
        push eax
        push ebx
        call dword ptr [quad_submit_53a900]
        fld dword ptr [esi + 0x14ec]
        fadd dword ptr [esi + 0x14e4]
        mov eax, dword ptr [esi + 0x7c]
        add esp, 0x18
        push -0x1
        push 0x40000000
        push ecx
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x14]
        push ecx
        fsubr dword ptr [esi + 0x14e8]
        fstp dword ptr [esp]
        push eax
        push ebx
        call dword ptr [quad_submit_53a900]
        fld dword ptr [esi + 0x14ec]
        fadd dword ptr [esi + 0x14e4]
        add esp, 0x18
        mov eax, dword ptr [esi + 0x84]
        push -0x1
        push 0x40000000
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [esi + 0x14e8]
        fadd dword ptr [esi + 0x14e0]
        push ecx
        fstp dword ptr [esp]
        push eax
        push ebx
        call dword ptr [quad_submit_53a900]
        mov edi, dword ptr [esi + 0x80]
        mov ecx, dword ptr [esi + 0x14e8]
        add esp, 0x18
        mov edx, edi
        mov dword ptr [esp + 0x2c], ecx
        fild dword ptr [edx + 0x18]
        push -0x1
        push ecx
        fstp dword ptr [esp]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x55c928]
        push ecx
        mov eax, dword ptr [esp + 0x38]
        fsub dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c4c4]
        fstp dword ptr [esp]
        fild dword ptr [edi + 0x18]
        push 0x40000000
        push ecx
        fsubr dword ptr [esi + 0x14ec]
        fstp dword ptr [esp]
        push eax
        push edi
        push ebx
        call dword ptr [quad_submit_offset_53ad60]
        mov eax, dword ptr [esi + 0x80]
        add esp, 0x20
        fild dword ptr [eax + 0x18]
        push -0x1
        push ecx
        mov ecx, dword ptr [esi + 0x14e0]
        fstp dword ptr [esp]
        fld dword ptr [esi + 0x14ec]
        fadd dword ptr [esi + 0x14e4]
        push ecx
        push 0x40000000
        mov edx, dword ptr [esi + 0x14e8]
        push ecx
        fstp dword ptr [esp]
        push edx
        push eax
        push ebx
        call dword ptr [quad_submit_offset_53ad60]
        mov eax, dword ptr [esi + 0x78]
        mov ecx, dword ptr [esi + 0x14e4]
        add esp, 0x20
        fild dword ptr [eax + 0x14]
        push -0x1
        push ecx
        mov ecx, dword ptr [esi + 0x14ec]
        fstp dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x14e8]
        fsub dword ptr [esp + 0x34]
        push edx
        push 0x40000000
        push ecx
        push ecx
        fstp dword ptr [esp]
        push eax
        push ebx
        call dword ptr [quad_submit_offset_53ad60]
        fld dword ptr [esi + 0x14ec]
        fadd dword ptr [esi + 0x14e4]
        mov eax, dword ptr [esi + 0x78]
        add esp, 0x20
        fsub dword ptr ds:[0x55c938]
        push -0x1
        push ecx
        fadd dword ptr ds:[0x55c3bc]
        fstp dword ptr [esp]
        fild dword ptr [eax + 0x14]
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [esi + 0x14e8]
        fadd dword ptr [esi + 0x14e0]
        push 0x40000000
        push 0x424c0000
        push ecx
        fstp dword ptr [esp]
        push eax
        push ebx
        call dword ptr [quad_submit_offset_53ad60]
        add esp, 0x20
    L_4f6ee2:
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        push 0x3fe66666
        push edx
        push eax
        push ebp
        push ebx
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [ebp + 0x54]
        mov edx, dword ptr [esi + 0xc]
        push ecx
        push edx
        push ebx
        call dword ptr [input_dispatch_833_all_4054b0]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x20
        test eax, eax
        jz L_4f6f3e
        mov edx, dword ptr [esi + 0x14ec]
        lea eax, dword ptr [esi + 0x14e0]
        lea ecx, dword ptr [esi + 0x14d8]
        push eax
        mov eax, dword ptr [esi + 0x14e8]
        push ecx
        mov ecx, dword ptr [esi + 0x18]
        push 0x3fd9999a
        push edx
        push eax
        push ecx
        push ebx
        call dword ptr [quad_draw_4f7260]
        add esp, 0x1c
    L_4f6f3e:
        fld dword ptr [esi + 0x9c]
        fmul dword ptr ds:[0x55c3b0]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x2c], eax
        mov ebp, dword ptr [esi + 0x1460]
        fild dword ptr [esp + 0x2c]
        mov eax, dword ptr [esi + 0xa8]
        mov dword ptr [esp + 0x2c], ebp
        cmp ebp, eax
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [esp + 0x28]
        jge L_4f7038
        lea edx, dword ptr [ebp + ebp*4]
        lea edi, dword ptr [esi + edx*4 + 0xb0]
    L_4f6f84:
        mov eax, dword ptr [edi + 0x4]
        cmp eax, 0xa
        jnz L_4f6fc6
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [edi - 0x4]
        push 0xffffff00
        push 0x3f800000
        inc eax
        push ecx
        push edx
        push eax
        push 0x5610d4
        mov dword ptr [esp + 0x30], eax
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebx
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        add esp, 0x1c
        jmp L_4f7022
    L_4f6fc6:
        cmp eax, -0x1
        jz L_4f7022
        mov ecx, dword ptr [edi]
        mov edx, dword ptr [edi - 0x4]
        mov eax, dword ptr [esi + eax*4 + 0x1c]
        lea ebp, dword ptr [esi + 0x1448]
        push ebp
        push -0x1
        push 0x3f800000
        push ecx
        push edx
        push eax
        push ebx
        call dword ptr [sprite_quad_clipped_centered_53b3e0]
        mov eax, dword ptr [edi + 0x8]
        add esp, 0x1c
        test ah, 0x2
        jz L_4f701e
        test ah, 0x4
        jz L_4f701e
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [edi + 0xc]
        mov eax, dword ptr [edi]
        push ecx
        mov ecx, dword ptr [edi - 0x4]
        push ebp
        push edx
        mov edx, dword ptr [esi + 0x6c]
        push 0x3f800000
        push eax
        push ecx
        push edx
        push ebx
        call dword ptr [sprite_quad_clipped_scaled_53b680]
        add esp, 0x20
    L_4f701e:
        mov ebp, dword ptr [esp + 0x2c]
    L_4f7022:
        mov eax, dword ptr [esi + 0xa8]
        inc ebp
        add edi, 0x14
        cmp ebp, eax
        mov dword ptr [esp + 0x2c], ebp
        jl L_4f6f84
    L_4f7038:
        mov eax, dword ptr [esi + 0x1460]
        mov dword ptr [esp + 0x2c], 0x0
        test eax, eax
        jle L_4f718e
        lea ebp, dword ptr [esi + 0xac]
    L_4f7054:
        mov edi, dword ptr [esp + 0x1c]
        cmp edi, 0x3
        jge L_4f7075
        lea eax, dword ptr [edi + edi*8]
        lea eax, dword ptr [esi + eax*4 + 0x1480]
    L_4f7067:
        cmp dword ptr [eax], 0x0
        jnz L_4f7075
        inc edi
        add eax, 0x24
        cmp edi, 0x3
        jl L_4f7067
    L_4f7075:
        lea ecx, dword ptr [edi + edi*8]
        mov eax, dword ptr [esi + ecx*4 + 0x1484]
        test eax, eax
        jz L_4f716f
        push 0x0
        push 0x0
        push 0x639
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, eax
        add esp, 0x10
        test edx, edx
        jz L_4f716f
        mov ecx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [ebp]
        mov dword ptr [esp + 0x28], ecx
        mov ecx, dword ptr [esi + 0x34]
        mov dword ptr [esp + 0x24], eax
        fild dword ptr [ecx + 0x14]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [esp + 0x24]
        fsub st, st(1)
        fcomp dword ptr [esi + 0x1448]
        fnstsw ax
        test ah, 0x1
        jz L_4f70e1
        fadd dword ptr [esi + 0x1448]
        fstp dword ptr [esp + 0x24]
        jmp L_4f7102
    L_4f70e1:
        fld st
        fadd dword ptr [esp + 0x24]
        fcomp dword ptr [esi + 0x1450]
        fnstsw ax
        test ah, 0x41
        jnz L_4f7100
        fld dword ptr [esi + 0x1450]
        fsub st, st(1)
        fstp dword ptr [esp + 0x24]
    L_4f7100:
        fstp st
    L_4f7102:
        fild dword ptr [ecx + 0x18]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [esp + 0x28]
        fsub st, st(1)
        fcomp dword ptr [esi + 0x144c]
        fnstsw ax
        test ah, 0x1
        jz L_4f712a
        fadd dword ptr [esi + 0x144c]
        fstp dword ptr [esp + 0x28]
        jmp L_4f714b
    L_4f712a:
        fld st
        fadd dword ptr [esp + 0x28]
        fcomp dword ptr [esi + 0x1454]
        fnstsw ax
        test ah, 0x41
        jnz L_4f7149
        fld dword ptr [esi + 0x1454]
        fsub st, st(1)
        fstp dword ptr [esp + 0x28]
    L_4f7149:
        fstp st
    L_4f714b:
        fld dword ptr [edx + 0x8]
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x24]
        push ecx
        fchs
        fstp dword ptr [esp]
        push -0x1
        push 0x3f800000
        push edx
        push eax
        push ecx
        push ebx
        call dword ptr [rotated_quad_draw_4f98e0]
        add esp, 0x1c
    L_4f716f:
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [esi + 0x1460]
        inc edi
        inc eax
        add ebp, 0x14
        cmp eax, ecx
        mov dword ptr [esp + 0x1c], edi
        mov dword ptr [esp + 0x2c], eax
        jl L_4f7054
    L_4f718e:
        mov eax, dword ptr [esi + 0x1434]
        test ah, 0x2
        jz L_4f7253
        test al, 0x40
        jnz L_4f7253
        call dword ptr [sound_get_volume_4f9dd0]
        mov ecx, dword ptr [esi + 0x70]
        mov eax, dword ptr [ecx + 0x14]
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fiadd dword ptr [ecx + 0xc]
        fadd dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        fild dword ptr [ecx + 0x10]
        fadd dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x10]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_4f7251
        fld st
        fmul dword ptr ds:[0x55c8ac]
        call dword ptr [__ftol]
        mov ecx, dword ptr [esi + 0xa0]
        mov edx, dword ptr [esp + 0x10]
        mov edi, eax
        mov eax, dword ptr [esp + 0x14]
        push ecx
        push 0x3f800000
        push edx
        push eax
        lea eax, dword ptr [edi + edi*2]
        lea ecx, dword ptr [eax + eax*4]
        shl ecx, 0x2
        mov dword ptr [esp + 0x3c], ecx
        fild dword ptr [esp + 0x3c]
        fsubr st, st(1)
        call dword ptr [__ftol]
        push eax
        push edi
        push 0x586ff4
        fstp st
        call dword ptr [va_format]
        add esp, 0xc
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebx
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        add esp, 0x1c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    L_4f7251:
        fstp st
    L_4f7253:
        mov eax, 0x1
    L_4f7258:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x4f6c80, fn_4f6c80, "83 ec 10 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0xc6 (eingetragen in text_4f.cpp, table_entry_set_c6_4f7730), nur als
// Direktwert erreichbar. Ruft u. a. fill_bytes_backward_5455a0, sub_402450, table_560990_entry,
// view_node_create_535ce0; Texte "hud/small_tactmap.b2d", "Interface/FrontEndTacMaps.b2"; 4 Sprungtabellen als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4f7c90
__declspec(naked) int __cdecl entry_c6_message_4f7c90(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x124
        mov ecx, dword ptr [esp + 0x138]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x130]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x140]
        cmp eax, 0xb1b
        ja L_4f8e6c
        cmp eax, 0xb1b
        jz L_4f8c2f
        cmp eax, 0x924
        ja L_4f885b
        jz L_4f883e
        cmp eax, 0x81f
        ja L_4f87a0
        jz L_4f8647
        dec eax
        cmp eax, 0x7
        ja L_4f91aa
        cmp eax, 0
        je L_4f7cfe
        cmp eax, 1
        je L_4f822b
        cmp eax, 2
        je L_4f91aa
        cmp eax, 3
        je L_4f91aa
        cmp eax, 4
        je L_4f91aa
        cmp eax, 5
        je L_4f91aa
        cmp eax, 6
        je L_4f8545
        cmp eax, 7
        je L_4f82aa
        int 3  // Sprungtabelle 0x4f91e8 (8 Einträge), eax vorher geprüft
    L_4f7cfe:
        xor ebx, ebx
        push 0x14d0
        push ebx
        push esi
        call dword ptr [fill_bytes_backward_5455a0]
        add esp, 0xc
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x10], ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x14]
        push ebx
        fld dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [esp + 0x20], edx
        push ebx
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c308]
        push ebx
        fst dword ptr [esp + 0x24]
        fld st
        fchs
        fstp dword ptr [esp + 0x34]
        fld st(1)
        mov eax, dword ptr [esp + 0x24]
        fchs
        fstp dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x24], eax
        fstp dword ptr [esp + 0x3c]
        fst dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push ebx
        lea ecx, dword ptr [esp + 0x28]
        push ebx
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        push edx
        push 0x41200000
        push 0x4
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        push ebx
        push ebx
        push 0x4f9350
        push eax
        mov dword ptr [esi], eax
        call dword ptr [sorted_entry_add_38_535c60]
        lea ecx, dword ptr [esi + 0x34]
        mov dword ptr [esi + 0x4], eax
        push ecx
        call dword ptr [list_init]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x174]
        push 0x5
        push 0x587050
        push 0x587010
        push edx
        push eax
        push 0x5871e4
        call dword ptr [names_lists_create_403610]
        mov edi, eax
        add esp, 0x54
        mov dword ptr [esi + 0x8], edi
        mov eax, dword ptr [edi + 0x10]
        mov ecx, dword ptr [edi + 0xc]
        push 0x1
        mov eax, dword ptr [eax]
        mov edx, dword ptr [ecx]
        push eax
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esi + 0xc], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov ecx, dword ptr [esi + 0xc]
        push 0x1
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [esi + 0xc]
        push ebx
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov ebp, eax
        mov eax, dword ptr [ebp + 0x20]
        neg eax
        mov dword ptr [esp + 0x34], eax
        fild dword ptr [esp + 0x34]
        fstp dword ptr ds:[0x587008]
        mov ecx, dword ptr [ebp + 0x24]
        neg ecx
        mov dword ptr [esp + 0x34], ecx
        fild dword ptr [esp + 0x34]
        fstp dword ptr ds:[0x58700c]
        call dword ptr [sub_402450]
        mov edx, dword ptr [esp + 0x28]
        add esp, 0x14
        fild dword ptr [edx + 0x4c]
        fsubr dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x587008]
        fstp dword ptr ds:[0x587000]
        fld dword ptr ds:[0x58700c]
        fchs
        fst dword ptr ds:[0x587004]
        fadd dword ptr ds:[0x58700c]
        mov eax, dword ptr [esi + 0xc]
        fstp dword ptr [esp]
        fld dword ptr ds:[0x587000]
        fadd dword ptr ds:[0x587008]
        push ecx
        fstp dword ptr [esp]
        push eax
        call dword ptr [rect_update_all_405600]
        mov ecx, dword ptr [esi + 0xc]
        push 0x3fc00000
        push ecx
        call dword ptr [list_set_obj_48_405670]
        mov edx, dword ptr [esp + 0x14c]
        mov eax, dword ptr [esi + 0xc]
        push edx
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr ds:[0x587000]
        push 0x1
        mov dword ptr [esi + 0x146c], ecx
        push ebx
        fild dword ptr [ebp + 0x28]
        fadd dword ptr ds:[0x587000]
        fstp dword ptr [esi + 0x1474]
        mov edx, dword ptr ds:[0x587004]
        mov dword ptr [esi + 0x1470], edx
        fild dword ptr [ebp + 0x2c]
        fadd dword ptr ds:[0x587004]
        fstp dword ptr [esi + 0x1478]
        mov eax, dword ptr [edi + 0xc]
        mov ecx, dword ptr [eax]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [esi + 0x28], eax
        mov edx, dword ptr [edi + 0x10]
        push 0x1
        mov eax, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esi + 0x10], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov eax, dword ptr [esi + 0x10]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        fld dword ptr ds:[0x587004]
        fadd dword ptr ds:[0x58700c]
        add esp, 0x34
        fstp dword ptr [esp]
        fld dword ptr ds:[0x587000]
        fadd dword ptr ds:[0x587008]
        push ecx
        mov ecx, dword ptr [esi + 0x10]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [rect_update_all_405600]
        mov edx, dword ptr [esi + 0x10]
        push 0x3fc00000
        push edx
        call dword ptr [list_set_obj_48_405670]
        mov eax, dword ptr [esp + 0x14c]
        mov ecx, dword ptr [esi + 0x10]
        push eax
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [edi + 0xc]
        push 0x1
        push ebx
        mov eax, dword ptr [edx + 0x4]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [esi + 0x2c], eax
        mov ecx, dword ptr [edi + 0xc]
        mov eax, dword ptr [ecx + 0x8]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0x20], eax
        mov edx, dword ptr [edi + 0xc]
        mov eax, dword ptr [edx + 0xc]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0x24], eax
        mov eax, dword ptr [edi + 0xc]
        mov eax, dword ptr [eax + 0x10]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0x30], eax
        call dword ptr [sub_402450]
        push eax
        push 0x586fb4
        call dword ptr [call_53a030_zero_53a010]
        mov dword ptr [esi + 0x14], eax
        call dword ptr [global_5b7f28_addr]
        mov ecx, dword ptr [eax + 0x4]
        lea edx, dword ptr [esp + 0x70]
        push ecx
        push 0x586fa8
        push edx
        call dword ptr [crt_sprintf]
        mov ecx, dword ptr [esi + 0x14]
        add esp, 0x48
        lea eax, dword ptr [esp + 0x34]
        push eax
        push ecx
        call dword ptr [list_4_find_by_name_539ed0]
        push ebx
        push eax
        mov dword ptr [esi + 0x18], eax
        call dword ptr [find_next_by_key_405590]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [esi + 0x6c], ebx
        mov dword ptr [esi + 0x13f8], ebx
        mov dword ptr [esi + 0x148c], 0x1
        mov dword ptr [esi + 0x14cc], ebx
        call dword ptr [global_5b7f14_get]
        mov dword ptr [esi + 0x40], eax
        mov eax, dword ptr [eax + 0xe0]
        mov edx, dword ptr [eax + 0x1da0]
        mov eax, dword ptr [eax + 0x1d9c]
        push edx
        push eax
        push 0x586f84
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x40]
        mov dword ptr [esp + 0x3c], ebx
        add esp, 0x1c
        mov edx, dword ptr [ecx + 0xe0]
        mov eax, dword ptr [edx + 0x1d9c]
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fsubr dword ptr ds:[0x55c934]
        fmul dword ptr ds:[0x55c308]
        fadd dword ptr ds:[0x55c66c]
        fst dword ptr [esi + 0x147c]
        fcomp dword ptr ds:[0x55c66c]
        fnstsw ax
        test ah, 0x1
        jz L_4f8061
        mov dword ptr [esi + 0x147c], 0x42a00000
    L_4f8061:
        fld dword ptr ds:[0x55c934]
        fsub dword ptr [esi + 0x147c]
        mov dword ptr [esp + 0x20], ebx
        fstp dword ptr [esi + 0x1484]
        mov ecx, dword ptr [ecx + 0xe0]
        mov edx, dword ptr [ecx + 0x1da0]
        mov dword ptr [esp + 0x1c], edx
        fild qword ptr [esp + 0x1c]
        fsubr dword ptr ds:[0x55c934]
        fmul dword ptr ds:[0x55c308]
        fadd dword ptr ds:[0x55c550]
        fst dword ptr [esi + 0x1480]
        fcomp dword ptr ds:[0x55c550]
        fnstsw ax
        test ah, 0x1
        jz L_4f80ba
        mov dword ptr [esi + 0x1480], 0x42700000
    L_4f80ba:
        fld dword ptr ds:[0x55c934]
        fsub dword ptr [esi + 0x1480]
        mov edi, 0x1
        push ebx
        mov dword ptr [esi + 0x148c], edi
        mov eax, dword ptr [esi + 0x10]
        push eax
        mov dword ptr [esi + 0x1490], ebx
        fstp dword ptr [esi + 0x1488]
        mov dword ptr [esi + 0x1494], ebx
        mov dword ptr [esi + 0x149c], edi
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov al, byte ptr [esi + 0x149c]
        add esp, 0x8
        test al, 0x1
        jz L_4f8107
        mov ecx, dword ptr [esi + 0xc]
        push ebx
        push ecx
        jmp L_4f810c
    L_4f8107:
        mov edx, dword ptr [esi + 0xc]
        push edi
        push edx
    L_4f810c:
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x40]
        mov dword ptr [esi + 0x4c], 0x3e400000
        mov dword ptr [esi + 0x50], 0x3e880000
        mov dword ptr [esi + 0x54], 0x3f500000
        mov dword ptr [esi + 0x58], 0x3f3c0000
        mov ecx, dword ptr [eax + 0xe0]
        add esp, 0x8
        mov dword ptr [esp + 0x20], ebx
        mov edx, dword ptr [ecx + 0x1d9c]
        dec edx
        mov dword ptr [esp + 0x1c], edx
        fild qword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x20], ebx
        fmul dword ptr ds:[0x55c308]
        fsub dword ptr ds:[0x55c66c]
        fmul dword ptr [ecx + 0x1da8]
        fstp dword ptr [esi + 0x5c]
        mov ecx, dword ptr [eax + 0xe0]
        mov edx, dword ptr [ecx + 0x1da0]
        dec edx
        mov dword ptr [esp + 0x1c], edx
        fild qword ptr [esp + 0x1c]
        fmul dword ptr ds:[0x55c308]
        fsub dword ptr ds:[0x55c550]
        fmul dword ptr [ecx + 0x1da8]
        fstp dword ptr [esi + 0x60]
        mov ecx, dword ptr [eax + 0xe0]
        fld dword ptr [ecx + 0x1da8]
        fmul dword ptr ds:[0x55c688]
        fadd dword ptr [esi + 0x5c]
        fstp dword ptr [esi + 0x64]
        mov edx, dword ptr [eax + 0xe0]
        fld dword ptr [edx + 0x1da8]
        fmul dword ptr ds:[0x55c51c]
        fadd dword ptr [esi + 0x60]
        fstp dword ptr [esi + 0x68]
        call dword ptr [send_11b_49adc0]
        mov ecx, dword ptr [esi + 0x149c]
        mov eax, dword ptr [eax + 0x8]
        or ch, 0x8
        push edi
        mov dword ptr [esi + 0x149c], ecx
        mov ecx, dword ptr [esp + 0x13c]
        push ebx
        push edi
        push ecx
        mov dword ptr [esi + 0x1468], eax
        mov dword ptr [esi + 0x14a4], ebx
        mov dword ptr [esi + 0x14a8], ebx
        mov dword ptr [esi + 0x14bc], 0xff289cff
        mov dword ptr [esi + 0x14a0], 0xf
        mov dword ptr [esi + 0x14c0], 0x3e800000
        call dword ptr [timer_add_537610]
        mov ebp, dword ptr [esp + 0x148]
        add esp, 0x10
        mov dword ptr [esi + 0x1498], eax
        jmp L_4f91aa
    L_4f822b:
        mov ecx, dword ptr [esi + 0x149c]
        lea edx, dword ptr [esi + 0x34]
        and ch, 0xf7
        push edx
        mov dword ptr [esi + 0x149c], ecx
        call dword ptr [list_free_all]
        mov eax, dword ptr [esi + 0xc]
        xor ebx, ebx
        push ebx
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x10]
        push ebx
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x14
        cmp eax, ebx
        jz L_4f826f
        push eax
        call dword ptr [object_with_children_free_539ca0]
        add esp, 0x4
        mov dword ptr [esi + 0x14], ebx
    L_4f826f:
        mov eax, dword ptr [esi + 0x1498]
        cmp eax, ebx
        jz L_4f8288
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x1498], ebx
    L_4f8288:
        mov edx, dword ptr [esi + 0x8]
        push edx
        call dword ptr [names_lists_free_403730]
        mov eax, dword ptr [esi + 0x4]
        push eax
        call dword ptr [node_delete_535cc0]
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [view_node_destroy_535f00]
        add esp, 0xc
        jmp L_4f91aa
    L_4f82aa:
        test dword ptr [esi + 0x149c], 0x20000
        jz L_4f82c0
        mov dword ptr [esp + 0x10], 0x0
        jmp L_4f82c9
    L_4f82c0:
        call dword ptr [frame_seconds_get]
        fstp dword ptr [esp + 0x10]
    L_4f82c9:
        mov eax, dword ptr [esi + 0x149c]
        xor ebx, ebx
        test eax, 0x40000
        jnz L_4f839a
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        cmp eax, 0x1
        mov eax, dword ptr [esi + 0x149c]
        jnz L_4f8387
        test ah, 0x40
        jnz L_4f839a
        or ah, 0x40
        test al, 0x2
        mov dword ptr [esi + 0x149c], eax
        jz L_4f8339
        and al, 0xfd
        mov dword ptr [esi + 0x149c], eax
        mov eax, dword ptr [esi + 0x1490]
        cmp eax, ebp
        jz L_4f832a
        push eax
        call dword ptr [send_15_479fc0]
        add esp, 0x4
    L_4f832a:
        mov edx, dword ptr [esi + 0x1494]
        push edx
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x4
    L_4f8339:
        cmp dword ptr [esi + 0x148c], ebx
        jz L_4f835e
        test byte ptr [esi + 0x149c], 0x1
        jz L_4f8352
        mov dword ptr [esi + 0x14c8], ebx
        jmp L_4f8368
    L_4f8352:
        mov dword ptr [esi + 0x14c8], 0x1
        jmp L_4f8368
    L_4f835e:
        mov dword ptr [esi + 0x14c8], 0x3
    L_4f8368:
        mov dword ptr [esi + 0x148c], ebx
        mov eax, dword ptr [esi + 0xc]
        push ebx
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x10]
        push ebx
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        jmp L_4f839a
    L_4f8387:
        test ah, 0x40
        jz L_4f839a
        and ah, 0xbf
        mov dword ptr [esi + 0x149c], eax
        call dword ptr [send_b13_via_5b7efc_4f7890]
    L_4f839a:
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x14c0]
        fst dword ptr [esi + 0x14c0]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4f83c1
        mov dword ptr [esi + 0x14c0], 0x3e800000
    L_4f83c1:
        mov ecx, dword ptr [esi + 0x149c]
        test ch, 0x10
        jz L_4f8402
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x14c4]
        fst dword ptr [esi + 0x14c4]
        fcomp dword ptr ds:[0x55c418]
        fnstsw ax
        test ah, 0x41
        jnz L_4f8402
        test ch, 0x20
        mov dword ptr [esi + 0x14c4], ebx
        jz L_4f83f9
        and ch, 0xdf
        jmp L_4f83fc
    L_4f83f9:
        or ch, 0x20
    L_4f83fc:
        mov dword ptr [esi + 0x149c], ecx
    L_4f8402:
        mov ecx, dword ptr [esi + 0x149c]
        test cl, 0x80
        jz L_4f84a9
        fld dword ptr [esi + 0x14b8]
        fcomp dword ptr [esi + 0x14b4]
        test cl, 0x40
        fnstsw ax
        jz L_4f845c
        test ah, 0x41
        jnz L_4f843b
        fld dword ptr [esi + 0x14b8]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [esi + 0x14b8]
        jmp L_4f84a9
    L_4f843b:
        mov eax, dword ptr [esi + 0x14ac]
        mov edx, dword ptr [esi + 0x14b4]
        and cl, 0x7f
        cmp eax, ebx
        mov dword ptr [esi + 0x14b8], edx
        mov dword ptr [esi + 0x149c], ecx
        jz L_4f8494
        jmp L_4f8492
    L_4f845c:
        test ah, 0x1
        jz L_4f8473
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x14b8]
        fstp dword ptr [esi + 0x14b8]
        jmp L_4f84a9
    L_4f8473:
        mov eax, dword ptr [esi + 0x14b4]
        and cl, 0x7f
        mov dword ptr [esi + 0x14b8], eax
        mov eax, dword ptr [esi + 0x14ac]
        cmp eax, ebx
        mov dword ptr [esi + 0x149c], ecx
        jz L_4f8494
    L_4f8492:
        call eax
    L_4f8494:
        push ebx
        push ebx
        push 0x929
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4f84a9:
        mov eax, dword ptr [esi + 0x149c]
        test al, 0x1
        jnz L_4f91aa
        test al, 0x2
        jz L_4f84c2
        lea ecx, dword ptr [esi + 0x44]
        push ebx
        push ecx
        jmp L_4f8507
    L_4f84c2:
        call dword ptr [global_5b7f18_get]
        test eax, eax
        jz L_4f8505
        lea edi, dword ptr [esi + 0x44]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esi + 0x40]
        fld dword ptr [eax + 0x18]
        mov ecx, dword ptr [edx + 0xe0]
        fmul dword ptr [ecx + 0x1dac]
        fstp dword ptr [edi]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esi + 0x40]
        push ebx
        fld dword ptr [eax + 0x1c]
        mov ecx, dword ptr [edx + 0xe0]
        push edi
        fmul dword ptr [ecx + 0x1dac]
        fstp dword ptr [esi + 0x48]
        jmp L_4f8507
    L_4f8505:
        push ebx
        push ebx
    L_4f8507:
        push 0xb1b
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x6c], ebx
        push esi
        call dword ptr [slots_points_add_clipped_4f7b80]
        push esi
        call dword ptr [list_points_add_clipped_4f7c10]
        add esp, 0x8
        push esi
        push 0x4f7aa0
        push 0x12b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4f91aa
    L_4f8545:
        call dword ptr [global_5b7ed0_get]
        mov ebx, dword ptr [esp + 0x148]
        mov edx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [ebx]
        mov edi, dword ptr [edx + 0x8]
        cmp eax, 0x2
        jnz L_4f8596
        push 0x44
        push ebx
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_4f857a
        push 0x5871cc
        call dword ptr [bt_log]
        add esp, 0x4
    L_4f857a:
        push 0x44
        push ebx
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        test eax, eax
        jz L_4f8596
        push 0x5871b4
        call dword ptr [bt_log]
        add esp, 0x4
    L_4f8596:
        cmp dword ptr [ebx], 0x1
        jnz L_4f91aa
        xor ebx, ebx
        push ebx
        call dword ptr [input_device_at]
        add esp, 0x4
        cmp eax, ebx
        jz L_4f8600
        fild dword ptr [eax + 0x294]
        fsubr dword ptr [esi + 0x44]
        fstp dword ptr [esi + 0x44]
        fild dword ptr [eax + 0x298]
        fadd dword ptr [esi + 0x48]
        fstp dword ptr [esi + 0x48]
        test byte ptr [eax + 0x284], 0x1
        jz L_4f8600
        mov edx, dword ptr [esi + 0x149c]
        mov eax, dword ptr [esi + 0x1490]
        and edx, 0xfffffffd
        cmp eax, ebp
        mov dword ptr [esi + 0x149c], edx
        jz L_4f85f1
        push eax
        call dword ptr [send_15_479fc0]
        add esp, 0x4
    L_4f85f1:
        mov eax, dword ptr [esi + 0x1494]
        push eax
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x4
    L_4f8600:
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x18], ebx
        mov edx, dword ptr [ecx + 0x28c]
        mov dword ptr [esp + 0x14], edx
        fild qword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], ebx
        fsub dword ptr ds:[0x587000]
        fstp dword ptr [esi + 0x14a4]
        mov eax, dword ptr [edi + 0x8]
        mov ecx, dword ptr [eax + 0x290]
        mov dword ptr [esp + 0x14], ecx
        fild qword ptr [esp + 0x14]
        fsub dword ptr ds:[0x587004]
        fstp dword ptr [esi + 0x14a8]
        jmp L_4f91aa
    L_4f8647:
        mov edx, dword ptr [esp + 0x144]
        mov eax, dword ptr [edx + 0x10]
        cmp eax, 0x4
        ja L_4f91aa
        cmp eax, 0
        je L_4f86f5
        cmp eax, 1
        je L_4f8661
        cmp eax, 2
        je L_4f8762
        cmp eax, 3
        je L_4f86ab
        cmp eax, 4
        je L_4f8799
        int 3  // Sprungtabelle 0x4f9208 (5 Einträge), eax vorher geprüft
    L_4f8661:
        push 0x58719c
        call dword ptr [bt_log]
        xor ebx, ebx
        push ebx
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x149c]
        add esp, 0xc
        test al, 0x1
        jnz L_4f91aa
    L_4f8686:
        or al, 0x1
        push ebx
        mov dword ptr [esi + 0x149c], eax
        mov eax, dword ptr [esi + 0xc]
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x10]
        push 0x1
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        jmp L_4f91aa
    L_4f86ab:
        push 0x587184
        call dword ptr [bt_log]
        xor ebx, ebx
        push ebx
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x149c]
        add esp, 0xc
        test al, 0x1
        jz L_4f91aa
        mov edx, dword ptr [esi + 0x10]
        and al, 0xfe
        push ebx
        push edx
        mov dword ptr [esi + 0x149c], eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0xc]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        jmp L_4f91aa
    L_4f86f5:
        call dword ptr [global_5b7ed0_get]
        mov ecx, dword ptr [eax + 0x2c]
        push 0x587170
        mov edi, dword ptr [ecx + 0x8]
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x149c]
        add esp, 0x4
        test al, 0x2
        jnz L_4f871f
        or al, 0x2
        mov dword ptr [esi + 0x149c], eax
    L_4f871f:
        mov eax, dword ptr [edi + 0x50]
        cmp eax, 0x4
        jz L_4f8730
        cmp eax, 0x5
        jz L_4f8730
        push 0x1
        jmp L_4f8732
    L_4f8730:
        push 0x2
    L_4f8732:
        call dword ptr [input_dispatch_14_479fe0]
        mov dword ptr [esi + 0x1494], eax
        mov eax, dword ptr [esi + 0x1490]
        add esp, 0x4
        cmp eax, ebp
        jz L_4f91aa
        push ebp
        call dword ptr [send_15_479fc0]
        add esp, 0x4
        mov dword ptr [esi + 0x1490], eax
        jmp L_4f91aa
    L_4f8762:
        push 0x587150
    L_4f8767:
        call dword ptr [bt_log]
        xor ebx, ebx
        push ebx
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0xc
        call dword ptr [send_b14_via_5b7efc_4f7870]
        push ebx
        push 0x1
        push 0xb13
        call dword ptr [global_5b7f00_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4f91aa
    L_4f8799:
        push 0x587134
        jmp L_4f8767
    L_4f87a0:
        sub eax, 0x821
        jz L_4f881a
        sub eax, 0x2
        jz L_4f87e0
        sub eax, 0xb
        jnz L_4f91aa
        mov edx, dword ptr [esp + 0x144]
        mov eax, dword ptr [edx + 0x10]
        test eax, eax
        jz L_4f91aa
        push eax
        push 0x1f9
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_4f91aa
    L_4f87e0:
        mov eax, dword ptr [esp + 0x144]
        mov ecx, dword ptr [eax + 0x10]
        test ecx, ecx
        jnz L_4f91aa
        push 0x58711c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x149c]
        add esp, 0x4
        test al, 0x2
        jz L_4f91aa
        and al, 0xfd
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f881a:
        mov ecx, dword ptr [esp + 0x144]
        mov eax, dword ptr [ecx + 0x10]
        test eax, eax
        jnz L_4f91aa
        push 0x587104
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4f91aa
    L_4f883e:
        mov eax, dword ptr [esp + 0x144]
        dec eax
        jnz L_4f91aa
        mov dword ptr [esi + 0x14cc], 0x1
        jmp L_4f91aa
    L_4f885b:
        add eax, 0xfffff4ed
        cmp eax, 0x7
        ja L_4f91aa
        cmp eax, 0
        je L_4f8870
        cmp eax, 1
        je L_4f8953
        cmp eax, 2
        je L_4f89dd
        cmp eax, 3
        je L_4f8a28
        cmp eax, 4
        je L_4f8a9d
        cmp eax, 5
        je L_4f8aae
        cmp eax, 6
        je L_4f8af8
        cmp eax, 7
        je L_4f8b42
        int 3  // Sprungtabelle 0x4f921c (8 Einträge), eax vorher geprüft
    L_4f8870:
        test dword ptr [esi + 0x149c], 0x40000
        jnz L_4f91aa
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        test eax, eax
        jnz L_4f91aa
        mov eax, dword ptr [esi + 0x14c8]
        xor ebx, ebx
        sub eax, ebx
        jz L_4f8914
        dec eax
        jz L_4f88e9
        sub eax, 0x2
        jz L_4f88d4
        mov edx, dword ptr [esi + 0x149c]
        mov edi, 0x1
        or edx, edi
        mov dword ptr [esi + 0x148c], edi
        mov dword ptr [esi + 0x149c], edx
        mov edx, dword ptr [esi + 0xc]
        push ebx
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x10]
        push edi
        push eax
        jmp L_4f893c
    L_4f88d4:
        mov dword ptr [esi + 0x148c], ebx
        mov dword ptr [esi + 0x14c8], 0x4
        jmp L_4f91aa
    L_4f88e9:
        mov ecx, dword ptr [esi + 0x149c]
        mov dword ptr [esi + 0x148c], 0x1
        and ecx, 0xfffffffe
        push ebx
        mov dword ptr [esi + 0x149c], ecx
        mov ecx, dword ptr [esi + 0x10]
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        jmp L_4f893c
    L_4f8914:
        mov eax, dword ptr [esi + 0x149c]
        mov edi, 0x1
        or eax, edi
        mov dword ptr [esi + 0x148c], edi
        mov dword ptr [esi + 0x149c], eax
        mov eax, dword ptr [esi + 0xc]
        push ebx
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x10]
        push edi
        push ecx
    L_4f893c:
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        mov dword ptr [esi + 0x14c8], 0x4
        jmp L_4f91aa
    L_4f8953:
        mov eax, dword ptr [esi + 0x149c]
        xor ebx, ebx
        test eax, 0x40000
        jz L_4f896e
        cmp dword ptr [esi + 0x148c], ebx
        jz L_4f91aa
    L_4f896e:
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        test eax, eax
        jz L_4f898c
        cmp dword ptr [esi + 0x148c], ebx
        jz L_4f91aa
    L_4f898c:
        cmp dword ptr [esi + 0x148c], ebx
        jz L_4f89b1
        test byte ptr [esi + 0x149c], 0x1
        jz L_4f89a5
        mov dword ptr [esi + 0x14c8], ebx
        jmp L_4f89bb
    L_4f89a5:
        mov dword ptr [esi + 0x14c8], 0x1
        jmp L_4f89bb
    L_4f89b1:
        mov dword ptr [esi + 0x14c8], 0x3
    L_4f89bb:
        mov dword ptr [esi + 0x148c], ebx
        mov edx, dword ptr [esi + 0xc]
        push ebx
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x10]
        push ebx
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        jmp L_4f91aa
    L_4f89dd:
        test dword ptr [esi + 0x149c], 0x40000
        jnz L_4f91aa
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        test eax, eax
        jnz L_4f91aa
        mov eax, dword ptr [esi + 0x148c]
        xor ebx, ebx
        cmp eax, ebx
        push ebx
        push ebx
        jz L_4f8eb5
        push 0xb14
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4f91aa
    L_4f8a28:
        test dword ptr [esi + 0x149c], 0x40000
        jnz L_4f91aa
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        test eax, eax
        jnz L_4f91aa
        mov eax, dword ptr [esi + 0x148c]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_4f8a6a
        push ebx
        push ebx
        push 0xb13
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4f8a6a:
        mov eax, dword ptr [esi + 0x149c]
        test al, 0x1
        jz L_4f8686
        mov ecx, dword ptr [esi + 0x10]
        and al, 0xfe
        push ebx
        push ecx
        mov dword ptr [esi + 0x149c], eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        jmp L_4f91aa
    L_4f8a9d:
        mov eax, dword ptr [esi + 0x148c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8aae:
        mov ecx, dword ptr [esi + 0x148c]
        mov eax, dword ptr [esi + 0x8]
        test ecx, ecx
        jnz L_4f8ac8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8ac8:
        test byte ptr [esi + 0x149c], 0x1
        jz L_4f8ae5
        mov edx, dword ptr [eax + 0xc]
        mov eax, dword ptr [edx + 0x4]
        mov eax, dword ptr [eax + 0x50]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8ae5:
        mov eax, dword ptr [eax + 0xc]
        mov eax, dword ptr [eax]
        mov eax, dword ptr [eax + 0x50]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8af8:
        mov ecx, dword ptr [esi + 0x148c]
        mov eax, dword ptr [esi + 0x8]
        test ecx, ecx
        jnz L_4f8b12
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8b12:
        test byte ptr [esi + 0x149c], 0x1
        jz L_4f8b2f
        mov ecx, dword ptr [eax + 0xc]
        mov eax, dword ptr [ecx + 0x4]
        mov eax, dword ptr [eax + 0x4c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8b2f:
        mov edx, dword ptr [eax + 0xc]
        mov eax, dword ptr [edx]
        mov eax, dword ptr [eax + 0x4c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8b42:
        mov eax, dword ptr [esp + 0x144]
        test eax, eax
        jz L_4f91aa
        fld dword ptr [eax + 0x20]
        fcomp dword ptr [esi + 0x5c]
        fnstsw ax
        test ah, 0x1
        jnz L_4f91aa
        mov edx, dword ptr [esp + 0x144]
        fld dword ptr [edx + 0x20]
        fcomp dword ptr [esi + 0x64]
        fnstsw ax
        test ah, 0x41
        jz L_4f91aa
        mov eax, edx
        fld dword ptr [eax + 0x24]
        fcomp dword ptr [esi + 0x60]
        fnstsw ax
        test ah, 0x1
        jnz L_4f91aa
        fld dword ptr [edx + 0x24]
        fcomp dword ptr [esi + 0x68]
        fnstsw ax
        test ah, 0x41
        jz L_4f91aa
        mov eax, dword ptr [esi + 0x6c]
        cmp eax, 0xfa
        jge L_4f91aa
        lea eax, dword ptr [eax + eax*4 + 0x1e]
        mov dword ptr [esi + eax*4], ecx
        mov ecx, edx
        mov edx, dword ptr [esi + 0x40]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [esi + 0x5c]
        mov eax, dword ptr [edx + 0xe0]
        fmul dword ptr [eax + 0x1dac]
        mov eax, dword ptr [esi + 0x6c]
        lea edx, dword ptr [eax + eax*4]
        fstp dword ptr [esi + edx*4 + 0x70]
        fld dword ptr [esi + 0x68]
        mov eax, dword ptr [esi + 0x40]
        fsub dword ptr [ecx + 0x24]
        mov ecx, dword ptr [eax + 0xe0]
        mov eax, dword ptr [esi + 0x6c]
        fmul dword ptr [ecx + 0x1dac]
        lea edx, dword ptr [eax + eax*4]
        fstp dword ptr [esi + edx*4 + 0x74]
        mov eax, dword ptr [esi + 0x6c]
        fld dword ptr ds:[0x587000]
        fsub dword ptr ds:[0x55c30c]
        lea eax, dword ptr [eax + eax*4]
        lea eax, dword ptr [esi + eax*4 + 0x70]
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        mov eax, dword ptr [esi + 0x6c]
        fld dword ptr ds:[0x587004]
        fsub dword ptr ds:[0x55c30c]
        lea ecx, dword ptr [eax + eax*4]
        lea eax, dword ptr [esi + ecx*4 + 0x74]
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        inc dword ptr [esi + 0x6c]
        jmp L_4f91aa
    L_4f8c2f:
        call dword ptr [global_5b7ed0_get]
        mov edx, dword ptr [esi + 0x40]
        mov eax, dword ptr [esp + 0x144]
        xor ebx, ebx
        mov ecx, dword ptr [edx + 0xe0]
        cmp eax, ebx
        fld dword ptr [ecx + 0x1da8]
        jz L_4f8ddd
        mov edi, dword ptr [ecx + 0x1d9c]
        mov dword ptr [esp + 0x18], ebx
        fld dword ptr [eax]
        fadd dword ptr ds:[0x55c69c]
        dec edi
        mov ecx, dword ptr [ecx + 0x1da0]
        mov dword ptr [esp + 0x14], edi
        dec ecx
        fild qword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], ecx
        mov dword ptr [esp + 0x18], ebx
        mov ecx, dword ptr [eax]
        fmul dword ptr ds:[0x55c308]
        fsubp st(1), st
        fstp dword ptr [esp + 0x10]
        fild qword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr ds:[0x55c69c]
        fsub dword ptr [eax + 0x4]
        mov dword ptr [esi + 0x44], ecx
        mov eax, dword ptr [eax + 0x4]
        faddp st(1), st
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [esi + 0x1484]
        mov dword ptr [esi + 0x48], eax
        fnstsw ax
        test ah, 0x41
        jnz L_4f8cc5
        mov ecx, dword ptr [esi + 0x1484]
        mov dword ptr [esp + 0x10], ecx
    L_4f8cc5:
        fcom dword ptr [esi + 0x1488]
        fnstsw ax
        test ah, 0x41
        jnz L_4f8cda
        fstp st
        fld dword ptr [esi + 0x1488]
    L_4f8cda:
        fld dword ptr [esp + 0x10]
        fcomp dword ptr [esi + 0x147c]
        fnstsw ax
        test ah, 0x1
        jz L_4f8cf5
        mov eax, dword ptr [esi + 0x147c]
        mov dword ptr [esp + 0x10], eax
    L_4f8cf5:
        fcom dword ptr [esi + 0x1480]
        fnstsw ax
        test ah, 0x1
        jz L_4f8d0a
        fstp st
        fld dword ptr [esi + 0x1480]
    L_4f8d0a:
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x55c66c]
        mov dword ptr [esp + 0x18], ebx
        fmul dword ptr ds:[0x55c61c]
        fstp dword ptr [esi + 0x4c]
        fld st
        fsub dword ptr ds:[0x55c550]
        fmul dword ptr ds:[0x55c61c]
        fstp dword ptr [esi + 0x50]
        fld dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c66c]
        fmul dword ptr ds:[0x55c61c]
        fstp dword ptr [esi + 0x54]
        fld st
        fadd dword ptr ds:[0x55c550]
        fmul dword ptr ds:[0x55c61c]
        fstp dword ptr [esi + 0x58]
        mov edx, dword ptr [edx + 0xe0]
        mov ecx, dword ptr [edx + 0x1d9c]
        mov edx, dword ptr [edx + 0x1da0]
        dec ecx
        dec edx
        mov dword ptr [esp + 0x14], ecx
        fild qword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], ebx
        fmul dword ptr ds:[0x55c308]
        fadd dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x55c69c]
        fstp dword ptr [esp + 0x10]
        fild qword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c308]
        fsubrp st(1), st
        fadd dword ptr ds:[0x55c69c]
        fld dword ptr [esp + 0x10]
        fsub dword ptr ds:[0x55c66c]
        fmul st, st(2)
        fstp dword ptr [esi + 0x5c]
        fld st
        fsub dword ptr ds:[0x55c550]
        fmul st, st(2)
        fstp dword ptr [esi + 0x60]
        fld dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c66c]
        fmul st, st(2)
        fstp dword ptr [esi + 0x64]
        fadd dword ptr ds:[0x55c550]
        fmul st, st(1)
        fstp dword ptr [esi + 0x68]
        fstp st
        jmp L_4f91aa
    L_4f8ddd:
        mov dword ptr [esi + 0x4c], 0x3e400000
        mov dword ptr [esi + 0x50], 0x3e880000
        mov dword ptr [esi + 0x54], 0x3f500000
        mov dword ptr [esi + 0x58], 0x3f3c0000
        mov eax, dword ptr [edx + 0xe0]
        mov dword ptr [esp + 0x18], ebx
        mov ecx, dword ptr [eax + 0x1d9c]
        dec ecx
        mov dword ptr [esp + 0x14], ecx
        fild qword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], ebx
        fmul dword ptr ds:[0x55c308]
        fsub dword ptr ds:[0x55c66c]
        fmul st, st(1)
        fstp dword ptr [esi + 0x5c]
        mov edx, dword ptr [edx + 0xe0]
        mov eax, dword ptr [edx + 0x1da0]
        dec eax
        mov dword ptr [esp + 0x14], eax
        fild qword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c308]
        fsub dword ptr ds:[0x55c550]
        fmul st, st(1)
        fstp dword ptr [esi + 0x60]
        fld st
        fmul dword ptr ds:[0x55c688]
        fadd dword ptr [esi + 0x5c]
        fstp dword ptr [esi + 0x64]
        fmul dword ptr ds:[0x55c51c]
        fadd dword ptr [esi + 0x60]
        fstp dword ptr [esi + 0x68]
        jmp L_4f91aa
    L_4f8e6c:
        add eax, 0xfffff4e4
        cmp eax, 0x10
        ja L_4f91aa
        cmp eax, 0
        je L_4f8ec8
        cmp eax, 1
        je L_4f9069
        cmp eax, 2
        je L_4f9136
        cmp eax, 3
        je L_4f907c
        cmp eax, 4
        je L_4f909e
        cmp eax, 5
        je L_4f90b0
        cmp eax, 6
        je L_4f90c6
        cmp eax, 7
        je L_4f90f1
        cmp eax, 8
        je L_4f9105
        cmp eax, 9
        je L_4f9119
        cmp eax, 10
        je L_4f9146
        cmp eax, 11
        je L_4f9155
        cmp eax, 12
        je L_4f8fb7
        cmp eax, 13
        je L_4f8fe4
        cmp eax, 14
        je L_4f8e81
        cmp eax, 15
        je L_4f8ffd
        cmp eax, 16
        je L_4f902e
        int 3  // Sprungtabelle 0x4f923c (17 Einträge), eax vorher geprüft
    L_4f8e81:
        mov eax, dword ptr [esp + 0x144]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4f8ead
        push ebx
        push ebx
        push 0xb13
        push ebp
        mov dword ptr [esi + 0x14c8], 0x1
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4f91aa
    L_4f8ead:
        push ebx
        mov dword ptr [esi + 0x14c8], ebx
        push ebx
    L_4f8eb5:
        push 0xb13
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4f91aa
    L_4f8ec8:
        mov ecx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0xc]
        push 0x0
        push eax
        mov edx, dword ptr [ecx + 0xc]
        mov edi, dword ptr [edx]
        call dword ptr [list_find_obj_by_10_405530]
        mov ebx, eax
        mov ecx, dword ptr [ebx + 0x20]
        neg ecx
        mov dword ptr [esp + 0x24], ecx
        fild dword ptr [esp + 0x24]
        fstp dword ptr ds:[0x587008]
        mov edx, dword ptr [ebx + 0x24]
        neg edx
        mov dword ptr [esp + 0x24], edx
        fild dword ptr [esp + 0x24]
        fstp dword ptr ds:[0x58700c]
        call dword ptr [sub_402450]
        fild dword ptr [edi + 0x4c]
        fsubr dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x587008]
        fstp dword ptr ds:[0x587000]
        fld dword ptr ds:[0x58700c]
        fchs
        fstp dword ptr ds:[0x587004]
        call dword ptr [sub_402450]
        fild dword ptr [edi + 0x50]
        add esp, 0x4
        fsubr dword ptr [eax + 0x14]
        fstp dword ptr [esp]
        call dword ptr [sub_402450]
        fild dword ptr [edi + 0x4c]
        push ecx
        fsubr dword ptr [eax + 0x10]
        mov eax, dword ptr [esi + 0xc]
        fstp dword ptr [esp]
        push eax
        call dword ptr [rect_update_all_405600]
        call dword ptr [sub_402450]
        fild dword ptr [edi + 0x50]
        add esp, 0x8
        fsubr dword ptr [eax + 0x14]
        fstp dword ptr [esp]
        call dword ptr [sub_402450]
        fild dword ptr [edi + 0x4c]
        push ecx
        mov ecx, dword ptr [esi + 0x10]
        fsubr dword ptr [eax + 0x10]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [rect_update_all_405600]
        mov edx, dword ptr ds:[0x587000]
        add esp, 0xc
        mov dword ptr [esi + 0x146c], edx
        fild dword ptr [ebx + 0x28]
        fadd dword ptr ds:[0x587000]
        fstp dword ptr [esi + 0x1474]
        mov eax, dword ptr ds:[0x587004]
        mov dword ptr [esi + 0x1470], eax
        fild dword ptr [ebx + 0x2c]
        fadd dword ptr ds:[0x587004]
        fstp dword ptr [esi + 0x1478]
        jmp L_4f91aa
    L_4f8fb7:
        mov eax, dword ptr [esp + 0x144]
        test eax, eax
        mov eax, dword ptr [esi + 0x149c]
        jz L_4f8fd6
        or ah, 0x10
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f8fd6:
        and ah, 0xcf
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f8fe4:
        mov eax, dword ptr [esi + 0x149c]
        and eax, 0xff
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f8ffd:
        mov eax, dword ptr [esp + 0x144]
        test eax, eax
        mov eax, dword ptr [esi + 0x149c]
        jz L_4f901e
        or eax, 0x20000
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f901e:
        and eax, 0xfffdffff
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f902e:
        mov eax, dword ptr [esp + 0x144]
        test eax, eax
        mov eax, dword ptr [esi + 0x149c]
        jz L_4f9054
        or eax, 0x40000
        mov dword ptr [esi + 0x149c], eax
        call dword ptr [send_b14_via_5b7efc_4f7870]
        jmp L_4f91aa
    L_4f9054:
        and eax, 0xfffbffff
        mov dword ptr [esi + 0x149c], eax
        call dword ptr [send_b13_via_5b7efc_4f7890]
        jmp L_4f91aa
    L_4f9069:
        mov eax, dword ptr [esi + 0x149c]
        or al, 0x80
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f907c:
        mov ecx, dword ptr [esp + 0x144]
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x14], ecx
        fild qword ptr [esp + 0x14]
        fstp dword ptr [esi + 0x14b4]
        jmp L_4f91aa
    L_4f909e:
        mov edx, dword ptr [esp + 0x144]
        mov dword ptr [esi + 0x14ac], edx
        jmp L_4f91aa
    L_4f90b0:
        fld dword ptr [esi + 0x14b8]
        call dword ptr [__ftol]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    L_4f90c6:
        mov eax, dword ptr [esp + 0x144]
        test eax, eax
        mov eax, dword ptr [esi + 0x149c]
        jz L_4f90e4
        or al, 0x40
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f90e4:
        and al, 0xbf
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f90f1:
        mov eax, dword ptr [esi + 0x149c]
        or ah, 0x1
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f9105:
        mov eax, dword ptr [esi + 0x149c]
        and ah, 0xfe
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f9119:
        mov eax, dword ptr [esp + 0x144]
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x14], eax
        fild qword ptr [esp + 0x14]
        fstp dword ptr [esi + 0x14b8]
    L_4f9136:
        mov eax, dword ptr [esi + 0x149c]
        and al, 0x7f
        mov dword ptr [esi + 0x149c], eax
        jmp L_4f91aa
    L_4f9146:
        mov ecx, dword ptr [esp + 0x144]
        mov dword ptr [esi + 0x14bc], ecx
        jmp L_4f91aa
    L_4f9155:
        xor ebx, ebx
        cmp ecx, ebx
        jz L_4f9172
        mov edx, dword ptr [esp + 0x144]
        mov eax, dword ptr [esi + 0x14a0]
        or eax, edx
        mov dword ptr [esi + 0x14a0], eax
        jmp L_4f9189
    L_4f9172:
        mov eax, dword ptr [esp + 0x144]
        mov ecx, dword ptr [esi + 0x14a0]
        not eax
        and ecx, eax
        mov dword ptr [esi + 0x14a0], ecx
    L_4f9189:
        test byte ptr [esp + 0x144], 0x4
        jz L_4f91aa
        test byte ptr [esi + 0x14a0], 0x4
        jz L_4f91a0
        push 0x1
        jmp L_4f91a1
    L_4f91a0:
        push ebx
    L_4f91a1:
        push esi
        call dword ptr [tacmap_load_4f9280]
        add esp, 0x8
    L_4f91aa:
        mov edx, dword ptr [esp + 0x140]
        mov eax, dword ptr [esp + 0x144]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x154]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x148]
        push eax
        push ebp
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x124
        ret
    }
}
RE_HOOK(0x4f7c90, entry_c6_message_4f7c90, "81 ec 24 01 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle laut work/x_inventory.txt eine andere Rückruffunktion).
// Ruft u. a. global_5b7efc_get, global_5b7e90_field_94_4f0290, send_122_49ab00, send_cmd_35fff_4cdac0; Texte
// "%02d:%02d". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4f9350
__declspec(naked) int __cdecl fn_4f9350() {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [global_5b7efc_get]
        mov esi, eax
        mov dword ptr [esp + 0x14], esi
        call dword ptr [global_5b7e90_field_94_4f0290]
        xor ebp, ebp
        test esi, esi
        jz L_4f976b
        mov eax, dword ptr [esi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, 0x1
        mov ecx, dword ptr [esi + 0x14cc]
        mov edi, dword ptr [esi + 0x8]
        cmp ecx, eax
        jz L_4f9770
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x30]
        mov ebx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push ebx
        call dword ptr [send_cmd_35fff_4cdac0]
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x10
        cmp eax, 0x1
        jz L_4f976b
        mov eax, dword ptr [esi + 0x149c]
        test eax, 0x40000
        jnz L_4f976b
        mov ecx, dword ptr [esi + 0x148c]
        test ecx, ecx
        jz L_4f976b
        fld dword ptr ds:[0x587008]
        fadd dword ptr ds:[0x587000]
        test al, 0x1
        fstp dword ptr [esp + 0x30]
        fld dword ptr ds:[0x58700c]
        fadd dword ptr ds:[0x587004]
        fstp dword ptr [esp + 0x34]
        jnz L_4f9677
        mov eax, dword ptr [edi + 0xc]
        mov ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x30]
        push 0x40000000
        mov edi, dword ptr [eax]
        push ecx
        push edx
        push edi
        push ebx
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [edi + 0x54]
        mov ecx, dword ptr [esi + 0xc]
        push eax
        push ecx
        push ebx
        call dword ptr [input_dispatch_833_all_4054b0]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0x20
        test eax, eax
        jz L_4f945b
        mov edx, dword ptr ds:[0x587004]
        mov eax, dword ptr ds:[0x587000]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x3fb33333
        push edx
        mov edx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        push ebx
        push edx
        call dword ptr [quad_draw_textured_4f9780]
        add esp, 0x18
    L_4f945b:
        fld dword ptr [esi + 0x14c0]
        fmul dword ptr ds:[0x55c3b0]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x14], eax
        mov ebx, dword ptr [esi + 0x13f8]
        fild dword ptr [esp + 0x14]
        cmp ebx, dword ptr [esi + 0x6c]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [esp + 0x14]
        jge L_4f9502
        lea eax, dword ptr [ebx + ebx*4]
        lea edi, dword ptr [esi + eax*4 + 0x74]
    L_4f9490:
        mov eax, dword ptr [edi + 0x4]
        cmp eax, -0x1
        jz L_4f94f7
        mov ecx, dword ptr [eax*4 + 0x587080]
        mov edx, dword ptr [edi]
        mov eax, dword ptr [edi - 0x4]
        push ecx
        mov ecx, dword ptr [esi + 0x20]
        push 0x3f800000
        push edx
        mov edx, dword ptr [esp + 0x38]
        push eax
        push ecx
        push edx
        call dword ptr [quad_submit_53a900]
        mov eax, dword ptr [edi + 0x8]
        add esp, 0x18
        test ah, 0x2
        jz L_4f94f7
        test ah, 0x4
        jz L_4f94f7
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [edi + 0xc]
        lea ecx, dword ptr [esi + 0x146c]
        push eax
        mov eax, dword ptr [edi]
        push ecx
        mov ecx, dword ptr [edi - 0x4]
        push edx
        mov edx, dword ptr [esi + 0x30]
        push 0x3f800000
        push eax
        mov eax, dword ptr [esp + 0x40]
        push ecx
        push edx
        push eax
        call dword ptr [sprite_quad_clipped_scaled_53b680]
        add esp, 0x20
    L_4f94f7:
        mov eax, dword ptr [esi + 0x6c]
        inc ebx
        add edi, 0x14
        cmp ebx, eax
        jl L_4f9490
    L_4f9502:
        mov eax, dword ptr [esi + 0x13f8]
        xor ebx, ebx
        test eax, eax
        jle L_4f9642
        lea edi, dword ptr [esi + 0x74]
    L_4f9515:
        cmp ebp, 0x3
        jge L_4f9533
        lea ecx, dword ptr [ebp + ebp*8]
        lea eax, dword ptr [esi + ecx*4 + 0x1418]
    L_4f9525:
        cmp dword ptr [eax], 0x0
        jnz L_4f9533
        inc ebp
        add eax, 0x24
        cmp ebp, 0x3
        jl L_4f9525
    L_4f9533:
        lea edx, dword ptr [ebp + ebp*8 + 0x507]
        cmp dword ptr [esi + edx*4], 0x0
        jz L_4f962f
        push 0x0
        push 0x0
        push 0x639
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, eax
        add esp, 0x10
        test edx, edx
        jz L_4f962f
        mov ecx, dword ptr [edi]
        mov eax, dword ptr [edi - 0x4]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x14], eax
        fild dword ptr [ecx + 0x14]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [esp + 0x14]
        fsub st, st(1)
        fcomp dword ptr [esi + 0x146c]
        fnstsw ax
        test ah, 0x1
        jz L_4f959d
        fadd dword ptr [esi + 0x146c]
        fstp dword ptr [esp + 0x14]
        jmp L_4f95be
    L_4f959d:
        fld st
        fadd dword ptr [esp + 0x14]
        fcomp dword ptr [esi + 0x1474]
        fnstsw ax
        test ah, 0x41
        jnz L_4f95bc
        fld dword ptr [esi + 0x1474]
        fsub st, st(1)
        fstp dword ptr [esp + 0x14]
    L_4f95bc:
        fstp st
    L_4f95be:
        fild dword ptr [ecx + 0x18]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [esp + 0x10]
        fsub st, st(1)
        fcomp dword ptr [esi + 0x1470]
        fnstsw ax
        test ah, 0x1
        jz L_4f95e6
        fadd dword ptr [esi + 0x1470]
        fstp dword ptr [esp + 0x10]
        jmp L_4f9607
    L_4f95e6:
        fld st
        fadd dword ptr [esp + 0x10]
        fcomp dword ptr [esi + 0x1478]
        fnstsw ax
        test ah, 0x41
        jnz L_4f9605
        fld dword ptr [esi + 0x1478]
        fsub st, st(1)
        fstp dword ptr [esp + 0x10]
    L_4f9605:
        fstp st
    L_4f9607:
        fld dword ptr [edx + 0x8]
        mov edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esp + 0x14]
        push ecx
        fchs
        fstp dword ptr [esp]
        push -0x1
        push 0x3f800000
        push edx
        push eax
        push ecx
        mov ecx, dword ptr [esp + 0x44]
        push ecx
        call dword ptr [rotated_quad_draw_4f98e0]
        add esp, 0x1c
    L_4f962f:
        mov eax, dword ptr [esi + 0x13f8]
        inc ebp
        inc ebx
        add edi, 0x14
        cmp ebx, eax
        jl L_4f9515
    L_4f9642:
        mov ecx, dword ptr [esi + 0x28]
        mov ebx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ecx + 0x14]
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x14], eax
        fild dword ptr [esp + 0x14]
        fiadd dword ptr [ecx + 0xc]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x30]
        fild dword ptr [ecx + 0x10]
        fadd dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x34]
        jmp L_4f96d3
    L_4f9677:
        mov edx, dword ptr [edi + 0xc]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x30]
        push 0x40000000
        mov edi, dword ptr [edx + 0x4]
        push eax
        push ecx
        push edi
        push ebx
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [edi + 0x54]
        mov eax, dword ptr [esi + 0x10]
        push edx
        push eax
        push ebx
        call dword ptr [input_dispatch_833_all_4054b0]
        mov ecx, dword ptr [esi + 0x2c]
        add esp, 0x20
        mov eax, dword ptr [ecx + 0x14]
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fiadd dword ptr [ecx + 0xc]
        fadd dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x30]
        fild dword ptr [ecx + 0x10]
        fadd dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x34]
    L_4f96d3:
        mov eax, dword ptr [esi + 0x149c]
        test ah, 0x1
        jz L_4f976b
        test ah, 0x20
        jnz L_4f976b
        fld dword ptr [esi + 0x14b8]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jnz L_4f976b
        fld dword ptr [esi + 0x14b8]
        fmul dword ptr ds:[0x55c8ac]
        call dword ptr [__ftol]
        mov edi, eax
        lea eax, dword ptr [edi + edi*2]
        lea ecx, dword ptr [eax + eax*4]
        shl ecx, 0x2
        mov dword ptr [esp + 0x2c], ecx
        fild dword ptr [esp + 0x2c]
        fsubr dword ptr [esi + 0x14b8]
        call dword ptr [__ftol]
        push eax
        push edi
        lea edx, dword ptr [esp + 0x20]
        push 0x586ff4
        push edx
        call dword ptr [crt_sprintf]
        mov eax, dword ptr [esi + 0x14bc]
        mov ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [esp + 0x40]
        add esp, 0x10
        push eax
        push 0x3f800000
        push ecx
        lea eax, dword ptr [esp + 0x24]
        push edx
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push ebx
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        add esp, 0x1c
    L_4f976b:
        mov eax, 0x1
    L_4f9770:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x4f9350, fn_4f9350, "83 ec 18 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0xf1 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. pack_floats_to_rgba_53c640, global_5b7f1c_get, node_acquire_491fa0,
// timer_add_537610; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl
// für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4fa300
__declspec(naked) int __cdecl entry_f1_message_4fa300(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x60
        mov ecx, dword ptr [esp + 0x6c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        lea eax, dword ptr [ecx - 0x1]
        cmp eax, 0xf
        ja L_4fa66b
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4fa6b8]
        cmp edx, 0
        je L_4fa330
        cmp edx, 1
        je L_4fa3a7
        cmp edx, 2
        je L_4fa3d8
        cmp edx, 3
        je L_4fa4be
        cmp edx, 4
        je L_4fa66b
        int 3  // Sprungtabelle 0x4fa6a4 (5 Einträge), edx vorher geprüft
    L_4fa330:
        mov esi, dword ptr [esp + 0x80]
        mov ecx, 0x1a
        mov edi, ebx
        lea eax, dword ptr [ebx + 0x7c]
        rep movsd
        lea ecx, dword ptr [ebx + 0x10]
        push eax
        push ecx
        mov dword ptr [ebx + 0x68], 0x0
        call dword ptr [pack_floats_to_rgba_53c640]
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [ebx + 0x8]
        add esp, 0x8
        mov dword ptr [ebx + 0x74], edx
        mov dword ptr [ebx + 0x78], eax
        push 0x1
        push 0x0
        push 0x0
        push ebp
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        mov dword ptr [ebx + 0x6c], eax
        call dword ptr [timer_add_537610]
        lea esi, dword ptr [ebx + 0x40]
        lea edi, dword ptr [ebx + 0x80]
        mov ecx, 0x8
        add esp, 0x24
        rep movsd
        mov ecx, dword ptr [ebx + 0x64]
        mov dword ptr [ebx + 0x70], eax
        mov dword ptr [ebx + 0xa0], ecx
        jmp L_4fa66b
    L_4fa3a7:
        mov eax, dword ptr [ebx + 0x6c]
        xor esi, esi
        cmp eax, esi
        jz L_4fa3bc
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [ebx + 0x6c], esi
    L_4fa3bc:
        mov eax, dword ptr [ebx + 0x70]
        cmp eax, esi
        jz L_4fa66b
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x70], esi
        jmp L_4fa66b
    L_4fa3d8:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [ebx + 0x68]
        fst dword ptr [ebx + 0x68]
        fcomp dword ptr [ebx + 0x30]
        fnstsw ax
        test ah, 0x41
        jnz L_4fa402
        mov edx, dword ptr [ebx + 0x30]
        push 0x0
        push 0x0
        push 0x2
        push ebp
        mov dword ptr [ebx + 0x68], edx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4fa402:
        fld dword ptr [ebx + 0x30]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_4fa66b
        test byte ptr [ebx + 0xa0], 0x2
        jz L_4fa486
        fld dword ptr [ebx + 0x68]
        fdiv dword ptr [ebx + 0x30]
        lea ecx, dword ptr [esp + 0x40]
        lea eax, dword ptr [ebx + 0x10]
        mov edx, 0x4
        fstp dword ptr [esp + 0x74]
    L_4fa435:
        fld dword ptr [eax + 0x10]
        fsub dword ptr [eax]
        add eax, 0x4
        add ecx, 0x4
        dec edx
        fmul dword ptr [esp + 0x74]
        fadd dword ptr [eax - 0x4]
        fstp dword ptr [ecx - 0x4]
        jnz L_4fa435
        lea eax, dword ptr [ebx + 0x7c]
        lea ecx, dword ptr [esp + 0x40]
        push eax
        push ecx
        call dword ptr [pack_floats_to_rgba_53c640]
        mov al, byte ptr [ebx + 0xa0]
        add esp, 0x8
        test al, 0x1
        jz L_4fa486
        fld dword ptr [ebx + 0x4]
        fsub dword ptr [ebx]
        fmul dword ptr [esp + 0x74]
        fadd dword ptr [ebx]
        fstp dword ptr [ebx + 0x74]
        fld dword ptr [ebx + 0xc]
        fsub dword ptr [ebx + 0x8]
        fmul dword ptr [esp + 0x74]
        fadd dword ptr [ebx + 0x8]
        fstp dword ptr [ebx + 0x78]
    L_4fa486:
        mov eax, dword ptr [ebx + 0x60]
        test eax, eax
        jz L_4fa66b
        mov ecx, dword ptr [ebx + 0x68]
        lea edx, dword ptr [esp + 0x50]
        push edx
        push ecx
        push ebp
        call eax
        add esp, 0xc
        test eax, eax
        jz L_4fa66b
        lea edi, dword ptr [ebx + 0x80]
        mov ecx, 0x8
        lea esi, dword ptr [esp + 0x50]
        rep movsd
        jmp L_4fa66b
    L_4fa4be:
        mov edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [edx + 0x10]
        test eax, eax
        jnz L_4fa66b
        mov eax, dword ptr [ebx + 0x74]
        mov ecx, dword ptr [ebx + 0x78]
        mov edx, dword ptr [ebx + 0x38]
        mov dword ptr [esp + 0x20], eax
        mov eax, dword ptr [ebx + 0x6c]
        mov dword ptr [esp + 0x1c], ecx
        mov edi, dword ptr [ebx + 0x3c]
        mov dword ptr [esp + 0x18], edx
        mov ecx, dword ptr [eax + 0x8]
        push 0x5d0760
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x54]
        mov esi, dword ptr [eax + 0x8]
        call dword ptr [stack_top_53c8f0]
        push 0x5cee40
        mov ebp, eax
        call dword ptr [stack_top_53c8f0]
        fld dword ptr [esp + 0x28]
        fcomp dword ptr [esp + 0x24]
        lea ecx, dword ptr [ebx + 0x80]
        mov dword ptr [esp + 0x30], eax
        add esp, 0x8
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x34], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x38], eax
        mov ecx, dword ptr [ecx + 0x8]
        fnstsw ax
        mov dword ptr [esp + 0x3c], ecx
        test ah, 0x41
        jnz L_4fa547
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x14], edx
        jmp L_4fa54f
    L_4fa547:
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x14], eax
    L_4fa54f:
        lea ecx, dword ptr [esp + 0x34]
        add ebp, 0x30
        push ecx
        push ebp
        call dword ptr [vec3_distance_53c990]
        fsub dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x34], edi
        mov dword ptr [esp + 0x38], 0x0
        add esp, 0x4
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esi + 0x10]
        fmul dword ptr ds:[0x55c940]
        fdiv dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x18]
        fmul dword ptr [esi + 0x10]
        fstp dword ptr [esp + 0x18]
        fild qword ptr [esp + 0x30]
        fdivr dword ptr ds:[0x55c338]
        fstp dword ptr [esp]
        call dword ptr [fpu_cos]
        fsubr dword ptr ds:[0x55c30c]
        fld dword ptr [esp + 0x18]
        fdiv dword ptr [esp + 0x1c]
        add esp, 0x4
        fmulp st(1), st
        fld dword ptr [esp + 0x24]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_4fa5d0
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x10], edx
    L_4fa5d0:
        fcom dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_4fa5e1
        fstp dword ptr [esp + 0x10]
        jmp L_4fa5e3
    L_4fa5e1:
        fstp st
    L_4fa5e3:
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esp + 0x18]
        fdiv dword ptr [esp + 0x14]
        fsubr dword ptr ds:[0x55c30c]
        call dword ptr [crt_acos_54e1c0]
        fdivr dword ptr ds:[0x55c338]
        fadd dword ptr ds:[0x55c308]
        call dword ptr [__ftol]
        mov edx, dword ptr [esp + 0x28]
        mov esi, eax
        lea eax, dword ptr [esp + 0x40]
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push ecx
        push edx
        call dword ptr [vec3_transform]
        mov eax, dword ptr [ebx + 0x7c]
        mov ecx, dword ptr [ebx + 0x34]
        mov edx, dword ptr [esp + 0x28]
        push eax
        mov eax, dword ptr [esp + 0x30]
        push ecx
        push esi
        push esi
        push edx
        mov edx, dword ptr [ebx + 0x68]
        lea ecx, dword ptr [esp + 0x60]
        push eax
        mov eax, dword ptr [ebx + 0x60]
        push ecx
        mov ecx, dword ptr [esp + 0x9c]
        push edx
        mov edx, dword ptr [ebx + 0x6c]
        push eax
        push ecx
        push 0x5cee40
        mov eax, dword ptr [edx + 0x8]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x50]
        push edx
        call dword ptr [sphere_quads_draw_4f9f60]
        mov ebp, dword ptr [esp + 0xb0]
        add esp, 0x3c
    L_4fa66b:
        mov ecx, dword ptr [esp + 0x7c]
        mov edx, dword ptr [esp + 0x80]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x90]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x84]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x60
        ret
    }
}
RE_HOOK(0x4fa300, entry_f1_message_4fa300, "83 ec 60 8b 4c 24 6c");

// Nachrichtenfunktion des Tabelleneintrags 0x7a (eingetragen in text_50.cpp, table_entries_init_5005e0), nur als
// Direktwert erreichbar. Ruft u. a. crt_sscanf_54d6d9, global_5b7f14_get, list_d0_add_entry_538f00,
// sound_play_slot_plain_4f4870; Texte "%f_%f", "%f_%f_%f_%f_%f"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4fac30
__declspec(naked) int __cdecl entry_7a_message_4fac30(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x40
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x54]
        push esi
        mov esi, dword ptr [esp + 0x5c]
        push edi
        mov edi, dword ptr [eax + 0x8]
        cmp ebp, 0x1913
        ja L_4fb0f9
        cmp ebp, 0x1913
        jz L_4fb09c
        mov eax, ebp
        dec eax
        jz L_4faf56
        sub eax, 0xc12
        jz L_4faf42
        dec eax
        jnz L_4fb280
        mov ecx, dword ptr [esp + 0x64]
        mov eax, dword ptr [ecx + 0xc]
        cmp eax, 0x3
        ja L_4faf28
        cmp eax, 0
        je L_4fac93
        cmp eax, 1
        je L_4fad20
        cmp eax, 2
        je L_4faddc
        cmp eax, 3
        je L_4fae69
        int 3  // Sprungtabelle 0x4fb2ac (4 Einträge), eax vorher geprüft
    L_4fac93:
        mov ecx, dword ptr [ecx + 0x18]
        lea edx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x18]
        push edx
        push eax
        push 0x5872b8
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_4faf28
        fld dword ptr [esi + 0x44]
        mov edx, dword ptr [esp + 0x10]
        lea ebx, dword ptr [esi + 0x44]
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [edi + 0xc]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x48]
        push 0x180a88
        push 0x0
        push edx
        push eax
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 0x4c]
        push eax
        lea eax, dword ptr [esp + 0x48]
        push eax
        push ecx
        fstp dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        push ebx
        push 0x315
        jmp L_4faf20
    L_4fad20:
        lea edx, dword ptr [esp + 0x30]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea edx, dword ptr [esp + 0x2c]
        push eax
        push edx
        lea eax, dword ptr [esp + 0x24]
        lea edx, dword ptr [esp + 0x1c]
        push eax
        mov eax, dword ptr [ecx + 0x18]
        push edx
        push 0x5872a8
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x1c
        cmp eax, 0x5
        jnz L_4faf28
        fld dword ptr [esi + 0x44]
        fld dword ptr [esi + 0x48]
        lea ebx, dword ptr [esi + 0x44]
        mov ecx, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esi + 0x4c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x28]
        fadd st, st(1)
        mov eax, dword ptr [esp + 0x10]
        push 0x180a88
        push 0x0
        push ecx
        fstp dword ptr [esp + 0x40]
        push eax
        push eax
        fstp st
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esp + 0x4c]
        mov eax, dword ptr [edi + 0xc]
        lea edx, dword ptr [esp + 0x48]
        push edx
        push eax
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x3f800000
        fstp dword ptr [esp + 0x58]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        push ebx
        push 0x316
        jmp L_4faf20
    L_4faddc:
        mov ecx, dword ptr [ecx + 0x18]
        lea edx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esp + 0x10]
        push edx
        push eax
        push 0x5872b8
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_4faf28
        fld dword ptr [esi + 0x44]
        mov edx, dword ptr [esp + 0x18]
        lea ebx, dword ptr [esi + 0x44]
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [edi + 0x14]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x48]
        push 0x180a88
        push 0x0
        push edx
        push eax
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 0x4c]
        push eax
        lea eax, dword ptr [esp + 0x48]
        push eax
        push ecx
        fstp dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        push ebx
        push 0x317
        jmp L_4faf20
    L_4fae69:
        lea edx, dword ptr [esp + 0x30]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea edx, dword ptr [esp + 0x2c]
        push eax
        push edx
        lea eax, dword ptr [esp + 0x24]
        lea edx, dword ptr [esp + 0x1c]
        push eax
        mov eax, dword ptr [ecx + 0x18]
        push edx
        push 0x5872a8
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x1c
        cmp eax, 0x5
        jnz L_4faf28
        fld dword ptr [esi + 0x44]
        fld dword ptr [esi + 0x48]
        lea ebx, dword ptr [esi + 0x44]
        mov ecx, dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esi + 0x4c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x28]
        fadd st, st(1)
        mov eax, dword ptr [esp + 0x10]
        push 0x180a88
        push 0x0
        push ecx
        fstp dword ptr [esp + 0x40]
        push eax
        push eax
        fstp st
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esp + 0x4c]
        mov eax, dword ptr [edi + 0x14]
        lea edx, dword ptr [esp + 0x48]
        push edx
        push eax
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x68], 0x3f800000
        fstp dword ptr [esp + 0x58]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        push ebx
        push 0x318
    L_4faf20:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x28
    L_4faf28:
        mov ecx, dword ptr [esp + 0x64]
        mov edx, dword ptr [ecx + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4fb280
    L_4faf42:
        push 0x0
        push 0x0
        push 0x2
        push ecx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4fb280
    L_4faf56:
        test esi, esi
        jz L_4faf7a
        mov eax, dword ptr [esp + 0x64]
        test eax, eax
        jz L_4faf7a
        mov dword ptr [edi + 0x4], esi
        mov eax, dword ptr [eax]
        push 0x4
        push 0x587248
        push esi
        mov dword ptr [edi + 0x8], eax
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        add esp, 0xc
    L_4faf7a:
        lea ebx, dword ptr [edi + 0x10]
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push ebx
        push 0x5651b0
        mov ebp, dword ptr [ecx + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], 0x3e800000
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x20], edx
        lea ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], eax
        push 0x41700000
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        mov edx, dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        push 0x667
        push edx
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [edi + 0xc], eax
        lea ebx, dword ptr [edi + 0x18]
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push ebx
        push 0x570dd0
        mov ebp, dword ptr [eax + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        lea ecx, dword ptr [esp + 0x20]
        push 0x41800000
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        mov edx, dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        push 0x667
        push edx
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e800000
        mov dword ptr [esp + 0x3c], 0x3e780000
        mov dword ptr [esp + 0x40], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        mov ebp, dword ptr [esp + 0x88]
        add esp, 0x2c
        mov dword ptr [edi + 0x14], eax
        jmp L_4fb280
    L_4fb09c:
        test esi, esi
        jz L_4fb280
        mov eax, esi
        push 0x180a88
        push 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x3c], ecx
        mov ecx, dword ptr [esi + 0x18]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x40], edx
        mov edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        push edx
        mov dword ptr [esp + 0x48], eax
        mov eax, ecx
        push eax
        push eax
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x24], ecx
        lea eax, dword ptr [esp + 0x48]
        jmp L_4fb26d
    L_4fb0f9:
        mov eax, ebp
        sub eax, 0x1914
        jz L_4fb1f4
        dec eax
        jz L_4fb195
        dec eax
        jnz L_4fb280
        test esi, esi
        jz L_4fb280
        mov edx, esi
        push 0x180a88
        push 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [esi + 0x18]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esi + 0xc]
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esi + 0x10]
        mov edx, dword ptr [edx + 0x8]
        push ecx
        mov dword ptr [esp + 0x48], edx
        push eax
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr [esi + 0x14]
        push eax
        mov eax, dword ptr [edi + 0x14]
        lea edx, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x5c], 0x0
        fstp dword ptr [esp + 0x50]
        push edx
        mov dword ptr [esp + 0x64], 0x3f800000
        push eax
        jmp L_4fb272
    L_4fb195:
        test esi, esi
        jz L_4fb280
        mov ecx, esi
        push 0x180a88
        push 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esi + 0x18]
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x40], eax
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [ecx + 0x8]
        push eax
        mov eax, edx
        mov edx, dword ptr [edi + 0x14]
        mov dword ptr [esp + 0x48], ecx
        push eax
        lea ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x3f800000
        push edx
        jmp L_4fb272
    L_4fb1f4:
        test esi, esi
        jz L_4fb280
        mov eax, esi
        push 0x180a88
        push 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x3c], ecx
        mov ecx, dword ptr [esi + 0x18]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [esi + 0xc]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x40], edx
        mov edx, dword ptr [esi + 0x1c]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [esi + 0x10]
        mov eax, dword ptr [eax + 0x8]
        push edx
        mov dword ptr [esp + 0x48], eax
        mov eax, ecx
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [esi + 0x14]
        push eax
        push eax
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x24], ecx
        fstp dword ptr [esp + 0x50]
        lea eax, dword ptr [esp + 0x48]
    L_4fb26d:
        mov ecx, dword ptr [edi + 0xc]
        push eax
        push ecx
    L_4fb272:
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
    L_4fb280:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x70]
        mov edx, esp
        mov ecx, dword ptr [esp + 0x64]
        push ecx
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x64]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x40
        ret
    }
}
RE_HOOK(0x4fac30, entry_7a_message_4fac30, "8b 4c 24 04 83 ec 40");

// Nachrichtenfunktion des Tabelleneintrags 0x7e (eingetragen in text_50.cpp, table_entries_init_5005e0), nur als
// Direktwert erreichbar. Ruft u. a. frame_seconds_avg, global_5b7f14_get, list_d0_add_entry_538f00,
// fields58_5c_set_538ee0; Texte "sprites/effects/smoke.ppm", "sprites/effects/airexplode.p". naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4fc0d0
__declspec(naked) int __cdecl entry_7e_message_4fc0d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x90
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0xa4]
        mov ebp, dword ptr [esp + 0xb0]
        mov ebx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xac]
        cmp eax, 0x10
        ja L_4fc426
        cmp eax, 0x10
        jz L_4fc407
        dec eax
        jz L_4fc20a
        dec eax
        jz L_4fc1ec
        sub eax, 0x6
        jnz L_4fc644
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jnz L_4fc1d7
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x18]
        fst dword ptr [esi + 0x18]
        fcomp dword ptr ds:[0x55c360]
        fnstsw ax
        test ah, 0x1
        jnz L_4fc644
        mov ecx, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x18], 0x0
        add ecx, 0x44
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov edx, dword ptr [ecx]
        push 0x180a88
        mov dword ptr [esp + 0x3c], edx
        push 0x0
        mov eax, dword ptr [ecx + 0x4]
        push 0x3f800000
        mov dword ptr [esp + 0x48], eax
        mov eax, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x40a00000
        lea edx, dword ptr [esp + 0x48]
        push 0x40a00000
        push edx
        push eax
        mov dword ptr [esp + 0x5c], ecx
        mov dword ptr [esp + 0x6c], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        test eax, eax
        jz L_4fc644
        push 0x0
        push 0x4fc680
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
        jmp L_4fc644
    L_4fc1d7:
        mov ecx, dword ptr [esi + 0x28]
        mov edx, dword ptr [esi + 0x2c]
        push ecx
        push edx
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
        jmp L_4fc644
    L_4fc1ec:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4fc644
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
        jmp L_4fc644
    L_4fc20a:
        mov dword ptr [esi + 0x8], ebp
        mov eax, dword ptr [ebx]
        push 0x1
        push 0x587388
        push ebp
        mov dword ptr [esi + 0xc], eax
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        xor ebp, ebp
        push 0x1
        push ebp
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x14], ebp
        mov dword ptr [esi + 0x18], ebp
        mov dword ptr [esi + 0x28], 0xa
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x24]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x574768
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x2c], 0x3f000000
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0x3f000000
        mov ecx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x40], eax
        lea edx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x44], ecx
        push 0x41800000
        lea eax, dword ptr [esp + 0x30]
        push edx
        lea ecx, dword ptr [esp + 0x40]
        push eax
        mov eax, dword ptr [esp + 0x40]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x54], 0x3f000000
        mov dword ptr [esp + 0x58], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x1c], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x24]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x5651b0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        lea eax, dword ptr [esp + 0x40]
        push 0x41800000
        lea ecx, dword ptr [esp + 0x30]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        push eax
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x54], 0x3e800000
        mov dword ptr [esp + 0x58], 0x3e800000
        push 0x667
        mov ecx, dword ptr [esp + 0x4c]
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x20], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x24]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x2c], 0x3f000000
        mov ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], 0x3f000000
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x40], ecx
        lea eax, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x44], edx
        push 0x40000000
        lea ecx, dword ptr [esp + 0x30]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        mov ecx, dword ptr [esp + 0x40]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        push eax
        push 0x668
        push ecx
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov edx, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x24], eax
        lea eax, dword ptr [esi + 0x2c]
        push edx
        push eax
        mov dword ptr [eax], 0x0
        call dword ptr [pow_slots_alloc_458780]
        mov ebp, dword ptr [esp + 0xe4]
        add esp, 0x34
        jmp L_4fc644
    L_4fc407:
        cmp dword ptr [ebp + 0x10], 0x3
        jnz L_4fc644
        mov eax, dword ptr [esi + 0x28]
        mov ecx, dword ptr [esi + 0x2c]
        push eax
        push ecx
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
        jmp L_4fc644
    L_4fc426:
        sub eax, 0xc13
        jz L_4fc628
        dec eax
        jnz L_4fc644
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jnz L_4fc615
        lea edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x44]
        push edx
        lea ecx, dword ptr [esp + 0x44]
        push eax
        lea edx, dword ptr [esp + 0x44]
        push ecx
        mov ecx, dword ptr [ebx + 0x18]
        lea eax, dword ptr [esp + 0x44]
        push edx
        push eax
        push 0x5872a8
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esp + 0x78], 0x44480000
        add edx, 0x44
        mov dword ptr [esp + 0x84], 0x42200000
        add esp, 0x1c
        cmp eax, 0x2
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x18], edx
        jnz L_4fc4b1
        mov eax, dword ptr [esp + 0x38]
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x68], ecx
        jmp L_4fc4fd
    L_4fc4b1:
        cmp eax, 0x3
        jnz L_4fc4d0
        mov edx, dword ptr [esp + 0x38]
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x10], edx
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], ecx
        jmp L_4fc4fd
    L_4fc4d0:
        cmp eax, 0x5
        jnz L_4fc4fd
        mov edx, dword ptr [esp + 0x38]
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x5c], edx
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x68], eax
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x10], ecx
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], eax
    L_4fc4fd:
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x94], ecx
        fadd dword ptr ds:[0x55c354]
        mov ecx, dword ptr [esi + 0x28]
        mov dword ptr [esp + 0x98], edx
        mov dword ptr [esp + 0x9c], eax
        mov eax, dword ptr [esi + 0x2c]
        lea edx, dword ptr [esp + 0x54]
        push ecx
        fstp dword ptr [esp + 0xa0]
        push edx
        push eax
        mov dword ptr [esp + 0x7c], 0xa
        mov dword ptr [esp + 0x8c], 0x4a
        mov dword ptr [esp + 0x64], 0x3
        mov dword ptr [esp + 0x60], edi
        mov dword ptr [esp + 0x84], 0x41c80000
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x80], 0x40000000
        call dword ptr [pow_slot_set_first_free_4587e0]
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0xa0], ecx
        fadd dword ptr ds:[0x55c358]
        mov ecx, dword ptr [esi + 0x28]
        mov dword ptr [esp + 0xa4], edx
        mov dword ptr [esp + 0xa8], eax
        mov eax, dword ptr [esi + 0x2c]
        lea edx, dword ptr [esp + 0x60]
        push ecx
        fstp dword ptr [esp + 0xac]
        push edx
        push eax
        mov dword ptr [esp + 0x88], 0x14
        mov dword ptr [esp + 0x98], 0x8
        mov dword ptr [esp + 0x90], 0x41200000
        mov dword ptr [esp + 0x94], 0x0
        mov dword ptr [esp + 0x8c], 0x3f800000
        call dword ptr [pow_slot_set_first_free_4587e0]
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esi + 0x14], 0x1
        push ecx
        push 0x2c0
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x20
    L_4fc615:
        mov edx, dword ptr [ebx + 0x18]
        push edx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4fc644
    L_4fc628:
        mov eax, dword ptr [esi + 0x28]
        add esi, 0x2c
        push eax
        push esi
        call dword ptr [free_array_4588f0]
        push 0x0
        push 0x0
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x18
    L_4fc644:
        mov edx, dword ptr [esp + 0xac]
        mov eax, dword ptr [esp + 0xa8]
        sub esp, 0xc
        mov ecx, esp
        push eax
        push edi
        mov dword ptr [ecx], edx
        mov dword ptr [ecx + 0x4], ebp
        mov dword ptr [ecx + 0x8], ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    }
}
RE_HOOK(0x4fc0d0, entry_7e_message_4fc0d0, "81 ec 90 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4f.cpp, emitter_mgr_on_message_4fc750).
// Ruft u. a. frame_seconds_avg, list_remove, list_push_front, __ftol.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4fd080
__declspec(naked) int __cdecl fn_4fd080() {
    __asm {
        sub esp, 0x28
        push ebx
        push ebp
        push esi
        push edi
        call dword ptr [frame_seconds_avg]
        mov esi, dword ptr [esp + 0x40]
        mov ebx, dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0x18]
        test byte ptr [ecx + 0x10], 0x2
        jz L_4fd162
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x1c]
        fst dword ptr [esi + 0x1c]
        fcomp dword ptr [ecx + 0x60]
        fnstsw ax
        test ah, 0x41
        jnz L_4fd0df
        push esi
        call dword ptr [list_remove]
        mov eax, dword ptr [esi + 0x18]
        push esi
        mov ecx, dword ptr [eax + 0x90]
        add ecx, 0x10
        push ecx
        call dword ptr [list_push_front]
        add esp, 0xc
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4fd0df:
        test byte ptr [ecx + 0x10], 0x80
        jz L_4fd162
        lea edi, dword ptr [ebx + 0x49]
        mov ebp, 0x4
    L_4fd0ed:
        mov edx, dword ptr [esi + 0x18]
        fld dword ptr ds:[0x55c314]
        fdiv dword ptr [edx + 0x60]
        fmul dword ptr [esi + 0x1c]
        call dword ptr [__ftol]
        fld dword ptr ds:[0x55c314]
        or cl, 0xff
        sub cl, al
        mov byte ptr [edi - 0x1], cl
        mov edx, dword ptr [esi + 0x18]
        fdiv dword ptr [edx + 0x60]
        fmul dword ptr [esi + 0x1c]
        call dword ptr [__ftol]
        fld dword ptr ds:[0x55c314]
        or cl, 0xff
        sub cl, al
        mov byte ptr [edi], cl
        mov edx, dword ptr [esi + 0x18]
        fdiv dword ptr [edx + 0x60]
        fmul dword ptr [esi + 0x1c]
        call dword ptr [__ftol]
        fld dword ptr ds:[0x55c314]
        or cl, 0xff
        sub cl, al
        mov byte ptr [edi + 0x1], cl
        mov edx, dword ptr [esi + 0x18]
        fdiv dword ptr [edx + 0x60]
        fmul dword ptr [esi + 0x1c]
        call dword ptr [__ftol]
        or cl, 0xff
        add edi, 0x4
        sub cl, al
        dec ebp
        mov byte ptr [edi - 0x2], cl
        jnz L_4fd0ed
    L_4fd162:
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [eax + 0x10]
        test cl, 0x1
        jz L_4fd281
        mov edx, dword ptr [eax + 0x54]
        xor ebp, ebp
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], ebp
        fild qword ptr [esp + 0x14]
        fsub dword ptr ds:[0x55c30c]
        fcomp dword ptr [ebx + 0x38]
        fnstsw ax
        test ah, 0x41
        jz L_4fd1b8
        push esi
        call dword ptr [list_remove]
        mov eax, dword ptr [esi + 0x18]
        push esi
        mov ecx, dword ptr [eax + 0x90]
        add ecx, 0x10
        push ecx
        call dword ptr [list_push_front]
        add esp, 0xc
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x28
        ret
    L_4fd1b8:
        test cl, 0x80
        jz L_4fd281
        lea edi, dword ptr [ebx + 0x49]
        mov dword ptr [esp + 0x40], 0x4
    L_4fd1cc:
        mov ecx, dword ptr [esi + 0x18]
        mov eax, 0xff
        xor edx, edx
        mov dword ptr [esp + 0x18], ebp
        div dword ptr [ecx + 0x54]
        mov dword ptr [esp + 0x14], eax
        fild qword ptr [esp + 0x14]
        fmul dword ptr [ebx + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        mov dword ptr [esp + 0x20], ebp
        sub dl, al
        mov eax, 0xff
        mov byte ptr [edi - 0x1], dl
        mov ecx, dword ptr [esi + 0x18]
        xor edx, edx
        div dword ptr [ecx + 0x54]
        mov dword ptr [esp + 0x1c], eax
        fild qword ptr [esp + 0x1c]
        fmul dword ptr [ebx + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        mov dword ptr [esp + 0x28], ebp
        sub dl, al
        mov eax, 0xff
        mov byte ptr [edi], dl
        mov ecx, dword ptr [esi + 0x18]
        xor edx, edx
        div dword ptr [ecx + 0x54]
        mov dword ptr [esp + 0x24], eax
        fild qword ptr [esp + 0x24]
        fmul dword ptr [ebx + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        mov dword ptr [esp + 0x30], ebp
        sub dl, al
        mov eax, 0xff
        mov byte ptr [edi + 0x1], dl
        mov ecx, dword ptr [esi + 0x18]
        xor edx, edx
        div dword ptr [ecx + 0x54]
        mov dword ptr [esp + 0x2c], eax
        fild qword ptr [esp + 0x2c]
        fmul dword ptr [ebx + 0x38]
        call dword ptr [__ftol]
        or dl, 0xff
        add edi, 0x4
        sub dl, al
        mov eax, dword ptr [esp + 0x40]
        mov byte ptr [edi - 0x2], dl
        dec eax
        mov dword ptr [esp + 0x40], eax
        jnz L_4fd1cc
    L_4fd281:
        mov eax, dword ptr [esi + 0x18]
        test byte ptr [eax + 0x10], 0x4
        jz L_4fd299
        call dword ptr [global_5b7ebc_getf]
        fmul dword ptr [esp + 0x10]
        fsubr dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
    L_4fd299:
        mov eax, dword ptr [esi + 0x18]
        test byte ptr [eax + 0x10], 0x8
        jz L_4fd2c9
        fld dword ptr [esp + 0x10]
        fmul dword ptr [eax + 0x64]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [eax + 0x68]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [eax + 0x6c]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
    L_4fd2c9:
        test byte ptr [eax + 0x10], 0x10
        jz L_4fd344
        lea ecx, dword ptr [esp + 0x40]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        call dword ptr [copy_global_block_5b82a4_4f12b0]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x48]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0x8
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esi + 0xc]
        fmul dword ptr [eax + 0x70]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esi + 0x10]
        fmul dword ptr [eax + 0x70]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esi + 0x14]
        fmul dword ptr [eax + 0x70]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
    L_4fd344:
        mov ecx, dword ptr [eax + 0x10]
        test ch, 0x20
        jz L_4fd385
        fld dword ptr [eax + 0x64]
        fsub dword ptr [esi + 0xc]
        fmul dword ptr [eax + 0x74]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        fld dword ptr [eax + 0x68]
        fsub dword ptr [esi + 0x10]
        fmul dword ptr [eax + 0x74]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [eax + 0x6c]
        fsub dword ptr [esi + 0x14]
        fmul dword ptr [eax + 0x74]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
    L_4fd385:
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0xc]
        fadd dword ptr [ebx + 0x14]
        fstp dword ptr [ebx + 0x14]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x10]
        fadd dword ptr [ebx + 0x18]
        fstp dword ptr [ebx + 0x18]
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x14]
        fadd dword ptr [ebx + 0x1c]
        fstp dword ptr [ebx + 0x1c]
        fld dword ptr [esi + 0x20]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_4fd3c9
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x20]
        fadd dword ptr [ebx + 0x20]
        fstp dword ptr [ebx + 0x20]
    L_4fd3c9:
        mov esi, dword ptr [esi + 0x18]
        test byte ptr [esi + 0x10], 0x40
        jz L_4fd421
        fld dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4fd3fd
        fld dword ptr [esi + 0x80]
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c30c]
        jmp L_4fd413
    L_4fd3fd:
        fld dword ptr ds:[0x55c30c]
        fsub dword ptr [esi + 0x80]
        fmul dword ptr [esp + 0x10]
        fsubr dword ptr ds:[0x55c30c]
    L_4fd413:
        fld st
        fmul dword ptr [ebx + 0x40]
        fstp dword ptr [ebx + 0x40]
        fmul dword ptr [ebx + 0x44]
        fstp dword ptr [ebx + 0x44]
    L_4fd421:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x28
        ret
    }
}
RE_HOOK(0x4fd080, fn_4fd080, "83 ec 28 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x78 (eingetragen in text_50.cpp, table_entries_init_5005e0), nur als
// Direktwert erreichbar. Ruft u. a. timer_delete, entries_resolve_type8_pairs_51ca70, timer_add_537610,
// frame_seconds_avg; Texte "[%s]"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4fd430
__declspec(naked) int __cdecl entry_78_message_4fd430(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x1c
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x28]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x38]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0x8
        mov esi, dword ptr [eax + 0x8]
        ja L_4fd6a5
        jz L_4fd4d4
        mov eax, edi
        dec eax
        jz L_4fd47e
        dec eax
        jnz L_4fd809
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4fd809
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
        jmp L_4fd809
    L_4fd47e:
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [esi + 0x8], eax
        push 0x4
        mov edx, dword ptr [ecx]
        push 0x5873a8
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x24], 0x41a00000
        mov dword ptr [esi + 0x30], 0x3ec00000
        mov dword ptr [esi + 0x28], 0x0
        mov dword ptr [esi + 0x2c], 0x3dcccccd
        mov dword ptr [esi + 0x34], 0x1
        jmp L_4fd809
    L_4fd4d4:
        mov eax, dword ptr [esi + 0x34]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4fd809
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x28]
        fst dword ptr [esi + 0x28]
        fcomp dword ptr [esi + 0x2c]
        fnstsw ax
        test ah, 0x1
        jnz L_4fd809
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x28], ebx
        lea edi, dword ptr [esi + 0x54]
        push 0x180a88
        fld dword ptr [eax + 0x44]
        fstp dword ptr [edi]
        fld dword ptr [eax + 0x48]
        fstp dword ptr [esi + 0x58]
        fld dword ptr [eax + 0x4c]
        mov eax, edi
        push ebx
        fstp dword ptr [esi + 0x5c]
        mov ecx, dword ptr [eax]
        push 0x3f333333
        mov dword ptr [esp + 0x1c], ecx
        mov ecx, dword ptr [esi + 0x24]
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], ebx
        mov dword ptr [esp + 0x24], eax
        mov eax, ecx
        push eax
        push eax
        push edx
        push 0x1d
        mov dword ptr [esp + 0x40], ebx
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x4c], ecx
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebx
        jz L_4fd585
        push esi
        push 0x4fd860
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_4fd585:
        mov eax, edi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        mov dword ptr [esp + 0x30], edx
        fild dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        cmp ebx, 0x1
        mov dword ptr [esp + 0x30], edx
        fild dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr [esp + 0x14]
        fadd dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x14]
        jbe L_4fd619
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        mov dword ptr [esp + 0x30], edx
        fild dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr [esp + 0x18]
        fadd dword ptr ds:[0x55c308]
        jmp L_4fd63e
    L_4fd619:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        mov dword ptr [esp + 0x30], edx
        fild dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr ds:[0x55c308]
        fsubr dword ptr [esp + 0x18]
    L_4fd63e:
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c320]
        push 0x180a88
        push 0x0
        push 0x3f333333
        lea edx, dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x3c]
        mov eax, dword ptr [esp + 0x3c]
        push eax
        push eax
        push edx
        push 0x1d
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        test eax, eax
        jz L_4fd692
        push esi
        push 0x4fd860
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_4fd692:
        inc ebx
        cmp ebx, 0x4
        jc L_4fd585
        mov edi, dword ptr [esp + 0x38]
        jmp L_4fd809
    L_4fd6a5:
        mov eax, edi
        sub eax, 0xc13
        jz L_4fd7fa
        dec eax
        jnz L_4fd809
        mov edi, dword ptr [esp + 0x40]
        mov eax, dword ptr [edi + 0xc]
        cmp eax, 0x3
        ja L_4fd7e3
        cmp eax, 0
        je L_4fd6d0
        cmp eax, 1
        je L_4fd712
        cmp eax, 2
        je L_4fd73d
        cmp eax, 3
        je L_4fd7cd
        int 3  // Sprungtabelle 0x4fd834 (4 Einträge), eax vorher geprüft
    L_4fd6d0:
        mov ecx, dword ptr [edi + 0x18]
        lea eax, dword ptr [esp + 0x30]
        push eax
        push 0x569208
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4fd7e3
        fld dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c3f4]
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esi + 0x24], edx
        fsubr dword ptr [esp + 0x30]
        fmul dword ptr ds:[0x55c780]
        fstp dword ptr [esi + 0x30]
        jmp L_4fd7e3
    L_4fd712:
        mov ecx, dword ptr [edi + 0x18]
        lea eax, dword ptr [esp + 0x30]
        push eax
        push 0x569208
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4fd7e3
        mov edx, dword ptr [esp + 0x30]
        mov dword ptr [esi + 0x2c], edx
        jmp L_4fd7e3
    L_4fd73d:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        cmp edx, 0x4
        ja L_4fd7e3
        cmp edx, 0
        je L_4fd75a
        cmp edx, 1
        je L_4fd771
        cmp edx, 2
        je L_4fd788
        cmp edx, 3
        je L_4fd79f
        cmp edx, 4
        je L_4fd7b6
        int 3  // Sprungtabelle 0x4fd844 (5 Einträge), edx vorher geprüft
    L_4fd75a:
        mov edx, dword ptr [esp + 0x3c]
        add edx, 0x44
        push edx
        push 0x310
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4fd7e3
    L_4fd771:
        mov eax, dword ptr [esp + 0x3c]
        add eax, 0x44
        push eax
        push 0x311
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4fd7e3
    L_4fd788:
        mov ecx, dword ptr [esp + 0x3c]
        add ecx, 0x44
        push ecx
        push 0x312
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4fd7e3
    L_4fd79f:
        mov edx, dword ptr [esp + 0x3c]
        add edx, 0x44
        push edx
        push 0x313
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4fd7e3
    L_4fd7b6:
        mov eax, dword ptr [esp + 0x3c]
        add eax, 0x44
        push eax
        push 0x314
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4fd7e3
    L_4fd7cd:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        mov dword ptr [esi + 0x34], 0x0
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4fd7e3:
        mov ecx, dword ptr [edi + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x40]
        add esp, 0x8
        jmp L_4fd809
    L_4fd7fa:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4fd809:
        mov eax, dword ptr [esp + 0x3c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x4c]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x40]
        push edx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1c
        ret
    }
}
RE_HOOK(0x4fd430, entry_78_message_4fd430, "83 ec 1c 53 55 8b 6c 24 28");

// Nachrichtenfunktion des Tabelleneintrags 0x7b (eingetragen in text_50.cpp, table_entries_init_5005e0), nur als
// Direktwert erreichbar. Ruft u. a. frame_seconds_get, frame_seconds_avg, copy3_to_28_53f260,
// pow_slots_call_458ff0_458830; Texte "sprites/effects/plasmaair.pp", "sprites/effects/airexplode7."; 2 Sprungtabellen
// als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x4fd8a0
__declspec(naked) int __cdecl entry_7b_message_4fd8a0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0xc0
        push ebx
        mov ebx, dword ptr [esp + 0xc8]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xdc]
        dec eax
        jz L_4fdea0
        dec eax
        jz L_4fde5b
        sub eax, 0x6
        jnz L_4fe2ad
        mov eax, dword ptr [esi + 0x34]
        xor ebp, ebp
        cmp eax, ebp
        jz L_4fe2ad
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x28]
        fst dword ptr [esi + 0x28]
        fcomp dword ptr [esi + 0x2c]
        fnstsw ax
        test ah, 0x1
        jnz L_4fe2ad
        call dword ptr [frame_seconds_avg]
        fst dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x6c]
        mov eax, dword ptr [esi + 0x80]
        cmp eax, ebp
        fstp dword ptr [esi + 0x6c]
        fld dword ptr [esi + 0x28]
        fsub dword ptr [esi + 0x2c]
        fstp dword ptr [esi + 0x28]
        jz L_4fd92a
        lea ecx, dword ptr [esi + 0x54]
        push ecx
        push eax
        call dword ptr [copy3_to_28_53f260]
        add esp, 0x8
    L_4fd92a:
        mov edx, dword ptr [esi + 0x7c]
        push 0x2
        push edx
        call dword ptr [pow_slots_call_458ff0_458830]
        fld dword ptr [esi + 0x70]
        fsub dword ptr ds:[0x55c344]
        fcomp dword ptr [esi + 0x6c]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L_4fd9a9
        cmp dword ptr [esi + 0x74], ebp
        jnz L_4fd9a9
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        cmp edx, 0x4
        ja L_4fd9a6
        cmp edx, 0
        je L_4fd969
        cmp edx, 1
        je L_4fd974
        cmp edx, 2
        je L_4fd97f
        cmp edx, 3
        je L_4fd98a
        cmp edx, 4
        je L_4fd995
        int 3  // Sprungtabelle 0x4fe2f4 (5 Einträge), edx vorher geprüft
    L_4fd969:
        lea edx, dword ptr [esi + 0x54]
        push edx
        push 0x310
        jmp L_4fd99e
    L_4fd974:
        lea eax, dword ptr [esi + 0x54]
        push eax
        push 0x311
        jmp L_4fd99e
    L_4fd97f:
        lea ecx, dword ptr [esi + 0x54]
        push ecx
        push 0x312
        jmp L_4fd99e
    L_4fd98a:
        lea edx, dword ptr [esi + 0x54]
        push edx
        push 0x313
        jmp L_4fd99e
    L_4fd995:
        lea eax, dword ptr [esi + 0x54]
        push eax
        push 0x314
    L_4fd99e:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4fd9a6:
        mov dword ptr [esi + 0x74], ebp
    L_4fd9a9:
        fld dword ptr [esi + 0x70]
        fadd dword ptr ds:[0x55c358]
        fcomp dword ptr [esi + 0x6c]
        fnstsw ax
        test ah, 0x1
        jz L_4fd9cc
        push ebp
        push ebp
        push 0x2
        push ebx
        mov dword ptr [esi + 0x34], ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4fd9cc:
        fld dword ptr [esi + 0x6c]
        fcomp dword ptr [esi + 0x70]
        fnstsw ax
        test ah, 0x41
        jnz L_4fdc9b
        cmp dword ptr [esi + 0x38], ebp
        jnz L_4fdc9b
        lea edi, dword ptr [esi + 0x54]
        push 0x43fa0000
        mov ecx, edi
        mov ebx, 0x1
        push 0x40e00000
        mov dword ptr [esp + 0x78], 0x41c80000
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x7c], 0x41c80000
        mov dword ptr [esp + 0x90], edx
        lea edx, dword ptr [esp + 0x78]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x84], ebx
        mov dword ptr [esp + 0x98], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x9c], ecx
        call dword ptr [grid_visit_radius_cb4a6060_4a6010]
        add esp, 0xc
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        add edx, 0xa
        mov dword ptr [esp + 0x1c], edx
        fild dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        mov eax, dword ptr [esi + 0x80]
        add edx, 0xa
        cmp eax, ebp
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fstp dword ptr [esp + 0x14]
        jz L_4fda8c
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x80], ebp
    L_4fda8c:
        mov edx, edi
        push 0x180a88
        mov dword ptr [esp + 0x64], 0x3fb33333
        mov dword ptr [esp + 0x68], 0x0
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x58], eax
        mov al, 0xff
        mov ecx, dword ptr [edx + 0x4]
        mov byte ptr [esp + 0x14], al
        mov byte ptr [esp + 0x17], al
        lea eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x60], ecx
        push 0x3f4ccccd
        mov dword ptr [esp + 0x68], edx
        mov edx, dword ptr [esi + 0x14]
        push eax
        lea ecx, dword ptr [esp + 0x64]
        push eax
        push ecx
        push edx
        mov dword ptr [esp + 0x88], 0x3f800000
        mov byte ptr [esp + 0x2d], 0x98
        mov byte ptr [esp + 0x2e], 0x18
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        fld dword ptr [esp + 0x7c]
        fadd dword ptr ds:[0x55c30c]
        add esp, 0x20
        mov edx, dword ptr [esi + 0x14]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x54]
        push 0x180a88
        push eax
        mov eax, dword ptr [esp + 0x1c]
        push 0x3f19999a
        fstp dword ptr [esp + 0x68]
        push eax
        push eax
        push ecx
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov eax, edi
        add esp, 0x20
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x50], 0x3f800000
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x3c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x40], eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        push 0x180888
        idiv ecx
        push ebp
        push 0x3f800000
        add edx, 0x7
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x44]
        fild dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x28]
        push eax
        push eax
        mov eax, dword ptr [esi + 0x18]
        push edx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        mov ecx, edi
        add esp, 0x20
        mov dword ptr [esp + 0xc4], ebx
        mov dword ptr [esp + 0xc0], 0x3f800000
        mov edx, dword ptr [ecx]
        push ebp
        mov dword ptr [esp + 0xb4], edx
        lea edx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        push 0x637
        mov dword ptr [esp + 0xc8], 0x3f333333
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0xd4], 0x42c80000
        mov dword ptr [esp + 0xd8], 0x32
        mov dword ptr [esp + 0xc0], eax
        mov dword ptr [esp + 0xc4], ecx
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        lea eax, dword ptr [edx - 0x1]
        cmp eax, 0x3
        ja L_4fdc93
        cmp eax, 0
        je L_4fdc43
        cmp eax, 1
        je L_4fdc59
        cmp eax, 2
        je L_4fdc6f
        cmp eax, 3
        je L_4fdc85
        int 3  // Sprungtabelle 0x4fe308 (4 Einträge), eax vorher geprüft
    L_4fdc43:
        push edi
        push 0x316
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x38], ebx
        jmp L_4fe2ad
    L_4fdc59:
        push edi
        push 0x317
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x38], ebx
        jmp L_4fe2ad
    L_4fdc6f:
        push edi
        push 0x318
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x38], ebx
        jmp L_4fe2ad
    L_4fdc85:
        push edi
        push 0x319
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4fdc93:
        mov dword ptr [esi + 0x38], ebx
        jmp L_4fe2ad
    L_4fdc9b:
        fld dword ptr [esp + 0x10]
        fmul dword ptr [esi + 0x60]
        lea edi, dword ptr [esi + 0x54]
        push 0x180a88
        mov edx, edi
        push ebp
        fadd dword ptr [edi]
        push 0x3f333333
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esi + 0x64]
        fadd dword ptr [esi + 0x58]
        fstp dword ptr [esi + 0x58]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esi + 0x68]
        fadd dword ptr [esi + 0x5c]
        fstp dword ptr [esi + 0x5c]
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esi + 0x24]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x4c], ecx
        lea ecx, dword ptr [esp + 0x48]
        mov edx, dword ptr [edx + 0x8]
        push eax
        push ecx
        push 0x1d
        mov dword ptr [esp + 0x5c], edx
        mov dword ptr [esp + 0x30], eax
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebp
        jz L_4fdd3e
        push esi
        push 0x4fd860
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_4fdd3e:
        xor ebx, ebx
    L_4fdd40:
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x38], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x3c], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x40], edx
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        mov dword ptr [esp + 0x14], edx
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x38]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        cmp ebx, 0x1
        mov dword ptr [esp + 0x14], edx
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x3c]
        jbe L_4fddd4
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        mov dword ptr [esp + 0x14], edx
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c308]
        jmp L_4fddf9
    L_4fddd4:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x14
        idiv ecx
        mov dword ptr [esp + 0x14], edx
        fild dword ptr [esp + 0x14]
        fmul dword ptr ds:[0x55c3d0]
        fadd dword ptr ds:[0x55c308]
        fsubr dword ptr [esp + 0x40]
    L_4fddf9:
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c320]
        push 0x180a88
        push ebp
        push 0x3f333333
        lea edx, dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x20]
        push eax
        push eax
        push edx
        push 0x1d
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebp
        jz L_4fde4c
        push esi
        push 0x4fd860
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_4fde4c:
        inc ebx
        cmp ebx, 0x4
        jc L_4fdd40
        jmp L_4fe2ad
    L_4fde5b:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4fde70
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_4fde70:
        mov eax, dword ptr [esi + 0x80]
        test eax, eax
        jz L_4fde8d
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x80], 0x0
    L_4fde8d:
        add esi, 0x7c
        push 0x2
        push esi
        call dword ptr [free_array_4588f0]
        add esp, 0x8
        jmp L_4fe2ad
    L_4fdea0:
        xor edi, edi
        push 0x1
        push edi
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi], eax
        mov eax, dword ptr [esp + 0xf0]
        lea ebx, dword ptr [esi + 0x3c]
        lea ebp, dword ptr [esi + 0x48]
        mov edx, dword ptr [eax]
        mov ecx, ebx
        push ebp
        push ebx
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov edx, ebp
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0xfc]
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        call dword ptr [vec3_distance_53c990]
        fmul dword ptr ds:[0x55c8ac]
        add esp, 0x18
        mov dword ptr [esi + 0x24], 0x40800000
        mov dword ptr [esi + 0x30], 0x3d99999a
        mov dword ptr [esi + 0x28], edi
        mov dword ptr [esi + 0x2c], 0x3dcccccd
        mov dword ptr [esi + 0x6c], edi
        fstp dword ptr [esi + 0x70]
        mov dword ptr [esi + 0x74], edi
        mov dword ptr [esi + 0x34], 0x1
        mov dword ptr [esi + 0x38], edi
        call dword ptr [renderer_table]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        push 0x5654f8
        mov edi, eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], ecx
        push 0x41800000
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x48]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x40]
        push ecx
        push edx
        push 0x800
        push eax
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        mov dword ptr [esp + 0x60], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x14], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x5873e8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], ecx
        push 0x41800000
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x48]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x40]
        push ecx
        push edx
        push 0x667
        push eax
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        mov dword ptr [esp + 0x60], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x18], eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x570dd0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea eax, dword ptr [esp + 0x2c]
        push 0x41800000
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x48]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x40]
        push edx
        push eax
        push 0x669
        push ecx
        mov dword ptr [esp + 0x50], 0x3b800000
        mov dword ptr [esp + 0x54], 0x3b800000
        mov dword ptr [esp + 0x5c], 0x3f800000
        mov dword ptr [esp + 0x60], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e780000
        mov dword ptr [esp + 0x4c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x1c], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x565780
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x2c]
        push 0x41800000
        mov dword ptr [esp + 0x38], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x28], 0x3e800000
        mov dword ptr [esp + 0x2c], 0x3e400000
        mov dword ptr [esp + 0x30], 0x3e800000
        mov dword ptr [esp + 0x34], 0x3e400000
        push ecx
        lea edx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x40]
        push eax
        push ecx
        push 0x669
        push edx
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0x20], eax
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x9c]
        rep stosd
        add esp, 0x2c
        xor edi, edi
        push edi
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, ebp
        mov dword ptr [esp + 0xac], 0x3f800000
        mov dword ptr [esp + 0xb0], edi
        mov dword ptr [esp + 0xb4], edi
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0xa4], edi
        mov dword ptr [esp + 0x88], edx
        add eax, 0xc
        mov edx, dword ptr [ecx + 0x4]
        push edi
        mov dword ptr [esp + 0x90], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x94], ecx
        mov edx, dword ptr [eax - 0x4]
        mov dword ptr [esp + 0xa4], eax
        lea eax, dword ptr [esp + 0x84]
        push eax
        mov dword ptr [esp + 0x8c], edx
        mov dword ptr [esp + 0xb0], 0x1
        mov dword ptr [esp + 0x88], 0x4f
        call dword ptr [dispatch_113_49ade0]
        add esp, 0x18
        mov dword ptr [esi + 0x78], eax
        mov dword ptr [esi + 0x80], edi
        push edi
        push 0x1
        push 0xff647dff
        push 0x42200000
        push ebx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        mov dword ptr [esi + 0x80], eax
        lea eax, dword ptr [esi + 0x7c]
        push 0x2
        push eax
        mov dword ptr [eax], edi
        call dword ptr [pow_slots_alloc_458780]
        fld dword ptr [ebp]
        fsub dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x44]
        push ecx
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x4c]
        fld dword ptr [esi + 0x50]
        fsub dword ptr [esi + 0x44]
        fstp dword ptr [esp + 0x50]
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c550]
        add esp, 0x24
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c550]
        mov eax, dword ptr [esp + 0x24]
        lea edx, dword ptr [esi + 0x60]
        add esi, 0x54
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x2c]
        fmul dword ptr ds:[0x55c550]
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx], eax
        fstp dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [ebx]
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [ebx + 0x4]
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 0x4], edx
        mov dword ptr [esi + 0x8], eax
    L_4fe2ad:
        mov edx, dword ptr [esp + 0xdc]
        mov eax, dword ptr [esp + 0xe0]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xf0]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0xe4]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xe4]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc0
        ret
    }
}
RE_HOOK(0x4fd8a0, entry_7b_message_4fd8a0, "81 ec c0 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x84 (eingetragen in text_4f.cpp, table_entry_set_84_4feb80), nur als
// Direktwert erreichbar. Ruft u. a. object_remove_by_key_5391e0, bt_log, sub_402450, list_869d20_add_entry_539020;
// Texte "[SPRITEDEFS]_All_sprite_refe", "[SPRITEDEFS]_Creating_all_sp". naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4fec30
__declspec(naked) int __cdecl entry_84_message_4fec30(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x24
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x30]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        dec eax
        push edi
        jz L_4fec80
        dec eax
        jnz L_5005ad
        add esi, 0xac
        mov edi, 0x2b
    L_4fec5a:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc]
        push eax
        call dword ptr [object_remove_by_key_5391e0]
        add esp, 0x4
        add esi, 0x4
        dec edi
        jnz L_4fec5a
        push 0x587718
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_5005ad
    L_4fec80:
        push 0x5876e8
        call dword ptr [bt_log]
        mov edi, 0x41200000
        add esp, 0x4
        mov dword ptr [esi], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebx, dword ptr [ecx + 0x8]
        push 0x5876c8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov edx, dword ptr [esi]
        mov dword ptr [esp + 0x24], 0x3e100000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e100000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x58], 0x3c800000
        mov dword ptr [esp + 0x5c], 0x3c800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xac], eax
        mov dword ptr [esi + 0x4], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebx, dword ptr [edx + 0x8]
        push 0x5876c8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x24], 0x3e100000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e100000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x58], 0x3c800000
        mov dword ptr [esp + 0x5c], 0x3e980000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xb0], eax
        mov dword ptr [esi + 0x8], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        mov edi, dword ptr [eax + 0x8]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        push 0x5876c8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ecx, dword ptr [esi + 0x8]
        mov dword ptr [esp + 0x24], 0x3e100000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e100000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x58], 0x3c800000
        mov dword ptr [esp + 0x5c], 0x3f140000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov edi, 0x40800000
        add esp, 0x2c
        mov dword ptr [esi + 0xb4], eax
        mov dword ptr [esi + 0xc], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebx, dword ptr [ecx + 0x8]
        push 0x5876a0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xb8], eax
        mov dword ptr [esi + 0x10], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebx, dword ptr [edx + 0x8]
        push 0x587678
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xbc], eax
        mov dword ptr [esi + 0x14], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x587650
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ecx, dword ptr [esi + 0x14]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov edi, 0x41800000
        add esp, 0x2c
        mov dword ptr [esi + 0xc0], eax
        mov dword ptr [esi + 0x18], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebx, dword ptr [ecx + 0x8]
        push 0x5722d8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x38], 0x3f800000
        mov edx, dword ptr [esi + 0x18]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x666
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0x1c], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebx, dword ptr [edx + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x669
        push edx
        mov dword ptr [esp + 0x58], 0x3f000000
        mov dword ptr [esp + 0x5c], 0x3f000000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov ebx, 0x41700000
        add esp, 0x2c
        mov dword ptr [esi + 0xc8], eax
        mov dword ptr [esi + 0x20], ebx
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x587634
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        mov ecx, dword ptr [esi + 0x20]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x668
        push eax
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xcc], eax
        mov dword ptr [esi + 0x24], 0x3f800000
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x574768
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x24]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f000000
        mov dword ptr [esp + 0x54], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xd0], eax
        mov dword ptr [esi + 0x28], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x565780
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e400000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        push edx
        lea eax, dword ptr [esp + 0x40]
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x669
        push edx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xd4], eax
        mov dword ptr [esi + 0x2c], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x574768
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f000000
        mov dword ptr [esp + 0x54], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xd8], eax
        mov dword ptr [esi + 0x30], 0x40800000
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x574768
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x30]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xdc], eax
        mov dword ptr [esi + 0x34], 0x3f800000
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x587618
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov eax, dword ptr [esi + 0x34]
        mov dword ptr [esp + 0x24], 0x3f800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xe0], eax
        mov dword ptr [esi + 0x38], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x587618
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov ecx, dword ptr [esi + 0x38]
        mov dword ptr [esp + 0x24], 0x3f800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f800000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xe4], eax
        mov dword ptr [esi + 0x3c], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        mov ebp, dword ptr [ecx + 0x8]
        lea edx, dword ptr [esp + 0x14]
        push edx
        push 0x5875f8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x3c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xe8], eax
        mov dword ptr [esi + 0x40], ebx
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x5875d4
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov eax, dword ptr [esi + 0x40]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x670
        push edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xec], eax
        mov dword ptr [esi + 0x44], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x5875b0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x3c], 0x0
        mov ecx, dword ptr [esi + 0x44]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e7e03f8
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xf0], eax
        mov dword ptr [esi + 0x48], 0x40000000
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x48]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x58], 0x3f000000
        mov dword ptr [esp + 0x5c], 0x3f000000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xf4], eax
        mov dword ptr [esi + 0x4c], 0x40000000
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x28], 0x3f000000
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [esp + 0x28]
        mov eax, dword ptr [esi + 0x4c]
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x668
        push edx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xf8], eax
        mov dword ptr [esi + 0x50], 0x40000000
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x561044
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov ecx, dword ptr [esi + 0x50]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x668
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f000000
        mov dword ptr [esp + 0x50], 0x3f000000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0xfc], eax
        mov dword ptr [esi + 0x54], ebx
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x587590
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x54]
        mov dword ptr [esp + 0x24], 0x3f800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], ecx
        push edx
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x3c], 0x3f800000
        push eax
        lea ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x670
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x100], eax
        mov dword ptr [esi + 0x58], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x565190
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esp + 0x24], 0x3e140000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e140000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x667
        push edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f100000
        mov dword ptr [esp + 0x50], 0x3f5e0000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x104], eax
        mov dword ptr [esi + 0x5c], ebx
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x565190
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov ecx, dword ptr [esi + 0x5c]
        mov dword ptr [esp + 0x24], 0x3e400000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e400000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x48], 0x3f700000
        mov dword ptr [esp + 0x4c], 0x3f800000
        push 0x668
        push eax
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x108], eax
        mov dword ptr [esi + 0x60], 0x40a00000
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x565190
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x60]
        mov dword ptr [esp + 0x24], 0x3e140000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e140000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x667
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f100000
        mov dword ptr [esp + 0x50], 0x3f5e0000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x10c], eax
        mov dword ptr [esi + 0x64], 0x40800000
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x565348
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x110], eax
        mov dword ptr [esi + 0x68], 0x40e00000
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        mov ebp, dword ptr [eax + 0x8]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        push 0x58756c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov ecx, dword ptr [esi + 0x68]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x114], eax
        mov dword ptr [esi + 0x6c], 0x40800000
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x58754c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x6c]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x668
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x118], eax
        mov dword ptr [esi + 0x70], 0x3f800000
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x587530
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov ecx, dword ptr [esi + 0x70]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x669
        push eax
        mov dword ptr [esp + 0x58], 0x3f000000
        mov dword ptr [esp + 0x5c], 0x3e800000
        mov dword ptr [esp + 0x50], 0x3f400000
        mov dword ptr [esp + 0x54], 0x3f000000
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3e800000
        mov dword ptr [esp + 0x4c], 0x3e800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x11c], eax
        mov dword ptr [esi + 0x74], ebx
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x58750c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x74]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x667
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x120], eax
        mov dword ptr [esi + 0x78], edi
        call dword ptr [renderer_table]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        push 0x565210
        mov ebp, eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x24], 0x3eaaaaab
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e4ccccd
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x2c], eax
        mov edx, dword ptr [esi + 0x78]
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x800
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x124], eax
        mov dword ptr [esi + 0x7c], edi
        call dword ptr [renderer_table]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        push 0x5654f8
        mov ebp, eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x30], ecx
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x800
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x128], eax
        mov dword ptr [esi + 0x80], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x5874f0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov eax, dword ptr [esi + 0x80]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3f800000
        push edx
        lea eax, dword ptr [esp + 0x40]
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x666
        push edx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x12c], eax
        mov dword ptr [esi + 0x84], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x570dd0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov edx, dword ptr [esi + 0x84]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x669
        push ecx
        mov dword ptr [esp + 0x58], 0x3b800000
        mov dword ptr [esp + 0x5c], 0x3b800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e780000
        mov dword ptr [esp + 0x4c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x130], eax
        mov dword ptr [esi + 0x88], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x56ae8c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov eax, dword ptr [esi + 0x88]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x666
        push edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x134], eax
        mov dword ptr [esi + 0x8c], ebx
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebx, dword ptr [eax + 0x8]
        push 0x5874d0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov ecx, dword ptr [esi + 0x8c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x667
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x138], eax
        mov dword ptr [esi + 0x90], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebx, dword ptr [ecx + 0x8]
        push 0x5874b0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esi + 0x90]
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x667
        push edx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e780000
        mov dword ptr [esp + 0x4c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x13c], eax
        mov dword ptr [esi + 0x94], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov ebx, dword ptr [eax + 0x8]
        push 0x587490
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov edx, dword ptr [esi + 0x94]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x667
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e780000
        mov dword ptr [esp + 0x4c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x140], eax
        mov dword ptr [esi + 0x98], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebx, dword ptr [edx + 0x8]
        push 0x587470
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov ecx, dword ptr [esi + 0x98]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x667
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e780000
        mov dword ptr [esp + 0x4c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x144], eax
        mov dword ptr [esi + 0x9c], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esp + 0x10]
        push 0x1
        push edx
        mov ebx, dword ptr [ecx + 0x8]
        push 0x587450
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esi + 0x9c]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x24], 0x3e800000
        mov dword ptr [esp + 0x28], 0x3e800000
        mov dword ptr [esp + 0x2c], 0x3e780000
        mov dword ptr [esp + 0x30], 0x3e780000
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x667
        push edx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x148], eax
        mov dword ptr [esi + 0xa0], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x5873e8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov edx, dword ptr [esi + 0xa0]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x48]
        push edx
        push eax
        push 0x667
        push ecx
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e780000
        mov dword ptr [esp + 0x4c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        mov edi, 0x3f800000
        add esp, 0x2c
        mov dword ptr [esi + 0x14c], eax
        mov dword ptr [esi + 0xa4], edi
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebx, dword ptr [edx + 0x8]
        push 0x587434
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esi + 0xa4]
        mov ecx, edi
        mov edx, edi
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        lea ecx, dword ptr [esp + 0x2c]
        push eax
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x40], edi
        mov dword ptr [esp + 0x44], edi
        mov dword ptr [esp + 0x30], edi
        mov dword ptr [esp + 0x34], edi
        push eax
        lea ecx, dword ptr [esp + 0x4c]
        mov edx, dword ptr [esp + 0x30]
        push ecx
        push 0x666
        push edx
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x150], eax
        mov dword ptr [esi + 0xa8], edi
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x587414
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov ecx, dword ptr [esi + 0xa8]
        mov dword ptr [esp + 0x24], 0x3f800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f800000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0x154], eax
        add esp, 0x2c
        mov dword ptr ds:[0x5bb148], esi
    L_5005ad:
        mov edx, dword ptr [esp + 0x40]
        mov eax, dword ptr [esp + 0x44]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x48]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x48]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    }
}
RE_HOOK(0x4fec30, entry_84_message_4fec30, "8b 44 24 04 83 ec 24");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_50.cpp, table_entry_init_id83_500990).
// Ruft u. a. input_dispatch, timer_delete, bt_log, entries_resolve_type8_pairs_51ca70; Texte "C1M2SS1_killed!",
// "Computer". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x500c90
__declspec(naked) int __cdecl fn_500c90() {
    __asm {
        sub esp, 0x68
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x74]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x84]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_500fe6
        jz L_500f72
        mov eax, edi
        dec eax
        jz L_500d71
        dec eax
        jnz L_50107a
        lea ebx, dword ptr [esi + 0x14]
        mov edi, 0x3
    L_500cd2:
        mov ecx, dword ptr [ebx]
        push 0x0
        push 0x0
        push 0x31b
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        add ebx, 0x4
        dec edi
        jnz L_500cd2
        mov dword ptr [esp + 0x10], 0x442f0000
        mov dword ptr [esp + 0x14], 0x442f0000
        mov dword ptr [esp + 0x18], 0x41400000
        lea edi, dword ptr [esi + 0x14]
        mov ebx, 0x3
    L_500d12:
        fld dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c358]
        mov ecx, dword ptr [edi]
        lea eax, dword ptr [esp + 0x10]
        push 0x0
        push eax
        push 0x266
        fstp dword ptr [esp + 0x1c]
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        add edi, 0x4
        dec ebx
        jnz L_500d12
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_500d58
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_500d58:
        push 0x587800
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x88]
        add esp, 0x4
        jmp L_50107a
    L_500d71:
        mov eax, dword ptr [esp + 0x88]
        mov ecx, dword ptr [esp + 0x8c]
        mov dword ptr [esi + 0xc], eax
        push 0x1
        mov edx, dword ptr [ecx]
        push 0x5877b0
        push eax
        mov dword ptr [esi + 0x10], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        add esp, 0x1c
        mov dword ptr [esi], eax
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, eax
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x48]
        rep stosd
        mov ecx, dword ptr [esi + 0xc]
        mov dword ptr [esp + 0x58], eax
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x74], eax
        mov dword ptr [esp + 0x78], 0x3f800000
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x6c], eax
        mov eax, dword ptr [edx + 0x8]
        add edx, 0xc
        push 0x5877f8
        push ecx
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x78], 0x1
        mov dword ptr [esp + 0x6c], 0x0
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x64], 0x0
        mov dword ptr [esp + 0x70], edx
        mov dword ptr [esp + 0x50], 0x1a
        call dword ptr [table_entry_by_name_51bb70]
        lea edx, dword ptr [esp + 0x50]
        push 0x0
        push edx
        mov ebx, eax
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        mov ebp, 0x8
        push 0x0
        mov eax, dword ptr [edi + 0xc4]
        mov edx, dword ptr [eax + 0x7c]
        and dl, 0x7f
        mov dword ptr [eax + 0x7c], edx
        mov eax, dword ptr [edi + 0xc4]
        mov ecx, dword ptr [eax + 0x7c]
        or ecx, ebp
        mov dword ptr [eax + 0x7c], ecx
        mov eax, dword ptr [esi + 0x10]
        mov ecx, dword ptr [edi + 0xc8]
        add eax, 0x44
        push eax
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x40]
        mov dword ptr [ebx + 0x90], edi
        and edx, 0xfffffffc
        push 0x5877f0
        or edx, 0x4
        mov dword ptr [ebx + 0x40], edx
        mov eax, dword ptr [esi + 0xc]
        push eax
        mov dword ptr [esi + 0x14], edi
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, eax
        lea ecx, dword ptr [esp + 0x70]
        push 0x0
        push ecx
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        add esp, 0x40
        mov eax, dword ptr [edi + 0xc4]
        push 0x0
        mov ecx, dword ptr [eax + 0x7c]
        and cl, 0x7f
        mov dword ptr [eax + 0x7c], ecx
        mov eax, dword ptr [edi + 0xc4]
        mov edx, dword ptr [eax + 0x7c]
        or edx, ebp
        mov dword ptr [eax + 0x7c], edx
        mov edx, dword ptr [esi + 0x10]
        mov eax, dword ptr [edi + 0xc8]
        add edx, 0x44
        push edx
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x40]
        mov dword ptr [ebx + 0x90], edi
        and ecx, 0xfffffffc
        push 0x5877e8
        or ecx, 0x4
        mov dword ptr [ebx + 0x40], ecx
        mov edx, dword ptr [esi + 0xc]
        push edx
        mov dword ptr [esi + 0x18], edi
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, eax
        lea eax, dword ptr [esp + 0x50]
        push 0x0
        push eax
        call dword ptr [dispatch_113_49ade0]
        mov edi, eax
        push 0x0
        mov eax, dword ptr [edi + 0xc4]
        mov edx, dword ptr [eax + 0x7c]
        and dl, 0x7f
        mov dword ptr [eax + 0x7c], edx
        mov eax, dword ptr [edi + 0xc4]
        mov ecx, dword ptr [eax + 0x7c]
        or ecx, ebp
        mov dword ptr [eax + 0x7c], ecx
        mov ecx, dword ptr [esi + 0x10]
        mov edx, dword ptr [edi + 0xc8]
        add ecx, 0x44
        push ecx
        push 0x13
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x40]
        mov ebp, dword ptr [esp + 0xac]
        and al, 0xfc
        add esp, 0x30
        or al, 0x4
        mov dword ptr [ebx + 0x90], edi
        mov dword ptr [ebx + 0x40], eax
        mov dword ptr [esi + 0x1c], edi
        mov edi, dword ptr [esp + 0x84]
        jmp L_50107a
    L_500f72:
        mov ecx, dword ptr [esi + 0xc]
        push 0x5877f8
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        mov ebx, 0xfffffffb
        and edx, ebx
        xor edi, edi
        mov dword ptr [eax + 0x40], edx
        mov dword ptr [eax + 0x90], edi
        mov edx, dword ptr [esi + 0xc]
        push 0x5877f0
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], edi
        and ecx, ebx
        push 0x5877e8
        mov dword ptr [eax + 0x40], ecx
        mov eax, dword ptr [esi + 0xc]
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        push edi
        push edi
        and ecx, ebx
        push 0x2
        push ebp
        mov dword ptr [eax + 0x40], ecx
        mov dword ptr [eax + 0x90], edi
        call dword ptr [message_queue_add_norc_5381f0]
        mov edi, dword ptr [esp + 0xac]
        add esp, 0x28
        jmp L_50107a
    L_500fe6:
        cmp edi, 0xc14
        jnz L_50107a
        mov ebx, dword ptr [esp + 0x8c]
        mov eax, dword ptr [ebx + 0xc]
        test eax, eax
        jnz L_501069
        mov eax, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [esp + 0x24]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x56c64c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        call dword ptr [state_name_index_434410]
        lea edx, dword ptr [esp + 0x38]
        mov esi, eax
        push edx
        call dword ptr [state_name_index_434410]
        add esp, 0x18
        test esi, esi
        jl L_50105c
        test eax, eax
        jl L_50105c
        push eax
        mov eax, dword ptr [esp + 0x8c]
        push esi
        push 0x319
        mov ecx, dword ptr [eax + 0x90]
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_50105c:
        push 0x5877d0
        call dword ptr [bt_log]
        add esp, 0x4
    L_501069:
        mov eax, dword ptr [ebx + 0x18]
        push eax
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_50107a:
        mov edx, dword ptr [esp + 0x88]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x98]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x8c]
        push ecx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x68
        ret
    }
}
RE_HOOK(0x500c90, fn_500c90, "83 ec 68 53 55 8b 6c 24 74");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_50.cpp, table_entry_init_id44_502410).
// Ruft u. a. send_11a_49ad60, global_5b7ec4_get, message_queue_add_norc_5381f0, bt_log; Texte
// "C1M5[SS4]:_kill_engineer[%d]", "C1M5[SS4]:_kill_civilian[%d]"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x5028d0
__declspec(naked) int __cdecl fn_5028d0() {
    __asm {
        sub esp, 0x54
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x60]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x70]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0xc13
        mov esi, dword ptr [eax + 0x8]
        ja L_502c6f
        jz L_502bc3
        mov eax, edi
        dec eax
        jz L_5029a9
        dec eax
        jnz L_502d79
        xor ebx, ebx
        lea edi, dword ptr [esi + 0x10]
    L_50290c:
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_50293f
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov edx, dword ptr [edi]
        push edx
        push ebx
        push 0x5881e0
        call dword ptr [bt_log]
        add esp, 0x1c
    L_50293f:
        inc ebx
        add edi, 0x4
        cmp ebx, 0x3
        jl L_50290c
        xor edi, edi
        add esi, 0x1c
    L_50294d:
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_502980
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov ecx, dword ptr [esi]
        push ecx
        push edi
        push 0x5881b8
        call dword ptr [bt_log]
        add esp, 0x1c
    L_502980:
        inc edi
        add esi, 0x4
        cmp edi, 0x2
        jl L_50294d
        push 0x5881a4
        mov dword ptr ds:[0x5bb158], 0x0
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x74]
        add esp, 0x4
        jmp L_502d79
    L_5029a9:
        mov eax, dword ptr [esp + 0x74]
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr ds:[0x5bb158], ebp
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edx]
        push 0x4
        push 0x588060
        push eax
        mov dword ptr [esi + 0xc], ecx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        mov ecx, dword ptr [ebp + 0x14]
        lea edx, dword ptr [esp + 0x1c]
        lea eax, dword ptr [esp + 0x74]
        push edx
        push eax
        push ecx
        call dword ptr [obj_inner_get_14_18_51cb40]
        mov edx, dword ptr [esi + 0x8]
        mov edi, dword ptr [esp + 0x80]
        push 0x56ee70
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, eax
        mov eax, dword ptr [edi]
        push eax
        mov dword ptr [esi + 0x10], eax
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x24], eax
        mov eax, dword ptr [ebx + 0x40]
        and al, 0xfc
        add esp, 0x1c
        or al, 0x4
        sub esp, 0x8
        mov dword ptr [ebx + 0x40], eax
        mov ecx, dword ptr [esi + 0x24]
        mov dword ptr [ebx + 0x90], ecx
        mov eax, dword ptr [esi + 0x24]
        sub esp, 0x8
        fld dword ptr [eax + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [eax + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp]
        push 0x588174
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x8]
        push 0x56ee68
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, eax
        mov eax, dword ptr [edi + 0x4]
        push eax
        mov dword ptr [esi + 0x14], eax
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [ebx + 0x40]
        and al, 0xfc
        add esp, 0x20
        or al, 0x4
        sub esp, 0x8
        mov dword ptr [ebx + 0x40], eax
        mov ecx, dword ptr [esi + 0x28]
        mov dword ptr [ebx + 0x90], ecx
        mov eax, dword ptr [esi + 0x28]
        sub esp, 0x8
        fld dword ptr [eax + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [eax + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp]
        push 0x588144
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x8]
        push 0x56ee60
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov edi, dword ptr [edi + 0x8]
        mov ebx, eax
        mov dword ptr [esi + 0x18], edi
        push edi
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x2c], eax
        mov eax, dword ptr [ebx + 0x40]
        and al, 0xfc
        add esp, 0x20
        or al, 0x4
        sub esp, 0x8
        mov dword ptr [ebx + 0x40], eax
        mov ecx, dword ptr [esi + 0x2c]
        mov dword ptr [ebx + 0x90], ecx
        mov eax, dword ptr [esi + 0x2c]
        sub esp, 0x8
        fld dword ptr [eax + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [eax + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp]
        push 0x588114
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x8]
        mov ebx, dword ptr [esp + 0x2c]
        push 0x588108
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov edi, eax
        mov eax, dword ptr [ebx]
        push eax
        mov dword ptr [esi + 0x1c], eax
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x30], eax
        mov eax, dword ptr [edi + 0x40]
        and al, 0xfc
        add esp, 0x20
        or al, 0x4
        sub esp, 0x8
        mov dword ptr [edi + 0x40], eax
        mov ecx, dword ptr [esi + 0x30]
        mov dword ptr [edi + 0x90], ecx
        mov eax, dword ptr [esi + 0x30]
        sub esp, 0x8
        fld dword ptr [eax + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [eax + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp]
        push 0x5880d8
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x8]
        push 0x5880cc
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, dword ptr [ebx + 0x4]
        mov edi, eax
        push ebx
        mov dword ptr [esi + 0x20], ebx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x34], eax
        mov eax, dword ptr [edi + 0x40]
        and al, 0xfc
        add esp, 0x20
        or al, 0x4
        sub esp, 0x8
        mov dword ptr [edi + 0x40], eax
        mov ecx, dword ptr [esi + 0x34]
        mov dword ptr [edi + 0x90], ecx
        mov esi, dword ptr [esi + 0x34]
        sub esp, 0x8
        fld dword ptr [esi + 0x28]
        fstp qword ptr [esp + 0x10]
        fld dword ptr [esi + 0x24]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp]
        push 0x58809c
        call dword ptr [bt_log]
        mov edi, dword ptr [esp + 0x8c]
        add esp, 0x1c
        jmp L_502d79
    L_502bc3:
        mov edx, dword ptr [esi + 0x8]
        push 0x56ee70
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ebx, dword ptr [eax + 0x40]
        mov edi, 0xfffffffb
        and ebx, edi
        push 0x56ee68
        mov dword ptr [eax + 0x40], ebx
        xor ebx, ebx
        mov dword ptr [eax + 0x90], ebx
        mov eax, dword ptr [esi + 0x8]
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], ebx
        and ecx, edi
        push 0x56ee60
        mov dword ptr [eax + 0x40], ecx
        mov ecx, dword ptr [esi + 0x8]
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], ebx
        and edx, edi
        push 0x588108
        mov dword ptr [eax + 0x40], edx
        mov edx, dword ptr [esi + 0x8]
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x90], ebx
        and ecx, edi
        push 0x5880cc
        mov dword ptr [eax + 0x40], ecx
        mov eax, dword ptr [esi + 0x8]
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [eax + 0x40]
        push ebx
        push ebx
        and ecx, edi
        push 0x2
        push ebp
        mov dword ptr [eax + 0x40], ecx
        mov dword ptr [eax + 0x90], ebx
        call dword ptr [message_queue_add_norc_5381f0]
        mov edi, dword ptr [esp + 0xa8]
        add esp, 0x38
        jmp L_502d79
    L_502c6f:
        cmp edi, 0xc14
        jnz L_502d79
        mov ebx, dword ptr [esp + 0x78]
        mov eax, dword ptr [ebx + 0xc]
        cmp eax, 0x3
        ja L_502d68
        cmp eax, 0
        je L_502c92
        cmp eax, 1
        je L_502d06
        cmp eax, 2
        je L_502d3f
        cmp eax, 3
        je L_502d51
        int 3  // Sprungtabelle 0x502da8 (4 Einträge), eax vorher geprüft
    L_502c92:
        mov eax, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [esp + 0x3c]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push 0x56c64c
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_502cf7
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        call dword ptr [state_name_index_427880]
        lea edx, dword ptr [esp + 0x40]
        mov esi, eax
        push edx
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_502cf7
        test eax, eax
        jl L_502cf7
        mov ecx, dword ptr [esp + 0x74]
        mov ecx, dword ptr [ecx + 0x90]
        test ecx, ecx
        jz L_502cf7
        mov edx, dword ptr [ecx + 0xcc]
        push eax
        push esi
        push 0x27e
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_502cf7:
        push 0x587940
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_502d68
    L_502d06:
        push 0x587928
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x78]
        add esp, 0x4
        mov edx, dword ptr [eax + 0x40]
        and edx, 0xfffffffb
        mov dword ptr [eax + 0x40], edx
        mov eax, dword ptr [eax + 0x90]
        test eax, eax
        jz L_502d68
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        jmp L_502d65
    L_502d3f:
        mov eax, dword ptr [ebp + 0x14]
        push 0x0
        push eax
        call dword ptr [field30_exchangef_51cbf0]
        fstp st
        add esp, 0x8
        jmp L_502d68
    L_502d51:
        push 0x0
        push 0x0
        push 0x93b
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
    L_502d65:
        add esp, 0x10
    L_502d68:
        mov ecx, dword ptr [ebx + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
    L_502d79:
        mov eax, dword ptr [esp + 0x74]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x84]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x78]
        push edx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    }
}
RE_HOOK(0x5028d0, fn_5028d0, "83 ec 54 53 55 8b 6c 24 60");
