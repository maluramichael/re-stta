// Nachbauten aus Welle 24, Paket 6 (0x4759f0 bis 0x497f50): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const global_5b1908_get = re::orig<int __cdecl()>(0x402d40);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const names_lists_create_403610 =
    re::orig<void* __cdecl(int p1, int p2, void* p3, uint8_t* p4, int p5, int count)>(0x403610);
auto* const names_lists_free_403730 = re::orig<int __cdecl(void* s)>(0x403730);
auto* const list_destroy_all_4053f0 = re::orig<int __cdecl(void* list)>(0x4053f0);
auto* const view_point_offset_405500 = re::orig<int __cdecl(void* a, float* b)>(0x405500);
auto* const find_next_by_key_405590 = re::orig<void* __cdecl(int, int)>(0x405590);
auto* const send_235_42df10 = re::orig<int __cdecl(void*, int, int, int, int)>(0x42df10);
auto* const field8_of_field2c_of_dispatch_43fb00 = re::orig<int __cdecl()>(0x43fb00);
auto* const foreach_others_collect_43fb90 = re::orig<int __cdecl(int, int, int)>(0x43fb90);
auto* const path_name_collect_43fbd0 = re::orig<int __cdecl(int, void*, int)>(0x43fbd0);
auto* const shell_pow_spawn_5_452320 = re::orig<int __cdecl(int* p)>(0x452320);
auto* const obj_init_free_slot_452350 = re::orig<int __cdecl(void*, void*)>(0x452350);
auto* const arc_move_update_all_452390 = re::orig<int __cdecl(float* p)>(0x452390);
auto* const free_field4_array5_4523c0 = re::orig<int __cdecl(uint8_t* p)>(0x4523c0);
auto* const pow_slots_alloc_458780 = re::orig<int __cdecl(int* pp, unsigned count)>(0x458780);
auto* const pow_slots_call_458ff0_458830 = re::orig<int __cdecl(int* p, unsigned n)>(0x458830);
auto* const pow_slots_call_459260_458870 = re::orig<int __cdecl(int* p, unsigned n)>(0x458870);
auto* const free_array_4588f0 = re::orig<int __cdecl(void** pp, uint32_t n)>(0x4588f0);
auto* const child_quads_update_477150 = re::orig<void __cdecl(void* obj, void* o)>(0x477150);
auto* const child_quads_update_4774b0 = re::orig<void __cdecl(void* obj, void* o)>(0x4774b0);
auto* const view_ahead_hit_flag20_477d70 = re::orig<void __cdecl(void* p)>(0x477d70);
auto* const view_ahead_hit_flag40_477e60 = re::orig<void __cdecl(void* p)>(0x477e60);
auto* const aim_track_target_477f50 = re::orig<int __cdecl(void* p)>(0x477f50);
auto* const follow_heading_anim_478fb0 = re::orig<void __cdecl(void* p)>(0x478fb0);
auto* const effect_spawn_479370 = re::orig<int __cdecl(void*)>(0x479370);
auto* const nodes_destroy_479a00 = re::orig<int __cdecl(void* p)>(0x479a00);
auto* const screen_nodes_create_479a40 = re::orig<int __cdecl(void* p)>(0x479a40);
auto* const input_dispatch_14_479fe0 = re::orig<int __cdecl(uint32_t)>(0x479fe0);
auto* const timed_state_init_47a000 = re::orig<void __cdecl(void* src, void* obj)>(0x47a000);
auto* const timed_state_3_begin_47a120 = re::orig<int __cdecl(void* /*unbenutzt*/, void* obj)>(0x47a120);
auto* const load_cursor_sprites_47a190 = re::orig<int __cdecl(void* p)>(0x47a190);
auto* const tooltip_boxes_load_47a2a0 = re::orig<int __cdecl(void* obj)>(0x47a2a0);
auto* const call_47a170_47a510 = re::orig<int __cdecl(int a)>(0x47a510);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const swap_5b1cd4_47a540 = re::orig<int __cdecl(int)>(0x47a540);
auto* const swap_5b1eb0_resort_47a560 = re::orig<int __cdecl(int v)>(0x47a560);
auto* const list_filter_copy_47a5f0 = re::orig<int __cdecl(void* a, void* b)>(0x47a5f0);
auto* const list_expire_47a670 = re::orig<void __cdecl(void* p)>(0x47a670);
auto* const value_class_47a6f0 = re::orig<int __cdecl(void* p)>(0x47a6f0);
auto* const set_value_by_class_47a730 = re::orig<void __cdecl(void* p, int cls)>(0x47a730);
auto* const dispatch_614_47a770 = re::orig<int __cdecl(void* p)>(0x47a770);
auto* const list_collect_flag23_47a860 = re::orig<int __cdecl(void* a)>(0x47a860);
auto* const list_find_by_8_47a8b0 = re::orig<void* __cdecl(void* p, int v)>(0x47a8b0);
auto* const list_value_by_obj_10_47a8f0 = re::orig<int __cdecl(void* p, int v)>(0x47a8f0);
auto* const cluster_groups_47a930 = re::orig<int __cdecl(void* a)>(0x47a930);
auto* const collect_cluster_dispatch_47ab10 = re::orig<int __cdecl(void* p)>(0x47ab10);
auto* const clamp_float_47b3f0 = re::orig<void __cdecl(float* p, float lo, float hi)>(0x47b3f0);
auto* const list_avg_vec3_47bb20 = re::orig<int __cdecl(void* a, float* out)>(0x47bb20);
auto* const move_by_angle_47bc50 = re::orig<void __cdecl(float d, void* o)>(0x47bc50);
auto* const move_by_angle_47bca0 = re::orig<void __cdecl(float len, void* p)>(0x47bca0);
auto* const float_range_wrap_47bce0 = re::orig<void __cdecl(float* p)>(0x47bce0);
auto* const frame_seconds_capped = re::orig<float __cdecl()>(0x47bd30);
auto* const orbit_target_offset_47bd50 = re::orig<void __cdecl(void* p, float* out)>(0x47bd50);
auto* const camera_apply_view_47be00 = re::orig<void* __cdecl(void* p)>(0x47be00);
auto* const camera_update_47bfa0 = re::orig<void __cdecl(void* cam)>(0x47bfa0);
auto* const sub_47c8b0 = re::orig<int __cdecl(void*, int, int, int)>(0x47c8b0);
auto* const st_user_input_47ca70 = re::orig<int __cdecl(uint32_t* /*st*/, void* /*input*/)>(0x47ca70);
auto* const state_flag1_clear_dispatch_47dec0 = re::orig<int __cdecl(void* p)>(0x47dec0);
auto* const input_update_47ed40 = re::orig<int __cdecl(void*, void*)>(0x47ed40);
auto* const screen_ray_query_47eed0 = re::orig<int __cdecl(int x, int y)>(0x47eed0);
auto* const copy_pos_47efe0 = re::orig<void* __cdecl(void* p)>(0x47efe0);
auto* const drag_rect_draw_47f250 = re::orig<int __cdecl(void*)>(0x47f250);
auto* const set_flag40_slots_480d10 = re::orig<int __cdecl()>(0x480d10);
auto* const vec3_from_scale_481300 = re::orig<void* __cdecl(void* m, float a, float b, float* out)>(0x481300);
auto* const text_lines_format_at_481a40 = re::orig<int __cdecl(int, int, const char*, int)>(0x481a40);
auto* const text_lines_append_481a80 = re::orig<int __cdecl(void* lines, const char* fmt, ...)>(0x481a80);
auto* const global_5d2220_get = re::orig<int __cdecl()>(0x481b60);
auto* const init_entry_by_mode_481bc0 = re::orig<int __cdecl(uint32_t* p, const uint32_t* q, uint32_t flags)>(0x481bc0);
auto* const unlink_clear_bits_481d20 = re::orig<int __cdecl(int a, void* p)>(0x481d20);
auto* const dialog_93_485260 = re::orig<int __cdecl(int a, int b)>(0x485260);
auto* const dlg_axis_values_validate_4852b0 = re::orig<int __cdecl(HWND dlg, float* vals)>(0x4852b0);
auto* const ai_edit_node_save_registry_485b40 = re::orig<int __cdecl(void*)>(0x485b40);
auto* const ai_edit_node_load_registry_485d00 = re::orig<int __cdecl(int, int, int, int)>(0x485d00);
auto* const dlg_flags_check_485f80 = re::orig<int __cdecl(HWND h, void* p)>(0x485f80);
auto* const dlg_set_text_433 = re::orig<BOOL __cdecl(HWND dlg, void* p)>(0x486030);
auto* const dlg_get_text_433 = re::orig<UINT __cdecl(HWND dlg, void* p)>(0x486050);
auto* const dlg_flags_read_486070 = re::orig<UINT __cdecl(HWND h, void* p)>(0x486070);
auto* const dialog_91_486130 = re::orig<int __cdecl(int a, int b, int c)>(0x486130);
auto* const binding_dialog_apply_486280 = re::orig<int __cdecl(HWND dlg, uint32_t* binding)>(0x486280);
auto* const placement_dlg_apply_fields_486430 = re::orig<int __cdecl(HWND /*dlg*/, void* /*entry*/)>(0x486430);
auto* const placement_file_export_4876c0 = re::orig<int __cdecl(const char* mission)>(0x4876c0);
auto* const placement_file_import_487a90 = re::orig<int __cdecl(const char* /*mission*/)>(0x487a90);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, const char*)>(0x488110);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, int)>(0x488dc0);
auto* const tree_build_24_489ed0 = re::orig<int __cdecl(void*)>(0x489ed0);
auto* const tree_build_1c_48a080 = re::orig<int __cdecl(void*)>(0x48a080);
auto* const fn_48a240 = re::orig<int __cdecl(void*)>(0x48a240);
auto* const field24_nonzero_48abf0 = re::orig<int __cdecl(void*, void* p)>(0x48abf0);
auto* const obj_link_pair_48ad00 = re::orig<int __cdecl(void*, void*, void*)>(0x48ad00);
auto* const heap_graph_reset_48b7b0 = re::orig<void* __cdecl(uint8_t* a)>(0x48b7b0);
auto* const links_copy_to_48b890 = re::orig<void* __cdecl(int self, void* b, void* list)>(0x48b890);
auto* const link_remove_48b950 = re::orig<int __cdecl(int, void* a, void* b)>(0x48b950);
auto* const list_remove_item_48b9e0 = re::orig<int __cdecl(int p, int q)>(0x48b9e0);
auto* const link_split_48ba70 = re::orig<void* __cdecl(int self, void* b, void* c, void* d, int e)>(0x48ba70);
auto* const link_find_or_create_48bb40 = re::orig<void* __cdecl(void* self, void* la, void* lb, void* src)>(0x48bb40);
auto* const graph_node_find_or_add_48bc80 = re::orig<void* __cdecl(void*, const void*, void*, uint32_t)>(0x48bc80);
auto* const fn_48c240 = re::orig<int __cdecl(int, void*, const char*)>(0x48c240);
auto* const graph_renumber_by_type_48c4a0 = re::orig<int __cdecl(uint8_t* g)>(0x48c4a0);
auto* const network_file_write_48c5d0 =
    re::orig<int __cdecl(int /*unbenutzt*/, uint8_t* g, const char* path)>(0x48c5d0);
auto* const graph_pick_nearest_48d660 =
    re::orig<int __cdecl(uint8_t* g, const float* o, const float* d, float r, int, int, const float* max_dist,
                         uint8_t** out_node, uint8_t** out_link)>(0x48d660);
auto* const foreach_unvisited_48d810 = re::orig<void __cdecl()>(0x48d810);
auto* const list_foreach_48d900 = re::orig<void __cdecl()>(0x48d900);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, int, void*, void*)>(0x48d950);
auto* const timer_accumulate_490d30 = re::orig<int __cdecl(int a, void* p)>(0x490d30);
auto* const timer_accum_over_490d90 = re::orig<int __cdecl(void* t)>(0x490d90);
auto* const fn_490dc0 = re::orig<void __cdecl(int a, void* p)>(0x490dc0);
auto* const effect_grids_draw_491120 = re::orig<void __cdecl(void* obj, void* l)>(0x491120);
auto* const drum_explode_spawn_491300 = re::orig<int __cdecl(uint8_t* owner, const float* pos, int burning)>(0x491300);
auto* const dispatch_a13_4918e0 = re::orig<void* __cdecl(const void*, int)>(0x4918e0);
auto* const dispatch_a14_491910 = re::orig<int __cdecl(int)>(0x491910);
auto* const dispatch_a15_491930 = re::orig<int __cdecl(void*, float)>(0x491930);
auto* const dispatch_a19_491960 = re::orig<int __cdecl(void*, const float*)>(0x491960);
auto* const send_a16_a18_491990 = re::orig<int __cdecl(int a)>(0x491990);
auto* const chain_491e60 = re::orig<int __cdecl(void* p)>(0x491e60);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const timer_expire_4922e0 = re::orig<int __cdecl(int self, int target, int timer)>(0x4922e0);
auto* const formation_apply_492390 =
    re::orig<int __cdecl(int /*unbenutzt*/, int to, int name, int leader_key, const float* pos, const float* facing)>(
        0x492390);
auto* const unitman_formation_place_492600 = re::orig<int __cdecl(int* mgr, int sel, int a3, int leader)>(0x492600);
auto* const unitman_formation_create_492a40 =
    re::orig<int __cdecl(int* mgr, int sel, const float* target, int leader, int a5)>(0x492a40);
auto* const list_free_objects_at_250_492dd0 = re::orig<int __cdecl(int a, int b)>(0x492dd0);
auto* const feature_unit_create_495500 = re::orig<void __cdecl(int* p)>(0x495500);
auto* const feature_component_create_495660 = re::orig<void __cdecl(int* p)>(0x495660);
auto* const grid_visit_cells_collect_495810 = re::orig<int __cdecl(int a, int b)>(0x495810);
auto* const unit_lists_clear_495890 = re::orig<int __cdecl(void* a)>(0x495890);
auto* const unit_db_attr_load_495990 = re::orig<int __cdecl(uint8_t* mgr)>(0x495990);
auto* const weapon_mods_load_495d00 = re::orig<int __cdecl()>(0x495d00);
auto* const object_overlay_draw_495ea0 =
    re::orig<int __cdecl(void* /*view*/, void* /*style*/, void* /*obj*/, int /*index*/)>(0x495ea0);
auto* const status_code_by_key_496be0 = re::orig<int __cdecl(int key)>(0x496be0);
auto* const list_free_all_5b7ed8_496e50 = re::orig<int __cdecl()>(0x496e50);
auto* const slot_has_type_78_79_496f30 = re::orig<int __cdecl(void* p)>(0x496f30);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const uniman_create_unit_497420 =
    re::orig<int __cdecl(int /*a1*/, void* /*mgr*/, int* /*desc*/, int /*owner*/)>(0x497420);
auto* const grid_visit_cells_497a60 = re::orig<int __cdecl(int a, int b, int c, int* out)>(0x497a60);
auto* const object_message_tree_497d00 = re::orig<void __cdecl(uint8_t* p1, int p2, uint8_t* c)>(0x497d00);
auto* const file_read_line_497ef0 = re::orig<int __cdecl(void* f, char* buf, int size)>(0x497ef0);
auto* const object_destroy_4999e0 = re::orig<void __cdecl(uint8_t* p)>(0x4999e0);
auto* const named_array_add_499cd0 =
    re::orig<int __cdecl(void* a, const char* name, int n, int m, const void* src, int tag)>(0x499cd0);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const lists_init_all_49b150 = re::orig<int __cdecl(uint8_t* self)>(0x49b150);
auto* const lists_free_all_3x16_49b220 = re::orig<int __cdecl(void* a)>(0x49b220);
auto* const unit_type_entry = re::orig<char** __cdecl(int)>(0x49b770);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const flag7c_bit10_update_49ebc0 = re::orig<int __cdecl(void*, int)>(0x49ebc0);
auto* const list_add_and_dispatch_28_4a0aa0 = re::orig<int __cdecl(void* a, int b)>(0x4a0aa0);
auto* const listener_remove_dispatch_29_4a0ae0 = re::orig<int __cdecl(void* p, int key)>(0x4a0ae0);
auto* const fn_4a5280 = re::orig<int __cdecl(void*, void*, uint32_t, const void*, const void*, int)>(0x4a5280);
auto* const dir_normalized_call_4a64a0 = re::orig<int __cdecl(const float* a, const float* b, int c, int d)>(0x4a64a0);
auto* const grid_new_4a69d0 =
    re::orig<int* __cdecl(int heap, const float* min, const float* max, const float* cell, int count)>(0x4a69d0);
auto* const chain_destroy_4a6ba0 = re::orig<int __cdecl(void* p)>(0x4a6ba0);
auto* const grid_object_cells_update_4a6ca0 = re::orig<void __cdecl(int, void*)>(0x4a6ca0);
auto* const grid_visit_cells_4a6e40 = re::orig<void __cdecl(void* cb, void* ctx, int grid, void* self, const float* pos,
                                                            float radius, uint32_t want, uint32_t skip)>(0x4a6e40);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const floats7_add_4b13e0 = re::orig<float* __cdecl(float*, const float*, const float*)>(0x4b13e0);
auto* const copy_fields_38_to_block_4b1430 = re::orig<void* __cdecl(void*, void*)>(0x4b1430);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f20_get = re::orig<int __cdecl()>(0x4f00a0);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const camera_points_4f02a0 = re::orig<int __cdecl(float*, float*)>(0x4f02a0);
auto* const global_5b7ff4_get = re::orig<int __cdecl()>(0x4f0370);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const global_5b7e84_get = re::orig<int __cdecl()>(0x4f3a30);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const send_b14_via_5b7f00_4f5980 = re::orig<int __cdecl()>(0x4f5980);
auto* const send_b16_via_5b7f00_4f59c0 = re::orig<int __cdecl()>(0x4f59c0);
auto* const send_b2a_via_5b7efc_4f78b0 = re::orig<int __cdecl(int)>(0x4f78b0);
auto* const send_b17_via_5b7efc_4f78d0 = re::orig<int __cdecl()>(0x4f78d0);
auto* const scripted_sequence_load_51ad50 = re::orig<uint8_t* __cdecl(const char* path)>(0x51ad50);
auto* const table_instance_new_1f_51ba50 = re::orig<int __cdecl(int, int, int)>(0x51ba50);
auto* const obj_inner_set_1c_51cb70 = re::orig<int __cdecl(void*, const int*)>(0x51cb70);
auto* const input_dispatch_1718_530d00 = re::orig<int __cdecl(int)>(0x530d00);
auto* const registry_set_binary_bts_531740 = re::orig<int __cdecl(const char*, const void*, uint32_t)>(0x531740);
auto* const registry_read_struct = re::orig<int __cdecl(const char* name, void* data, DWORD size)>(0x5317f0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const debug_message_box_531ec0 = re::orig<int __cdecl(const char* fmt, ...)>(0x531ec0);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const heap_alloc_zero = re::orig<void* __cdecl(void*, int)>(0x5323e0);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const heap_stats_532750 = re::orig<uint32_t* __cdecl(uint32_t*, uint8_t*)>(0x532750);
auto* const table280_bit7_533480 = re::orig<int __cdecl(void*, uint32_t)>(0x533480);
auto* const table_280_not_284_5334d0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334d0);
auto* const input_listener_add_533730 = re::orig<void* __cdecl(int a, int b, int c)>(0x533730);
auto* const input_listener_free = re::orig<void __cdecl(void* listener)>(0x533780);
auto* const input_device_at = re::orig<uint32_t* __cdecl(int)>(0x5337a0);
auto* const set_4_fields_2ac_533820 = re::orig<void* __cdecl(void* p, int a, int b, int c, int d)>(0x533820);
auto* const shift_down_533860 = re::orig<int __cdecl(void*)>(0x533860);
auto* const resource_module = &re::resource_module;  // statt get_instance 0x533ad0 bei Ressourcen
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const release_capture_thunk_533b20 = re::orig<BOOL __stdcall()>(0x533b20);
auto* const main_window_capture = re::orig<HWND __cdecl()>(0x533b30);
auto* const main_window_has_capture = re::orig<int __cdecl()>(0x533b40);
auto* const frame_start_seconds = re::orig<float __cdecl()>(0x533ec0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const view_vfunc_64_call_535150 = re::orig<int __cdecl(int)>(0x535150);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const ref_block_new_537910 = re::orig<void* __cdecl(void*, int)>(0x537910);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const object_cleanup_by_key_538120 = re::orig<int __cdecl(int key)>(0x538120);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void* node)>(0x53c010);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const list_last = re::orig<void* __cdecl(void*)>(0x53c160);
auto* const list_is_empty = re::orig<int __cdecl(void* list)>(0x53c1a0);
auto* const fld_arg_jump_54e1c0_53c580 = re::orig<double __cdecl(float)>(0x53c580);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const matrix_transform_vec3_53c7d0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53c7d0);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const sqrt_guarded_53c9f0 = re::orig<double __cdecl(float)>(0x53c9f0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
auto* const quat_to_matrix4_53cb90 = re::orig<void __cdecl(float*, const float*)>(0x53cb90);
auto* const quat_mul_53cef0 = re::orig<void __cdecl(const float*, const float*, float*)>(0x53cef0);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const euler_xyz_to_quat_53d170 = re::orig<void __cdecl(const float*, float*)>(0x53d170);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const return_zero_53f4f0 = re::orig<int __cdecl(void*)>(0x53f4f0);
auto* const pos_quat_to_matrix4_53f580 = re::orig<int __cdecl(const void*, float*)>(0x53f580);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_find_trace_by_name_or_minus1_540210 = re::orig<uint32_t __cdecl(void*, const char*)>(0x540210);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_set_slot_speed = re::orig<int __cdecl(void*, uint32_t, float)>(0x540300);
auto* const spw_field_flags_or_540350 = re::orig<int __cdecl(void* p, uint32_t idx, uint32_t bits)>(0x540350);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const ray_sphere_cull_then_trace_540a30 =
    re::orig<uint32_t __cdecl(uint8_t* obj, float* pos, float* dir, int /*unused*/, uint32_t* p5)>(0x540a30);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const event_insert_type_field_5421a0 =
    re::orig<int __cdecl(void* obj, uint32_t a, int idx, uint32_t b, const void* src)>(0x5421a0);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const ray_sphere_tree_trace_549420 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x549420);
auto* const ray_vs_bounds_54a280 =
    re::orig<int __cdecl(int g, const float* origin, const float* dir, float dist, void* out, float* d2)>(0x54a280);
auto* const tree_leaf_reset_field_ec_54a500 = re::orig<void __cdecl(void*)>(0x54a500);
auto* const obj_nearest_by_name1c_c8_54ab50 =
    re::orig<int __cdecl(uint8_t* p, const char* name, const float* pos, void** out)>(0x54ab50);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const crt_fclose = re::orig<int __cdecl(void*)>(0x54d5fe);
auto* const crt_fopen = re::orig<void* __cdecl(const char*, const char*)>(0x54d674);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
auto* const crt_asin_54e390 = re::orig<double()>(0x54e390);
}  // namespace

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_47.cpp, table_entry_c2_474890).
// Ruft u. a. node_release_492030, node_move_children_and_requeue_53f1f0, free_field4_array5_4523c0, send_122_49ab00;
// Texte "Export/Pows/Twin50.pow", "swivel"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4759f0
__declspec(naked) int __cdecl fn_4759f0() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xbc
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0xc8]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [esp + 0xd8]
        cmp eax, 0x1c19
        push edi
        ja L_47638d
        cmp eax, 0x1c19
        jz L_47637f
        cmp eax, 0x24f
        ja L_476252
        jz L_476242
        cmp eax, 0x10
        ja L_476064
        jz L_476037
        dec eax
        jz L_475af0
        dec eax
        jnz L_4761f1
        mov eax, dword ptr [esi + 0x164]
        xor ebp, ebp
        cmp eax, ebp
        jz L_475a71
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x164], ebp
    L_475a71:
        mov eax, dword ptr [esi + 0x1b0]
        cmp eax, ebp
        jz L_475a8a
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x1b0], ebp
    L_475a8a:
        mov eax, dword ptr [esi + 0x1b4]
        cmp eax, ebp
        jz L_475aa3
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x1b4], ebp
    L_475aa3:
        lea edx, dword ptr [esi + 0x48]
        push edx
        call dword ptr [free_field4_array5_4523c0]
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x8
        cmp eax, ebp
        jz L_4761f1
    L_475ac9:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_475ac9
        jmp L_4761f1
    L_475af0:
        mov edx, dword ptr [esp + 0xdc]
        mov ebx, dword ptr [esp + 0xe0]
        mov dword ptr [esi], edx
        mov ecx, 0x8
        mov edx, dword ptr [ebx + 0x38]
        xor eax, eax
        lea edi, dword ptr [esp + 0x8c]
        add ebx, 0x8
        rep stosd
        xor ebp, ebp
        mov eax, ebx
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [esi + 0x10], ebp
        mov ecx, dword ptr [eax]
        cmp edx, ebp
        mov dword ptr [esp + 0x8c], ecx
        mov dword ptr [esp + 0xa8], 0x3f800000
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x90], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x94], eax
        jnz L_475b82
        fld dword ptr [esp + 0x94]
        fadd dword ptr ds:[0x55c358]
        mov dword ptr [esp + 0x98], ebp
        mov dword ptr [esp + 0x9c], ebp
        mov dword ptr [esp + 0xa0], 0xbf800000
        mov dword ptr [esp + 0xa4], ebp
        fstp dword ptr [esp + 0x94]
        jmp L_475bef
    L_475b82:
        mov ecx, dword ptr [esp + 0xe0]
        fld dword ptr [esp + 0x94]
        cmp dword ptr [ecx], 0xc6
        jnz L_475ba0
        fadd dword ptr ds:[0x55c748]
        jmp L_475ba6
    L_475ba0:
        fadd dword ptr ds:[0x55c398]
    L_475ba6:
        fstp dword ptr [esp + 0x94]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0x0
        mov eax, dword ptr [edx + 0x2c]
        mov ecx, dword ptr [edx + 0x30]
        push eax
        push ecx
        call dword ptr [fpu_atan2]
        fsub dword ptr ds:[0x55c3c0]
        lea edx, dword ptr [esp + 0xa0]
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        fst dword ptr [esp + 0x4c]
        fstp dword ptr [esi + 0x34]
        call dword ptr [euler_xyz_to_quat_53d170]
        add esp, 0x10
    L_475bef:
        mov ecx, dword ptr [esp + 0xe0]
        mov eax, dword ptr [ecx]
        cmp eax, 0xc6
        jnz L_475db6
        lea edx, dword ptr [esp + 0x18]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x565e48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x28]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x8c]
        push ebp
        push eax
        push ebp
        push ebp
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_475c61
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_475c61:
        mov eax, dword ptr [esp + 0xd0]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi + 0x1b8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x14], 0x3fb2b8c2
        mov dword ptr [esi + 0x18], 0x3f32b8c2
        jz L_475d25
        mov edi, dword ptr [eax + 0xc]
        lea ecx, dword ptr [esp + 0x10]
        or edi, 0x8000000
        lea edx, dword ptr [esp + 0x40]
        mov dword ptr [eax + 0xc], edi
        mov eax, dword ptr [esi + 0x4]
        push ecx
        push edx
        push 0x565e40
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        lea edi, dword ptr [esi + 0x3c]
        test eax, eax
        jz L_475ce1
        mov ecx, dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x74]
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr [edi], ecx
        mov dword ptr [esi + 0x40], edx
        mov dword ptr [esi + 0x44], eax
        jmp L_475cf3
    L_475ce1:
        mov edx, dword ptr [ebx]
        mov ecx, edi
        mov dword ptr [ecx], edx
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [ebx + 0x8]
        mov dword ptr [ecx + 0x8], edx
    L_475cf3:
        mov edx, dword ptr [esi + 0x4]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x40]
        push eax
        push ecx
        push 0x565e38
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_475d3a
        mov eax, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esp + 0x74]
        fld dword ptr [esi + 0x44]
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [esi + 0x20], ecx
        jmp L_475d58
    L_475d25:
        mov eax, dword ptr [ebx]
        lea edi, dword ptr [esi + 0x3c]
        mov edx, edi
        mov dword ptr [edx], eax
        mov ecx, dword ptr [ebx + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [edx + 0x8], eax
    L_475d3a:
        mov eax, dword ptr [esp + 0xe0]
        fld dword ptr [edi]
        fsub dword ptr [eax + 0x2c]
        fstp dword ptr [esi + 0x1c]
        fld dword ptr [esi + 0x40]
        fsub dword ptr [eax + 0x30]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x44]
        fsub dword ptr [eax + 0x34]
    L_475d58:
        fstp dword ptr [esi + 0x24]
        fld dword ptr [edi]
        fsub dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esi + 0x28]
        lea edx, dword ptr [esp + 0x34]
        push ecx
        push edx
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 0x40]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x44]
        fsub dword ptr [esi + 0x24]
        fstp dword ptr [esp + 0x44]
        call dword ptr [vec3_normalize_to_53cac0]
        mov edi, dword ptr [esp + 0xd8]
        add esp, 0x8
        fstp dword ptr [esi + 0x38]
        push 0x1
        push 0x3
        push ebp
        push edi
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push ebp
        push ebp
        mov dword ptr [esi + 0x164], eax
        push 0x1c1c
        jmp L_475f9e
    L_475db6:
        cmp eax, 0xc7
        jnz L_475fa7
        lea eax, dword ptr [esp + 0x18]
        push 0x40800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x565e18
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x28]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x8c]
        push ebp
        push ecx
        push ebp
        push ebp
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_475e1f
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_475e1f:
        mov edi, dword ptr [esp + 0xd0]
        push ebp
        push ebp
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x4], eax
        jz L_475e54
        push 0x8
        push ebp
        push eax
        call dword ptr [spw_field_flags_or_540350]
        mov ecx, dword ptr [esi + 0x4]
        push ebp
        push ebp
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0x18
    L_475e54:
        lea edx, dword ptr [esp + 0x18]
        push 0x40800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x565df8
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x28]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x8c]
        push ebp
        push eax
        push ebp
        push ebp
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov dword ptr [esi + 0x1b8], eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_475ebc
        mov edx, dword ptr [esi + 0x1b8]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_475ebc:
        mov eax, dword ptr [esi + 0x1b8]
        cmp eax, ebp
        jz L_475ee0
        push 0x2
        push ebp
        push eax
        call dword ptr [spw_field_flags_or_540350]
        mov ecx, dword ptr [esi + 0x1b8]
        push ebp
        push ebp
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0x18
    L_475ee0:
        lea edx, dword ptr [esp + 0x18]
        push 0x40800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x565dd8
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, dword ptr [esp + 0x28]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x8c]
        push ebp
        push eax
        push ebp
        push ebp
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov dword ptr [esi + 0x1bc], eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        cmp eax, ebp
        jz L_475f48
        mov edx, dword ptr [esi + 0x1bc]
        push eax
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_475f48:
        mov eax, dword ptr [esi + 0x1bc]
        cmp eax, ebp
        jz L_475f6c
        push 0x2
        push ebp
        push eax
        call dword ptr [spw_field_flags_or_540350]
        mov ecx, dword ptr [esi + 0x1bc]
        push ebp
        push ebp
        push ecx
        call dword ptr [spw_set_slot_speed]
        add esp, 0x18
    L_475f6c:
        push 0x1
        push 0x4
        push ebp
        push edi
        mov dword ptr [esi + 0x14], 0x3f860a92
        mov dword ptr [esi + 0x18], 0x40060a92
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push ebp
        push ebp
        mov dword ptr [esi + 0x164], eax
        mov dword ptr [esi + 0x1c0], ebp
        push 0x1c22
    L_475f9e:
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x24
    L_475fa7:
        mov edx, dword ptr [esi]
        lea eax, dword ptr [esi + 0x48]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [edx + 0x90]
        push eax
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x16c], ebp
        mov dword ptr [esi + 0x1c0], ebp
        mov dword ptr [esi + 0xc], ebp
        fstp dword ptr [esi + 0x160]
        call dword ptr [shell_pow_spawn_5_452320]
        add esp, 0x4
        mov dword ptr [esi + 0x1b0], ebp
        mov dword ptr [esi + 0x1b4], ebp
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0x1a8]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x5653a4
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        add esi, 0x1ac
        push 0x1
        push esi
        mov edi, dword ptr [eax + 0x8]
        push 0x56542c
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        add esp, 0x10
        jmp L_4761f1
    L_476037:
        mov eax, dword ptr [ecx + 0x10]
        sub eax, 0x3
        jz L_476055
        dec eax
        jnz L_4761f1
        push esi
        push ecx
        call dword ptr [child_quads_update_4774b0]
        add esp, 0x8
        jmp L_4761f1
    L_476055:
        push esi
        push ecx
        call dword ptr [child_quads_update_477150]
        add esp, 0x8
        jmp L_4761f1
    L_476064:
        sub eax, 0x213
        jz L_476090
        sub eax, 0x3
        jnz L_4761f1
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476090:
        lea edx, dword ptr [esi + 0x48]
        push edx
        call dword ptr [arc_move_update_all_452390]
        add esp, 0x4
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x160]
        mov eax, dword ptr [esi + 0x8]
        xor ebp, ebp
        test ah, 0x1
        fstp dword ptr [esi + 0x160]
        jz L_476192
        mov eax, dword ptr [esi + 0x4]
        mov edx, dword ptr [esi + 0x1c0]
        xor edi, edi
        xor ebx, ebx
        mov ecx, dword ptr [eax + 0x11c]
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x14], ecx
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c308]
        fld st
        fchs
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_4760fe
        fst dword ptr [esp + 0x14]
        jmp L_476124
    L_4760fe:
        fld dword ptr [esp + 0x14]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz L_476115
        mov eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        jmp L_476124
    L_476115:
        fld dword ptr [esp + 0x14]
        fchs
        fstp dword ptr [esp + 0x14]
        mov edi, 0x1
    L_476124:
        fld dword ptr [esp + 0x18]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_476139
        fstp dword ptr [esp + 0x18]
        jmp L_476161
    L_476139:
        fld dword ptr [esp + 0x18]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        fstp st
        jnz L_476152
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x18], ecx
        jmp L_476161
    L_476152:
        fld dword ptr [esp + 0x18]
        fchs
        fstp dword ptr [esp + 0x18]
        mov ebx, 0x1
    L_476161:
        mov ecx, dword ptr [esi]
        lea edx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esp + 0x14]
        push edx
        mov edx, dword ptr [ecx + 0xcc]
        push eax
        push 0x1c22
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp edi, ebp
        jz L_476192
        cmp ebx, ebp
        jz L_476192
        mov eax, dword ptr [esi + 0x8]
        and ah, 0xfe
        mov dword ptr [esi + 0x8], eax
    L_476192:
        mov eax, dword ptr [esi + 0x8]
        test al, 0x8
        jz L_4761e4
        push esi
        call dword ptr [aim_track_target_477f50]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x4
        test al, 0x10
        jz L_4761b0
        and al, 0xef
        mov dword ptr [esi + 0x8], eax
        jmp L_4761f1
    L_4761b0:
        mov eax, dword ptr [esi + 0x1b0]
        cmp eax, ebp
        jz L_4761c9
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x1b0], ebp
    L_4761c9:
        mov eax, dword ptr [esi + 0x1b4]
        cmp eax, ebp
        jz L_4761f1
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x1b4], ebp
        jmp L_4761f1
    L_4761e4:
        test al, 0x20
        jz L_476236
        push esi
        call dword ptr [view_ahead_hit_flag20_477d70]
    L_4761ee:
        add esp, 0x4
    L_4761f1:
        mov eax, dword ptr [esp + 0xd8]
        mov ecx, dword ptr [esp + 0xdc]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xec]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0xe0]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0xe0]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476236:
        test al, 0x40
        jz L_4761f1
        push esi
        call dword ptr [view_ahead_hit_flag40_477e60]
        jmp L_4761ee
    L_476242:
        mov eax, 0x7
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476252:
        add eax, 0xffffe3ec
        cmp eax, 0x4
        ja L_4761f1
        cmp eax, 0
        je L_476263
        cmp eax, 1
        je L_476274
        cmp eax, 2
        je L_476347
        cmp eax, 3
        je L_476355
        cmp eax, 4
        je L_476363
        int 3  // Sprungtabelle 0x4770ac (5 Einträge), eax vorher geprüft
    L_476263:
        mov eax, dword ptr [esi + 0x8]
        and eax, 0x7
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476274:
        mov eax, dword ptr [esi]
        xor ebp, ebp
        cmp ecx, ebp
        mov ecx, dword ptr [eax + 0x1c]
        jz L_4762b9
        cmp ecx, 0xc6
        jnz L_47629e
        mov eax, dword ptr [esi + 0x8]
        mov edx, dword ptr [esp + 0xe0]
        or al, 0x1
        mov dword ptr [esi + 0x10], edx
        mov dword ptr [esi + 0x8], eax
        jmp L_4761f1
    L_47629e:
        mov ecx, dword ptr [esi + 0x8]
        mov edx, dword ptr [esp + 0xe0]
        and ecx, 0xfffffff7
        mov dword ptr [esi + 0x10], edx
        or ecx, 0x2
        mov dword ptr [esi + 0x8], ecx
        jmp L_4761f1
    L_4762b9:
        cmp ecx, 0xc6
        jnz L_4762d1
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x10], ebp
        and al, 0xfe
        mov dword ptr [esi + 0x8], eax
        jmp L_4761f1
    L_4762d1:
        mov edx, dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0x1b8]
        and edx, 0xfffffff5
        cmp eax, ebp
        mov dword ptr [esi + 0x8], edx
        jz L_4762ef
        push ebp
        push ebp
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_4762ef:
        mov eax, dword ptr [esi + 0x1bc]
        cmp eax, ebp
        jz L_476304
        push ebp
        push ebp
        push eax
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
    L_476304:
        mov eax, dword ptr [esi + 0x1b0]
        cmp eax, ebp
        jz L_47631d
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x1b0], ebp
    L_47631d:
        mov eax, dword ptr [esi + 0x1b4]
        cmp eax, ebp
        jz L_476336
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
        mov dword ptr [esi + 0x1b4], ebp
    L_476336:
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x10], ebp
        or ah, 0x1
        mov dword ptr [esi + 0x8], eax
        jmp L_4761f1
    L_476347:
        lea eax, dword ptr [esi + 0x1c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476355:
        lea eax, dword ptr [esi + 0x28]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476363:
        mov esi, dword ptr [esi + 0x4]
        test esi, esi
        jz L_476a48
        lea eax, dword ptr [esi + 0x114]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_47637f:
        lea eax, dword ptr [esi + 0x3c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_47638d:
        add eax, 0xffffe3e6
        cmp eax, 0xb
        ja L_4761f1
        cmp eax, 0
        je L_476696
        cmp eax, 1
        je L_4761f1
        cmp eax, 2
        je L_4763a2
        cmp eax, 3
        je L_476609
        cmp eax, 4
        je L_476936
        cmp eax, 5
        je L_476929
        cmp eax, 6
        je L_476943
        cmp eax, 7
        je L_476adf
        cmp eax, 8
        je L_476aef
        cmp eax, 9
        je L_476d90
        cmp eax, 10
        je L_4761f1
        cmp eax, 11
        je L_476a13
        int 3  // Sprungtabelle 0x4770c0 (12 Einträge), eax vorher geprüft
    L_4763a2:
        mov eax, dword ptr [esi + 0x4]
        xor ebp, ebp
        xor ebx, ebx
        cmp eax, ebp
        jz L_4765fc
        mov ecx, dword ptr [esp + 0xe0]
        cmp ecx, ebp
        jz L_4764a6
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [ecx + 0x4]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], ecx
        lea edx, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x40]
        push edx
        push ecx
        push 0x561128
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_4764a6
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esi + 0x3c]
        lea edx, dword ptr [esp + 0x34]
        push edx
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x34]
        fsub dword ptr [esi + 0x44]
        fstp dword ptr [esp + 0x40]
        call dword ptr [vec3_normalize_53ca50]
        fst dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x40
        jnz L_4764a6
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esi + 0x44]
        fdiv dword ptr [esp + 0x10]
        call dword ptr [crt_asin_54e390]
        mov eax, dword ptr [esi + 0x4]
        fsub dword ptr [eax + 0x114]
        fstp dword ptr [esp + 0x10]
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c308]
        fld dword ptr [esp + 0x10]
        fcomp st(1)
        fnstsw ax
        test ah, 0x41
        jnz L_47646d
        mov eax, dword ptr [esi + 0x4]
        jmp L_47649a
    L_47646d:
        fld st
        fchs
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_476491
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [eax + 0x114]
        fsub st, st(1)
        fstp dword ptr [eax + 0x114]
        fstp st
        jmp L_4764a6
    L_476491:
        mov eax, dword ptr [esi + 0x4]
        fstp st
        fld dword ptr [esp + 0x10]
    L_47649a:
        fadd dword ptr [eax + 0x114]
        fstp dword ptr [eax + 0x114]
    L_4764a6:
        mov ecx, dword ptr [esp + 0xdc]
        cmp ecx, ebp
        jz L_4764c2
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [ecx]
        fadd dword ptr [eax + 0x11c]
        fstp dword ptr [eax + 0x11c]
    L_4764c2:
        mov ecx, dword ptr [esi + 0x4]
        fld dword ptr [ecx + 0x114]
        fcomp dword ptr ds:[0x55c324]
        fld dword ptr [ecx + 0x114]
        fnstsw ax
        test ah, 0x1
        jz L_4764e0
        fchs
    L_4764e0:
        fcomp dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz L_476513
        fld dword ptr [ecx + 0x114]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_47650a
        fld dword ptr [esi + 0x14]
        fchs
        fstp dword ptr [ecx + 0x114]
        jmp L_476513
    L_47650a:
        mov edx, dword ptr [esi + 0x14]
        mov dword ptr [ecx + 0x114], edx
    L_476513:
        mov ecx, dword ptr [esi + 0x4]
        fld dword ptr [ecx + 0x11c]
        fcomp dword ptr ds:[0x55c324]
        fld dword ptr [ecx + 0x11c]
        fnstsw ax
        test ah, 0x1
        jz L_476531
        fchs
    L_476531:
        fcomp dword ptr [esi + 0x18]
        fnstsw ax
        test ah, 0x41
        jnz L_476569
        fld dword ptr [ecx + 0x11c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_47655b
        fld dword ptr [esi + 0x18]
        fchs
        fstp dword ptr [ecx + 0x11c]
        jmp L_476564
    L_47655b:
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [ecx + 0x11c], eax
    L_476564:
        mov ebx, 0x1
    L_476569:
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x1c], 0x0
        fld dword ptr ds:[0x55c47c]
        fsub dword ptr [eax + 0x114]
        add eax, 0x24
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        fstp dword ptr [esp + 0x28]
        fld dword ptr [eax + 0xf8]
        fadd dword ptr [esi + 0x34]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [euler_xyz_to_quat_53d170]
        mov edx, dword ptr [esi + 0x4]
        fld dword ptr [edx + 0x11c]
        fadd dword ptr [esi + 0x34]
        fstp dword ptr [esp + 0x18]
        mov edi, dword ptr [esp + 0x18]
        push edi
        call dword ptr [fpu_cos]
        fstp dword ptr [esp + 0x1c]
        push edi
        call dword ptr [fpu_sin]
        mov eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esi + 0x3c]
        fst dword ptr [esi + 0x2c]
        mov edi, dword ptr [ecx]
        mov dword ptr [esi + 0x28], eax
        fld dword ptr [esp + 0x20]
        lea eax, dword ptr [esi + 0x1c]
        add esp, 0x10
        fmul dword ptr [esi + 0x38]
        mov edx, eax
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ecx
        fsubr dword ptr [eax]
        fstp dword ptr [eax]
        fmul dword ptr [esi + 0x38]
        fsubr dword ptr [esi + 0x20]
        fstp dword ptr [esi + 0x20]
    L_4765fc:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476609:
        mov edx, dword ptr [esi + 0x34]
        push edx
        call dword ptr [fpu_cos]
        mov eax, dword ptr [esi + 0x34]
        fstp dword ptr [esp + 0x38]
        push eax
        call dword ptr [fpu_sin]
        mov eax, dword ptr [esp + 0xe4]
        mov dword ptr [esp + 0x38], 0x0
        fstp dword ptr [esp + 0x40]
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 0x4]
        lea eax, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x30], ecx
        push eax
        mov dword ptr [esp + 0x38], edx
        call dword ptr [vec3_normalize_53ca50]
        fstp st
        fld dword ptr [esp + 0x38]
        fmul dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x34]
        fmul dword ptr [esp + 0x40]
        push 0x3f32b8c2
        faddp st(1), st
        fstp dword ptr [esp + 0x20]
        call dword ptr [fpu_cos]
        fcomp dword ptr [esp + 0x20]
        add esp, 0x10
        fnstsw ax
        test ah, 0x1
        jnz L_476686
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476686:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476696:
        mov ecx, dword ptr [esp + 0xdc]
        xor ebp, ebp
        push ecx
        xor ebx, ebx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jnz L_4766c0
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_4766c0:
        mov eax, dword ptr [esp + 0xe0]
        cmp eax, ebp
        jz L_4766e1
        mov edx, dword ptr [eax]
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x28], edx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], edx
        jmp L_4766fb
    L_4766e1:
        mov ecx, dword ptr [edi + 0xcc]
        lea eax, dword ptr [esp + 0x28]
        push ebp
        push eax
        push 0x24d
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4766fb:
        mov ecx, dword ptr [esi + 0x4]
        lea edx, dword ptr [esp + 0x14]
        lea eax, dword ptr [esp + 0x40]
        push edx
        push eax
        push 0x561128
        push ecx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_476daa
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x78]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        mov ecx, dword ptr [esp + 0x78]
        mov edx, dword ptr [esp + 0x70]
        mov eax, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x3c], ecx
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        mov ecx, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x38], eax
        faddp st(1), st
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x1c], edx
        fstp dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x20], eax
        fstp st
        fstp st
        fstp st
        fld dword ptr [esi + 0x160]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [ecx + 0x90]
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz L_4767a2
        mov ebx, 0x40
    L_4767a2:
        push ecx
        lea edx, dword ptr [esp + 0x2c]
        push edi
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        call dword ptr [dir_normalized_call_4a64a0]
        add esp, 0x10
        test eax, eax
        jnz L_4767bd
        or ebx, 0x8
    L_4767bd:
        cmp ebx, ebp
        jnz L_47691c
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x1c]
        push ebp
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push ebp
        push edi
        push eax
        call dword ptr [fn_4a5280]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x18
        cmp eax, ebp
        jz L_476809
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_476809
        mov ecx, dword ptr [edi + 0x1c]
        mov edx, dword ptr [esi]
        push 0x1
        push ecx
        mov ecx, dword ptr [edx + 0x1c]
        push ecx
        push ebx
        push eax
        call dword ptr [send_235_42df10]
        add esp, 0x14
    L_476809:
        mov eax, dword ptr [esi + 0x168]
        mov ebx, 0x1
        cmp eax, ebp
        mov dword ptr [esi + 0x160], ebp
        mov dword ptr [esi + 0x16c], ebx
        jnz L_476843
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x168], ebx
        push edx
        mov dword ptr [esi + 0x170], ebp
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esi + 0x1a4]
        add esp, 0x4
    L_476843:
        mov eax, dword ptr [esi]
        lea edi, dword ptr [esi + 0x3c]
        mov edx, edi
        mov ecx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x8c], ebp
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x90], ecx
        mov dword ptr [esp + 0xb0], ebp
        mov dword ptr [esp + 0xac], ebp
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0xb4], ebx
        mov dword ptr [esp + 0x94], eax
        mov dword ptr [esp + 0x98], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x9c], edx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_47689e
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_47689e:
        jz L_4768e7
        fld dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x24]
        fchs
        fstp dword ptr [esp + 0xa0]
        fld dword ptr [esp + 0x20]
        fchs
        fstp dword ptr [esp + 0xa4]
        mov dword ptr [esp + 0xa8], eax
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_4768d6
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_4768d6:
        add eax, 0x2df
        push edi
        push eax
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_476908
    L_4768e7:
        mov ecx, dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0xa0], ecx
        mov dword ptr [esp + 0xa4], edx
        mov dword ptr [esp + 0xa8], eax
    L_476908:
        lea ecx, dword ptr [esp + 0x8c]
        add esi, 0x48
        push ecx
        push esi
        call dword ptr [obj_init_free_slot_452350]
        add esp, 0x8
    L_47691c:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476929:
        mov eax, dword ptr [esi + 0x8]
        or al, 0x4
        mov dword ptr [esi + 0x8], eax
        jmp L_4761f1
    L_476936:
        mov eax, dword ptr [esi + 0x8]
        and al, 0xfb
        mov dword ptr [esi + 0x8], eax
        jmp L_4761f1
    L_476943:
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x34], 0x0
        test eax, eax
        mov dword ptr [esp + 0x38], 0xbf800000
        mov dword ptr [esp + 0x3c], 0x0
        jnz L_47696d
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_47696d:
        mov edx, dword ptr [esi]
        cmp dword ptr [edx + 0x1c], 0xc7
        jz L_476985
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476985:
        lea edi, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x34]
        push edi
        add eax, 0x24
        push ecx
        push eax
        call dword ptr [quat_rotate_vec3_53d050]
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [edi]
        fld dword ptr [esi + 0x20]
        fmul dword ptr ds:[0x55c744]
        mov eax, dword ptr [esi + 0x4]
        push edi
        fst dword ptr [esp + 0x20]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x24]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esi + 0x24]
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0x14
        test eax, eax
        jnz L_476a06
        mov eax, dword ptr [esp + 0xdc]
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [esi + 0x8]
        or eax, 0x140
        mov dword ptr [esi + 0x8], eax
    L_476a06:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476a13:
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x34], 0x0
        test eax, eax
        mov dword ptr [esp + 0x38], 0xbf800000
        mov dword ptr [esp + 0x3c], 0x0
        jnz L_476a3d
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476a3d:
        mov ecx, dword ptr [esi]
        cmp dword ptr [ecx + 0x1c], 0xc7
        jz L_476a55
    L_476a48:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476a55:
        lea edi, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esp + 0x34]
        push edi
        add eax, 0x24
        push edx
        push eax
        call dword ptr [quat_rotate_vec3_53d050]
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [edi]
        fld dword ptr [esi + 0x20]
        fmul dword ptr ds:[0x55c744]
        mov eax, dword ptr [esi + 0x4]
        push edi
        fst dword ptr [esp + 0x20]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esi + 0x24]
        fmul dword ptr ds:[0x55c744]
        fst dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x24]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [edi]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esi + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esi + 0x24]
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0x14
        test eax, eax
        jnz L_476ad2
        mov eax, dword ptr [esi + 0x8]
        mov ecx, dword ptr [esp + 0xdc]
        or al, 0x20
        mov dword ptr [esi + 0x10], ecx
        mov dword ptr [esi + 0x8], eax
    L_476ad2:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476adf:
        mov eax, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0xc], ecx
        or al, 0x8
        mov dword ptr [esi + 0x8], eax
        jmp L_4761f1
    L_476aef:
        mov ecx, dword ptr [esp + 0xdc]
        xor ebp, ebp
        xor edi, edi
        cmp ecx, ebp
        jz L_476b0f
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [ecx]
        fadd dword ptr [eax + 0x11c]
        fstp dword ptr [eax + 0x11c]
    L_476b0f:
        mov eax, dword ptr [esp + 0xe0]
        cmp eax, ebp
        jz L_476b28
        fld dword ptr [esi + 0x1c0]
        fadd dword ptr [eax]
        fstp dword ptr [esi + 0x1c0]
    L_476b28:
        fld dword ptr [esi + 0x1c0]
        fcomp dword ptr [esi + 0x14]
        fnstsw ax
        test ah, 0x41
        jnz L_476b43
        mov edx, dword ptr [esi + 0x14]
        mov dword ptr [esi + 0x1c0], edx
        jmp L_476b5f
    L_476b43:
        fld dword ptr [esi + 0x14]
        fchs
        fcom dword ptr [esi + 0x1c0]
        fnstsw ax
        test ah, 0x41
        jnz L_476b5d
        fstp dword ptr [esi + 0x1c0]
        jmp L_476b5f
    L_476b5d:
        fstp st
    L_476b5f:
        fld dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi + 0x4]
        fchs
        fcom dword ptr [ecx + 0x11c]
        fnstsw ax
        test ah, 0x41
        jnz L_476b7c
        fstp dword ptr [ecx + 0x11c]
        jmp L_476b97
    L_476b7c:
        fstp st
        fld dword ptr [ecx + 0x11c]
        fcomp dword ptr [esi + 0x18]
        fnstsw ax
        test ah, 0x41
        jnz L_476b9c
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [ecx + 0x11c], eax
    L_476b97:
        mov edi, 0x1
    L_476b9c:
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [eax + 0x114]
        add eax, 0x24
        push eax
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x38], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x3c], edx
        lea edx, dword ptr [esp + 0x38]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        mov dword ptr [esp + 0x44], ecx
        fld dword ptr [esp + 0x44]
        fadd dword ptr [esi + 0x34]
        fadd dword ptr ds:[0x55c3c0]
        fstp dword ptr [esp + 0x44]
        call dword ptr [euler_xyz_to_quat_53d170]
        mov edx, dword ptr [esi + 0x4]
        lea eax, dword ptr [esp + 0x18]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x565dd4
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x18
        test eax, eax
        jz L_476c6d
        fld dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x44]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x30]
        mov eax, dword ptr [esi + 0x1b8]
        fadd dword ptr [esp + 0x70]
        add eax, 0x18
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x74]
        mov ecx, dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x78]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [eax], ecx
        fstp dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [esi + 0x1b8]
        add edx, 0x24
        add eax, 0x24
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [edx + 0xc]
        mov dword ptr [eax + 0xc], edx
    L_476c6d:
        mov edx, dword ptr [esi + 0x4]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x40]
        push eax
        push ecx
        push 0x565dd0
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_476d18
        fld dword ptr [esp + 0x40]
        fmul dword ptr ds:[0x55c3a8]
        fld dword ptr [esp + 0x44]
        fmul dword ptr ds:[0x55c3a8]
        mov eax, dword ptr [esi + 0x1bc]
        add eax, 0x18
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x70]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x74]
        mov ecx, dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x78]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [eax], ecx
        fstp dword ptr [esp + 0x24]
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [esi + 0x1bc]
        add edx, 0x24
        add eax, 0x24
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [edx + 0xc]
        mov dword ptr [eax + 0xc], edx
    L_476d18:
        mov eax, dword ptr [esi + 0x1c0]
        lea ecx, dword ptr [esp + 0x8c]
        lea edx, dword ptr [esp + 0x80]
        push ecx
        push edx
        mov dword ptr [esp + 0x88], eax
        mov dword ptr [esp + 0x8c], 0x0
        mov dword ptr [esp + 0x90], 0x0
        call dword ptr [euler_xyz_to_quat_53d170]
        mov eax, dword ptr [esi + 0x1b8]
        lea ecx, dword ptr [esp + 0x94]
        add eax, 0x24
        push eax
        push ecx
        push eax
        call dword ptr [quat_mul_53cef0]
        mov esi, dword ptr [esi + 0x1bc]
        lea edx, dword ptr [esp + 0xa0]
        lea eax, dword ptr [esi + 0x24]
        push eax
        push edx
        push eax
        call dword ptr [quat_mul_53cef0]
        add esp, 0x20
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476d90:
        mov eax, dword ptr [esp + 0xdc]
        xor ebp, ebp
        push eax
        xor ebx, ebx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jnz L_476dba
    L_476daa:
        mov eax, 0x100
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_476dba:
        mov eax, dword ptr [esp + 0xe0]
        cmp eax, ebp
        jz L_476ddb
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 0x4]
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], eax
        jmp L_476df5
    L_476ddb:
        mov edx, dword ptr [edi + 0xcc]
        lea ecx, dword ptr [esp + 0x28]
        push ebp
        push ecx
        push 0x24d
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_476df5:
        mov edx, dword ptr [esi + 0x1b8]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x40]
        push eax
        push ecx
        push 0x565dcc
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_476daa
        mov eax, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esp + 0x74]
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x1c], eax
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x38], ecx
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x3c], edx
        mov edx, dword ptr [esi + 0x1bc]
        push eax
        push ecx
        push 0x565dcc
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_476daa
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [esp + 0x70]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [esp + 0x74]
        mov ecx, dword ptr [esp + 0x74]
        mov eax, dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [esp + 0x90], ecx
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x8c], eax
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fadd dword ptr [esp + 0x78]
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x94], edx
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [esi]
        mov dword ptr [esp + 0x80], eax
        fstp dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x88], edx
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fsub dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x2c]
        fsub dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x30]
        fsub dword ptr [esp + 0x24]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp dword ptr [esp + 0x14]
        fstp st
        fstp st
        fstp st
        fld dword ptr [esi + 0x160]
        fld dword ptr ds:[0x55c30c]
        fdiv dword ptr [ecx + 0x90]
        fcompp
        fnstsw ax
        test ah, 0x41
        jnz L_476f3d
        mov ebx, 0x40
    L_476f3d:
        push ecx
        lea eax, dword ptr [esp + 0x2c]
        push edi
        lea ecx, dword ptr [esp + 0x24]
        push eax
        push ecx
        call dword ptr [dir_normalized_call_4a64a0]
        add esp, 0x10
        test eax, eax
        jnz L_476f58
        or ebx, 0x8
    L_476f58:
        cmp ebx, ebp
        jnz L_47691c
        mov ecx, dword ptr [esi]
        lea edx, dword ptr [esp + 0x80]
        push ebp
        lea eax, dword ptr [esp + 0x2c]
        push edx
        push eax
        push ebp
        push edi
        push ecx
        call dword ptr [fn_4a5280]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x18
        cmp eax, ebp
        jz L_476fa7
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_476fa7
        mov edx, dword ptr [edi + 0x1c]
        mov ecx, dword ptr [esi]
        push 0x1
        push edx
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push eax
        call dword ptr [send_235_42df10]
        add esp, 0x14
    L_476fa7:
        mov eax, dword ptr [esi + 0x168]
        mov edi, 0x1
        cmp eax, ebp
        mov dword ptr [esi + 0x160], ebp
        mov dword ptr [esi + 0x16c], edi
        jnz L_476fe1
        mov eax, dword ptr [esp + 0x14]
        mov dword ptr [esi + 0x168], edi
        push eax
        mov dword ptr [esi + 0x170], ebp
        call dword ptr [sqrt_guarded_53c9f0]
        fstp dword ptr [esi + 0x1a4]
        add esp, 0x4
    L_476fe1:
        cmp dword ptr [esi + 0x1b0], ebp
        jnz L_477013
        push ebp
        push edi
        push -0x78
        lea ecx, dword ptr [esp + 0x40]
        push 0x41200000
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        mov dword ptr [esi + 0x1b0], eax
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x18
        or al, 0x10
        mov dword ptr [esi + 0x8], eax
    L_477013:
        cmp dword ptr [esi + 0x1b4], ebp
        jnz L_477048
        push ebp
        push edi
        push -0x78
        lea edx, dword ptr [esp + 0x98]
        push 0x41200000
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        mov dword ptr [esi + 0x1b4], eax
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x18
        or al, 0x10
        mov dword ptr [esi + 0x8], eax
    L_477048:
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_477059
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_477059:
        jz L_47709f
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_47706c
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_47706c:
        jz L_47708d
        lea eax, dword ptr [esp + 0x1c]
        push eax
        push 0x2c3
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    L_47708d:
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        push 0x2c4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_47709f:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xbc
        ret
    }
}
RE_HOOK(0x4759f0, fn_4759f0, "8b 44 24 04 81 ec bc 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xd7 (eingetragen in text_49.cpp, k_entries_499db0_b), nur als Direktwert
// erreichbar. Ruft u. a. free_array_4588f0, dispatch_a14_491910, send_122_49ab00, list_first; Texte
// "Export/Pows/MiTransport.pow", "Export/Pows/TMar1Explode.pow"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x478510
__declspec(naked) int __cdecl entry_d7_message_478510(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x74
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x80]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x90]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x94]
        cmp eax, 0x21c
        ja L_478be9
        cmp eax, 0x21c
        jz L_478bc2
        cmp eax, 0x213
        ja L_478992
        jz L_478833
        cmp eax, 0x10
        ja L_478805
        jz L_4787e0
        dec eax
        jz L_4785e1
        dec eax
        jnz L_478eea
        lea edx, dword ptr [esi + 0x54]
        push 0x3
        push edx
        call dword ptr [free_array_4588f0]
        mov eax, dword ptr [esi + 0x44]
        add esp, 0x8
        test eax, eax
        jz L_47859b
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x44], 0x0
    L_47859b:
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_478eea
    L_4785b9:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_4785b9
        jmp L_478eea
    L_4785e1:
        mov edx, dword ptr [esp + 0x94]
        lea eax, dword ptr [esi + 0x54]
        push 0x3
        push eax
        mov dword ptr [esi + 0x4], edx
        mov dword ptr [eax], 0x0
        call dword ptr [pow_slots_alloc_458780]
        add esp, 0x8
        lea eax, dword ptr [esp + 0x10]
        push 0x3f99999a
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x565e78
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x74]
        add ebp, 0x8
        rep stosd
        mov ecx, dword ptr [ebp]
        add esp, 0x10
        mov dword ptr [esp + 0x64], ecx
        lea ecx, dword ptr [esp + 0x64]
        mov edx, dword ptr [ebp + 0x4]
        push 0x0
        mov dword ptr [esp + 0x6c], edx
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [ebp + 0x8]
        push ecx
        mov dword ptr [esp + 0x74], eax
        push 0x0
        fld dword ptr [esp + 0x78]
        fadd dword ptr ds:[0x55c3b4]
        push 0x0
        push edx
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0x88], 0x0
        mov dword ptr [esp + 0x8c], 0x3f800000
        mov dword ptr [esp + 0x90], 0x0
        fstp dword ptr [esp + 0x80]
        fld dword ptr [esp + 0x78]
        fadd dword ptr ds:[0x55c340]
        mov dword ptr [esp + 0x94], 0x3f000000
        fstp dword ptr [esp + 0x78]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_4786d9
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_4786d9:
        lea ecx, dword ptr [esi + 0x10]
        push 0x3f99999a
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esp + 0x98]
        push 0x0
        push 0x0
        push 0x216
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x8], eax
        test eax, eax
        jz L_478719
        or dword ptr [eax + 0xc], 0x8000000
    L_478719:
        mov eax, dword ptr [esi + 0x4]
        lea edx, dword ptr [esi + 0x34]
        mov edi, 0x565e68
        lea ebp, dword ptr [esi + 0x48]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        xor ebx, ebx
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x44], ebx
        mov dword ptr [edx + 0x8], ecx
        mov dword ptr [esi + 0x14], 0x1
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x28], ebx
        mov dword ptr [esi + 0x2c], ebx
        mov dword ptr [esi + 0x30], ebx
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x20], ebx
        mov dword ptr [esi + 0x24], 0x3f800000
        mov dword ptr [esi + 0x40], ebx
    L_47876b:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esi + 0x8]
        push edx
        push eax
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebp], eax
        mov ecx, dword ptr [esi + 0x8]
        push 0x2
        push ebx
        push ecx
        call dword ptr [spw_field_flags_or_540350]
        add esp, 0x14
        add edi, 0x4
        inc ebx
        add ebp, 0x4
        cmp edi, 0x565e74
        jc L_47876b
        mov edx, dword ptr [esi + 0x48]
        mov eax, dword ptr [esi + 0x8]
        push 0x3f800000
        xor edi, edi
        push 0x1
        push edi
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ebp, dword ptr [esp + 0xb4]
        add esp, 0x1c
        mov dword ptr [esi + 0x58], 0x3f800000
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x60], edi
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi + 0x84], edi
        mov dword ptr [esi + 0x88], edi
        jmp L_478eea
    L_4787e0:
        test edi, edi
        jz L_478eea
        cmp dword ptr [edi + 0x10], 0x3
        jnz L_478eea
        mov ecx, dword ptr [esi + 0x54]
        push 0x3
        push ecx
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
        jmp L_478eea
    L_478805:
        cmp eax, 0x2c
        jz L_478820
        cmp eax, 0x118
        jnz L_478eea
        mov eax, dword ptr [esi + 0x4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478820:
        mov eax, dword ptr [esi]
        and al, 0xfe
        mov dword ptr [esi], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478833:
        mov eax, dword ptr [esi + 0x60]
        test eax, eax
        jz L_4788c6
        test byte ptr [esi], 0x2
        jz L_478867
        mov edx, dword ptr [esi + 0x4]
        add eax, 0x10
        push 0x0
        push eax
        mov eax, dword ptr [edx + 0xc8]
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        add esp, 0x10
        and ecx, 0xfffffffd
        or ecx, 0x1
        mov dword ptr [esi], ecx
    L_478867:
        test byte ptr [esi], 0x1
        jnz L_4788c6
        mov eax, dword ptr [esi + 0x5c]
        test eax, eax
        jnz L_478886
        mov edx, dword ptr [esi + 0x60]
        push 0x1
        push edx
        call dword ptr [field8_of_field2c_of_dispatch_43fb00]
        push eax
        call dword ptr [path_name_collect_43fbd0]
        jmp L_478896
    L_478886:
        push eax
        mov eax, dword ptr [esi + 0x60]
        push eax
        call dword ptr [field8_of_field2c_of_dispatch_43fb00]
        push eax
        call dword ptr [foreach_others_collect_43fb90]
    L_478896:
        add esp, 0xc
        test eax, eax
        jz L_4788c6
        mov ecx, dword ptr [esi + 0x60]
        mov edx, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0x60], eax
        add eax, 0x10
        push 0x0
        mov dword ptr [esi + 0x5c], ecx
        push eax
        mov eax, dword ptr [edx + 0xc8]
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        or al, 0x1
        mov dword ptr [esi], eax
    L_4788c6:
        test byte ptr [esi], 0x4
        jz L_47897f
        call dword ptr [global_5b7e84_get]
        cmp eax, 0x1
        jnz L_47897f
        mov edi, dword ptr [esi + 0x4]
        test edi, edi
        jz L_47897f
        fld dword ptr [esi + 0x88]
        fadd dword ptr [edi + 0x2c]
        mov eax, dword ptr [esi + 0x84]
        xor ebx, ebx
        test eax, eax
        fld st
        fmul st, st(1)
        fstp dword ptr [esp + 0x10]
        fstp st
        jbe L_47897f
        lea ebp, dword ptr [esi + 0x64]
    L_47890a:
        mov ecx, dword ptr [ebp]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov ecx, eax
        add esp, 0x4
        test ecx, ecx
        jz L_47896a
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [edi + 0x20]
        fld dword ptr [ecx + 0x24]
        fsub dword ptr [edi + 0x24]
        fld dword ptr [ecx + 0x28]
        fsub dword ptr [edi + 0x28]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fcomp dword ptr [esp + 0x10]
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jz L_47896a
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edi + 0x10]
        push edx
        push eax
        push 0x92a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47896a:
        mov eax, dword ptr [esi + 0x84]
        inc ebx
        add ebp, 0x4
        cmp ebx, eax
        jc L_47890a
        mov ebp, dword ptr [esp + 0x98]
    L_47897f:
        mov ecx, dword ptr [esi + 0x54]
        push 0x3
        push ecx
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
        jmp L_478eea
    L_478992:
        add eax, 0xfffffdec
        cmp eax, 0x6
        ja L_478eea
        cmp eax, 0
        je L_4789a7
        cmp eax, 1
        je L_4789e7
        cmp eax, 2
        je L_478b1e
        cmp eax, 3
        je L_478eea
        cmp eax, 4
        je L_478eea
        cmp eax, 5
        je L_478b4a
        cmp eax, 6
        je L_478b38
        int 3  // Sprungtabelle 0x478f28 (7 Einträge), eax vorher geprüft
    L_4789a7:
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jnz L_4789d3
        push esi
        call dword ptr [follow_heading_anim_478fb0]
        mov edx, dword ptr [esi + 0x4]
        add esp, 0x4
        mov eax, dword ptr [edx + 0xc8]
        test eax, eax
        jz L_4789d3
        push 0x0
        push 0x0
        push 0x1b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4789d3:
        mov eax, dword ptr [esi + 0x4]
        mov eax, dword ptr [eax + 0xc4]
        add eax, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_4789e7:
        mov ecx, dword ptr [esi + 0x4]
        test dword ptr [ecx + 0x18], 0x800000
        jz L_4789f9
        cmp dword ptr [esi + 0x14], 0x1
        jz L_478a03
    L_4789f9:
        cmp dword ptr [esi + 0x18], 0x1
        jnz L_478ba2
    L_478a03:
        call dword ptr [send_122_49ab00]
        mov edi, eax
        mov eax, dword ptr [esi + 0x44]
        test eax, eax
        jnz L_478ab0
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        add edx, 0x20
        push edx
        call dword ptr [dispatch_a13_4918e0]
        add esp, 0x8
        mov dword ptr [esi + 0x44], eax
        test eax, eax
        jz L_478aa5
        lea ecx, dword ptr [esp + 0x10]
        push 0x0
        push ecx
        push eax
        mov dword ptr [esp + 0x1c], 0x41980000
        mov dword ptr [esp + 0x20], 0x40800000
        call dword ptr [send_a16_a18_491990]
        mov edx, dword ptr [esi + 0x44]
        mov eax, 0xff000000
        add esp, 0x8
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi + 0x44]
        mov dword ptr [ecx + 0x10], eax
        mov edx, dword ptr [esi + 0x44]
        mov dword ptr [edx + 0xc], eax
        mov eax, dword ptr [esi + 0x44]
        mov dword ptr [eax + 0x14], 0xff00ff00
        mov ecx, dword ptr [esi + 0x44]
        mov dword ptr [ecx + 0x18], 0xffff0000
        mov ecx, dword ptr [esi + 0x4]
        mov eax, dword ptr [ecx + 0x1c]
        fld dword ptr [ecx + 0x84]
        lea edx, dword ptr [eax + eax*4]
        mov ecx, dword ptr [esi + 0x44]
        shl edx, 0x3
        sub edx, eax
        mov eax, dword ptr [edi + 0xa0]
        fdiv dword ptr [eax + edx*4 + 0x44]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
    L_478aa5:
        mov eax, dword ptr [esi + 0x44]
        test eax, eax
        jz L_478eea
    L_478ab0:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [eax + 0xa0]
        mov ecx, dword ptr [edx + 0x1c]
        fld dword ptr [edx + 0x84]
        lea edi, dword ptr [ecx + ecx*4]
        push ecx
        shl edi, 0x3
        sub edi, ecx
        mov ecx, dword ptr [esi + 0x44]
        fdiv dword ptr [eax + edi*4 + 0x44]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [dispatch_a15_491930]
        mov edx, dword ptr [esi + 0x4]
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x18], eax
        lea eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [esi + 0x44]
        mov edx, dword ptr [edx + 0x8]
        push ecx
        mov dword ptr [esp + 0x28], edx
        fld dword ptr [esp + 0x28]
        fadd dword ptr ds:[0x55c344]
        fstp dword ptr [esp + 0x28]
        call dword ptr [dispatch_a19_491960]
        add esp, 0x10
        jmp L_478eea
    L_478b1e:
        mov edx, dword ptr [esi + 0x4]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478b38:
        mov ecx, dword ptr [esi + 0xc]
        xor eax, eax
        test ecx, ecx
        setnz al
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478b4a:
        mov ecx, dword ptr [esi + 0x4]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_478eea
        mov eax, dword ptr [ecx + 0xc8]
        push 0x0
        push 0x0
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [effect_spawn_479370]
        mov ecx, dword ptr [esi + 0x4]
        add esp, 0x14
        mov edx, dword ptr [ecx + 0x10]
        push 0x0
        push edx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xc], 0x1
    L_478ba2:
        mov eax, dword ptr [esi + 0x44]
        test eax, eax
        jz L_478eea
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x44], 0x0
        jmp L_478eea
    L_478bc2:
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_478cde
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478be9:
        cmp eax, 0xc15
        ja L_478e59
        jz L_478d60
        add eax, 0xfffffdd8
        cmp eax, 0x3e
        ja L_478eea
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_478f5c]
        cmp ecx, 0
        je L_478c17
        cmp ecx, 1
        je L_478d26
        cmp ecx, 2
        je L_478cc8
        cmp ecx, 3
        je L_478d1b
        cmp ecx, 4
        je L_478cf5
        cmp ecx, 5
        je L_478eea
        int 3  // Sprungtabelle 0x478f44 (6 Einträge), ecx vorher geprüft
    L_478c17:
        mov edx, dword ptr [esi + 0x4]
        push 0x0
        push 0x0
        push 0x216
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_478eea
        test edi, edi
        jnz L_478c83
        mov edi, dword ptr [eax + 0xc]
        push 0x0
        or edi, 0x240
        mov dword ptr [eax + 0xc], edi
        mov eax, dword ptr [esi + 0x4]
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xf7ffffff
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [esi + 0x4]
        mov edx, dword ptr [ecx + 0xc4]
        push edx
        call dword ptr [flag7c_bit8_update_49eb90]
        mov eax, dword ptr [esi + 0x4]
        push 0x0
        mov ecx, dword ptr [eax + 0xc4]
        push ecx
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x10
        jmp L_478eea
    L_478c83:
        mov edx, dword ptr [eax + 0xc]
        push 0x1
        and edx, 0xfffffdbf
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [eax + 0x18]
        or ecx, 0x8000000
        mov dword ptr [eax + 0x18], ecx
        mov edx, dword ptr [esi + 0x4]
        mov eax, dword ptr [edx + 0xc4]
        push eax
        call dword ptr [flag7c_bit8_update_49eb90]
        mov ecx, dword ptr [esi + 0x4]
        push 0x1
        mov edx, dword ptr [ecx + 0xc4]
        push edx
        call dword ptr [flag7c_bit10_update_49ebc0]
        add esp, 0x10
        jmp L_478eea
    L_478cc8:
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_478ce8
    L_478cde:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478ce8:
        mov eax, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478cf5:
        cmp dword ptr [esi + 0x14], 0x1
        jnz L_478eea
        mov ecx, dword ptr [esi + 0x4]
        push 0x0
        push edi
        push 0x15
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_478eea
    L_478d1b:
        lea eax, dword ptr [esi + 0x58]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478d26:
        mov eax, dword ptr [esi + 0x4]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0x94]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    L_478d60:
        lea edx, dword ptr [esp + 0x58]
        lea eax, dword ptr [esp + 0x34]
        push edx
        lea ecx, dword ptr [edi + 0x50]
        push eax
        push ecx
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0xbf800000
        call dword ptr [quat_rotate_vec3_53d050]
        mov edx, dword ptr [edi + 0x44]
        mov eax, dword ptr [edi + 0x48]
        lea ebx, dword ptr [edi + 0x44]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x28], edx
        push ecx
        mov dword ptr [esp + 0x30], eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [ebx + 0x8]
        mov eax, dword ptr [ebx + 0x4]
        add esp, 0x8
        mov dword ptr [esp + 0x1c], edx
        mov dword ptr [esp + 0x24], ecx
        fld dword ptr [esp + 0x24]
        fadd dword ptr ds:[0x55c3b0]
        mov dword ptr [esp + 0x20], eax
        lea edx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x4c]
        push edx
        push eax
        lea ecx, dword ptr [esp + 0x48]
        fstp dword ptr [esp + 0x2c]
        push 0x447a0000
        lea edx, dword ptr [esp + 0x28]
        push ecx
        push edx
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0xbf800000
        mov dword ptr [esp + 0x24], 0x49742400
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        add esp, 0x18
        test eax, eax
        jz L_478e36
        fld dword ptr [esp + 0x54]
        fcomp dword ptr [esp + 0x30]
        fnstsw ax
        test ah, 0x41
        jnz L_478e36
        mov eax, dword ptr [esp + 0x54]
        mov dword ptr [esp + 0x30], eax
    L_478e36:
        mov eax, dword ptr [esi + 0x4]
        lea ecx, dword ptr [esp + 0x58]
        lea edx, dword ptr [esp + 0x28]
        push ecx
        mov ecx, dword ptr [eax + 0xc8]
        push edx
        push 0x14
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_478eea
    L_478e59:
        add eax, 0xffffe3ec
        cmp eax, 0x3
        ja L_478eea
        cmp eax, 0
        je L_478ed3
        cmp eax, 1
        je L_478edb
        cmp eax, 2
        je L_478e6e
        cmp eax, 3
        je L_478e80
        int 3  // Sprungtabelle 0x478f9c (4 Einträge), eax vorher geprüft
    L_478e6e:
        test edi, edi
        mov dword ptr [esi + 0x60], edi
        mov dword ptr [esi + 0x5c], ebp
        jz L_478eea
        mov eax, dword ptr [esi]
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_478eea
    L_478e80:
        cmp edi, 0x1
        jnz L_478ec1
        mov edx, dword ptr [esi]
        or edx, 0x4
        mov dword ptr [esi], edx
        mov edx, dword ptr [ebp + 0x4]
        mov dword ptr [esi + 0x84], edx
        mov eax, dword ptr [ebp + 0x8]
        mov dword ptr [esi + 0x88], eax
        mov ecx, dword ptr [ebp + 0x4]
        xor eax, eax
        test ecx, ecx
        jbe L_478eea
        add esi, 0x64
    L_478eaa:
        mov ecx, dword ptr [ebp]
        inc eax
        add esi, 0x4
        mov edx, dword ptr [ecx + eax*4 - 0x4]
        mov dword ptr [esi - 0x4], edx
        mov ecx, dword ptr [ebp + 0x4]
        cmp eax, ecx
        jc L_478eaa
        jmp L_478eea
    L_478ec1:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x84], 0x0
        and al, 0xfb
        mov dword ptr [esi], eax
        jmp L_478eea
    L_478ed3:
        mov dword ptr [esi + 0x14], edi
        mov dword ptr [esi + 0x18], ebp
        jmp L_478eea
    L_478edb:
        mov esi, dword ptr [esi + 0x44]
        test esi, esi
        jz L_478eea
        mov eax, dword ptr [esi + 0x40]
        or al, 0x1
        mov dword ptr [esi + 0x40], eax
    L_478eea:
        mov ecx, dword ptr [esp + 0x90]
        mov edx, dword ptr [esp + 0x94]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x94]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ebp
        mov eax, dword ptr [esp + 0x98]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x74
        ret
    }
}
RE_HOOK(0x478510, entry_d7_message_478510, "8b 44 24 04 83 ec 74");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_47.cpp, node_slot_acquire_471350).
// Ruft u. a. input_dispatch, input_dispatch_14_479fe0, timer_add_537610, heap_alloc_zero; 1 Sprungtabelle als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x479580
__declspec(naked) int __cdecl fn_479580() {
    __asm {
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x14]
        push esi
        cmp ebp, 0x14
        push edi
        ja L_4798bf
        jz L_4798ab
        lea eax, dword ptr [ebp - 0x1]
        cmp eax, 0x7
        ja L_4799ab
        cmp eax, 0
        je L_4795aa
        cmp eax, 1
        je L_479661
        cmp eax, 2
        je L_4799ab
        cmp eax, 3
        je L_4799ab
        cmp eax, 4
        je L_4799ab
        cmp eax, 5
        je L_4799ab
        cmp eax, 6
        je L_4796e1
        cmp eax, 7
        je L_4797ca
        int 3  // Sprungtabelle 0x4799d8 (8 Einträge), eax vorher geprüft
    L_4795aa:
        mov esi, dword ptr [esp + 0x14]
        xor ebx, ebx
        push ebx
        push ebx
        push 0xe13
        push esi
        mov dword ptr ds:[0x5b1c28], esi
        call dword ptr [input_dispatch]
        push ebx
        call dword ptr [input_dispatch_14_479fe0]
        push 0x1
        push ebx
        push 0x1
        push esi
        call dword ptr [timer_add_537610]
        mov dword ptr ds:[0x5b1c38], eax
        mov eax, dword ptr ds:[0x869d3c]
        push 0x28
        push eax
        call dword ptr [heap_alloc_zero]
        push 0x28
        push eax
        call dword ptr [ref_block_new_537910]
        push esi
        push 0x3
        push 0x1
        mov dword ptr ds:[0x5b1c3c], eax
        call dword ptr [input_listener_add_533730]
        add esp, 0x40
        mov dword ptr ds:[0x5b1c40], eax
        mov dword ptr ds:[0x5b1c44], ebx
        mov dword ptr ds:[0x5b1c4c], ebx
        push 0x1
        mov dword ptr ds:[0x5b1cf0], ebx
        mov dword ptr ds:[0x5b1cf8], ebx
        mov dword ptr ds:[0x5b1cf4], ebx
        mov byte ptr ds:[0x5b1cfc], bl
        mov dword ptr ds:[0x5b1dfc], ebx
        mov dword ptr ds:[0x5b1e00], ebx
        mov dword ptr ds:[0x5b1eb4], ebx
        mov dword ptr ds:[0x5b1eb8], ebx
        mov dword ptr ds:[0x5b1e04], ebx
        call dword ptr [swap_5b1cd0_47a520]
        push 0x1
        call dword ptr [swap_5b1cd4_47a540]
        push 0x2
        call dword ptr [swap_5b1eb0_resort_47a560]
        jmp L_4799a8
    L_479661:
        mov eax, dword ptr ds:[0x5b1e04]
        xor ebx, ebx
        cmp eax, ebx
        jz L_479675
        push eax
        call dword ptr [list_destroy_all_4053f0]
        add esp, 0x4
    L_479675:
        mov ecx, dword ptr ds:[0x5b1c40]
        push ecx
        call dword ptr [input_listener_free]
        mov eax, dword ptr ds:[0x5b1c3c]
        add esp, 0x4
        cmp eax, ebx
        jz L_4796b1
        mov edx, dword ptr [eax + 0x8]
        push edx
        call dword ptr [heap_free]
        mov eax, dword ptr ds:[0x5b1c3c]
        add esp, 0x4
        cmp eax, ebx
        jz L_4796b1
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr ds:[0x5b1c3c], ebx
    L_4796b1:
        mov eax, dword ptr ds:[0x5b1c38]
        cmp eax, ebx
        jz L_4796c9
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr ds:[0x5b1c38], ebx
    L_4796c9:
        push 0x5b1c30
        call dword ptr [nodes_destroy_479a00]
        add esp, 0x4
        mov dword ptr ds:[0x5b1c28], ebx
        jmp L_4799ab
    L_4796e1:
        cmp dword ptr ds:[0x5b1cd4], 0x1
        jnz L_4799ab
        mov esi, dword ptr [esp + 0x24]
        mov ebx, 0x0
        mov eax, dword ptr [esi]
        dec eax
        jz L_479717
        dec eax
        jnz L_479799
        mov eax, dword ptr ds:[0x5b1c3c]
        push eax
        push esi
        call dword ptr [timed_state_3_begin_47a120]
        add esp, 0x8
        jmp L_479799
    L_479717:
        cmp dword ptr ds:[0x5b1cd0], 0x1
        jnz L_479799
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        call dword ptr [__ftol]
        push eax
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        call dword ptr [__ftol]
        push eax
        push ebx
        push ebx
        push esi
        call dword ptr [set_4_fields_2ac_533820]
        mov ecx, dword ptr ds:[0x5b1cd8]
        mov edx, dword ptr ds:[0x5b1cdc]
        mov eax, dword ptr ds:[0x5b1cec]
        mov dword ptr ds:[0x5b1ce4], ecx
        mov dword ptr ds:[0x5b1ce8], edx
        mov dword ptr ds:[0x5b1ce0], eax
        mov ecx, dword ptr [esi + 0x28c]
        mov dword ptr ds:[0x5b1cd8], ecx
        mov edx, dword ptr [esi + 0x290]
        mov ecx, dword ptr ds:[0x5b1c3c]
        mov dword ptr ds:[0x5b1cdc], edx
        mov eax, dword ptr [esi + 0x27c]
        push ecx
        push esi
        mov dword ptr ds:[0x5b1cec], eax
        call dword ptr [timed_state_init_47a000]
        add esp, 0x1c
    L_479799:
        mov eax, dword ptr ds:[0x5b1c4c]
        cmp eax, ebx
        jz L_4799ab
        mov ecx, dword ptr [esp + 0x20]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], esi
        mov edx, dword ptr [esp + 0x24]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_4799ab
    L_4797ca:
        call dword ptr [frame_seconds_get]
        fadd dword ptr ds:[0x5b1c44]
        mov eax, dword ptr ds:[0x5b1ce4]
        mov ecx, dword ptr ds:[0x5b1cd8]
        cmp eax, ecx
        fstp dword ptr ds:[0x5b1c44]
        jnz L_47988b
        mov ecx, dword ptr ds:[0x5b1ce8]
        mov eax, dword ptr ds:[0x5b1cdc]
        cmp ecx, eax
        jnz L_47988b
        mov edx, dword ptr ds:[0x5b1ce0]
        mov eax, dword ptr ds:[0x5b1cec]
        cmp edx, eax
        jnz L_47988b
        call dword ptr [frame_seconds_get]
        fadd dword ptr ds:[0x5b1c48]
        fst dword ptr ds:[0x5b1c48]
        fcomp dword ptr ds:[0x55c5c0]
        fnstsw ax
        test ah, 0x41
        jnz L_4799ab
        mov eax, dword ptr ds:[0x5b1e0c]
        test eax, eax
        jnz L_479854
        mov dword ptr ds:[0x5b1eac], 0x0
        mov dword ptr ds:[0x5b1e0c], 0x1
        jmp L_4799ab
    L_479854:
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x5b1eac]
        fst dword ptr ds:[0x5b1eac]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4799ab
        mov dword ptr ds:[0x5b1eac], 0x3f800000
        jmp L_4799ab
    L_47988b:
        xor ebx, ebx
        mov dword ptr ds:[0x5b1c48], 0x0
        push ebx
        mov dword ptr ds:[0x5b1e0c], ebx
        call dword ptr [call_47a170_47a510]
        add esp, 0x4
        jmp L_4799ab
    L_4798ab:
        mov ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr ds:[0x5b1ccc]
        mov dword ptr ds:[0x5b1ccc], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_4798bf:
        cmp ebp, 0x17
        ja L_479982
        jz L_479944
        mov eax, ebp
        sub eax, 0x15
        jz L_479930
        dec eax
        jnz L_4799ab
        mov eax, dword ptr [esp + 0x20]
        mov edi, dword ptr ds:[0x5b1cf0]
        test eax, eax
        mov dword ptr ds:[0x5b1cf0], eax
        jz L_479929
        mov esi, dword ptr [esp + 0x24]
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr ds:[0x5b1ec0], edx
        mov ecx, dword ptr [esi + 0x20]
        lea edx, dword ptr [esp + 0x1c]
        mov dword ptr ds:[0x5b1ec4], ecx
        push edx
        push eax
        call dword ptr [view_point_offset_405500]
        fld dword ptr [esp + 0x24]
        fsub dword ptr [esi + 0x1c]
        add esp, 0x8
        fstp dword ptr ds:[0x5b1cf4]
        fld dword ptr [esp + 0x20]
        fsub dword ptr [esi + 0x20]
        fstp dword ptr ds:[0x5b1cf8]
    L_479929:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_479930:
        mov ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr ds:[0x5b1c4c]
        mov dword ptr ds:[0x5b1c4c], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    L_479944:
        mov edi, dword ptr [esp + 0x20]
        xor ebx, ebx
        cmp edi, ebx
        jz L_47997a
        or ecx, 0xffffffff
        xor eax, eax
        repne scasb
        not ecx
        sub edi, ecx
        mov edx, ecx
        mov esi, edi
        mov edi, 0x5b1cfc
        shr ecx, 0x2
        rep movsd
        mov ecx, edx
        and ecx, 0x3
        rep movsb
        mov dword ptr ds:[0x5b1dfc], 0x5b1cfc
        jmp L_4799ab
    L_47997a:
        mov dword ptr ds:[0x5b1dfc], ebx
        jmp L_4799ab
    L_479982:
        cmp ebp, 0xe13
        jnz L_4799ab
        push 0x5b1c30
        call dword ptr [screen_nodes_create_479a40]
        push 0x5b1c30
        call dword ptr [load_cursor_sprites_47a190]
        push 0x5b1c30
        call dword ptr [tooltip_boxes_load_47a2a0]
    L_4799a8:
        add esp, 0xc
    L_4799ab:
        mov ecx, dword ptr [esp + 0x20]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x30]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x24]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x479580, fn_479580, "53 55 8b 6c 24 14");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_47.cpp, table_entry_02_479520).
// Ruft u. a. collect_cluster_dispatch_47ab10, list_expire_47a670, list_first, message_queue_add_norc_5381f0; Texte
// "CameraState"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl
// für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x47aba0
__declspec(naked) int __cdecl fn_47aba0() {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x64
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x78]
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x7c]
        push edi
        mov edi, dword ptr [esp + 0x88]
        cmp eax, 0x632
        ja L_47af4a
        cmp eax, 0x632
        jz L_47af32
        cmp eax, 0x62a
        ja L_47adbf
        jz L_47ad9e
        cmp eax, 0x626
        ja L_47ad36
        jz L_47acfd
        dec eax
        jz L_47ac8a
        dec eax
        jz L_47ac27
        sub eax, 0x6
        jnz L_47b2e9
        test byte ptr [esi], 0x20
        jnz L_47ac19
        push esi
        call dword ptr [collect_cluster_dispatch_47ab10]
        add esp, 0x4
    L_47ac19:
        push esi
        call dword ptr [list_expire_47a670]
        add esp, 0x4
        jmp L_47b2e9
    L_47ac27:
        lea ebx, dword ptr [esi + 0x10]
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_47ac58
    L_47ac39:
        mov ecx, dword ptr [edi + 0x8]
        push 0x0
        push 0x0
        push 0x2
        push ecx
        call dword ptr [message_queue_add_norc_5381f0]
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x18
        test edi, edi
        jnz L_47ac39
    L_47ac58:
        lea edx, dword ptr [esi + 0x28]
        push edx
        call dword ptr [list_free_all]
        lea eax, dword ptr [esi + 0x20]
        push eax
        call dword ptr [list_free_all]
        lea ecx, dword ptr [esi + 0x18]
        push ecx
        call dword ptr [list_free_all]
        push ebx
        call dword ptr [list_free_all]
        mov edx, dword ptr [esi + 0x4]
        push edx
        call dword ptr [timer_delete]
        add esp, 0x14
        jmp L_47b2e9
    L_47ac8a:
        push 0x1
        push 0x0
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        push 0x0
        push 0x0
        push 0x122
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [eax]
        lea ecx, dword ptr [esi + 0x10]
        push ecx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [list_init]
        lea edx, dword ptr [esi + 0x18]
        push edx
        call dword ptr [list_init]
        lea eax, dword ptr [esi + 0x20]
        push eax
        call dword ptr [list_init]
        lea ecx, dword ptr [esi + 0x28]
        push ecx
        call dword ptr [list_init]
        add esp, 0x20
        mov dword ptr [esi], 0x0
        call dword ptr [send_11b_49adc0]
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [esi + 0x38], 0x42020000
        mov dword ptr [esi + 0x30], 0x0
        jmp L_47b2e9
    L_47acfd:
        test byte ptr [esi], 0x1
        jz L_47ad0f
        push 0x0
        push ebx
        push 0x616
        jmp L_47b2da
    L_47ad0f:
        fild dword ptr [ebx]
        lea eax, dword ptr [esi + 0x38]
        push 0x42480000
        push 0x41700000
        push eax
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        call dword ptr [clamp_float_47b3f0]
        mov eax, dword ptr [esi]
        add esp, 0xc
        and al, 0xfb
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47ad36:
        sub eax, 0x627
        jz L_47ad6d
        dec eax
        jz L_47ad5a
        dec eax
        jnz L_47b2e9
        mov ecx, dword ptr [esi + 0x34]
        push edi
        push ebx
        push 0x61a
        mov edx, dword ptr [ecx + 0x8]
        push edx
        jmp L_47b2e1
    L_47ad5a:
        mov eax, dword ptr [esi + 0x34]
        push edi
        push ebx
        push 0x619
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        jmp L_47b2e1
    L_47ad6d:
        mov al, byte ptr [esi]
        push edi
        test al, 0x9
        push ebx
        jnz L_47ad94
        mov edx, dword ptr [esi + 0x34]
        push 0x617
        mov eax, dword ptr [edx + 0x8]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        and al, 0xef
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47ad94:
        push 0x618
        jmp L_47af18
    L_47ad9e:
        push esi
        call dword ptr [dispatch_614_47a770]
        mov eax, dword ptr [esi + 0x34]
        push edi
        push ebx
        push 0x61b
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_47b2e9
    L_47adbf:
        add eax, 0xfffff9d5
        cmp eax, 0x6
        ja L_47b2e9
        cmp eax, 0
        je L_47add4
        cmp eax, 1
        je L_47ae07
        cmp eax, 2
        je L_47aeaf
        cmp eax, 3
        je L_47aeba
        cmp eax, 4
        je L_47aecb
        cmp eax, 5
        je L_47aeef
        cmp eax, 6
        je L_47af10
        int 3  // Sprungtabelle 0x47b32c (7 Einträge), eax vorher geprüft
    L_47add4:
        push ebx
        push esi
        call dword ptr [list_value_by_obj_10_47a8f0]
        add esp, 0x8
        test eax, eax
        jz L_47b2e9
        push eax
        push esi
        call dword ptr [list_find_by_8_47a8b0]
        add esp, 0x8
        test eax, eax
        jz L_47b2e9
        push eax
        push esi
        call dword ptr [list_filter_copy_47a5f0]
        add esp, 0x8
        jmp L_47b2e9
    L_47ae07:
        mov eax, dword ptr [esi]
        test al, 0x1
        jz L_47ae26
        and al, 0xfe
        push 0x0
        push 0x0
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x38], 0x40f00000
        push 0x614
        jmp L_47b2da
    L_47ae26:
        push esi
        call dword ptr [list_collect_flag23_47a860]
        push esi
        call dword ptr [cluster_groups_47a930]
        mov edx, dword ptr [esi + 0x34]
        lea ebx, dword ptr [esi + 0x10]
        push edx
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x10
        test edi, edi
        jnz L_47ae97
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jnz L_47ae97
        mov eax, dword ptr ds:[0x869d3c]
        push 0xc
        push eax
        call dword ptr [heap_alloc]
        mov ecx, dword ptr [esp + 0x90]
        mov edi, eax
        push ecx
        push esi
        push 0x0
        push 0x0
        push 0xd0
        call dword ptr [table_instance_new_5379f0]
        push edi
        push ebx
        mov dword ptr [edi + 0x8], eax
        call dword ptr [list_push_back]
        mov ecx, dword ptr [esi + 0x30]
        mov eax, dword ptr [esi]
        add esp, 0x24
        inc ecx
        or al, 0x80
        mov dword ptr [esi + 0x30], ecx
        mov dword ptr [esi], eax
    L_47ae97:
        push edi
        push esi
        call dword ptr [list_filter_copy_47a5f0]
        add esp, 0x8
        push 0x0
        push 0x0
        push 0x614
        jmp L_47b2da
    L_47aeaf:
        mov eax, dword ptr [esi]
        or al, 0x4
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47aeba:
        push esi
        call dword ptr [value_class_47a6f0]
        add esp, 0x4
        cmp eax, 0x3
        jz L_47aeda
        inc eax
        jmp L_47aeda
    L_47aecb:
        push esi
        call dword ptr [value_class_47a6f0]
        add esp, 0x4
        cmp eax, 0x1
        jz L_47aeda
        dec eax
    L_47aeda:
        push eax
        push esi
        call dword ptr [set_value_by_class_47a730]
        mov eax, dword ptr [esi]
        add esp, 0x8
        and al, 0xfb
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47aeef:
        mov eax, dword ptr [esi]
        cmp ebx, 0x1
        jnz L_47af03
        or al, 0x8
        mov dword ptr [esi], eax
        and al, 0xef
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47af03:
        and al, 0xf7
        mov dword ptr [esi], eax
        and al, 0xef
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47af10:
        push 0x0
        push ebx
        push 0x61c
    L_47af18:
        mov ecx, dword ptr [esi + 0x34]
        mov edx, dword ptr [ecx + 0x8]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        and al, 0xef
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47af32:
        mov eax, dword ptr [esi]
        test al, 0x10
        jz L_47af41
        and al, 0xef
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47af41:
        or al, 0x10
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47af4a:
        add eax, 0xfffff9cd
        cmp eax, 0xe
        ja L_47b2e9
        cmp eax, 0
        je L_47af5f
        cmp eax, 1
        je L_47af74
        cmp eax, 2
        je L_47af80
        cmp eax, 3
        je L_47af99
        cmp eax, 4
        je L_47afc6
        cmp eax, 5
        je L_47b019
        cmp eax, 6
        je L_47b29f
        cmp eax, 7
        je L_47b2ce
        cmp eax, 8
        je L_47b0da
        cmp eax, 9
        je L_47b10e
        cmp eax, 10
        je L_47b119
        cmp eax, 11
        je L_47b13b
        cmp eax, 12
        je L_47b170
        cmp eax, 13
        je L_47b20b
        cmp eax, 14
        je L_47b273
        int 3  // Sprungtabelle 0x47b348 (15 Einträge), eax vorher geprüft
    L_47af5f:
        mov eax, dword ptr [esi + 0x34]
        push 0x0
        push 0x0
        push 0x61d
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        jmp L_47b2e1
    L_47af74:
        push edi
        push ebx
        push 0x61d
        jmp L_47b2da
    L_47af80:
        mov eax, dword ptr [esi]
        cmp ebx, 0x1
        jnz L_47af90
        and al, 0xfd
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47af90:
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_47b2e9
    L_47af99:
        mov eax, dword ptr [esi]
        cmp ebx, 0x1
        jnz L_47afb3
        push 0x0
        or al, 0x20
        push 0x0
        push 0x630
        mov dword ptr [esi], eax
        push ecx
        jmp L_47b2e1
    L_47afb3:
        push 0x0
        and al, 0xdf
        push 0x0
        push 0x630
        mov dword ptr [esi], eax
        push ecx
        jmp L_47b2e1
    L_47afc6:
        mov ecx, dword ptr [esi + 0x8]
        push 0x2c
        push ecx
        call dword ptr [heap_alloc_zero]
        mov edx, dword ptr [ebx + 0x14]
        mov edi, eax
        mov dword ptr [edi + 0x20], edx
        mov eax, dword ptr [ebx + 0x10]
        mov dword ptr [edi + 0x1c], eax
        mov ecx, dword ptr [ebx + 0xc]
        mov dword ptr [edi + 0x14], ecx
        mov edx, dword ptr [ebx + 0x18]
        mov dword ptr [edi + 0x24], edx
        mov eax, dword ptr [ebx + 0x1c]
        mov dword ptr [edi + 0x28], eax
        mov ecx, dword ptr [ebx]
        mov dword ptr [edi + 0x8], ecx
        fld dword ptr [ebx + 0x4]
        fstp dword ptr [edi + 0xc]
        fld dword ptr [ebx + 0x8]
        fstp dword ptr [edi + 0x10]
        call dword ptr [frame_start_seconds]
        fstp dword ptr [edi + 0x18]
        add esi, 0x28
        push edi
        push esi
        call dword ptr [list_push_back]
        jmp L_47b2e6
    L_47b019:
        mov eax, dword ptr [esp + 0x84]
        xor ebp, ebp
        test eax, eax
        jz L_47b2e9
        mov eax, dword ptr [esi + 0x34]
        lea ebx, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x14], eax
        lea edi, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x10], 0x2
    L_47b040:
        push eax
        push ebx
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_47b057
        push ebx
        call dword ptr [list_first]
        add esp, 0x4
    L_47b057:
        test ebp, ebp
        jnz L_47b065
        cmp eax, dword ptr [esi + 0x34]
        jnz L_47b096
        mov ebp, 0x1
    L_47b065:
        mov dword ptr [edi], 0x0
    L_47b06b:
        mov ecx, dword ptr [esp + 0x10]
        add edi, 0x4
        dec ecx
        mov dword ptr [esp + 0x10], ecx
        jnz L_47b040
        mov edx, dword ptr [esp + 0x84]
        lea edi, dword ptr [esp + 0x14]
        mov ebx, 0x3
        lea esi, dword ptr [edx + 0x1c]
    L_47b08c:
        mov eax, dword ptr [edi]
        test eax, eax
        jnz L_47b09a
        mov dword ptr [esi], eax
        jmp L_47b0be
    L_47b096:
        mov dword ptr [edi], eax
        jmp L_47b06b
    L_47b09a:
        mov dword ptr [esi], 0x1
        lea ecx, dword ptr [esi - 0x1c]
        mov dword ptr [esi + 0x4], 0x0
        mov edx, dword ptr [eax + 0x8]
        push 0x0
        push ecx
        push 0x620
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_47b0be:
        add esi, 0x24
        add edi, 0x4
        dec ebx
        jnz L_47b08c
        mov eax, dword ptr [esp + 0x84]
        mov dword ptr [eax + 0x20], 0x1
        jmp L_47b2e9
    L_47b0da:
        lea edi, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0xc], ebx
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_47b2e9
    L_47b0f3:
        push esi
        call dword ptr [list_delete]
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0xc
        test esi, esi
        jnz L_47b0f3
        jmp L_47b2e9
    L_47b10e:
        mov eax, dword ptr [esi + 0xc]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_47b119:
        cmp ebx, 0x1
        jnz L_47b12c
        push esi
        call dword ptr [dispatch_614_47a770]
        add esp, 0x4
        jmp L_47b2e9
    L_47b12c:
        push 0x0
        push 0x0
        push 0x640
        push ecx
        jmp L_47b2e1
    L_47b13b:
        mov ecx, dword ptr [esi + 0x34]
        push 0x0
        push 0x0
        push 0x623
        mov edx, dword ptr [ecx + 0x8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_47b2e9
        push 0x54
        push eax
        push 0x566670
        call dword ptr [registry_set_binary_bts_531740]
        add esp, 0xc
        jmp L_47b2e9
    L_47b170:
        mov eax, dword ptr [esi + 0x34]
        push 0x0
        push 0x0
        push 0x623
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        test edi, edi
        jz L_47b2e9
        lea edx, dword ptr [esp + 0x20]
        push 0x54
        push edx
        push 0x566670
        call dword ptr [registry_read_struct]
        push esi
        call dword ptr [dispatch_614_47a770]
        mov ecx, dword ptr [esp + 0x64]
        lea eax, dword ptr [edi + 0x34]
        add esp, 0x10
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x58]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x5c]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [edi + 0x20], edx
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [edi + 0x24], eax
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [edi + 0x1c], ecx
        mov eax, dword ptr [esp + 0x30]
        lea edx, dword ptr [edi + 0x10]
        add edi, 0x28
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esp + 0x48]
        mov dword ptr [edi], ecx
        mov edx, dword ptr [esp + 0x4c]
        mov dword ptr [edi + 0x4], edx
        mov eax, dword ptr [esp + 0x50]
        mov dword ptr [edi + 0x8], eax
        jmp L_47b2e9
    L_47b20b:
        push 0x0
        push 0x0
        push 0x630
        push ecx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 0x34]
        and ecx, 0xfffffffe
        push 0x0
        or ecx, 0x4
        push 0x0
        mov dword ptr [esi], ecx
        mov eax, dword ptr [edx + 0x8]
        push 0x614
        push eax
        call dword ptr [input_dispatch]
        lea edi, dword ptr [esi + 0x10]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x24
        test esi, esi
        jz L_47b2e9
    L_47b24f:
        mov ecx, dword ptr [esi + 0x8]
        push 0x0
        push 0x0
        push 0x624
        push ecx
        call dword ptr [input_dispatch]
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x18
        test esi, esi
        jnz L_47b24f
        jmp L_47b2e9
    L_47b273:
        mov edx, dword ptr [esp + 0x88]
        mov ecx, dword ptr [esi + 0x34]
        mov eax, dword ptr [esp + 0x84]
        push edx
        mov edx, dword ptr [ecx + 0x8]
        push eax
        push 0x625
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_47b29f:
        test byte ptr [esi], 0x80
        jz L_47b2c4
        mov eax, dword ptr [esi + 0x34]
        push 0x0
        push 0x0
        push 0x621
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_47b2c4:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_47b2ce:
        test byte ptr [esi], 0x80
        jz L_47b2e9
        push edi
        push ebx
        push 0x622
    L_47b2da:
        mov edx, dword ptr [esi + 0x34]
        mov eax, dword ptr [edx + 0x8]
        push eax
    L_47b2e1:
        call dword ptr [input_dispatch]
    L_47b2e6:
        add esp, 0x10
    L_47b2e9:
        mov edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x84]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x94]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x88]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x88]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    }
}
RE_HOOK(0x47aba0, fn_47aba0, "8b 4c 24 04 83 ec 64");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_47.cpp, table_entry_cf_47ab40).
// Ruft u. a. camera_update_47bfa0, clamp_float_47b3f0, float_range_wrap_47bce0, orbit_target_offset_47bd50; 3
// Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x47b420
__declspec(naked) int __cdecl fn_47b420() {
    __asm {
        mov edx, dword ptr [esp + 0x4]
        sub esp, 0x58
        mov eax, dword ptr [edx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x68]
        push ebp
        mov ebp, dword ptr [esp + 0x74]
        push esi
        mov esi, dword ptr [eax + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x78]
        cmp ebx, 0x61c
        ja L_47b80a
        cmp ebx, 0x61c
        jz L_47b67a
        cmp ebx, 0x617
        ja L_47b58d
        jz L_47b53b
        cmp ebx, 0x614
        ja L_47b510
        jz L_47b4e9
        mov eax, ebx
        dec eax
        jz L_47b4a7
        sub eax, 0x612
        jnz L_47baa0
        mov ecx, dword ptr [edi]
        mov dword ptr [esi + 0x10], ecx
        fld dword ptr [edi + 0x4]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [edi + 0x8]
        fstp dword ptr [esi + 0x18]
        mov edx, dword ptr [ebp]
        mov dword ptr [esi + 0x1c], edx
        mov eax, dword ptr [ebp + 0x4]
        mov dword ptr [esi + 0x20], eax
        jmp L_47baa0
    L_47b4a7:
        mov eax, 0x42480000
        mov ecx, 0x3f000000
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x18], eax
        mov dword ptr [esi + 0x28], eax
        mov dword ptr [esi + 0x2c], eax
        mov dword ptr [esi + 0x30], eax
        xor eax, eax
        mov dword ptr [esi + 0x20], ecx
        mov dword ptr [esi + 0x1c], 0x40490fdb
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x48], eax
        mov dword ptr [esi + 0x4c], eax
        mov dword ptr [esi + 0x8], edi
        mov dword ptr [esi + 0x4], edx
        mov dword ptr [esi + 0xc], eax
        mov dword ptr [esi + 0x40], ecx
        jmp L_47baa0
    L_47b4e9:
        test edi, edi
        jz L_47baa0
        fld dword ptr [esi + 0x28]
        mov eax, dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0x10]
        fld dword ptr [esi + 0x2c]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [esi + 0x30]
        and al, 0xfe
        fstp dword ptr [esi + 0x18]
        mov dword ptr [esi + 0xc], eax
        jmp L_47baa0
    L_47b510:
        mov eax, ebx
        sub eax, 0x615
        jz L_47b52d
        dec eax
        jnz L_47baa0
        fild dword ptr [edi]
        fsubr dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        jmp L_47baa0
    L_47b52d:
        push esi
        call dword ptr [camera_update_47bfa0]
        add esp, 0x4
        jmp L_47baa0
    L_47b53b:
        fild dword ptr [edi]
        lea eax, dword ptr [esi + 0x20]
        push 0x3fc90fdb
        push 0x0
        push eax
        fstp dword ptr [esp + 0x80]
        fild dword ptr [ebp]
        fmul dword ptr ds:[0x55c31c]
        fadd dword ptr [eax]
        fstp dword ptr [eax]
        call dword ptr [clamp_float_47b3f0]
        fld dword ptr [esp + 0x80]
        fmul dword ptr ds:[0x55c31c]
        lea eax, dword ptr [esi + 0x1c]
        push eax
        fsubr dword ptr [eax]
        fstp dword ptr [eax]
        call dword ptr [float_range_wrap_47bce0]
        lea ecx, dword ptr [esi + 0x44]
        push ecx
        push esi
        call dword ptr [orbit_target_offset_47bd50]
        add esp, 0x18
        jmp L_47baa0
    L_47b58d:
        lea eax, dword ptr [ebx - 0x618]
        cmp eax, 0x3
        ja L_47baa0
        cmp eax, 0
        je L_47b5a3
        cmp eax, 1
        je L_47b5eb
        cmp eax, 2
        je L_47b60a
        cmp eax, 3
        je L_47b629
        int 3  // Sprungtabelle 0x47bac8 (4 Einträge), eax vorher geprüft
    L_47b5a3:
        fild dword ptr [edi]
        lea eax, dword ptr [esi + 0x44]
        push 0x40490fdb
        push 0x0
        push eax
        fstp dword ptr [esp + 0x80]
        fild dword ptr [ebp]
        fmul dword ptr ds:[0x55c31c]
        fsubr dword ptr [eax]
        fstp dword ptr [eax]
        call dword ptr [clamp_float_47b3f0]
        fld dword ptr [esp + 0x80]
        fmul dword ptr ds:[0x55c31c]
        lea eax, dword ptr [esi + 0x4c]
        push eax
        fsubr dword ptr [eax]
        fstp dword ptr [eax]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x10
        jmp L_47baa0
    L_47b5eb:
        test edi, edi
        jz L_47baa0
        mov edx, dword ptr [edi]
        lea eax, dword ptr [esi + 0x44]
        push eax
        push esi
        mov dword ptr [esi + 0x20], edx
        call dword ptr [orbit_target_offset_47bd50]
        add esp, 0x8
        jmp L_47baa0
    L_47b60a:
        test edi, edi
        jz L_47baa0
        mov ecx, dword ptr [edi]
        lea edx, dword ptr [esi + 0x44]
        push edx
        push esi
        mov dword ptr [esi + 0x1c], ecx
        call dword ptr [orbit_target_offset_47bd50]
        add esp, 0x8
        jmp L_47baa0
    L_47b629:
        fild dword ptr [edi]
        fstp dword ptr [esp + 0x14]
        fild dword ptr [ebp]
        fstp dword ptr [esp + 0x10]
        call dword ptr [frame_seconds_capped]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x74]
        fmul dword ptr [esp + 0x10]
        push esi
        push ecx
        fmul dword ptr ds:[0x55c778]
        fstp dword ptr [esp]
        call dword ptr [move_by_angle_47bc50]
        fld dword ptr [esp + 0x7c]
        fmul dword ptr [esp + 0x1c]
        add esp, 0x8
        fmul dword ptr ds:[0x55c340]
        push esi
        push ecx
        fstp dword ptr [esp]
        call dword ptr [move_by_angle_47bca0]
        add esp, 0x8
        jmp L_47baa0
    L_47b67a:
        lea eax, dword ptr [esp + 0x18]
        push eax
        push esi
        call dword ptr [list_avg_vec3_47bb20]
        add esp, 0x8
        test eax, eax
        jz L_47baa0
        fld dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x74]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        push ecx
        faddp st(1), st
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [esp + 0x1c]
        faddp st(1), st
        fstp dword ptr [esp]
        call dword ptr [sqrt_guarded_53c9f0]
        fdivr dword ptr [esp + 0x78]
        fstp dword ptr [esp]
        call dword ptr [fld_arg_jump_54e1c0_53c580]
        fld dword ptr [esp + 0x1c]
        fcomp qword ptr ds:[0x55c590]
        add esp, 0x4
        fnstsw ax
        test ah, 0x41
        jnz L_47b6e3
        fmul dword ptr ds:[0x55c3a8]
    L_47b6e3:
        lea eax, dword ptr [edi - 0x1]
        cmp eax, 0x8
        ja L_47b7f7
        cmp eax, 0
        je L_47b6f6
        cmp eax, 1
        je L_47b716
        cmp eax, 2
        je L_47b736
        cmp eax, 3
        je L_47b756
        cmp eax, 4
        je L_47b776
        cmp eax, 5
        je L_47b796
        cmp eax, 6
        je L_47b7b6
        cmp eax, 7
        je L_47b7dc
        cmp eax, 8
        je L_47b7d6
        int 3  // Sprungtabelle 0x47bad8 (9 Einträge), eax vorher geprüft
    L_47b6f6:
        fadd dword ptr ds:[0x55c774]
        mov dword ptr [esi + 0x20], 0x3f000000
        add esi, 0x1c
        push esi
        fstp dword ptr [esi]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b716:
        fadd dword ptr ds:[0x55c338]
        mov dword ptr [esi + 0x20], 0x3f000000
        add esi, 0x1c
        push esi
        fstp dword ptr [esi]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b736:
        fadd dword ptr ds:[0x55c770]
        mov dword ptr [esi + 0x20], 0x3f000000
        add esi, 0x1c
        push esi
        fstp dword ptr [esi]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b756:
        fadd dword ptr ds:[0x55c3c0]
        mov dword ptr [esi + 0x20], 0x3f000000
        add esi, 0x1c
        push esi
        fstp dword ptr [esi]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b776:
        fadd dword ptr ds:[0x55c338]
        mov dword ptr [esi + 0x20], 0x3fc90fdb
        add esi, 0x1c
        push esi
        fstp dword ptr [esi]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b796:
        fadd dword ptr ds:[0x55c76c]
        mov dword ptr [esi + 0x20], 0x3f000000
        add esi, 0x1c
        push esi
        fstp dword ptr [esi]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b7b6:
        fadd dword ptr ds:[0x55c5b0]
        mov dword ptr [esi + 0x20], 0x3f000000
        add esi, 0x1c
        push esi
        fstp dword ptr [esi]
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b7d6:
        fadd dword ptr ds:[0x55c768]
    L_47b7dc:
        fstp dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x20], 0x3f000000
        add esi, 0x1c
        push esi
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b7f7:
        add esi, 0x1c
        push esi
        fstp st
        call dword ptr [float_range_wrap_47bce0]
        add esp, 0x4
        jmp L_47baa0
    L_47b80a:
        lea eax, dword ptr [ebx - 0x61d]
        cmp eax, 0x8
        ja L_47baa0
        cmp eax, 0
        je L_47b820
        cmp eax, 1
        je L_47b8ad
        cmp eax, 2
        je L_47b8d5
        cmp eax, 3
        je L_47b902
        cmp eax, 4
        je L_47ba80
        cmp eax, 5
        je L_47ba8b
        cmp eax, 6
        je L_47b939
        cmp eax, 7
        je L_47b943
        cmp eax, 8
        je L_47b9f6
        int 3  // Sprungtabelle 0x47bafc (9 Einträge), eax vorher geprüft
    L_47b820:
        call dword ptr [global_5b7f18_get]
        add eax, 0x24
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x18], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x1c], edx
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20], ecx
        lea ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [eax + 0xc]
        lea eax, dword ptr [esp + 0x18]
        push eax
        push ecx
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [quat_to_matrix4_53cb90]
        mov edx, dword ptr [esp + 0x58]
        mov eax, dword ptr [esp + 0x48]
        push edx
        push eax
        call dword ptr [fpu_atan2]
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x84]
        push ecx
        push edx
        call dword ptr [fpu_atan2]
        mov eax, dword ptr [esp + 0x8c]
        add esp, 0x18
        fstp dword ptr [esi + 0x4c]
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x48], 0x0
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [eax + 0x18]
        add eax, 0x18
        mov dword ptr [esi + 0x10], ecx
        fld dword ptr [eax + 0x4]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [eax + 0x8]
        fstp dword ptr [esi + 0x18]
        jmp L_47baa0
    L_47b8ad:
        mov edx, dword ptr [edi]
        mov dword ptr [esi + 0x10], edx
        fld dword ptr [edi + 0x4]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [edi + 0x8]
        fstp dword ptr [esi + 0x18]
        mov eax, dword ptr [ebp]
        mov dword ptr [esi + 0x44], eax
        mov ecx, dword ptr [ebp + 0x4]
        mov dword ptr [esi + 0x48], ecx
        mov edx, dword ptr [ebp + 0x8]
        mov dword ptr [esi + 0x4c], edx
        jmp L_47baa0
    L_47b8d5:
        lea eax, dword ptr [edi + 0xc]
        lea ecx, dword ptr [esi + 0x44]
        push eax
        push ecx
        call dword ptr [euler_xyz_to_quat_53d170]
        fld dword ptr [esi + 0x28]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x2c]
        fstp dword ptr [edi + 0x4]
        fld dword ptr [esi + 0x30]
        fstp dword ptr [edi + 0x8]
        add esp, 0x8
        mov dword ptr [edi + 0x1c], 0x3f800000
        jmp L_47baa0
    L_47b902:
        lea edx, dword ptr [esi + 0x34]
        lea eax, dword ptr [edi + 0xc]
        add esi, 0x28
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov ecx, dword ptr [esi]
        mov eax, edi
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esi + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esi + 0x8]
        mov dword ptr [edi + 0x18], 0x3f800000
        mov dword ptr [eax + 0x8], ecx
        jmp L_47baa0
    L_47b939:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_47b943:
        mov edx, dword ptr [esi + 0xc]
        mov ebx, dword ptr [esi + 0x8]
        mov ecx, dword ptr [esi + 0x4]
        or edx, 0x1
        mov dword ptr [esi + 0xc], edx
        mov edx, dword ptr [ebx + 0x34]
        mov eax, dword ptr [edx + 0x8]
        cmp eax, ecx
        jnz L_47b974
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        lea ecx, dword ptr [esi + 0x10]
        push eax
        push ecx
        call dword ptr [vec3_distance_53c990]
        fstp dword ptr [ebx + 0x38]
        add esp, 0x8
    L_47b974:
        call dword ptr [global_5b7f18_get]
        add eax, 0x24
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x18], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x1c], ecx
        lea ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [eax + 0x8]
        push ecx
        mov dword ptr [esp + 0x24], edx
        lea edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [eax + 0xc]
        push edx
        mov dword ptr [esp + 0x2c], eax
        call dword ptr [quat_to_matrix4_53cb90]
        mov eax, dword ptr [esp + 0x58]
        mov ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        call dword ptr [fpu_atan2]
        mov edx, dword ptr [esp + 0x38]
        mov eax, dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x24]
        push edx
        push eax
        call dword ptr [fpu_atan2]
        mov ecx, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esi + 0x34]
        fstp dword ptr [esi + 0x4c]
        add esp, 0x18
        mov ebx, dword ptr [esp + 0x74]
        xor eax, eax
        mov dword ptr [esi + 0x44], ecx
        mov dword ptr [edx], ecx
        mov ecx, eax
        mov dword ptr [esi + 0x48], eax
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esi + 0x4c]
        mov dword ptr [edx + 0x8], ecx
        jmp L_47baa0
    L_47b9f6:
        mov edi, dword ptr [esp + 0x78]
        test edi, edi
        jnz L_47ba08
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_47ba08:
        fld dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x78], 0x0
        call dword ptr [crt_asin_54e390]
        fadd dword ptr ds:[0x55c3c0]
        mov edx, dword ptr [edi]
        mov eax, dword ptr [edi + 0x4]
        push edx
        push eax
        fstp dword ptr [esp + 0x7c]
        call dword ptr [fpu_atan2]
        fsub dword ptr ds:[0x55c3c0]
        mov edx, dword ptr [esp + 0x7c]
        mov eax, dword ptr [esp + 0x80]
        lea ecx, dword ptr [esi + 0x34]
        push esi
        fstp dword ptr [esp + 0x88]
        fld dword ptr [edi + 0x30]
        fstp dword ptr [esi + 0x28]
        fld dword ptr [edi + 0x34]
        fstp dword ptr [esi + 0x2c]
        fld dword ptr [edi + 0x38]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x88]
        fstp dword ptr [esi + 0x30]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [camera_apply_view_47be00]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_47ba80:
        lea eax, dword ptr [esi + 0x34]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_47ba8b:
        mov eax, edi
        add esi, 0x34
        mov ecx, dword ptr [eax]
        mov dword ptr [esi], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esi + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x8], eax
    L_47baa0:
        mov edx, dword ptr [esp + 0x70]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x78]
        mov ecx, esp
        push edx
        push eax
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edi
        mov dword ptr [ecx + 0x8], ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    }
}
RE_HOOK(0x47b420, fn_47b420, "8b 54 24 04 83 ec 58");

// Nachrichtenfunktion des Tabelleneintrags 0xd1 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. timer_add_537610, input_device_at, heap_alloc_zero, ref_block_new_537910; Texte
// "st_UserInput():_Get_the_hook", "st_UserInput(Small_Map_Bar)"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x480d40
__declspec(naked) int __cdecl entry_d1_message_480d40(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        mov edx, dword ptr [esp + 0xc]
        sub esp, 0x20
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        lea eax, dword ptr [edx - 0x1]
        push edi
        cmp eax, 0x7
        ja L_48118a
        cmp eax, 0
        je L_480d68
        cmp eax, 1
        je L_480e90
        cmp eax, 2
        je L_48118a
        cmp eax, 3
        je L_48118a
        cmp eax, 4
        je L_48118a
        cmp eax, 5
        je L_48118a
        cmp eax, 6
        je L_480ef0
        cmp eax, 7
        je L_480f9c
        int 3  // Sprungtabelle 0x4811c0 (8 Einträge), eax vorher geprüft
    L_480d68:
        xor edi, edi
        push 0x1
        push edi
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        push edi
        mov dword ptr [esi + 0x4], eax
        call dword ptr [input_device_at]
        mov dword ptr [esi + 0x8], eax
        mov eax, dword ptr ds:[0x869d3c]
        push 0x28
        push eax
        call dword ptr [heap_alloc_zero]
        push 0x28
        push eax
        call dword ptr [ref_block_new_537910]
        mov dword ptr [esi + 0xc], eax
        call dword ptr [global_5b7ecc_get]
        push 0x60
        lea ecx, dword ptr [esi + 0x74]
        push edi
        push ecx
        mov dword ptr [esi + 0x10], eax
        mov dword ptr [esi + 0x28], edi
        mov dword ptr [esi + 0x2c], edi
        mov dword ptr [esi + 0x30], edi
        mov dword ptr [esi + 0x34], edi
        mov dword ptr [esi + 0x3c], 0x20
        mov dword ptr [esi + 0x38], 0x29
        mov dword ptr [esi + 0x40], 0x1b
        mov dword ptr [esi + 0x44], 0x1
        mov dword ptr [esi], 0x40
        mov dword ptr [esi + 0x110], edi
        mov dword ptr [esi + 0x10c], edi
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x58], edi
        mov dword ptr [esi + 0x54], edi
        mov dword ptr [esi + 0x5c], 0x80
        mov dword ptr [esi + 0x60], edi
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi + 0x68], edi
        mov dword ptr [esi + 0x6c], edi
        mov dword ptr [esi + 0x70], edi
        mov dword ptr [esi + 0xf4], edi
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, 0x3f800000
        mov dword ptr [esi + 0x12c], edi
        mov dword ptr [esi + 0x128], eax
        mov dword ptr [esi + 0x130], edi
        mov dword ptr [esi + 0x134], eax
        mov dword ptr [esi + 0x138], edi
        call dword ptr [global_5b7ec4_get]
        mov edx, dword ptr [eax + 0x2c]
        push 0x20
        lea eax, dword ptr [esp + 0x44]
        push edi
        mov ebx, dword ptr [edx + 0x8]
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        add esp, 0x3c
        mov dword ptr [esp + 0x2c], 0x3f800000
        add esi, 0xd4
        mov ebp, 0x8
    L_480e5d:
        mov edx, dword ptr [ebx + 0x248]
        lea ecx, dword ptr [esp + 0x10]
        push edi
        push ecx
        push edi
        push edi
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov dword ptr [esi], eax
        mov edx, dword ptr [eax + 0xc]
        add esp, 0x18
        or edx, 0x40
        add esi, 0x4
        dec ebp
        mov dword ptr [eax + 0xc], edx
        jnz L_480e5d
        jmp L_48118a
    L_480e90:
        lea ebx, dword ptr [esi + 0xd4]
        mov ebp, 0x8
        xor edi, edi
    L_480e9d:
        mov eax, dword ptr [ebx]
        cmp eax, edi
        jz L_480eae
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [ebx], edi
    L_480eae:
        add ebx, 0x4
        dec ebp
        jnz L_480e9d
        mov eax, dword ptr [esi + 0xc]
        cmp eax, edi
        jz L_480edf
        mov edx, dword ptr [eax]
        dec edx
        mov dword ptr [eax], edx
        mov eax, dword ptr [esi + 0xc]
        cmp dword ptr [eax], edi
        jnz L_480edf
        mov eax, dword ptr [eax + 0x8]
        push eax
        call dword ptr [heap_free]
        mov ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [heap_free]
        add esp, 0x8
        mov dword ptr [esi + 0xc], edi
    L_480edf:
        mov edx, dword ptr [esi + 0x4]
        push edx
        call dword ptr [timer_delete]
        add esp, 0x4
        jmp L_48118a
    L_480ef0:
        mov ebx, dword ptr [esp + 0x44]
        mov eax, dword ptr [ebx]
        cmp eax, 0x2
        jnz L_480f0a
        push ebx
        push esi
        call dword ptr [st_user_input_47ca70]
        add esp, 0x8
        jmp L_48118e
    L_480f0a:
        cmp eax, 0x1
        jnz L_48118e
        xor edi, edi
        push edi
        call dword ptr [input_device_at]
        add esp, 0x4
        cmp ebx, eax
        jnz L_48118e
        mov eax, dword ptr [ebx + 0x28c]
        push ebx
        mov dword ptr [esi + 0x48], eax
        mov ecx, dword ptr [ebx + 0x290]
        push esi
        mov dword ptr [esi + 0x4c], ecx
        call dword ptr [input_update_47ed40]
        mov al, byte ptr [esi + 0x5c]
        add esp, 0x8
        test al, 0x1
        jz L_480f73
        mov eax, dword ptr [esi + 0x68]
        cmp eax, 0x2
        jnz L_480f5a
        push edi
        push edi
        push 0x26e
        jmp L_480f6a
    L_480f5a:
        cmp eax, 0x1
        jnz L_480f62
        push edi
        jmp L_480f64
    L_480f62:
        push 0x1
    L_480f64:
        push edi
        push 0x266
    L_480f6a:
        push esi
        call dword ptr [sub_47c8b0]
        add esp, 0x10
    L_480f73:
        cmp dword ptr [esi + 0x68], 0x18
        jnz L_480f92
        mov ecx, dword ptr [esi + 0x54]
        mov eax, 0x5
        cmp ecx, eax
        jnz L_48118e
        cmp dword ptr [esi + 0x50], eax
        jz L_48118e
    L_480f92:
        call dword ptr [set_flag40_slots_480d10]
        jmp L_48118e
    L_480f9c:
        test byte ptr [esi + 0x5c], 0x40
        jnz L_480fb1
        call dword ptr [global_5b7f14_get]
        push eax
        push esi
        call dword ptr [drag_rect_draw_47f250]
        add esp, 0x8
    L_480fb1:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x60]
        mov eax, dword ptr [esi + 0x5c]
        test al, 0x8
        fstp dword ptr [esi + 0x60]
        jz L_481052
        test al, 0x4
        jz L_481052
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x64]
        mov eax, dword ptr [esi + 0x5c]
        and al, 0xef
        mov dword ptr [esi + 0x5c], eax
        mov ecx, eax
        fstp dword ptr [esi + 0x64]
        fild dword ptr [esi + 0x48]
        fld st
        fsub dword ptr [esi + 0x120]
        fcom dword ptr ds:[0x55c680]
        fnstsw ax
        test ah, 0x1
        jnz L_48100b
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_481013
        jmp L_48100d
    L_48100b:
        fstp st
    L_48100d:
        or ecx, 0x10
        mov dword ptr [esi + 0x5c], ecx
    L_481013:
        fild dword ptr [esi + 0x4c]
        fld st
        fsub dword ptr [esi + 0x124]
        fcom dword ptr ds:[0x55c680]
        fnstsw ax
        test ah, 0x1
        jnz L_48103a
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_481044
        jmp L_48103c
    L_48103a:
        fstp st
    L_48103c:
        mov eax, dword ptr [esi + 0x5c]
        or al, 0x10
        mov dword ptr [esi + 0x5c], eax
    L_481044:
        fxch st(1)
        fstp dword ptr [esi + 0x120]
        fstp dword ptr [esi + 0x124]
    L_481052:
        mov ecx, dword ptr [esi + 0x5c]
        xor edi, edi
        test cl, 0x2
        jz L_4810fd
        test cl, 0x1
        jnz L_4810fd
        fild dword ptr [esi + 0x48]
        xor edx, edx
        fsub dword ptr [esi + 0x120]
        fcom dword ptr ds:[0x55c680]
        fnstsw ax
        test ah, 0x1
        jnz L_481090
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_481097
        jmp L_481092
    L_481090:
        fstp st
    L_481092:
        mov edx, 0x1
    L_481097:
        fild dword ptr [esi + 0x4c]
        fsub dword ptr [esi + 0x124]
        fcom dword ptr ds:[0x55c680]
        fnstsw ax
        test ah, 0x1
        jnz L_4810c0
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jz L_4810c2
        cmp edx, edi
        jz L_4810da
        jmp L_4810c2
    L_4810c0:
        fstp st
    L_4810c2:
        test ch, 0x2
        jnz L_4810d0
        push esi
        call dword ptr [copy_pos_47efe0]
        add esp, 0x4
    L_4810d0:
        mov eax, dword ptr [esi + 0x5c]
        and al, 0xfd
        mov dword ptr [esi + 0x5c], eax
        jmp L_4810fd
    L_4810da:
        fld dword ptr [esi + 0x60]
        fcomp dword ptr ds:[0x55c34c]
        fnstsw ax
        test ah, 0x41
        jnz L_4810fd
        or ecx, 0x1
        push 0x569010
        mov dword ptr [esi + 0x5c], ecx
        call dword ptr [bt_log]
        add esp, 0x4
    L_4810fd:
        push esi
        call dword ptr [state_flag1_clear_dispatch_47dec0]
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x8
        cmp eax, 0x1
        jz L_481180
        test byte ptr [esi + 0x5c], 0x40
        jnz L_481180
        mov eax, dword ptr ds:[0x5b1ec8]
        cmp eax, edi
        jle L_48118a
        cmp eax, 0x1
        jnz L_481178
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [input_dispatch_1718_530d00]
        add esp, 0x4
        cmp eax, 0x1
        jz L_481178
        test byte ptr [esi + 0x5c], 0x40
        jnz L_481178
        call dword ptr [send_b17_via_5b7efc_4f78d0]
        mov ebx, eax
        call dword ptr [send_b16_via_5b7f00_4f59c0]
        cmp ebx, edi
        jnz L_481178
        cmp eax, edi
        jnz L_481178
        push 0x568ff0
        call dword ptr [bt_log]
        call dword ptr [send_b14_via_5b7f00_4f5980]
        mov edx, dword ptr [esi + 0x5c]
        push edi
        or edx, 0x20
        mov dword ptr [esi + 0x5c], edx
        call dword ptr [send_b2a_via_5b7efc_4f78b0]
        add esp, 0x8
    L_481178:
        dec dword ptr ds:[0x5b1ec8]
        jmp L_48118a
    L_481180:
        mov dword ptr ds:[0x5b1ec8], 0x3
    L_48118a:
        mov ebx, dword ptr [esp + 0x44]
    L_48118e:
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [esp + 0x40]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], ebx
        mov edx, dword ptr [esp + 0x44]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x20
        ret
    }
}
RE_HOOK(0x480d40, entry_d1_message_480d40, "8b 4c 24 04 8b 54 24 0c");

// Nachrichtenfunktion des Tabelleneintrags 0xd2 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. timer_add_537610, timer_delete, global_5d2220_get, global_5b1908_get; Texte
// "Edit(Green)", "Edit(Red)"; 11 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x481da0
__declspec(naked) int __cdecl entry_d2_message_481da0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        sub esp, 0x314
        dec eax
        push ebx
        push ebp
        push esi
        cmp eax, 0x7
        push edi
        ja L_4850a5
        cmp eax, 0
        je L_481dbf
        cmp eax, 1
        je L_481e07
        cmp eax, 2
        je L_4850a5
        cmp eax, 3
        je L_4850a5
        cmp eax, 4
        je L_4850a5
        cmp eax, 5
        je L_4850a5
        cmp eax, 6
        je L_481f43
        cmp eax, 7
        je L_481e26
        int 3  // Sprungtabelle 0x4850ec (8 Einträge), eax vorher geprüft
    L_481dbf:
        mov ecx, dword ptr [esp + 0x328]
        push 0x1
        push 0x0
        push 0x1
        push ecx
        mov dword ptr ds:[0x5b1f64], 0x1
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr ds:[0x5b1f60], eax
        mov dword ptr ds:[0x5d2118], 0x0
        mov dword ptr ds:[0x5d2114], 0x0
        mov dword ptr ds:[0x5d2110], 0x0
        jmp L_4850a5
    L_481e07:
        mov eax, dword ptr ds:[0x5b1f60]
        xor esi, esi
        cmp eax, esi
        jz L_481e1b
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_481e1b:
        mov dword ptr ds:[0x5b1f64], esi
        jmp L_4850a5
    L_481e26:
        call dword ptr [global_5d2220_get]
        test eax, eax
        jz L_4850a5
        mov eax, dword ptr ds:[0x5b1f18]
        cmp eax, 0x3
        ja L_481ea0
        cmp eax, 0
        je L_481e59
        cmp eax, 1
        je L_481e44
        cmp eax, 2
        je L_481e6e
        cmp eax, 3
        je L_481e83
        int 3  // Sprungtabelle 0x48510c (4 Einträge), eax vorher geprüft
    L_481e44:
        push 0x56918c
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_append_481a80]
        add esp, 0x8
        jmp L_481ea0
    L_481e59:
        push 0x569180
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_append_481a80]
        add esp, 0x8
        jmp L_481ea0
    L_481e6e:
        push 0x569174
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_append_481a80]
        add esp, 0x8
        jmp L_481ea0
    L_481e83:
        mov edx, dword ptr ds:[0x5b1f1c]
        add edx, 0x3
        push edx
        push 0x569164
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_append_481a80]
        add esp, 0xc
    L_481ea0:
        mov eax, dword ptr ds:[0x5b3134]
        test eax, eax
        jz L_481ebe
        push 0x569154
        push 0x7
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_format_at_481a40]
        add esp, 0xc
    L_481ebe:
        mov eax, dword ptr ds:[0x569050]
        push eax
        push 0x569148
        push 0x8
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_format_at_481a40]
        mov ecx, dword ptr ds:[0x569060]
        mov edx, dword ptr ds:[0x569058]
        add esp, 0x10
        mov eax, dword ptr ds:[0x56905c]
        neg ecx
        sbb ecx, ecx
        and ecx, 0xfffffff6
        add ecx, 0x58
        neg edx
        sbb edx, edx
        push ecx
        and edx, 0xffffffee
        mov ecx, dword ptr ds:[0x569054]
        add edx, 0x58
        neg eax
        sbb eax, eax
        push edx
        and al, 0xfc
        mov edx, dword ptr ds:[0x5b3130]
        add eax, 0x58
        neg ecx
        sbb ecx, ecx
        push eax
        and ecx, 0xffffffec
        add ecx, 0x58
        neg edx
        sbb edx, edx
        push ecx
        add edx, 0x5f
        push edx
        push 0x56913c
        push 0x9
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_format_at_481a40]
        add esp, 0x20
        jmp L_4850a5
    L_481f43:
        mov ebx, 0x1
        push ebx
        call dword ptr [input_device_at]
        mov ecx, dword ptr [esp + 0x33c]
        mov dword ptr [esp + 0xa4], eax
        add esp, 0x4
        mov esi, 0x0
        mov eax, dword ptr [ecx]
        dec eax
        jnz L_48235d
        mov edi, dword ptr [ecx + 0x28c]
        mov ebp, dword ptr [ecx + 0x290]
        cmp edi, esi
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x18], ebp
        jl L_481fc8
        cmp ebp, esi
        jl L_481fc8
        fild dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [eax + 0x10]
        fnstsw ax
        test ah, bl
        jz L_481fc8
        fild dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [eax + 0x14]
        fnstsw ax
        test ah, bl
        jz L_481fc8
        mov dword ptr ds:[0x5b1f5c], ebx
        jmp L_482082
    L_481fc8:
        mov dword ptr ds:[0x5b1f5c], esi
        call dword ptr [main_window_has_capture]
        test eax, eax
        jz L_48207c
        xor eax, eax
        cmp edi, esi
        setl al
        dec eax
        and eax, edi
        mov dword ptr ds:[0x5b1f24], eax
        fild dword ptr ds:[0x5b1f24]
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [eax + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_48200f
        fild dword ptr ds:[0x5b1f24]
        jmp L_48201d
    L_48200f:
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x55c30c]
    L_48201d:
        call dword ptr [__ftol]
        xor ecx, ecx
        cmp ebp, esi
        setl cl
        dec ecx
        mov dword ptr ds:[0x5b1f24], eax
        and ecx, ebp
        mov dword ptr ds:[0x5b1f28], ecx
        fild dword ptr ds:[0x5b1f28]
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [eax + 0x14]
        fnstsw ax
        test ah, 0x1
        jz L_48205c
        fild dword ptr ds:[0x5b1f28]
        jmp L_48206a
    L_48205c:
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fsub dword ptr ds:[0x55c30c]
    L_48206a:
        call dword ptr [__ftol]
        mov dword ptr ds:[0x5b1f28], eax
        mov dword ptr ds:[0x5b1f5c], ebx
        jmp L_48208e
    L_48207c:
        mov dword ptr ds:[0x5b1f58], esi
    L_482082:
        mov dword ptr ds:[0x5b1f24], edi
        mov dword ptr ds:[0x5b1f28], ebp
    L_48208e:
        mov edx, dword ptr ds:[0x5b1f5c]
        xor ecx, ecx
        xor eax, eax
        cmp edx, esi
        mov dword ptr ds:[0x5b1ee4], esi
        mov dword ptr ds:[0x5b1ee8], esi
        mov dword ptr ds:[0x5b1eec], esi
        mov dword ptr ds:[0x5b1ee0], ecx
        mov dword ptr ds:[0x5b1f4c], eax
        mov dword ptr ds:[0x5b1f50], esi
        jz L_48236e
        call dword ptr [global_5b7e94_get]
        push eax
        call dword ptr [view_vfunc_64_call_535150]
        call dword ptr [renderer_table]
        lea edx, dword ptr [esp + 0x1c8]
        push edx
        call dword ptr [eax + 0x78]
        fild dword ptr ds:[0x5b1f24]
        fadd st, st
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fdivr dword ptr [esp + 0x1c]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x20]
        fild dword ptr ds:[0x5b1f28]
        fadd st, st
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fdivr dword ptr [esp + 0x1c]
        mov edx, dword ptr [esp + 0x20]
        lea eax, dword ptr [esp + 0xb8]
        push eax
        lea eax, dword ptr [esp + 0x1d0]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x20]
        push ecx
        push edx
        push eax
        call dword ptr [vec3_from_scale_481300]
        lea ecx, dword ptr [esp + 0xc8]
        push ecx
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esp + 0x204]
        lea edx, dword ptr [esp + 0xc0]
        lea eax, dword ptr [esp + 0xcc]
        push edx
        push eax
        push ecx
        fstp st
        call dword ptr [matrix_transform_vec3_53c7d0]
        mov eax, dword ptr [esp + 0x210]
        add esp, 0x28
        mov edx, dword ptr [eax + 0x30]
        mov dword ptr [esp + 0x94], edx
        mov ecx, dword ptr [eax + 0x34]
        mov dword ptr [esp + 0x98], ecx
        mov edx, dword ptr [eax + 0x38]
        mov eax, dword ptr ds:[0x56905c]
        mov dword ptr [esp + 0x9c], edx
        cmp eax, esi
        mov dword ptr [esp + 0x28], 0x4cbebc20
        jz L_482204
        lea eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        lea edx, dword ptr [esp + 0xac]
        push 0x461c4000
        lea eax, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_vs_bounds_54a280]
        add esp, 0x18
        test eax, eax
        jz L_482204
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr ds:[0x5b1f30], edx
        mov edx, dword ptr [esp + 0x24]
        mov ecx, ebx
        mov dword ptr ds:[0x5b1ee4], ebx
        mov dword ptr ds:[0x5b1ee0], ecx
        mov dword ptr ds:[0x5b1f34], eax
        mov dword ptr ds:[0x5b1f38], edx
        jmp L_48220a
    L_482204:
        mov ecx, dword ptr ds:[0x5b1ee0]
    L_48220a:
        mov edi, dword ptr ds:[0x56906c]
        mov ebp, dword ptr ds:[0x569064]
        neg edi
        mov edx, dword ptr ds:[0x569058]
        mov dword ptr ds:[0x5b1f50], esi
        sbb edi, edi
        and edi, 0x5b1f4c
        neg ebp
        sbb ebp, ebp
        xor eax, eax
        and ebp, 0x5b1f50
        cmp edx, esi
        mov dword ptr ds:[0x5b1f4c], eax
        jz L_4822c6
        cmp dword ptr ds:[0x569068], esi
        jz L_4822c6
        lea eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        lea edx, dword ptr [esp + 0xac]
        push 0x461c4000
        lea eax, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [ray_sphere_tree_trace_549420]
        mov ebx, eax
        add esp, 0x18
        cmp ebx, esi
        jz L_4822b9
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr ds:[0x5b1f40], edx
        mov edx, dword ptr [esp + 0x24]
        mov ecx, 0x4
        mov dword ptr ds:[0x5b1f44], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1ee0], ecx
        mov dword ptr ds:[0x5b1ee8], 0x1
        mov dword ptr ds:[0x5b1f48], edx
        jmp L_4822ca
    L_4822b9:
        mov ecx, dword ptr ds:[0x5b1ee0]
        mov eax, dword ptr ds:[0x5b1f4c]
        jmp L_4822ca
    L_4822c6:
        mov ebx, dword ptr [esp + 0x28]
    L_4822ca:
        cmp dword ptr ds:[0x569060], esi
        jz L_482351
        push ebp
        lea eax, dword ptr [esp + 0x2c]
        push edi
        lea ecx, dword ptr [esp + 0x24]
        push eax
        push ecx
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x461c4000
        lea edx, dword ptr [esp + 0xb8]
        push 0x3dcccccd
        lea eax, dword ptr [esp + 0xac]
        push edx
        push eax
        push ecx
        call dword ptr [graph_pick_nearest_48d660]
        add esp, 0x24
        test eax, eax
        jz L_482346
        mov eax, dword ptr ds:[0x5b1f4c]
        cmp eax, esi
        jz L_482321
        mov ecx, 0x2
        mov dword ptr ds:[0x5b1ee0], ecx
        jmp L_482327
    L_482321:
        mov ecx, dword ptr ds:[0x5b1ee0]
    L_482327:
        cmp dword ptr ds:[0x5b1f50], esi
        jz L_482351
        mov ecx, 0x3
        mov dword ptr ds:[0x5b1eec], 0x1
        mov dword ptr ds:[0x5b1ee0], ecx
        jmp L_482372
    L_482346:
        mov ecx, dword ptr ds:[0x5b1ee0]
        mov eax, dword ptr ds:[0x5b1f4c]
    L_482351:
        mov dword ptr ds:[0x5b1eec], 0x1
        jmp L_482372
    L_48235d:
        mov ebx, dword ptr [esp + 0x28]
        mov ecx, dword ptr ds:[0x5b1ee0]
        mov eax, dword ptr ds:[0x5b1f4c]
        jmp L_482372
    L_48236e:
        mov ebx, dword ptr [esp + 0x28]
    L_482372:
        mov ebp, dword ptr [esp + 0x338]
        mov edx, dword ptr [ebp]
        dec edx
        jz L_48288f
        dec edx
        jnz L_4850a5
        push 0x30
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_48239f
        mov dword ptr ds:[0x5b1f18], esi
    L_48239f:
        push 0x22
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        mov ebx, 0x1
        test eax, eax
        jz L_4823b9
        mov dword ptr ds:[0x5b1f18], ebx
    L_4823b9:
        push 0x23
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4823d2
        mov dword ptr ds:[0x5b1f18], 0x2
    L_4823d2:
        push 0x24
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        mov edi, 0x3
        test eax, eax
        jz L_4823ec
        mov dword ptr ds:[0x5b1f18], edi
    L_4823ec:
        push 0xc9
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482418
        cmp dword ptr ds:[0x5b1f18], edi
        jnz L_482418
        mov eax, dword ptr ds:[0x5b1f1c]
        cmp eax, 0xfc
        jz L_482418
        inc eax
        mov dword ptr ds:[0x5b1f1c], eax
    L_482418:
        push 0xd1
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482441
        cmp dword ptr ds:[0x5b1f18], edi
        jnz L_482441
        mov eax, dword ptr ds:[0x5b1f1c]
        cmp eax, esi
        jz L_482441
        dec eax
        mov dword ptr ds:[0x5b1f1c], eax
    L_482441:
        push 0xcf
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482462
        mov eax, dword ptr ds:[0x569050]
        cmp eax, esi
        jbe L_482462
        dec eax
        mov dword ptr ds:[0x569050], eax
    L_482462:
        push 0xc7
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482484
        mov eax, dword ptr ds:[0x569050]
        cmp eax, 0x4
        jnc L_482484
        inc eax
        mov dword ptr ds:[0x569050], eax
    L_482484:
        push 0x19
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4824c7
        call dword ptr [global_5b7f28_addr]
        mov edx, dword ptr [eax + 0x4]
        push edx
        push 0x5690fc
        call dword ptr [debug_message_box_531ec0]
        add esp, 0x8
        cmp eax, ebx
        jnz L_4850a5
        call dword ptr [global_5b7f28_addr]
        mov eax, dword ptr [eax + 0x4]
        push eax
        call dword ptr [placement_file_import_487a90]
        add esp, 0x4
        jmp L_4850a5
    L_4824c7:
        push 0x10
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_48250a
        call dword ptr [global_5b7f28_addr]
        mov ecx, dword ptr [eax + 0x4]
        push ecx
        push 0x5690bc
        call dword ptr [debug_message_box_531ec0]
        add esp, 0x8
        cmp eax, ebx
        jnz L_4850a5
        call dword ptr [global_5b7f28_addr]
        mov edx, dword ptr [eax + 0x4]
        push edx
        call dword ptr [placement_file_export_4876c0]
        add esp, 0x4
        jmp L_4850a5
    L_48250a:
        push 0x32
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482562
        cmp dword ptr ds:[0x5b1f68], esi
        jz L_48252f
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push ebx
        mov ebp, dword ptr [eax + 0x8]
        jmp L_48253b
    L_48252f:
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push esi
        mov ebp, dword ptr [ecx + 0x8]
    L_48253b:
        push 0x5
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x30]
        mov eax, dword ptr ds:[0x5b1f68]
        mov ebp, dword ptr [esp + 0x344]
        add esp, 0xc
        xor edx, edx
        cmp eax, esi
        setz dl
        mov dword ptr ds:[0x5b1f68], edx
    L_482562:
        push 0x2d
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482598
        fld dword ptr ds:[0x56a85c]
        fcomp dword ptr ds:[0x55c30c]
        mov dword ptr ds:[0x56a85c], 0x3e4ccccd
        fnstsw ax
        test ah, 0x40
        jnz L_482598
        mov dword ptr ds:[0x56a85c], 0x3f800000
    L_482598:
        push 0x18
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4825ad
        inc dword ptr ds:[0x5b3144]
    L_4825ad:
        push 0x3e
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4825ce
        mov ecx, dword ptr ds:[0x5b3130]
        xor eax, eax
        cmp ecx, esi
        setz al
        mov dword ptr ds:[0x5b3130], eax
    L_4825ce:
        push 0x3f
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4825ef
        mov eax, dword ptr ds:[0x569054]
        xor ecx, ecx
        cmp eax, esi
        setz cl
        mov dword ptr ds:[0x569054], ecx
    L_4825ef:
        push 0x40
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482610
        mov eax, dword ptr ds:[0x56905c]
        xor edx, edx
        cmp eax, esi
        setz dl
        mov dword ptr ds:[0x56905c], edx
    L_482610:
        push 0x41
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482631
        mov ecx, dword ptr ds:[0x569058]
        xor eax, eax
        cmp ecx, esi
        setz al
        mov dword ptr ds:[0x569058], eax
    L_482631:
        push 0x42
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482652
        mov eax, dword ptr ds:[0x569060]
        xor ecx, ecx
        cmp eax, esi
        setz cl
        mov dword ptr ds:[0x569060], ecx
    L_482652:
        push 0x43
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4826af
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        test eax, eax
        jnz L_48267f
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [engine_noop]
        add esp, 0x4
        jmp L_4826af
    L_48267f:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5690b8
        push eax
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [graph_renumber_by_type_48c4a0]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5690b8
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x14
    L_4826af:
        push 0x44
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4826e7
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        test eax, eax
        jz L_4826d8
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [engine_noop]
        jmp L_4826e4
    L_4826d8:
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [engine_noop]
    L_4826e4:
        add esp, 0x4
    L_4826e7:
        push ebp
        call dword ptr [shift_down_533860]
        add esp, 0x4
        test eax, eax
        push 0x57
        push ebp
        jnz L_482711
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_48272b
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [engine_noop]
        jmp L_482728
    L_482711:
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_48272b
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [engine_noop]
    L_482728:
        add esp, 0x4
    L_48272b:
        push 0xa
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_48278c
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [heap_graph_reset_48b7b0]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [tree_leaf_reset_field_ec_54a500]
        call dword ptr [global_5b7f28_addr]
        mov edx, dword ptr [eax + 0x4]
        lea eax, dword ptr [esp + 0x22c]
        push edx
        push 0x569098
        push eax
        call dword ptr [crt_sprintf]
        mov edx, dword ptr ds:[0x5d20fc]
        add esp, 0x14
        lea ecx, dword ptr [esp + 0x224]
        push ecx
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [fn_48c240]
        add esp, 0xc
    L_48278c:
        push 0x2
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4827d5
        call dword ptr [global_5b7f28_addr]
        mov eax, dword ptr [eax + 0x4]
        lea ecx, dword ptr [esp + 0x224]
        push eax
        push 0x569098
        push ecx
        call dword ptr [crt_sprintf]
        mov eax, dword ptr ds:[0x5d20fc]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x224]
        push edx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [network_file_write_48c5d0]
        add esp, 0xc
    L_4827d5:
        push 0x14
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4827ee
        mov dword ptr ds:[0x5b1ef4], 0x2
    L_4827ee:
        push 0x39
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482803
        mov dword ptr ds:[0x5b1ef4], ebx
    L_482803:
        push 0x2c
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482818
        mov dword ptr ds:[0x5b1ef4], edi
    L_482818:
        push 0x25
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_482871
        mov eax, dword ptr ds:[0x56a854]
        cmp eax, ebx
        jnz L_482859
        mov eax, dword ptr ds:[0x5b3134]
        cmp eax, esi
        jnz L_482847
        mov dword ptr ds:[0x56a854], ebx
        mov dword ptr ds:[0x5b3134], ebx
        jmp L_482871
    L_482847:
        cmp eax, ebx
        jnz L_482871
        mov dword ptr ds:[0x56a854], esi
        mov dword ptr ds:[0x5b3134], ebx
        jmp L_482871
    L_482859:
        cmp eax, esi
        jnz L_482871
        cmp dword ptr ds:[0x5b3134], ebx
        jnz L_482871
        mov dword ptr ds:[0x56a854], ebx
        mov dword ptr ds:[0x5b3134], esi
    L_482871:
        push 0x17
        push ebp
        call dword ptr [table_280_not_284_5334d0]
        add esp, 0x8
        test eax, eax
        jz L_4850a5
        mov dword ptr ds:[0x5b1ef0], ebx
        jmp L_4850a5
    L_48288f:
        mov edx, dword ptr [esp + 0x338]
        mov ebp, 0xfffffff7
        cmp dword ptr [edx + 0x294], esi
        jnz L_4828eb
        cmp dword ptr [edx + 0x298], esi
        jnz L_4828eb
        cmp dword ptr ds:[0x5b1ef4], esi
        jnz L_483e27
        cmp dword ptr ds:[0x5b1ef8], 0x4
        jnz L_483e27
        mov ecx, dword ptr ds:[0x5b1f08]
        sub esp, 0x8
        fld dword ptr [ecx + 0x1c]
        fstp qword ptr [esp]
        push 0x569090
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_append_481a80]
        add esp, 0x10
        jmp L_483e27
    L_4828eb:
        mov ebp, dword ptr [esp + 0x338]
        cmp dword ptr ds:[0x5b1ef4], esi
        mov edx, dword ptr [ebp + 0x28c]
        mov edi, dword ptr [ebp + 0x290]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], edi
        jnz L_482bad
        cmp edx, esi
        jl L_48295f
        cmp edi, esi
        jl L_48295f
        fild dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [eax + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_482954
        fild dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr [eax + 0x14]
        fnstsw ax
        test ah, 0x1
        jnz L_482ba2
    L_482954:
        mov ecx, dword ptr ds:[0x5b1ee0]
        mov eax, dword ptr ds:[0x5b1f4c]
    L_48295f:
        mov edx, dword ptr [ebp + 0x294]
        mov dword ptr [esp + 0x14], edx
        mov edx, dword ptr [ebp + 0x298]
        mov dword ptr [esp + 0x18], edx
        mov edx, dword ptr ds:[0x5b1f58]
        cmp edx, esi
        jz L_482b95
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x74], 0xbf800000
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        call dword ptr [global_5b7f18_get]
        add eax, 0x24
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x48], edx
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x4c], ecx
        lea ecx, dword ptr [esp + 0xbc]
        mov edx, dword ptr [eax + 0xc]
        lea eax, dword ptr [esp + 0x44]
        push eax
        push ecx
        mov dword ptr [esp + 0x58], edx
        call dword ptr [quat_to_matrix4_53cb90]
        mov edx, dword ptr [esp + 0xec]
        mov eax, dword ptr [esp + 0xdc]
        push edx
        push eax
        call dword ptr [fpu_atan2]
        mov ecx, dword ptr [esp + 0xcc]
        mov edx, dword ptr [esp + 0xd0]
        fstp dword ptr [esp + 0x20]
        push ecx
        push edx
        call dword ptr [fpu_atan2]
        mov eax, dword ptr [esp + 0x28]
        mov edx, dword ptr ds:[0x5d2114]
        fstp dword ptr ds:[0x5d2118]
        mov ecx, eax
        mov dword ptr [esp + 0x70], edx
        mov dword ptr [esp + 0x6c], ecx
        lea ecx, dword ptr [esp + 0x188]
        mov dword ptr ds:[0x5d2110], eax
        mov eax, dword ptr ds:[0x5d2118]
        lea edx, dword ptr [esp + 0x6c]
        push ecx
        push edx
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x74], 0x0
        call dword ptr [euler_xyz_to_quat_53d170]
        lea eax, dword ptr [esp + 0x1a4]
        lea ecx, dword ptr [esp + 0x184]
        push eax
        push ecx
        call dword ptr [pos_quat_to_matrix4_53f580]
        lea edx, dword ptr [esp + 0x54]
        lea eax, dword ptr [esp + 0x98]
        push edx
        lea ecx, dword ptr [esp + 0x1b0]
        push eax
        push ecx
        call dword ptr [matrix_transform_vec3_53c7d0]
        lea edx, dword ptr [esp + 0x6c]
        lea eax, dword ptr [esp + 0x98]
        push edx
        lea ecx, dword ptr [esp + 0x1bc]
        push eax
        push ecx
        call dword ptr [matrix_transform_vec3_53c7d0]
        fild dword ptr [esp + 0x58]
        add esp, 0x40
        fld st
        fmul dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x2c]
        fld st
        fmul dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x34]
        fild dword ptr [esp + 0x14]
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x40]
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x18], edx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x1c], ecx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x20], edx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x18], ecx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x1c], edx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr ds:[0x5b1ee0]
        mov eax, dword ptr ds:[0x5b1f4c]
    L_482b95:
        mov edi, 0x1
        mov dword ptr ds:[0x5b1f58], edi
        jmp L_482bb2
    L_482ba2:
        mov ecx, dword ptr ds:[0x5b1ee0]
        mov eax, dword ptr ds:[0x5b1f4c]
    L_482bad:
        mov edi, 0x1
    L_482bb2:
        mov edx, dword ptr ds:[0x5b1ef4]
        cmp edx, 0x3
        ja L_483e22
        cmp edx, 0
        je L_482bc8
        cmp edx, 1
        je L_483a9e
        cmp edx, 2
        je L_483cde
        cmp edx, 3
        je L_483df8
        int 3  // Sprungtabelle 0x48511c (4 Einträge), edx vorher geprüft
    L_482bc8:
        mov edx, dword ptr ds:[0x5b1ef8]
        dec edx
        cmp edx, 0x7
        ja L_483e22
        cmp edx, 0
        je L_482bdf
        cmp edx, 1
        je L_482d97
        cmp edx, 2
        je L_482f04
        cmp edx, 3
        je L_483072
        cmp edx, 4
        je L_48324b
        cmp edx, 5
        je L_4839b6
        cmp edx, 6
        je L_483a50
        cmp edx, 7
        je L_48312c
        int 3  // Sprungtabelle 0x48512c (8 Einträge), edx vorher geprüft
    L_482bdf:
        mov edx, dword ptr ds:[0x5b1efc]
        sub edx, esi
        jz L_482c86
        dec edx
        jnz L_483e22
        cmp ecx, 0x2
        mov ecx, dword ptr ds:[0x5b1f54]
        jnz L_482c68
        cmp eax, ecx
        jnz L_482c68
        mov eax, dword ptr ds:[0x5b1f08]
        add ecx, 0x10
        add eax, 0x10
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5b1f54]
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [edx + 0x1c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
        mov eax, dword ptr ds:[0x5b1f54]
        mov ecx, dword ptr ds:[0x5b1f04]
        add eax, 0x10
        add ecx, 0x10
        push eax
        push ecx
        call dword ptr [vec3_distance_53c990]
        mov edx, dword ptr ds:[0x5b1f10]
        add esp, 0x8
        fstp dword ptr [edx + 0x4]
        mov eax, dword ptr ds:[0x5b1f10]
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [eax], ecx
        jmp L_483e22
    L_482c68:
        mov eax, dword ptr [ecx + 0xc]
        mov ebp, 0xfffffff7
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        mov dword ptr ds:[0x5b1f54], esi
        mov dword ptr ds:[0x5b1efc], esi
        jmp L_483e27
    L_482c86:
        cmp ecx, 0x2
        jnz L_482cb4
        cmp eax, dword ptr ds:[0x5b1f04]
        jz L_482d20
        mov dword ptr ds:[0x5b1f54], eax
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x8
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1efc], 0x1
        jmp L_483e22
    L_482cb4:
        cmp ecx, 0x4
        jnz L_482d20
        mov edx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr [esp + 0x1c]
        add edx, 0x10
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_482ced
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [eax + 0x1c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
    L_482ced:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5b1f04]
        add ecx, 0x10
        add edx, 0x10
        push ecx
        push edx
        call dword ptr [vec3_distance_53c990]
        mov eax, dword ptr ds:[0x5b1f10]
        add esp, 0x8
        fstp dword ptr [eax + 0x4]
        mov eax, dword ptr ds:[0x5b1f10]
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [eax], ecx
        jmp L_483e22
    L_482d20:
        cmp dword ptr ds:[0x5b1ee4], esi
        jz L_483e22
        mov edx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f30]
        add edx, 0x10
        mov dword ptr [edx], eax
        mov ecx, dword ptr ds:[0x5b1f34]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr ds:[0x5b1f38]
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_482d64
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [eax + 0x1c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
    L_482d64:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5b1f04]
        add ecx, 0x10
        add edx, 0x10
        push ecx
        push edx
        call dword ptr [vec3_distance_53c990]
        mov eax, dword ptr ds:[0x5b1f10]
        add esp, 0x8
        fstp dword ptr [eax + 0x4]
        mov eax, dword ptr ds:[0x5b1f10]
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [eax], ecx
        jmp L_483e22
    L_482d97:
        cmp dword ptr ds:[0x5b1ee4], esi
        jz L_483e22
        mov eax, dword ptr ds:[0x5b1efc]
        sub eax, esi
        jz L_482e8c
        dec eax
        jnz L_482ef5
        mov eax, dword ptr ds:[0x5b1f10]
        cmp ecx, 0x3
        jnz L_482e3c
        cmp dword ptr ds:[0x5b1f50], eax
        jnz L_482e60
        cmp dword ptr ds:[0x5b1ee8], esi
        jz L_482e08
        mov edx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f40]
        add edx, 0x10
        mov dword ptr [edx], eax
        mov ecx, dword ptr ds:[0x5b1f44]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr ds:[0x5b1f48]
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_482ef5
        jmp L_482ee7
    L_482e08:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5b1f30]
        add ecx, 0x10
        mov dword ptr [ecx], edx
        mov eax, dword ptr ds:[0x5b1f34]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr ds:[0x5b1f38]
        mov dword ptr [ecx + 0x8], edx
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_482ef5
        jmp L_482ee7
    L_482e3c:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
        mov dword ptr ds:[0x5b1efc], esi
        mov dword ptr ds:[0x5b1ef8], 0x2
        jmp L_483e22
    L_482e60:
        and dword ptr [eax + 0x14], 0xffffffef
    L_482e64:
        mov eax, dword ptr ds:[0x5b1f50]
        mov dword ptr ds:[0x5b1f10], eax
        mov ecx, dword ptr [eax + 0x14]
        or ecx, 0x10
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1efc], edi
        mov dword ptr ds:[0x5b1ef8], 0x2
        jmp L_483e22
    L_482e8c:
        cmp ecx, 0x3
        jz L_482e64
        cmp ecx, 0x4
        jnz L_482ebd
        mov eax, dword ptr ds:[0x5b1f08]
        mov ecx, dword ptr [esp + 0x1c]
        add eax, 0x10
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_482ef5
        jmp L_482ee7
    L_482ebd:
        mov edx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f30]
        add edx, 0x10
        mov dword ptr [edx], eax
        mov ecx, dword ptr ds:[0x5b1f34]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr ds:[0x5b1f38]
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_482ef5
    L_482ee7:
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [eax + 0x1c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
    L_482ef5:
        mov dword ptr ds:[0x5b1ef8], 0x2
        jmp L_483e22
    L_482f04:
        cmp ecx, 0x2
        jnz L_482f94
        mov edx, dword ptr ds:[0x5b1f08]
        cmp edx, esi
        jnz L_482f2a
        mov dword ptr ds:[0x5b1f08], eax
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x18
        mov dword ptr [eax + 0xc], ecx
        jmp L_483e22
    L_482f2a:
        cmp eax, edx
        jz L_483e22
        mov ecx, dword ptr ds:[0x5b1f04]
        cmp eax, ecx
        jz L_482f68
        cmp ecx, esi
        jz L_482f4e
        mov eax, dword ptr [ecx + 0xc]
        and eax, 0x4
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
    L_482f4e:
        mov dword ptr ds:[0x5b1f04], eax
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x4
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr ds:[0x5b1f08]
        mov ecx, dword ptr ds:[0x5b1f04]
    L_482f68:
        add ecx, 0x10
        add edx, 0x10
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov eax, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5b1f04]
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [edx + 0x1c]
        jmp L_48304c
    L_482f94:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_482fb2
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr ds:[0x5b1ee0]
        mov dword ptr ds:[0x5b1f04], esi
    L_482fb2:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_483e22
        cmp ecx, 0x4
        jnz L_483012
        mov edx, dword ptr [esp + 0x1c]
        add eax, 0x10
        mov dword ptr [eax], edx
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_482ff2
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [eax + 0x1c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
    L_482ff2:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ecx, dword ptr ds:[0x5d20fc]
        push esi
        push 0x481d50
        push eax
        push ecx
        call dword ptr [list_foreach_others_48d950]
        add esp, 0x10
        jmp L_483e22
    L_483012:
        cmp dword ptr ds:[0x5b1ee4], esi
        jz L_483e22
        mov edx, dword ptr ds:[0x5b1f30]
        add eax, 0x10
        mov dword ptr [eax], edx
        mov ecx, dword ptr ds:[0x5b1f34]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr ds:[0x5b1f38]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr ds:[0x569054]
        cmp eax, edi
        jnz L_483052
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [eax + 0x1c]
    L_48304c:
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
    L_483052:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ecx, dword ptr ds:[0x5d20fc]
        push esi
        push 0x481d50
        push eax
        push ecx
        call dword ptr [list_foreach_others_48d950]
        add esp, 0x10
        jmp L_483e22
    L_483072:
        dec ecx
        jz L_483097
        sub ecx, 0x3
        jnz L_483e22
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x5b1f40]
        fld dword ptr [eax + 0x14]
        fsub dword ptr ds:[0x5b1f44]
        jmp L_4830ae
    L_483097:
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [eax + 0x10]
        fsub dword ptr ds:[0x5b1f30]
        fld dword ptr [eax + 0x14]
        fsub dword ptr ds:[0x5b1f34]
    L_4830ae:
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fst dword ptr [esp + 0x14]
        fstp st(2)
        fstp st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_483e22
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [sqrt_guarded_53c9f0]
        mov eax, dword ptr ds:[0x5b1f08]
        add esp, 0x4
        fld st
        fsub dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x10]
        fstp dword ptr [eax + 0x1c]
        cmp dword ptr ds:[0x569054], edi
        jnz L_483106
        mov eax, dword ptr ds:[0x5b1f08]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
    L_483106:
        mov eax, dword ptr ds:[0x5b1f08]
        sub esp, 0x8
        fld dword ptr [eax + 0x1c]
        fstp qword ptr [esp]
        push 0x569090
        call dword ptr [global_5b1908_get]
        push eax
        call dword ptr [text_lines_append_481a80]
        add esp, 0x10
        jmp L_483e22
    L_48312c:
        cmp ecx, 0x2
        jnz L_483185
        mov ecx, dword ptr ds:[0x5b1f10]
        cmp ecx, esi
        jz L_48314e
        mov eax, dword ptr [ecx + 0x14]
        and al, 0xef
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f10], esi
    L_48314e:
        mov ecx, dword ptr ds:[0x5b1f08]
        cmp ecx, eax
        jz L_483e22
        cmp ecx, esi
        mov ebp, 0xfffffff7
        jz L_483172
        mov eax, dword ptr [ecx + 0xc]
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
    L_483172:
        mov dword ptr ds:[0x5b1f08], eax
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x8
        mov dword ptr [eax + 0xc], ecx
        jmp L_483e27
    L_483185:
        cmp ecx, 0x3
        jnz L_4831df
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_4831a6
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_4831a6:
        mov eax, dword ptr ds:[0x5b1f10]
        mov ecx, dword ptr ds:[0x5b1f50]
        cmp eax, ecx
        jz L_483e27
        cmp eax, esi
        jz L_4831cc
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov ecx, dword ptr ds:[0x5b1f50]
    L_4831cc:
        mov dword ptr ds:[0x5b1f10], ecx
        mov eax, dword ptr [ecx + 0x14]
        or al, 0x10
        mov dword ptr [ecx + 0x14], eax
        jmp L_483e27
    L_4831df:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4831f7
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4831f7:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_483213
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_483213:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_48322a
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_48322a:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_483e27
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
        jmp L_483e27
    L_48324b:
        mov edx, dword ptr ds:[0x5b1efc]
        cmp edx, 0x3
        ja L_483e22
        cmp edx, 0
        je L_483547
        cmp edx, 1
        je L_483404
        cmp edx, 2
        je L_48370a
        cmp edx, 3
        je L_483261
        int 3  // Sprungtabelle 0x48514c (4 Einträge), edx vorher geprüft
    L_483261:
        cmp ecx, 0x4
        ja L_483e22
        cmp ecx, 0
        je L_4832fb
        cmp ecx, 1
        je L_4832fb
        cmp ecx, 2
        je L_483387
        cmp ecx, 3
        je L_483341
        cmp ecx, 4
        je L_483271
        int 3  // Sprungtabelle 0x48515c (5 Einträge), ecx vorher geprüft
    L_483271:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_483289
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_483289:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_4832a5
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_4832a5:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4832bc
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4832bc:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_4832d4
    L_4832c5:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_4832d4:
        mov ecx, dword ptr ds:[0x5d20fc]
        push ebx
        push ecx
        call dword ptr [field24_nonzero_48abf0]
        add esp, 0x8
        mov dword ptr ds:[0x5b1ef8], 0x5
        test eax, eax
        jz L_483621
        jmp L_4837c3
    L_4832fb:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_483313
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_483313:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_48332f
    L_483321:
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48332f:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4835ff
        jmp L_4835f1
    L_483341:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_483359
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_483359:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_483375
    L_483367:
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_483375:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_48367b
        jmp L_48366d
    L_483387:
        mov ecx, dword ptr ds:[0x5b1f04]
        cmp ecx, esi
        jz L_4833a4
        mov eax, dword ptr [ecx + 0xc]
        and al, 0xfb
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f04], esi
    L_4833a4:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp ecx, esi
        jz L_4833c6
        mov eax, dword ptr [ecx + 0xc]
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f08], esi
    L_4833c6:
        mov ecx, dword ptr ds:[0x5b1f0c]
        cmp ecx, esi
        jz L_4833e3
    L_4833d0:
        mov eax, dword ptr [ecx + 0x14]
        and eax, ebp
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f0c], esi
    L_4833e3:
        mov ecx, dword ptr ds:[0x5b1f10]
        cmp ecx, esi
        jz L_483993
        mov eax, dword ptr [ecx + 0x14]
        and al, 0xef
        mov dword ptr [ecx + 0x14], eax
        mov dword ptr ds:[0x5b1f10], esi
        jmp L_48398e
    L_483404:
        cmp ecx, 0x4
        ja L_483e22
        cmp ecx, 0
        je L_48349e
        cmp ecx, 1
        je L_48349e
        cmp ecx, 2
        je L_48350f
        cmp ecx, 3
        je L_4834cd
        cmp ecx, 4
        je L_483414
        int 3  // Sprungtabelle 0x485170 (5 Einträge), ecx vorher geprüft
    L_483414:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_48342c
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_48342c:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_483448
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_483448:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_48345f
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_48345f:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_483477
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_483477:
        mov edx, dword ptr ds:[0x5d20fc]
        push ebx
        push edx
        call dword ptr [field24_nonzero_48abf0]
        add esp, 0x8
        mov dword ptr ds:[0x5b1ef8], 0x5
        test eax, eax
        jz L_483621
        jmp L_4837c3
    L_48349e:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4834b6
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4834b6:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_48332f
        jmp L_483321
    L_4834cd:
        mov eax, dword ptr ds:[0x5b1f10]
        mov ecx, dword ptr ds:[0x5b1f50]
        cmp eax, ecx
        jz L_483e22
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4834f8
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4834f8:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_483375
        jmp L_483367
    L_48350f:
        mov ecx, dword ptr ds:[0x5b1f04]
        cmp ecx, esi
        jz L_48352c
        mov eax, dword ptr [ecx + 0xc]
        and al, 0xfb
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f04], esi
    L_48352c:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp ecx, esi
        jz L_4836f7
        and dword ptr [ecx + 0xc], ebp
        jmp L_4836ec
    L_483547:
        cmp ecx, 0x4
        ja L_483e22
        cmp ecx, 0
        je L_4835b4
        cmp ecx, 1
        je L_4835b4
        cmp ecx, 2
        je L_4836af
        cmp ecx, 3
        je L_483630
        cmp ecx, 4
        je L_483557
        int 3  // Sprungtabelle 0x485184 (5 Einträge), ecx vorher geprüft
    L_483557:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_48356f
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_48356f:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_48358b
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48358b:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4835a2
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4835a2:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_4832d4
        jmp L_4832c5
    L_4835b4:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4835cc
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4835cc:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_4835e8
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_4835e8:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4835ff
    L_4835f1:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4835ff:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_483617
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_483617:
        mov dword ptr ds:[0x5b1ef8], 0x5
    L_483621:
        mov dword ptr ds:[0x5b1efc], 0x3
        jmp L_483e27
    L_483630:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_483648
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_483648:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_483664
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_483664:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_48367b
    L_48366d:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_48367b:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_483688
        and dword ptr [eax + 0x14], 0xffffffef
    L_483688:
        mov eax, dword ptr ds:[0x5b1f50]
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x5b1efc], 0x1
        mov dword ptr ds:[0x5b1f10], eax
        or dword ptr [eax + 0x14], 0x10
        jmp L_483e27
    L_4836af:
        mov edx, dword ptr ds:[0x5b1f08]
        cmp eax, edx
        jz L_483e22
        mov ecx, dword ptr ds:[0x5b1f04]
        cmp ecx, esi
        jz L_4836e0
        mov eax, dword ptr [ecx + 0xc]
        and al, 0xfb
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov edx, dword ptr ds:[0x5b1f08]
        mov dword ptr ds:[0x5b1f04], esi
    L_4836e0:
        cmp edx, esi
        mov ebp, 0xfffffff7
        jz L_4836f7
        and dword ptr [edx + 0xc], ebp
    L_4836ec:
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f08], esi
    L_4836f7:
        mov ecx, dword ptr ds:[0x5b1f0c]
        cmp ecx, esi
        jz L_4833e3
        jmp L_4833d0
    L_48370a:
        cmp ecx, 0x4
        ja L_483e22
        cmp ecx, 0
        je L_4837e0
        cmp ecx, 1
        je L_4837e0
        cmp ecx, 2
        je L_4838f5
        cmp ecx, 3
        je L_48386a
        cmp ecx, 4
        je L_48371a
        int 3  // Sprungtabelle 0x485198 (5 Einträge), ecx vorher geprüft
    L_48371a:
        cmp dword ptr ds:[0x5b1f14], ebx
        jz L_483e22
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_48373e
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_48373e:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_48375a
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48375a:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_483771
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_483771:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_483789
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_483789:
        mov eax, dword ptr ds:[0x5b1f14]
        cmp eax, esi
        jz L_4837a1
        mov ecx, dword ptr [eax + 0x20]
        and ecx, 0xfffffffd
        mov dword ptr [eax + 0x20], ecx
        mov dword ptr ds:[0x5b1f14], esi
    L_4837a1:
        mov edx, dword ptr ds:[0x5d20fc]
        push ebx
        push edx
        call dword ptr [field24_nonzero_48abf0]
        add esp, 0x8
        mov dword ptr ds:[0x5b1ef8], 0x5
        test eax, eax
        jz L_483621
    L_4837c3:
        mov eax, 0x2
        mov dword ptr ds:[0x5b1f14], ebx
        mov dword ptr ds:[0x5b1efc], eax
        mov ecx, dword ptr [ebx + 0x20]
        or ecx, eax
        mov dword ptr [ebx + 0x20], ecx
        jmp L_483e27
    L_4837e0:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4837f8
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4837f8:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_483814
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_483814:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_48382b
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_48382b:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_483843
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_483843:
        mov eax, dword ptr ds:[0x5b1f14]
        cmp eax, esi
        jz L_483617
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [unlink_clear_bits_481d20]
        add esp, 0x8
        mov dword ptr ds:[0x5b1f14], esi
        jmp L_483617
    L_48386a:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_483882
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_483882:
        mov eax, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp eax, esi
        jz L_48389e
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48389e:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4838b5
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4838b5:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_4838cd
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_4838cd:
        mov eax, dword ptr ds:[0x5b1f14]
        cmp eax, esi
        jz L_483688
        mov ecx, dword ptr ds:[0x5d20fc]
        push eax
        push ecx
        call dword ptr [unlink_clear_bits_481d20]
        add esp, 0x8
        mov dword ptr ds:[0x5b1f14], esi
        jmp L_483688
    L_4838f5:
        mov ecx, dword ptr ds:[0x5b1f04]
        cmp ecx, esi
        jz L_483912
        mov eax, dword ptr [ecx + 0xc]
        and al, 0xfb
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f04], esi
    L_483912:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov ebp, 0xfffffff7
        cmp ecx, esi
        jz L_483934
        mov eax, dword ptr [ecx + 0xc]
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f08], esi
    L_483934:
        mov ecx, dword ptr ds:[0x5b1f0c]
        cmp ecx, esi
        jz L_483951
        mov eax, dword ptr [ecx + 0x14]
        and eax, ebp
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f0c], esi
    L_483951:
        mov ecx, dword ptr ds:[0x5b1f10]
        cmp ecx, esi
        jz L_48396e
        mov eax, dword ptr [ecx + 0x14]
        and al, 0xef
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f10], esi
    L_48396e:
        mov ecx, dword ptr ds:[0x5b1f14]
        cmp ecx, esi
        jz L_483993
        mov edx, dword ptr ds:[0x5d20fc]
        push ecx
        push edx
        call dword ptr [unlink_clear_bits_481d20]
        add esp, 0x8
        mov dword ptr ds:[0x5b1f14], esi
    L_48398e:
        mov eax, dword ptr ds:[0x5b1f4c]
    L_483993:
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x5b1efc], esi
        mov dword ptr ds:[0x5b1f08], eax
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x8
        mov dword ptr [eax + 0xc], ecx
        jmp L_483e27
    L_4839b6:
        cmp dword ptr ds:[0x5b1f04], esi
        jnz L_483a07
        cmp ecx, 0x2
        jnz L_483e22
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x4
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x569064], esi
        mov dword ptr ds:[0x56906c], esi
        mov dword ptr ds:[0x569068], 0x1
        mov dword ptr ds:[0x5b1f08], esi
        mov dword ptr ds:[0x5b1f10], esi
        mov dword ptr ds:[0x5b1f04], eax
        mov dword ptr ds:[0x5b1f0c], esi
        jmp L_483e22
    L_483a07:
        mov eax, dword ptr ds:[0x5b1f14]
        cmp ecx, 0x4
        jnz L_483a34
        cmp eax, ebx
        jz L_483e22
        cmp eax, esi
        jz L_483a21
        and dword ptr [eax + 0x20], 0xfffffffd
    L_483a21:
        mov dword ptr ds:[0x5b1f14], ebx
        mov eax, dword ptr [ebx + 0x20]
        or al, 0x2
        mov dword ptr [ebx + 0x20], eax
        jmp L_483e22
    L_483a34:
        cmp eax, esi
        jz L_483e22
        mov ecx, dword ptr [eax + 0x20]
        and ecx, 0xfffffffd
        mov dword ptr [eax + 0x20], ecx
        mov dword ptr ds:[0x5b1f14], esi
        jmp L_483e22
    L_483a50:
        cmp dword ptr ds:[0x5b1eec], esi
        jz L_483e22
        cmp ecx, edi
        jz L_483a69
        cmp ecx, 0x4
        jnz L_483e22
    L_483a69:
        fld dword ptr [esp + 0x24]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x28]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esp + 0x2c]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x56907c
        push 0x5d2120
        call dword ptr [crt_sprintf]
        add esp, 0x20
        jmp L_483e22
    L_483a9e:
        test byte ptr [ebp + 0x27c], 0x1
        jz L_483e22
        mov eax, dword ptr [esp + 0x338]
        mov dword ptr [esp + 0x70], 0x0
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x78], 0x0
        mov ecx, dword ptr [eax + 0x294]
        mov edx, dword ptr [eax + 0x298]
        mov dword ptr [esp + 0x14], ecx
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x64], 0xbf800000
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x6c], 0x0
        call dword ptr [global_5b7f18_get]
        add eax, 0x24
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x48], edx
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x4c], ecx
        lea ecx, dword ptr [esp + 0xbc]
        mov edx, dword ptr [eax + 0xc]
        lea eax, dword ptr [esp + 0x44]
        push eax
        push ecx
        mov dword ptr [esp + 0x58], edx
        call dword ptr [quat_to_matrix4_53cb90]
        mov edx, dword ptr [esp + 0xec]
        mov eax, dword ptr [esp + 0xdc]
        push edx
        push eax
        call dword ptr [fpu_atan2]
        mov ecx, dword ptr [esp + 0xcc]
        mov edx, dword ptr [esp + 0xd0]
        fstp dword ptr [esp + 0x20]
        push ecx
        push edx
        call dword ptr [fpu_atan2]
        mov eax, dword ptr [esp + 0x28]
        mov edx, dword ptr ds:[0x5d2114]
        fstp dword ptr ds:[0x5d2118]
        mov ecx, eax
        mov dword ptr [esp + 0x70], edx
        mov dword ptr [esp + 0x6c], ecx
        lea ecx, dword ptr [esp + 0x188]
        mov dword ptr ds:[0x5d2110], eax
        mov eax, dword ptr ds:[0x5d2118]
        lea edx, dword ptr [esp + 0x6c]
        push ecx
        push edx
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x74], 0x0
        call dword ptr [euler_xyz_to_quat_53d170]
        lea eax, dword ptr [esp + 0x1a4]
        lea ecx, dword ptr [esp + 0x184]
        push eax
        push ecx
        mov dword ptr ds:[0x5d2110], 0x0
        call dword ptr [pos_quat_to_matrix4_53f580]
        lea edx, dword ptr [esp + 0x54]
        lea eax, dword ptr [esp + 0x98]
        push edx
        lea ecx, dword ptr [esp + 0x1b0]
        push eax
        push ecx
        call dword ptr [matrix_transform_vec3_53c7d0]
        lea edx, dword ptr [esp + 0x6c]
        lea eax, dword ptr [esp + 0x98]
        push edx
        lea ecx, dword ptr [esp + 0x1bc]
        push eax
        push ecx
        call dword ptr [matrix_transform_vec3_53c7d0]
        fild dword ptr [esp + 0x58]
        add esp, 0x40
        fld st
        fmul dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x2c]
        fld st
        fmul dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x30]
        fmul dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x34]
        fild dword ptr [esp + 0x14]
        fld st
        fmul dword ptr [esp + 0x38]
        fstp dword ptr [esp + 0x38]
        fld st
        fmul dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
        fmul dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x40]
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x18], edx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x1c], ecx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x20], edx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x38]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x18], ecx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x3c]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x1c], edx
        call dword ptr [global_5b7f18_get]
        fld dword ptr [esp + 0x40]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x10]
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x20], ecx
        jmp L_483e22
    L_483cde:
        test byte ptr [ebp + 0x27c], 0x1
        jz L_483e22
        mov eax, dword ptr [esp + 0x338]
        mov edx, dword ptr [eax + 0x294]
        mov eax, dword ptr [eax + 0x298]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], eax
        call dword ptr [global_5b7f18_get]
        add eax, 0x24
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x48], edx
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x4c], ecx
        lea ecx, dword ptr [esp + 0xbc]
        mov edx, dword ptr [eax + 0xc]
        lea eax, dword ptr [esp + 0x44]
        push eax
        push ecx
        mov dword ptr [esp + 0x58], edx
        call dword ptr [quat_to_matrix4_53cb90]
        mov edx, dword ptr [esp + 0xec]
        mov eax, dword ptr [esp + 0xdc]
        push edx
        push eax
        call dword ptr [fpu_atan2]
        mov ecx, dword ptr [esp + 0xcc]
        mov edx, dword ptr [esp + 0xd0]
        fstp dword ptr [esp + 0x20]
        push ecx
        push edx
        call dword ptr [fpu_atan2]
        fild dword ptr [esp + 0x30]
        lea eax, dword ptr [esp + 0x6c]
        push eax
        push 0x5d2110
        fmul dword ptr ds:[0x55c784]
        fsubr dword ptr [esp + 0x30]
        fstp dword ptr ds:[0x5d2110]
        fild dword ptr [esp + 0x34]
        fmul dword ptr ds:[0x55c784]
        fsubr st, st(1)
        fstp dword ptr ds:[0x5d2118]
        fstp st
        call dword ptr [euler_xyz_to_quat_53d170]
        call dword ptr [global_5b7f18_get]
        mov ecx, dword ptr [esp + 0x74]
        add eax, 0x24
        add esp, 0x18
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x60]
        sub esp, 0x8
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x6c]
        sub esp, 0x8
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esp + 0x78]
        mov dword ptr [eax + 0xc], edx
        fld dword ptr ds:[0x5d2118]
        fstp qword ptr [esp + 0x10]
        fld dword ptr ds:[0x5d2114]
        fstp qword ptr [esp + 0x8]
        fld dword ptr ds:[0x5d2110]
        fstp qword ptr [esp]
        push 0x569070
        call dword ptr [bt_log]
        add esp, 0x1c
        jmp L_483e22
    L_483df8:
        test byte ptr [ebp + 0x27c], 0x1
        jz L_483e22
        mov eax, dword ptr [esp + 0x338]
        mov ecx, dword ptr [eax + 0x298]
        mov dword ptr [esp + 0x18], ecx
        call dword ptr [global_5b7f18_get]
        fild dword ptr [esp + 0x18]
        add eax, 0x20
        fadd dword ptr [eax]
        fstp dword ptr [eax]
    L_483e22:
        mov ebp, 0xfffffff7
    L_483e27:
        mov edx, dword ptr [esp + 0x338]
        test byte ptr [edx + 0x280], 0x1
        jz L_4847b7
        call dword ptr [main_window_capture]
        cmp dword ptr ds:[0x5b1ef4], esi
        jnz L_4847b7
        cmp dword ptr ds:[0x5b1eec], esi
        jz L_4847b7
        mov edi, dword ptr [esp + 0xa0]
        push 0x21
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_48413c
        push 0x1e
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_48413c
        push 0x20
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_48413c
        push 0x1f
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_48413c
        push 0x13
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_48413c
        push 0x2e
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_48413c
        push 0x31
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_48413c
        mov eax, dword ptr ds:[0x5b1ee0]
        dec eax
        jz L_4840b3
        dec eax
        jz L_483f01
        sub eax, 0x2
        jz L_4840b3
        jmp L_4847b7
    L_483f01:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_483f19
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_483f19:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_483f30
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_483f30:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_483f47
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_483f47:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_483f5f
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_483f5f:
        mov eax, dword ptr ds:[0x5b1f4c]
        push esi
        mov edi, 0x1
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x4
        mov dword ptr [eax + 0xc], ecx
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x114]
        push eax
        push ecx
        mov dword ptr ds:[0x5b1ef8], edi
        mov dword ptr ds:[0x5b1efc], esi
        mov dword ptr ds:[0x569064], esi
        mov dword ptr ds:[0x56906c], edi
        mov dword ptr ds:[0x569068], edi
        call dword ptr [init_entry_by_mode_481bc0]
        mov eax, dword ptr ds:[0x569054]
        add esp, 0xc
        cmp eax, edi
        jnz L_483fc4
        fld dword ptr [esp + 0x120]
        fadd dword ptr [esp + 0x124]
        fstp dword ptr [esp + 0x120]
    L_483fc4:
        push 0x18
        lea edx, dword ptr [esp + 0x80]
        push esi
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0x11c]
        mov dword ptr [esp + 0x9c], esi
        mov dword ptr [esp + 0x8c], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        lea edx, dword ptr [esp + 0x28]
        mov ebp, 0x30
        mov ecx, dword ptr [eax + 0x8]
        add eax, 0x10
        push edx
        push eax
        mov dword ptr [esp + 0x90], ecx
        mov dword ptr [esp + 0x98], ebp
        call dword ptr [vec3_distance_53c990]
        mov eax, dword ptr ds:[0x569050]
        lea ecx, dword ptr [esp + 0x90]
        fstp dword ptr [esp + 0x9c]
        mov dword ptr [esp + 0xa0], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x1
        lea edx, dword ptr [esp + 0x128]
        push ecx
        push edx
        push eax
        call dword ptr [graph_node_find_or_add_48bc80]
        mov edi, eax
        push 0x1
        push 0x1
        push 0x1
        mov edx, dword ptr [edi + 0xc]
        push edi
        and edx, 0xff00ffff
        mov dword ptr [edi + 0xc], edx
        mov ecx, dword ptr ds:[0x5b1f4c]
        mov eax, edx
        mov edx, dword ptr [ecx + 0xc]
        and edx, 0xff0000
        or edx, eax
        mov dword ptr [edi + 0xc], edx
        call dword ptr [ai_edit_node_load_registry_485d00]
        mov eax, dword ptr [edi + 0xc]
        push edi
        or al, 0x18
        mov dword ptr [edi + 0xc], eax
        call dword ptr [list_first]
        mov eax, dword ptr [eax + 0x8]
        add esp, 0x38
        mov ecx, dword ptr [eax + 0x14]
        or ecx, ebp
        mov ebp, 0xfffffff7
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], eax
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f08], edi
        mov dword ptr ds:[0x5b1f04], eax
        mov dword ptr ds:[0x5b1f0c], esi
        jmp L_4847b7
    L_4840b3:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4840cb
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4840cb:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_4840e2
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_4840e2:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4840f9
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4840f9:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484111
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_484111:
        mov dword ptr ds:[0x5b1ef8], 0x7
        mov dword ptr ds:[0x569064], esi
        mov dword ptr ds:[0x56906c], esi
        mov dword ptr ds:[0x569068], 0x1
        mov dword ptr ds:[0x5b1efc], esi
        jmp L_4847b7
    L_48413c:
        push 0x21
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_484240
        mov eax, dword ptr ds:[0x5b1f14]
        cmp eax, esi
        jz L_48416e
        mov ecx, dword ptr ds:[0x5d20fc]
        push eax
        push ecx
        call dword ptr [unlink_clear_bits_481d20]
        add esp, 0x8
        mov dword ptr ds:[0x5b1f14], esi
    L_48416e:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484186
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484186:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_48419d
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48419d:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4841b4
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4841b4:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_4841cc
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_4841cc:
        mov eax, dword ptr ds:[0x5b1ee0]
        mov dword ptr ds:[0x5b1ef8], 0x6
        cmp eax, 0x2
        jnz L_484227
        mov eax, dword ptr ds:[0x5b1f4c]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x4
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x569064], esi
        mov dword ptr ds:[0x56906c], esi
        mov dword ptr ds:[0x569068], 0x1
        mov dword ptr ds:[0x5b1f08], esi
        mov dword ptr ds:[0x5b1f10], esi
        mov dword ptr ds:[0x5b1f04], edx
        mov dword ptr ds:[0x5b1f0c], esi
        jmp L_4847b7
    L_484227:
        mov eax, 0x1
        mov dword ptr ds:[0x569064], eax
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
        jmp L_4847b7
    L_484240:
        push 0x1e
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_484376
        mov eax, dword ptr ds:[0x5b1ee0]
        mov ebx, 0x1
        cmp eax, ebx
        jz L_48426f
        cmp eax, 0x3
        jz L_48426f
        cmp eax, 0x4
        jnz L_4847b7
    L_48426f:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484287
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484287:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_48429e
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48429e:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4842b5
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4842b5:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_4842cd
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_4842cd:
        lea eax, dword ptr [esp + 0x1c]
        push 0x8
        lea ecx, dword ptr [esp + 0x114]
        push eax
        push ecx
        mov dword ptr ds:[0x5b1ef8], 0x2
        mov dword ptr ds:[0x5b1efc], esi
        call dword ptr [init_entry_by_mode_481bc0]
        mov eax, dword ptr ds:[0x569054]
        add esp, 0xc
        cmp eax, ebx
        jnz L_484312
        fld dword ptr [esp + 0x120]
        fadd dword ptr [esp + 0x124]
        fstp dword ptr [esp + 0x120]
    L_484312:
        cmp dword ptr ds:[0x5b1ee0], 0x3
        jnz L_48432d
        mov edx, dword ptr ds:[0x5b1f50]
        mov dword ptr ds:[0x5b1efc], ebx
        mov dword ptr ds:[0x5b1f10], edx
    L_48432d:
        mov ecx, dword ptr ds:[0x5d20fc]
        push esi
        lea eax, dword ptr [esp + 0x114]
        push esi
        push eax
        push ecx
        call dword ptr [graph_node_find_or_add_48bc80]
        push ebx
        mov edi, eax
        push ebx
        push ebx
        push edi
        call dword ptr [ai_edit_node_load_registry_485d00]
        mov eax, dword ptr [edi + 0xc]
        add esp, 0x20
        or al, 0x8
        mov dword ptr [edi + 0xc], eax
        mov dword ptr ds:[0x5b1f08], edi
        mov dword ptr ds:[0x569064], ebx
        mov dword ptr ds:[0x56906c], esi
        mov dword ptr ds:[0x569068], ebx
        jmp L_4847b7
    L_484376:
        push 0x20
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_4845c2
        mov eax, 0x1
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x569064], eax
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
        mov eax, dword ptr ds:[0x5b1ee0]
        cmp eax, 0x4
        mov dword ptr ds:[0x5b1efc], 0x3
        ja L_4847b7
        cmp eax, 0
        je L_48445e
        cmp eax, 1
        je L_48445e
        cmp eax, 2
        je L_48454f
        cmp eax, 3
        je L_4844d5
        cmp eax, 4
        je L_4843c6
        int 3  // Sprungtabelle 0x4851ac (5 Einträge), eax vorher geprüft
    L_4843c6:
        mov edx, dword ptr ds:[0x5d20fc]
        push ebx
        push edx
        call dword ptr [field24_nonzero_48abf0]
        add esp, 0x8
        test eax, eax
        jz L_4847b7
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4843f6
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4843f6:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_48440d
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48440d:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484424
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484424:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_48443c
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_48443c:
        mov eax, 0x2
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x5b1efc], eax
        mov dword ptr ds:[0x5b1f14], ebx
        or dword ptr [ebx + 0x20], eax
        jmp L_4847b7
    L_48445e:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484476
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484476:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_48448d
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48448d:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_4844a4
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_4844a4:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_4844bc
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_4844bc:
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x5b1efc], 0x3
        jmp L_4847b7
    L_4844d5:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_4844ed
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_4844ed:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484504
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484504:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_48451b
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_48451b:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484528
        and dword ptr [eax + 0x14], 0xffffffef
    L_484528:
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x5b1efc], 0x1
    L_48453c:
        mov eax, dword ptr ds:[0x5b1f50]
        mov dword ptr ds:[0x5b1f10], eax
        or dword ptr [eax + 0x14], 0x10
        jmp L_4847b7
    L_48454f:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484567
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484567:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_48457e
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48457e:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484595
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484595:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_4845ad
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_4845ad:
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x5b1efc], esi
        jmp L_484768
    L_4845c2:
        push 0x1f
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_484611
        mov eax, 0x1
        mov dword ptr ds:[0x569064], esi
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
        mov eax, dword ptr ds:[0x5b1ee0]
        mov dword ptr ds:[0x5b1ef8], 0x3
        cmp eax, 0x2
        jnz L_4847b7
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f08], eax
        or dword ptr [eax + 0xc], 0x18
        jmp L_4847b7
    L_484611:
        push 0x2e
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_4846ca
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_48463c
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_48463c:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484653
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484653:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_48466a
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_48466a:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484682
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_484682:
        mov eax, 0x1
        mov ecx, 0x8
        mov dword ptr ds:[0x569064], eax
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
        mov eax, dword ptr ds:[0x5b1ee0]
        cmp eax, 0x2
        mov dword ptr ds:[0x5b1ef8], ecx
        jnz L_4846b8
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f08], eax
        or dword ptr [eax + 0xc], ecx
    L_4846b8:
        cmp dword ptr ds:[0x5b1ee0], 0x3
        jnz L_4847b7
        jmp L_48453c
    L_4846ca:
        push 0x13
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_484778
        cmp dword ptr ds:[0x5b1ee0], 0x2
        jnz L_4847b7
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484702
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484702:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484719
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484719:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484730
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484730:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484748
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_484748:
        mov dword ptr ds:[0x569064], esi
        mov dword ptr ds:[0x56906c], esi
        mov dword ptr ds:[0x569068], 0x1
        mov dword ptr ds:[0x5b1ef8], 0x4
    L_484768:
        mov eax, dword ptr ds:[0x5b1f4c]
        mov dword ptr ds:[0x5b1f08], eax
        or dword ptr [eax + 0xc], 0x8
        jmp L_4847b7
    L_484778:
        push 0x31
        push edi
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_4847b7
        mov eax, dword ptr [esp + 0x338]
        mov ecx, dword ptr [eax + 0x290]
        mov edx, dword ptr [eax + 0x28c]
        push ecx
        push edx
        call dword ptr [screen_ray_query_47eed0]
        add esp, 0x8
        cmp eax, esi
        jz L_4847b7
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [return_zero_53f4f0]
        add esp, 0x8
    L_4847b7:
        mov ebx, dword ptr [esp + 0x338]
        test byte ptr [ebx + 0x284], 0x1
        jz L_485088
        call dword ptr [release_capture_thunk_533b20]
        cmp dword ptr ds:[0x5b1ef4], esi
        jnz L_485088
        mov ecx, dword ptr ds:[0x5b1ef8]
        lea eax, dword ptr [ecx - 0x1]
        cmp eax, 0x7
        ja L_485088
        cmp eax, 0
        je L_4847f5
        cmp eax, 1
        je L_4849b9
        cmp eax, 2
        je L_484a95
        cmp eax, 3
        je L_484b73
        cmp eax, 4
        je L_484bf4
        cmp eax, 5
        je L_484dc7
        cmp eax, 6
        je L_484dbc
        cmp eax, 7
        je L_484e8a
        int 3  // Sprungtabelle 0x4851c0 (8 Einträge), eax vorher geprüft
    L_4847f5:
        mov eax, dword ptr ds:[0x5b1f08]
        mov edi, 0xffffffef
        mov ecx, dword ptr [eax + 0xc]
        and ecx, edi
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr ds:[0x5b1f10]
        mov edx, dword ptr [eax + 0x14]
        and edx, 0xffffffdf
        mov dword ptr [eax + 0x14], edx
        mov eax, dword ptr ds:[0x5b1efc]
        sub eax, esi
        jz L_484962
        dec eax
        jnz L_485088
        mov edx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5d20fc]
        push edx
        push eax
        call dword ptr [list_remove_item_48b9e0]
        mov eax, dword ptr ds:[0x5b1f54]
        mov dword ptr ds:[0x5b1f08], esi
        push 0x18
        lea ecx, dword ptr [esp + 0x88]
        mov edx, dword ptr [eax + 0xc]
        push esi
        and edx, ebp
        push ecx
        mov dword ptr [eax + 0xc], edx
        mov eax, 0x1
        mov dword ptr ds:[0x5b1ef8], esi
        mov dword ptr ds:[0x569064], eax
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr ds:[0x5b1f04]
        mov ecx, dword ptr ds:[0x5b1f54]
        mov dword ptr [esp + 0xa4], esi
        add ecx, 0x10
        mov edx, dword ptr [eax + 0x8]
        add eax, 0x10
        mov dword ptr [esp + 0x94], edx
        mov edx, dword ptr [ecx - 0x8]
        push ecx
        push eax
        mov dword ptr [esp + 0x98], edx
        mov dword ptr [esp + 0xa0], esi
        call dword ptr [vec3_distance_53c990]
        mov eax, dword ptr ds:[0x569050]
        mov edx, dword ptr ds:[0x5b1f54]
        fstp dword ptr [esp + 0xa4]
        lea ecx, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0xa8], eax
        mov eax, dword ptr ds:[0x5b1f04]
        push ecx
        mov ecx, dword ptr ds:[0x5d20fc]
        push edx
        push eax
        push ecx
        call dword ptr [link_find_or_create_48bb40]
        mov eax, dword ptr ds:[0x5b1f54]
        add esp, 0x2c
        mov edx, dword ptr [eax + 0xc]
        and edx, ebp
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        mov dword ptr ds:[0x5b1f54], esi
        jz L_484914
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484914:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_48492b
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_48492b:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484942
    L_484934:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484942:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_485088
        mov ecx, dword ptr [eax + 0x14]
        and ecx, edi
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
        jmp L_485088
    L_484962:
        mov eax, 0x1
        mov dword ptr ds:[0x5b1ef8], esi
        mov dword ptr ds:[0x569064], eax
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484994
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484994:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_4849ab
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_4849ab:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484942
        jmp L_484934
    L_4849b9:
        mov eax, dword ptr ds:[0x5b1efc]
        sub eax, esi
        jz L_484a37
        dec eax
        jnz L_485074
        mov edx, dword ptr ds:[0x569050]
        mov eax, dword ptr ds:[0x5b1f08]
        push edx
        push eax
        mov eax, dword ptr ds:[0x5b1f10]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [eax + 0xc]
        mov eax, dword ptr ds:[0x5d20fc]
        push ecx
        push edx
        push eax
        call dword ptr [link_split_48ba70]
        mov eax, dword ptr ds:[0x5b1f04]
        add esp, 0x14
        cmp eax, esi
        mov dword ptr ds:[0x5b1f10], esi
        mov dword ptr ds:[0x5b1ef8], esi
        jz L_484a15
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484a15:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484a2c
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484a2c:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484a83
        jmp L_484a75
    L_484a37:
        mov eax, dword ptr ds:[0x5b1f04]
        mov dword ptr ds:[0x5b1ef8], esi
        cmp eax, esi
        jz L_484a55
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484a55:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484a6c
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484a6c:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484a83
    L_484a75:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484a83:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_485074
        jmp L_485065
    L_484a95:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484b1c
        mov ecx, dword ptr ds:[0x5b1f04]
        cmp ecx, esi
        jz L_484b0e
        add ecx, 0x10
        add eax, 0x10
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5b1f04]
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [edx + 0x1c]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
        mov eax, dword ptr ds:[0x5b1f04]
        mov ecx, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5d20fc]
        push eax
        push ecx
        push edx
        call dword ptr [links_copy_to_48b890]
        mov eax, dword ptr ds:[0x5b1f04]
        mov ecx, dword ptr ds:[0x5d20fc]
        push eax
        push ecx
        call dword ptr [list_remove_item_48b9e0]
        mov eax, dword ptr ds:[0x5b1f08]
        add esp, 0x14
        mov dword ptr ds:[0x5b1f04], esi
    L_484b0e:
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr ds:[0x5b1f08]
    L_484b1c:
        mov ecx, 0x1
        mov dword ptr ds:[0x5b1ef8], esi
        mov dword ptr ds:[0x569064], ecx
        mov dword ptr ds:[0x56906c], ecx
        mov dword ptr ds:[0x569068], ecx
        mov ecx, dword ptr ds:[0x5b1f04]
        cmp ecx, esi
        jz L_484b56
        mov eax, dword ptr [ecx + 0xc]
        and al, 0xfb
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f08]
        mov dword ptr ds:[0x5b1f04], esi
    L_484b56:
        cmp eax, esi
        jz L_484b68
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484b68:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484bd3
        jmp L_484bc5
    L_484b73:
        mov eax, 0x1
        mov dword ptr ds:[0x5b1ef8], esi
        mov dword ptr ds:[0x569064], eax
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484ba5
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484ba5:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484bbc
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484bbc:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484bd3
    L_484bc5:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484bd3:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_485088
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
        jmp L_485088
    L_484bf4:
        mov eax, dword ptr ds:[0x5b1efc]
        sub eax, esi
        jz L_484d48
        dec eax
        jz L_484d25
        dec eax
        jnz L_484d5e
        mov eax, dword ptr ds:[0x5b1f14]
        cmp eax, esi
        mov eax, dword ptr ds:[0x5b1f04]
        jz L_484cb6
        cmp eax, esi
        jz L_484c34
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484c34:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484c4b
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484c4b:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484c62
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484c62:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484c7a
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_484c7a:
        mov edx, dword ptr ds:[0x5b1f14]
        mov eax, dword ptr ds:[0x5d20fc]
        push edx
        push eax
        call dword ptr [unlink_clear_bits_481d20]
        mov eax, dword ptr ds:[0x5b1f14]
        add esp, 0x8
        mov edx, dword ptr [eax + 0x20]
        and edx, 0xfffffffd
        mov dword ptr [eax + 0x20], edx
        mov eax, dword ptr ds:[0x5b1f14]
        mov ecx, dword ptr [eax + 0x20]
        and ecx, 0xfffffffe
        mov dword ptr [eax + 0x20], ecx
        mov dword ptr ds:[0x5b1f14], esi
        jmp L_484d5e
    L_484cb6:
        cmp eax, esi
        jz L_484cc9
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484cc9:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484ce0
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484ce0:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484cf7
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484cf7:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484d0f
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_484d0f:
        mov dword ptr ds:[0x5b1ef8], 0x5
        mov dword ptr ds:[0x5b1efc], 0x3
        jmp L_484d5e
    L_484d25:
        mov eax, dword ptr ds:[0x5b1f10]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [eax + 0xc]
        mov eax, dword ptr ds:[0x5d20fc]
        push ecx
        push edx
        push eax
        call dword ptr [link_remove_48b950]
        add esp, 0xc
        mov dword ptr ds:[0x5b1f10], esi
        jmp L_484d5e
    L_484d48:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5d20fc]
        push ecx
        push edx
        call dword ptr [list_remove_item_48b9e0]
        add esp, 0x8
    L_484d5e:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484d76
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484d76:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484d8d
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484d8d:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484da4
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484da4:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484dbc
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_484dbc:
        mov dword ptr ds:[0x5b1ef8], esi
        jmp L_485074
    L_484dc7:
        mov eax, dword ptr ds:[0x5b1f14]
        mov edi, 0x1
        cmp eax, esi
        mov dword ptr ds:[0x569064], edi
        mov dword ptr ds:[0x56906c], edi
        mov dword ptr ds:[0x569068], edi
        jz L_484e1b
        mov ecx, dword ptr [eax + 0x20]
        and ecx, 0xfffffffd
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr ds:[0x5b1f14]
        mov eax, dword ptr ds:[0x5b1f04]
        cmp ecx, esi
        jz L_484e20
        cmp eax, esi
        jz L_484e20
        push ecx
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [obj_link_pair_48ad00]
        mov eax, dword ptr ds:[0x5b1f14]
        add esp, 0xc
        or dword ptr [eax + 0x20], edi
    L_484e1b:
        mov eax, dword ptr ds:[0x5b1f04]
    L_484e20:
        cmp eax, esi
        mov dword ptr ds:[0x5b1f14], esi
        jz L_484e39
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484e39:
        mov eax, dword ptr ds:[0x5b1f08]
        cmp eax, esi
        jz L_484e50
        mov ecx, dword ptr [eax + 0xc]
        and ecx, ebp
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f08], esi
    L_484e50:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484e67
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f0c], esi
    L_484e67:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484e7f
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_484e7f:
        mov dword ptr ds:[0x5b1ef8], esi
        jmp L_485088
    L_484e8a:
        mov eax, dword ptr ds:[0x5b1ee0]
        cmp eax, 0x2
        jnz L_484ef1
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484ead
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        xor eax, eax
        mov dword ptr ds:[0x5b1f10], eax
    L_484ead:
        mov ecx, dword ptr ds:[0x5b1f08]
        mov edx, dword ptr ds:[0x5b1f4c]
        cmp ecx, edx
        jz L_484fbf
        cmp ecx, esi
        jz L_484ed3
        mov eax, dword ptr [ecx + 0xc]
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        mov edx, dword ptr ds:[0x5b1f4c]
    L_484ed3:
        mov dword ptr ds:[0x5b1f08], edx
        mov eax, dword ptr [edx + 0xc]
        or al, 0x8
        mov dword ptr [edx + 0xc], eax
        mov ecx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f10]
        jmp L_484fbf
    L_484ef1:
        cmp eax, 0x3
        jnz L_484f51
        mov ecx, dword ptr ds:[0x5b1f08]
        cmp ecx, esi
        jz L_484f10
        mov eax, dword ptr [ecx + 0xc]
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        xor ecx, ecx
        mov dword ptr ds:[0x5b1f08], ecx
    L_484f10:
        mov eax, dword ptr ds:[0x5b1f10]
        mov edx, dword ptr ds:[0x5b1f50]
        cmp eax, edx
        jz L_484fbf
        cmp eax, esi
        jz L_484f36
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr ds:[0x5b1f50]
    L_484f36:
        mov dword ptr ds:[0x5b1f10], edx
        mov eax, dword ptr [edx + 0x14]
        or al, 0x10
        mov dword ptr [edx + 0x14], eax
        mov ecx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f10]
        jmp L_484fbf
    L_484f51:
        mov eax, dword ptr ds:[0x5b1f04]
        cmp eax, esi
        jz L_484f69
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr ds:[0x5b1f04], esi
    L_484f69:
        mov ecx, dword ptr ds:[0x5b1f08]
        cmp ecx, esi
        jz L_484f83
        mov eax, dword ptr [ecx + 0xc]
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        xor ecx, ecx
        mov dword ptr ds:[0x5b1f08], ecx
    L_484f83:
        mov eax, dword ptr ds:[0x5b1f0c]
        cmp eax, esi
        jz L_484fa0
        mov ecx, dword ptr [eax + 0x14]
        and ecx, ebp
        mov dword ptr [eax + 0x14], ecx
        mov ecx, dword ptr ds:[0x5b1f08]
        mov dword ptr ds:[0x5b1f0c], esi
    L_484fa0:
        mov eax, dword ptr ds:[0x5b1f10]
        cmp eax, esi
        jz L_484fbf
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov ecx, dword ptr ds:[0x5b1f08]
        xor eax, eax
        mov dword ptr ds:[0x5b1f10], eax
    L_484fbf:
        cmp ecx, esi
        jz L_484fe5
        mov eax, dword ptr ds:[0x5d20fc]
        lea edx, dword ptr [esp + 0xbc]
        push edx
        push ecx
        push eax
        call dword ptr [dialog_91_486130]
        mov ecx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f10]
        add esp, 0xc
    L_484fe5:
        cmp eax, esi
        jz L_485004
        mov ecx, dword ptr ds:[0x5d20fc]
        push eax
        push ecx
        call dword ptr [dialog_93_485260]
        mov ecx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f10]
        add esp, 0x8
    L_485004:
        mov edx, dword ptr ds:[0x5b1f04]
        mov dword ptr ds:[0x5b1ef8], esi
        cmp edx, esi
        jz L_48502d
        mov eax, dword ptr [edx + 0xc]
        and al, 0xfb
        mov dword ptr [edx + 0xc], eax
        mov ecx, dword ptr ds:[0x5b1f08]
        mov eax, dword ptr ds:[0x5b1f10]
        mov dword ptr ds:[0x5b1f04], esi
    L_48502d:
        cmp ecx, esi
        jz L_485044
        mov eax, dword ptr [ecx + 0xc]
        and eax, ebp
        mov dword ptr [ecx + 0xc], eax
        mov eax, dword ptr ds:[0x5b1f10]
        mov dword ptr ds:[0x5b1f08], esi
    L_485044:
        mov ecx, dword ptr ds:[0x5b1f0c]
        cmp ecx, esi
        jz L_485061
        mov eax, dword ptr [ecx + 0x14]
        and eax, ebp
        mov dword ptr [ecx + 0x14], eax
        mov eax, dword ptr ds:[0x5b1f10]
        mov dword ptr ds:[0x5b1f0c], esi
    L_485061:
        cmp eax, esi
        jz L_485074
    L_485065:
        mov ecx, dword ptr [eax + 0x14]
        and ecx, 0xffffffef
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5b1f10], esi
    L_485074:
        mov eax, 0x1
        mov dword ptr ds:[0x569064], eax
        mov dword ptr ds:[0x56906c], eax
        mov dword ptr ds:[0x569068], eax
    L_485088:
        test byte ptr [ebx + 0x284], 0x2
        jz L_4850a5
        mov eax, dword ptr ds:[0x5b1ef4]
        dec eax
        jz L_48509f
        dec eax
        jz L_48509f
        dec eax
        jnz L_4850a5
    L_48509f:
        mov dword ptr ds:[0x5b1ef4], esi
    L_4850a5:
        mov eax, dword ptr [esp + 0x330]
        mov ecx, dword ptr [esp + 0x334]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x344]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x338]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x338]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x314
        ret
    }
}
RE_HOOK(0x481da0, entry_d2_message_481da0, "8b 44 24 0c 81 ec 14 03 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_48.cpp, fieldc_toggle_481b10).
// Ruft u. a. dlg_axis_values_validate_4852b0, crt_sprintf, foreach_unvisited_48d810; Texte
// "Are_you_sure_you_want_to_mak", "Confirm_Link_Reset". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4855c0
__declspec(naked) int __cdecl fn_4855c0() {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x210
        sub eax, 0x110
        push esi
        push edi
        jz L_4858c2
        dec eax
        jnz L_485b25
        mov eax, dword ptr [esp + 0x224]
        and eax, 0xffff
        cmp eax, 0x3ed
        jg L_4857d5
        jz L_485740
        dec eax
        jz L_485625
        dec eax
        jnz L_485b25
        mov eax, dword ptr [esp + 0x21c]
        push 0x0
        push eax
        call dword ptr ds:[0x55c1b8]
        pop edi
        mov eax, 0x1
        pop esi
        add esp, 0x210
        ret 0x10
    L_485625:
        mov ecx, dword ptr ds:[0x5b2190]
        mov esi, dword ptr [esp + 0x21c]
        push ecx
        push esi
        call dword ptr [dlg_axis_values_validate_4852b0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_485b25
        mov edi, dword ptr ds:[0x55c210]
        push 0x41d
        push esi
        call edi
        test eax, eax
        jz L_4856a5
        mov edx, dword ptr ds:[0x5b1f78]
        lea eax, dword ptr [esp + 0x118]
        push edx
        push 0x5692a4
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x118]
        push 0x31
        push 0x569290
        push ecx
        push esi
        call dword ptr ds:[0x55c20c]
        cmp eax, 0x1
        jnz L_485727
        mov edx, dword ptr ds:[0x5b208c]
        push 0x5b1f78
        push 0x488390
        push edx
        jmp L_48571f
    L_4856a5:
        push 0x444
        push esi
        call edi
        test eax, eax
        jz L_485727
        mov eax, dword ptr ds:[0x5b1f78]
        lea ecx, dword ptr [esp + 0x118]
        push eax
        push 0x56924c
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x118]
        push 0x31
        push 0x569290
        push edx
        push esi
        call dword ptr ds:[0x55c20c]
        cmp eax, 0x1
        jnz L_485727
        mov eax, dword ptr ds:[0x5b2190]
        xor edx, edx
        mov ecx, dword ptr [eax + 0xc]
        mov dl, byte ptr [ecx + 0xe]
        xor ecx, ecx
        mov dword ptr [esp + 0xc], edx
        mov eax, dword ptr [eax + 0x10]
        mov edx, dword ptr ds:[0x5b1f78]
        mov cl, byte ptr [eax + 0xe]
        lea eax, dword ptr [esp + 0xc]
        mov dword ptr [esp + 0x10], ecx
        mov ecx, dword ptr ds:[0x5b208c]
        push eax
        push 0x4883b0
        mov dword ptr [esp + 0x1c], edx
        push ecx
    L_48571f:
        call dword ptr [foreach_unvisited_48d810]
        add esp, 0xc
    L_485727:
        push 0x0
        push esi
        call dword ptr ds:[0x55c1b8]
        pop edi
        mov eax, 0x1
        pop esi
        add esp, 0x210
        ret 0x10
    L_485740:
        mov esi, dword ptr [esp + 0x21c]
        push 0x3ed
        push esi
        call dword ptr ds:[0x55c210]
        test eax, eax
        push 0x428
        push esi
        jz L_4857a8
        call dword ptr ds:[0x55c1c8]
        push 0x1
        push eax
        call dword ptr ds:[0x55c1a0]
        fld dword ptr ds:[0x5b1f74]
        sub esp, 0x8
        lea edx, dword ptr [esp + 0x20]
        fstp qword ptr [esp]
        push 0x569208
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x428
        push esi
        call dword ptr ds:[0x55c198]
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x210
        ret 0x10
    L_4857a8:
        call dword ptr ds:[0x55c1c8]
        push 0x0
        push eax
        call dword ptr ds:[0x55c1a0]
        push 0x5b188c
        push 0x428
        push esi
        call dword ptr ds:[0x55c198]
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x210
        ret 0x10
    L_4857d5:
        sub eax, 0x42a
        jz L_48587e
        sub eax, 0xa
        jnz L_485b25
        mov esi, dword ptr [esp + 0x21c]
        push 0x434
        push esi
        call dword ptr ds:[0x55c210]
        test eax, eax
        push 0x427
        push esi
        jz L_485851
        call dword ptr ds:[0x55c1c8]
        push 0x1
        push eax
        call dword ptr ds:[0x55c1a0]
        fld dword ptr ds:[0x5b1f70]
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x20]
        fstp qword ptr [esp]
        push 0x569208
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x427
        push esi
        call dword ptr ds:[0x55c198]
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x210
        ret 0x10
    L_485851:
        call dword ptr ds:[0x55c1c8]
        push 0x0
        push eax
        call dword ptr ds:[0x55c1a0]
        push 0x5b188c
        push 0x427
        push esi
        call dword ptr ds:[0x55c198]
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x210
        ret 0x10
    L_48587e:
        mov eax, dword ptr [esp + 0x21c]
        push 0x42a
        push eax
        call dword ptr ds:[0x55c210]
        test eax, eax
        mov eax, dword ptr ds:[0x5b1f84]
        jz L_4858ae
        and al, 0xfb
        pop edi
        mov dword ptr ds:[0x5b1f84], eax
        xor eax, eax
        pop esi
        add esp, 0x210
        ret 0x10
    L_4858ae:
        or al, 0x4
        pop edi
        mov dword ptr ds:[0x5b1f84], eax
        xor eax, eax
        pop esi
        add esp, 0x210
        ret 0x10
    L_4858c2:
        mov eax, dword ptr ds:[0x5b2190]
        mov ecx, 0x7
        mov esi, eax
        mov edi, 0x5b1f70
        rep movsd
        mov ecx, dword ptr [eax + 0x10]
        mov eax, dword ptr [eax + 0xc]
        push ebx
        push ebp
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [eax + 0x8]
        push edx
        push ecx
        lea edx, dword ptr [esp + 0x28]
        push 0x569228
        push edx
        call dword ptr [crt_sprintf]
        mov esi, dword ptr [esp + 0x234]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x20]
        push eax
        push esi
        call dword ptr ds:[0x55c1a8]
        mov ecx, dword ptr ds:[0x5b2190]
        mov edi, dword ptr ds:[0x55c1a4]
        mov ebx, dword ptr ds:[0x55c1c8]
        mov ebp, dword ptr ds:[0x55c1a0]
        test byte ptr [ecx + 0x14], 0x1
        jz L_4859ac
        push 0x1
        push 0x434
        push esi
        call edi
        push 0x0
        push 0x3ed
        push esi
        call edi
        push 0x427
        push esi
        call ebx
        mov edx, dword ptr ds:[0x5b2190]
        sub esp, 0x8
        mov dword ptr [esp + 0x18], eax
        lea eax, dword ptr [esp + 0x28]
        fld dword ptr [edx]
        fstp qword ptr [esp]
        push 0x569208
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        push 0x427
        push esi
        call dword ptr ds:[0x55c198]
        push 0x1
        mov edx, dword ptr [esp + 0x14]
        push edx
        call ebp
        push 0x428
        push esi
        call ebx
        push 0x5b188c
        push 0x428
        push esi
        mov dword ptr [esp + 0x1c], eax
        call dword ptr ds:[0x55c198]
        push 0x0
        mov eax, dword ptr [esp + 0x14]
        push eax
        call ebp
    L_4859ac:
        mov ecx, dword ptr ds:[0x5b2190]
        test byte ptr [ecx + 0x14], 0x2
        jz L_485a3c
        push 0x1
        push 0x3ed
        push esi
        call edi
        push 0x0
        push 0x434
        push esi
        call edi
        push 0x427
        push esi
        call ebx
        push 0x5b188c
        push 0x427
        push esi
        mov dword ptr [esp + 0x1c], eax
        call dword ptr ds:[0x55c198]
        push 0x0
        mov edx, dword ptr [esp + 0x14]
        push edx
        call ebp
        push 0x428
        push esi
        call ebx
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr ds:[0x5b2190]
        fld dword ptr [eax + 0x4]
        fstp qword ptr [esp]
        push 0x569208
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x20]
        push edx
        push 0x428
        push esi
        call dword ptr ds:[0x55c198]
        push 0x1
        mov eax, dword ptr [esp + 0x14]
        push eax
        call ebp
    L_485a3c:
        mov ecx, dword ptr ds:[0x5b2190]
        test byte ptr [ecx + 0x14], 0x3
        jnz L_485add
        push 0x1
        push 0x3ed
        push esi
        call edi
        push 0x1
        push 0x434
        push esi
        call edi
        mov edx, dword ptr ds:[0x5b2190]
        sub esp, 0x8
        lea eax, dword ptr [esp + 0x28]
        fld dword ptr [edx]
        fstp qword ptr [esp]
        push 0x569208
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        push 0x427
        push esi
        call dword ptr ds:[0x55c198]
        mov edx, dword ptr ds:[0x5b2190]
        sub esp, 0x8
        lea eax, dword ptr [esp + 0x28]
        fld dword ptr [edx + 0x4]
        fstp qword ptr [esp]
        push 0x569208
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        push 0x428
        push esi
        call dword ptr ds:[0x55c198]
        push 0x428
        push esi
        call ebx
        push 0x1
        push eax
        call ebp
        push 0x427
        push esi
        call ebx
        push 0x1
        push eax
        call ebp
    L_485add:
        mov edx, dword ptr ds:[0x5b2190]
        pop ebp
        pop ebx
        test byte ptr [edx + 0x14], 0x4
        jnz L_485aef
        push 0x1
        jmp L_485af1
    L_485aef:
        push 0x0
    L_485af1:
        push 0x42a
        push esi
        call edi
        mov eax, dword ptr ds:[0x5b2190]
        lea edx, dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        push 0x5610d4
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x429
        push esi
        call dword ptr ds:[0x55c198]
    L_485b25:
        pop edi
        xor eax, eax
        pop esi
        add esp, 0x210
        ret 0x10
    }
}
RE_HOOK(0x4855c0, fn_4855c0, "8b 44 24 08 81 ec 10 02 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_48.cpp, dialog_93_485260).
// Ruft u. a. binding_dialog_apply_486280, fn_48a240, tree_build_1c_48a080, tree_build_24_489ed0; Texte
// "You_are_about_to_perform_an_", "Confirm_Operation". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl
// für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x486a00
__declspec(naked) int __cdecl fn_486a00() {
    __asm {
        mov eax, dword ptr [esp + 0x8]
        sub esp, 0x208
        sub eax, 0x53
        push ebx
        push ebp
        push esi
        push edi
        jz L_487265
        sub eax, 0xbd
        jz L_486f18
        dec eax
        jnz L_4872ba
        mov ebp, dword ptr [esp + 0x224]
        mov eax, ebp
        and eax, 0xffff
        cmp eax, 0x416
        jg L_486c8f
        jz L_486ba9
        dec eax
        jz L_486e37
        dec eax
        jz L_486b87
        sub eax, 0x404
        jnz L_4872ba
        mov ebp, dword ptr [esp + 0x21c]
        lea eax, dword ptr [esp + 0x14]
        push eax
        push ebp
        call dword ptr [binding_dialog_apply_486280]
        add esp, 0x8
        test eax, eax
        jz L_4872ba
        mov eax, dword ptr ds:[0x5b21f0]
        mov ecx, dword ptr [esp + 0x14]
        mov esi, dword ptr [eax + 0x40]
        mov dword ptr [eax + 0x40], ecx
        mov edx, dword ptr ds:[0x5b234c]
        push edx
        call dword ptr [fn_48a240]
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [tree_build_1c_48a080]
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [tree_build_24_489ed0]
        mov edx, dword ptr ds:[0x5b21f0]
        add esp, 0xc
        push 0x41e
        push ebp
        mov dword ptr [edx + 0x40], esi
        call dword ptr ds:[0x55c1c8]
        mov ebx, dword ptr ds:[0x55c1cc]
        push 0x0
        mov edi, eax
        push 0x0
        push 0x184
        push edi
        call ebx
        mov eax, dword ptr ds:[0x5b21f0]
        xor esi, esi
        mov ecx, dword ptr [eax + 0x2c]
        test ecx, ecx
        jbe L_486b2b
    L_486aea:
        mov ecx, dword ptr ds:[0x5b234c]
        mov eax, dword ptr [eax + 0x30]
        add eax, esi
        mov edx, dword ptr [ecx + 0x14]
        mov eax, dword ptr [edx + eax*4]
        lea edx, dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        push 0x56a4e0
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x0
        push 0x180
        push edi
        call ebx
        mov eax, dword ptr ds:[0x5b21f0]
        inc esi
        cmp esi, dword ptr [eax + 0x2c]
        jc L_486aea
    L_486b2b:
        mov esi, dword ptr ds:[0x55c1ac]
        push 0x0
        push 0x0
        push edi
        call esi
        mov ecx, dword ptr ds:[0x5b21f0]
        lea eax, dword ptr [esp + 0x18]
        mov edx, dword ptr [ecx + 0x2c]
        push edx
        push 0x5610d4
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x18]
        push ecx
        push 0x41f
        push ebp
        call dword ptr ds:[0x55c198]
        push 0x41f
        push ebp
        call dword ptr ds:[0x55c1c8]
        push 0x0
        push 0x0
        push eax
        call esi
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486b87:
        mov edx, dword ptr [esp + 0x21c]
        push 0x0
        push edx
        call dword ptr ds:[0x55c1b8]
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486ba9:
        mov eax, dword ptr ds:[0x5b21f0]
        test dword ptr [eax + 0xc], 0xff0000
        jnz L_486c6b
        mov esi, dword ptr [esp + 0x21c]
        push 0x416
        push esi
        call dword ptr ds:[0x55c210]
        mov edi, dword ptr ds:[0x55c198]
        push 0x5b188c
        test eax, eax
        push 0x417
        push esi
        jz L_486c27
        call edi
        push 0x5b188c
        push 0x426
        push esi
        call edi
        mov edi, dword ptr ds:[0x55c1c8]
        push 0x417
        push esi
        call edi
        mov ebx, dword ptr ds:[0x55c1a0]
        push 0x1
        push eax
        call ebx
        push 0x426
        push esi
        call edi
        push 0x1
        push eax
        call ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486c27:
        call edi
        push 0x5b188c
        push 0x426
        push esi
        call edi
        mov edi, dword ptr ds:[0x55c1c8]
        push 0x417
        push esi
        call edi
        mov ebx, dword ptr ds:[0x55c1a0]
        push 0x0
        push eax
        call ebx
        push 0x426
        push esi
        call edi
        push 0x0
        push eax
        call ebx
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486c6b:
        mov ecx, dword ptr [esp + 0x21c]
        push 0x0
        push 0x416
        push ecx
        call dword ptr ds:[0x55c1a4]
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486c8f:
        sub eax, 0x41b
        jz L_486e37
        dec eax
        jz L_486d6e
        dec eax
        jnz L_4872ba
        mov eax, dword ptr ds:[0x5b21f0]
        xor edx, edx
        lea ecx, dword ptr [esp + 0x118]
        mov dl, byte ptr [eax + 0xe]
        push edx
        push 0x56a474
        push ecx
        call dword ptr [crt_sprintf]
        mov esi, dword ptr [esp + 0x228]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x118]
        push 0x31
        push 0x56a460
        push edx
        push esi
        call dword ptr ds:[0x55c20c]
        cmp eax, 0x1
        jnz L_4872ba
        mov edi, dword ptr ds:[0x55c210]
        push 0x44d
        push esi
        call edi
        dec eax
        push 0x44e
        neg eax
        sbb eax, eax
        push esi
        inc eax
        mov dword ptr ds:[0x56a318], eax
        call edi
        dec eax
        push 0x44f
        neg eax
        sbb eax, eax
        push esi
        inc eax
        mov dword ptr ds:[0x56a31c], eax
        call edi
        dec eax
        mov ecx, dword ptr ds:[0x5b21f0]
        neg eax
        sbb eax, eax
        lea edx, dword ptr [esp + 0x10]
        inc eax
        push edx
        mov dword ptr ds:[0x56a320], eax
        xor eax, eax
        mov al, byte ptr [ecx + 0xe]
        push 0x4869c0
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr ds:[0x5b234c]
        push eax
        call dword ptr [list_foreach_48d900]
        add esp, 0xc
        push 0x0
        push 0x0
        push esi
        call dword ptr ds:[0x55c1ac]
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486d6e:
        mov esi, dword ptr [esp + 0x21c]
        mov edi, dword ptr ds:[0x55c210]
        push 0x44d
        push esi
        call edi
        dec eax
        push 0x44e
        neg eax
        sbb eax, eax
        push esi
        inc eax
        mov dword ptr ds:[0x56a318], eax
        call edi
        dec eax
        push 0x44f
        neg eax
        sbb eax, eax
        push esi
        inc eax
        mov dword ptr ds:[0x56a31c], eax
        call edi
        mov ecx, dword ptr ds:[0x56a31c]
        dec eax
        mov edx, dword ptr ds:[0x56a318]
        neg eax
        sbb eax, eax
        inc eax
        mov dword ptr ds:[0x56a320], eax
        push eax
        mov eax, dword ptr ds:[0x5b21f0]
        push ecx
        push edx
        push eax
        call dword ptr [ai_edit_node_load_registry_485d00]
        mov ecx, dword ptr ds:[0x5b21f0]
        add esp, 0x8
        lea edx, dword ptr [esp + 0x20]
        fld dword ptr [ecx + 0x1c]
        fstp qword ptr [esp]
        push 0x569208
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x413
        push esi
        call dword ptr ds:[0x55c198]
        mov ecx, dword ptr ds:[0x5b21f0]
        push ecx
        push esi
        call dword ptr [dlg_flags_check_485f80]
        mov edx, dword ptr ds:[0x5b21f0]
        push edx
        push esi
        call dword ptr [dlg_set_text_433]
        add esp, 0x10
        push 0x0
        push 0x0
        push esi
        call dword ptr ds:[0x55c1ac]
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486e37:
        mov ebx, dword ptr [esp + 0x21c]
        push 0x5b2198
        push ebx
        call dword ptr [placement_dlg_apply_fields_486430]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_4872ba
        mov esi, dword ptr ds:[0x55c210]
        push 0x44d
        push ebx
        call esi
        dec eax
        push 0x44e
        neg eax
        sbb eax, eax
        push ebx
        inc eax
        mov dword ptr ds:[0x56a318], eax
        call esi
        dec eax
        push 0x44f
        neg eax
        sbb eax, eax
        push ebx
        inc eax
        mov dword ptr ds:[0x56a31c], eax
        call esi
        dec eax
        mov ecx, 0x15
        neg eax
        sbb eax, eax
        mov esi, 0x5b2198
        inc eax
        mov dword ptr ds:[0x56a320], eax
        mov eax, dword ptr ds:[0x5b21f0]
        lea edi, dword ptr [eax + 0x8]
        rep movsd
        mov ecx, dword ptr ds:[0x5b21f0]
        push ecx
        push ebx
        call dword ptr [dlg_flags_read_486070]
        mov edx, dword ptr ds:[0x5b21f0]
        push edx
        push ebx
        call dword ptr [dlg_get_text_433]
        mov eax, dword ptr ds:[0x5b234c]
        push eax
        call dword ptr [fn_48a240]
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [tree_build_1c_48a080]
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [tree_build_24_489ed0]
        add esp, 0x1c
        cmp bp, 0x41b
        jnz L_486efd
        mov eax, dword ptr ds:[0x5b21f0]
        push eax
        call dword ptr [ai_edit_node_save_registry_485b40]
        add esp, 0x4
    L_486efd:
        push 0x1
        push ebx
        call dword ptr ds:[0x55c1b8]
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x208
        ret 0x10
    L_486f18:
        mov ecx, dword ptr ds:[0x5b21f0]
        lea eax, dword ptr [esp + 0x18]
        mov edx, dword ptr [ecx + 0x8]
        push edx
        push 0x56a444
        push eax
        call dword ptr [crt_sprintf]
        mov ebx, dword ptr [esp + 0x228]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x18]
        push ecx
        push ebx
        call dword ptr ds:[0x55c1a8]
        mov eax, dword ptr ds:[0x5b21f0]
        xor edx, edx
        lea ecx, dword ptr [esp + 0x18]
        mov dl, byte ptr [eax + 0xe]
        push edx
        push 0x5610d4
        push ecx
        call dword ptr [crt_sprintf]
        mov esi, dword ptr ds:[0x55c198]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x412
        push ebx
        call esi
        mov eax, dword ptr ds:[0x5b21f0]
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x1c]
        fstp qword ptr [esp]
        push 0x569208
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x413
        push ebx
        call esi
        mov eax, dword ptr ds:[0x5b21f0]
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x3c]
        fstp qword ptr [esp]
        push 0x569208
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x414
        push ebx
        call esi
        mov eax, dword ptr ds:[0x5b21f0]
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x38]
        fstp qword ptr [esp]
        push 0x569208
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x415
        push ebx
        call esi
        mov eax, dword ptr ds:[0x5b21f0]
        lea edx, dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax + 0x2c]
        push ecx
        push 0x5610d4
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x41f
        push ebx
        call esi
        mov eax, dword ptr ds:[0x5b21f0]
        sub esp, 0x8
        sub esp, 0x8
        lea ecx, dword ptr [esp + 0x28]
        fld dword ptr [eax + 0x18]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x14]
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x10]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x56a3a8
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x20
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x421
        push ebx
        call esi
        mov ebp, dword ptr ds:[0x55c1c8]
        push 0x41e
        push ebx
        call ebp
        xor edi, edi
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr ds:[0x5b21f0]
        mov ecx, dword ptr [eax + 0x2c]
        test ecx, ecx
        jbe L_4870cf
    L_487086:
        mov ecx, dword ptr ds:[0x5b234c]
        mov eax, dword ptr [eax + 0x30]
        add eax, edi
        mov edx, dword ptr [ecx + 0x14]
        mov eax, dword ptr [edx + eax*4]
        lea edx, dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax + 0x8]
        push ecx
        push 0x56a4e0
        push edx
        call dword ptr [crt_sprintf]
        mov ecx, dword ptr [esp + 0x1c]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x0
        push 0x180
        push ecx
        call dword ptr ds:[0x55c1cc]
        mov eax, dword ptr ds:[0x5b21f0]
        inc edi
        cmp edi, dword ptr [eax + 0x2c]
        jc L_487086
    L_4870cf:
        push 0x41a
        push ebx
        call ebp
        mov edx, dword ptr ds:[0x5b21f0]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [edx + 0x28]
        test eax, eax
        jz L_48713c
        mov ecx, dword ptr [eax]
        xor edi, edi
        test ecx, ecx
        jbe L_48713c
        mov ebp, 0x4
    L_4870f5:
        mov edx, dword ptr [eax + ebp*1]
        lea eax, dword ptr [esp + 0x18]
        add edx, 0x8
        push edx
        push 0x56477c
        push eax
        call dword ptr [crt_sprintf]
        mov edx, dword ptr [esp + 0x1c]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x18]
        push ecx
        push 0x0
        push 0x180
        push edx
        call dword ptr ds:[0x55c1cc]
        mov edx, dword ptr ds:[0x5b21f0]
        inc edi
        add ebp, 0x4
        mov eax, dword ptr [edx + 0x28]
        cmp edi, dword ptr [eax]
        jc L_4870f5
        mov ebp, dword ptr ds:[0x55c1c8]
    L_48713c:
        mov eax, dword ptr [edx + 0x40]
        test eax, eax
        jz L_4871d8
        shr eax, 0x10
        push eax
        lea eax, dword ptr [esp + 0x1c]
        push 0x56a388
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea ecx, dword ptr [esp + 0x18]
        push ecx
        push 0x426
        push ebx
        call esi
        mov edx, dword ptr ds:[0x5b21f0]
        lea ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [edx + 0x40]
        and eax, 0xffff
        push eax
        push 0x56a388
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x417
        push ebx
        call esi
        push 0x417
        push ebx
        call ebp
        mov esi, dword ptr ds:[0x55c1a0]
        push 0x1
        push eax
        call esi
        push 0x426
        push ebx
        call ebp
        push 0x1
        push eax
        call esi
        push 0x416
        push ebx
        call ebp
        mov ebp, dword ptr ds:[0x55c1a4]
        push 0x1
        push 0x416
        push ebx
        call ebp
        mov edx, dword ptr ds:[0x5b21f0]
        jmp L_4871de
    L_4871d8:
        mov ebp, dword ptr ds:[0x55c1a4]
    L_4871de:
        lea esi, dword ptr [edx + 0x8]
        mov ecx, 0x15
        mov edi, 0x5b22f8
        push edx
        rep movsd
        mov ecx, 0x15
        mov esi, 0x5b22f8
        mov edi, 0x5b2198
        push ebx
        rep movsd
        call dword ptr [dlg_flags_check_485f80]
        mov eax, dword ptr ds:[0x5b21f0]
        push eax
        push ebx
        call dword ptr [dlg_set_text_433]
        mov esi, dword ptr ds:[0x56a318]
        add esp, 0x10
        xor ecx, ecx
        test esi, esi
        setnz cl
        push ecx
        push 0x44d
        push ebx
        call ebp
        mov esi, dword ptr ds:[0x56a31c]
        xor edx, edx
        test esi, esi
        setnz dl
        push edx
        push 0x44e
        push ebx
        call ebp
        mov esi, dword ptr ds:[0x56a320]
        xor eax, eax
        test esi, esi
        setnz al
        push eax
        push 0x44f
        push ebx
        call ebp
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    L_487265:
        mov ecx, dword ptr [esp + 0x228]
        push 0x100
        push 0x5b2350
        mov edx, dword ptr [ecx + 0x8]
        push edx
        call dword ptr [resource_module]
        push eax
        call dword ptr ds:[0x55c1e8]
        test eax, eax
        jnz L_48729c
        push 0x56a428
        push 0x5b2350
        call dword ptr [crt_sprintf]
        add esp, 0x8
    L_48729c:
        push 0x0
        push 0x486190
        call dword ptr [get_main_window]
        push eax
        push 0x94
        call dword ptr [resource_module]
        push eax
        call dword ptr ds:[0x55c1b4]
    L_4872ba:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0x208
        ret 0x10
    }
}
RE_HOOK(0x486a00, fn_486a00, "8b 44 24 08 81 ec 08 02 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x82 (eingetragen in text_49.cpp, table_entry_set_82_490780), nur als
// Direktwert erreichbar. Ruft u. a. list_free_all, list_is_empty, list_first, spw_object_free_53f970; Texte
// "sprites/effects/AirExplode%1", "sprites/effects/AirExplode.p". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4907e0
__declspec(naked) int __cdecl entry_82_message_4907e0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x16c
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x180]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x180]
        cmp ebp, 0x8
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_490bb3
        jz L_490a0e
        mov eax, ebp
        dec eax
        jz L_4908a3
        dec eax
        jnz L_490b75
        push esi
        call dword ptr [list_free_all]
        lea ecx, dword ptr [esi + 0x8]
        push ecx
        call dword ptr [list_free_all]
        lea edx, dword ptr [esi + 0x10]
        push edx
        call dword ptr [list_free_all]
        lea eax, dword ptr [esi + 0x18]
        push eax
        call dword ptr [list_free_all]
        lea ebx, dword ptr [esi + 0x20]
        push ebx
        call dword ptr [list_is_empty]
        add esp, 0x14
        test eax, eax
        jnz L_490872
    L_49084e:
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        mov ecx, dword ptr [edi + 0x10]
        push ecx
        call dword ptr [spw_object_free_53f970]
        push edi
        call dword ptr [list_delete]
        push ebx
        call dword ptr [list_is_empty]
        add esp, 0x10
        test eax, eax
        jz L_49084e
    L_490872:
        mov eax, dword ptr [esi + 0x40]
        xor edi, edi
        cmp eax, edi
        jz L_490887
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x40], edi
    L_490887:
        mov eax, dword ptr [esi + 0x44]
        cmp eax, edi
        jz L_490b75
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x44], edi
        jmp L_490b75
    L_4908a3:
        push esi
        call dword ptr [list_init]
        lea edx, dword ptr [esi + 0x8]
        push edx
        call dword ptr [list_init]
        lea eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [list_init]
        lea ecx, dword ptr [esi + 0x18]
        push ecx
        call dword ptr [list_init]
        lea edx, dword ptr [esi + 0x20]
        push edx
        call dword ptr [list_init]
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        add esp, 0x24
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x40], 0x0
        xor edi, edi
    L_4908e8:
        test edi, edi
        jz L_490904
        lea eax, dword ptr [edi + 0x1]
        lea ecx, dword ptr [esp + 0x7c]
        push eax
        push 0x56aeac
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0xc
        jmp L_490916
    L_490904:
        lea edx, dword ptr [esp + 0x7c]
        push 0x56ae8c
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0x8
    L_490916:
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        lea edx, dword ptr [esp + 0x80]
        mov ebx, dword ptr [eax + 0x8]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x3c], eax
        lea edx, dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x40], ecx
        push 0x41800000
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x34]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x40]
        push ecx
        push edx
        push 0x666
        push eax
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x4c], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + edi*4 + 0x28], eax
        inc edi
        cmp edi, 0x6
        jc L_4908e8
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56ae70
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56ae54
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f000000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56ae38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        jmp L_490b75
    L_490a0e:
        xor ebp, ebp
        xor ebx, ebx
        mov dword ptr [esp + 0x10], ebp
        call dword ptr [frame_seconds_avg]
        fstp dword ptr [esp + 0x14]
        push esi
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_490a73
    L_490a2e:
        push edi
        push esi
        call dword ptr [timer_accumulate_490d30]
        add esp, 0x8
        test eax, eax
        jz L_490a61
        push edi
        call dword ptr [list_remove]
        lea ecx, dword ptr [esi + 0x8]
        push edi
        push ecx
        call dword ptr [list_push_front]
        add esp, 0xc
        test ebx, ebx
        jz L_490a56
        push ebx
        jmp L_490a64
    L_490a56:
        push esi
        call dword ptr [list_first]
        add esp, 0x4
        jmp L_490a6d
    L_490a61:
        mov ebx, edi
        push edi
    L_490a64:
        push esi
        call dword ptr [list_next]
        add esp, 0x8
    L_490a6d:
        mov edi, eax
        test edi, edi
        jnz L_490a2e
    L_490a73:
        lea ebx, dword ptr [esi + 0x10]
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_490ace
    L_490a85:
        push edi
        push esi
        call dword ptr [timer_accum_over_490d90]
        add esp, 0x8
        test eax, eax
        jz L_490ab8
        push edi
        call dword ptr [list_remove]
        lea edx, dword ptr [esi + 0x18]
        push edi
        push edx
        call dword ptr [list_push_front]
        add esp, 0xc
        test ebp, ebp
        jz L_490aad
        push ebp
        jmp L_490abb
    L_490aad:
        push ebx
        call dword ptr [list_first]
        add esp, 0x4
        jmp L_490ac4
    L_490ab8:
        mov ebp, edi
        push edi
    L_490abb:
        push ebx
        call dword ptr [list_next]
        add esp, 0x8
    L_490ac4:
        mov edi, eax
        test edi, edi
        jnz L_490a85
        test ebp, ebp
        jnz L_490ae5
    L_490ace:
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jz L_490ae5
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x40], 0x0
    L_490ae5:
        lea edi, dword ptr [esi + 0x20]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_490b6e
    L_490af7:
        test byte ptr [esi + 0x8], 0x1
        jz L_490b5a
        fld dword ptr [esi + 0xc]
        fsub dword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0x10]
        fst dword ptr [esi + 0xc]
        fmul dword ptr ds:[0x55c34c]
        mov ecx, dword ptr [eax + 0xdc]
        fmul dword ptr [ecx + 0x144]
        fstp dword ptr [eax + 0x134]
        fld dword ptr [esi + 0xc]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_490b5a
        mov edx, dword ptr [esi + 0x10]
        push edx
        call dword ptr [spw_object_free_53f970]
        push esi
        call dword ptr [list_delete]
        mov eax, dword ptr [esp + 0x18]
        add esp, 0x8
        test eax, eax
        jz L_490b4f
        push eax
        jmp L_490b5f
    L_490b4f:
        push edi
        call dword ptr [list_first]
        add esp, 0x4
        jmp L_490b68
    L_490b5a:
        mov dword ptr [esp + 0x10], esi
        push esi
    L_490b5f:
        push edi
        call dword ptr [list_next]
        add esp, 0x8
    L_490b68:
        mov esi, eax
        test esi, esi
        jnz L_490af7
    L_490b6e:
        mov ebp, dword ptr [esp + 0x188]
    L_490b75:
        mov ecx, dword ptr [esp + 0x18c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x19c]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov ecx, dword ptr [esp + 0x18c]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x190]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x16c
        ret
    L_490bb3:
        cmp ebp, 0x10
        jz L_490d08
        cmp ebp, 0x1c13
        jnz L_490b75
        mov ebx, dword ptr [esp + 0x18c]
        xor ebp, ebp
        cmp ebx, ebp
        jnz L_490bde
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x16c
        ret
    L_490bde:
        test byte ptr [ebx], 0x1
        jnz L_490be9
        lea edi, dword ptr [esp + 0x34]
        jmp L_490c29
    L_490be9:
        lea eax, dword ptr [esi + 0x8]
        push eax
        call dword ptr [list_take_first]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jnz L_490c1f
        mov ecx, dword ptr ds:[0x869d3c]
        push 0x48
        push ecx
        call dword ptr [heap_alloc]
        mov edi, eax
        add esp, 0x8
        cmp edi, ebp
        jnz L_490c1f
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x16c
        ret
    L_490c1f:
        push edi
        push esi
        call dword ptr [list_push_back]
        add esp, 0x8
    L_490c29:
        mov edx, dword ptr [ebx]
        mov dword ptr [edi + 0x8], edx
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [edi + 0x10], eax
        mov ecx, dword ptr [ebx + 0x4]
        mov dword ptr [edi + 0xc], ecx
        mov edx, dword ptr [ebx + 0xc]
        mov dword ptr [edi + 0x1c], edx
        lea edx, dword ptr [ebx + 0x2c]
        fld dword ptr [ebx + 0x18]
        fadd st, st
        fstp dword ptr [edi + 0x20]
        mov eax, dword ptr [ebx + 0x10]
        mov dword ptr [edi + 0x14], eax
        mov ecx, dword ptr [ebx + 0x14]
        mov dword ptr [edi + 0x18], ecx
        mov ecx, dword ptr [edx]
        lea eax, dword ptr [edi + 0x24]
        mov dword ptr [edi + 0x24], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov al, byte ptr [edi + 0x8]
        test al, 0x8
        jz L_490c78
        mov eax, dword ptr [ebx + 0x1c]
        mov dword ptr [edi + 0x30], eax
    L_490c78:
        test byte ptr [edi + 0x8], 0x10
        jz L_490c86
        mov ecx, dword ptr [ebx + 0x20]
        mov dword ptr [edi + 0x34], ecx
        jmp L_490c8d
    L_490c86:
        mov dword ptr [edi + 0x34], 0x3f800000
    L_490c8d:
        mov al, byte ptr [edi + 0x8]
        mov dword ptr [edi + 0x40], ebp
        test al, 0x60
        mov dword ptr [edi + 0x44], ebp
        jz L_490cd5
        cmp dword ptr [esi + 0x40], ebp
        jnz L_490cbd
        mov edx, dword ptr [esp + 0x180]
        push 0x1
        push 0x1
        push ebp
        push edx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x40], eax
    L_490cbd:
        fld dword ptr [ebx + 0x24]
        fmul dword ptr ds:[0x55c384]
        fstp dword ptr [edi + 0x38]
        fld dword ptr [ebx + 0x28]
        fmul dword ptr ds:[0x55c318]
        fstp dword ptr [edi + 0x3c]
    L_490cd5:
        push edi
        push esi
        call dword ptr [fn_490dc0]
        mov eax, dword ptr [ebx]
        add esp, 0x8
        test al, 0x80
        jz L_490cf8
        and eax, 0x100
        add ebx, 0x38
        push eax
        push ebx
        push esi
        call dword ptr [drum_explode_spawn_491300]
        add esp, 0xc
    L_490cf8:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x16c
        ret
    L_490d08:
        mov ecx, dword ptr [esp + 0x18c]
        test ecx, ecx
        jz L_490b75
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_490b75
        push esi
        push ecx
        call dword ptr [effect_grids_draw_491120]
        add esp, 0x8
        jmp L_490b75
    }
}
RE_HOOK(0x4907e0, entry_82_message_4907e0, "81 ec 6c 01 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xe1 (eingetragen in text_49.cpp, table_entry_set_e1_4936a0), nur als
// Direktwert erreichbar. Ruft u. a. list_first, list_next, send_11a_49ad60, scripted_sequence_load_51ad50; Texte
// "Export/SSE/Med_Evac.SSE", "Fail_to_allocate_memory_for_". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x493700
__declspec(naked) int __cdecl entry_e1_message_493700(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0xc
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x20]
        push esi
        push edi
        mov edi, dword ptr [ecx + 0x8]
        cmp ebp, 0xf13
        ja L_4939dc
        jz L_49382e
        mov eax, ebp
        dec eax
        jz L_493804
        dec eax
        jz L_4937ba
        sub eax, 0x4
        jnz L_4939f7
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4939f7
    L_493753:
        mov edx, dword ptr [esi + 0x14]
        mov eax, dword ptr [esp + 0x2c]
        cmp edx, eax
        jz L_493773
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_493753
        jmp L_4939f7
    L_493773:
        mov eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4937ae
        push 0x56b134
        call dword ptr [scripted_sequence_load_51ad50]
        mov ecx, dword ptr [esi + 0x10]
        push 0x0
        push ecx
        push eax
        mov dword ptr [esi + 0x8], eax
        call dword ptr [table_instance_new_1f_51ba50]
        add edi, 0x20
        mov dword ptr [esi + 0xc], eax
        push edi
        push eax
        call dword ptr [obj_inner_set_1c_51cb70]
        add esp, 0x18
    L_4937ae:
        mov dword ptr [esi + 0x14], 0x0
        jmp L_4939f7
    L_4937ba:
        push edi
        call dword ptr [list_first]
        mov esi, eax
        xor ebx, ebx
        add esp, 0x4
        cmp esi, ebx
        jz L_4937ee
    L_4937cb:
        mov eax, dword ptr [esi + 0x14]
        cmp eax, ebx
        jz L_4937de
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x14], ebx
    L_4937de:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        cmp esi, ebx
        jnz L_4937cb
    L_4937ee:
        cmp edi, ebx
        jz L_4939f7
        push edi
        call dword ptr [list_free_all]
        add esp, 0x4
        jmp L_4939f7
    L_493804:
        call dword ptr [global_5b7f28_addr]
        mov esi, eax
        mov eax, edi
        xor edx, edx
        push edi
        mov dword ptr [eax], edx
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], edx
        call dword ptr [list_init]
        mov ecx, dword ptr [esi + 0x98]
        add esp, 0x4
        mov dword ptr [edi + 0x8], ecx
        jmp L_4939f7
    L_49382e:
        push edi
        mov dword ptr [esp + 0x28], 0x0
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_493860
    L_493843:
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [esp + 0x2c]
        cmp edx, ecx
        jz L_4938dd
        push eax
        push edi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_493843
    L_493860:
        mov eax, dword ptr [esp + 0x2c]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        add esp, 0x4
        test ebx, ebx
        jnz L_49387b
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_49387b:
        test dword ptr [ebx + 0x18], 0x20000
        jz L_4938aa
        mov ecx, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x24c
        push ecx
        call dword ptr [input_dispatch]
        mov ebp, eax
        add esp, 0x10
        test ebp, ebp
        jnz L_4938b9
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4938aa:
        mov eax, dword ptr [edi + 0x8]
        test eax, eax
        jle L_4938dd
        mov ebp, dword ptr [esp + 0x20]
        dec eax
        mov dword ptr [edi + 0x8], eax
    L_4938b9:
        mov edx, dword ptr ds:[0x869d3c]
        push 0x18
        push edx
        call dword ptr [heap_alloc_zero]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_4938e7
        push 0x56b0e0
        call dword ptr [bt_log]
        add esp, 0x4
    L_4938dd:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4938e7:
        lea eax, dword ptr [ebx + 0x20]
        mov ecx, dword ptr [ebx + 0x20]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [ebx + 0x18]
        test eax, 0x20000
        jz L_4939a0
        mov ecx, dword ptr [esp + 0x2c]
        push ebp
        mov dword ptr [esi + 0x10], ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_493945
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x428
        push edx
        call dword ptr [input_dispatch]
        mov dword ptr [esp + 0x30], eax
        add esp, 0x10
        fild dword ptr [esp + 0x20]
        fstp dword ptr [esp + 0x24]
    L_493945:
        fld dword ptr [esp + 0x18]
        fadd dword ptr [esp + 0x24]
        push 0x56b0c0
        fstp dword ptr [esp + 0x1c]
        call dword ptr [scripted_sequence_load_51ad50]
        fld dword ptr [esp + 0x28]
        mov ebx, eax
        mov dword ptr [esi + 0x8], ebx
        call dword ptr [__ftol]
        push eax
        mov eax, dword ptr [esi + 0x10]
        push eax
        push ebx
        call dword ptr [table_instance_new_1f_51ba50]
        lea ecx, dword ptr [esp + 0x20]
        mov dword ptr [esi + 0xc], eax
        push ecx
        push eax
        call dword ptr [obj_inner_set_1c_51cb70]
        add esp, 0x18
        mov dword ptr [esi + 0x14], 0x0
        push esi
        push edi
        call dword ptr [list_push_back]
        add esp, 0x8
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4939a0:
        mov eax, dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x2c]
        push 0x0
        push 0x0
        push 0x3a98
        push eax
        mov dword ptr [esi + 0x10], edx
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x10
        mov dword ptr [esi + 0x14], eax
        xor eax, eax
        push esi
        push edi
        mov dword ptr [esi + 0x8], eax
        mov dword ptr [esi + 0xc], eax
        call dword ptr [list_push_back]
        add esp, 0x8
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4939dc:
        mov eax, ebp
        sub eax, 0xf14
        jz L_4939f3
        dec eax
        jnz L_4939f7
        mov eax, dword ptr [edi + 0x8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4939f3:
        add dword ptr [edi + 0x8], 0x3
    L_4939f7:
        mov edx, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x3c]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x30]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x493700, entry_e1_message_493700, "8b 44 24 04 83 ec 0c");

// Nachrichtenfunktion des Tabelleneintrags 0xeb (eingetragen in text_49.cpp, table_entry_set_eb_494c90), nur als
// Direktwert erreichbar. Ruft u. a. dispatch_a14_491910, send_122_49ab00, list_first, list_move_back_14_497300; 1
// Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x494d30
__declspec(naked) int __cdecl entry_eb_message_494d30(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0xc
        push ebx
        mov ebx, dword ptr [esp + 0x20]
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x28]
        cmp edi, 0x21c
        mov esi, dword ptr [eax + 0x8]
        ja L_4951e7
        cmp edi, 0x21c
        jz L_4951c8
        cmp edi, 0x213
        ja L_49511f
        jz L_49502b
        cmp edi, 0x10
        ja L_495015
        jz L_494fe9
        mov eax, edi
        dec eax
        jz L_494de9
        dec eax
        jnz L_4954ab
        mov eax, dword ptr [esi + 0x1c]
        test eax, eax
        jz L_494da5
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], 0x0
    L_494da5:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi]
        mov ebp, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4954ab
    L_494dc2:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [esi]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_494dc2
        jmp L_4954ab
    L_494de9:
        mov ecx, dword ptr [esp + 0x30]
        lea ebp, dword ptr [esi + 0xc]
        lea edi, dword ptr [esi + 0x8]
        xor eax, eax
        add ecx, 0x2c
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x58], eax
        mov dword ptr [esi + 0x5c], eax
        mov dword ptr [esi + 0x60], eax
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [ebp], eax
        mov dword ptr [edi], eax
        mov dword ptr [esi + 0x40], eax
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x18], 0x3f800000
        mov edx, dword ptr [ecx]
        lea eax, dword ptr [esi + 0x34]
        mov dword ptr [esi + 0x34], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, 0x1e
        jnz L_494e46
        fld dword ptr [ebx + 0x84]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [ebx + 0x84]
    L_494e46:
        mov eax, dword ptr [esi]
        push edi
        mov edx, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [edx*4 + 0x58def0]
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [esi + 0x10], ecx
        mov eax, dword ptr [eax + 0x1c]
        lea ebx, dword ptr [edx + 0x8]
        mov ecx, dword ptr [eax*4 + 0x58d190]
        push ebx
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov edx, dword ptr [esi]
        add esp, 0x10
        mov eax, dword ptr [edx + 0x1c]
        push ebp
        push ebx
        mov ecx, dword ptr [eax*4 + 0x58d4e8]
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov eax, dword ptr [edi]
        add esp, 0x10
        test eax, eax
        jz L_494f09
        mov eax, dword ptr [eax + 0x8]
        mov edx, dword ptr [eax + 0x20]
        and edx, 0xfffffffb
        mov dword ptr [eax + 0x20], edx
        mov eax, dword ptr [edi]
        mov edx, dword ptr [eax + 0x8]
        add eax, 0xc
        mov ecx, dword ptr [edx + 0x5c]
        mov dword ptr [esi + 0x28], ecx
        mov edx, dword ptr [eax - 0x4]
        mov ecx, dword ptr [edx + 0x60]
        mov dword ptr [esi + 0x2c], ecx
        mov edx, dword ptr [eax - 0x4]
        mov ecx, dword ptr [edx + 0x64]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x30], ecx
        mov ecx, dword ptr [eax]
        add edx, 0x20
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov edi, dword ptr [edi]
        mov ecx, dword ptr [edi + 0x8]
        fld dword ptr [ecx + 0x3c]
        fchs
        fstp dword ptr [esi + 0x34]
        mov edx, dword ptr [edi + 0x8]
        fld dword ptr [edx + 0x40]
        fchs
        fstp dword ptr [esi + 0x38]
        mov eax, dword ptr [edi + 0x8]
        mov edx, dword ptr [esi]
        fld dword ptr [eax + 0x44]
        fchs
        fstp dword ptr [esi + 0x3c]
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [ecx + 0xc8], edx
    L_494f09:
        mov eax, dword ptr [ebp]
        test eax, eax
        jz L_494f2a
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        or ecx, 0x4
        mov dword ptr [eax + 0x20], ecx
        mov eax, dword ptr [ebp]
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0xc8], edx
    L_494f2a:
        push esi
        call dword ptr [feature_unit_create_495500]
        push esi
        call dword ptr [feature_component_create_495660]
        mov al, byte ptr [esi + 0x10]
        add esp, 0x8
        test al, 0x8
        jz L_494fc6
        call dword ptr [send_122_49ab00]
        mov edi, eax
        mov eax, dword ptr [esi]
        add eax, 0x20
        push 0x0
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x14], ecx
        lea ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x1c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20], eax
        fld dword ptr [esp + 0x20]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x20]
        call dword ptr [dispatch_a13_4918e0]
        mov ecx, 0xff000000
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x1c]
        add esp, 0x8
        mov dword ptr [edx + 0x10], ecx
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [eax + 0xc], ecx
        mov ecx, dword ptr [esi + 0x1c]
        mov dword ptr [ecx + 0x14], 0xff00ff00
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [edx + 0x18], 0xffff0000
        mov eax, dword ptr [esi]
        mov edx, dword ptr [edi + 0xa0]
        mov eax, dword ptr [eax + 0x1c]
        lea ecx, dword ptr [eax + eax*4]
        shl ecx, 0x3
        sub ecx, eax
        mov eax, dword ptr [edx + ecx*4 + 0x44]
        mov dword ptr [esi + 0x20], eax
    L_494fc6:
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x24], 0x41200000
        push ecx
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        jmp L_4954ab
    L_494fe9:
        mov esi, dword ptr [esi + 0x60]
    L_494fec:
        test esi, esi
        jz L_4954ab
        mov edx, dword ptr [esp + 0x24]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x3c]
        mov eax, esp
        push edx
        push ebp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ebx
        mov dword ptr [eax + 0x8], ecx
        call esi
        add esp, 0x14
        jmp L_4954ab
    L_495015:
        cmp edi, 0x118
        jnz L_4954ab
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_49502b:
        mov eax, dword ptr [esi]
        push eax
        add eax, 0x20
        push eax
        call dword ptr [grid_visit_cells_collect_495810]
        add esp, 0x8
        test eax, eax
        jz L_495055
        mov eax, dword ptr [esi + 0x1c]
        test eax, eax
        jz L_495055
        mov ecx, dword ptr [eax + 0x40]
        and ecx, 0xfffffffe
        mov dword ptr [eax + 0x40], ecx
        mov dword ptr [esi + 0x24], 0x0
    L_495055:
        mov eax, dword ptr [esi + 0x1c]
        test eax, eax
        jz L_4950b2
        test byte ptr [eax + 0x40], 0x1
        jnz L_4950b2
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x24]
        fst dword ptr [esi + 0x24]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x1
        jnz L_49508a
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x24], 0x41200000
        or dword ptr [eax + 0x40], 0x1
        jmp L_4950b2
    L_49508a:
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x84]
        call dword ptr [__ftol]
        mov dword ptr [esp + 0x10], eax
        push ecx
        fild dword ptr [esp + 0x14]
        mov ecx, dword ptr [esi + 0x1c]
        fdiv dword ptr [esi + 0x20]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [dispatch_a15_491930]
        add esp, 0x8
    L_4950b2:
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jz L_495117
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esi + 0x54]
        fst dword ptr [esi + 0x54]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4950f1
        push 0x0
        push 0x0
        push 0x1c17
        push ebp
        call dword ptr [input_dispatch]
        mov esi, dword ptr [esi + 0x58]
        add esp, 0x10
        jmp L_494fec
    L_4950f1:
        mov eax, 0x128
    L_4950f6:
        fld dword ptr [esi + eax*1 - 0xe4]
        fmul dword ptr [esi + 0x54]
        mov edx, dword ptr [esi + 0x4]
        add eax, 0x4
        cmp eax, 0x138
        fmul dword ptr ds:[0x55c370]
        fstp dword ptr [edx + eax*1 - 0x4]
        jl L_4950f6
    L_495117:
        mov esi, dword ptr [esi + 0x58]
        jmp L_494fec
    L_49511f:
        lea eax, dword ptr [edi - 0x215]
        cmp eax, 0x5
        ja L_4954ab
        cmp eax, 0
        je L_495135
        cmp eax, 1
        je L_4951dd
        cmp eax, 2
        je L_4954ab
        cmp eax, 3
        je L_4954ab
        cmp eax, 4
        je L_495155
        cmp eax, 5
        je L_49513d
        int 3  // Sprungtabelle 0x4954e0 (6 Einträge), eax vorher geprüft
    L_495135:
        mov esi, dword ptr [esi + 0x5c]
        jmp L_494fec
    L_49513d:
        mov eax, dword ptr [esi + 0x10]
        not al
        and eax, 0xff
        shr eax, 0x2
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_495155:
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4954ab
        test byte ptr [esi + 0x10], 0x20
        jz L_49517d
        mov dword ptr [esi + 0x40], 0x1
        jmp L_49518f
    L_49517d:
        push 0x0
        push 0x0
        push 0x1c17
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_49518f:
        mov eax, dword ptr [esi + 0x1c]
        test eax, eax
        jz L_4951a6
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], 0x0
    L_4951a6:
        mov esi, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + 0x10]
        push ecx
        push edx
        push 0x91b
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4954ab
    L_4951c8:
        mov esi, dword ptr [esi + 0x14]
        cmp esi, 0x1
        jz L_495286
        cmp esi, 0x2
        jz L_495286
    L_4951dd:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4951e7:
        cmp edi, 0x1c18
        ja L_49544a
        jz L_495438
        cmp edi, 0x250
        ja L_49529e
        jz L_495293
        mov eax, edi
        sub eax, 0x24d
        jz L_495227
        sub eax, 0x2
        jnz L_4954ab
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_495227:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_495233
        add eax, 0xc
        jmp L_49525c
    L_495233:
        mov eax, dword ptr [esi + 0xc]
        test eax, eax
        jz L_495257
        add eax, 0xc
        mov edx, eax
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, eax
        mov edi, dword ptr [edx]
        mov dword ptr [ecx], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        jmp L_495274
    L_495257:
        mov eax, dword ptr [esi]
        add eax, 0x20
    L_49525c:
        mov ecx, eax
        mov eax, dword ptr [esp + 0x2c]
        mov edx, eax
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
    L_495274:
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [edx + 0x1c]
        fld dword ptr [ecx*4 + 0x58e248]
        fadd dword ptr [eax + 0x8]
        fstp dword ptr [eax + 0x8]
    L_495286:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_495293:
        lea eax, dword ptr [esi + 0x18]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_49529e:
        cmp edi, 0x1c17
        jnz L_4954ab
        mov eax, dword ptr [esi]
        mov ecx, 0xffbfffff
        xor ebx, ebx
        mov edi, dword ptr [eax + 0x18]
        and edi, ecx
        mov dword ptr [eax + 0x18], edi
        mov dl, byte ptr [esi + 0x10]
        mov eax, 0x2
        test dl, al
        jz L_495390
        cmp dword ptr [esi + 0x14], ebx
        jnz L_495390
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x14], 0x1
        mov edx, dword ptr [eax + 0x18]
        and edx, ecx
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebx
        jz L_4952f3
        mov eax, dword ptr [eax + 0x8]
        or dword ptr [eax + 0x20], 0x4
    L_4952f3:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, ebx
        jz L_495301
        mov eax, dword ptr [eax + 0x8]
        or dword ptr [eax + 0x20], 0x4
    L_495301:
        mov eax, dword ptr [esi]
        mov dword ptr [esp + 0x10], esi
        mov edx, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [edx*4 + 0x5bb4c0]
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], ecx
        mov eax, dword ptr [eax + 0x1c]
        push edx
        mov edx, dword ptr [esi + 0x4]
        mov ecx, dword ptr [eax*4 + 0x5bb4c0]
        push 0x494cf0
        push ecx
        push ebx
        push edx
        call dword ptr [event_insert_type_field_5421a0]
        mov eax, dword ptr [esi]
        push ebx
        mov ecx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [esi + 0x4]
        mov edx, dword ptr [ecx*4 + 0x5bb4c0]
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi]
        push 0x3f800000
        push 0x9
        push ebx
        mov edx, dword ptr [ecx + 0x1c]
        mov ecx, dword ptr [esi + 0x4]
        push 0x53f5d0
        push -0x1
        mov eax, dword ptr [edx*4 + 0x5bb4c0]
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x4]
        add esp, 0x3c
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [eax + 0xc], ecx
        mov esi, dword ptr [esi + 0x4]
        mov eax, dword ptr [esi + 0xc]
        and ah, 0xfd
        mov dword ptr [esi + 0xc], eax
        jmp L_4954ab
    L_495390:
        cmp dword ptr [esi + 0x14], eax
        jz L_4954ab
        mov dword ptr [esi + 0x14], eax
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x18]
        and edx, ecx
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebx
        jz L_4953c5
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        or ecx, 0x4
        mov dword ptr [eax + 0x20], ecx
        mov edx, dword ptr [esi + 0x8]
        mov eax, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0xc8], ebx
    L_4953c5:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, ebx
        jz L_4953e4
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        and ecx, 0xfffffffb
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr [esi + 0xc]
        mov edx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0xc8], ebx
    L_4953e4:
        mov eax, dword ptr [esi + 0x1c]
        cmp eax, ebx
        jz L_4953f7
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], ebx
    L_4953f7:
        call dword ptr [send_122_49ab00]
        mov ebp, eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebx
        jz L_4954ab
    L_495414:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov ecx, dword ptr [esi]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebx
        jnz L_495414
        jmp L_4954ab
    L_495438:
        mov ecx, dword ptr [esi + 0x64]
        xor eax, eax
        test ecx, ecx
        setnz al
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_49544a:
        mov eax, edi
        sub eax, 0x1c19
        jz L_495493
        dec eax
        jz L_495464
        dec eax
        jnz L_4954ab
        lea eax, dword ptr [esi + 0x28]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_495464:
        mov esi, dword ptr [esi + 0x64]
        test esi, esi
        jz L_4954ab
        cmp dword ptr [esp + 0x30], 0x1
        jnz L_495484
        push 0x3f800000
        push 0x0
        push esi
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        jmp L_4954ab
    L_495484:
        push 0x0
        push 0x0
        push esi
        call dword ptr [spw_set_slot_speed]
        add esp, 0xc
        jmp L_4954ab
    L_495493:
        mov esi, dword ptr [esi + 0x1c]
        test esi, esi
        jz L_4954ab
        mov eax, dword ptr [esi + 0x40]
        cmp ebx, 0x1
        jnz L_4954a6
        and al, 0xfe
        jmp L_4954a8
    L_4954a6:
        or al, 0x1
    L_4954a8:
        mov dword ptr [esi + 0x40], eax
    L_4954ab:
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x30]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x30]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x494d30, entry_eb_message_494d30, "83 ec 0c 53 8b 5c 24 20");

// Nachrichtenfunktion des Tabelleneintrags 0xd6 (eingetragen in text_49.cpp, table_entry_set_d6_495e40), nur als
// Direktwert erreichbar. Ruft u. a. fill_bytes_backward_5455a0, list_init, sub_402450, table_560990_entry; Texte
// "hud/uniticon.b2d"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4966e0
__declspec(naked) int __cdecl entry_d6_message_4966e0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x2c]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x34]
        cmp eax, 0xd13
        ja L_496b06
        jz L_496afd
        dec eax
        cmp eax, 0xf
        ja L_496b77
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_496bc0]
        cmp ecx, 0
        je L_49671f
        cmp ecx, 1
        je L_4968d4
        cmp ecx, 2
        je L_496926
        cmp ecx, 3
        je L_496a5d
        cmp ecx, 4
        je L_496b77
        int 3  // Sprungtabelle 0x496bac (5 Einträge), ecx vorher geprüft
    L_49671f:
        xor ebp, ebp
        push 0x90
        push ebp
        push esi
        call dword ptr [fill_bytes_backward_5455a0]
        lea edx, dword ptr [esi + 0x6c]
        mov dword ptr [esi + 0x60], ebp
        push edx
        mov dword ptr [esi + 0x68], ebp
        call dword ptr [list_init]
        add esp, 0x10
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push ebp
        push ebp
        push ebp
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push ebp
        lea eax, dword ptr [esp + 0x24]
        push ebp
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        push 0x41200000
        push 0x4
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0x10]
        add esp, 0x4
        push edx
        call dword ptr [view_node_create_535ce0]
        push 0x6
        push 0x56b528
        push 0x56b4e0
        push eax
        push edi
        push 0x56b5ac
        mov dword ptr [esi], eax
        call dword ptr [names_lists_create_403610]
        mov edi, eax
        add esp, 0x40
        mov dword ptr [esi + 0x4], edi
        mov eax, dword ptr [edi + 0xc]
        mov eax, dword ptr [eax]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [edi + 0xc]
        mov eax, dword ptr [ecx + 0x8]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0xc], eax
        mov edx, dword ptr [edi + 0xc]
        mov eax, dword ptr [edx + 0x10]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0x10], eax
        mov eax, dword ptr [edi + 0xc]
        mov eax, dword ptr [eax + 0xc]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0x14], eax
        mov ecx, dword ptr [edi + 0xc]
        mov eax, dword ptr [ecx + 0x14]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [esi + 0x5c], eax
        mov edx, dword ptr [edi + 0xc]
        add esp, 0x14
        xor edi, edi
        mov ebx, dword ptr [edx + 0x4]
        lea ebp, dword ptr [esi + 0x18]
    L_496865:
        push edi
        push ebx
        call dword ptr [find_next_by_key_405590]
        add esp, 0x8
        mov dword ptr [ebp], eax
        inc edi
        add ebp, 0x4
        cmp edi, 0x11
        jc L_496865
        call dword ptr [send_11b_49adc0]
        test eax, eax
        jz L_49688f
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x8c], eax
        jmp L_496899
    L_49688f:
        mov dword ptr [esi + 0x8c], 0x0
    L_496899:
        mov edi, dword ptr [esp + 0x2c]
        push 0x1
        push 0x0
        push 0x0
        push edi
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push eax
        mov dword ptr [esi + 0x74], eax
        call dword ptr [chain_491e60]
        push 0x1
        push 0x0
        push 0x1
        push edi
        mov dword ptr ds:[0x5b4418], eax
        call dword ptr [timer_add_537610]
        add esp, 0x28
        mov dword ptr [esi + 0x64], eax
        jmp L_496b77
    L_4968d4:
        mov ecx, dword ptr [esi + 0x74]
        push ecx
        call dword ptr [node_release_492030]
        add esp, 0x4
        call dword ptr [list_free_all_5b7ed8_496e50]
        mov eax, dword ptr [esi + 0x64]
        test eax, eax
        jz L_4968fc
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x64], 0x0
    L_4968fc:
        mov edx, dword ptr [esi + 0x4]
        push edx
        call dword ptr [names_lists_free_403730]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, eax
        jz L_496b77
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi], 0x0
        jmp L_496b77
    L_496926:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ebp, eax
        call dword ptr [frame_seconds_get]
        fstp dword ptr [esp + 0x10]
        push esi
        call dword ptr [slot_has_type_78_79_496f30]
        add esp, 0x4
        test eax, eax
        mov eax, dword ptr [esi + 0x60]
        jz L_49694a
        and al, 0xfb
        jmp L_49694c
    L_49694a:
        or al, 0x4
    L_49694c:
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x88]
        mov dword ptr [esi + 0x60], eax
        fst dword ptr [esi + 0x88]
        fcomp dword ptr ds:[0x55c418]
        fnstsw ax
        test ah, 0x41
        jnz L_496986
        mov eax, dword ptr [esi + 0x60]
        test al, 0x10
        jz L_496977
        and al, 0xef
        jmp L_496979
    L_496977:
        or al, 0x10
    L_496979:
        mov dword ptr [esi + 0x60], eax
        mov dword ptr [esi + 0x88], 0x0
    L_496986:
        test ebp, ebp
        jz L_496b77
        lea ebx, dword ptr [esi + 0x6c]
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_496b77
    L_4969a4:
        fld dword ptr [edi + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_496a15
        fld dword ptr [edi + 0x10]
        fsub dword ptr [esp + 0x10]
        fstp dword ptr [edi + 0x10]
        test byte ptr [esi + 0x60], 0x4
        jz L_4969cb
        mov dword ptr [edi + 0x10], 0xbf800000
    L_4969cb:
        fld dword ptr [edi + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_496a15
        mov eax, dword ptr [edi + 0x8]
        mov dword ptr [edi + 0x10], 0xbf800000
        push eax
        push ebp
        call dword ptr [slot_by_field40_164_4b03a0]
        add esp, 0x8
        test eax, eax
        jz L_496a15
        mov edx, dword ptr [eax + 0x44]
        push 0x0
        or edx, 0x20
        mov dword ptr [eax + 0x44], edx
        mov ecx, dword ptr [edi + 0x8]
        push ecx
        push 0x720
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_496a15:
        fld dword ptr [edi + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_496a44
        fld dword ptr [edi + 0x14]
        fsub dword ptr [esp + 0x10]
        fst dword ptr [edi + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_496a44
        mov eax, dword ptr [edi + 0xc]
        and al, 0xf7
        mov dword ptr [edi + 0xc], eax
    L_496a44:
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_4969a4
        jmp L_496b77
    L_496a5d:
        call dword ptr [global_5b7e94_get]
        mov edx, dword ptr ds:[0x5b4418]
        push 0x5b3c18
        mov ebp, eax
        call dword ptr [edx + 0x8c]
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x14]
        xor edi, edi
        mov dword ptr [esi + 0x84], eax
        mov dword ptr [esi + 0x78], edi
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x10]
        lea ebx, dword ptr [esi + 0x6c]
        push ebx
        mov dword ptr [esi + 0x80], ecx
        mov dword ptr [esi + 0x7c], edi
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jz L_496b77
    L_496aaf:
        mov edx, dword ptr [edi + 0x8]
        push edx
        call dword ptr [status_code_by_key_496be0]
        add esp, 0x4
        cmp eax, 0xe
        jl L_496ac5
        cmp eax, 0x10
        jle L_496acc
    L_496ac5:
        mov dword ptr [edi + 0x10], 0xbf800000
    L_496acc:
        test byte ptr [esi + 0x60], 0x1
        jnz L_496aeb
        mov ecx, dword ptr [edi + 0xc]
        test cl, 0x1
        jz L_496adf
        test cl, 0x8
        jz L_496aeb
    L_496adf:
        push eax
        push edi
        push esi
        push ebp
        call dword ptr [object_overlay_draw_495ea0]
        add esp, 0x10
    L_496aeb:
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_496aaf
        jmp L_496b77
    L_496afd:
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0x68], eax
        jmp L_496b77
    L_496b06:
        add eax, 0xfffff2ec
        cmp eax, 0x3
        ja L_496b77
        cmp eax, 0
        je L_496b17
        cmp eax, 1
        je L_496b2a
        cmp eax, 2
        je L_496b3d
        cmp eax, 3
        je L_496b63
        int 3  // Sprungtabelle 0x496bd0 (4 Einträge), eax vorher geprüft
    L_496b17:
        mov eax, dword ptr [esp + 0x38]
        test eax, eax
        mov eax, dword ptr [esi + 0x60]
        jz L_496b26
        and al, 0xfe
        jmp L_496b74
    L_496b26:
        or al, 0x1
        jmp L_496b74
    L_496b2a:
        mov eax, dword ptr [esp + 0x38]
        test eax, eax
        mov eax, dword ptr [esi + 0x60]
        jz L_496b39
        and al, 0xfd
        jmp L_496b74
    L_496b39:
        or al, 0x2
        jmp L_496b74
    L_496b3d:
        mov eax, dword ptr [esp + 0x3c]
        test eax, eax
        jz L_496b50
        mov eax, dword ptr [esi + 0x60]
        test al, 0x20
        jz L_496b5f
        and al, 0xdf
        jmp L_496b74
    L_496b50:
        mov eax, dword ptr [esp + 0x38]
        test eax, eax
        mov eax, dword ptr [esi + 0x60]
        jz L_496b5f
        and al, 0xdf
        jmp L_496b74
    L_496b5f:
        or al, 0x20
        jmp L_496b74
    L_496b63:
        mov eax, dword ptr [esp + 0x38]
        test eax, eax
        mov eax, dword ptr [esi + 0x60]
        jnz L_496b72
        or al, 0x40
        jmp L_496b74
    L_496b72:
        and al, 0xbf
    L_496b74:
        mov dword ptr [esi + 0x60], eax
    L_496b77:
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x48]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x3c]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x3c]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x4966e0, entry_d6_message_4966e0, "83 ec 18 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x89 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. input_dispatch, global_5b7e88_get, timer_expire_4922e0, global_5d2220_get; Texte
// "Unable_to_load_Weapon_Damage", "Human"; 4 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x497f50
__declspec(naked) int __cdecl entry_89_message_497f50(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x93c
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x950]
        mov esi, dword ptr [esp + 0x960]
        mov ebp, dword ptr [esp + 0x95c]
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x958]
        cmp eax, 0x126
        ja L_498f28
        cmp eax, 0x126
        jz L_498ecc
        cmp eax, 0x11b
        ja L_498b27
        jz L_498aef
        cmp eax, 0x2b
        ja L_4988eb
        jz L_49888d
        dec eax
        cmp eax, 0x29
        ja L_499154
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_499910]
        cmp ecx, 0
        je L_4981cf
        cmp ecx, 1
        je L_49871c
        cmp ecx, 2
        je L_498029
        cmp ecx, 3
        je L_498039
        cmp ecx, 4
        je L_497fcb
        cmp ecx, 5
        je L_499154
        int 3  // Sprungtabelle 0x4998f8 (6 Einträge), ecx vorher geprüft
    L_497fcb:
        mov eax, dword ptr [esp + 0x960]
        test eax, eax
        jz L_4997ac
        mov eax, dword ptr [eax + 0x8]
        test eax, eax
        jz L_4997ac
        mov eax, dword ptr [eax + 0x14]
        test eax, eax
        jz L_4997ac
        push 0x0
        push 0x0
        push 0x118
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esp + 0x96c]
        add esp, 0x10
        push eax
        push edx
        push 0x913
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498029:
        push ebp
        push edi
        push ebx
        call dword ptr [timer_expire_4922e0]
        add esp, 0xc
        jmp L_499154
    L_498039:
        xor eax, eax
        mov dword ptr [esp + 0x10], eax
        mov dword ptr ds:[0x5b4630], eax
        call dword ptr [global_5d2220_get]
        test eax, eax
        jnz L_4981c0
        xor edi, edi
        lea eax, dword ptr [ebx + 0xc]
        mov dword ptr ds:[0x5b1ef0], edi
        push eax
        mov dword ptr [ebx + 0x38], edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        cmp esi, edi
        jz L_4980b0
    L_49806e:
        lea edi, dword ptr [esi + 0xc]
        push edi
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_49809d
    L_49807e:
        xor ecx, ecx
        push eax
        push edi
        mov dword ptr [eax + 0x40], ecx
        mov dword ptr [eax + 0xf0], ecx
        mov dword ptr [eax + 0xf4], ecx
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_49807e
    L_49809d:
        lea eax, dword ptr [ebx + 0xc]
        push esi
        push eax
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_49806e
    L_4980b0:
        lea esi, dword ptr [ebx + 0xc]
        push esi
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_498157
    L_4980c6:
        mov eax, dword ptr [edi + 0x18]
        mov dword ptr ds:[0x5b4638], eax
        lea eax, dword ptr [edi + 0xc]
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_498140
    L_4980e0:
        test dword ptr [esi + 0x18], 0x200000
        jz L_49812d
        mov ecx, dword ptr [ebx + 0x40]
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], ecx
        mov eax, dword ptr [ebx + 0x38]
        mov ecx, dword ptr [ebx + 0x34]
        push edx
        lea edx, dword ptr [ecx + eax*4]
        push edx
        push esi
        push ebx
        call dword ptr [grid_visit_cells_497a60]
        mov eax, dword ptr [esp + 0x3c]
        add esp, 0x10
        test eax, eax
        jz L_49812a
        mov dword ptr [esi + 0xf4], eax
        mov eax, dword ptr [ebx + 0x38]
        mov ecx, dword ptr [ebx + 0x34]
        lea edx, dword ptr [ecx + eax*4]
        mov dword ptr [esi + 0xf0], edx
        mov eax, dword ptr [esp + 0x2c]
    L_49812a:
        add dword ptr [ebx + 0x38], eax
    L_49812d:
        lea eax, dword ptr [edi + 0xc]
        push esi
        push eax
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_4980e0
    L_498140:
        lea esi, dword ptr [ebx + 0xc]
        push edi
        push esi
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_4980c6
    L_498157:
        push esi
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4981c0
    L_498166:
        lea eax, dword ptr [edi + 0xc]
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4981ad
    L_498178:
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_49819a
        test dword ptr [esi + 0x18], 0x20000
        jz L_49818f
        inc dword ptr [esp + 0x10]
    L_49818f:
        push ebx
        push edi
        push esi
        call dword ptr [object_message_tree_497d00]
        add esp, 0xc
    L_49819a:
        lea eax, dword ptr [edi + 0xc]
        push esi
        push eax
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498178
    L_4981ad:
        lea eax, dword ptr [ebx + 0xc]
        push edi
        push eax
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_498166
    L_4981c0:
        mov dword ptr ds:[0x5b4630], 0x0
        jmp L_499154
    L_4981cf:
        mov eax, dword ptr [ebp + 0x10]
        xor edi, edi
        mov dword ptr [ebx], eax
        mov dword ptr [ebx + 0x80], edi
        mov ecx, dword ptr ds:[0x869d3c]
        lea edx, dword ptr [esp + 0x128]
        push ecx
        push edx
        call dword ptr [heap_stats_532750]
        lea eax, dword ptr [ebx + 0xc]
        mov dword ptr ds:[0x5b4624], 0x1
        push eax
        call dword ptr [list_init]
        mov eax, dword ptr [ebp + 0xc]
        add esp, 0xc
        cmp eax, edi
        jbe L_49825c
    L_49820d:
        mov eax, dword ptr [ebp + 0x10]
        push 0x40
        push eax
        call dword ptr [heap_alloc_zero]
        mov esi, eax
        mov edx, 0x1
        mov ecx, edi
        xor eax, eax
        shl edx, cl
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [esi + 0x14], eax
        push 0x20
        lea eax, dword ptr [esi + 0x20]
        push 0x5b188c
        push eax
        mov dword ptr [esi + 0x8], edx
        call dword ptr [strncpy_crt]
        lea ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [list_init]
        lea eax, dword ptr [ebx + 0xc]
        push esi
        push eax
        call dword ptr [list_push_back]
        mov eax, dword ptr [ebp + 0xc]
        add esp, 0x20
        inc edi
        cmp edi, eax
        jc L_49820d
    L_49825c:
        mov edx, dword ptr [ebp + 0x10]
        push 0x8268
        push edx
        call dword ptr [heap_alloc_zero]
        mov dword ptr [ebx + 0xa0], eax
        lea eax, dword ptr [ebx + 0x4]
        push eax
        call dword ptr [list_init]
        lea eax, dword ptr [ebx + 0x1c]
        push eax
        call dword ptr [list_init]
        lea eax, dword ptr [ebx + 0x14]
        push eax
        call dword ptr [list_init]
        lea edi, dword ptr [ebx + 0x24]
        push edi
        call dword ptr [list_init]
        mov eax, dword ptr ds:[0x869d3c]
        lea ecx, dword ptr [esp + 0x11c]
        push eax
        push ecx
        call dword ptr [heap_stats_532750]
        mov esi, 0x1
        mov dword ptr ds:[0x5b4628], esi
        mov eax, dword ptr [ebp]
        lea edx, dword ptr [eax + eax*2]
        shl edx, 0x5
        sub edx, eax
        mov eax, dword ptr [ebp + 0x10]
        shl edx, 0x2
        push edx
        push eax
        call dword ptr [heap_alloc_zero]
        mov dword ptr [ebx + 0xa4], eax
        mov ecx, dword ptr ds:[0x869d3c]
        lea edx, dword ptr [esp + 0x108]
        push ecx
        push edx
        call dword ptr [heap_stats_532750]
        mov dword ptr ds:[0x5b462c], esi
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [ebp + 0x10]
        lea eax, dword ptr [eax + eax*2]
        shl eax, 0x2
        push eax
        push ecx
        call dword ptr [heap_alloc_zero]
        mov dword ptr [ebx + 0xa8], eax
        mov eax, dword ptr [ebp + 0x4]
        lea eax, dword ptr [eax + eax*2]
        lea edx, dword ptr [eax + eax*4]
        mov eax, dword ptr [ebp + 0x10]
        shl edx, 0x3
        push edx
        push eax
        call dword ptr [heap_alloc_zero]
        mov dword ptr [ebx + 0xac], eax
        mov dword ptr [ebx + 0x8c], 0xd6
        mov ecx, dword ptr [ebp]
        add esp, 0x40
        mov dword ptr [ebx + 0x90], ecx
        mov edx, dword ptr [ebp + 0x8]
        mov dword ptr [ebx + 0x94], edx
        mov eax, dword ptr [ebp + 0x4]
        mov dword ptr [ebx + 0x98], eax
        mov eax, dword ptr [ebp]
        xor edx, edx
        lea ecx, dword ptr [eax + eax*2]
        shl ecx, 0x1
        mov dword ptr [ebx + 0x9c], ecx
        mov eax, dword ptr [ebp]
        lea eax, dword ptr [eax + eax*4]
        lea eax, dword ptr [eax + eax*4]
        shl eax, 0x2
        mov dword ptr [ebx + 0x3c], eax
        div dword ptr [ebp]
        mov edx, dword ptr [ebx + 0x3c]
        shl edx, 0x2
        push edx
        mov dword ptr [ebx + 0x40], eax
        mov eax, dword ptr [ebp + 0x10]
        push eax
        call dword ptr [heap_alloc]
        mov dword ptr [ebx + 0x34], eax
        mov eax, dword ptr [ebx + 0x9c]
        mov edx, dword ptr [ebp + 0x10]
        lea ecx, dword ptr [eax*8]
        sub ecx, eax
        shl ecx, 0x3
        push ecx
        push edx
        call dword ptr [heap_alloc]
        mov dword ptr [ebx + 0xb0], eax
        xor eax, eax
        mov dword ptr [ebx + 0x38], eax
        mov dword ptr [ebx + 0x234], eax
        lea eax, dword ptr [ebx + 0x2c]
        push eax
        call dword ptr [list_init]
        lea esi, dword ptr [ebx + 0x48]
        push 0x38
        push 0x0
        push esi
        call dword ptr [fill_bytes_backward_5455a0]
        push esi
        mov dword ptr [ebx + 0x50], 0x0
        call dword ptr [list_init]
        lea ecx, dword ptr [ebx + 0x238]
        push ecx
        call dword ptr [list_init]
        lea edx, dword ptr [ebx + 0x268]
        push edx
        call dword ptr [list_init]
        mov eax, dword ptr [ebx + 0xa4]
        add esp, 0x2c
        test eax, eax
        jz L_498512
        mov ecx, dword ptr [ebx + 0xa8]
        test ecx, ecx
        jz L_498505
        mov ecx, dword ptr [ebx + 0xac]
        test ecx, ecx
        jz L_498505
        mov ecx, dword ptr [ebx + 0xa0]
        test ecx, ecx
        jz L_498505
        mov ecx, dword ptr [ebx + 0x34]
        test ecx, ecx
        jz L_498505
        mov ecx, dword ptr [ebx + 0xb0]
        test ecx, ecx
        jz L_498505
        mov eax, dword ptr [ebp]
        xor esi, esi
        lea eax, dword ptr [eax + eax*2]
        shl eax, 0x1
        jz L_498479
        mov dword ptr [esp + 0x14], esi
    L_49844b:
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [ebx + 0xb0]
        add ecx, edx
        push ecx
        push edi
        call dword ptr [list_push_front]
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [ebp]
        add edx, 0x38
        add esp, 0x8
        mov dword ptr [esp + 0x14], edx
        lea edx, dword ptr [eax + eax*2]
        inc esi
        shl edx, 0x1
        cmp esi, edx
        jc L_49844b
    L_498479:
        mov eax, dword ptr [ebp]
        xor esi, esi
        test eax, eax
        jbe L_4984a9
        xor edi, edi
    L_498484:
        mov ecx, dword ptr [ebx + 0xa4]
        mov eax, edi
        add eax, ecx
        push eax
        lea eax, dword ptr [ebx + 0x4]
        push eax
        call dword ptr [list_push_front]
        mov eax, dword ptr [ebp]
        add esp, 0x8
        inc esi
        add edi, 0x17c
        cmp esi, eax
        jc L_498484
    L_4984a9:
        mov eax, dword ptr [ebp + 0x4]
        xor esi, esi
        test eax, eax
        jbe L_4984d6
        xor edi, edi
    L_4984b4:
        mov eax, dword ptr [ebx + 0xac]
        mov ecx, edi
        add ecx, eax
        lea eax, dword ptr [ebx + 0x1c]
        push ecx
        push eax
        call dword ptr [list_push_front]
        mov eax, dword ptr [ebp + 0x4]
        add esp, 0x8
        inc esi
        add edi, 0x78
        cmp esi, eax
        jc L_4984b4
    L_4984d6:
        mov eax, dword ptr [ebp + 0x8]
        xor esi, esi
        test eax, eax
        jbe L_498548
        xor edi, edi
    L_4984e1:
        mov ecx, dword ptr [ebx + 0xa8]
        mov edx, edi
        add edx, ecx
        lea eax, dword ptr [ebx + 0x14]
        push edx
        push eax
        call dword ptr [list_push_front]
        mov eax, dword ptr [ebp + 0x8]
        add esp, 0x8
        inc esi
        add edi, 0xc
        cmp esi, eax
        jc L_4984e1
        jmp L_498548
    L_498505:
        test eax, eax
        jz L_498512
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
    L_498512:
        mov eax, dword ptr [ebx + 0xa8]
        test eax, eax
        jz L_498525
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
    L_498525:
        mov eax, dword ptr [ebx + 0xac]
        test eax, eax
        jz L_498538
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
    L_498538:
        mov eax, dword ptr [ebx + 0x34]
        test eax, eax
        jz L_498548
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
    L_498548:
        push ebx
        call dword ptr [unit_db_attr_load_495990]
        add esp, 0x4
        call dword ptr [weapon_mods_load_495d00]
        test eax, eax
        jnz L_498567
        push 0x56b898
        call dword ptr [bt_fatal]
        add esp, 0x4
    L_498567:
        push ebx
        call dword ptr [lists_init_all_49b150]
        mov esi, dword ptr [esp + 0x954]
        push 0x1
        push 0x0
        push 0x1
        push esi
        call dword ptr [timer_add_537610]
        lea edi, dword ptr [ebx + 0xc]
        mov dword ptr [ebx + 0x44], eax
        push edi
        call dword ptr [list_first]
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [eax + 0x1c], 0x1
        mov dword ptr [eax + 0x14], ecx
        push 0x20
        not ecx
        mov dword ptr [eax + 0x18], ecx
        add eax, 0x20
        push 0x56b890
        push eax
        call dword ptr [strncpy_crt]
        push edi
        call dword ptr [list_last]
        mov ecx, dword ptr [eax + 0x8]
        xor edi, edi
        mov dword ptr [eax + 0x14], ecx
        mov dword ptr ds:[0x5cee20], ecx
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [eax + 0x1c], edi
        not ecx
        mov dword ptr [eax + 0x18], ecx
        push 0x20
        add eax, 0x20
        push 0x56107c
        push eax
        call dword ptr [strncpy_crt]
        push edi
        push 0x56b880
        push 0x12d
        push esi
        call dword ptr [input_dispatch]
        add esp, 0x44
        lea edx, dword ptr [ebx + 0x240]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56b864
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [ebx + 0x244]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56b848
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [ebx + 0x248]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56b828
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [ebx + 0x24c]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56b808
        call dword ptr [file_load_dispatch_wrapper_545d20]
        lea eax, dword ptr [ebx + 0x250]
        push eax
        call dword ptr [list_init]
        add esp, 0x14
        mov dword ptr [ebx + 0x258], edi
        push esi
        call dword ptr [global_5b7f20_get]
        push eax
        call dword ptr [list_add_and_dispatch_28_4a0aa0]
        lea ecx, dword ptr [esp + 0x44]
        lea edx, dword ptr [esp + 0x24]
        push ecx
        push edx
        call dword ptr [camera_points_4f02a0]
        mov eax, dword ptr [ebx + 0x90]
        lea ecx, dword ptr [esp + 0x40]
        shl eax, 0x2
        push eax
        lea edx, dword ptr [esp + 0x50]
        push ecx
        mov ecx, dword ptr [ebx]
        lea eax, dword ptr [esp + 0x34]
        push edx
        push eax
        push ecx
        mov dword ptr [esp + 0x54], 0x41200000
        mov dword ptr [esp + 0x5c], 0x41200000
        mov dword ptr [esp + 0x58], 0x41200000
        call dword ptr [grid_new_4a69d0]
        mov edi, dword ptr [esp + 0x984]
        mov dword ptr [ebx + 0x25c], eax
        push edi
        push ebp
        push 0x0
        push esi
        push 0x7f
        call dword ptr [table_instance_new_5379f0]
        push edi
        xor edi, edi
        push ebp
        push edi
        push esi
        push 0x85
        mov dword ptr [ebx + 0x260], eax
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x4c
        mov dword ptr [ebx + 0x264], eax
        mov dword ptr [ebx + 0x84], edi
        mov dword ptr [ebx + 0x88], edi
        jmp L_499154
    L_49871c:
        mov eax, dword ptr [ebx + 0x260]
        xor esi, esi
        cmp eax, esi
        jz L_49873b
        push esi
        push esi
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [ebx + 0x260], esi
    L_49873b:
        mov eax, dword ptr [ebx + 0x264]
        cmp eax, esi
        jz L_498758
        push esi
        push esi
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [ebx + 0x264], esi
    L_498758:
        mov edx, dword ptr [ebx + 0x25c]
        push edx
        call dword ptr [chain_destroy_4a6ba0]
        push ebx
        call dword ptr [lists_free_all_3x16_49b220]
        mov eax, dword ptr [ebx + 0x44]
        push eax
        call dword ptr [timer_delete]
        lea ecx, dword ptr [ebx + 0x2c]
        push ecx
        call dword ptr [list_free_all]
        push edi
        push ebx
        call dword ptr [list_free_objects_at_250_492dd0]
        add esp, 0x18
        push edi
        call dword ptr [global_5b7f20_get]
        push eax
        call dword ptr [listener_remove_dispatch_29_4a0ae0]
        push ebx
        call dword ptr [unit_lists_clear_495890]
        mov edx, dword ptr [ebx + 0xa4]
        push edx
        call dword ptr [heap_free]
        mov eax, dword ptr [ebx + 0xa8]
        push eax
        call dword ptr [heap_free]
        mov ecx, dword ptr [ebx + 0xac]
        push ecx
        call dword ptr [heap_free]
        mov edx, dword ptr [ebx + 0xb0]
        push edx
        call dword ptr [heap_free]
        lea eax, dword ptr [ebx + 0x4]
        push eax
        call dword ptr [list_init]
        lea ecx, dword ptr [ebx + 0x1c]
        push ecx
        call dword ptr [list_init]
        lea edx, dword ptr [ebx + 0x14]
        push edx
        call dword ptr [list_init]
        lea eax, dword ptr [ebx + 0x24]
        push eax
        call dword ptr [list_init]
        lea ecx, dword ptr [ebx + 0xc]
        push ecx
        call dword ptr [list_free_all]
        lea esi, dword ptr [ebx + 0x238]
        push esi
        call dword ptr [list_is_empty]
        add esp, 0x34
        test eax, eax
        jnz L_49882c
    L_498808:
        push esi
        call dword ptr [list_first]
        mov edi, eax
        mov edx, dword ptr [edi + 0x48]
        push edx
        call dword ptr [heap_free]
        push edi
        call dword ptr [list_delete]
        push esi
        call dword ptr [list_is_empty]
        add esp, 0x10
        test eax, eax
        jz L_498808
    L_49882c:
        lea edi, dword ptr [ebx + 0x268]
        push edi
        call dword ptr [list_is_empty]
        add esp, 0x4
        test eax, eax
        jnz L_498863
    L_49883f:
        push edi
        call dword ptr [list_first]
        mov esi, eax
        mov eax, dword ptr [esi + 0x10]
        push eax
        call dword ptr [heap_free]
        push esi
        call dword ptr [list_delete]
        push edi
        call dword ptr [list_is_empty]
        add esp, 0x10
        test eax, eax
        jz L_49883f
    L_498863:
        mov ecx, dword ptr [ebx + 0x34]
        push ecx
        call dword ptr [heap_free]
        mov edx, dword ptr [ebx + 0xa0]
        push edx
        call dword ptr [heap_free]
        mov eax, dword ptr [esp + 0x958]
        push eax
        call dword ptr [object_cleanup_by_key_538120]
        add esp, 0xc
        jmp L_499154
    L_49888d:
        mov eax, dword ptr [esp + 0x960]
        test eax, eax
        jz L_4997ac
        mov eax, dword ptr [eax + 0x8]
        test eax, eax
        jz L_4997ac
        mov eax, dword ptr [eax + 0x14]
        test eax, eax
        jz L_4997ac
        push 0x0
        push 0x0
        push 0x118
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0x96c]
        add esp, 0x10
        push eax
        push ecx
        push 0x914
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_4988eb:
        add eax, 0xfffffeed
        cmp eax, 0x7
        ja L_499154
        cmp eax, 0
        je L_49896d
        cmp eax, 1
        je L_498ae1
        cmp eax, 2
        je L_498a93
        cmp eax, 3
        je L_499154
        cmp eax, 4
        je L_499154
        cmp eax, 5
        je L_499154
        cmp eax, 6
        je L_499154
        cmp eax, 7
        je L_498900
        int 3  // Sprungtabelle 0x49993c (8 Einträge), eax vorher geprüft
    L_498900:
        add ebx, 0xc
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_498960
        mov ebp, dword ptr [esp + 0x95c]
    L_498919:
        mov eax, dword ptr [esp + 0x960]
        test eax, eax
        jz L_498929
        cmp dword ptr [esi + 0x8], eax
        jnz L_498950
    L_498929:
        lea edi, dword ptr [esi + 0xc]
        push edi
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_498950
    L_498939:
        cmp dword ptr [eax + 0x10], ebp
        jz L_499187
        push eax
        push edi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_498939
    L_498950:
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498919
    L_498960:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_49896d:
        mov esi, dword ptr [esp + 0x95c]
        mov eax, dword ptr [esi + 0x20]
        test eax, eax
        jnz L_4989ae
        mov ecx, dword ptr [esi + 0x4]
        sub esp, 0xc
        mov edx, esp
        mov eax, 0x123
        push 0x0
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        test eax, eax
        jz L_4989ae
        add eax, 0xc
        mov dword ptr [esi + 0x20], eax
    L_4989ae:
        mov ecx, dword ptr [esp + 0x960]
        push ecx
        push esi
        push ebx
        push edi
        call dword ptr [uniman_create_unit_497420]
        mov esi, eax
        add esp, 0x10
        test esi, esi
        jz L_498a86
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [esi + 0x1c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea edi, dword ptr [eax + edx*4]
        mov eax, dword ptr [eax + edx*4 + 0x94]
        test eax, 0x10000
        jz L_498a86
        test al, 0x14
        jnz L_498a04
        lea eax, dword ptr [esp + 0x48]
        push edi
        push eax
        call dword ptr [copy_fields_38_to_block_4b1430]
        add esp, 0x8
        jmp L_498a67
    L_498a04:
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [edi + 0x94]
        not ecx
        and ecx, 0x2
        or cl, 0xf4
        shr ecx, 0x1
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea eax, dword ptr [eax + edx*4]
        push eax
        lea eax, dword ptr [esp + 0x4c]
        push eax
        call dword ptr [copy_fields_38_to_block_4b1430]
        lea ecx, dword ptr [esp + 0x6c]
        push edi
        push ecx
        call dword ptr [copy_fields_38_to_block_4b1430]
        lea edx, dword ptr [esp + 0x74]
        lea eax, dword ptr [esp + 0x58]
        push edx
        lea ecx, dword ptr [esp + 0x5c]
        push eax
        push ecx
        call dword ptr [floats7_add_4b13e0]
        mov edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [unit_type_entry]
        mov eax, dword ptr [eax]
        push eax
        push 0x56a844
        call dword ptr [bt_log]
        add esp, 0x28
    L_498a67:
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_498a86
        lea ecx, dword ptr [esp + 0x48]
        push 0x0
        push ecx
        push 0x233
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_498a86:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498a93:
        lea edi, dword ptr [ebx + 0xc]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_499154
    L_498aa9:
        lea ebx, dword ptr [esi + 0xc]
        push ebx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_498acc
    L_498ab9:
        push eax
        call dword ptr [object_destroy_4999e0]
        push ebx
        call dword ptr [list_first]
        add esp, 0x8
        test eax, eax
        jnz L_498ab9
    L_498acc:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498aa9
        jmp L_499154
    L_498ae1:
        push ebp
        call dword ptr [object_destroy_4999e0]
        add esp, 0x4
        jmp L_499154
    L_498aef:
        add ebx, 0xc
        push ebx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_499187
    L_498b03:
        mov ecx, dword ptr [eax + 0x1c]
        test ecx, ecx
        jnz L_499187
        push eax
        push ebx
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_498b03
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498b27:
        add eax, 0xfffffee3
        cmp eax, 0x8
        ja L_499154
        cmp eax, 0
        je L_498cff
        cmp eax, 1
        je L_498d63
        cmp eax, 2
        je L_498c92
        cmp eax, 3
        je L_498cd7
        cmp eax, 4
        je L_498b3c
        cmp eax, 5
        je L_498cf2
        cmp eax, 6
        je L_498c55
        cmp eax, 7
        je L_498c0e
        cmp eax, 8
        je L_498e55
        int 3  // Sprungtabelle 0x49995c (9 Einträge), eax vorher geprüft
    L_498b3c:
        add ebx, 0xc
        xor esi, esi
        push ebx
        mov dword ptr [esp + 0x14], esi
        mov dword ptr [esp + 0x18], ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_498bf7
        mov ebx, dword ptr [esp + 0x24]
        mov ebp, dword ptr [esp + 0x20]
    L_498b64:
        lea eax, dword ptr [edi + 0xc]
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_498bdb
    L_498b76:
        mov ecx, dword ptr [esi + 0xcc]
        test ecx, ecx
        jz L_498bc8
        sub esp, 0xc
        mov eax, 0x216
        mov edx, esp
        push 0x0
        push ecx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ebx
        call dword ptr [message_deliver]
        add esp, 0x14
        test eax, eax
        jz L_498bc8
        mov ecx, dword ptr [esp + 0x95c]
        mov edx, dword ptr [ecx + 0xc]
        push edx
        mov edx, dword ptr [ecx + 0x4]
        push edx
        mov edx, dword ptr [ecx]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push ecx
        push eax
        call dword ptr [ray_sphere_cull_then_trace_540a30]
        add esp, 0x14
        test eax, eax
        jz L_498bc8
        mov dword ptr [esp + 0x10], esi
    L_498bc8:
        lea eax, dword ptr [edi + 0xc]
        push esi
        push eax
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498b76
    L_498bdb:
        mov edx, dword ptr [esp + 0x14]
        push edi
        push edx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_498b64
        mov esi, dword ptr [esp + 0x10]
    L_498bf7:
        mov eax, dword ptr [esp + 0x95c]
        mov dword ptr [eax + 0x10], esi
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498c0e:
        add ebx, 0xc
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_498c48
        mov edi, dword ptr [esp + 0x95c]
    L_498c27:
        lea ecx, dword ptr [esi + 0x20]
        push edi
        push ecx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_498c48
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498c27
    L_498c48:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498c55:
        add ebx, 0xc
        push ebx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_499187
        mov esi, dword ptr [esp + 0x95c]
    L_498c70:
        cmp dword ptr [eax + 0x8], esi
        jz L_499187
        push eax
        push ebx
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_498c70
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498c92:
        mov eax, dword ptr [ebp + 0x18]
        test eax, 0x800000
        jnz L_499154
        test eax, 0x10000000
        jz L_499154
        mov edx, dword ptr [ebp + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_499154
        or dword ptr [ebp + 0x18], 0x800000
        jmp L_499154
    L_498cd7:
        mov eax, dword ptr [ebp + 0x18]
        test eax, 0x800000
        jz L_499154
        and eax, 0xff7fffff
        mov dword ptr [ebp + 0x18], eax
        jmp L_499154
    L_498cf2:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498cff:
        mov eax, dword ptr [esp + 0x950]
        push 0x0
        push 0x0
        push 0x11b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_498d63
        lea ebx, dword ptr [eax + 0xc]
        mov edi, 0x11f
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_498d63
    L_498d33:
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x95c]
        mov edx, dword ptr [esp + 0x30]
        mov ecx, esp
        push 0x0
        push eax
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_deliver]
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x1c
        test esi, esi
        jnz L_498d33
    L_498d63:
        mov ecx, dword ptr [esp + 0x950]
        push 0x0
        push 0x0
        push 0x11b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_498dd3
        lea ebx, dword ptr [eax + 0xc]
        mov edi, 0x120
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_498dd3
    L_498d97:
        test dword ptr [esi + 0x18], 0x800000
        jz L_498dc3
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x95c]
        mov eax, dword ptr [esp + 0x30]
        mov edx, esp
        push 0x0
        push ecx
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], esi
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_deliver]
        add esp, 0x14
    L_498dc3:
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498d97
    L_498dd3:
        mov edx, dword ptr ds:[0x5cee20]
        mov eax, dword ptr [esp + 0x950]
        push 0x0
        push edx
        push 0x123
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_499154
        lea ebx, dword ptr [eax + 0xc]
        mov edi, 0x120
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_499154
    L_498e14:
        test dword ptr [esi + 0x18], 0x800000
        jz L_498e40
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x95c]
        mov edx, dword ptr [esp + 0x30]
        mov ecx, esp
        push 0x0
        push eax
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [message_deliver]
        add esp, 0x14
    L_498e40:
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498e14
        jmp L_499154
    L_498e55:
        mov ecx, dword ptr [esp + 0x960]
        mov edx, dword ptr [esp + 0x950]
        push 0x0
        push ecx
        push 0x123
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_499154
        lea edi, dword ptr [eax + 0xc]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_499154
        mov ebx, 0x800000
    L_498e97:
        test dword ptr [esi + 0x18], ebx
        jz L_498eb7
        mov eax, dword ptr [ebp + 0x8]
        mov ecx, dword ptr [ebp + 0x4]
        mov edx, dword ptr [ebp]
        push eax
        mov eax, dword ptr [esi + 0xcc]
        push ecx
        push edx
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_498eb7:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498e97
        jmp L_499154
    L_498ecc:
        push 0x0
        push esi
        push 0x123
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_499154
        lea ebx, dword ptr [eax + 0xc]
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_499154
    L_498efb:
        mov ecx, dword ptr [ebp + 0x8]
        mov edx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [ebp]
        push ecx
        mov ecx, dword ptr [esi + 0xcc]
        push edx
        push eax
        push ecx
        call dword ptr [input_dispatch]
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x18
        test esi, esi
        jnz L_498efb
        jmp L_499154
    L_498f28:
        add eax, 0xfffffed9
        cmp eax, 0x15
        ja L_499154
        cmp eax, 0
        je L_498ffd
        cmp eax, 1
        je L_498fc4
        cmp eax, 2
        je L_498fe5
        cmp eax, 3
        je L_498fb6
        cmp eax, 4
        je L_498f3d
        cmp eax, 5
        je L_499154
        cmp eax, 6
        je L_4991cc
        cmp eax, 7
        je L_4991a0
        cmp eax, 8
        je L_49906a
        cmp eax, 9
        je L_49913c
        cmp eax, 10
        je L_499192
        cmp eax, 11
        je L_4990ad
        cmp eax, 12
        je L_49910f
        cmp eax, 13
        je L_49958d
        cmp eax, 14
        je L_4995fb
        cmp eax, 15
        je L_49968d
        cmp eax, 16
        je L_49975e
        cmp eax, 17
        je L_499790
        cmp eax, 18
        je L_499154
        cmp eax, 19
        je L_499801
        cmp eax, 20
        je L_499154
        cmp eax, 21
        je L_49982b
        int 3  // Sprungtabelle 0x499980 (22 Einträge), eax vorher geprüft
    L_498f3d:
        add ebx, 0xc
        push ebx
        mov dword ptr [esp + 0x18], ebx
        call dword ptr [list_first]
        mov ebp, eax
        add esp, 0x4
        test ebp, ebp
        jz L_498fa6
        mov ebx, dword ptr [esp + 0x95c]
    L_498f5a:
        lea edi, dword ptr [ebp + 0xc]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_498f92
    L_498f6c:
        mov edx, dword ptr [esp + 0x960]
        push edx
        push esi
        call ebx
        add esp, 0x8
        test eax, eax
        jz L_4997ac
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_498f6c
    L_498f92:
        mov eax, dword ptr [esp + 0x14]
        push ebp
        push eax
        call dword ptr [list_next]
        mov ebp, eax
        add esp, 0x8
        test ebp, ebp
        jnz L_498f5a
    L_498fa6:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498fb6:
        lea eax, dword ptr [ebx + 0x48]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498fc4:
        add ebx, 0x24
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        push esi
        call dword ptr [list_remove]
        add esp, 0x8
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_498fe5:
        push ebp
        call dword ptr [list_remove]
        add ebx, 0x24
        push ebp
        push ebx
        call dword ptr [list_push_back]
        add esp, 0xc
        jmp L_499154
    L_498ffd:
        mov eax, dword ptr [esp + 0x960]
        push 0x0
        mov ecx, dword ptr [eax]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        push 0x123
        push edi
        mov dword ptr [esp + 0x28], edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_49906a
        lea edi, dword ptr [eax + 0xc]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_49906a
    L_499034:
        mov eax, dword ptr [esp + 0x18]
        mov ecx, dword ptr [esi + 0x1c]
        cmp ecx, eax
        jnz L_49905a
        mov ecx, dword ptr [ebp + 0x8]
        mov edx, dword ptr [ebp + 0x4]
        mov eax, dword ptr [ebp]
        push ecx
        mov ecx, dword ptr [esi + 0xcc]
        push edx
        push eax
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_49905a:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_499034
    L_49906a:
        add ebx, 0x238
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4990a0
    L_49907f:
        lea edx, dword ptr [esi + 0x8]
        push edx
        push ebp
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4990a0
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_49907f
    L_4990a0:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_4990ad:
        xor esi, esi
        push esi
        push esi
        push 0x11b
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_499102
        lea ebp, dword ptr [eax + 0xc]
        push ebp
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_499102
        mov edi, dword ptr [esp + 0x95c]
        mov ebx, dword ptr [esp + 0x960]
    L_4990e1:
        test dword ptr [eax + 0x18], 0x800000
        jz L_4990f4
        mov dword ptr [edi], eax
        inc esi
        add edi, 0x4
        cmp esi, ebx
        jz L_499102
    L_4990f4:
        push eax
        push ebp
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_4990e1
    L_499102:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_49910f:
        mov eax, dword ptr [esp + 0x960]
        mov ecx, dword ptr [eax + 0x4]
        mov edx, dword ptr [eax]
        mov eax, dword ptr [esp + 0x95c]
        push ecx
        push edx
        push 0x0
        push eax
        push edi
        push ebx
        call dword ptr [formation_apply_492390]
        add esp, 0x18
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_49913c:
        push edi
        push ebx
        call dword ptr [list_free_objects_at_250_492dd0]
        push 0x266
    L_499148:
        push esi
        push ebp
        push edi
        push ebx
        call dword ptr [unitman_formation_create_492a40]
        add esp, 0x1c
    L_499154:
        mov ecx, dword ptr [esp + 0x958]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x96c]
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x95c]
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x960]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
    L_499187:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_499192:
        push edi
        push ebx
        call dword ptr [list_free_objects_at_250_492dd0]
        push 0x26e
        jmp L_499148
    L_4991a0:
        push edi
        push ebx
        call dword ptr [list_free_objects_at_250_492dd0]
        mov ecx, dword ptr [esp + 0x968]
        mov edx, dword ptr [esp + 0x964]
        push ecx
        push edx
        push edi
        push ebx
        call dword ptr [unitman_formation_place_492600]
        add esp, 0x18
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_4991cc:
        push 0x560a78
        push ebp
        call dword ptr [crt_fopen]
        xor edi, edi
        add esp, 0x8
        cmp eax, edi
        mov dword ptr [esp + 0x10], eax
        jz L_499154
        lea eax, dword ptr [esp + 0x24c]
        mov ecx, 0x28
        or edx, 0xffffffff
        mov esi, 0xbf800000
    L_4991fc:
        mov dword ptr [eax + 0x18], edx
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], esi
        mov dword ptr [eax + 0x8], edi
        mov dword ptr [eax + 0xc], edi
        mov dword ptr [eax + 0x10], edi
        mov dword ptr [eax + 0x14], edi
        add eax, 0x20
        dec ecx
        jnz L_4991fc
        mov ecx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x14c]
        push 0x100
        xor esi, esi
        push eax
        push ecx
        mov dword ptr [esp + 0x34], edi
        mov dword ptr [esp + 0x24], esi
        call dword ptr [file_read_line_497ef0]
        add esp, 0xc
        test eax, eax
        jz L_4993d5
    L_499242:
        lea edx, dword ptr [esp + 0x84c]
        lea eax, dword ptr [esp + 0x14c]
        push edx
        push 0x56b7fc
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4992c5
        cmp dword ptr [esp + 0x28], edi
        jz L_499287
        lea ecx, dword ptr [esp + 0x24c]
        push 0x1
        push ecx
        push esi
        lea edx, dword ptr [esp + 0x758]
        push esi
        push edx
        push ebx
        call dword ptr [named_array_add_499cd0]
        add esp, 0x18
    L_499287:
        lea edi, dword ptr [esp + 0x84c]
        or ecx, 0xffffffff
        xor eax, eax
        lea edx, dword ptr [esp + 0x74c]
        repne scasb
        not ecx
        sub edi, ecx
        mov dword ptr [esp + 0x28], 0x1
        mov eax, ecx
        mov esi, edi
        mov edi, edx
        shr ecx, 0x2
        rep movsd
        mov ecx, eax
        and ecx, 0x3
        rep movsb
        mov esi, dword ptr [esp + 0x18]
        xor edi, edi
        jmp L_499390
    L_4992c5:
        lea ecx, dword ptr [esp + 0x24]
        lea edx, dword ptr [esp + 0x20]
        push ecx
        lea eax, dword ptr [esp + 0x20]
        push edx
        lea ecx, dword ptr [esp + 0x1c]
        push eax
        push ecx
        lea edx, dword ptr [esp + 0x15c]
        push 0x56b7d4
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x18
        cmp eax, 0x4
        jnz L_499317
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x1c]
        shl eax, 0x5
        lea ecx, dword ptr [esp + eax*1 + 0x24c]
        mov eax, dword ptr [esp + 0x20]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
        jmp L_499390
    L_499317:
        lea eax, dword ptr [esp + 0x44]
        lea ecx, dword ptr [esp + 0x40]
        push eax
        lea edx, dword ptr [esp + 0x40]
        push ecx
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        lea ecx, dword ptr [esp + 0x15c]
        push 0x56b7b0
        push ecx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0x18
        cmp eax, 0x4
        jnz L_499369
        mov edx, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x3c]
        shl edx, 0x5
        lea eax, dword ptr [esp + edx*1 + 0x258]
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ecx
        jmp L_499390
    L_499369:
        lea edx, dword ptr [esp + 0x14]
        lea eax, dword ptr [esp + 0x14c]
        push edx
        push 0x56b7a0
        push eax
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_499390
        mov esi, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], esi
    L_499390:
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x14c]
        push 0x100
        push ecx
        push edx
        call dword ptr [file_read_line_497ef0]
        add esp, 0xc
        test eax, eax
        jnz L_499242
        cmp dword ptr [esp + 0x28], edi
        jz L_4993d5
        lea eax, dword ptr [esp + 0x24c]
        push 0x1
        push eax
        push esi
        lea ecx, dword ptr [esp + 0x758]
        push esi
        push ecx
        push ebx
        call dword ptr [named_array_add_499cd0]
        add esp, 0x18
    L_4993d5:
        mov edx, dword ptr [esp + 0x10]
        push edx
        call dword ptr [crt_fclose]
        lea eax, dword ptr [esp + 0x250]
        push 0x2
        push eax
        push 0x28
        push edi
        push 0x56ac58
        push ebx
        call dword ptr [named_array_add_499cd0]
        lea ecx, dword ptr [esp + 0x268]
        push edi
        push ecx
        push 0x28
        push edi
        push 0x56ad28
        push ebx
        call dword ptr [named_array_add_499cd0]
        lea edx, dword ptr [esp + 0x280]
        push edi
        push edx
        push 0x28
        push edi
        push 0x56ad20
        push ebx
        call dword ptr [named_array_add_499cd0]
        add esp, 0x4c
        lea eax, dword ptr [esp + 0x24c]
        push edi
        push eax
        push 0x28
        push edi
        push 0x56ad18
        push ebx
        call dword ptr [named_array_add_499cd0]
        lea ecx, dword ptr [esp + 0x264]
        push edi
        push ecx
        push 0x28
        push edi
        push 0x56ad10
        push ebx
        call dword ptr [named_array_add_499cd0]
        lea edx, dword ptr [esp + 0x27c]
        push edi
        push edx
        push 0x28
        push edi
        push 0x56ad08
        push ebx
        call dword ptr [named_array_add_499cd0]
        add esp, 0x48
        lea eax, dword ptr [esp + 0x24c]
        push edi
        push eax
        push 0x28
        push edi
        push 0x56ad00
        push ebx
        call dword ptr [named_array_add_499cd0]
        lea ecx, dword ptr [esp + 0x264]
        push edi
        push ecx
        push 0x28
        push edi
        push 0x56b798
        push ebx
        call dword ptr [named_array_add_499cd0]
        lea edx, dword ptr [esp + 0x27c]
        push edi
        push edx
        push 0x28
        push edi
        push 0x56b790
        push ebx
        call dword ptr [named_array_add_499cd0]
        add esp, 0x48
        lea eax, dword ptr [esp + 0x24c]
        push edi
        push eax
        push 0x28
        push edi
        push 0x56b788
        push ebx
        call dword ptr [named_array_add_499cd0]
        add ebx, 0x238
        push ebx
        mov dword ptr [esp + 0x34], ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x1c
        cmp esi, edi
        jz L_499154
    L_4994ec:
        lea ecx, dword ptr [esi + 0x8]
        push ecx
        push 0x56b770
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x48]
        add esp, 0x8
        add edx, 0xc
        xor edi, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esi + 0x68]
        mov ecx, dword ptr [edx + 0x4]
        test eax, eax
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x38], edx
        jbe L_499570
        xor ebx, ebx
    L_499522:
        mov edx, dword ptr [esi + 0x48]
        mov eax, ebx
        add eax, edx
        push eax
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x48]
        add esp, 0x4
        fstp st
        fld dword ptr [ebx + ecx*1 + 0xc]
        fsub dword ptr [esp + 0x30]
        lea eax, dword ptr [ebx + ecx*1 + 0xc]
        inc edi
        fstp dword ptr [eax]
        mov edx, dword ptr [esi + 0x48]
        fld dword ptr [ebx + edx*1 + 0x10]
        fsub dword ptr [esp + 0x34]
        lea eax, dword ptr [ebx + edx*1 + 0x10]
        fstp dword ptr [eax]
        mov eax, dword ptr [esi + 0x48]
        fld dword ptr [ebx + eax*1 + 0x14]
        fsub dword ptr [esp + 0x38]
        lea eax, dword ptr [ebx + eax*1 + 0x14]
        add ebx, 0x20
        fstp dword ptr [eax]
        cmp edi, dword ptr [esi + 0x68]
        jc L_499522
    L_499570:
        mov ecx, dword ptr [esp + 0x18]
        push esi
        push ecx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_4994ec
        jmp L_499154
    L_49958d:
        mov dword ptr [esp + 0x10], 0x0
        call dword ptr [global_5d2220_get]
        test eax, eax
        jnz L_4995ec
        add ebx, 0xc
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4995ec
        mov ebp, 0x22
    L_4995b5:
        lea esi, dword ptr [edi + 0xc]
        push esi
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4995dc
    L_4995c5:
        cmp dword ptr [eax + 0x1c], ebp
        jnz L_4995ce
        inc dword ptr [esp + 0x10]
    L_4995ce:
        push eax
        push esi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_4995c5
    L_4995dc:
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_4995b5
    L_4995ec:
        mov eax, dword ptr [esp + 0x10]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_4995fb:
        xor ebp, ebp
        call dword ptr [global_5d2220_get]
        test eax, eax
        jnz L_499680
        add ebx, 0xc
        push ebx
        mov dword ptr [esp + 0x18], ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_499680
        mov ebx, dword ptr [esp + 0x960]
    L_499623:
        lea esi, dword ptr [edi + 0xc]
        push esi
        call dword ptr [list_first]
        mov ecx, eax
        add esp, 0x4
        test ecx, ecx
        jz L_49966c
    L_499635:
        mov edx, dword ptr [esp + 0x95c]
        mov eax, dword ptr [ecx + 0x1c]
        cmp eax, edx
        jnz L_49965c
        inc ebp
        test ebx, ebx
        jz L_49965c
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_49965c
        dec ebp
    L_49965c:
        push ecx
        push esi
        call dword ptr [list_next]
        mov ecx, eax
        add esp, 0x8
        test ecx, ecx
        jnz L_499635
    L_49966c:
        mov eax, dword ptr [esp + 0x14]
        push edi
        push eax
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_499623
    L_499680:
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_49968d:
        mov ebp, dword ptr [esp + 0x95c]
        mov dword ptr [esp + 0x10], 0x0
        test ebp, ebp
        mov dword ptr [esp + 0x18], 0x5bb1a2bc
        jnz L_4996b5
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_4996b5:
        call dword ptr [global_5d2220_get]
        test eax, eax
        jnz L_499743
        add ebx, 0xc
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_499743
    L_4996d4:
        lea esi, dword ptr [edi + 0xc]
        push esi
        call dword ptr [list_first]
        mov ecx, eax
        add esp, 0x4
        test ecx, ecx
        jz L_49972b
    L_4996e6:
        cmp dword ptr [ecx + 0x1c], 0x22
        jnz L_49971b
        fld dword ptr [ebp + 0x24]
        fsub dword ptr [ecx + 0x24]
        fld dword ptr [ebp + 0x20]
        fsub dword ptr [ecx + 0x20]
        fld st(1)
        fmulp st(2), st
        fld st
        fmul st, st(1)
        faddp st(2), st
        fstp st
        fcom dword ptr [esp + 0x18]
        fnstsw ax
        test ah, 0x1
        jz L_499719
        fstp dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x10], ecx
        jmp L_49971b
    L_499719:
        fstp st
    L_49971b:
        push ecx
        push esi
        call dword ptr [list_next]
        mov ecx, eax
        add esp, 0x8
        test ecx, ecx
        jnz L_4996e6
    L_49972b:
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_4996d4
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jnz L_499750
    L_499743:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_499750:
        mov eax, dword ptr [eax + 0x10]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_49975e:
        mov ecx, dword ptr [ebx + 0x80]
        mov ebp, dword ptr [esp + 0x95c]
        mov esi, ecx
        xor edx, edx
        and esi, 0x1
        cmp ebp, 0x1
        setz dl
        and ecx, 0xfffffffe
        mov eax, esi
        or edx, ecx
        mov dword ptr [ebx + 0x80], edx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_499790:
        lea eax, dword ptr [esp + 0x80]
        push 0x18
        push eax
        push 0x132
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4997b9
    L_4997ac:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_4997b9:
        mov ecx, 0x1
        xor edi, edi
        cmp eax, ecx
        jbe L_4997ec
        xor esi, esi
    L_4997c6:
        mov ebx, dword ptr [esp + esi*1 + 0x80]
        lea edx, dword ptr [ecx*4]
        mov ebp, dword ptr [esp + edx*1 + 0x80]
        mov ebp, dword ptr [ebp + 0x58]
        cmp ebp, dword ptr [ebx + 0x58]
        jle L_4997e7
        mov edi, ecx
        mov esi, edx
    L_4997e7:
        inc ecx
        cmp ecx, eax
        jc L_4997c6
    L_4997ec:
        mov ecx, dword ptr [esp + edi*4 + 0x80]
        mov eax, dword ptr [ecx + 0x10]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_499801:
        mov edx, dword ptr [ebp + 0xc]
        push 0x40c8
        push 0x10400000
        push edx
        push ebp
        push 0x0
        call dword ptr [global_5b7ff4_get]
        push eax
        push ebp
        push 0x49b500
        call dword ptr [grid_visit_cells_4a6e40]
        add esp, 0x20
        jmp L_499154
    L_49982b:
        lea edi, dword ptr [ebx + 0x268]
        push edi
        mov dword ptr [esp + 0x1c], edi
        call dword ptr [list_first]
        mov esi, dword ptr [esp + 0x960]
        add esp, 0x4
        test eax, eax
        jz L_499864
    L_499849:
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [esi]
        cmp ecx, edx
        jz L_499187
        push eax
        push edi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_499849
    L_499864:
        mov edx, dword ptr [ebx]
        push 0x14
        push edx
        call dword ptr [heap_alloc_zero]
        mov ebp, eax
        add esp, 0x8
        test ebp, ebp
        jz L_4998eb
        mov eax, dword ptr [esi + 0x4]
        mov ecx, dword ptr [ebx]
        shl eax, 0x2
        push eax
        push ecx
        call dword ptr [heap_alloc_zero]
        add esp, 0x8
        mov dword ptr [ebp + 0x10], eax
        test eax, eax
        jz L_4998e0
        mov eax, dword ptr [esi + 0x4]
        xor edi, edi
        test eax, eax
        jbe L_4998ba
    L_499899:
        mov edx, dword ptr [esi + 0xc]
        mov ecx, dword ptr [esi + 0x8]
        mov eax, dword ptr [edx + edi*4]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_or_minus1_540210]
        mov edx, dword ptr [ebp + 0x10]
        add esp, 0x8
        mov dword ptr [edx + edi*4], eax
        mov eax, dword ptr [esi + 0x4]
        inc edi
        cmp edi, eax
        jc L_499899
    L_4998ba:
        mov eax, dword ptr [esi + 0x4]
        mov edx, dword ptr [esp + 0x18]
        mov dword ptr [ebp + 0xc], eax
        mov ecx, dword ptr [esi]
        push ebp
        push edx
        mov dword ptr [ebp + 0x8], ecx
        call dword ptr [list_push_back]
        add esp, 0x8
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    L_4998e0:
        push ebp
        call dword ptr [heap_free]
        add esp, 0x4
        xor ebp, ebp
    L_4998eb:
        pop edi
        mov eax, ebp
        pop esi
        pop ebp
        pop ebx
        add esp, 0x93c
        ret
    }
}
RE_HOOK(0x497f50, entry_89_message_497f50, "81 ec 3c 09 00 00");
