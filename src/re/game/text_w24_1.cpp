// Nachbauten aus Welle 24, Paket 1 (0x4025f0 bis 0x431510): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const unk_5b18a8_set = re::orig<void __cdecl(int)>(0x402470);
auto* const obj_5b18f4_field58_exchange = re::orig<int __cdecl(int v)>(0x402d50);
auto* const global_5b1b24_get = re::orig<int __cdecl()>(0x402db0);
auto* const fonts_load_402dc0 = re::orig<int __cdecl(void* p)>(0x402dc0);
auto* const change_resolution_640x480_402e80 = re::orig<void* __cdecl(void* p)>(0x402e80);
auto* const tables_register_all_403110 = re::orig<int __cdecl()>(0x403110);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const main_window_center = re::orig<void __cdecl()>(0x403a20);
auto* const input_dispatch_1014_p4_404210 = re::orig<int __cdecl(int, int, int, int, int)>(0x404210);
auto* const list_5d2228_init = re::orig<int __cdecl()>(0x4042d0);
auto* const global_5d2224_get = re::orig<int __cdecl()>(0x4042f0);
auto* const message_deliver_814_404300 = re::orig<int __cdecl(int flag)>(0x404300);
auto* const message_813_if_changed_404360 = re::orig<int __cdecl(int p)>(0x404360);
auto* const hit_test_node_404540 = re::orig<void* __cdecl(void* p1, void* p2)>(0x404540);
auto* const message_82b_819_dispatch_405890 = re::orig<int __cdecl(int a1, int a2, int a3, int a4)>(0x405890);
auto* const message_82b_81a_dispatch_405a80 = re::orig<int __cdecl(int a1, int a2, int a3, int a4)>(0x405a80);
auto* const message_82b_815_406a10 = re::orig<int __cdecl(int, int a2, int a3, int a4)>(0x406a10);
auto* const text_field_keys_406ac0 = re::orig<int __cdecl(uint8_t* p, int, int a3)>(0x406ac0);
auto* const effects_sprites_init_407910 = re::orig<int __cdecl(void* p)>(0x407910);
auto* const obj_reset_407a80 = re::orig<int __cdecl(void* p)>(0x407a80);
auto* const effect_slots20_update_407ad0 = re::orig<int __cdecl(int* p)>(0x407ad0);
auto* const obj_init_table_407f40 = re::orig<int __cdecl(void* obj, int* src)>(0x407f40);
auto* const obj_clear_list_407fe0 = re::orig<int __cdecl(void* p)>(0x407fe0);
auto* const field0_zero_408010 = re::orig<int __cdecl(void* p)>(0x408010);
auto* const dispatch_computer_23_4080a0 = re::orig<int __cdecl()>(0x4080a0);
auto* const hit_message_1c14_408110 = re::orig<int __cdecl(void* p1, void* p2, void** p3)>(0x408110);
auto* const hit_message_1c15_408350 = re::orig<int __cdecl(void* p1, void* p2, void** p3)>(0x408350);
auto* const input_dispatch_1c16_4084f0 = re::orig<int __cdecl(void* p)>(0x4084f0);
auto* const sprite_effects_init_408520 = re::orig<int __cdecl(void* a, void* b)>(0x408520);
auto* const state1_forward_409500_408620 = re::orig<int __cdecl(int* p1, int p2, int p3, int p4)>(0x408620);
auto* const lights_state_set_408650 =
    re::orig<int __cdecl(void* p, int mode, const float* pos, const float* dir)>(0x408650);
auto* const obj_release_nodes_408730 = re::orig<int __cdecl(void* p)>(0x408730);
auto* const draw_anchor_quads_4087c0 =
    re::orig<int __cdecl(void* obj, const float* pos, const float* fwd, int handle, void* ctx)>(0x4087c0);
auto* const fields_clear_409830 = re::orig<int __cdecl(int* p)>(0x409830);
auto* const obj_free_table_409850 = re::orig<int __cdecl(void* obj)>(0x409850);
auto* const obj_init_from_desc_4098c0 = re::orig<int __cdecl(int* a, int* b)>(0x4098c0);
auto* const field4_set_409970 = re::orig<int __cdecl(void* p)>(0x409970);
auto* const effect_slots28_update_409980 = re::orig<int __cdecl(int* p, const int* pos)>(0x409980);
auto* const effect_timer_spawn_409dd0 = re::orig<void __cdecl(void* p)>(0x409dd0);
auto* const obj_reset_if_state_40dec0 = re::orig<int __cdecl(void* p)>(0x40dec0);
auto* const effect_spawn_once_40df00 = re::orig<int __cdecl(void* p)>(0x40df00);
auto* const message_1c14_flush_40e0d0 = re::orig<int __cdecl(void* p)>(0x40e0d0);
auto* const volume_ramp_410c00 = re::orig<void __cdecl(void* p)>(0x410c00);
auto* const list_first_field8_413910 = re::orig<int __cdecl(void* p)>(0x413910);
auto* const find_nearest_416410 = re::orig<int __cdecl(void* obj)>(0x416410);
auto* const input_dispatch_262_416530 = re::orig<int __cdecl(void* p)>(0x416530);
auto* const target_release_1c15_416590 = re::orig<int __cdecl(void* p)>(0x416590);
auto* const send_113_416750 = re::orig<int __cdecl(void* p, int a2)>(0x416750);
auto* const look_delta_clamp_418d20 = re::orig<int __cdecl(void* p1, void* p2, int a3, int a4, float a5)>(0x418d20);
auto* const proximity_notify_41b650 = re::orig<void __cdecl(void* p)>(0x41b650);
auto* const fade_field8c_41b710 = re::orig<int __cdecl(void* p)>(0x41b710);
auto* const list_pick_first_41b830 = re::orig<int __cdecl(int p)>(0x41b830);
auto* const ray_or_ground_check_41ebe0 =
    re::orig<int __cdecl(void* p1, float p2, const float* p3, const float* p4)>(0x41ebe0);
auto* const clamp_to_bounds_ground_41ed80 = re::orig<void __cdecl(void* p1, float* p2)>(0x41ed80);
auto* const snooper_hud_draw_41eed0 = re::orig<int __cdecl(void* /*ctx*/, int* /*obj*/)>(0x41eed0);
auto* const id_in_set_41f960 = re::orig<int __cdecl(int)>(0x41f960);
auto* const id_in_set_41f9b0 = re::orig<int __cdecl(int)>(0x41f9b0);
auto* const id_in_set_41f9f0 = re::orig<int __cdecl(int)>(0x41f9f0);
auto* const id_class_41fae0 = re::orig<int __cdecl(int id)>(0x41fae0);
auto* const id_in_set_41fb90 = re::orig<int __cdecl(int id)>(0x41fb90);
auto* const id_node_not_flagged_41fbd0 = re::orig<int __cdecl(int id, int p2)>(0x41fbd0);
auto* const field3c_in_10_14 = re::orig<int __cdecl(void*)>(0x41fc40);
auto* const field3c_in_10_12 = re::orig<int __cdecl(void* p)>(0x41fc60);
auto* const unit_order_step_41fce0 = re::orig<int __cdecl(int, void* a1, int target, int* p)>(0x41fce0);
auto* const timer_wrap_420920 = re::orig<void __cdecl(int p1, int p2, void* p3)>(0x420920);
auto* const yaw_sincos_set_420980 = re::orig<void* __cdecl(void*, void*)>(0x420980);
auto* const unit_anim_state_update_4213a0 = re::orig<int __cdecl(int, int, void*)>(0x4213a0);
auto* const unit_state_sound_421ec0 = re::orig<int __cdecl(void*, int)>(0x421ec0);
auto* const table_entry_valid_423070 = re::orig<int __cdecl(void* p, int n)>(0x423070);
auto* const target_find_nearest_423260 = re::orig<void* __cdecl(void*, float*, int*)>(0x423260);
auto* const list_select_entry_423930 = re::orig<void* __cdecl(void*, int, int)>(0x423930);
auto* const entry_value_by_id_423be0 = re::orig<int __cdecl(void* p, int id)>(0x423be0);
auto* const list_first_value_423c60 = re::orig<int __cdecl(void* p)>(0x423c60);
auto* const list_first_atd0_423c80 = re::orig<void* __cdecl(int)>(0x423c80);
auto* const set_flag40_423ca0 = re::orig<int __cdecl(void*, int, int)>(0x423ca0);
auto* const list_find_msg_23d_423d50 = re::orig<void* __cdecl(void* obj, int id)>(0x423d50);
auto* const kind_class_423db0 = re::orig<int __cdecl(void*)>(0x423db0);
auto* const locator_pos_dir_get_423de0 = re::orig<int __cdecl(void* p1, uint32_t* p2, uint32_t* p3)>(0x423de0);
auto* const cmd_target_step_4241d0 = re::orig<int __cdecl(int, void*, void*, void*, int)>(0x4241d0);
auto* const jump_arc_setup_424d90 = re::orig<int __cdecl(void* p1, const float* p2)>(0x424d90);
auto* const clear_fields_424f10 = re::orig<void* __cdecl(void* p)>(0x424f10);
auto* const reset_state_424f30 = re::orig<int __cdecl(void* p)>(0x424f30);
auto* const unit_command_update_424f70 =
    re::orig<int __cdecl(int /*a1*/, int /*a2*/, int /*a3*/, int* /*self*/)>(0x424f70);
auto* const locator_pos_get_427130 = re::orig<int __cdecl(int p1, uint32_t* p2, const char* p3)>(0x427130);
auto* const anim_quad_draw_427180 = re::orig<void __cdecl(void* obj, int, const float* pos, int* state)>(0x427180);
auto* const screen_quad_draw_427540 = re::orig<int __cdecl(void* p1, int p2, const float* p3)>(0x427540);
auto* const draw_dir_line_4277e0 = re::orig<int __cdecl(const float* p, const float* d, float s)>(0x4277e0);
auto* const unit_message_427ad0 =
    re::orig<int __cdecl(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*p1*/, void* /*p2*/)>(0x427ad0);
auto* const follow_target_4296c0 = re::orig<float* __cdecl(void* p)>(0x4296c0);
auto* const unit_ai_init_4299a0 = re::orig<int __cdecl(void* p, void* unit, void* spw)>(0x4299a0);
auto* const debug_num_attackers_429d00 = re::orig<int __cdecl(void* p1)>(0x429d00);
auto* const dispatch_by_mode64_429e90 = re::orig<int __cdecl(int*, const float*)>(0x429e90);
auto* const list3_add_42a200 = re::orig<int __cdecl(void* a, int v, void* c)>(0x42a200);
auto* const target_list_prune_42a290 = re::orig<int __cdecl(void* p)>(0x42a290);
auto* const field1b8_one_42a400 = re::orig<void* __cdecl(void* p)>(0x42a400);
auto* const ramp_timer_update_42a420 = re::orig<int __cdecl(void* p1, void* p2)>(0x42a420);
auto* const flag_2000000_copy_128_42a520 = re::orig<void __cdecl(void** a1, int, int a3)>(0x42a520);
auto* const raise_to_ground_42aca0 = re::orig<void __cdecl(int, float* p2)>(0x42aca0);
auto* const unit_aim_nearest_42ad40 = re::orig<int __cdecl(int* p, uint8_t* a2)>(0x42ad40);
auto* const move_value_42b260 = re::orig<void __cdecl(void*)>(0x42b260);
auto* const ramp_clamp_42b290 = re::orig<void __cdecl(float* p, int mode)>(0x42b290);
auto* const dispatch_248_entries_42b3f0 = re::orig<int __cdecl(void* p, int flags, int key)>(0x42b3f0);
auto* const select_best_entry_42b8b0 = re::orig<int __cdecl(void* p)>(0x42b8b0);
auto* const dispatch_23d_with_mode_42bdc0 = re::orig<int __cdecl(int a1, void* a2, int a3, int a4)>(0x42bdc0);
auto* const dispatch_244_if_empty_42be70 = re::orig<int __cdecl(void* a, int b)>(0x42be70);
auto* const dispatch_232_if_idle_42c070 = re::orig<int __cdecl(int* p)>(0x42c070);
auto* const low_health_notify_42c760 = re::orig<int __cdecl(void* p, const float* q)>(0x42c760);
auto* const clear_flag800_42c810 = re::orig<void __cdecl(void* p)>(0x42c810);
auto* const try_pop_if_group_changes_42c840 = re::orig<int __cdecl(int* p, int id, int id2)>(0x42c840);
auto* const list_1f0_add_ids_42c960 = re::orig<int __cdecl(void* a, uint32_t count, const int* ids, int c)>(0x42c960);
auto* const list_first_value_42cac0 = re::orig<int __cdecl(void* p)>(0x42cac0);
auto* const list_clear_1f0_42cae0 = re::orig<int __cdecl(void* p)>(0x42cae0);
auto* const dispatch_if_no_current_42cb70 = re::orig<int __cdecl(void* p, int msg)>(0x42cb70);
auto* const first_entry_type_in_set_42cfa0 = re::orig<int __cdecl(void*)>(0x42cfa0);
auto* const locator_find_or_default_42d480 =
    re::orig<int __cdecl(void* p1, int p2, int* p3, uint32_t* p4, uint32_t* p5)>(0x42d480);
auto* const set_field20_if_neg_42dec0 = re::orig<int __cdecl(void* p, int id, int v)>(0x42dec0);
auto* const entry_id_in_list_42e1d0 = re::orig<int __cdecl(void* p)>(0x42e1d0);
auto* const nearest_flagged_in_list_4318a0 = re::orig<void* __cdecl(void* list, const float* pos)>(0x4318a0);
auto* const ring_probe_431940 = re::orig<uint32_t __cdecl(void* p)>(0x431940);
auto* const ambush_zone_update_431b00 = re::orig<void __cdecl(void* p)>(0x431b00);
auto* const ambush_zone_check_431cd0 = re::orig<void __cdecl(void* obj)>(0x431cd0);
auto* const ambush_zone_send_335_431d30 = re::orig<void __cdecl(void* obj, int arg)>(0x431d30);
auto* const pow_slots_alloc_458780 = re::orig<int __cdecl(int* pp, unsigned count)>(0x458780);
auto* const pow_slots_call_458ff0_458830 = re::orig<int __cdecl(int* p, unsigned n)>(0x458830);
auto* const free_array_4588f0 = re::orig<int __cdecl(void** pp, uint32_t n)>(0x4588f0);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const display_call_rom_ppm_4815e0 = re::orig<int __cdecl()>(0x4815e0);
auto* const grid_object_create_481610 =
    re::orig<void* __cdecl(int a1, int a2, int w, int h, int a5, int a6, const int* color, int a8)>(0x481610);
auto* const list_find_byte_e_488520 = re::orig<void* __cdecl(void*, uint32_t)>(0x488520);
auto* const next_same_byte_488560 = re::orig<void* __cdecl(void*, void*)>(0x488560);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, int)>(0x488dc0);
auto* const dispatch_a14_491910 = re::orig<int __cdecl(int)>(0x491910);
auto* const node_pool_init_491e80 = re::orig<int __cdecl(int heap, int count)>(0x491e80);
auto* const reset_lists_5b3178_491f60 = re::orig<int __cdecl()>(0x491f60);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const entry_create_493ca0 =
    re::orig<void* __cdecl(int, void*, int, float, uint32_t, int, int, int, int, const int*)>(0x493ca0);
auto* const node_recycle_to_pool_493de0 = re::orig<int __cdecl(void*)>(0x493de0);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const list_take_first_14_497330 = re::orig<void* __cdecl(void*)>(0x497330);
auto* const entity_position_set_497c10 = re::orig<void __cdecl(void* a, void* b, const int* pos)>(0x497c10);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const list_last_or_dispatch_12a_49ae40 = re::orig<int __cdecl(int)>(0x49ae40);
auto* const entry_add_back_49ae70 = re::orig<int __cdecl(void* a, const uint32_t* src)>(0x49ae70);
auto* const list_find_last_8_49af90 = re::orig<int __cdecl(int, int)>(0x49af90);
auto* const entry_pop_last_49afd0 = re::orig<int __cdecl(int)>(0x49afd0);
auto* const dispatch_12a_pop_until_49b020 = re::orig<int __cdecl(void*)>(0x49b020);
auto* const list_rotate_last_to_front_49b080 = re::orig<void* __cdecl(void* p)>(0x49b080);
auto* const entry_add_front_49b0c0 = re::orig<int __cdecl(void* a, const uint32_t* src)>(0x49b0c0);
auto* const set_flag8_unless_12a_49b110 = re::orig<int __cdecl(void* p)>(0x49b110);
auto* const pow_path_by_unit_type_49b850 = re::orig<char* __cdecl(int, const char*, const char*)>(0x49b850);
auto* const flag7c_bit8_update_49eb90 = re::orig<int __cdecl(void*, int)>(0x49eb90);
auto* const flags10_set20_4a0720 = re::orig<void* __cdecl(void*)>(0x4a0720);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const send_714_4a71d0 = re::orig<int __cdecl()>(0x4a71d0);
auto* const send_713_4a71f0 = re::orig<int __cdecl()>(0x4a71f0);
auto* const global_5b7b3c_reload_4aed70 = re::orig<int __cdecl()>(0x4aed70);
auto* const free_global_5b7b3c_4aeda0 = re::orig<int __cdecl()>(0x4aeda0);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const obj_free_with_slots_4aee70 = re::orig<int __cdecl(int)>(0x4aee70);
auto* const fn_4af440 = re::orig<uint8_t* __cdecl(const char*)>(0x4af440);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const index_by_name_59647c_4f0380 = re::orig<int __cdecl(const char*)>(0x4f0380);
auto* const send_235_field_cc_4f0c50 = re::orig<int __cdecl(void*, int)>(0x4f0c50);
auto* const sound_stream_close_then_play_field_70_4f2300 = re::orig<int __cdecl()>(0x4f2300);
auto* const sub_4f3ab0 = re::orig<int __cdecl()>(0x4f3ab0);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const sound_set_window = re::orig<int __cdecl()>(0x4f57f0);
auto* const global_5bb1a4_get = re::orig<int __cdecl()>(0x52b8f0);
auto* const global_5bb1a8_addr = re::orig<void* __cdecl()>(0x52b930);
auto* const send_1115_to_5b191c_52c990 = re::orig<int __cdecl(int a, int b)>(0x52c990);
auto* const send_1117_to_5b191c_52c9c0 = re::orig<int __cdecl(int a)>(0x52c9c0);
auto* const send_1118_to_5b191c_52c9f0 = re::orig<int __cdecl(int a)>(0x52c9f0);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_message = re::orig<void __cdecl(const char*, ...)>(0x531e60);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const heap_free = re::orig<int __cdecl(void*)>(0x532420);
auto* const table280_284_clear_533500 = re::orig<int __cdecl(void* p, uint32_t idx)>(0x533500);
auto* const input_device_find_by_mask_5337b0 = re::orig<int __cdecl(int, int)>(0x5337b0);
auto* const get_main_window = re::orig<HWND __cdecl()>(0x533af0);
auto* const time_now = re::orig<int __cdecl()>(0x533ef0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const quit_request = re::orig<void __cdecl()>(0x533f60);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const profile_checkpoint = re::orig<void __cdecl(const char*)>(0x534c10);
auto* const atan_ratio_tan_tan_535640 = re::orig<float __cdecl(int, float)>(0x535640);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const node_delete_535cc0 = re::orig<int __cdecl(void*)>(0x535cc0);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const message_deliver = re::orig<int __cdecl(int to, int data, int kind, int a, int b)>(0x537db0);
auto* const message_queue_clear_538080 = re::orig<int __cdecl()>(0x538080);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const message_deliver_recursive_nodata_538250 = re::orig<int __cdecl(void*, int, int, int)>(0x538250);
auto* const receivers_unblock_538370 = re::orig<int __cdecl(void*)>(0x538370);
auto* const always_true = re::orig<int __cdecl()>(0x5383d0);
auto* const char_table_sum_5384f0 = re::orig<int __cdecl(uint8_t*, const uint8_t*, int)>(0x5384f0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_draw_minus_scaled_width_5386e0 =
    re::orig<int __cdecl(void*, int, int, float, float, uint32_t, uint32_t)>(0x5386e0);
auto* const fields58_5c_set_538ee0 = re::orig<void* __cdecl(void*, int, int)>(0x538ee0);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const quad_submit_rect_53aeb0 = re::orig<int __cdecl(void*, void*, float, float, uint32_t, uint32_t)>(0x53aeb0);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_delete = re::orig<int __cdecl(void* node)>(0x53c010);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const list_is_empty = re::orig<int __cdecl(void* list)>(0x53c1a0);
auto* const fpu_atan2 = re::orig<double __cdecl(float, float)>(0x53c590);
auto* const fpu_tan = re::orig<double __cdecl(float)>(0x53c5b0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const euler_xyz_to_quat_53d170 = re::orig<void __cdecl(const float*, float*)>(0x53d170);
auto* const return_zero_53f4f0 = re::orig<int __cdecl(void*)>(0x53f4f0);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const dynamic_object_create_arg7_540120 =
    re::orig<void* __cdecl(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e, uint32_t f, uint32_t g)>(
        0x540120);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const free_block_and_field4_5407f0 = re::orig<void __cdecl(int, void* p)>(0x5407f0);
auto* const fn_541430 = re::orig<int __cdecl(int handle, int a, int b, int c, void* out, int* scratch)>(0x541430);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const file_load_dispatch_545ca0 =
    re::orig<int __cdecl(const char* a, const char* b, int sel, void* out, uint32_t val)>(0x545ca0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_ctime_54d7f4 = re::orig<char* __cdecl(const int*)>(0x54d7f4);
auto* const crt_time = re::orig<int __cdecl(int*)>(0x54d80d);
auto* const __ftol = re::orig<int __cdecl()>(0x54dd50);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
}  // namespace

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_40.cpp, effects_sprites_init_407910).
// Ruft u. a. crt_time, crt_ctime_54d7f4, strncpy_crt, tables_register_all_403110; Texte "ROOT:_START",
// "ROOT:_Load_Fonts"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4025f0
__declspec(naked) int __cdecl fn_4025f0() {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        sub esp, 0x1c
        cmp eax, 0x11
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x38]
        push esi
        mov esi, dword ptr [esp + 0x2c]
        push edi
        ja L_402b3b
        cmp eax, 0x11
        jz L_402b1d
        dec eax
        cmp eax, 0x7
        ja L_402c99
        cmp eax, 0
        je L_402626
        cmp eax, 1
        je L_402890
        cmp eax, 2
        je L_402c99
        cmp eax, 3
        je L_402c99
        cmp eax, 4
        je L_402947
        cmp eax, 5
        je L_402c99
        cmp eax, 6
        je L_402c99
        cmp eax, 7
        je L_402915
        int 3  // Sprungtabelle 0x402cc4 (8 Einträge), eax vorher geprüft
    L_402626:
        mov ecx, 0x8d
        xor eax, eax
        mov edi, 0x5b18f0
        mov dword ptr ds:[0x5b1b24], esi
        rep stosd
        lea eax, dword ptr [esp + 0x30]
        mov edi, 0x1
        push eax
        mov dword ptr ds:[0x5b18f0], esi
        mov dword ptr ds:[0x5d2230], edi
        call dword ptr [crt_time]
        add esp, 0x4
        lea ecx, dword ptr [esp + 0x30]
        push 0x100
        push ecx
        call dword ptr [crt_ctime_54d7f4]
        add esp, 0x4
        push eax
        push 0x5b1920
        call dword ptr [strncpy_crt]
        add esp, 0xc
        call dword ptr [tables_register_all_403110]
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
        push 0x0
        push 0x30
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x24]
        push 0x0
        lea eax, dword ptr [esp + 0x30]
        push edx
        push eax
        push 0x41200000
        push 0x0
        call dword ptr [view_node_create_535ce0]
        push 0xff000000
        mov dword ptr ds:[0x5b18f4], eax
        call dword ptr [obj_5b18f4_field58_exchange]
        add esp, 0x2c
        push 0x0
        push 0x0
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr ds:[0x5b18f4]
        mov eax, dword ptr [edx + 0x58]
        push eax
        push ecx
        call dword ptr [sorted_entry_add_38_535c60]
        mov edx, dword ptr ds:[0x5b18f4]
        push 0x0
        push 0x0
        push 0x402d00
        push edx
        mov dword ptr ds:[0x5b18f8], eax
        call dword ptr [sorted_entry_add_38_535c60]
        push edi
        push 0x0
        push edi
        push esi
        mov dword ptr ds:[0x5b18fc], eax
        call dword ptr [timer_add_537610]
        push 0x560894
        mov dword ptr ds:[0x5b1904], eax
        call dword ptr [profile_checkpoint]
        push 0x5b18f0
        call dword ptr [fonts_load_402dc0]
        push 0x560880
        call dword ptr [profile_checkpoint]
        add esp, 0x3c
        call dword ptr [sub_4f3ab0]
        call dword ptr [display_call_rom_ppm_4815e0]
        push 0x0
        push 0x0
        push 0x0
        push 0x0
        push 0x50
        push 0x3c
        push 0x2
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [grid_object_create_481610]
        mov dword ptr ds:[0x5b1908], eax
        call dword ptr [list_5d2228_init]
        mov ecx, dword ptr ds:[0x869d3c]
        push 0x1f4
        push ecx
        call dword ptr [node_pool_init_491e80]
        call dword ptr [global_5b7b3c_reload_4aed70]
        push 0x56086c
        call dword ptr [profile_checkpoint]
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ecx
        push esi
        push 0x3a
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x40
        mov dword ptr ds:[0x5b1900], eax
        push 0x560850
        call dword ptr [profile_checkpoint]
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ecx
        push esi
        push 0x2
        call dword ptr [table_instance_new_5379f0]
        push 0x56083c
        mov dword ptr ds:[0x5b1900], eax
        call dword ptr [profile_checkpoint]
        mov eax, dword ptr ds:[0x5b1b28]
        add esp, 0x1c
        cmp eax, edi
        jnz L_40284b
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ecx
        push esi
        push 0x22
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_40286a
    L_40284b:
        push 0x560824
        call dword ptr [bt_log]
        xor ecx, ecx
        mov eax, 0x4
        push ecx
        push eax
        push ecx
        push esi
        push 0x22
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x18
    L_40286a:
        push 0x560808
        call dword ptr [profile_checkpoint]
        call dword ptr [sound_set_window]
        call dword ptr [frame_stats_warmup]
        push 0x5607fc
        call dword ptr [profile_checkpoint]
        add esp, 0x8
        jmp L_402c99
    L_402890:
        call dword ptr ds:[0x55c290]
        call dword ptr [free_global_5b7b3c_4aeda0]
        call dword ptr [reset_lists_5b3178_491f60]
        mov esi, 0x5b190c
    L_4028a5:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [heap_free_4aee60]
        add esi, 0x4
        add esp, 0x4
        cmp esi, 0x5b191c
        jl L_4028a5
        mov eax, dword ptr ds:[0x5b1904]
        xor esi, esi
        cmp eax, esi
        jz L_4028d5
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr ds:[0x5b1904], esi
    L_4028d5:
        mov eax, dword ptr ds:[0x5b18fc]
        push eax
        call dword ptr [node_delete_535cc0]
        mov ecx, dword ptr ds:[0x5b18f8]
        push ecx
        call dword ptr [node_delete_535cc0]
        mov edx, dword ptr ds:[0x5b18f4]
        push edx
        call dword ptr [view_node_destroy_535f00]
        add esp, 0xc
        call dword ptr [quit_request]
        call dword ptr [message_queue_clear_538080]
        mov dword ptr ds:[0x5b1b24], esi
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x1c
        ret
    L_402915:
        lea eax, dword ptr [esp + 0x30]
        push eax
        call dword ptr [crt_time]
        add esp, 0x4
        lea ecx, dword ptr [esp + 0x30]
        push 0x100
        push ecx
        call dword ptr [crt_ctime_54d7f4]
        add esp, 0x4
        push eax
        push 0x5b1a21
        call dword ptr [strncpy_crt]
        add esp, 0xc
        jmp L_402c99
    L_402947:
        mov edi, dword ptr [esp + 0x3c]
        mov eax, dword ptr [edi + 0xc]
        cmp eax, 0x4
        jz L_4029ab
        cmp eax, 0x22
        jz L_40297a
        cmp eax, 0xfb
        jnz L_402c99
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ecx
        push esi
        push 0x22
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_402c99
    L_40297a:
        mov eax, ebp
        sub eax, 0x0
        jz L_402997
        dec eax
        jnz L_402c99
        push 0x5b18f0
        call dword ptr [change_resolution_640x480_402e80]
        jmp L_402c96
    L_402997:
        push 0x0
        push 0x0
        push 0x2
        push esi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_402c99
    L_4029ab:
        push 0x1e0
        push 0x280
        push 0x5605d0
        call dword ptr [bt_log]
        add esp, 0xc
        mov dword ptr [esp + 0x18], 0x280
        mov dword ptr [esp + 0x1c], 0x1e0
        call dword ptr [renderer_table]
        push 0x83
        mov ebx, eax
        call dword ptr [get_main_window]
        lea edx, dword ptr [esp + 0x1c]
        push eax
        push edx
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x1c]
        add esp, 0x10
        cmp eax, 0x1
        jz L_402a07
        push 0x5605ac
        call dword ptr [bt_fatal]
        add esp, 0x4
    L_402a07:
        call dword ptr [main_window_center]
        push 0x5607d0
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x0
        push 0x0
        push 0xe13
        call dword ptr [global_5b1b24_get]
        push eax
        call dword ptr [message_deliver_recursive_nodata_538250]
        push 0x5607c4
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp]
        add esp, 0x14
        cmp eax, 0x4
        jnz L_402a51
        push 0x5b18f0
        call dword ptr [change_resolution_640x480_402e80]
        jmp L_402c96
    L_402a51:
        mov eax, dword ptr [edi + 0xc]
        push ebp
        push eax
        push 0x0
        push esi
        push 0x3b
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr ds:[0x5b191c], eax
        mov ecx, dword ptr [ebp]
        add esp, 0x14
        cmp ecx, 0x3
        jnz L_402aa0
        push 0x0
        push 0x1
        push 0x111a
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr ds:[0x5b191c]
        push 0x40800000
        push 0x3f800000
        push 0x0
        push 0x0
        push eax
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x24
        jmp L_402c99
    L_402aa0:
        cmp ecx, 0x2
        jnz L_402ad5
        push 0x0
        push ecx
        push 0x111a
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr ds:[0x5b191c]
        push 0x40800000
        push 0x3f800000
        push 0x0
        push 0x0
        push ecx
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x24
        jmp L_402c99
    L_402ad5:
        push 0x1
        call dword ptr [send_1117_to_5b191c_52c9c0]
        push 0x1
        call dword ptr [send_1118_to_5b191c_52c9f0]
        add esp, 0x8
        push -0x1
        push 0x414
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_1115_to_5b191c_52c990]
        mov edx, dword ptr ds:[0x5b191c]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push edx
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x1c
        jmp L_402c99
    L_402b1d:
        push 0x56079c
        call dword ptr [bt_log]
        push 0x0
        push 0x0
        push 0x2
        push esi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x14
        jmp L_402c99
    L_402b3b:
        sub eax, 0xe13
        jz L_402c8c
        sub eax, 0x300
        jz L_402bc8
        dec eax
        jnz L_402c99
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr ds:[0x5b191c], 0x0
        cmp eax, 0x4
        jz L_402b77
        cmp eax, 0x22
        jz L_402b94
        cmp eax, 0xfb
        jnz L_402c99
    L_402b77:
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_402c99
    L_402b94:
        push 0x0
        call dword ptr [unk_5b18a8_set]
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [receivers_unblock_538370]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x1c
        call dword ptr [sound_stream_close_then_play_field_70_4f2300]
        jmp L_402c99
    L_402bc8:
        mov eax, dword ptr [esp + 0x3c]
        cmp eax, 0x4
        jz L_402c05
        cmp eax, 0x22
        jnz L_402c99
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ecx
        push esi
        push 0x4
        call dword ptr [table_instance_new_5379f0]
        mov eax, dword ptr ds:[0x5b191c]
        push 0x0
        push 0x0
        push 0x1114
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_402c99
    L_402c05:
        mov eax, dword ptr [ebp]
        cmp eax, 0x3
        ja L_402c72
        cmp eax, 0
        je L_402c14
        cmp eax, 1
        je L_402c1a
        cmp eax, 2
        je L_402c14
        cmp eax, 3
        je L_402c14
        int 3  // Sprungtabelle 0x402ce4 (4 Einträge), eax vorher geprüft
    L_402c14:
        xor eax, eax
        xor ecx, ecx
        jmp L_402c63
    L_402c1a:
        call dword ptr [global_5bb1a4_get]
        cmp eax, 0x1
        jnz L_402c2d
        mov eax, 0x3
        xor ecx, ecx
        jmp L_402c63
    L_402c2d:
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [fn_4af440]
        mov edi, eax
        lea ecx, dword ptr [edi + 0xd8]
        push ecx
        call dword ptr [index_by_name_59647c_4f0380]
        push edi
        mov ebx, eax
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0xc
        cmp ebx, 0x18
        jnz L_402c5c
        xor eax, eax
        xor ecx, ecx
        jmp L_402c63
    L_402c5c:
        mov eax, 0x1
        mov ecx, ebp
    L_402c63:
        push ecx
        push eax
        push 0x0
        push esi
        push 0x22
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
    L_402c72:
        mov edx, dword ptr ds:[0x5b191c]
        push 0x0
        push 0x0
        push 0x1114
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_402c99
    L_402c8c:
        push 0x5b18f0
        call dword ptr [fonts_load_402dc0]
    L_402c96:
        add esp, 0x4
    L_402c99:
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0x3c]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], ebp
        mov eax, dword ptr [esp + 0x40]
        push eax
        push esi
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
RE_HOOK(0x4025f0, fn_4025f0, "8b 44 24 0c 83 ec 1c");

// Nachrichtenfunktion des Tabelleneintrags 0xc3 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. time_now, timer_delete, message_deliver, hit_test_node_404540; 2 Sprungtabellen als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x405c90
__declspec(naked) int __cdecl entry_c3_message_405c90(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x24
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x3c]
        mov ebp, dword ptr [esp + 0x40]
        push edi
        mov edi, dword ptr [esp + 0x38]
        cmp esi, 0x822
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_40637b
        cmp esi, 0x822
        jz L_406340
        cmp esi, 0x817
        ja L_40607e
        jz L_406001
        cmp esi, 0x813
        ja L_405ee7
        jz L_405eb1
        mov eax, esi
        dec eax
        jz L_405dc3
        dec eax
        jz L_405d91
        sub eax, 0x6
        jnz L_406909
        call dword ptr [time_now]
        cmp eax, dword ptr [ebx + 0x10]
        jc L_406909
        mov ecx, dword ptr [ebx + 0x14]
        push ecx
        call dword ptr [timer_delete]
        mov edx, dword ptr [ebx]
        xor edi, edi
        mov dword ptr [ebx + 0x14], edi
        add esp, 0x4
        mov eax, dword ptr [edx + 0xc]
        mov edx, dword ptr [eax + 0x14]
        cmp edx, edi
        jz L_405d49
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x54]
        mov esi, esp
        mov eax, 0x823
        push edi
        push edx
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x8], ecx
        call dword ptr [message_deliver]
        add esp, 0x14
    L_405d49:
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [esp + 0x3c]
        mov esi, eax
        push ecx
        mov edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [edx + 0x50]
        push eax
        call dword ptr [hit_test_node_404540]
        mov ebx, dword ptr [ebx]
        add esp, 0x8
        cmp ebx, eax
        mov eax, 0x818
        jnz L_405d71
        mov eax, 0x81a
    L_405d71:
        sub esp, 0xc
        mov edx, dword ptr [ebx + 0xc]
        mov ecx, esp
        push 0x0
        push edx
        mov dword ptr [ecx], eax
        mov dword ptr [ecx + 0x4], esi
        mov dword ptr [ecx + 0x8], edi
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_406909
    L_405d91:
        push 0x0
        push 0x0
        push 0x843
        push edi
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x14]
        add esp, 0x10
        test eax, eax
        jz L_406909
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x14], 0x0
        jmp L_406911
    L_405dc3:
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [ebx], ebp
        mov dword ptr [esp + 0x38], eax
        or esi, 0xffffffff
        mov dword ptr [ebp + 0xc], edi
        mov ecx, dword ptr [ebx]
        and al, 0x87
        sub esp, 0xc
        mov dword ptr [ebx + 0x18], esi
        mov dword ptr [ebx + 0x1c], esi
        mov dword ptr [ebx + 0x20], esi
        mov dword ptr [ebx + 0x24], esi
        mov dword ptr [ebx + 0x8], eax
        mov esi, esp
        mov eax, 0x818
        xor edx, edx
        mov dword ptr [esi], eax
        push edx
        push edi
        mov dword ptr [ebx + 0x14], edx
        mov dword ptr [esi + 0x4], ecx
        mov dword ptr [ebx + 0xc], edx
        mov dword ptr [esi + 0x8], edx
        call dword ptr [message_deliver]
        mov eax, dword ptr [esp + 0x5c]
        add esp, 0x14
        test al, 0x78
        jnz L_405e19
        or eax, 0x410
        jmp L_405e1d
    L_405e19:
        mov eax, dword ptr [esp + 0x38]
    L_405e1d:
        test al, 0x10
        jz L_405e44
        mov esi, dword ptr [ebx + 0x8]
        or esi, 0x10
        test ah, 0x1
        mov dword ptr [ebx + 0x8], esi
        mov ecx, esi
        jz L_405e37
        or ch, 0x1
        mov dword ptr [ebx + 0x8], ecx
    L_405e37:
        test ah, 0x4
        jz L_405e9e
        mov eax, dword ptr [ebx + 0x8]
        or ah, 0x4
        jmp L_405e9b
    L_405e44:
        test al, 0x8
        jz L_405e87
        mov eax, dword ptr [ebx + 0x8]
        mov ecx, dword ptr [ebx]
        or al, 0x8
        sub esp, 0xc
        mov dword ptr [ebx + 0x8], eax
        mov esi, esp
        mov eax, 0x846
        mov edx, 0x1
        mov dword ptr [esi], eax
        push 0x0
        push edi
        mov dword ptr [esi + 0x4], ecx
        mov dword ptr [esi + 0x8], edx
        call dword ptr [message_deliver]
        add esp, 0x14
        xor eax, eax
        mov dword ptr [ebx + 0xc8], eax
        mov dword ptr [ebx + 0xcc], eax
        jmp L_40690d
    L_405e87:
        test al, 0x20
        jz L_405e92
        mov eax, dword ptr [ebx + 0x8]
        or al, 0x20
        jmp L_405e9b
    L_405e92:
        test al, 0x40
        jz L_405e9e
        mov eax, dword ptr [ebx + 0x8]
        or al, 0x40
    L_405e9b:
        mov dword ptr [ebx + 0x8], eax
    L_405e9e:
        xor eax, eax
        mov dword ptr [ebx + 0xc8], eax
        mov dword ptr [ebx + 0xcc], eax
        jmp L_40690d
    L_405eb1:
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x28], esi
        or ah, 0x8
        mov ecx, 0x831
        mov dword ptr [ebx + 0x8], eax
        mov eax, dword ptr [esp + 0x48]
    L_405ec7:
        sub esp, 0xc
        mov edx, esp
        push 0x0
        mov dword ptr [edx], ecx
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [edi + 0x14]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_406911
    L_405ee7:
        mov eax, esi
        sub eax, 0x814
        jz L_405fe6
        dec eax
        jz L_405f53
        dec eax
        jnz L_406909
        mov ecx, dword ptr [ebx]
        test byte ptr [ecx + 0x4c], 0x1
        jnz L_406909
        test byte ptr [ebx + 0x8], 0x1
        jz L_405f2e
        sub esp, 0xc
        mov eax, 0x81a
        mov edx, esp
        xor ecx, ecx
        push ecx
        push edi
        mov dword ptr [edx], eax
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ecx
        call dword ptr [message_deliver]
        add esp, 0x14
    L_405f2e:
        mov eax, dword ptr [ebx + 0x8]
        test ah, 0x10
        jz L_406909
        test ah, 0x8
        jnz L_406909
        mov eax, dword ptr [ebx]
        push eax
        call dword ptr [message_813_if_changed_404360]
        add esp, 0x4
        jmp L_406911
    L_405f53:
        test byte ptr [ebx + 0x8], 0x80
        jz L_405f63
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_405f63:
        mov ebx, dword ptr [esp + 0x3c]
        mov ecx, dword ptr [ebx + 0x8]
        mov eax, dword ptr [ecx]
        sub eax, 0x5
        jz L_405fca
        dec eax
        jz L_405fae
        mov edx, dword ptr [ebp + 0xc]
        mov edx, dword ptr [edx + 0x14]
        test edx, edx
        jz L_406909
        sub esp, 0xc
        mov dword ptr [esp + 0x34], esi
        mov eax, dword ptr [esp + 0x54]
        mov esi, esp
        mov ecx, 0x82e
        push ebx
        mov dword ptr [esi], ecx
        push edx
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x8], eax
        call dword ptr [message_deliver]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_405fae:
        mov eax, dword ptr [esp + 0x48]
        mov ecx, dword ptr [esp + 0x44]
        push eax
        push ecx
        push ebx
        push edi
        call dword ptr [message_82b_819_dispatch_405890]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_405fca:
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [esp + 0x44]
        push edx
        push eax
        push ebx
        push edi
        call dword ptr [message_82b_81a_dispatch_405a80]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_405fe6:
        mov eax, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x28], esi
        and ah, 0xf7
        mov ecx, 0x832
        mov dword ptr [ebx + 0x8], eax
        mov eax, dword ptr [esp + 0x48]
        jmp L_405ec7
    L_406001:
        mov ecx, dword ptr [ebx]
        test byte ptr [ecx + 0x4c], 0x1
        jnz L_406909
        mov eax, dword ptr [ebx + 0x8]
        test ah, 0x10
        jz L_406024
        test ah, 0x8
        jz L_406024
        push 0x1
        call dword ptr [message_deliver_814_404300]
        add esp, 0x4
    L_406024:
        mov ebx, dword ptr [ebx + 0x8]
        test bl, 0x2
        jz L_406050
        xor ecx, ecx
        mov eax, 0x818
        sub esp, 0xc
    L_406036:
        mov edx, esp
        push 0x0
        push edi
        mov dword ptr [edx], eax
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ecx
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_406911
    L_406050:
        test bl, 0x10
        jz L_406909
        test bh, 0x4
        jz L_406909
        test bl, 0x4
        jz L_406909
        push 0x1
        call dword ptr [message_deliver_814_404300]
        xor ecx, ecx
        mov eax, 0x818
        sub esp, 0x8
        jmp L_406036
    L_40607e:
        lea eax, dword ptr [esi - 0x818]
        cmp eax, 0x9
        ja L_406909
        cmp eax, 0
        je L_406094
        cmp eax, 1
        je L_4060fc
        cmp eax, 2
        je L_40626b
        cmp eax, 3
        je L_406909
        cmp eax, 4
        je L_406909
        cmp eax, 5
        je L_406909
        cmp eax, 6
        je L_406909
        cmp eax, 7
        je L_406340
        cmp eax, 8
        je L_406340
        cmp eax, 9
        je L_406340
        int 3  // Sprungtabelle 0x406938 (10 Einträge), eax vorher geprüft
    L_406094:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        jz L_4060a9
        mov eax, dword ptr [ebx + 0x8]
        and al, 0xfe
        mov dword ptr [ebx + 0x8], eax
        jmp L_406911
    L_4060a9:
        test byte ptr [ebx + 0x8], 0x1
        jnz L_406909
        sub esp, 0xc
        mov eax, 0x819
        mov ecx, esp
        mov esi, 0x1
        push 0x0
        push edi
        mov dword ptr [ecx], eax
        mov dword ptr [ecx + 0x4], ebp
        mov dword ptr [ecx + 0x8], esi
        call dword ptr [message_deliver]
        add esp, 0x8
        mov eax, 0x81a
        mov edx, esp
        push 0x0
        push edi
        mov dword ptr [edx], eax
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], esi
        call dword ptr [message_deliver]
        mov eax, dword ptr [ebx + 0x8]
        add esp, 0x14
        or al, 0x1
        mov dword ptr [ebx + 0x8], eax
        jmp L_40690d
    L_4060fc:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        jz L_40614d
        test byte ptr [ebx + 0x8], 0x4
        jz L_406140
        mov eax, dword ptr [ebp + 0xc]
        mov eax, dword ptr [eax + 0x14]
        test eax, eax
        mov dword ptr [esp + 0x38], eax
        jz L_406140
        mov ecx, dword ptr [ebx]
        sub esp, 0xc
        mov esi, esp
        mov eax, 0x820
        xor edx, edx
        mov dword ptr [esi], eax
        push edx
        mov dword ptr [esi + 0x4], ecx
        mov ecx, dword ptr [esp + 0x48]
        push ecx
        mov dword ptr [esi + 0x8], edx
        call dword ptr [message_deliver]
        mov esi, dword ptr [esp + 0x54]
        add esp, 0x14
    L_406140:
        mov eax, dword ptr [ebx + 0x8]
        and al, 0xfb
        mov dword ptr [ebx + 0x8], eax
        jmp L_406911
    L_40614d:
        mov eax, dword ptr [ebx + 0x8]
        test ah, 0x20
        jz L_4061ea
        mov eax, dword ptr [ebp + 0x50]
        test eax, eax
        jz L_4061ea
        add eax, 0x54
        push eax
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4061ea
        mov edi, dword ptr [esp + 0x2c]
    L_40617a:
        cmp esi, ebp
        jz L_4061d4
        sub esp, 0xc
        mov ecx, dword ptr [esi + 0xc]
        mov edx, esp
        mov eax, 0x82b
        push 0x0
        push ecx
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_deliver]
        add esp, 0x14
        test ah, 0x40
        jnz L_4061d4
        test byte ptr [esi + 0x4c], 0x1
        jnz L_4061d4
        sub esp, 0xc
        mov eax, 0x818
        mov edx, esp
        mov edi, esi
        xor ecx, ecx
        mov dword ptr [edx], eax
        mov eax, dword ptr [esi + 0xc]
        push ecx
        push eax
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [edx + 0x8], ecx
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4061d4:
        mov ecx, dword ptr [ebp + 0x50]
        push esi
        add ecx, 0x54
        push ecx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_40617a
    L_4061ea:
        test byte ptr [ebx + 0x8], 0x4
        jnz L_406909
        mov edx, dword ptr [ebp + 0xc]
        mov esi, dword ptr [edx + 0x14]
        test esi, esi
        jz L_40621e
        mov ecx, dword ptr [ebx]
        sub esp, 0xc
        mov edi, esp
        mov eax, 0x81f
        xor edx, edx
        mov dword ptr [edi], eax
        push edx
        push esi
        mov dword ptr [edi + 0x4], ecx
        mov dword ptr [edi + 0x8], edx
        call dword ptr [message_deliver]
        add esp, 0x14
    L_40621e:
        sub esp, 0xc
        mov edi, dword ptr [esp + 0x44]
        mov ecx, esp
        mov eax, 0x81a
        mov esi, 0x1
        push 0x0
        mov dword ptr [ecx], eax
        push edi
        mov dword ptr [ecx + 0x4], ebp
        mov dword ptr [ecx + 0x8], esi
        call dword ptr [message_deliver]
        add esp, 0x8
        mov eax, 0x818
        mov edx, esp
        push 0x0
        push edi
        mov dword ptr [edx], eax
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], esi
        call dword ptr [message_deliver]
        mov eax, dword ptr [ebx + 0x8]
        add esp, 0x14
        or al, 0x4
        mov dword ptr [ebx + 0x8], eax
        jmp L_406909
    L_40626b:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        mov al, byte ptr [ebx + 0x8]
        jz L_4062bd
        test al, 0x2
        jz L_4062b0
        mov eax, dword ptr [ebp + 0xc]
        mov eax, dword ptr [eax + 0x14]
        test eax, eax
        mov dword ptr [esp + 0x38], eax
        jz L_4062b0
        mov ecx, dword ptr [ebx]
        sub esp, 0xc
        mov esi, esp
        mov eax, 0x822
        xor edx, edx
        mov dword ptr [esi], eax
        push edx
        mov dword ptr [esi + 0x4], ecx
        mov ecx, dword ptr [esp + 0x48]
        push ecx
        mov dword ptr [esi + 0x8], edx
        call dword ptr [message_deliver]
        mov esi, dword ptr [esp + 0x54]
        add esp, 0x14
    L_4062b0:
        mov eax, dword ptr [ebx + 0x8]
        and al, 0xfd
        mov dword ptr [ebx + 0x8], eax
        jmp L_406911
    L_4062bd:
        test al, 0x2
        jnz L_406909
        mov edx, dword ptr [ebp + 0xc]
        mov eax, dword ptr [edx + 0x14]
        test eax, eax
        mov dword ptr [esp + 0x38], eax
        jz L_4062f7
        mov ecx, dword ptr [ebx]
        sub esp, 0xc
        mov esi, esp
        mov eax, 0x821
        xor edx, edx
        mov dword ptr [esi], eax
        mov eax, dword ptr [esp + 0x44]
        push edx
        push eax
        mov dword ptr [esi + 0x4], ecx
        mov dword ptr [esi + 0x8], edx
        call dword ptr [message_deliver]
        add esp, 0x14
    L_4062f7:
        sub esp, 0xc
        mov eax, 0x819
        mov ecx, esp
        mov esi, 0x1
        push 0x0
        push edi
        mov dword ptr [ecx], eax
        mov dword ptr [ecx + 0x4], ebp
        mov dword ptr [ecx + 0x8], esi
        call dword ptr [message_deliver]
        add esp, 0x8
        mov eax, 0x818
        mov edx, esp
        push 0x0
        push edi
        mov dword ptr [edx], eax
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], esi
        call dword ptr [message_deliver]
        mov eax, dword ptr [ebx + 0x8]
        add esp, 0x14
        or al, 0x2
        mov dword ptr [ebx + 0x8], eax
        jmp L_40690d
    L_406340:
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [eax + 0xc]
        mov eax, dword ptr [ecx + 0x14]
        test eax, eax
        jz L_406909
        mov ecx, dword ptr [esp + 0x44]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], esi
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x54]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x48]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_40637b:
        lea eax, dword ptr [esi - 0x823]
        cmp eax, 0x23
        ja L_406909
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_406994]
        cmp ecx, 0
        je L_406647
        cmp ecx, 1
        je L_406651
        cmp ecx, 2
        je L_40650f
        cmp ecx, 3
        je L_40648c
        cmp ecx, 4
        je L_4064f4
        cmp ecx, 5
        je L_406421
        cmp ecx, 6
        je L_406399
        cmp ecx, 7
        je L_40668c
        cmp ecx, 8
        je L_4065ad
        cmp ecx, 9
        je L_406557
        cmp ecx, 10
        je L_40651a
        cmp ecx, 11
        je L_40654a
        cmp ecx, 12
        je L_406909
        int 3  // Sprungtabelle 0x406960 (13 Einträge), ecx vorher geprüft
    L_406399:
        mov ebx, dword ptr [ebx]
        or dword ptr [ebx + 0x4c], 0x1
        call dword ptr [global_5d2224_get]
        cmp ebx, eax
        jnz L_4063b2
        push 0x1
        call dword ptr [message_deliver_814_404300]
        add esp, 0x4
    L_4063b2:
        push 0x0
        push ebx
        push 0x818
        push edi
        call dword ptr [input_dispatch]
        add ebx, 0x54
        push ebx
        call dword ptr [list_is_empty]
        add esp, 0x14
        test eax, eax
        jnz L_406909
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_406909
    L_4063e7:
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x3c]
        mov edx, esp
        mov eax, 0x830
        push 0x0
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0xc]
        push edx
        call dword ptr [message_deliver]
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x1c
        test esi, esi
        jnz L_4063e7
        jmp L_40690d
    L_406421:
        mov ebx, dword ptr [ebx]
        mov eax, dword ptr [ebx + 0x4c]
        add ebx, 0x54
        and al, 0xfe
        push ebx
        mov dword ptr [ebx - 0x8], eax
        call dword ptr [list_is_empty]
        add esp, 0x4
        test eax, eax
        jnz L_406909
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_406909
    L_406452:
        mov edx, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov ecx, esp
        mov eax, 0x82f
        push 0x0
        mov dword ptr [ecx], eax
        mov eax, dword ptr [esp + 0x40]
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [message_deliver]
        push esi
        push ebx
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x1c
        test esi, esi
        jnz L_406452
        jmp L_40690d
    L_40648c:
        mov ebx, dword ptr [ebx]
        fld dword ptr [esp + 0x44]
        fsub dword ptr [ebx + 0x40]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x48]
        fsub dword ptr [ebx + 0x44]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_4064ca
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_406909
    L_4064ca:
        mov ecx, dword ptr [esp + 0x18]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x20]
        mov ebx, esp
        mov eax, 0x82d
        push 0x0
        mov dword ptr [ebx], eax
        push edi
        mov dword ptr [ebx + 0x4], ecx
        mov dword ptr [ebx + 0x8], edx
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_406911
    L_4064f4:
        mov ebx, dword ptr [ebx]
        fld dword ptr [esp + 0x44]
        fadd dword ptr [ebx + 0x40]
        fstp dword ptr [ebx + 0x40]
        fld dword ptr [esp + 0x48]
        fadd dword ptr [ebx + 0x44]
        fstp dword ptr [ebx + 0x44]
        jmp L_406911
    L_40650f:
        mov eax, dword ptr [ebx + 0x8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_40651a:
        call dword ptr [time_now]
        add eax, dword ptr [ebx + 0xc]
        mov dword ptr [ebx + 0x10], eax
        mov eax, dword ptr [ebx + 0x14]
        test eax, eax
        jnz L_406909
        mov edx, dword ptr [esp + 0x3c]
        push 0x1
        push edx
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr [ebx + 0x14], eax
        jmp L_406911
    L_40654a:
        mov eax, dword ptr [esp + 0x48]
        inc eax
        mov dword ptr [ebx + 0xc], eax
        jmp L_406911
    L_406557:
        mov eax, dword ptr [esp + 0x48]
        dec eax
        jz L_406570
        dec eax
        jz L_40656b
        sub eax, 0x2
        jnz L_406578
        add ebx, 0x2c
        jmp L_40657c
    L_40656b:
        add ebx, 0x60
        jmp L_40657c
    L_406570:
        add ebx, 0x94
        jmp L_40657c
    L_406578:
        mov ebx, dword ptr [esp + 0x3c]
    L_40657c:
        xor eax, eax
        cmp ebp, eax
        jz L_40659f
        mov ecx, 0xd
        mov esi, ebp
        mov edi, ebx
        rep movsd
        mov dword ptr [ebx + 0x8], 0x1
        mov dword ptr [ebx + 0xc], eax
        mov dword ptr [ebx + 0x10], eax
        jmp L_406909
    L_40659f:
        mov dword ptr [ebx + 0x8], eax
        mov dword ptr [ebx + 0xc], eax
        mov dword ptr [ebx + 0x10], eax
        jmp L_406911
    L_4065ad:
        xor esi, esi
        cmp ebp, esi
        jnz L_4065db
        mov eax, dword ptr [ebx + 0xcc]
        cmp eax, esi
        jz L_406909
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [ebx + 0xc8], esi
        mov dword ptr [ebx + 0xcc], esi
        jmp L_40690d
    L_4065db:
        mov ecx, dword ptr [esp + 0x38]
        push 0x0
        push 0x0
        push 0x843
        push ecx
        call dword ptr [input_dispatch]
        lea edi, dword ptr [ebx + 0xc8]
        mov ecx, 0x6
        mov esi, ebp
        xor eax, eax
        rep movsd
        mov edi, dword ptr [ebp + 0x4]
        or esi, 0xffffffff
        mov ecx, esi
        mov edx, dword ptr ds:[0x869d3c]
        repne scasb
        not ecx
        push ecx
        push edx
        call dword ptr [heap_alloc]
        mov edx, eax
        mov ecx, esi
        mov dword ptr [ebx + 0xcc], edx
        mov edi, dword ptr [ebp + 0x4]
        xor eax, eax
        add esp, 0x18
        repne scasb
        not ecx
        sub edi, ecx
        mov eax, ecx
        mov esi, edi
        mov edi, edx
        shr ecx, 0x2
        rep movsd
        mov ecx, eax
        and ecx, 0x3
        rep movsb
        jmp L_406909
    L_406647:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [edx + 0x14]
        jmp L_406659
    L_406651:
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [edx + 0xc]
        mov eax, dword ptr [eax + 0x14]
    L_406659:
        test eax, eax
        jz L_406909
        mov edx, dword ptr [esp + 0x44]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], esi
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x54]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x48]
        push ecx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_40668c:
        mov ecx, dword ptr [ebx]
        mov esi, dword ptr [esp + 0x48]
        xor edi, edi
        xor eax, eax
        mov ecx, dword ptr [ecx + 0x4c]
        test cl, 0x1
        jnz L_406909
        mov edx, dword ptr [ebx + 0x8]
        test dl, 0x1
        jz L_4066bd
        lea eax, dword ptr [ebx + 0x2c]
        mov dword ptr [esp + 0x10], 0x3f800000
        mov dword ptr [esp + 0x18], edi
        mov dword ptr [esp + 0x14], edi
    L_4066bd:
        test dl, 0x4
        jz L_4066e8
        cmp dword ptr [ebx + 0x68], edi
        lea eax, dword ptr [ebx + 0x60]
        jnz L_4066d0
        mov esi, dword ptr [ebx + 0x24]
        lea eax, dword ptr [ebx + 0x2c]
    L_4066d0:
        mov dword ptr [esp + 0x10], 0x3f800000
        mov dword ptr [esp + 0x18], 0x1
        mov dword ptr [esp + 0x14], 0x1
    L_4066e8:
        test dl, 0x2
        jz L_406713
        mov edx, dword ptr [ebx + 0x9c]
        lea eax, dword ptr [ebx + 0x94]
        cmp edx, edi
        jnz L_406703
        mov esi, dword ptr [ebx + 0x20]
        lea eax, dword ptr [ebx + 0x2c]
    L_406703:
        mov dword ptr [esp + 0x10], 0x3fa66666
        mov dword ptr [esp + 0x18], edi
        mov dword ptr [esp + 0x14], edi
    L_406713:
        test cl, 0x4
        jnz L_4067c3
        mov edx, esi
        mov dword ptr [esp + 0x24], edi
        shr edx, 0x10
        and edx, 0xff
        mov dword ptr [esp + 0x20], edx
        fild qword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c320]
        call dword ptr [__ftol]
        mov ecx, esi
        xor edx, edx
        shr ecx, 0x8
        and ecx, 0xff
        mov dl, al
        mov dword ptr [esp + 0x20], ecx
        mov dword ptr [esp + 0x24], edi
        fild qword ptr [esp + 0x20]
        mov eax, esi
        shr eax, 0x18
        fmul dword ptr ds:[0x55c320]
        mov dh, al
        shl edx, 0x8
        mov dword ptr [esp + 0x20], edx
        call dword ptr [__ftol]
        mov edx, dword ptr [esp + 0x20]
        and esi, 0xff
        xor edi, edi
        mov dword ptr [esp + 0x20], esi
        mov dword ptr [esp + 0x24], edi
        and eax, 0xff
        fild qword ptr [esp + 0x20]
        or edx, eax
        shl edx, 0x8
        fmul dword ptr ds:[0x55c320]
        mov dword ptr [esp + 0x20], edx
        call dword ptr [__ftol]
        mov edx, dword ptr [esp + 0x20]
        and eax, 0xff
        or edx, eax
        lea eax, dword ptr [ebx + 0x2c]
        mov esi, edx
        mov dword ptr [esp + 0x10], 0x3e99999a
        mov dword ptr [esp + 0x18], edi
        mov dword ptr [esp + 0x14], edi
    L_4067c3:
        cmp dword ptr [eax + 0x8], edi
        jz L_4067f6
        mov ecx, dword ptr [ebx]
        push esi
        push ecx
        fld dword ptr [ecx + 0x48]
        fadd dword ptr ds:[0x55c31c]
        fstp dword ptr [esp]
        fld dword ptr [ecx + 0x44]
        fadd dword ptr [ecx + 0x34]
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [ecx + 0x40]
        fadd dword ptr [ecx + 0x30]
        push ecx
        fstp dword ptr [esp]
        push eax
        push ebp
        call dword ptr [quad_submit_rect_53aeb0]
        add esp, 0x18
    L_4067f6:
        mov eax, dword ptr [ebp + 0x50]
        push eax
        mov ecx, dword ptr [eax + 0x74]
        mov edx, dword ptr [ecx + 0x8]
        call dword ptr [edx + 0x40]
        mov eax, dword ptr [ebx + 0xcc]
        add esp, 0x4
        cmp eax, edi
        jz L_406909
        mov edi, dword ptr [ebx + 0xd8]
        mov dword ptr [esp + 0x24], 0x0
        mov eax, edi
        mov esi, edi
        shr eax, 0x10
        and eax, 0xff
        mov dword ptr [esp + 0x20], eax
        fild qword ptr [esp + 0x20]
        shr esi, 0x18
        fmul dword ptr [esp + 0x10]
        call dword ptr [__ftol]
        cmp eax, 0xff
        mov dword ptr [esp + 0x1c], eax
        jle L_406855
        mov dword ptr [esp + 0x1c], 0xff
    L_406855:
        mov ecx, edi
        mov dword ptr [esp + 0x24], 0x0
        shr ecx, 0x8
        and ecx, 0xff
        mov dword ptr [esp + 0x20], ecx
        fild qword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x10]
        call dword ptr [__ftol]
        cmp eax, 0xff
        mov dword ptr [esp + 0x20], eax
        jle L_40688c
        mov dword ptr [esp + 0x20], 0xff
    L_40688c:
        and edi, 0xff
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x28], edi
        fild qword ptr [esp + 0x28]
        fmul dword ptr [esp + 0x10]
        call dword ptr [__ftol]
        cmp eax, 0xff
        jle L_4068b7
        mov eax, 0xff
    L_4068b7:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [esp + 0x1c]
        shl esi, 0x8
        fld dword ptr [ecx + 0x44]
        fadd dword ptr [ebp + 0x24]
        or esi, edx
        mov edx, dword ptr [esp + 0x20]
        shl esi, 0x8
        fiadd dword ptr [esp + 0x14]
        or esi, edx
        mov edx, dword ptr [ebx + 0xc8]
        shl esi, 0x8
        or esi, eax
        mov eax, dword ptr [ebx + 0xcc]
        push esi
        push 0x3f800000
        push ecx
        fstp dword ptr [esp]
        fld dword ptr [ecx + 0x40]
        fadd dword ptr [ebp + 0x20]
        push ecx
        fiadd dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push eax
        push edx
        push ebp
        call dword ptr [string_draw_minus_scaled_width_5386e0]
        add esp, 0x1c
    L_406909:
        mov edi, dword ptr [esp + 0x38]
    L_40690d:
        mov esi, dword ptr [esp + 0x40]
    L_406911:
        mov edx, dword ptr [esp + 0x3c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x54]
        mov eax, esp
        push edx
        push edi
        mov dword ptr [eax], esi
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], ecx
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
RE_HOOK(0x405c90, entry_c3_message_405c90, "83 ec 24 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0xc4 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. frame_seconds_get, timer_delete, input_device_find_by_mask_5337b0,
// table280_284_clear_533500; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x407060
__declspec(naked) int __cdecl entry_c4_message_407060(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x114
        push ebx
        mov ebx, dword ptr [esp + 0x124]
        push ebp
        push esi
        mov ebp, dword ptr [esp + 0x130]
        push edi
        mov edi, dword ptr [esp + 0x128]
        cmp ebx, 0x82b
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_4073b0
        cmp ebx, 0x82b
        jz L_4073a2
        cmp ebx, 0x817
        ja L_407345
        jz L_407328
        cmp ebx, 0x813
        ja L_4071d4
        jz L_407192
        mov eax, ebx
        dec eax
        jz L_407102
        dec eax
        jz L_4070e2
        sub eax, 0x6
        jnz L_4077eb
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        jmp L_4077eb
    L_4070e2:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_4077eb
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], 0x0
        jmp L_4077eb
    L_407102:
        push 0x2
        call dword ptr [input_device_find_by_mask_5337b0]
        mov edx, dword ptr [esp + 0x13c]
        mov ebx, eax
        mov ecx, 0xd1
        xor eax, eax
        mov edi, esi
        add esp, 0x4
        rep stosd
        mov ecx, dword ptr [esp + 0x128]
        mov dword ptr [esi], ebp
        mov dword ptr [ebp + 0xc], ecx
        mov dword ptr [esi + 0x4], edx
        mov dword ptr [esi + 0x338], 0xffffffff
        mov dword ptr [esi + 0x340], 0xffff0000
        mov dword ptr [esi + 0x33c], 0xffff00ff
        xor edi, edi
    L_40714f:
        push edi
        push ebx
        call dword ptr [table280_284_clear_533500]
        add esp, 0x8
        inc edi
        cmp edi, 0x100
        jl L_40714f
        mov edi, dword ptr [esp + 0x128]
        push 0x1
        push 0x0
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        push 0x0
        push 0x100
        push 0x8a3
        push edi
        mov dword ptr [esi + 0x8], eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_4077e4
    L_407192:
        lea eax, dword ptr [esi + 0x14]
        push 0x100
        add esi, 0x214
        push eax
        push esi
        call dword ptr [strncpy_crt]
        mov eax, dword ptr [esp + 0x144]
        mov edx, esp
        mov ecx, 0x831
        push 0x0
        mov dword ptr [edx], ecx
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [edi + 0x14]
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_4077eb
    L_4071d4:
        mov eax, ebx
        sub eax, 0x814
        jz L_4072e6
        dec eax
        jz L_407208
        dec eax
        jnz L_4077eb
        mov ecx, dword ptr [esi]
        test byte ptr [ecx + 0x4c], 0x1
        jnz L_4077eb
        mov edx, dword ptr [esi + 0x4]
        and edx, 0xfffffffe
        or edx, 0x2
        mov dword ptr [esi + 0x4], edx
        jmp L_4077eb
    L_407208:
        mov esi, dword ptr [esp + 0x12c]
        mov eax, dword ptr [esi + 0x8]
        mov eax, dword ptr [eax]
        sub eax, 0x3
        jz L_4072c1
        sub eax, 0x2
        jz L_40729c
        dec eax
        jz L_407277
        call dword ptr [global_5d2224_get]
        cmp dword ptr [esp + 0x138], eax
        jnz L_4077eb
        mov ecx, dword ptr [ebp + 0xc]
        mov edx, dword ptr [ecx + 0x14]
        test edx, edx
        jz L_4077eb
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x144]
        mov edi, esp
        mov ecx, 0x82e
        push esi
        push edx
        mov dword ptr [edi], ecx
        mov dword ptr [esp + 0x2c], ebx
        mov dword ptr [edi + 0x4], ebp
        mov dword ptr [edi + 0x8], eax
        call dword ptr [message_deliver]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_407277:
        mov edx, dword ptr [esp + 0x138]
        mov eax, dword ptr [esp + 0x134]
        push edx
        push eax
        push esi
        push edi
        call dword ptr [message_82b_815_406a10]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_40729c:
        mov ecx, dword ptr [esp + 0x138]
        mov edx, dword ptr [esp + 0x134]
        push ecx
        push edx
        push esi
        push edi
        call dword ptr [return_zero_53f4f0]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_4072c1:
        mov eax, dword ptr [esp + 0x138]
        mov ecx, dword ptr [esp + 0x134]
        push eax
        push ecx
        push esi
        push edi
        call dword ptr [text_field_keys_406ac0]
        add esp, 0x10
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_4072e6:
        mov eax, dword ptr [esp + 0x134]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x144]
        mov esi, esp
        mov edx, 0x832
        push 0x0
        mov dword ptr [esi], edx
        mov edx, dword ptr [edi + 0x14]
        push edx
        mov dword ptr [esp + 0x2c], ebx
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi + 0x8], ecx
        call dword ptr [message_deliver]
        add esp, 0x14
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_407328:
        mov eax, dword ptr [esi]
        test byte ptr [eax + 0x4c], 0x1
        jnz L_4077eb
        mov ecx, dword ptr [esi + 0x4]
        and ecx, 0xfffffffd
        or ecx, 0x1
        mov dword ptr [esi + 0x4], ecx
        jmp L_4077eb
    L_407345:
        lea eax, dword ptr [ebx - 0x81f]
        cmp eax, 0xb
        ja L_4077eb
        cmp eax, 0
        je L_40735b
        cmp eax, 1
        je L_40735b
        cmp eax, 2
        je L_40735b
        cmp eax, 3
        je L_40735b
        cmp eax, 4
        je L_40735b
        cmp eax, 5
        je L_4077eb
        cmp eax, 6
        je L_4077eb
        cmp eax, 7
        je L_4077eb
        cmp eax, 8
        je L_4077eb
        cmp eax, 9
        je L_4077eb
        cmp eax, 10
        je L_40735b
        cmp eax, 11
        je L_40735b
        int 3  // Sprungtabelle 0x407824 (12 Einträge), eax vorher geprüft
    L_40735b:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0xc]
        mov eax, dword ptr [eax + 0x14]
        test eax, eax
        jz L_4077eb
        mov edx, dword ptr [esp + 0x134]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov edx, dword ptr [esp + 0x144]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x138]
        push ecx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_4073a2:
        mov eax, dword ptr [esi + 0x4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_4073b0:
        lea eax, dword ptr [ebx - 0x82c]
        cmp eax, 0x7e
        ja L_4077eb
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_407890]
        cmp edx, 0
        je L_4075c2
        cmp edx, 1
        je L_407630
        cmp edx, 2
        je L_407651
        cmp edx, 3
        je L_407556
        cmp edx, 4
        je L_4074dc
        cmp edx, 5
        je L_407698
        cmp edx, 6
        je L_4073ce
        cmp edx, 7
        je L_407460
        cmp edx, 8
        je L_40748e
        cmp edx, 9
        je L_40740a
        cmp edx, 10
        je L_407427
        cmp edx, 11
        je L_40744f
        cmp edx, 12
        je L_4074c6
        cmp edx, 13
        je L_4074d1
        cmp edx, 14
        je L_4077eb
        int 3  // Sprungtabelle 0x407854 (15 Einträge), edx vorher geprüft
    L_4073ce:
        xor eax, eax
        mov ecx, 0x40
        lea edi, dword ptr [esi + 0x14]
        mov dword ptr [esi + 0x324], eax
        mov dword ptr [esi + 0x328], eax
        mov dword ptr [esi + 0x330], eax
        mov dword ptr [esi + 0x334], eax
        mov dword ptr [esi + 0x32c], ebp
        rep stosd
        mov ecx, 0x40
        lea edi, dword ptr [esi + 0x114]
        rep stosd
        jmp L_4077eb
    L_40740a:
        mov eax, dword ptr [esi + 0x324]
        mov edx, dword ptr [esp + 0x138]
        mov dword ptr [ebp], eax
        mov ecx, dword ptr [esi + 0x328]
        mov dword ptr [edx], ecx
        jmp L_4077eb
    L_407427:
        mov eax, dword ptr [esp + 0x138]
        mov dword ptr [esi + 0x324], ebp
        cmp eax, -0x1
        jnz L_407444
        mov dword ptr [esi + 0x328], ebp
        jmp L_4077eb
    L_407444:
        mov dword ptr [esi + 0x328], eax
        jmp L_4077eb
    L_40744f:
        mov eax, dword ptr [esi + 0x330]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_407460:
        test ebp, ebp
        jz L_4077eb
        mov eax, dword ptr [esp + 0x138]
        cmp eax, 0x100
        jbe L_40747b
        mov eax, 0x100
    L_40747b:
        add esi, 0x14
        push eax
        push esi
        push ebp
        call dword ptr [strncpy_crt]
        add esp, 0xc
        jmp L_4077eb
    L_40748e:
        push 0x100
        add esi, 0x14
        push ebp
        push esi
        call dword ptr [strncpy_crt]
        mov edi, ebp
        or ecx, 0xffffffff
        xor eax, eax
        push -0x1
        repne scasb
        mov eax, dword ptr [esp + 0x138]
        not ecx
        dec ecx
        push ecx
        push 0x8a7
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_4077eb
    L_4074c6:
        mov dword ptr [esi + 0x314], ebp
        jmp L_4077eb
    L_4074d1:
        mov dword ptr [esi + 0x338], ebp
        jmp L_4077eb
    L_4074dc:
        mov esi, dword ptr [esi]
        or dword ptr [esi + 0x4c], 0x1
        call dword ptr [global_5d2224_get]
        cmp esi, eax
        jnz L_4074f5
        push 0x1
        call dword ptr [message_deliver_814_404300]
        add esp, 0x4
    L_4074f5:
        lea edi, dword ptr [esi + 0x54]
        push edi
        call dword ptr [list_is_empty]
        add esp, 0x4
        test eax, eax
        jnz L_4077eb
        push edi
        mov ebx, 0x830
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4077e4
    L_407521:
        mov edx, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x2c]
        mov ecx, esp
        push 0x0
        mov dword ptr [ecx], ebx
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [message_deliver]
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x1c
        test esi, esi
        jnz L_407521
        jmp L_4077e4
    L_407556:
        mov esi, dword ptr [esi]
        mov edi, dword ptr [esi + 0x4c]
        and edi, 0xfffffffe
        mov dword ptr [esi + 0x4c], edi
        lea edi, dword ptr [esi + 0x54]
        push edi
        call dword ptr [list_is_empty]
        add esp, 0x4
        test eax, eax
        jnz L_4077eb
        push edi
        mov ebx, 0x82f
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4077e4
    L_40758d:
        mov eax, dword ptr [esp + 0x1c]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, esp
        push 0x0
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0xc]
        push edx
        call dword ptr [message_deliver]
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x1c
        test esi, esi
        jnz L_40758d
        jmp L_4077e4
    L_4075c2:
        mov esi, dword ptr [esi]
        fld dword ptr [esp + 0x134]
        fsub dword ptr [esi + 0x40]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x138]
        fsub dword ptr [esi + 0x44]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jz L_407606
        fld dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x40
        jnz L_4077eb
    L_407606:
        mov ecx, dword ptr [esp + 0x14]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x1c]
        mov esi, esp
        mov eax, 0x82d
        push 0x0
        mov dword ptr [esi], eax
        push edi
        mov dword ptr [esi + 0x4], ecx
        mov dword ptr [esi + 0x8], edx
        call dword ptr [message_deliver]
        add esp, 0x14
        jmp L_4077eb
    L_407630:
        mov esi, dword ptr [esi]
        fld dword ptr [esp + 0x134]
        fadd dword ptr [esi + 0x40]
        fstp dword ptr [esi + 0x40]
        fld dword ptr [esp + 0x138]
        fadd dword ptr [esi + 0x44]
        fstp dword ptr [esi + 0x44]
        jmp L_4077eb
    L_407651:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc]
        mov eax, dword ptr [ecx + 0x14]
        test eax, eax
        jz L_4077eb
        mov ecx, dword ptr [esp + 0x134]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x144]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x138]
        push edx
        push eax
        call dword ptr [message_deliver]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    L_407698:
        mov eax, dword ptr [esi]
        mov ebx, dword ptr [esi + 0x338]
        test byte ptr [eax + 0x4c], 0x1
        jnz L_4077e4
        call dword ptr [global_5d2224_get]
        test byte ptr [esi + 0x4], 0x2
        jz L_4076e6
        mov ecx, ebx
        xor edx, edx
        shr ecx, 0x18
        mov eax, ebx
        mov dh, cl
        shr eax, 0x10
        mov ecx, ebx
        shl al, 0x1
        shr ecx, 0x8
        mov dl, al
        shl cl, 0x1
        shl edx, 0x8
        and ecx, 0xff
        or edx, ecx
        shl bl, 0x1
        shl edx, 0x8
        and ebx, 0xff
        or ebx, edx
    L_4076e6:
        mov edx, dword ptr [esi]
        test byte ptr [edx + 0x4c], 0x4
        jnz L_407718
        mov ecx, ebx
        mov eax, ebx
        shr ecx, 0x18
        xor edx, edx
        shr eax, 0x11
        mov dh, cl
        and eax, 0x7f
        mov ecx, ebx
        or eax, edx
        shr ecx, 0x9
        shl eax, 0x8
        and ecx, 0x7f
        or eax, ecx
        shr ebx, 0x1
        shl eax, 0x8
        and ebx, 0x7f
        or ebx, eax
    L_407718:
        mov eax, dword ptr [esp + 0x128]
        lea edx, dword ptr [esp + 0x24]
        push 0x100
        push edx
        push 0x8a4
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x24]
        fld dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        mov ecx, dword ptr [eax + 0x48]
        push ebx
        push ecx
        push ecx
        fadd dword ptr [ebp + 0x24]
        fstp dword ptr [esp]
        fld dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        mov eax, dword ptr [esi + 0x314]
        push ecx
        fadd dword ptr [ebp + 0x20]
        fstp dword ptr [esp]
        push edx
        push eax
        push ebp
        call dword ptr [string_draw_5386a0]
        add esp, 0x1c
        call dword ptr [global_5d2224_get]
        cmp dword ptr [esi], eax
        jnz L_4077e4
        fld dword ptr [esi + 0xc]
        fadd st, st
        call dword ptr [__ftol]
        test al, 0x1
        jnz L_4077e4
        mov eax, dword ptr [esi + 0x324]
        cmp eax, 0x100
        jge L_4077e4
        mov edx, dword ptr [esi + 0x314]
        lea ecx, dword ptr [esp + 0x24]
        push eax
        push ecx
        push edx
        call dword ptr [char_table_sum_5384f0]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esi]
        add esp, 0xc
        mov edx, dword ptr [esi + 0x314]
        fld dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        mov ecx, dword ptr [eax + 0x48]
        push ebx
        push ecx
        push ecx
        fadd dword ptr [ebp + 0x24]
        fstp dword ptr [esp]
        fld dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        fiadd dword ptr [esp + 0x1c]
        push ecx
        fadd dword ptr [ebp + 0x20]
        fstp dword ptr [esp]
        push 0x561040
        push edx
        push ebp
        call dword ptr [string_draw_5386a0]
        add esp, 0x1c
    L_4077e4:
        mov ebx, dword ptr [esp + 0x130]
    L_4077eb:
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x144]
        mov eax, esp
        mov edx, dword ptr [esp + 0x138]
        push edx
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x138]
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x114
        ret
    }
}
RE_HOOK(0x407060, entry_c4_message_407060, "81 ec 14 01 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xe5 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. global_5b7b3c_get, pow_path_by_unit_type_49b850, sub_402450, file_load_dispatch_545ca0; Texte
// "manims", "EXPORT/Pows/TChild1MAnims.po"; 7 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x40a2b0
__declspec(naked) int __cdecl entry_e5_message_40a2b0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x58
        push ebx
        mov ebx, dword ptr [esp + 0x60]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0x78]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x74]
        cmp eax, 0x23c
        ja L_40af96
        cmp eax, 0x23c
        jz L_40aead
        cmp eax, 0x215
        ja L_40a87f
        jz L_40a844
        cmp eax, 0x30
        ja L_40a71a
        jz L_40a6f7
        dec eax
        cmp eax, 0x2e
        ja L_40b7b6
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_40b800]
        cmp ecx, 0
        je L_40a318
        cmp ecx, 1
        je L_40a514
        cmp ecx, 2
        je L_40a5e9
        cmp ecx, 3
        je L_40a649
        cmp ecx, 4
        je L_40b7b6
        int 3  // Sprungtabelle 0x40b7ec (5 Einträge), ecx vorher geprüft
    L_40a318:
        mov ebx, dword ptr [esp + 0x7c]
        xor ebp, ebp
        mov dword ptr [esi + 0x26c], edi
        mov dword ptr [esi + 0x27c], ebp
        mov dword ptr [esi + 0x278], ebp
        mov eax, dword ptr [ebx]
        lea ecx, dword ptr [eax - 0x6e]
        cmp ecx, 0x20
        ja L_40a391
        xor edx, edx
        mov dl, byte ptr [ecx + re_sw_40b840]
        cmp edx, 0
        je L_40a349
        cmp edx, 1
        je L_40a377
        cmp edx, 2
        je L_40a384
        cmp edx, 3
        je L_40a391
        int 3  // Sprungtabelle 0x40b830 (4 Einträge), edx vorher geprüft
    L_40a349:
        mov edi, dword ptr [ebx]
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        push 0x561120
        shl ecx, 0x3
        sub ecx, edi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_40a36f
        push 0x56111c
        push edi
        jmp L_40a39d
    L_40a36f:
        push 0x561118
        push edi
        jmp L_40a39d
    L_40a377:
        push 0x561120
        push 0x561118
        push eax
        jmp L_40a39d
    L_40a384:
        push 0x561120
        push 0x5b188c
        push eax
        jmp L_40a39d
    L_40a391:
        push 0x561120
        push 0x561118
        push 0x6e
    L_40a39d:
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        mov edi, eax
        mov eax, dword ptr [ebx]
        add esp, 0xc
        cmp eax, 0x8e
        mov eax, dword ptr [edx + 0xa4]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        jnz L_40a3cf
        call dword ptr [sub_402450]
        push eax
        push 0x5610f8
        jmp L_40a3da
    L_40a3cf:
        call dword ptr [sub_402450]
        push eax
        push 0x5610d8
    L_40a3da:
        push edi
        call dword ptr [file_load_dispatch_545ca0]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x3c]
        lea edx, dword ptr [ebx + 0x8]
        rep stosd
        mov eax, dword ptr [edx]
        add esp, 0x14
        mov dword ptr [esp + 0x28], eax
        lea eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [edx + 0x4]
        push ebp
        push ebp
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [edx + 0x8]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x38], edx
        push eax
        fld dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push ebp
        push ecx
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        fstp dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x3f4ccccd
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_40a480
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_40a480:
        mov eax, dword ptr [esp + 0x6c]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_40a4a5
        or dword ptr [eax + 0xc], 0x8000000
    L_40a4a5:
        mov ecx, dword ptr [esi + 0x270]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        lea eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x1c], 0x0
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f800000
        push 0x3f19999a
        push 0x6f7
        push edi
        push 0x6
        mov dword ptr [esp + 0x48], 0xbf800000
        call dword ptr [entry_create_493ca0]
        mov dword ptr [esi + 0x280], eax
        mov eax, dword ptr [ebx]
        add esp, 0x34
        sub eax, 0x85
        jz L_40b7b6
        sub eax, 0x6
        jz L_40b7b6
        or dword ptr [esi + 0x28], 0x40000
        jmp L_40b7b6
    L_40a514:
        mov eax, dword ptr [esi + 0x1f8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_40a52f
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_40a52f:
        mov eax, dword ptr [esi + 0x280]
        cmp eax, ebp
        jz L_40a542
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_40a542:
        mov eax, dword ptr [esi + 0x1ac]
        cmp eax, ebp
        jz L_40a55b
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_40a55b:
        mov ecx, dword ptr [esi + 0xac]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push edx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0xb0]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ecx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_40a59d
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40a59d:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x26c]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_40b7b6
    L_40a5be:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_40a5be
        jmp L_40b7b6
    L_40a5e9:
        cmp dword ptr [edi + 0x10], 0x3
        jnz L_40b7b6
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x10]
        push 0x0
        push ecx
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        mov edx, dword ptr [edi + 0x8]
        add esp, 0x8
        push eax
        mov eax, dword ptr [edx + 0x10]
        push eax
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x10
        jmp L_40b7b6
    L_40a649:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40a6ea
        cmp eax, 0x9
        jz L_40a6ea
        mov ecx, dword ptr [esp + 0x7c]
        xor ebp, ebp
        push ebp
        push ebp
        mov edx, dword ptr [ecx + 0x8]
        push 0x118
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edi, eax
        mov edx, dword ptr [ecx + 0x14]
        push ebp
        push edx
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_40a6af
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a6af:
        cmp edi, ebp
        jz L_40aca5
        cmp eax, ebp
        jz L_40aca5
        mov eax, dword ptr [eax + 0x18]
        mov ecx, dword ptr [edi + 0x14]
        test eax, ecx
        jz L_40aca5
        mov ecx, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [ecx + 0x9c]
        fnstsw ax
        test ah, 0x41
        jz L_40aca5
    L_40a6ea:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a6f7:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40a6ea
        cmp eax, 0x9
        jz L_40a6ea
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a71a:
        cmp eax, 0x213
        ja L_40a828
        jz L_40a7d1
        cmp eax, 0x35
        jz L_40a749
        cmp eax, 0x118
        jnz L_40b7b6
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a749:
        mov eax, dword ptr [edi + 0x8]
        dec eax
        jz L_40a77f
        dec eax
        jnz L_40b7b6
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0x7c]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [edi + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a77f:
        fld dword ptr [edi + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0x7c]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov edx, dword ptr [esi + 0x88]
        push edx
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a7d1:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_40a808
        cmp eax, 0x8
        jz L_40a808
        mov eax, dword ptr [esi + 0x7c]
        push esi
        test eax, eax
        push ebx
        jnz L_40a7f7
        mov eax, dword ptr [esp + 0x84]
        push eax
        push edi
        call dword ptr [unit_command_update_424f70]
        jmp L_40a805
    L_40a7f7:
        mov ecx, dword ptr [esp + 0x84]
        push ecx
        push edi
        call dword ptr [unit_order_step_41fce0]
    L_40a805:
        add esp, 0x10
    L_40a808:
        cmp dword ptr [esi + 0x3c], 0x9
        jnz L_40b7b6
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push ebx
        call dword ptr [timer_wrap_420920]
        add esp, 0xc
        jmp L_40b7b6
    L_40a828:
        cmp eax, 0x214
        jnz L_40b7b6
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a844:
        cmp dword ptr [esi + 0x3c], 0x9
        jz L_40a86a
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        push esi
        push eax
        push ebx
        mov dword ptr [esi + 0x270], eax
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0x1c
    L_40a86a:
        mov eax, dword ptr [esi + 0x270]
        push eax
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_40b7b6
    L_40a87f:
        add eax, 0xfffffdea
        cmp eax, 0xa
        ja L_40b7b6
        cmp eax, 0
        je L_40a894
        cmp eax, 1
        je L_40b7b6
        cmp eax, 2
        je L_40a8a5
        cmp eax, 3
        je L_40a8ea
        cmp eax, 4
        je L_40a8c9
        cmp eax, 5
        je L_40b7b6
        cmp eax, 6
        je L_40ac90
        cmp eax, 7
        je L_40b7b6
        cmp eax, 8
        je L_40acaf
        cmp eax, 9
        je L_40ae4e
        cmp eax, 10
        je L_40ae97
        int 3  // Sprungtabelle 0x40b864 (11 Einträge), eax vorher geprüft
    L_40a894:
        push esi
        call dword ptr [list_pick_first_41b830]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a8a5:
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov eax, dword ptr [edx]
        mov dword ptr [edi], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [edi + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [edi + 0x8], edx
        jmp L_40b7b6
    L_40a8c9:
        test byte ptr [esi + 0x28], 0x10
        jnz L_40a6ea
        test dword ptr [esi + 0x2c], 0x10000
        jnz L_40a6ea
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40a8ea:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        cmp eax, 0x6
        mov dword ptr [esi + 0x6c], 0x1
        jz L_40a904
        cmp eax, 0x7
        jnz L_40aa0b
    L_40a904:
        mov ebx, dword ptr [esp + 0x7c]
        cmp ebx, ebp
        jz L_40aa0f
        cmp dword ptr [ebx + 0x8], 0x1
        jnz L_40a935
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [ebx + 0xc]
        push ebp
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x414
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40a935:
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_40aa0f
        mov eax, 0x8
        push ebp
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x38], eax
        push ebp
        mov edx, dword ptr [ecx + 0xc8]
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x10]
        push ebp
        push ecx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x20
        cmp eax, ebp
        jz L_40a9c7
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40a9c7:
        mov eax, dword ptr [esi + 0x280]
        cmp eax, ebp
        jz L_40a9e0
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x280], ebp
    L_40a9e0:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x4
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
        jmp L_40aa0f
    L_40aa0b:
        mov ebx, dword ptr [esp + 0x7c]
    L_40aa0f:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_40b7b6
        cmp eax, 0x7
        jz L_40b7b6
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        cmp ebx, ebp
        jz L_40ac44
        mov eax, dword ptr [ebx + 0x8]
        mov edi, 0x1
        cmp eax, edi
        jnz L_40aa69
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [ebx + 0xc]
        push ebp
        push ecx
        mov eax, dword ptr [edx + 0xcc]
        push 0x414
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40aa69:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_40aa7a
        mov ecx, dword ptr [esi + 0x38]
        mov edx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x40], ecx
        mov dword ptr [esi + 0x44], edx
    L_40aa7a:
        cmp dword ptr [esi + 0x38], edi
        jnz L_40aa84
        cmp dword ptr [esi + 0x3c], edi
        jz L_40aa87
    L_40aa84:
        mov dword ptr [esi + 0x48], ebp
    L_40aa87:
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [ebx + 0xc]
        fstp dword ptr [edi]
        fld dword ptr [ebx + 0x10]
        fstp dword ptr [esi + 0x5c]
        push edi
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_40aadc
        mov word ptr [esi + 0x54], 0x1
        jmp L_40aae0
    L_40aadc:
        mov word ptr [esi + 0x54], bp
    L_40aae0:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_40abde
        mov eax, 0x8
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc4], ebp
        push ebp
        push ebp
        mov ecx, dword ptr [eax + 0xc8]
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov eax, dword ptr [edx + 0x10]
        push ebp
        push eax
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x20
        cmp eax, ebp
        jz L_40ab9a
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40ab9a:
        mov eax, dword ptr [esi + 0x280]
        cmp eax, ebp
        jz L_40abb3
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x280], ebp
    L_40abb3:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x4
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
        jmp L_40ac2f
    L_40abde:
        mov eax, dword ptr [ebx + 0x34]
        test ah, 0x8
        jnz L_40ac2f
        test ah, 0x2
        jz L_40ac2f
        fld dword ptr [ebx]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_40ac04
        mov eax, 0x6
    L_40ac04:
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        push ebp
        mov ecx, dword ptr [eax + 0xc8]
        push ebp
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40ac2f:
        mov edx, dword ptr [esi + 0x270]
        mov eax, dword ptr [esp + 0x6c]
        push esi
        push edx
        push eax
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
    L_40ac44:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, 0x100
        test eax, edi
        jnz L_40b7b6
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_40b7b6
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, edi
        mov dword ptr [esi + 0x2c], eax
        jmp L_40b7b6
    L_40ac90:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_40a6ea
        cmp esi, 0x9
        jz L_40a6ea
    L_40aca5:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40acaf:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        mov ecx, dword ptr [esi + 0x64]
        and ecx, 0x3
        cmp ecx, edi
        jnz L_40acd9
        push esi
        call dword ptr [move_value_42b260]
        jmp L_40b7b3
    L_40acd9:
        cmp eax, 0xf
        jz L_40b7b6
        test byte ptr [esi + 0x28], 0x10
        jnz L_40b7b6
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_40ad67
        cmp eax, 0
        je L_40ad53
        cmp eax, 1
        je L_40ad67
        cmp eax, 2
        je L_40ad3c
        cmp eax, 3
        je L_40ad09
        int 3  // Sprungtabelle 0x40b890 (4 Einträge), eax vorher geprüft
    L_40ad09:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_40ad67
    L_40ad3c:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_40ad64
    L_40ad53:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_40ad64:
        fstp dword ptr [eax + 0x44]
    L_40ad67:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0xc4], ebp
        and al, 0xfc
        mov dword ptr [esi + 0xc0], ebp
        or eax, edi
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0xe8], ebp
        ja L_40ae29
        cmp eax, 0
        je L_40ae0a
        cmp eax, 1
        je L_40ae01
        cmp eax, 2
        je L_40ade3
        cmp eax, 3
        je L_40ad9d
        int 3  // Sprungtabelle 0x40b8a0 (4 Einträge), eax vorher geprüft
    L_40ad9d:
        mov eax, 0x11
        push esi
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push ebx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        call dword ptr [unit_anim_state_update_4213a0]
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        jmp L_40ae26
    L_40ade3:
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        jmp L_40ae26
    L_40ae01:
        mov dword ptr [esi + 0x68], 0x3f800000
        jmp L_40ae29
    L_40ae0a:
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
    L_40ae26:
        fstp dword ptr [eax + 0x44]
    L_40ae29:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x80000
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_40b7b6
    L_40ae4e:
        xor ebp, ebp
        xor eax, eax
        cmp edi, ebp
        mov dword ptr [esi + 0xec], edi
        jle L_40b7b6
        mov ecx, dword ptr [esp + 0x7c]
        lea edx, dword ptr [esi + 0xf8]
    L_40ae6a:
        cmp eax, 0x8
        jge L_40b7b6
        mov esi, ecx
        mov ebx, edx
        inc eax
        add ecx, 0xc
        mov ebp, dword ptr [esi]
        add edx, 0xc
        mov dword ptr [ebx], ebp
        cmp eax, edi
        mov ebp, dword ptr [esi + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov esi, dword ptr [esi + 0x8]
        mov dword ptr [ebx + 0x8], esi
        jl L_40ae6a
        jmp L_40b7b6
    L_40ae97:
        mov ecx, dword ptr [esp + 0x78]
        push ecx
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40aead:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0x78]
        xor ebp, ebp
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x4c], eax
        add eax, 0xd0
        push ebp
        mov dword ptr [esp + 0x4c], eax
        lea eax, dword ptr [esp + 0x2c]
        push eax
        push 0x113
        mov dword ptr [esp + 0x38], edx
        mov dword ptr [esp + 0x34], ebx
        mov dword ptr [esp + 0x5c], 0x1
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_40af8c
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_40af63
        mov eax, dword ptr [edi + 0x10]
        push ebp
        push eax
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_40af63:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x6c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push esi
        push eax
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_40af8c:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40af96:
        cmp eax, 0x26a
        ja L_40b370
        jz L_40b296
        add eax, 0xfffffdbe
        cmp eax, 0x24
        ja L_40b7b6
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_40b8d8]
        cmp ecx, 0
        je L_40b12f
        cmp ecx, 1
        je L_40b1c6
        cmp ecx, 2
        je L_40afc4
        cmp ecx, 3
        je L_40b01d
        cmp ecx, 4
        je L_40b1e3
        cmp ecx, 5
        je L_40a6ea
        cmp ecx, 6
        je L_40b21b
        cmp ecx, 7
        je L_40b226
        cmp ecx, 8
        je L_40b073
        cmp ecx, 9
        je L_40b7b6
        int 3  // Sprungtabelle 0x40b8b0 (10 Einträge), ecx vorher geprüft
    L_40afc4:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_first_atd0_423c80]
        mov ebx, eax
        mov eax, dword ptr [esp + 0x80]
        push eax
        push edi
        push esi
        call dword ptr [list_select_entry_423930]
        mov ecx, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        push ebp
        push ecx
        push esi
        mov edi, eax
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0x1c
        cmp ebx, ebp
        jz L_40b00f
        cmp edi, ebp
        jz L_40b00f
        mov edx, dword ptr [edi + 0x1c]
        mov eax, dword ptr [ebx + 0x1c]
        push edx
        push eax
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
        add esp, 0xc
    L_40b00f:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfe
        mov dword ptr [esi + 0x2c], eax
        jmp L_40b7b6
    L_40b01d:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        push esi
        call dword ptr [clear_fields_424f10]
        mov ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edi
        mov eax, dword ptr [edx + 0xc8]
        push 0x13
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x14
        push edi
        push ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [entity_position_set_497c10]
        add esp, 0xc
        jmp L_40b7b6
    L_40b073:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        cmp eax, 0xf
        jz L_40b7b6
        test byte ptr [esi + 0x28], 0x10
        jnz L_40b7b6
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_40b0b4
        cmp eax, 0x3
        ja L_40b0b4
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_40b0b4:
        xor ebp, ebp
        cmp edi, ebp
        jz L_40b7b6
        push esi
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x6c], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x34]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x3c], 0x3
        mov dword ptr [esp + 0x4c], ecx
        lea ecx, dword ptr [esp + 0x3c]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x54], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x6c], 0x3f800000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x1c
        mov dword ptr [esi + 0xe8], ebp
        jmp L_40b7b6
    L_40b12f:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        test byte ptr [esi + 0x28], 0x1
        jnz L_40b7b6
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        sub edi, 0x3
        jz L_40b183
        dec edi
        jnz L_40b7b6
        mov eax, dword ptr [esi + 0x27c]
        dec eax
        mov dword ptr [esi + 0x27c], eax
        jnz L_40b7b6
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
        jmp L_40b7b6
    L_40b183:
        mov ecx, dword ptr [esi + 0x27c]
        push esi
        inc ecx
        mov dword ptr [esi + 0x27c], ecx
        mov eax, dword ptr [esi + 0x28]
        or al, 0x10
        mov dword ptr [esi + 0x28], eax
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_40b7b6
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        jmp L_40b7b3
    L_40b1c6:
        mov eax, dword ptr [esi + 0x28]
        test edi, edi
        jz L_40b1d8
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
        jmp L_40b7b6
    L_40b1d8:
        and ah, 0xfe
        mov dword ptr [esi + 0x28], eax
        jmp L_40b7b6
    L_40b1e3:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x78]
        add edx, 0x20
        mov ecx, eax
        mov esi, dword ptr [edx]
        mov dword ptr [ecx], esi
        mov esi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], esi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40b21b:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40b226:
        mov eax, dword ptr [esi + 0x280]
        xor ebp, ebp
        cmp edi, ebp
        jz L_40b27a
        cmp eax, ebp
        jnz L_40b7b6
        lea eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f800000
        push 0x3f19999a
        push 0x6f7
        push ecx
        push 0x6
        mov dword ptr [esp + 0x38], ebp
        mov dword ptr [esp + 0x3c], 0xbf800000
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x280], eax
        jmp L_40b7b6
    L_40b27a:
        cmp eax, ebp
        jz L_40b7b6
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x280], ebp
        jmp L_40b7b6
    L_40b296:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        cmp eax, 0xf
        jz L_40b7b6
        test byte ptr [esi + 0x28], 0x10
        jnz L_40b7b6
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_40b2dc
        cmp edi, ebp
        jz L_40b7b6
        cmp eax, 0x1
        jc L_40b7b6
    L_40b2dc:
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_40b2fe
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40b2fe:
        push 0x30
        lea eax, dword ptr [esp + 0x2c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x34]
        push ecx
        push edx
        mov dword ptr [esp + 0x3c], 0x5
        mov dword ptr [esp + 0x64], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x14
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        jz L_40b343
        or eax, 0x100000
        jmp L_40b348
    L_40b343:
        and eax, 0xffefffff
    L_40b348:
        mov dword ptr [esi + 0x28], eax
    L_40b34b:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_40b7b6
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_40b7b6
    L_40b370:
        cmp eax, 0x27e
        ja L_40b6e6
        jz L_40b694
        add eax, 0xfffffd95
        cmp eax, 0x10
        ja L_40b7b6
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_40b914]
        cmp edx, 0
        je L_40b4c8
        cmp edx, 1
        je L_40b418
        cmp edx, 2
        je L_40b54b
        cmp edx, 3
        je L_40b39e
        cmp edx, 4
        je L_40b7b6
        int 3  // Sprungtabelle 0x40b900 (5 Einträge), edx vorher geprüft
    L_40b39e:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        cmp eax, 0xf
        jz L_40b7b6
        test byte ptr [esi + 0x28], 0x10
        jnz L_40b7b6
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x8
        cmp eax, ebp
        jz L_40b3ea
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40b3ea:
        push 0x30
        lea ecx, dword ptr [esp + 0x2c]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x34]
        push edx
        push eax
        mov dword ptr [esp + 0x3c], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_40b7b6
    L_40b418:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        cmp eax, 0xf
        jz L_40b7b6
        test byte ptr [esi + 0x28], 0x10
        jnz L_40b7b6
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [clear_fields_424f10]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_40b46a
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40b46a:
        push 0x30
        lea edx, dword ptr [esp + 0x2c]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0x88]
        add esp, 0xc
        cmp eax, ebp
        mov dword ptr [esp + 0x28], 0xb
        jz L_40b4ab
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x34], 0x1
        mov dword ptr [esp + 0x38], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x3c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x40], eax
        jmp L_40b4af
    L_40b4ab:
        mov dword ptr [esp + 0x34], ebp
    L_40b4af:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x28]
        push ecx
        push edx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
        jmp L_40b34b
    L_40b4c8:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        cmp eax, 0xf
        jz L_40b7b6
        test byte ptr [esi + 0x28], 0x10
        jnz L_40b7b6
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x8
        cmp ecx, 0x5
        jnz L_40b7b6
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_40b533
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_40b533:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        mov dword ptr [esi + 0xe8], 0x0
        jmp L_40b7b6
    L_40b54b:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40b7b6
        cmp eax, 0x9
        jz L_40b7b6
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_40b7b6
        mov edx, dword ptr [esp + 0x7c]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_40b58f
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_40b7b6
    L_40b58f:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0xf
        cmp eax, ebx
        jnz L_40b5af
        fild dword ptr [esp + 0x78]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_40b5af:
        test byte ptr [esi + 0x28], 0x10
        jnz L_40b7b6
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jle L_40b7b6
        mov eax, dword ptr [esp + 0x6c]
        push ebp
        push 0x1
        push 0x21e
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x18
        cmp eax, ebp
        jz L_40b600
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40b600:
        push 0x30
        lea edx, dword ptr [esp + 0x2c]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0x88]
        fild dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x34], 0x11
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x38], ecx
        lea ecx, dword ptr [esp + 0x34]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x5c]
        push ecx
        push eax
        mov dword ptr [esp + 0x44], edx
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x3c], ebx
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x70], edx
        mov dword ptr [esi + 0x74], ebp
        mov dword ptr [esi + 0x38], ebx
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push 0x200
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_40b7b6
    L_40b694:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_40b6b6
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_40b6b6:
        mov ecx, dword ptr [esp + 0x7c]
        xor ebp, ebp
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [esi + 0x7c], 0x1
        jmp L_40b7b6
    L_40b6e6:
        cmp eax, 0x27f
        jz L_40b7a6
        cmp eax, 0x41a
        jz L_40b78b
        cmp eax, 0xc15
        jnz L_40b7b6
        lea edx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x1c]
        push edx
        lea ecx, dword ptr [edi + 0x50]
        push eax
        push ecx
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x2c], 0xbf800000
        mov dword ptr [esp + 0x30], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        add edi, 0x44
        push edi
        push esi
        call dword ptr [raise_to_ground_42aca0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x24]
        push edx
        push edi
        mov ecx, dword ptr [eax + 0xc8]
        push 0x14
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esp + 0x34]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x54
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0x270]
        push edx
        push esi
        call dword ptr [yaw_sincos_set_420980]
        add esp, 0x2c
        jmp L_40b7b6
    L_40b78b:
        mov eax, dword ptr [esp + 0x7c]
        test eax, eax
        jz L_40b7b6
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push eax
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_40b7b6
    L_40b7a6:
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
    L_40b7b3:
        add esp, 0x4
    L_40b7b6:
        mov eax, dword ptr [esp + 0x74]
        mov ecx, dword ptr [esp + 0x78]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x88]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x7c]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x7c]
        push edx
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    }
}
RE_HOOK(0x40a2b0, entry_e5_message_40a2b0, "83 ec 58 53 8b 5c 24 60");

// Nachrichtenfunktion des Tabelleneintrags 0xd5 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. sprite_effects_init_408520, fields_clear_409830, pow_path_by_unit_type_49b850, sub_402450;
// Texte "eermanims", "Export/Pows/TMar1Explode.pow"; 8 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x40b930
__declspec(naked) int __cdecl entry_d5_message_40b930(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x94
        push ebx
        mov ebx, dword ptr [esp + 0x9c]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0xb4]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xb0]
        cmp eax, 0x24b
        ja L_40ccf0
        cmp eax, 0x24b
        jz L_40ccb0
        cmp eax, 0x219
        ja L_40c73e
        jz L_40c2a0
        cmp eax, 0x118
        ja L_40bee4
        jz L_40bed3
        dec eax
        cmp eax, 0x34
        ja L_40dcf0
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_40dd54]
        cmp ecx, 0
        je L_40b9a6
        cmp ecx, 1
        je L_40bbcd
        cmp ecx, 2
        je L_40bcd4
        cmp ecx, 3
        je L_40bdff
        cmp ecx, 4
        je L_40bea5
        cmp ecx, 5
        je L_40bd6b
        cmp ecx, 6
        je L_40dcf0
        int 3  // Sprungtabelle 0x40dd38 (7 Einträge), ecx vorher geprüft
    L_40b9a6:
        mov edx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esi + 0x26c], edx
        lea ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [esi + 0x2a8]
        xor ebp, ebp
        push ecx
        push edx
        mov dword ptr [esi + 0x2e0], ebp
        mov dword ptr [esp + 0x2c], 0x1
        mov dword ptr [esp + 0x30], 0xfffff0d9
        mov dword ptr [esp + 0x34], 0x41c80000
        mov dword ptr [esp + 0x38], 0x40a00000
        mov dword ptr [esp + 0x28], 0x5
        mov dword ptr [esp + 0x24], eax
        call dword ptr [sprite_effects_init_408520]
        lea eax, dword ptr [esi + 0x280]
        push eax
        call dword ptr [fields_clear_409830]
        mov ecx, dword ptr [esp + 0xc4]
        mov dword ptr [esi + 0x27c], ebp
        lea edi, dword ptr [esi + 0x1b0]
        mov dword ptr [esi + 0x278], ebp
        mov dword ptr [esi + 0x2e8], ebp
        push 0x5611a8
        mov dword ptr [edi], ebp
        mov edx, dword ptr [ecx]
        push 0x5b188c
        push edx
        call dword ptr [pow_path_by_unit_type_49b850]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea edx, dword ptr [esi + 0x34]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x3
        push edi
        call dword ptr [pow_slots_alloc_458780]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561168
        push ebx
        call dword ptr [file_load_dispatch_545ca0]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x30]
        add esp, 0x14
        rep stosd
        mov eax, dword ptr [esp + 0xb8]
        push 0x5
        add eax, 0x8
        push ebp
        mov dword ptr [esp + 0x30], ebp
        mov dword ptr [esp + 0x34], ebp
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x38], 0x3f800000
        mov dword ptr [esp + 0x24], ecx
        lea ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x40], ebp
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x44], 0x3f4ccccd
        mov dword ptr [esp + 0x30], eax
        push ebp
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c3b4]
        fstp dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x20]
        push ebp
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov ebx, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_40bb2e
        mov dword ptr [eax + 0x8], ebx
        push eax
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_40bb2e:
        mov edi, dword ptr [esp + 0xa8]
        push ebp
        push ebp
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_40bb56
        or dword ptr [eax + 0xc], 0x8000000
    L_40bb56:
        mov ecx, dword ptr [esi + 0x270]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        lea eax, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x1c], 0x0
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f666666
        push 0x3f800000
        push 0x6f7
        push ebx
        push 0x8
        mov dword ptr [esp + 0x48], 0xbf800000
        call dword ptr [entry_create_493ca0]
        push ebp
        push 0xa9
        push 0x23c
        push edi
        mov dword ptr [esi + 0x2e4], eax
        call dword ptr [input_dispatch]
        add esp, 0x44
        push ebp
        push 0xc8
        push 0x23c
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_40dcf0
    L_40bbcd:
        push esi
        call dword ptr [message_1c14_flush_40e0d0]
        mov eax, dword ptr [esi + 0x1f8]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_40bbf1
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_40bbf1:
        mov eax, dword ptr [esi + 0x2e4]
        cmp eax, ebp
        jz L_40bc04
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_40bc04:
        lea ecx, dword ptr [esi + 0x2a8]
        push ecx
        call dword ptr [obj_release_nodes_408730]
        lea edx, dword ptr [esi + 0x1b0]
        push 0x3
        push edx
        call dword ptr [free_array_4588f0]
        lea eax, dword ptr [esi + 0x280]
        push eax
        call dword ptr [obj_free_table_409850]
        mov eax, dword ptr [esi + 0x1ac]
        add esp, 0x10
        cmp eax, ebp
        jz L_40bc46
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_40bc46:
        mov ecx, dword ptr [esi + 0xac]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push edx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0xb0]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ecx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_40bc88
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40bc88:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x26c]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_40dcf0
    L_40bca9:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_40bca9
        jmp L_40dcf0
    L_40bcd4:
        mov eax, dword ptr [edi + 0x10]
        sub eax, 0x3
        jz L_40bd15
        sub eax, 0x2
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esi + 0x270]
        push edi
        push ecx
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        add esi, 0x2a8
        push edx
        push eax
        push esi
        call dword ptr [draw_anchor_quads_4087c0]
        add esp, 0x14
        jmp L_40dcf0
    L_40bd15:
        mov eax, dword ptr [esi + 0x26c]
        push 0x0
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x50]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x54]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        lea eax, dword ptr [esp + 0x50]
        push eax
        fstp dword ptr [esp + 0x5c]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        mov ecx, dword ptr [edi + 0x8]
        add esp, 0x8
        mov edx, dword ptr [ecx + 0x10]
        push eax
        push edx
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x10
        jmp L_40dcf0
    L_40bd6b:
        mov eax, dword ptr [edi + 0x8]
        dec eax
        jz L_40bda7
        dec eax
        jnz L_40dcf0
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0xb8]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [edi + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40bda7:
        fld dword ptr [edi + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0xb8]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov eax, dword ptr [esi + 0x88]
        push eax
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40bdff:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dbff
        cmp eax, 0x9
        jz L_40dbff
        mov ecx, dword ptr [esp + 0xb8]
        xor ebp, ebp
        push ebp
        push ebp
        mov edx, dword ptr [ecx + 0x8]
        push 0x118
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edi, eax
        mov edx, dword ptr [ecx + 0x14]
        push ebp
        push edx
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_40be6b
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40be6b:
        cmp edi, ebp
        jz L_40d671
        cmp eax, ebp
        jz L_40d671
        mov eax, dword ptr [eax + 0x18]
        mov ecx, dword ptr [edi + 0x14]
        test eax, ecx
        jz L_40d671
        mov ecx, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [ecx + 0x9c]
        fnstsw ax
        test ah, 0x41
        jmp L_40dbf9
    L_40bea5:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dbff
        cmp eax, 0x9
        jz L_40dbff
    L_40beba:
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40bed3:
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40bee4:
        add eax, 0xfffffded
        cmp eax, 0x5
        ja L_40dcf0
        cmp eax, 0
        je L_40bef9
        cmp eax, 1
        je L_40c20d
        cmp eax, 2
        je L_40c221
        cmp eax, 3
        je L_40c268
        cmp eax, 4
        je L_40dcf0
        cmp eax, 5
        je L_40c27c
        int 3  // Sprungtabelle 0x40dd8c (6 Einträge), eax vorher geprüft
    L_40bef9:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        cmp eax, 0x9
        jz L_40bf6a
        cmp eax, 0x8
        jz L_40bf6a
        mov eax, dword ptr [esi + 0x7c]
        push esi
        cmp eax, ebp
        push ebx
        jnz L_40bf2f
        mov edx, dword ptr [esp + 0xc0]
        push edx
        push edi
        call dword ptr [unit_command_update_424f70]
        push 0x271
        push esi
        call dword ptr [dispatch_if_no_current_42cb70]
        add esp, 0x18
        jmp L_40bf40
    L_40bf2f:
        mov eax, dword ptr [esp + 0xc0]
        push eax
        push edi
        call dword ptr [unit_order_step_41fce0]
        add esp, 0x10
    L_40bf40:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        push edx
        push eax
        lea eax, dword ptr [esi + 0x2a8]
        push eax
        call dword ptr [state1_forward_409500_408620]
        add esp, 0x10
    L_40bf6a:
        mov eax, dword ptr [esi + 0x1bc]
        mov ebx, 0x1
        cmp eax, ebx
        mov eax, dword ptr [esi + 0x27c]
        jnz L_40c0fb
        cmp eax, ebp
        jnz L_40bfe2
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x1c], 0x18
        add ecx, 0x20
        mov dword ptr [esp + 0x28], 0x7
        mov dword ptr [esp + 0x24], 0x40400000
        lea edi, dword ptr [esi + 0x280]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x2c], edx
        lea edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x34], eax
        push edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x3c], ecx
        call dword ptr [obj_init_from_desc_4098c0]
        mov dword ptr [esi + 0x27c], ebx
        add esp, 0x8
        mov dword ptr [esi + 0x2a4], 0x40400000
        jmp L_40bffb
    L_40bfe2:
        lea edi, dword ptr [esi + 0x280]
        push edi
        call dword ptr [field0_zero_408010]
        add esp, 0x4
        test al, 0x1
        jz L_40bffb
        mov dword ptr [esi + 0x27c], ebp
    L_40bffb:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x58]
        fchs
        fstp dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x54]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x18], 0x0
        mov ecx, dword ptr [eax + 0xc4]
        fadd dword ptr [ecx + 0x54]
        fstp dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [edx + 0x58]
        fstp dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [ecx + 0x5c]
        fstp dword ptr [esp + 0x18]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [edx + 0x54]
        fstp dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ecx + 0x58]
        fstp dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [edx + 0x5c]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x10]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax + 0x28]
        lea eax, dword ptr [esp + 0x10]
        push eax
        push edi
        fstp dword ptr [esp + 0x20]
        call dword ptr [effect_slots28_update_409980]
        add esp, 0x8
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x2a4]
        fst dword ptr [esi + 0x2a4]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_40c1f7
        mov dword ptr [esi + 0x2a4], ebp
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0x20
        push ecx
        push 0x191
        call dword ptr [sound_play_slot_plain_4f4870]
        jmp L_40c1f4
    L_40c0fb:
        cmp eax, ebx
        jnz L_40c1f7
        lea edi, dword ptr [esi + 0x280]
        push edi
        call dword ptr [field4_set_409970]
        push edi
        call dword ptr [field0_zero_408010]
        add esp, 0x8
        test al, 0x1
        jz L_40c138
        mov dword ptr [esi + 0x27c], ebp
        mov eax, dword ptr [esi + 0x1b0]
        push 0x3
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
        jmp L_40dcf0
    L_40c138:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x58]
        fchs
        fstp dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [ecx + 0x54]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x18], 0x0
        mov edx, dword ptr [eax + 0xc4]
        fadd dword ptr [edx + 0x54]
        fstp dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [ecx + 0x58]
        fstp dword ptr [esp + 0x14]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [edx + 0x5c]
        fstp dword ptr [esp + 0x18]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [ecx + 0x54]
        fstp dword ptr [esp + 0x10]
        mov edx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [edx + 0x58]
        lea edx, dword ptr [esp + 0x10]
        push edx
        push edi
        fstp dword ptr [esp + 0x1c]
        mov ecx, dword ptr [eax + 0xc4]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [ecx + 0x5c]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fadd dword ptr [eax + 0x28]
        fstp dword ptr [esp + 0x20]
        call dword ptr [effect_slots28_update_409980]
    L_40c1f4:
        add esp, 0x8
    L_40c1f7:
        mov eax, dword ptr [esi + 0x1b0]
        push 0x3
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
        jmp L_40dcf0
    L_40c20d:
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40c221:
        cmp dword ptr [esi + 0x3c], 0x9
        jz L_40c253
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        push esi
        push eax
        push ebx
        mov dword ptr [esi + 0x270], eax
        call dword ptr [unit_anim_state_update_4213a0]
        lea ecx, dword ptr [esi + 0x280]
        push ecx
        call dword ptr [always_true]
        add esp, 0x20
    L_40c253:
        mov edx, dword ptr [esi + 0x270]
        push edx
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_40dcf0
    L_40c268:
        push esi
        call dword ptr [list_pick_first_41b830]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40c27c:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov edx, dword ptr [ecx]
        mov dword ptr [edi], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edi + 0x8], ecx
        jmp L_40dcf0
    L_40c2a0:
        mov ebx, 0x1
        xor ebp, ebp
        mov dword ptr [esi + 0x6c], ebx
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x3c]
        mov dword ptr [esp + 0x10], ebp
        cmp eax, 0x6
        jz L_40c2c5
        cmp eax, 0x7
        jnz L_40c455
    L_40c2c5:
        mov edi, dword ptr [esp + 0xb8]
        cmp edi, ebp
        jz L_40c45c
        cmp dword ptr [edi + 0x8], ebx
        jnz L_40c2f8
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [edi + 0xc]
        push ebp
        push edx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x414
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40c2f8:
        mov ecx, dword ptr [esi + 0x26c]
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_40c45c
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_40c45c
        mov eax, 0x8
        mov dword ptr [esp + 0x10], ebx
        mov dword ptr [esi + 0x3c], eax
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_class_41fae0]
        add esp, 0x4
        cmp eax, 0x3
        jz L_40c376
        mov ecx, dword ptr [esi + 0x270]
        mov edx, dword ptr [esp + 0xa8]
        push esi
        push ecx
        push edx
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
    L_40c376:
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov eax, dword ptr [edx + 0x10]
        push ebp
        push eax
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2a8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x2e4]
        add esp, 0x30
        cmp eax, ebp
        jz L_40c401
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2e4], ebp
    L_40c401:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x4
        cmp eax, ebp
        jz L_40c429
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40c429:
        mov eax, dword ptr [esi + 0x26c]
        push esi
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov edx, dword ptr [esi + 0x274]
        or edx, 0x40
        mov dword ptr [esi + 0x274], edx
        call dword ptr [effect_spawn_once_40df00]
        add esp, 0x4
        jmp L_40c45c
    L_40c455:
        mov edi, dword ptr [esp + 0xb8]
    L_40c45c:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_40dcf0
        cmp eax, 0x7
        jz L_40dcf0
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp edi, ebp
        jz L_40c6f5
        cmp dword ptr [edi + 0x8], ebx
        jnz L_40c4af
        mov eax, dword ptr [esi + 0x26c]
        add edi, 0xc
        push ebp
        push edi
        mov ecx, dword ptr [eax + 0xcc]
        push 0x414
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40c4af:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_40c4c0
        mov edx, dword ptr [esi + 0x38]
        mov eax, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x40], edx
        mov dword ptr [esi + 0x44], eax
    L_40c4c0:
        cmp dword ptr [esi + 0x38], ebx
        jnz L_40c4ca
        cmp dword ptr [esi + 0x3c], ebx
        jz L_40c4cd
    L_40c4ca:
        mov dword ptr [esi + 0x48], ebp
    L_40c4cd:
        mov ebx, dword ptr [esp + 0xb8]
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [ebx + 0xc]
        fstp dword ptr [edi]
        fld dword ptr [ebx + 0x10]
        fstp dword ptr [esi + 0x5c]
        push edi
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_40c529
        mov word ptr [esi + 0x54], 0x1
        jmp L_40c52d
    L_40c529:
        mov word ptr [esi + 0x54], bp
    L_40c52d:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_40c575
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_40c57f
    L_40c575:
        cmp dword ptr [esp + 0x10], ebp
        jz L_40c675
    L_40c57f:
        mov eax, 0x8
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [ecx + 0xc8]
        push ebp
        push ebp
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x10]
        push ebp
        push ecx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2a8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x2e4]
        add esp, 0x30
        cmp eax, ebp
        jz L_40c621
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2e4], ebp
    L_40c621:
        push esi
        mov dword ptr [esi + 0x1bc], ebp
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x4
        cmp eax, ebp
        jz L_40c649
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40c649:
        mov eax, dword ptr [esi + 0x26c]
        push esi
        mov edi, dword ptr [eax + 0x18]
        and edi, 0xff7fffff
        mov dword ptr [eax + 0x18], edi
        mov edx, dword ptr [esi + 0x274]
        or edx, 0x40
        mov dword ptr [esi + 0x274], edx
        call dword ptr [effect_spawn_once_40df00]
        add esp, 0x4
        jmp L_40c6d6
    L_40c675:
        mov eax, dword ptr [ebx + 0x34]
        test ah, 0x8
        jnz L_40c6d6
        test ah, 0x2
        jz L_40c6d6
        mov eax, dword ptr [ecx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_40c6a6
        fld dword ptr [ebx]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_40c6ab
    L_40c6a6:
        mov eax, 0x6
    L_40c6ab:
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [ecx + 0xc8]
        push ebp
        push ebp
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40c6d6:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esp + 0xa8]
        push esi
        push eax
        push ecx
        call dword ptr [unit_anim_state_update_4213a0]
        push ebx
        push esi
        call dword ptr [low_health_notify_42c760]
        add esp, 0x14
    L_40c6f5:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, 0x100
        test eax, edi
        jnz L_40dcf0
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_40dcf0
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, edi
        jmp L_40dced
    L_40c73e:
        add eax, 0xfffffde6
        cmp eax, 0x2c
        ja L_40dcf0
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_40ddd8]
        cmp ecx, 0
        je L_40beba
        cmp ecx, 1
        je L_40c8b9
        cmp ecx, 2
        je L_40c8db
        cmp ecx, 3
        je L_40ca84
        cmp ecx, 4
        je L_40cc86
        cmp ecx, 5
        je L_40cca2
        cmp ecx, 6
        je L_40c75b
        cmp ecx, 7
        je L_40c774
        cmp ecx, 8
        je L_40d956
        cmp ecx, 9
        je L_40cad0
        cmp ecx, 10
        je L_40cb72
        cmp ecx, 11
        je L_40c85c
        cmp ecx, 12
        je L_40dcf0
        int 3  // Sprungtabelle 0x40dda4 (13 Einträge), ecx vorher geprüft
    L_40c75b:
        push 0x56112c
        call dword ptr [bt_log]
        push edi
        push esi
        call dword ptr [send_113_416750]
        add esp, 0xc
        jmp L_40dcf0
    L_40c774:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0xb4]
        xor ebp, ebp
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x7c], eax
        add eax, 0xd0
        push ebp
        mov dword ptr [esp + 0x7c], eax
        lea eax, dword ptr [esp + 0x5c]
        push eax
        push 0x113
        mov dword ptr [esp + 0x68], edx
        mov dword ptr [esp + 0x64], ebx
        mov dword ptr [esp + 0xa0], ebp
        mov dword ptr [esp + 0x8c], 0x1
        mov dword ptr [esp + 0x90], ebp
        mov dword ptr [esp + 0x94], 0x3f800000
        mov dword ptr [esp + 0x98], ebp
        mov dword ptr [esp + 0x6c], ebp
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x74], ebp
        mov dword ptr [esp + 0x78], ebp
        mov dword ptr [esp + 0x7c], ebp
        mov dword ptr [esp + 0x80], ebp
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_40c84f
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_40c823
        mov eax, dword ptr [edi + 0x10]
        push ebp
        push eax
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_40c823:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0xa8]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push esi
        push eax
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_40c84f:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40c85c:
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_atd0_423c80]
        mov ecx, dword ptr [esp + 0xbc]
        mov edx, dword ptr [esp + 0xb8]
        push ecx
        push edx
        push esi
        mov ebx, eax
        call dword ptr [list_select_entry_423930]
        mov edi, eax
        mov eax, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        push ebp
        push eax
        push esi
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0x1c
        cmp ebx, ebp
        jz L_40c8ae
        cmp edi, ebp
        jz L_40c8ae
        mov ecx, dword ptr [edi + 0x1c]
        mov edx, dword ptr [ebx + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
        add esp, 0xc
    L_40c8ae:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfe
        jmp L_40dced
    L_40c8b9:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_40dbff
        cmp esi, 0x9
        jz L_40dbff
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40c8db:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        mov ecx, dword ptr [esi + 0x64]
        and ecx, 0x3
        cmp ecx, edi
        jnz L_40c908
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        jmp L_40dcf0
    L_40c908:
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_40c996
        cmp eax, 0
        je L_40c982
        cmp eax, 1
        je L_40c996
        cmp eax, 2
        je L_40c96b
        cmp eax, 3
        je L_40c938
        int 3  // Sprungtabelle 0x40de08 (4 Einträge), eax vorher geprüft
    L_40c938:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_40c996
    L_40c96b:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_40c993
    L_40c982:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_40c993:
        fstp dword ptr [eax + 0x44]
    L_40c996:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0xc4], ebp
        and al, 0xfc
        mov dword ptr [esi + 0xc0], ebp
        or eax, edi
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0xe8], ebp
        ja L_40ca79
        cmp eax, 0
        je L_40ca5a
        cmp eax, 1
        je L_40ca48
        cmp eax, 2
        je L_40ca1e
        cmp eax, 3
        je L_40c9cc
        int 3  // Sprungtabelle 0x40de18 (4 Einträge), eax vorher geprüft
    L_40c9cc:
        mov eax, 0x11
        push esi
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push ebx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        call dword ptr [unit_anim_state_update_4213a0]
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [edx + 0xc4]
        push ebp
        push 0x80000
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [eax + 0x44]
        jmp L_40d50d
    L_40ca1e:
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        push ebp
        push 0x80000
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        fstp dword ptr [eax + 0x44]
        jmp L_40d50d
    L_40ca48:
        push ebp
        mov dword ptr [esi + 0x68], 0x3f800000
        push 0x80000
        jmp L_40d50d
    L_40ca5a:
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [eax + 0x44]
    L_40ca79:
        push ebp
        push 0x80000
        jmp L_40d50d
    L_40ca84:
        xor ebp, ebp
        xor eax, eax
        cmp edi, ebp
        mov dword ptr [esi + 0xec], edi
        jle L_40dcf0
        mov ecx, dword ptr [esp + 0xb8]
        add esi, 0xf8
    L_40caa3:
        cmp eax, 0x8
        jge L_40dcf0
        mov edx, ecx
        mov ebx, esi
        inc eax
        add ecx, 0xc
        mov ebp, dword ptr [edx]
        add esi, 0xc
        mov dword ptr [ebx], ebp
        cmp eax, edi
        mov ebp, dword ptr [edx + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ebx + 0x8], edx
        jl L_40caa3
        jmp L_40dcf0
    L_40cad0:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x1
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        mov eax, edi
        add esp, 0x8
        sub eax, 0x3
        jz L_40cb2c
        dec eax
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x2e0]
        dec eax
        mov dword ptr [esi + 0x2e0], eax
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
        jmp L_40dcf0
    L_40cb2c:
        mov ecx, dword ptr [esi + 0x2e0]
        push esi
        inc ecx
        mov dword ptr [esi + 0x2e0], ecx
        mov eax, dword ptr [esi + 0x28]
        or al, 0x10
        mov dword ptr [esi + 0x28], eax
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_40dcf0
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_40dcf0
    L_40cb72:
        mov eax, dword ptr [esp + 0xb8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_40cb8c
        mov eax, dword ptr [esi + 0x28]
        not eax
        shr eax, 0xe
        and eax, 0x1
        jmp L_40cb8e
    L_40cb8c:
        mov eax, edi
    L_40cb8e:
        cmp eax, ebp
        jz L_40cbdf
        mov edi, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        or edi, 0x5000
        mov dword ptr [esi + 0x28], edi
        mov eax, dword ptr [esi + 0x270]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x2000000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x2e4]
        mov dword ptr [esi + 0x68], ebp
    L_40cbc3:
        cmp eax, ebp
        jz L_40dcf0
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2e4], ebp
        jmp L_40dcf0
    L_40cbdf:
        mov edx, dword ptr [esi + 0x28]
        and dh, 0xbf
        or dh, 0x10
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        mov ecx, 0x3f800000
        jz L_40cc16
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_40cc1c
    L_40cc16:
        mov dword ptr [esi + 0x1b8], ecx
    L_40cc1c:
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x3
        ja L_40cc3a
        cmp eax, 0
        je L_40cc33
        cmp eax, 1
        je L_40cc2e
        cmp eax, 2
        je L_40cc2e
        cmp eax, 3
        je L_40cc2e
        int 3  // Sprungtabelle 0x40de28 (4 Einträge), eax vorher geprüft
    L_40cc2e:
        mov dword ptr [esi + 0x68], ecx
        jmp L_40cc3a
    L_40cc33:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_40cc3a:
        cmp dword ptr [esi + 0x2e4], ebp
        jnz L_40dcf0
        lea eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], 0x0
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        push ecx
        mov ecx, dword ptr [esi + 0x270]
        push 0x3f19999a
        push 0x6f7
        push ecx
        push 0x6
        mov dword ptr [esp + 0x3c], 0xbf800000
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x2e4], eax
        jmp L_40dcf0
    L_40cc86:
        mov edx, dword ptr [esp + 0xb4]
        push edx
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40cca2:
        push esi
        call dword ptr [message_1c14_flush_40e0d0]
        add esp, 0x4
        jmp L_40dcf0
    L_40ccb0:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esp + 0xbc]
        mov ecx, dword ptr [esi + 0x26c]
        push eax
        push edi
        mov edx, dword ptr [ecx + 0xc8]
        push 0x13
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_40dcf0
    L_40ccf0:
        cmp eax, 0x271
        ja L_40d52c
        jz L_40d406
        add eax, 0xfffffdb3
        cmp eax, 0x22
        ja L_40dcf0
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_40de6c]
        cmp ecx, 0
        je L_40d275
        cmp ecx, 1
        je L_40dbff
        cmp ecx, 2
        je L_40d3a0
        cmp ecx, 3
        je L_40d3ae
        cmp ecx, 4
        je L_40cca2
        cmp ecx, 5
        je L_40cd1e
        cmp ecx, 6
        je L_40d1ad
        cmp ecx, 7
        je L_40d037
        cmp ecx, 8
        je L_40d120
        cmp ecx, 9
        je L_40ce8a
        cmp ecx, 10
        je L_40cf5b
        cmp ecx, 11
        je L_40d2b5
        cmp ecx, 12
        je L_40dcf0
        int 3  // Sprungtabelle 0x40de38 (13 Einträge), ecx vorher geprüft
    L_40cd1e:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push edi
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x10], eax
        jz L_40dcf0
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_40cd76
        cmp eax, 0x3
        ja L_40cd76
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_40cd76:
        cmp edi, ebp
        jz L_40dcf0
        mov ebx, dword ptr [esp + 0xb8]
        push edi
        push ebx
        push esi
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_40dcf0
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_40cdba
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40cdba:
        push 0x30
        lea eax, dword ptr [esp + 0x5c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x64]
        push ecx
        push edx
        mov dword ptr [esp + 0x6c], 0x1
        mov dword ptr [esp + 0x70], edi
        mov dword ptr [esp + 0x78], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x28]
        and al, 0xfd
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0xd0
        push eax
        call dword ptr [list_first]
        add esp, 0x18
        cmp eax, ebp
        jz L_40ce2c
        lea ecx, dword ptr [esp + 0x98]
        lea edx, dword ptr [esp + 0x4c]
        push ecx
        push edx
        push eax
        call dword ptr [locator_pos_dir_get_423de0]
        add esp, 0xc
        jmp L_40ce49
    L_40ce2c:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x4c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x50], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x54], eax
    L_40ce49:
        lea ecx, dword ptr [esp + 0x1c]
        push ebp
        lea edx, dword ptr [esi + 0x10]
        push ecx
        mov ecx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esp + 0x54]
        push edx
        push eax
        push ecx
        call dword ptr [locator_find_or_default_42d480]
        add esp, 0x14
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_40dcf0
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_40dcf0
    L_40ce8a:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x4
        cmp dword ptr [edx + 0x10], edi
        jz L_40dcf0
        xor ebp, ebp
        cmp edi, ebp
        jz L_40dcf0
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0xc
        cmp eax, ebp
        jz L_40cefc
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40cefc:
        push 0x30
        lea ecx, dword ptr [esp + 0x5c]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x64], 0x6
        push edx
        push eax
        mov dword ptr [esp + 0x70], edi
        mov dword ptr [esp + 0x94], 0x40a00000
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x164], ebp
        mov dword ptr [esi + 0x16c], 0xbf800000
        mov dword ptr [esi + 0xe8], ebp
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_40d012
    L_40cf5b:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [clear_fields_424f10]
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x10
        cmp eax, ebp
        jz L_40cfb3
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40cfb3:
        push 0x30
        lea eax, dword ptr [esp + 0x20]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xc4]
        add esp, 0xc
        cmp eax, ebp
        mov dword ptr [esp + 0x1c], 0xb
        mov dword ptr [esi + 0x1bc], ebp
        jz L_40cffa
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x28], 0x1
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x34], eax
        jmp L_40cffe
    L_40cffa:
        mov dword ptr [esp + 0x28], ebp
    L_40cffe:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x1c]
        push ecx
        push edx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
    L_40d012:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_40dcf0
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_40dcf0
    L_40d037:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_40d07d
        cmp edi, ebp
        jz L_40dcf0
        cmp eax, 0x1
        jc L_40dcf0
    L_40d07d:
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0xc
        cmp eax, ebp
        jz L_40d0a5
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40d0a5:
        push 0x30
        lea eax, dword ptr [esp + 0x5c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x64]
        push ecx
        push edx
        mov dword ptr [esp + 0x6c], 0x5
        mov dword ptr [esp + 0x94], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x28]
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        jz L_40d0f3
        or eax, 0x100000
        jmp L_40d0f8
    L_40d0f3:
        and eax, 0xffefffff
    L_40d0f8:
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x8000000
        mov ecx, dword ptr [eax + 0xcc]
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_40dcf0
    L_40d120:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0xc
        cmp ecx, 0x5
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_40d191
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_40d191:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        xor ebp, ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0xe8], ebp
        jmp L_40dcf0
    L_40d1ad:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_40d1ee
        cmp eax, 0x3
        ja L_40d1ee
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_40d1ee:
        xor ebp, ebp
        cmp edi, ebp
        jz L_40dcf0
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        push esi
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x6c], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x2c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x34], 0x3
        mov dword ptr [esp + 0x44], ecx
        lea ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x4c], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x64], 0x3f800000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x20
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_40dcf0
    L_40d275:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0xb4]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40d2b5:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        push 0xa9
        push esi
        call dword ptr [entry_value_by_id_423be0]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jl L_40dcf0
        push ebp
        push eax
        push 0x246
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp edi, ebp
        jz L_40dcf0
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        push esi
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0xc
        cmp eax, ebp
        jz L_40d33b
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40d33b:
        push 0x30
        lea eax, dword ptr [esp + 0x20]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x28], 0xd
        mov dword ptr [esp + 0x38], ecx
        lea ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x40], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [entry_add_front_49b0c0]
        push ebp
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        push 0x100
        jmp L_40dafe
    L_40d3a0:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40d3ae:
        mov eax, dword ptr [esi + 0x2e4]
        xor ebp, ebp
        cmp edi, ebp
        jz L_40cbc3
        cmp eax, ebp
        jnz L_40dcf0
        lea edx, dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f666666
        push 0x3f800000
        push 0x6f7
        push eax
        push 0x8
        mov dword ptr [esp + 0x38], ebp
        mov dword ptr [esp + 0x3c], 0xbf800000
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x2e4], eax
        jmp L_40dcf0
    L_40d406:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        xor edi, edi
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        mov ecx, dword ptr [esi + 0x26c]
        push 0xf
        push ecx
        call dword ptr [list_find_last_8_49af90]
        add esp, 0xc
        test eax, eax
        jz L_40d454
        mov edi, 0x1
        jmp L_40d45d
    L_40d454:
        push esi
        call dword ptr [list_clear_1f0_42cae0]
        add esp, 0x4
    L_40d45d:
        mov edx, dword ptr [esp + 0xb8]
        mov eax, dword ptr [esp + 0xb4]
        push ebp
        push edx
        push eax
        push esi
        call dword ptr [list_1f0_add_ids_42c960]
        push esi
        call dword ptr [list_first_value_42cac0]
        mov ebx, eax
        add esp, 0x14
        cmp ebx, ebp
        jz L_40dcf0
        push esi
        call dword ptr [reset_state_424f30]
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        add esp, 0x8
        cmp edi, ebp
        jnz L_40d507
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_40d4b6
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40d4b6:
        push 0x30
        lea edx, dword ptr [esp + 0x20]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x28]
        push eax
        push ecx
        mov dword ptr [esp + 0x30], 0xf
        mov dword ptr [esp + 0x34], ebx
        mov dword ptr [esp + 0x3c], ebp
        mov dword ptr [esp + 0x58], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
    L_40d507:
        push ebp
        push 0x100
    L_40d50d:
        mov edx, dword ptr [esi + 0x26c]
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_40dcf0
    L_40d52c:
        cmp eax, 0x27f
        ja L_40db98
        jz L_40db83
        add eax, 0xfffffd8e
        cmp eax, 0xc
        ja L_40dcf0
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_40dea8]
        cmp ecx, 0
        je L_40d80a
        cmp ecx, 1
        je L_40d9c2
        cmp ecx, 2
        je L_40d5e0
        cmp ecx, 3
        je L_40d55a
        cmp ecx, 4
        je L_40db1d
        cmp ecx, 5
        je L_40dcf0
        int 3  // Sprungtabelle 0x40de90 (6 Einträge), ecx vorher geprüft
    L_40d55a:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_40d5ac
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40d5ac:
        push 0x30
        lea eax, dword ptr [esp + 0x5c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x64]
        push ecx
        push edx
        mov dword ptr [esp + 0x6c], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_40dcf0
    L_40d5e0:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        cmp eax, 0xf
        jz L_40dcf0
        cmp edi, 0xd0
        jc L_40d67e
        cmp edi, 0xd1
        ja L_40d67e
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        mov edx, dword ptr [esi + 0x25c]
        shl ecx, 0x3
        sub ecx, edi
        mov dword ptr [esp + 0x10], edx
        fld dword ptr [eax + ecx*4 + 0x44]
        fmul dword ptr ds:[0x55c370]
        fld dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x26c]
        fmul st, st(1)
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [esi + 0x26c]
        fstp st
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_40d668
        mov eax, edx
        mov dword ptr [ecx + 0x84], eax
    L_40d668:
        push esi
        call dword ptr [clear_flag800_42c810]
        add esp, 0x4
    L_40d671:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40d67e:
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        mov ecx, dword ptr [esi + 0x26c]
        push edi
        push ecx
        call dword ptr [list_find_msg_23d_423d50]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x8
        cmp ebx, ebp
        jz L_40dcf0
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        push esi
        call dword ptr [move_value_42b260]
        mov ebx, dword ptr [ebx + 0x1c]
        add esp, 0x8
        sub ebx, 0xc3
        jz L_40d773
        dec ebx
        jnz L_40dcf0
        push esi
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_40d6eb
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40d6eb:
        push 0x30
        lea eax, dword ptr [esp + 0x20]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esp + 0xc4]
        mov dword ptr [esp + 0x28], 0x9
        mov dword ptr [esp + 0x2c], edi
        mov dword ptr [esp + 0x30], ebp
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [ecx + 0x8]
        lea edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x40], ecx
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x50], 0x40000000
        mov dword ptr [esp + 0x4c], edx
        push ecx
    L_40d74d:
        push eax
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_40dcf0
    L_40d773:
        push esi
        call dword ptr [reset_state_424f30]
        mov ebx, dword ptr [esp + 0xbc]
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebp
        jz L_40dcf0
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_40dcf0
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_40d7d5
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40d7d5:
        push 0x30
        lea ecx, dword ptr [esp + 0x20]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x28], 0x9
        mov dword ptr [esp + 0x2c], edi
        mov dword ptr [esp + 0x30], ebx
        mov dword ptr [esp + 0x50], 0x41700000
        push edx
        jmp L_40d74d
    L_40d80a:
        mov ebx, dword ptr [esp + 0xb8]
        xor ebp, ebp
        cmp ebx, ebp
        jz L_40d999
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, 0x1
        add esp, 0x4
        cmp ebx, ecx
        jnz L_40d93f
        cmp eax, ebp
        mov ebx, 0xf
        jz L_40d84e
        cmp dword ptr [eax + 0x8], ebx
        jnz L_40d84e
        cmp dword ptr [eax + 0x14], ecx
        jz L_40dcf0
    L_40d84e:
        push 0x30
        lea edx, dword ptr [esp + 0x20]
        push ebp
        mov dword ptr [esi + 0x7c], ecx
        push edx
        mov dword ptr [esi + 0x1bc], ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x28]
        push eax
        push ecx
        mov dword ptr [esp + 0x30], ebx
        mov dword ptr [esp + 0x34], edi
        mov dword ptr [esp + 0x3c], 0x1
        mov dword ptr [esp + 0x58], 0x40a00000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x14
        mov eax, 0x12
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        jz L_40d8c7
        mov edx, dword ptr [edi]
        mov dword ptr [esp + 0x10], edx
        mov eax, dword ptr [edi + 0x4]
        mov dword ptr [esp + 0x14], eax
        mov ecx, dword ptr [edi + 0x8]
        mov dword ptr [esp + 0x18], ecx
        jmp L_40d8ea
    L_40d8c7:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x54
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_40d8ea:
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x20]
        push ebp
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push 0x1f
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x100
        push 0x283
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x30
        jmp L_40dcf0
    L_40d93f:
        cmp ebx, 0x2
        jnz L_40dcf0
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        add esp, 0x4
        jmp L_40dcf0
    L_40d956:
        mov eax, dword ptr [esp + 0xb8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_40d999
        mov eax, dword ptr [esi + 0x26c]
        mov edi, dword ptr [esi + 0x2a8]
        add esi, 0x2a8
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        push edx
        push eax
        xor eax, eax
        cmp edi, ebp
        setz al
        push eax
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_40dcf0
    L_40d999:
        mov eax, dword ptr [esi + 0x26c]
        add esi, 0x2a8
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push edi
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_40dcf0
    L_40d9c2:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40dcf0
        cmp eax, 0x9
        jz L_40dcf0
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_40dcf0
        mov edx, dword ptr [esp + 0xb8]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_40da09
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_40dcf0
    L_40da09:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0xf
        cmp eax, ebx
        jnz L_40da2f
        fild dword ptr [esp + 0xb4]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40da2f:
        test byte ptr [esi + 0x28], 0x10
        jnz L_40dcf0
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [obj_reset_if_state_40dec0]
        xor ebp, ebp
        add esp, 0x8
        cmp edi, ebp
        jle L_40dcf0
        mov eax, dword ptr [esp + 0xa8]
        push ebp
        push 0x1
        push 0x21e
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x18
        cmp eax, ebp
        jz L_40da89
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40da89:
        push 0x30
        lea edx, dword ptr [esp + 0x20]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0xc4]
        fild dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x28], 0x11
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x2c], ecx
        lea ecx, dword ptr [esp + 0x28]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x50]
        push ecx
        push eax
        mov dword ptr [esp + 0x38], edx
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x1bc], ebp
        push ebp
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x70], edx
        mov dword ptr [esi + 0x74], ebp
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x38], ebx
        push 0x200
    L_40dafe:
        mov eax, dword ptr [esi + 0x26c]
        push 0x283
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_40dcf0
    L_40db1d:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_40db3f
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_40db3f:
        mov ecx, dword ptr [esp + 0xb8]
        xor ebp, ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x7c], 0x1
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push ebx
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x38], ecx
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
        jmp L_40dcf0
    L_40db83:
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        jmp L_40dcf0
    L_40db98:
        cmp eax, 0xc15
        ja L_40dcd5
        jz L_40dc34
        sub eax, 0x41a
        jz L_40dc0f
        sub eax, 0xc
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40d671
        cmp eax, 0x9
        jz L_40d671
        mov eax, dword ptr [esp + 0xb4]
        test eax, eax
        jz L_40d671
        mov edx, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        push eax
        push 0x561128
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
    L_40dbf9:
        jz L_40d671
    L_40dbff:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_40dc0f:
        mov eax, dword ptr [esp + 0xb8]
        test eax, eax
        jz L_40dcf0
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push eax
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_40dcf0
    L_40dc34:
        lea edx, dword ptr [esp + 0x4c]
        lea eax, dword ptr [esp + 0x10]
        push edx
        lea ecx, dword ptr [edi + 0x50]
        push eax
        push ecx
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x20], 0xbf800000
        mov dword ptr [esp + 0x24], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        test ah, 0x2
        jnz L_40dc83
        fld dword ptr [edi + 0x4c]
        fsub dword ptr ds:[0x55c354]
        lea edx, dword ptr [edi + 0x44]
        push edx
        push esi
        fstp dword ptr [edi + 0x4c]
        call dword ptr [raise_to_ground_42aca0]
        add esp, 0x8
    L_40dc83:
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x4c]
        add edi, 0x44
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push edi
        push 0x14
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov dword ptr [ecx], edx
        mov eax, dword ptr [esp + 0x60]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [ecx + 0x8], edx
        mov eax, dword ptr [esi + 0x270]
        push eax
        push esi
        call dword ptr [yaw_sincos_set_420980]
        add esp, 0x18
        jmp L_40dcf0
    L_40dcd5:
        sub eax, 0xc17
        jz L_40dce7
        dec eax
        jnz L_40dcf0
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfd
        jmp L_40dced
    L_40dce7:
        mov eax, dword ptr [esi + 0x2c]
        or ah, 0x2
    L_40dced:
        mov dword ptr [esi + 0x2c], eax
    L_40dcf0:
        mov edx, dword ptr [esp + 0xb0]
        mov eax, dword ptr [esp + 0xb4]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xc4]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0xb8]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xb8]
        push ecx
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    }
}
RE_HOOK(0x40b930, entry_d5_message_40b930, "81 ec 94 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xcb (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. dispatch_computer_23_4080a0, sprite_effects_init_408520, sub_402450,
// effects_sprites_init_407910; Texte "sprites/effects/thrusters2.p", "manims"; 10 Sprungtabellen als cmp/je-Kette.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x40e1c0
__declspec(naked) int __cdecl entry_cb_message_40e1c0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x90
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xa8]
        push edi
        mov edi, dword ptr [esp + 0xb0]
        cmp eax, 0x244
        ja L_40fa22
        cmp eax, 0x244
        jz L_40f9eb
        cmp eax, 0x218
        ja L_40ed94
        jz L_40ed70
        cmp eax, 0x35
        ja L_40ea68
        jz L_40e9d4
        dec eax
        cmp eax, 0x2f
        ja L_410918
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_410978]
        cmp ecx, 0
        je L_40e231
        cmp ecx, 1
        je L_40e612
        cmp ecx, 2
        je L_40e779
        cmp ecx, 3
        je L_40e8f7
        cmp ecx, 4
        je L_40e9ae
        cmp ecx, 5
        je L_410918
        int 3  // Sprungtabelle 0x410960 (6 Einträge), ecx vorher geprüft
    L_40e231:
        xor ebp, ebp
        mov dword ptr [esi + 0x26c], edi
        mov dword ptr [esi + 0x304], ebp
        call dword ptr [dispatch_computer_23_4080a0]
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [esi + 0x300], eax
        lea eax, dword ptr [esp + 0x24]
        lea ecx, dword ptr [esi + 0x2c8]
        mov ebx, 0x5
        push eax
        mov dword ptr [esi + 0x308], ebp
        push ecx
        mov dword ptr [esi + 0x310], 0xffffffff
        mov dword ptr [esp + 0x34], 0x1
        mov dword ptr [esp + 0x38], 0xfffff0d9
        mov dword ptr [esp + 0x3c], 0x41c80000
        mov dword ptr [esp + 0x40], 0x40a00000
        mov dword ptr [esp + 0x30], ebx
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [sprite_effects_init_408520]
        add esp, 0x8
        mov dword ptr [esi + 0x27c], ebp
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x280]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esi + 0x28c]
        mov dword ptr [esi + 0x288], ebp
        push ecx
        mov dword ptr [esi + 0x284], ebp
        call dword ptr [effects_sprites_init_407910]
        mov edx, dword ptr [esp + 0xc8]
        lea edi, dword ptr [esi + 0x1b0]
        mov dword ptr [esi + 0x2c4], ebp
        mov dword ptr [esi + 0x278], ebp
        mov dword ptr [edi], ebp
        mov eax, dword ptr [edx]
        add esp, 0x14
        lea ecx, dword ptr [eax - 0x5c]
        cmp ecx, ebx
        ja L_40e418
        cmp ecx, 0
        je L_40e314
        cmp ecx, 1
        je L_40e314
        cmp ecx, 2
        je L_40e37e
        cmp ecx, 3
        je L_40e37e
        cmp ecx, 4
        je L_40e3ea
        cmp ecx, 5
        je L_40e3ea
        int 3  // Sprungtabelle 0x4109a8 (6 Einträge), ecx vorher geprüft
    L_40e314:
        push 0x561120
        push 0x5b188c
        push eax
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov dword ptr [esp + 0x10], eax
        lea ecx, dword ptr [esi + 0x34]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x3
        push edi
        call dword ptr [pow_slots_alloc_458780]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr [esp + 0x18]
        push eax
        push 0x5611fc
        push edx
        jmp L_40e44e
    L_40e37e:
        push 0x561120
        push 0x5b188c
        push eax
        call dword ptr [pow_path_by_unit_type_49b850]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0xc
        lea edx, dword ptr [esi + 0x34]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x3
        push edi
        mov ebx, 0x1
        call dword ptr [pow_slots_alloc_458780]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea edx, dword ptr [esp + 0x20]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        mov eax, dword ptr [esp + 0x1c]
        push 0x5611e0
        push eax
        jmp L_40e44e
    L_40e3ea:
        mov edi, dword ptr [edx]
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        push 0x561120
        shl ecx, 0x3
        sub ecx, edi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_40e410
        push 0x56111c
        push edi
        jmp L_40e424
    L_40e410:
        push 0x561118
        push edi
        jmp L_40e424
    L_40e418:
        push 0x561120
        push 0x561118
        push 0x60
    L_40e424:
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov edi, eax
        lea ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0xa4]
        xor ebx, ebx
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5611c0
        push edi
    L_40e44e:
        call dword ptr [file_load_dispatch_545ca0]
        mov edx, dword ptr [esp + 0xc8]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        add edx, 0x8
        add esp, 0x14
        rep stosd
        mov eax, dword ptr [edx]
        push ebx
        mov dword ptr [esp + 0x28], eax
        lea eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [edx + 0x4]
        push ebp
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov dword ptr [esp + 0x38], edx
        push ebp
        fld dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push ecx
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        fadd dword ptr ds:[0x55c344]
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x3f4ccccd
        fstp dword ptr [esp + 0x44]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_40e500
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_40e500:
        mov ebx, dword ptr [esp + 0xa4]
        push ebp
        push ebp
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_40e528
        or dword ptr [eax + 0xc], 0x8000000
    L_40e528:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esi + 0x26c]
        push eax
        push ecx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        mov edx, dword ptr [esp + 0xc0]
        add esp, 0xc
        mov eax, dword ptr [edx]
        cmp eax, 0x5e
        jc L_40e566
        cmp eax, 0x61
        ja L_40e566
        push ebp
        push 0xb9
        push 0x23c
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40e566:
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0xbf800000
        mov ecx, dword ptr [eax]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_40e5a3
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [esp + 0x10], 0x3f666666
        mov eax, 0x8
        jmp L_40e5e5
    L_40e5a3:
        mov edx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [edx]
        push eax
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        test eax, eax
        jz L_40e5d0
        mov dword ptr [esp + 0x20], 0x3f4ccccd
        mov dword ptr [esp + 0x10], 0x3f733333
        mov eax, 0x7
        jmp L_40e5e5
    L_40e5d0:
        mov dword ptr [esp + 0x20], 0x3f19999a
        mov dword ptr [esp + 0x10], 0x3f800000
        mov eax, 0x6
    L_40e5e5:
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        mov ecx, dword ptr [esp + 0x24]
        push ebp
        push ebp
        push ebp
        push ebp
        push edx
        push ecx
        push 0x6f7
        push edi
        push eax
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x30c], eax
        jmp L_410918
    L_40e612:
        mov eax, dword ptr [esi + 0x1f8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_40e62d
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_40e62d:
        mov eax, dword ptr [esi + 0x310]
        or edi, 0xffffffff
        cmp eax, ebp
        jl L_40e649
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x310], edi
    L_40e649:
        mov eax, dword ptr [esi + 0xd8]
        cmp eax, edi
        jz L_40e662
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0xd8], edi
    L_40e662:
        mov eax, dword ptr [esi + 0x30c]
        cmp eax, ebp
        jz L_40e675
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_40e675:
        mov edx, dword ptr [esi + 0x300]
        push ebp
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea eax, dword ptr [esi + 0x2c8]
        push eax
        call dword ptr [obj_release_nodes_408730]
        lea ecx, dword ptr [esi + 0x1b0]
        push 0x3
        push ecx
        call dword ptr [free_array_4588f0]
        mov eax, dword ptr [esi + 0x27c]
        add esp, 0x1c
        cmp eax, ebp
        jz L_40e6c3
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x27c], ebp
    L_40e6c3:
        lea edx, dword ptr [esi + 0x28c]
        push edx
        call dword ptr [obj_reset_407a80]
        mov eax, dword ptr [esi + 0x1ac]
        add esp, 0x4
        cmp eax, ebp
        jz L_40e6eb
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_40e6eb:
        mov eax, dword ptr [esi + 0xac]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ecx
        call dword ptr [free_block_and_field4_5407f0]
        mov edx, dword ptr [esi + 0xb0]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push eax
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_40e72d
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40e72d:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi + 0x26c]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_410918
    L_40e74e:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_40e74e
        jmp L_410918
    L_40e779:
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jz L_40e817
        sub eax, 0x2
        jz L_40e7c1
        sub eax, 0x2
        jnz L_410918
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esi + 0x270]
        push edi
        push ecx
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        add esi, 0x2c8
        push edx
        push eax
        push esi
        call dword ptr [draw_anchor_quads_4087c0]
        add esp, 0x14
        jmp L_410918
    L_40e7c1:
        mov eax, dword ptr [esi + 0x26c]
        push 0x0
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        lea eax, dword ptr [esp + 0x18]
        push eax
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        mov ecx, dword ptr [edi + 0x8]
        add esp, 0x8
        mov edx, dword ptr [ecx + 0x10]
        push eax
        push edx
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x10
        jmp L_410918
    L_40e817:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_40e86b
        mov eax, dword ptr [esi + 0x270]
        lea edx, dword ptr [esp + 0x14]
        push 0x5611bc
        push edx
        push eax
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_410918
        lea ecx, dword ptr [esi + 0x280]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
        jmp L_410918
    L_40e86b:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_410918
        mov eax, dword ptr [esi + 0x270]
        lea edx, dword ptr [esp + 0x14]
        push 0x5611b8
        push edx
        push eax
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_40e8ba
        lea ecx, dword ptr [esi + 0x280]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
    L_40e8ba:
        mov ecx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x14]
        push 0x5611b4
        push eax
        push ecx
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_410918
        lea edx, dword ptr [esi + 0x280]
        lea eax, dword ptr [esp + 0x14]
        push edx
        push eax
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
        jmp L_410918
    L_40e8f7:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40e99e
        cmp eax, 0x9
        jz L_40e99e
        mov ecx, dword ptr [esp + 0xb4]
        xor ebp, ebp
        push ebp
        push ebp
        mov edx, dword ptr [ecx + 0x8]
        push 0x118
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edi, eax
        mov edx, dword ptr [ecx + 0x14]
        push ebp
        push edx
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_40e963
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40e963:
        cmp edi, ebp
        jz L_4102c9
        cmp eax, ebp
        jz L_4102c9
        mov eax, dword ptr [eax + 0x18]
        mov ecx, dword ptr [edi + 0x14]
        test eax, ecx
        jz L_4102c9
        mov ecx, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [ecx + 0x9c]
        fnstsw ax
        test ah, 0x41
        jz L_4102c9
    L_40e99e:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40e9ae:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_40e99e
        cmp eax, 0x9
        jz L_40e99e
    L_40e9bb:
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40e9d4:
        mov eax, dword ptr [edi + 0x8]
        dec eax
        jz L_40ea10
        dec eax
        jnz L_410918
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0xb4]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [edi + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ea10:
        fld dword ptr [edi + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0xb4]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov edx, dword ptr [esi + 0x88]
        push edx
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ea68:
        add eax, 0xfffffee8
        cmp eax, 0xfe
        ja L_410918
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4109d8]
        cmp edx, 0
        je L_40ea87
        cmp edx, 1
        je L_40ea98
        cmp edx, 2
        je L_40ecd2
        cmp edx, 3
        je L_40ece6
        cmp edx, 4
        je L_40ed5c
        cmp edx, 5
        je L_410918
        int 3  // Sprungtabelle 0x4109c0 (6 Einträge), edx vorher geprüft
    L_40ea87:
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ea98:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_40eca5
        cmp eax, 0x8
        jz L_40eca5
        mov eax, dword ptr [esi + 0x7c]
        xor ebp, ebp
        cmp eax, ebp
        push esi
        push ecx
        jnz L_40eac8
        mov eax, dword ptr [esp + 0xbc]
        push eax
        push edi
        call dword ptr [unit_command_update_424f70]
        jmp L_40ead6
    L_40eac8:
        mov ecx, dword ptr [esp + 0xbc]
        push ecx
        push edi
        call dword ptr [unit_order_step_41fce0]
    L_40ead6:
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push edx
        push ecx
        lea edx, dword ptr [esi + 0x2c8]
        push eax
        push edx
        call dword ptr [state1_forward_409500_408620]
        mov eax, dword ptr [esi + 0x1bc]
        mov edi, 0x1
        add esp, 0x10
        cmp eax, edi
        mov eax, dword ptr [esi + 0x2c4]
        jnz L_40ebcd
        cmp eax, ebp
        jnz L_40eb4d
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0xc]
        lea edx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esi + 0x28c]
        push edx
        push eax
        mov dword ptr [esp + 0x20], ecx
        call dword ptr [obj_init_table_407f40]
        add esp, 0xc
        mov dword ptr [esi + 0x2c4], edi
    L_40eb4d:
        mov eax, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x54]
        push ecx
        push edx
        push -0x1
        push ebp
        push 0xc
        push eax
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_40eba2
        mov ecx, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        mov dword ptr [esi + 0x2a0], ecx
        mov dword ptr [esi + 0x2a4], edx
        lea edx, dword ptr [esi + 0x28c]
        mov dword ptr [esi + 0x2a8], eax
        push edx
        jmp L_40ec61
    L_40eba2:
        mov ecx, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2a0]
        add ecx, 0x20
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        lea edx, dword ptr [esi + 0x28c]
        push edx
        jmp L_40ec61
    L_40ebcd:
        cmp eax, edi
        jnz L_40ec69
        lea edi, dword ptr [esi + 0x28c]
        push edi
        call dword ptr [obj_clear_list_407fe0]
        push edi
        call dword ptr [field0_zero_408010]
        add esp, 0x8
        test al, 0x1
        jz L_40ebf6
        mov dword ptr [esi + 0x2c4], ebp
        jmp L_40ec69
    L_40ebf6:
        mov edx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push -0x1
        push ebp
        push 0xc
        push edx
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_40ec41
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x88]
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [esi + 0x2a0], eax
        mov dword ptr [esi + 0x2a4], ecx
        mov dword ptr [esi + 0x2a8], edx
        jmp L_40ec60
    L_40ec41:
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esi + 0x2a0]
        add eax, 0x20
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
    L_40ec60:
        push edi
    L_40ec61:
        call dword ptr [effect_slots20_update_407ad0]
        add esp, 0x4
    L_40ec69:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        test eax, eax
        jnz L_40ec95
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_class_41fae0]
        push eax
        lea eax, dword ptr [esi + 0x1a4]
        push eax
        call dword ptr [ramp_clamp_42b290]
        add esp, 0xc
    L_40ec95:
        push esi
        call dword ptr [volume_ramp_410c00]
        mov ecx, dword ptr [esp + 0xa8]
        add esp, 0x4
    L_40eca5:
        cmp dword ptr [esi + 0x3c], 0x9
        jnz L_40ecbc
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push ecx
        call dword ptr [timer_wrap_420920]
        add esp, 0xc
    L_40ecbc:
        mov eax, dword ptr [esi + 0x1b0]
        push 0x3
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
        jmp L_410918
    L_40ecd2:
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ece6:
        lea ecx, dword ptr [esi + 0x28c]
        push ecx
        call dword ptr [always_true]
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x4
        cmp eax, 0x9
        jz L_40ed47
        mov edi, dword ptr [esp + 0xa4]
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        push esi
        push eax
        push edi
        mov dword ptr [esi + 0x270], eax
        call dword ptr [unit_anim_state_update_4213a0]
        push esi
        call dword ptr [field3c_in_10_12]
        add esp, 0x20
        test eax, eax
        jnz L_40ed47
        mov eax, dword ptr [esi + 0x27c]
        cmp eax, ebp
        jz L_40ed47
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x27c], ebp
    L_40ed47:
        mov edx, dword ptr [esi + 0x270]
        push edx
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_410918
    L_40ed5c:
        push esi
        call dword ptr [list_pick_first_41b830]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ed70:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov edx, dword ptr [ecx]
        mov dword ptr [edi], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edi + 0x8], ecx
        jmp L_410918
    L_40ed94:
        add eax, 0xfffffde7
        cmp eax, 0x2a
        ja L_410918
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_410b08]
        cmp edx, 0
        je L_40eee5
        cmp edx, 1
        je L_40e9bb
        cmp edx, 2
        je L_40f47a
        cmp edx, 3
        je L_40f49c
        cmp edx, 4
        je L_40f657
        cmp edx, 5
        je L_40f9cf
        cmp edx, 6
        je L_40edb1
        cmp edx, 7
        je L_40edc0
        cmp edx, 8
        je L_40f6a1
        cmp edx, 9
        je L_40f707
        cmp edx, 10
        je L_40f8bf
        cmp edx, 11
        je L_410918
        int 3  // Sprungtabelle 0x410ad8 (12 Einträge), edx vorher geprüft
    L_40edb1:
        push edi
        push esi
        call dword ptr [send_113_416750]
        add esp, 0x8
        jmp L_410918
    L_40edc0:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0xb0]
        xor ebp, ebp
        mov ecx, dword ptr [eax + 0x14]
        lea edx, dword ptr [eax + 0xd0]
        mov dword ptr [esp + 0x58], ecx
        mov dword ptr [esp + 0x54], ebx
        mov dword ptr [esp + 0x90], ebp
        mov dword ptr [esp + 0x78], eax
        mov dword ptr [esp + 0x74], edx
        mov dword ptr [esp + 0x7c], 0x1
        mov dword ptr [esp + 0x80], ebp
        mov dword ptr [esp + 0x84], 0x3f800000
        mov dword ptr [esp + 0x88], ebp
        mov dword ptr [esp + 0x5c], ebp
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x6c], ebp
        mov dword ptr [esp + 0x70], ebp
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x62
        jz L_40ee49
        cmp eax, 0x63
        jz L_40ee49
        cmp eax, 0x5c
        jz L_40ee49
        cmp eax, 0x5d
        jz L_40ee49
        cmp eax, 0x68
        jz L_40ee49
        cmp eax, 0x69
        jnz L_40ee6a
    L_40ee49:
        cmp dword ptr [esi + 0x20], ebp
        jl L_40ee5b
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ee5b:
        mov dword ptr [esp + 0x54], 0xc2
        mov dword ptr [esp + 0x90], ebx
    L_40ee6a:
        lea eax, dword ptr [esp + 0x54]
        push ebp
        push eax
        push 0x113
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_40eed8
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_40eeac
        mov eax, dword ptr [edi + 0x10]
        push ebp
        push eax
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_40eeac:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0xa4]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push esi
        push eax
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_40eed8:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40eee5:
        mov edi, 0x1
        xor ebp, ebp
        mov dword ptr [esi + 0x6c], edi
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        mov dword ptr [esp + 0x10], ebp
        jz L_40ef04
        cmp eax, 0x7
        jnz L_40f0b8
    L_40ef04:
        mov ebx, dword ptr [esp + 0xb4]
        cmp ebx, ebp
        jz L_40f0bf
        cmp dword ptr [ebx + 0x8], edi
        jnz L_40ef37
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [ebx + 0xc]
        push ebp
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x414
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40ef37:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9f0]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        test eax, eax
        jnz L_40ef6c
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_40f0bf
        jmp L_40ef83
    L_40ef6c:
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_40f0bf
    L_40ef83:
        mov edx, dword ptr [ecx + 0xc8]
        push ebp
        push ebp
        push 0x17
        push edx
        mov dword ptr [esp + 0x20], edi
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x10]
        push ebp
        push ecx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x20
        cmp eax, ebp
        jz L_40efeb
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40efeb:
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2c8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov edi, dword ptr [esp + 0xb4]
        push ebp
        push ebp
        push 0x242
        push edi
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x30c]
        add esp, 0x20
        cmp eax, ebp
        jz L_40f03c
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x30c], ebp
    L_40f03c:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [esi + 0x274]
        or ecx, 0x40
        mov eax, 0x8
        mov dword ptr [esi + 0x274], ecx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_class_41fae0]
        add esp, 0x8
        cmp eax, 0x3
        jz L_40f0a2
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push edi
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
    L_40f0a2:
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        mov edi, 0x1
        jmp L_40f0bf
    L_40f0b8:
        mov ebx, dword ptr [esp + 0xb4]
    L_40f0bf:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_410918
        cmp eax, 0x7
        jz L_410918
        cmp eax, 0xd
        jz L_410918
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        cmp ebx, ebp
        jz L_40f431
        cmp dword ptr [ebx + 0x8], edi
        jnz L_40f11b
        mov ecx, dword ptr [esi + 0x26c]
        add ebx, 0xc
        push ebp
        push ebx
        mov edx, dword ptr [ecx + 0xcc]
        push 0x414
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40f11b:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_40f12c
        mov eax, dword ptr [esi + 0x38]
        mov dword ptr [esi + 0x40], eax
        mov ecx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x44], ecx
    L_40f12c:
        cmp dword ptr [esi + 0x38], edi
        jnz L_40f136
        cmp dword ptr [esi + 0x3c], edi
        jz L_40f139
    L_40f136:
        mov dword ptr [esi + 0x48], ebp
    L_40f139:
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [eax + 0xc]
        lea ebx, dword ptr [eax + 0xc]
        push edi
        fstp dword ptr [edi]
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x5c]
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_40f198
        mov word ptr [esi + 0x54], 0x1
        jmp L_40f19c
    L_40f198:
        mov word ptr [esi + 0x54], bp
    L_40f19c:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f9f0]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        test eax, eax
        jnz L_40f1e9
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_40f206
        jmp L_40f1fc
    L_40f1e9:
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_40f206
    L_40f1fc:
        cmp dword ptr [esp + 0x10], ebp
        jz L_40f384
    L_40f206:
        mov eax, dword ptr [ecx + 0x10]
        push ebp
        push eax
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x20
        cmp eax, ebp
        jz L_40f251
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_40f251:
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2c8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esp + 0xb4]
        push ebp
        push ebp
        push 0x242
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x30c]
        add esp, 0x20
        cmp eax, ebp
        jz L_40f2a2
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x30c], ebp
    L_40f2a2:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [esi + 0x274]
        or ecx, 0x40
        mov dword ptr [esi + 0x274], ecx
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_40f339
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_40f339
        mov edi, dword ptr [esp + 0xb4]
        mov eax, 0xd
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [edi + 0x14], 0xc2c80000
        mov eax, dword ptr [esi + 0x26c]
        push 0x1
        push ebx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x414
        push ecx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        jmp L_40f412
    L_40f339:
        mov eax, 0x8
        push ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        mov edi, dword ptr [esp + 0xc4]
        add esp, 0x10
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        jmp L_40f412
    L_40f384:
        mov edi, dword ptr [esp + 0xb4]
        mov eax, dword ptr [edi + 0x34]
        test ah, 0x8
        jnz L_40f412
        test ah, 0x2
        jz L_40f412
        mov edx, dword ptr [ecx + 0x1c]
        push ebp
        push edx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_40f3b8
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_40f406
    L_40f3b8:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_40f3e2
        fld dword ptr [edi]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_40f3e7
    L_40f3e2:
        mov eax, 0x6
    L_40f3e7:
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_40f406:
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
    L_40f412:
        mov ecx, dword ptr [esi + 0x270]
        mov edx, dword ptr [esp + 0xa4]
        push esi
        push ecx
        push edx
        call dword ptr [unit_anim_state_update_4213a0]
        push edi
        push esi
        call dword ptr [low_health_notify_42c760]
        add esp, 0x14
    L_40f431:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, 0x100
        test eax, edi
        jnz L_410918
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_410918
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, edi
        jmp L_410915
    L_40f47a:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_40e99e
        cmp esi, 0x9
        jz L_40e99e
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40f49c:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        mov edx, dword ptr [esi + 0x64]
        push esi
        and edx, 0x3
        cmp edx, edi
        jnz L_40f4c9
        call dword ptr [move_value_42b260]
        add esp, 0x4
        jmp L_410918
    L_40f4c9:
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_40f569
        cmp eax, 0
        je L_40f555
        cmp eax, 1
        je L_40f569
        cmp eax, 2
        je L_40f53e
        cmp eax, 3
        je L_40f50b
        int 3  // Sprungtabelle 0x410b34 (4 Einträge), eax vorher geprüft
    L_40f50b:
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_40f569
    L_40f53e:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_40f566
    L_40f555:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_40f566:
        fstp dword ptr [eax + 0x44]
    L_40f569:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0xc4], ebp
        and al, 0xfc
        mov dword ptr [esi + 0xc0], ebp
        or eax, edi
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0xe8], ebp
        ja L_40f632
        cmp eax, 0
        je L_40f613
        cmp eax, 1
        je L_40f60a
        cmp eax, 2
        je L_40f5ec
        cmp eax, 3
        je L_40f59f
        int 3  // Sprungtabelle 0x410b44 (4 Einträge), eax vorher geprüft
    L_40f59f:
        mov eax, 0x11
        push esi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov edx, dword ptr [esi + 0x270]
        push edx
        push eax
        call dword ptr [unit_anim_state_update_4213a0]
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        jmp L_40f62f
    L_40f5ec:
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        jmp L_40f62f
    L_40f60a:
        mov dword ptr [esi + 0x68], 0x3f800000
        jmp L_40f632
    L_40f613:
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
    L_40f62f:
        fstp dword ptr [eax + 0x44]
    L_40f632:
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x80000
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_410918
    L_40f657:
        xor ebp, ebp
        mov dword ptr [esi + 0xec], edi
        cmp edi, ebp
        jle L_410918
        mov eax, dword ptr [esp + 0xb4]
        add esi, 0xf8
    L_40f674:
        cmp ebp, 0x8
        jge L_410918
        mov ecx, eax
        mov edx, esi
        inc ebp
        add eax, 0xc
        mov ebx, dword ptr [ecx]
        add esi, 0xc
        mov dword ptr [edx], ebx
        cmp ebp, edi
        mov ebx, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], ebx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        jl L_40f674
        jmp L_410918
    L_40f6a1:
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x26c]
        jz L_40f6e4
        mov edx, dword ptr [eax + 0xc4]
        mov edi, dword ptr [esi + 0x2c8]
        add esi, 0x2c8
        add edx, 0x54
        add eax, 0x20
        push edx
        push eax
        xor eax, eax
        cmp edi, ebp
        setz al
        push eax
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_410918
    L_40f6e4:
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        add esi, 0x2c8
        push ecx
        push eax
        push edi
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_410918
    L_40f707:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        test byte ptr [esi + 0x28], 0x1
        jnz L_410918
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esp + 0xb8]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_40f7a0
        mov edx, dword ptr [esi + 0x300]
        push edx
        call dword ptr [input_dispatch_1c16_4084f0]
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x300]
        add esp, 0x4
        test eax, eax
        lea eax, dword ptr [esi + 0x304]
        push eax
        push ecx
        push edx
        jnz L_40f78b
    L_40f776:
        call dword ptr [hit_message_1c14_408110]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        or al, 0x4
        mov dword ptr [esi + 0x2c], eax
        jmp L_40f845
    L_40f78b:
        call dword ptr [hit_message_1c15_408350]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        and al, 0xfb
        mov dword ptr [esi + 0x2c], eax
        jmp L_40f845
    L_40f7a0:
        cmp edi, 0x4
        ja L_40f845
        cmp edi, 0
        je L_40f7b0
        cmp edi, 1
        je L_40f7d7
        cmp edi, 2
        je L_40f845
        cmp edi, 3
        je L_40f7ee
        cmp edi, 4
        je L_40f82e
        int 3  // Sprungtabelle 0x410b54 (5 Einträge), edi vorher geprüft
    L_40f7b0:
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x300]
        lea eax, dword ptr [esi + 0x304]
        push eax
        push ecx
        push edx
        call dword ptr [hit_message_1c15_408350]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        and al, 0xfb
        mov dword ptr [esi + 0x2c], eax
        jmp L_40f845
    L_40f7d7:
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x300]
        lea eax, dword ptr [esi + 0x304]
        push eax
        push ecx
        push edx
        jmp L_40f776
    L_40f7ee:
        mov edx, dword ptr [esi + 0x308]
        push esi
        inc edx
        mov dword ptr [esi + 0x308], edx
        mov ecx, dword ptr [esi + 0x28]
        or ecx, 0x10
        mov dword ptr [esi + 0x28], ecx
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_40f845
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_40f845
    L_40f82e:
        mov eax, dword ptr [esi + 0x308]
        dec eax
        mov dword ptr [esi + 0x308], eax
        jnz L_40f845
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
    L_40f845:
        mov edx, dword ptr [esi + 0x300]
        push edx
        call dword ptr [input_dispatch_1c16_4084f0]
        add esp, 0x4
        cmp eax, 0x1
        mov eax, dword ptr [esi + 0x310]
        jnz L_40f882
        cmp eax, ebp
        jge L_40f899
        mov eax, dword ptr [esi + 0x300]
        add eax, 0x20
        push eax
        push 0x198
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov dword ptr [esi + 0x310], eax
        jmp L_40f899
    L_40f882:
        cmp eax, ebp
        jl L_40f899
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x310], 0xffffffff
    L_40f899:
        mov eax, dword ptr [esi + 0x310]
        cmp eax, ebp
        jl L_410918
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0x20
        push ecx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
        jmp L_410918
    L_40f8bf:
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        cmp eax, ebp
        jz L_40f8d7
        mov edi, dword ptr [esi + 0x28]
        not edi
        shr edi, 0xe
        and edi, 0x1
    L_40f8d7:
        cmp edi, ebp
        jz L_40f928
        mov edi, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        or edi, 0x5000
        mov dword ptr [esi + 0x28], edi
        mov eax, dword ptr [esi + 0x270]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x2000000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x30c]
        mov dword ptr [esi + 0x68], ebp
    L_40f90c:
        cmp eax, ebp
        jz L_410918
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x30c], ebp
        jmp L_410918
    L_40f928:
        mov edx, dword ptr [esi + 0x28]
        and dh, 0xbf
        or dh, 0x10
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        mov ecx, 0x3f800000
        jz L_40f95f
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_40f965
    L_40f95f:
        mov dword ptr [esi + 0x1b8], ecx
    L_40f965:
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x3
        ja L_40f983
        cmp eax, 0
        je L_40f97c
        cmp eax, 1
        je L_40f977
        cmp eax, 2
        je L_40f977
        cmp eax, 3
        je L_40f977
        int 3  // Sprungtabelle 0x410b68 (4 Einträge), eax vorher geprüft
    L_40f977:
        mov dword ptr [esi + 0x68], ecx
        jmp L_40f983
    L_40f97c:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_40f983:
        cmp dword ptr [esi + 0x30c], ebp
        jnz L_410918
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x0
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        push ecx
        mov ecx, dword ptr [esi + 0x270]
        push 0x3f19999a
        push 0x6f7
        push ecx
        push 0x6
        mov dword ptr [esp + 0x40], 0xbf800000
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x30c], eax
        jmp L_410918
    L_40f9cf:
        mov edx, dword ptr [esp + 0xb0]
        push edx
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40f9eb:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9f0]
        add esp, 0x4
        test eax, eax
        jz L_410918
        mov eax, dword ptr [esi + 0x28]
        test edi, edi
        jz L_40fa17
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
        jmp L_410918
    L_40fa17:
        and ah, 0xfe
        mov dword ptr [esi + 0x28], eax
        jmp L_410918
    L_40fa22:
        cmp eax, 0x26d
        ja L_41017d
        jz L_41009a
        add eax, 0xfffffdba
        cmp eax, 0x26
        ja L_410918
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_410ba8]
        cmp edx, 0
        je L_40fa50
        cmp edx, 1
        je L_40fe77
        cmp edx, 2
        je L_40ff86
        cmp edx, 3
        je L_40e99e
        cmp edx, 4
        je L_40ffc6
        cmp edx, 5
        je L_40ffd4
        cmp edx, 6
        je L_40faa6
        cmp edx, 7
        je L_40feb7
        cmp edx, 8
        je L_40fcf1
        cmp edx, 9
        je L_40fde1
        cmp edx, 10
        je L_40fc19
        cmp edx, 11
        je L_410918
        int 3  // Sprungtabelle 0x410b78 (12 Einträge), edx vorher geprüft
    L_40fa50:
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_atd0_423c80]
        mov ecx, dword ptr [esp + 0xb8]
        mov ebx, eax
        push ecx
        push edi
        push esi
        call dword ptr [list_select_entry_423930]
        mov edx, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        push ebp
        push edx
        push esi
        mov edi, eax
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0x1c
        cmp ebx, ebp
        jz L_40fa9b
        cmp edi, ebp
        jz L_40fa9b
        mov eax, dword ptr [edi + 0x1c]
        mov ecx, dword ptr [ebx + 0x1c]
        push eax
        push ecx
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
        add esp, 0xc
    L_40fa9b:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfe
        jmp L_410915
    L_40faa6:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        push edi
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x10], eax
        jz L_410918
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_40fb11
        cmp eax, 0x3
        ja L_40fb11
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_40fb11:
        cmp edi, ebp
        jz L_410918
        mov ebx, dword ptr [esp + 0xb4]
        push edi
        push ebx
        push esi
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_410918
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_40fb4f
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40fb4f:
        push 0x30
        lea eax, dword ptr [esp + 0x58]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        push edx
        mov dword ptr [esp + 0x68], 0x1
        mov dword ptr [esp + 0x6c], edi
        mov dword ptr [esp + 0x74], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0xe8], ebp
        and al, 0xfd
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0xd0
        push eax
        call dword ptr [list_first]
        add esp, 0x18
        cmp eax, ebp
        jz L_40fbbb
        lea ecx, dword ptr [esp + 0x94]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push eax
        call dword ptr [locator_pos_dir_get_423de0]
        add esp, 0xc
        jmp L_40fbd8
    L_40fbbb:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x18], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x1c], eax
    L_40fbd8:
        lea ecx, dword ptr [esp + 0x24]
        push ebp
        lea edx, dword ptr [esi + 0x10]
        push ecx
        mov ecx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push ecx
        call dword ptr [locator_find_or_default_42d480]
        add esp, 0x14
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_410918
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_410918
    L_40fc19:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        mov edx, dword ptr [esi + 0x26c]
        cmp dword ptr [edx + 0x10], edi
        jz L_410918
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_410918
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_40fc98
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40fc98:
        push 0x30
        lea ecx, dword ptr [esp + 0x58]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x60]
        push edx
        push eax
        mov dword ptr [esp + 0x68], 0x6
        mov dword ptr [esp + 0x6c], edi
        mov dword ptr [esp + 0x90], 0x40a00000
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x164], ebp
        mov dword ptr [esi + 0x16c], 0xbf800000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        jmp L_410158
    L_40fcf1:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_40fd4a
        cmp edi, ebp
        jz L_410918
        cmp eax, 0x1
        jc L_410918
    L_40fd4a:
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_40fd6c
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_40fd6c:
        push 0x30
        lea eax, dword ptr [esp + 0x58]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        push edx
        mov dword ptr [esp + 0x68], 0x5
        mov dword ptr [esp + 0x90], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x14
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        jz L_40fdb4
        or eax, 0x100000
        jmp L_40fdb9
    L_40fdb4:
        and eax, 0xffefffff
    L_40fdb9:
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x8000000
        mov ecx, dword ptr [eax + 0xcc]
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_410918
    L_40fde1:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x8
        cmp ecx, 0x5
        jnz L_410918
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_40fe5f
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_40fe5f:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        mov dword ptr [esi + 0xe8], 0x0
        jmp L_410918
    L_40fe77:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esp + 0xb8]
        mov eax, dword ptr [esi + 0x26c]
        push edx
        push edi
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_410918
    L_40feb7:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_40ff0b
        cmp eax, 0x3
        ja L_40ff0b
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_40ff0b:
        xor ebp, ebp
        cmp edi, ebp
        jz L_410918
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        push esi
        mov dword ptr [esi + 0x6c], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x30]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x38], 0x3
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x58], eax
        mov dword ptr [esp + 0x68], 0x3f800000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x1c
        mov dword ptr [esi + 0xe8], ebp
        jmp L_410918
    L_40ff86:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0xb0]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ffc6:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_40ffd4:
        mov eax, dword ptr [esi + 0x30c]
        xor ebp, ebp
        cmp edi, ebp
        jz L_40f90c
        cmp eax, ebp
        jnz L_410918
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x18], 0xbf800000
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_410025
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [esp + 0x10], 0x3f666666
        mov eax, 0x8
        jmp L_410067
    L_410025:
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        test eax, eax
        jz L_410052
        mov dword ptr [esp + 0x20], 0x3f4ccccd
        mov dword ptr [esp + 0x10], 0x3f733333
        mov eax, 0x7
        jmp L_410067
    L_410052:
        mov dword ptr [esp + 0x20], 0x3f19999a
        mov dword ptr [esp + 0x10], 0x3f800000
        mov eax, 0x6
    L_410067:
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        mov ecx, dword ptr [esp + 0x24]
        push ebp
        push ebp
        push ebp
        push ebp
        push edx
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push 0x4f7
        push edx
        push eax
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x30c], eax
        jmp L_410918
    L_41009a:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_4100ff
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_4100ff:
        push 0x30
        lea ecx, dword ptr [esp + 0x28]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xc0]
        add esp, 0xc
        cmp eax, ebp
        mov dword ptr [esp + 0x24], 0xb
        jz L_410140
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], 0x1
        mov dword ptr [esp + 0x34], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x38], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], edx
        jmp L_410144
    L_410140:
        mov dword ptr [esp + 0x30], ebp
    L_410144:
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x24]
        push eax
        push ecx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
    L_410158:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_410918
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_410918
    L_41017d:
        cmp eax, 0x27f
        ja L_41080e
        jz L_4107f9
        add eax, 0xfffffd92
        cmp eax, 0x10
        ja L_410918
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_410be8]
        cmp edx, 0
        je L_41045c
        cmp edx, 1
        je L_410659
        cmp edx, 2
        je L_410238
        cmp edx, 3
        je L_4101ab
        cmp edx, 4
        je L_4107a4
        cmp edx, 5
        je L_410918
        int 3  // Sprungtabelle 0x410bd0 (6 Einträge), edx vorher geprüft
    L_4101ab:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x8
        cmp eax, ebp
        jz L_41020a
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41020a:
        push 0x30
        lea ecx, dword ptr [esp + 0x58]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x60]
        push edx
        push eax
        mov dword ptr [esp + 0x68], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_410918
    L_410238:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        cmp eax, 0xf
        jz L_410918
        cmp edi, 0xd0
        jc L_4102d6
        cmp edi, 0xd1
        ja L_4102d6
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        mov edx, dword ptr [esi + 0x25c]
        shl ecx, 0x3
        sub ecx, edi
        mov dword ptr [esp + 0x10], edx
        fld dword ptr [eax + ecx*4 + 0x44]
        fmul dword ptr ds:[0x55c370]
        fld dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x26c]
        fmul st, st(1)
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [esi + 0x26c]
        fstp st
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_4102c0
        mov eax, edx
        mov dword ptr [ecx + 0x84], eax
    L_4102c0:
        push esi
        call dword ptr [clear_flag800_42c810]
        add esp, 0x4
    L_4102c9:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_4102d6:
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        mov ecx, dword ptr [esi + 0x26c]
        push edi
        push ecx
        call dword ptr [list_find_msg_23d_423d50]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x8
        cmp ebx, ebp
        jz L_410918
        push esi
        call dword ptr [move_value_42b260]
        mov ebx, dword ptr [ebx + 0x1c]
        add esp, 0x4
        sub ebx, 0xc3
        jz L_4103c5
        dec ebx
        jnz L_410918
        push esi
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41033d
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41033d:
        push 0x30
        lea eax, dword ptr [esp + 0x28]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x30], 0x9
        mov dword ptr [esp + 0x34], edi
        mov dword ptr [esp + 0x38], ebp
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x40], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [ecx + 0x8]
        lea edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x48], ecx
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x4c], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x50], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x58], 0x40000000
        mov dword ptr [esp + 0x54], edx
        push ecx
    L_41039f:
        push eax
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_410918
    L_4103c5:
        push esi
        call dword ptr [reset_state_424f30]
        mov ebx, dword ptr [esp + 0xb8]
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebp
        jz L_410918
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_410918
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_410918
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_410427
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_410427:
        push 0x30
        lea ecx, dword ptr [esp + 0x28]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x30], 0x9
        mov dword ptr [esp + 0x34], edi
        mov dword ptr [esp + 0x38], ebx
        mov dword ptr [esp + 0x58], 0x41700000
        push edx
        jmp L_41039f
    L_41045c:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        xor ebx, ebx
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        mov ecx, dword ptr [esi + 0x26c]
        push edi
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0x8
        test eax, eax
        jnz L_410491
        mov ebx, 0x1
    L_410491:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_410918
        test byte ptr [esi + 0x28], 0x10
        jnz L_410918
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        cmp ebx, ebp
        jnz L_410918
        cmp edi, ebp
        jz L_410918
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x3c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x44], 0xc
        mov dword ptr [esp + 0x54], ecx
        lea ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x5c], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x64], eax
        mov dword ptr [esp + 0x74], 0x3f800000
        call dword ptr [entry_add_front_49b0c0]
        mov ecx, dword ptr [esp + 0x5c]
        mov eax, 0xa
        mov edx, dword ptr [esp + 0x60]
        mov dword ptr [esi + 0x3c], eax
        lea edi, dword ptr [esi + 0x18c]
        mov dword ptr [esi + 0x38], eax
        mov eax, edi
        mov dword ptr [esi + 0xc4], ebp
        fld dword ptr [esp + 0x5c]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x174], ebp
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [esi + 0xe8], ebp
        lea edx, dword ptr [esp + 0x3c]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi + 0x26c]
        push edx
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x64]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x68]
        fsub dword ptr [eax + 0x28]
        fstp dword ptr [esp + 0x48]
        call dword ptr [vec3_normalize_53ca50]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0x40]
        fstp st
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov dword ptr [ecx], edx
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x40]
        mov dword ptr [ecx + 0x8], edx
        push eax
        fld dword ptr [edi]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esi + 0x190]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 0x194]
        fstp dword ptr [esp + 0x4c]
        push esi
        call dword ptr [jump_arc_setup_424d90]
        fld dword ptr [esi + 0x178]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x34
        fnstsw ax
        test ah, 0x1
        jnz L_41062d
        cmp dword ptr [esi + 0x27c], ebp
        jnz L_41062d
        mov ecx, dword ptr [esp + 0xa4]
        push 0x1
        push 0x1
        push ebp
        push ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x27c], eax
    L_41062d:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x40000
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        push ebp
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x18
        jmp L_410918
    L_410659:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_410918
        cmp eax, 0x9
        jz L_410918
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_410918
        mov ecx, dword ptr [esp + 0xb4]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_4106a0
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_410918
    L_4106a0:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0xf
        cmp eax, ebx
        jnz L_4106c6
        fild dword ptr [esp + 0xb0]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_4106c6:
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jle L_410918
        mov edx, dword ptr [esp + 0xa4]
        push ebp
        push 0x1
        push 0x21e
        push edx
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x18
        cmp eax, ebp
        jz L_410710
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_410710:
        push 0x30
        lea ecx, dword ptr [esp + 0x28]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esp + 0xc0]
        fild dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x30], 0x11
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x34], edx
        lea edx, dword ptr [esp + 0x30]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x58]
        push edx
        push eax
        mov dword ptr [esp + 0x40], ecx
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x38], ebx
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x70], eax
        mov dword ptr [esi + 0x74], ebp
        mov edx, dword ptr [ecx + 0xcc]
        push ebp
        push 0x200
        push 0x283
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_410918
    L_4107a4:
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_4107c6
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_4107c6:
        mov edx, dword ptr [esp + 0xb4]
        xor ebp, ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], edx
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x7c], 0x1
        jmp L_410918
    L_4107f9:
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        jmp L_410918
    L_41080e:
        cmp eax, 0xc17
        ja L_410908
        jz L_410900
        cmp eax, 0x41a
        jz L_4108e2
        cmp eax, 0xc15
        jnz L_410918
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x94]
        push eax
        lea edx, dword ptr [edi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0xa0], 0x0
        mov dword ptr [esp + 0xa4], 0xbf800000
        mov dword ptr [esp + 0xa8], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        test ah, 0x2
        jnz L_410890
        fld dword ptr [edi + 0x4c]
        fsub dword ptr ds:[0x55c354]
        lea eax, dword ptr [edi + 0x44]
        push eax
        push esi
        fstp dword ptr [edi + 0x4c]
        call dword ptr [raise_to_ground_42aca0]
        add esp, 0x8
    L_410890:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x14]
        add edi, 0x44
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x24]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push esi
        call dword ptr [yaw_sincos_set_420980]
        add esp, 0x18
        jmp L_410918
    L_4108e2:
        mov eax, dword ptr [esp + 0xb4]
        test eax, eax
        jz L_410918
        mov edx, dword ptr [esi + 0x270]
        push edx
        push eax
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_410918
    L_410900:
        mov eax, dword ptr [esi + 0x2c]
        or ah, 0x2
        jmp L_410915
    L_410908:
        cmp eax, 0xc18
        jnz L_410918
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfd
    L_410915:
        mov dword ptr [esi + 0x2c], eax
    L_410918:
        mov ecx, dword ptr [esp + 0xac]
        mov edx, dword ptr [esp + 0xb0]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xc0]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0xb4]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0xb4]
        push eax
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    }
}
RE_HOOK(0x40e1c0, entry_cb_message_40e1c0, "8b 4c 24 04 81 ec 90 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xca (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. sprite_effects_init_408520, sub_402450, effects_sprites_init_407910,
// pow_path_by_unit_type_49b850; Texte "sprites/effects/thrusters2.p", "manims"; 9 Sprungtabellen als cmp/je-Kette.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x410cf0
__declspec(naked) int __cdecl entry_ca_message_410cf0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x94
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xac]
        push edi
        mov edi, dword ptr [esp + 0xb4]
        cmp eax, 0x244
        ja L_4123c1
        cmp eax, 0x244
        jz L_41238a
        cmp eax, 0x218
        ja L_411861
        jz L_41183d
        cmp eax, 0x35
        ja L_41153e
        jz L_4114aa
        dec eax
        cmp eax, 0x2f
        ja L_41342b
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_413488]
        cmp edx, 0
        je L_410d61
        cmp edx, 1
        je L_41111a
        cmp edx, 2
        je L_41124f
        cmp edx, 3
        je L_4113cd
        cmp edx, 4
        je L_411484
        cmp edx, 5
        je L_41342b
        int 3  // Sprungtabelle 0x413470 (6 Einträge), edx vorher geprüft
    L_410d61:
        mov dword ptr [esp + 0x28], ecx
        lea eax, dword ptr [esp + 0x28]
        lea ecx, dword ptr [esi + 0x2c8]
        xor ebp, ebp
        mov ebx, 0x5
        push eax
        mov dword ptr [esi + 0x26c], edi
        push ecx
        mov dword ptr [esi + 0x300], ebp
        mov dword ptr [esp + 0x38], 0x1
        mov dword ptr [esp + 0x3c], 0xfffff0d9
        mov dword ptr [esp + 0x40], 0x41c80000
        mov dword ptr [esp + 0x44], 0x40a00000
        mov dword ptr [esp + 0x34], ebx
        call dword ptr [sprite_effects_init_408520]
        add esp, 0x8
        mov dword ptr [esi + 0x27c], ebp
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x280]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esi + 0x28c]
        mov dword ptr [esi + 0x288], ebp
        push ecx
        mov dword ptr [esi + 0x284], ebp
        call dword ptr [effects_sprites_init_407910]
        mov edx, dword ptr [esp + 0xcc]
        lea edi, dword ptr [esi + 0x1b0]
        mov dword ptr [esi + 0x2c4], ebp
        mov dword ptr [esi + 0x278], ebp
        mov dword ptr [edi], ebp
        mov eax, dword ptr [edx]
        add esp, 0x14
        lea ecx, dword ptr [eax - 0x62]
        cmp ecx, ebx
        ja L_410f26
        cmp ecx, 0
        je L_410e22
        cmp ecx, 1
        je L_410e22
        cmp ecx, 2
        je L_410e8c
        cmp ecx, 3
        je L_410e8c
        cmp ecx, 4
        je L_410ef8
        cmp ecx, 5
        je L_410ef8
        int 3  // Sprungtabelle 0x4134b8 (6 Einträge), ecx vorher geprüft
    L_410e22:
        push 0x561120
        push 0x5b188c
        push eax
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov dword ptr [esp + 0x10], eax
        lea ecx, dword ptr [esi + 0x34]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x3
        push edi
        call dword ptr [pow_slots_alloc_458780]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr [esp + 0x18]
        push eax
        push 0x56123c
        push edx
        jmp L_410f5c
    L_410e8c:
        push 0x561120
        push 0x5b188c
        push eax
        call dword ptr [pow_path_by_unit_type_49b850]
        mov dword ptr [esp + 0x1c], eax
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0xc
        lea edx, dword ptr [esi + 0x34]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x3
        push edi
        mov ebx, 0x7
        call dword ptr [pow_slots_alloc_458780]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea edx, dword ptr [esp + 0x20]
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        mov eax, dword ptr [esp + 0x1c]
        push 0x5611e0
        push eax
        jmp L_410f5c
    L_410ef8:
        mov edi, dword ptr [edx]
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        push 0x561120
        shl ecx, 0x3
        sub ecx, edi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_410f1e
        push 0x56111c
        push edi
        jmp L_410f32
    L_410f1e:
        push 0x561118
        push edi
        jmp L_410f32
    L_410f26:
        push 0x561120
        push 0x561118
        push 0x66
    L_410f32:
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov edi, eax
        lea ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0xa4]
        xor ebx, ebx
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5611c0
        push edi
    L_410f5c:
        call dword ptr [file_load_dispatch_545ca0]
        mov edx, dword ptr [esp + 0xcc]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x3c]
        add edx, 0x8
        add esp, 0x14
        rep stosd
        mov eax, dword ptr [edx]
        push ebx
        mov dword ptr [esp + 0x2c], eax
        lea eax, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [edx + 0x4]
        push ebp
        mov dword ptr [esp + 0x34], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov dword ptr [esp + 0x3c], edx
        push ebp
        fld dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push ecx
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x0
        fstp dword ptr [esp + 0x48]
        mov dword ptr [esp + 0x5c], 0x3f4ccccd
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edi, eax
        mov dword ptr [esp + 0x40], edi
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_41100c
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_41100c:
        mov edi, dword ptr [esp + 0xa8]
        push ebp
        push ebp
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_411034
        or dword ptr [eax + 0xc], 0x8000000
    L_411034:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esi + 0x26c]
        push eax
        push ecx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        mov ebx, dword ptr [esp + 0xc4]
        add esp, 0xc
        mov eax, dword ptr [ebx]
        cmp eax, 0x64
        jc L_411072
        cmp eax, 0x67
        ja L_411072
        push ebp
        push 0xb9
        push 0x23c
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_411072:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        push 0xc5
        push esi
        push edi
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov ecx, dword ptr [ebx]
        mov dword ptr [esp + 0x24], 0x0
        push ecx
        mov dword ptr [esp + 0x2c], 0xbf800000
        call dword ptr [id_in_set_41f960]
        add esp, 0x14
        test eax, eax
        jz L_4110be
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [esp + 0x10], 0x3f666666
        mov eax, 0x8
        jmp L_4110f9
    L_4110be:
        mov edx, dword ptr [ebx]
        push edx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        test eax, eax
        jz L_4110e4
        mov dword ptr [esp + 0x20], 0x3f4ccccd
        mov dword ptr [esp + 0x10], 0x3f733333
        mov eax, 0x7
        jmp L_4110f9
    L_4110e4:
        mov dword ptr [esp + 0x20], 0x3f19999a
        mov dword ptr [esp + 0x10], 0x3f800000
        mov eax, 0x6
    L_4110f9:
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        mov ecx, dword ptr [esp + 0x24]
        push ebp
        push ebp
        push ebp
        push ebp
        push edx
        mov edx, dword ptr [esp + 0x3c]
        push ecx
        push 0x6f7
        jmp L_412a44
    L_41111a:
        mov eax, dword ptr [esi + 0x1f8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_411135
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_411135:
        mov eax, dword ptr [esi + 0xd8]
        cmp eax, -0x1
        jz L_411153
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0xd8], 0xffffffff
    L_411153:
        mov eax, dword ptr [esi + 0x304]
        cmp eax, ebp
        jz L_411166
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_411166:
        lea eax, dword ptr [esi + 0x2c8]
        push eax
        call dword ptr [obj_release_nodes_408730]
        lea ecx, dword ptr [esi + 0x1b0]
        push 0x3
        push ecx
        call dword ptr [free_array_4588f0]
        lea edx, dword ptr [esi + 0x28c]
        push edx
        call dword ptr [obj_reset_407a80]
        mov eax, dword ptr [esi + 0x27c]
        add esp, 0x10
        cmp eax, ebp
        jz L_4111a8
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x27c], ebp
    L_4111a8:
        mov eax, dword ptr [esi + 0x1ac]
        cmp eax, ebp
        jz L_4111c1
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_4111c1:
        mov eax, dword ptr [esi + 0xac]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ecx
        call dword ptr [free_block_and_field4_5407f0]
        mov edx, dword ptr [esi + 0xb0]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push eax
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_411203
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_411203:
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi + 0x26c]
        mov ebx, eax
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_41342b
    L_411224:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_411224
        jmp L_41342b
    L_41124f:
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jz L_4112ed
        sub eax, 0x2
        jz L_411297
        sub eax, 0x2
        jnz L_41342b
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esi + 0x270]
        push edi
        push ecx
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        add esi, 0x2c8
        push edx
        push eax
        push esi
        call dword ptr [draw_anchor_quads_4087c0]
        add esp, 0x14
        jmp L_41342b
    L_411297:
        mov eax, dword ptr [esi + 0x26c]
        push 0x0
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        lea eax, dword ptr [esp + 0x18]
        push eax
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        mov ecx, dword ptr [edi + 0x8]
        add esp, 0x8
        mov edx, dword ptr [ecx + 0x10]
        push eax
        push edx
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x10
        jmp L_41342b
    L_4112ed:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_411341
        mov eax, dword ptr [esi + 0x270]
        lea edx, dword ptr [esp + 0x14]
        push 0x5611bc
        push edx
        push eax
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_41342b
        lea ecx, dword ptr [esi + 0x280]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
        jmp L_41342b
    L_411341:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_41342b
        mov eax, dword ptr [esi + 0x270]
        lea edx, dword ptr [esp + 0x14]
        push 0x5611b8
        push edx
        push eax
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_411390
        lea ecx, dword ptr [esi + 0x280]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
    L_411390:
        mov ecx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x14]
        push 0x5611b4
        push eax
        push ecx
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_41342b
        lea edx, dword ptr [esi + 0x280]
        lea eax, dword ptr [esp + 0x14]
        push edx
        push eax
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
        jmp L_41342b
    L_4113cd:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_411474
        cmp eax, 0x9
        jz L_411474
        mov ecx, dword ptr [esp + 0xb8]
        xor ebp, ebp
        push ebp
        push ebp
        mov edx, dword ptr [ecx + 0x8]
        push 0x118
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edi, eax
        mov edx, dword ptr [ecx + 0x14]
        push ebp
        push edx
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_411439
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_411439:
        cmp edi, ebp
        jz L_412fab
        cmp eax, ebp
        jz L_412fab
        mov eax, dword ptr [eax + 0x18]
        mov ecx, dword ptr [edi + 0x14]
        test eax, ecx
        jz L_412fab
        mov ecx, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [ecx + 0x9c]
        fnstsw ax
        test ah, 0x41
        jz L_412fab
    L_411474:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_411484:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_411474
        cmp eax, 0x9
        jz L_411474
    L_411491:
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4114aa:
        mov eax, dword ptr [edi + 0x8]
        dec eax
        jz L_4114e6
        dec eax
        jnz L_41342b
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0xb8]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [edi + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4114e6:
        fld dword ptr [edi + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0xb8]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov edx, dword ptr [esi + 0x88]
        push edx
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_41153e:
        add eax, 0xfffffee8
        cmp eax, 0xfe
        ja L_41342b
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4134e8]
        cmp edx, 0
        je L_41155d
        cmp edx, 1
        je L_41156e
        cmp edx, 2
        je L_41179f
        cmp edx, 3
        je L_4117b3
        cmp edx, 4
        je L_411829
        cmp edx, 5
        je L_41342b
        int 3  // Sprungtabelle 0x4134d0 (6 Einträge), edx vorher geprüft
    L_41155d:
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_41156e:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_411772
        cmp eax, 0x8
        jz L_411772
        mov eax, dword ptr [esi + 0x7c]
        xor ebp, ebp
        cmp eax, ebp
        push esi
        push ecx
        jnz L_41159e
        mov eax, dword ptr [esp + 0xc0]
        push eax
        push edi
        call dword ptr [unit_command_update_424f70]
        jmp L_4115ac
    L_41159e:
        mov ecx, dword ptr [esp + 0xc0]
        push ecx
        push edi
        call dword ptr [unit_order_step_41fce0]
    L_4115ac:
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push edx
        push ecx
        lea edx, dword ptr [esi + 0x2c8]
        push eax
        push edx
        call dword ptr [state1_forward_409500_408620]
        mov eax, dword ptr [esi + 0x1bc]
        mov edi, 0x1
        add esp, 0x10
        cmp eax, edi
        mov eax, dword ptr [esi + 0x2c4]
        jnz L_4116a3
        cmp eax, ebp
        jnz L_411623
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0xc]
        lea edx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esi + 0x28c]
        push edx
        push eax
        mov dword ptr [esp + 0x20], ecx
        call dword ptr [obj_init_table_407f40]
        add esp, 0xc
        mov dword ptr [esi + 0x2c4], edi
    L_411623:
        mov eax, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x24]
        lea edx, dword ptr [esp + 0x58]
        push ecx
        push edx
        push -0x1
        push ebp
        push 0xc
        push eax
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_411678
        mov ecx, dword ptr [esp + 0x88]
        mov edx, dword ptr [esp + 0x8c]
        mov eax, dword ptr [esp + 0x90]
        mov dword ptr [esi + 0x2a0], ecx
        mov dword ptr [esi + 0x2a4], edx
        lea edx, dword ptr [esi + 0x28c]
        mov dword ptr [esi + 0x2a8], eax
        push edx
        jmp L_411737
    L_411678:
        mov ecx, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2a0]
        add ecx, 0x20
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        lea edx, dword ptr [esi + 0x28c]
        push edx
        jmp L_411737
    L_4116a3:
        cmp eax, edi
        jnz L_41173f
        lea edi, dword ptr [esi + 0x28c]
        push edi
        call dword ptr [obj_clear_list_407fe0]
        push edi
        call dword ptr [field0_zero_408010]
        add esp, 0x8
        test al, 0x1
        jz L_4116cc
        mov dword ptr [esi + 0x2c4], ebp
        jmp L_41173f
    L_4116cc:
        mov edx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x24]
        lea ecx, dword ptr [esp + 0x58]
        push eax
        push ecx
        push -0x1
        push ebp
        push 0xc
        push edx
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_411717
        mov eax, dword ptr [esp + 0x88]
        mov ecx, dword ptr [esp + 0x8c]
        mov edx, dword ptr [esp + 0x90]
        mov dword ptr [esi + 0x2a0], eax
        mov dword ptr [esi + 0x2a4], ecx
        mov dword ptr [esi + 0x2a8], edx
        jmp L_411736
    L_411717:
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esi + 0x2a0]
        add eax, 0x20
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
    L_411736:
        push edi
    L_411737:
        call dword ptr [effect_slots20_update_407ad0]
        add esp, 0x4
    L_41173f:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        test eax, eax
        jnz L_41176b
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_class_41fae0]
        push eax
        lea eax, dword ptr [esi + 0x1a4]
        push eax
        call dword ptr [ramp_clamp_42b290]
        add esp, 0xc
    L_41176b:
        mov ecx, dword ptr [esp + 0xa8]
    L_411772:
        cmp dword ptr [esi + 0x3c], 0x9
        jnz L_411789
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push ecx
        call dword ptr [timer_wrap_420920]
        add esp, 0xc
    L_411789:
        mov eax, dword ptr [esi + 0x1b0]
        push 0x3
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
        jmp L_41342b
    L_41179f:
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4117b3:
        lea ecx, dword ptr [esi + 0x28c]
        push ecx
        call dword ptr [always_true]
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x4
        cmp eax, 0x9
        jz L_411814
        mov edi, dword ptr [esp + 0xa8]
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        push esi
        push eax
        push edi
        mov dword ptr [esi + 0x270], eax
        call dword ptr [unit_anim_state_update_4213a0]
        push esi
        call dword ptr [field3c_in_10_12]
        add esp, 0x20
        test eax, eax
        jnz L_411814
        mov eax, dword ptr [esi + 0x27c]
        cmp eax, ebp
        jz L_411814
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x27c], ebp
    L_411814:
        mov edx, dword ptr [esi + 0x270]
        push edx
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_41342b
    L_411829:
        push esi
        call dword ptr [list_pick_first_41b830]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_41183d:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov edx, dword ptr [ecx]
        mov dword ptr [edi], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edi + 0x8], ecx
        jmp L_41342b
    L_411861:
        add eax, 0xfffffde7
        cmp eax, 0x2a
        ja L_41342b
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_413618]
        cmp edx, 0
        je L_4119b5
        cmp edx, 1
        je L_411491
        cmp edx, 2
        je L_411f1e
        cmp edx, 3
        je L_411f40
        cmp edx, 4
        je L_412102
        cmp edx, 5
        je L_41236e
        cmp edx, 6
        je L_41187e
        cmp edx, 7
        je L_41188d
        cmp edx, 8
        je L_41214c
        cmp edx, 9
        je L_4121b2
        cmp edx, 10
        je L_41225e
        cmp edx, 11
        je L_41342b
        int 3  // Sprungtabelle 0x4135e8 (12 Einträge), edx vorher geprüft
    L_41187e:
        push edi
        push esi
        call dword ptr [send_113_416750]
        add esp, 0x8
        jmp L_41342b
    L_41188d:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0xb4]
        xor ebp, ebp
        mov ecx, dword ptr [eax + 0x14]
        lea edx, dword ptr [eax + 0xd0]
        mov dword ptr [esp + 0x5c], ecx
        mov dword ptr [esp + 0x58], ebx
        mov dword ptr [esp + 0x94], ebp
        mov dword ptr [esp + 0x7c], eax
        mov dword ptr [esp + 0x78], edx
        mov dword ptr [esp + 0x80], 0x1
        mov dword ptr [esp + 0x84], ebp
        mov dword ptr [esp + 0x88], 0x3f800000
        mov dword ptr [esp + 0x8c], ebp
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x6c], ebp
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x74], ebp
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x62
        jz L_411919
        cmp eax, 0x63
        jz L_411919
        cmp eax, 0x5c
        jz L_411919
        cmp eax, 0x5d
        jz L_411919
        cmp eax, 0x68
        jz L_411919
        cmp eax, 0x69
        jnz L_41193a
    L_411919:
        cmp dword ptr [esi + 0x20], ebp
        jl L_41192b
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_41192b:
        mov dword ptr [esp + 0x58], 0xc2
        mov dword ptr [esp + 0x94], ebx
    L_41193a:
        lea eax, dword ptr [esp + 0x58]
        push ebp
        push eax
        push 0x113
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_4119a8
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_41197c
        mov eax, dword ptr [edi + 0x10]
        push ebp
        push eax
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_41197c:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0xa8]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push esi
        push eax
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_4119a8:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4119b5:
        mov ebx, 0x1
        xor ebp, ebp
        mov dword ptr [esi + 0x6c], ebx
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        mov dword ptr [esp + 0x10], ebp
        jz L_4119d4
        cmp eax, 0x7
        jnz L_411b73
    L_4119d4:
        mov edi, dword ptr [esp + 0xb8]
        cmp edi, ebp
        jz L_411b7a
        cmp dword ptr [edi + 0x8], ebx
        jnz L_411a07
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [edi + 0xc]
        push ebp
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x414
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_411a07:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9f0]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        test eax, eax
        jnz L_411a3c
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_411b7a
        jmp L_411a53
    L_411a3c:
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_411b7a
    L_411a53:
        mov edx, dword ptr [ecx + 0xc8]
        push ebp
        push ebp
        push 0x17
        push edx
        mov dword ptr [esp + 0x20], ebx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x10]
        push ebp
        push ecx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2c8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_411adc
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_411adc:
        mov eax, dword ptr [esi + 0x304]
        cmp eax, ebp
        jz L_411af5
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x304], ebp
    L_411af5:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [esi + 0x274]
        or ecx, 0x40
        mov eax, 0x8
        mov dword ptr [esi + 0x274], ecx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_class_41fae0]
        add esp, 0x8
        cmp eax, 0x3
        jz L_411b62
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push eax
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
    L_411b62:
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        jmp L_411b7a
    L_411b73:
        mov edi, dword ptr [esp + 0xb8]
    L_411b7a:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_41342b
        cmp eax, 0x7
        jz L_41342b
        cmp eax, 0xd
        jz L_41342b
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        cmp edi, ebp
        jz L_411ed5
        cmp dword ptr [edi + 0x8], ebx
        jnz L_411bd6
        mov edx, dword ptr [esi + 0x26c]
        add edi, 0xc
        push ebp
        push edi
        mov eax, dword ptr [edx + 0xcc]
        push 0x414
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_411bd6:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_411be7
        mov ecx, dword ptr [esi + 0x38]
        mov dword ptr [esi + 0x40], ecx
        mov edx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x44], edx
    L_411be7:
        cmp dword ptr [esi + 0x38], ebx
        jnz L_411bf1
        cmp dword ptr [esi + 0x3c], ebx
        jz L_411bf4
    L_411bf1:
        mov dword ptr [esi + 0x48], ebp
    L_411bf4:
        mov eax, dword ptr [esp + 0xb8]
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [eax + 0xc]
        lea ebx, dword ptr [eax + 0xc]
        push edi
        fstp dword ptr [edi]
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x5c]
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_411c53
        mov word ptr [esi + 0x54], 0x1
        jmp L_411c57
    L_411c53:
        mov word ptr [esi + 0x54], bp
    L_411c57:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        mov eax, dword ptr [ecx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f9f0]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        test eax, eax
        jnz L_411ca4
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_411cc1
        jmp L_411cb7
    L_411ca4:
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_411cc1
    L_411cb7:
        cmp dword ptr [esp + 0x10], ebp
        jz L_411e28
    L_411cc1:
        mov ecx, dword ptr [ecx + 0x10]
        push ebp
        push ecx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2c8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_411d2d
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_411d2d:
        mov eax, dword ptr [esi + 0x304]
        cmp eax, ebp
        jz L_411d46
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x304], ebp
    L_411d46:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [esi + 0x274]
        or ecx, 0x40
        mov dword ptr [esi + 0x274], ecx
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_411ddd
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_411ddd
        mov edi, dword ptr [esp + 0xb8]
        mov eax, 0xd
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [edi + 0x14], 0xc2c80000
        mov edx, dword ptr [esi + 0x26c]
        push 0x1
        push ebx
        mov eax, dword ptr [edx + 0xcc]
        push 0x414
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        push eax
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        jmp L_411eb6
    L_411ddd:
        mov eax, 0x8
        push ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        mov edi, dword ptr [esp + 0xc8]
        add esp, 0x10
        push eax
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        jmp L_411eb6
    L_411e28:
        mov edi, dword ptr [esp + 0xb8]
        mov eax, dword ptr [edi + 0x34]
        test ah, 0x8
        jnz L_411eb6
        test ah, 0x2
        jz L_411eb6
        mov ecx, dword ptr [ecx + 0x1c]
        push ebp
        push ecx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_411e5c
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_411eaa
    L_411e5c:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_411e86
        fld dword ptr [edi]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_411e8b
    L_411e86:
        mov eax, 0x6
    L_411e8b:
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_411eaa:
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
    L_411eb6:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esp + 0xa8]
        push esi
        push eax
        push ecx
        call dword ptr [unit_anim_state_update_4213a0]
        push edi
        push esi
        call dword ptr [low_health_notify_42c760]
        add esp, 0x14
    L_411ed5:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, 0x100
        test eax, edi
        jnz L_41342b
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_41342b
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, edi
        jmp L_413428
    L_411f1e:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_411474
        cmp esi, 0x9
        jz L_411474
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_411f40:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        mov ecx, dword ptr [esi + 0x64]
        push esi
        and ecx, 0x3
        cmp ecx, edi
        jnz L_411f6d
        call dword ptr [move_value_42b260]
        add esp, 0x4
        jmp L_41342b
    L_411f6d:
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_41200d
        cmp eax, 0
        je L_411ff9
        cmp eax, 1
        je L_41200d
        cmp eax, 2
        je L_411fe2
        cmp eax, 3
        je L_411faf
        int 3  // Sprungtabelle 0x413644 (4 Einträge), eax vorher geprüft
    L_411faf:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41200d
    L_411fe2:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_41200a
    L_411ff9:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_41200a:
        fstp dword ptr [eax + 0x44]
    L_41200d:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0xc4], ebp
        and al, 0xfc
        mov dword ptr [esi + 0xc0], ebp
        or eax, edi
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0xe8], ebp
        ja L_4120f7
        cmp eax, 0
        je L_4120d8
        cmp eax, 1
        je L_4120c6
        cmp eax, 2
        je L_41209c
        cmp eax, 3
        je L_412043
        int 3  // Sprungtabelle 0x413654 (4 Einträge), eax vorher geprüft
    L_412043:
        mov edx, dword ptr [esp + 0xa8]
        mov eax, 0x11
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov ecx, dword ptr [esi + 0x270]
        push esi
        push ecx
        push edx
        call dword ptr [unit_anim_state_update_4213a0]
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [eax + 0xc4]
        push ebp
        push 0x80000
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [eax + 0x44]
        jmp L_412781
    L_41209c:
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        push ebp
        push 0x80000
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        fstp dword ptr [eax + 0x44]
        jmp L_412781
    L_4120c6:
        push ebp
        mov dword ptr [esi + 0x68], 0x3f800000
        push 0x80000
        jmp L_412781
    L_4120d8:
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [eax + 0x44]
    L_4120f7:
        push ebp
        push 0x80000
        jmp L_412781
    L_412102:
        xor ebp, ebp
        mov dword ptr [esi + 0xec], edi
        cmp edi, ebp
        jle L_41342b
        mov eax, dword ptr [esp + 0xb8]
        add esi, 0xf8
    L_41211f:
        cmp ebp, 0x8
        jge L_41342b
        mov edx, eax
        mov ecx, esi
        inc ebp
        add eax, 0xc
        mov ebx, dword ptr [edx]
        add esi, 0xc
        mov dword ptr [ecx], ebx
        cmp ebp, edi
        mov ebx, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], ebx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        jl L_41211f
        jmp L_41342b
    L_41214c:
        mov eax, dword ptr [esp + 0xb8]
        xor ebp, ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x26c]
        jz L_41218f
        mov ecx, dword ptr [eax + 0xc4]
        mov ebx, dword ptr [esi + 0x2c8]
        add esi, 0x2c8
        add ecx, 0x54
        add eax, 0x20
        xor edx, edx
        cmp ebx, ebp
        push ecx
        setz dl
        push eax
        push edx
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_41342b
    L_41218f:
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        add esi, 0x2c8
        push ecx
        push eax
        push edi
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_41342b
    L_4121b2:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        test byte ptr [esi + 0x28], 0x1
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        sub edi, 0x3
        jz L_412218
        dec edi
        jnz L_41342b
        mov eax, dword ptr [esi + 0x300]
        dec eax
        mov dword ptr [esi + 0x300], eax
        jnz L_41342b
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
        jmp L_41342b
    L_412218:
        mov ecx, dword ptr [esi + 0x300]
        push esi
        inc ecx
        mov dword ptr [esi + 0x300], ecx
        mov eax, dword ptr [esi + 0x28]
        or al, 0x10
        mov dword ptr [esi + 0x28], eax
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_41342b
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_41342b
    L_41225e:
        mov eax, dword ptr [esp + 0xb8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_412276
        mov edi, dword ptr [esi + 0x28]
        not edi
        shr edi, 0xe
        and edi, 0x1
    L_412276:
        cmp edi, ebp
        jz L_4122c7
        mov edi, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        or edi, 0x5000
        mov dword ptr [esi + 0x28], edi
        mov eax, dword ptr [esi + 0x270]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x2000000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x304]
        mov dword ptr [esi + 0x68], ebp
    L_4122ab:
        cmp eax, ebp
        jz L_41342b
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x304], ebp
        jmp L_41342b
    L_4122c7:
        mov ecx, dword ptr [esi + 0x28]
        and ch, 0xbf
        or ch, 0x10
        mov dword ptr [esi + 0x28], ecx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        mov ecx, 0x3f800000
        jz L_4122fe
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_412304
    L_4122fe:
        mov dword ptr [esi + 0x1b8], ecx
    L_412304:
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x3
        ja L_412322
        cmp eax, 0
        je L_41231b
        cmp eax, 1
        je L_412316
        cmp eax, 2
        je L_412316
        cmp eax, 3
        je L_412316
        int 3  // Sprungtabelle 0x413664 (4 Einträge), eax vorher geprüft
    L_412316:
        mov dword ptr [esi + 0x68], ecx
        jmp L_412322
    L_41231b:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_412322:
        cmp dword ptr [esi + 0x304], ebp
        jnz L_41342b
        lea edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push ebp
        push ebp
        push ebp
        push ebp
        push ecx
        push 0x3f19999a
        push 0x6f7
        push eax
        push 0x6
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0xbf800000
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x304], eax
        jmp L_41342b
    L_41236e:
        mov ecx, dword ptr [esp + 0xb4]
        push ecx
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_41238a:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f9f0]
        add esp, 0x4
        test eax, eax
        jz L_41342b
        mov eax, dword ptr [esi + 0x28]
        test edi, edi
        jz L_4123b6
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
        jmp L_41342b
    L_4123b6:
        and ah, 0xfe
        mov dword ptr [esi + 0x28], eax
        jmp L_41342b
    L_4123c1:
        cmp eax, 0x26d
        ja L_412b3c
        jz L_412a59
        add eax, 0xfffffdba
        cmp eax, 0x26
        ja L_41342b
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4136a4]
        cmp ecx, 0
        je L_4123ef
        cmp ecx, 1
        je L_412836
        cmp ecx, 2
        je L_412945
        cmp ecx, 3
        je L_411474
        cmp ecx, 4
        je L_412985
        cmp ecx, 5
        je L_412993
        cmp ecx, 6
        je L_412445
        cmp ecx, 7
        je L_412876
        cmp ecx, 8
        je L_4126b0
        cmp ecx, 9
        je L_4127a0
        cmp ecx, 10
        je L_4125d8
        cmp ecx, 11
        je L_41342b
        int 3  // Sprungtabelle 0x413674 (12 Einträge), ecx vorher geprüft
    L_4123ef:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_first_atd0_423c80]
        mov ebx, eax
        mov eax, dword ptr [esp + 0xbc]
        push eax
        push edi
        push esi
        call dword ptr [list_select_entry_423930]
        mov ecx, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        push ebp
        push ecx
        push esi
        mov edi, eax
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0x1c
        cmp ebx, ebp
        jz L_41243a
        cmp edi, ebp
        jz L_41243a
        mov edx, dword ptr [edi + 0x1c]
        mov eax, dword ptr [ebx + 0x1c]
        push edx
        push eax
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
        add esp, 0xc
    L_41243a:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfe
        jmp L_413428
    L_412445:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push edi
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x24], eax
        jz L_41342b
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_4124b0
        cmp eax, 0x3
        ja L_4124b0
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_4124b0:
        cmp edi, ebp
        jz L_41342b
        mov ebx, dword ptr [esp + 0xb8]
        push edi
        push ebx
        push esi
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_41342b
        mov ecx, dword ptr [esi + 0x28]
        push ebp
        and ch, 0xfd
        push ebp
        mov dword ptr [esi + 0x28], ecx
        mov ecx, dword ptr [esi + 0x26c]
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x14
        cmp eax, ebp
        jz L_41250d
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41250d:
        push 0x30
        lea ecx, dword ptr [esp + 0x5c]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x64]
        push edx
        push eax
        mov dword ptr [esp + 0x6c], 0x1
        mov dword ptr [esp + 0x70], edi
        mov dword ptr [esp + 0x78], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0xe8], ebp
        and al, 0xfd
        mov dword ptr [esi + 0x28], eax
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x18
        cmp eax, ebp
        jz L_41257a
        lea edx, dword ptr [esp + 0x98]
        lea ecx, dword ptr [esp + 0x14]
        push edx
        push ecx
        push eax
        call dword ptr [locator_pos_dir_get_423de0]
        add esp, 0xc
        jmp L_412597
    L_41257a:
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x14], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x18], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x1c], edx
    L_412597:
        lea eax, dword ptr [esp + 0x28]
        push ebp
        lea ecx, dword ptr [esi + 0x10]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        push edx
        push eax
        call dword ptr [locator_find_or_default_42d480]
        add esp, 0x14
    L_4125b3:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_41342b
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_41342b
    L_4125d8:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        mov edx, dword ptr [esi + 0x26c]
        cmp dword ptr [edx + 0x10], edi
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_41342b
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_412657
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_412657:
        push 0x30
        lea ecx, dword ptr [esp + 0x5c]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x64]
        push edx
        push eax
        mov dword ptr [esp + 0x6c], 0x6
        mov dword ptr [esp + 0x70], edi
        mov dword ptr [esp + 0x94], 0x40a00000
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x164], ebp
        mov dword ptr [esi + 0x16c], 0xbf800000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        jmp L_412b17
    L_4126b0:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_4126e3
        cmp edi, ebp
        jz L_41342b
        cmp eax, 0x1
        jc L_41342b
    L_4126e3:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41272b
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41272b:
        push 0x30
        lea eax, dword ptr [esp + 0x5c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x64]
        push ecx
        push edx
        mov dword ptr [esp + 0x6c], 0x5
        mov dword ptr [esp + 0x94], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x14
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        jz L_412773
        or eax, 0x100000
        jmp L_412778
    L_412773:
        and eax, 0xffefffff
    L_412778:
        push ebp
        mov dword ptr [esi + 0x28], eax
        push 0x8000000
    L_412781:
        mov eax, dword ptr [esi + 0x26c]
        push 0x283
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41342b
    L_4127a0:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x8
        cmp ecx, 0x5
        jnz L_41342b
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_41281e
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_41281e:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        mov dword ptr [esi + 0xe8], 0x0
        jmp L_41342b
    L_412836:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esp + 0xbc]
        mov eax, dword ptr [esi + 0x26c]
        push edx
        push edi
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_41342b
    L_412876:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_4128ca
        cmp eax, 0x3
        ja L_4128ca
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_4128ca:
        xor ebp, ebp
        cmp edi, ebp
        jz L_41342b
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0x6c], ebp
        push esi
        mov dword ptr [esi + 0xc0], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x34]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x3c], 0x3
        mov dword ptr [esp + 0x4c], ecx
        lea ecx, dword ptr [esp + 0x3c]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x54], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x6c], 0x3f800000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x1c
        mov dword ptr [esi + 0xe8], ebp
        jmp L_41342b
    L_412945:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0xb4]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_412985:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_412993:
        mov eax, dword ptr [esi + 0x304]
        xor ebp, ebp
        cmp edi, ebp
        jz L_4122ab
        cmp eax, ebp
        jnz L_41342b
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x18], 0xbf800000
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_4129e4
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [esp + 0x10], 0x3f666666
        mov eax, 0x8
        jmp L_412a26
    L_4129e4:
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        test eax, eax
        jz L_412a11
        mov dword ptr [esp + 0x20], 0x3f4ccccd
        mov dword ptr [esp + 0x10], 0x3f733333
        mov eax, 0x7
        jmp L_412a26
    L_412a11:
        mov dword ptr [esp + 0x20], 0x3f19999a
        mov dword ptr [esp + 0x10], 0x3f800000
        mov eax, 0x6
    L_412a26:
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        mov ecx, dword ptr [esp + 0x24]
        push ebp
        push ebp
        push ebp
        push ebp
        push edx
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push 0x6f7
    L_412a44:
        push edx
        push eax
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x304], eax
        jmp L_41342b
    L_412a59:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_412abe
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_412abe:
        push 0x30
        lea ecx, dword ptr [esp + 0x2c]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xc4]
        add esp, 0xc
        cmp eax, ebp
        mov dword ptr [esp + 0x28], 0xb
        jz L_412aff
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x34], 0x1
        mov dword ptr [esp + 0x38], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x3c], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x40], edx
        jmp L_412b03
    L_412aff:
        mov dword ptr [esp + 0x34], ebp
    L_412b03:
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x28]
        push eax
        push ecx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
    L_412b17:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_41342b
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_41342b
    L_412b3c:
        cmp eax, 0x27e
        ja L_41330a
        jz L_4132b5
        add eax, 0xfffffd92
        cmp eax, 0xe
        ja L_41342b
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4136e4]
        cmp edx, 0
        je L_412d12
        cmp edx, 1
        je L_413160
        cmp edx, 2
        je L_412f18
        cmp edx, 3
        je L_412b6a
        cmp edx, 4
        je L_412bf7
        cmp edx, 5
        je L_41342b
        int 3  // Sprungtabelle 0x4136cc (6 Einträge), edx vorher geprüft
    L_412b6a:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x8
        cmp eax, ebp
        jz L_412bc9
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_412bc9:
        push 0x30
        lea ecx, dword ptr [esp + 0x5c]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x64]
        push edx
        push eax
        mov dword ptr [esp + 0x6c], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_41342b
    L_412bf7:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        cmp eax, 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f9f0]
        add esp, 0x4
        test eax, eax
        jnz L_41342b
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_id_in_list_42e1d0]
        add esp, 0x4
        test eax, eax
        jz L_41342b
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_412c69
        cmp eax, 0x3
        ja L_412c69
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_412c69:
        xor ebp, ebp
        cmp edi, ebp
        jz L_41342b
        mov eax, dword ptr [esi + 0x28]
        push esi
        or ah, 0x2
        mov dword ptr [esi + 0x28], eax
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        test eax, eax
        jz L_412ca0
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        add esp, 0x4
        mov dword ptr [eax + 0x10], edi
        jmp L_4125b3
    L_412ca0:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x14
        cmp eax, ebp
        jz L_412cd2
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_412cd2:
        push 0x30
        lea edx, dword ptr [esp + 0x5c]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x64]
        push eax
        push ecx
        mov dword ptr [esp + 0x6c], 0x1
        mov dword ptr [esp + 0x70], edi
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x14
        and al, 0xfd
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x28], eax
        jmp L_4125b3
    L_412d12:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        xor ebx, ebx
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        mov edx, dword ptr [esi + 0x26c]
        push edi
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0x8
        test eax, eax
        jnz L_412d47
        mov ebx, 0x1
    L_412d47:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41342b
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        cmp ebx, ebp
        jnz L_41342b
        cmp edi, ebp
        jz L_41342b
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea ecx, dword ptr [esp + 0x40]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [edi]
        mov dword ptr [esp + 0x48], 0xc
        mov dword ptr [esp + 0x58], edx
        lea edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [edi + 0x4]
        push edx
        mov dword ptr [esp + 0x60], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [edi + 0x8]
        push eax
        mov dword ptr [esp + 0x68], ecx
        mov dword ptr [esp + 0x78], 0x3f800000
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [esp + 0x60]
        lea edi, dword ptr [esi + 0x18c]
        mov eax, 0xa
        mov ecx, edi
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esp + 0x64]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x68]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [esi + 0xc0], ebp
        fld dword ptr [esp + 0x60]
        mov dword ptr [ecx + 0x8], edx
        mov edx, dword ptr [esi + 0x28]
        and dh, 0xfd
        mov dword ptr [esi + 0x174], ebp
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esp + 0x64]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x68]
        fsub dword ptr [eax + 0x28]
        lea eax, dword ptr [esp + 0x3c]
        push eax
        fstp dword ptr [esp + 0x48]
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x40]
        fstp st
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [edx + 0x8], eax
        fld dword ptr [edi]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x190]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esi + 0x194]
        fstp dword ptr [esp + 0x48]
        lea ecx, dword ptr [esp + 0x40]
        push ecx
        push esi
        call dword ptr [jump_arc_setup_424d90]
        fld dword ptr [esi + 0x178]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x34
        fnstsw ax
        test ah, 0x1
        jnz L_412eec
        cmp dword ptr [esi + 0x27c], ebp
        jnz L_412eec
        mov edx, dword ptr [esp + 0xa8]
        push 0x1
        push 0x1
        push ebp
        push edx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x27c], eax
    L_412eec:
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x40000
        push 0x283
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        push ebp
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x18
        jmp L_41342b
    L_412f18:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        cmp eax, 0xf
        jz L_41342b
        cmp edi, 0xd0
        jc L_412fb8
        cmp edi, 0xd1
        ja L_412fb8
        call dword ptr [global_5b7b3c_get]
        lea edx, dword ptr [edi + edi*4]
        shl edx, 0x3
        sub edx, edi
        fld dword ptr [eax + edx*4 + 0x44]
        mov eax, dword ptr [esi + 0x25c]
        fmul dword ptr ds:[0x55c370]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [esi + 0x26c]
        fstp st
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_412fa2
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [ecx + 0x84], edx
    L_412fa2:
        push esi
        call dword ptr [clear_flag800_42c810]
        add esp, 0x4
    L_412fab:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_412fb8:
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        mov eax, dword ptr [esi + 0x26c]
        push edi
        push eax
        call dword ptr [list_find_msg_23d_423d50]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x8
        cmp ebx, ebp
        jz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        mov ebx, dword ptr [ebx + 0x1c]
        add esp, 0x4
        sub ebx, 0xc3
        jz L_4130a8
        dec ebx
        jnz L_41342b
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41301f
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41301f:
        push 0x30
        lea edx, dword ptr [esp + 0x2c]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xc4]
        mov dword ptr [esp + 0x34], 0x9
        mov dword ptr [esp + 0x38], edi
        mov dword ptr [esp + 0x3c], ebp
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x48], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x4c], eax
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [eax + 0x20]
        mov edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x54], edx
        lea edx, dword ptr [esp + 0x34]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push eax
        mov dword ptr [esp + 0x60], ecx
        mov dword ptr [esp + 0x64], 0x40000000
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_41342b
    L_4130a8:
        push esi
        call dword ptr [reset_state_424f30]
        mov ebx, dword ptr [esp + 0xbc]
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebp
        jz L_41342b
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_41342b
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_41342b
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_41310a
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41310a:
        push 0x30
        lea edx, dword ptr [esp + 0x2c]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x34]
        push eax
        push ecx
        mov dword ptr [esp + 0x3c], 0x9
        mov dword ptr [esp + 0x40], edi
        mov dword ptr [esp + 0x44], ebx
        mov dword ptr [esp + 0x64], 0x41700000
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_41342b
    L_413160:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41342b
        cmp eax, 0x9
        jz L_41342b
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41342b
        mov edx, dword ptr [esp + 0xb8]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_4131a7
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_41342b
    L_4131a7:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0xf
        cmp eax, ebx
        jnz L_4131cd
        fild dword ptr [esp + 0xb4]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    L_4131cd:
        test byte ptr [esi + 0x28], 0x10
        jnz L_41342b
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jle L_41342b
        mov eax, dword ptr [esp + 0xa8]
        push ebp
        push 0x1
        push 0x21e
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x18
        cmp eax, ebp
        jz L_413221
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_413221:
        push 0x30
        lea edx, dword ptr [esp + 0x2c]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0xc4]
        fild dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x34], 0x11
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x38], ecx
        lea ecx, dword ptr [esp + 0x34]
        fst dword ptr [esp + 0x30]
        fstp dword ptr [esp + 0x5c]
        push ecx
        push eax
        mov dword ptr [esp + 0x44], edx
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x38], ebx
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x70], edx
        mov dword ptr [esi + 0x74], ebp
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push 0x200
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_41342b
    L_4132b5:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_4132d7
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_4132d7:
        mov ecx, dword ptr [esp + 0xb8]
        xor ebp, ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x7c], 0x1
        jmp L_41342b
    L_41330a:
        cmp eax, 0xc15
        ja L_413410
        jz L_413363
        cmp eax, 0x27f
        jz L_41334e
        cmp eax, 0x41a
        jnz L_41342b
        mov eax, dword ptr [esp + 0xb8]
        test eax, eax
        jz L_41342b
        mov edx, dword ptr [esi + 0x270]
        push edx
        push eax
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_41342b
    L_41334e:
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        jmp L_41342b
    L_413363:
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x98]
        push eax
        lea edx, dword ptr [edi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0xa4], 0x0
        mov dword ptr [esp + 0xa8], 0xbf800000
        mov dword ptr [esp + 0xac], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        test ah, 0x2
        jnz L_4133be
        fld dword ptr [edi + 0x4c]
        fsub dword ptr ds:[0x55c354]
        lea eax, dword ptr [edi + 0x44]
        push eax
        push esi
        fstp dword ptr [edi + 0x4c]
        call dword ptr [raise_to_ground_42aca0]
        add esp, 0x8
    L_4133be:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x14]
        add edi, 0x44
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x24]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push esi
        call dword ptr [yaw_sincos_set_420980]
        add esp, 0x18
        jmp L_41342b
    L_413410:
        sub eax, 0xc17
        jz L_413422
        dec eax
        jnz L_41342b
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfd
        jmp L_413428
    L_413422:
        mov eax, dword ptr [esi + 0x2c]
        or ah, 0x2
    L_413428:
        mov dword ptr [esi + 0x2c], eax
    L_41342b:
        mov eax, dword ptr [esp + 0xb0]
        mov ecx, dword ptr [esp + 0xb4]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xc4]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0xb8]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0xb8]
        push edx
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x94
        ret
    }
}
RE_HOOK(0x410cf0, entry_ca_message_410cf0, "8b 4c 24 04 81 ec 94 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xc8 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. sprite_effects_init_408520, effects_sprites_init_407910, global_5b7b3c_get,
// pow_path_by_unit_type_49b850; Texte "manims", "EXPORT/Pows/TCapMaMAnims.pow"; 10 Sprungtabellen als cmp/je-Kette.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x413930
__declspec(naked) int __cdecl entry_c8_message_413930(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x90
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x9c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        push edi
        mov edi, dword ptr [esp + 0xb4]
        cmp eax, 0x24d
        ja L_414de8
        cmp eax, 0x24d
        jz L_414da8
        cmp eax, 0x21a
        ja L_4146f9
        jz L_4146d5
        cmp eax, 0x118
        ja L_414008
        jz L_413ff7
        dec eax
        cmp eax, 0x34
        ja L_415f91
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4161d0]
        cmp edx, 0
        je L_4139a3
        cmp edx, 1
        je L_413cc9
        cmp edx, 2
        je L_413dbf
        cmp edx, 3
        je L_413f06
        cmp edx, 4
        je L_413fd1
        cmp edx, 5
        je L_413e5f
        cmp edx, 6
        je L_415f91
        int 3  // Sprungtabelle 0x4161b4 (7 Einträge), edx vorher geprüft
    L_4139a3:
        mov eax, dword ptr [esp + 0xb0]
        mov ecx, dword ptr [esp + 0xa4]
        mov dword ptr [esi + 0x26c], eax
        lea edx, dword ptr [esp + 0x20]
        lea eax, dword ptr [esi + 0x2b8]
        xor ebp, ebp
        push edx
        push eax
        mov dword ptr [esp + 0x18], ebp
        xor ebx, ebx
        mov dword ptr [esi + 0x2f0], ebp
        mov dword ptr [esp + 0x30], 0x1
        mov dword ptr [esp + 0x34], 0xfffff0d9
        mov dword ptr [esp + 0x38], 0x41c80000
        mov dword ptr [esp + 0x3c], 0x40a00000
        mov dword ptr [esp + 0x2c], 0x5
        mov dword ptr [esp + 0x28], ecx
        call dword ptr [sprite_effects_init_408520]
        lea ecx, dword ptr [esi + 0x27c]
        push ecx
        call dword ptr [effects_sprites_init_407910]
        mov dword ptr [esi + 0x2b4], ebp
        mov dword ptr [esi + 0x278], ebp
        mov dword ptr [esi + 0x314], ebp
        mov eax, dword ptr [edi]
        add esp, 0xc
        lea ecx, dword ptr [eax - 0x78]
        cmp ecx, 0x5d
        ja L_413ca9
        xor edx, edx
        mov dl, byte ptr [ecx + re_sw_416220]
        cmp edx, 0
        je L_413a40
        cmp edx, 1
        je L_413c16
        cmp edx, 2
        je L_413c26
        cmp edx, 3
        je L_413c3b
        cmp edx, 4
        je L_413c36
        cmp edx, 5
        je L_413ca9
        int 3  // Sprungtabelle 0x416208 (6 Einträge), edx vorher geprüft
    L_413a40:
        mov eax, dword ptr [esp + 0xb4]
        mov edi, dword ptr [eax]
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        push 0x561120
        shl ecx, 0x3
        sub ecx, edi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_413c0c
        push 0x56111c
    L_413a6e:
        push edi
    L_413a6f:
        call dword ptr [pow_path_by_unit_type_49b850]
        add esp, 0xc
        mov edi, eax
    L_413a79:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x50]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5611c0
    L_413a96:
        push edi
        call dword ptr [file_load_dispatch_545ca0]
        mov ebx, dword ptr [esp + 0xc8]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x34]
        lea edx, dword ptr [ebx + 0x8]
        add esp, 0x14
        rep stosd
        mov eax, dword ptr [edx]
        push ebp
        mov dword ptr [esp + 0x24], eax
        lea eax, dword ptr [esp + 0x24]
        mov ecx, dword ptr [edx + 0x4]
        push ebp
        mov dword ptr [esp + 0x2c], ecx
        mov ecx, dword ptr [esp + 0x58]
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov dword ptr [esp + 0x34], edx
        push ebp
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x0
        fstp dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x54], 0x3f4ccccd
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_413b43
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_413b43:
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x0
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f800000
        push 0x3f19999a
        push 0x4f7
        push edi
        push 0x6
        mov dword ptr [esp + 0x40], 0xbf800000
        call dword ptr [entry_create_493ca0]
        mov edi, dword ptr [esp + 0xcc]
        push ebp
        push ebp
        push 0x216
        push edi
        mov dword ptr [esi + 0x2f4], eax
        call dword ptr [input_dispatch]
        add esp, 0x38
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_413ba1
        or dword ptr [eax + 0xc], 0x8000000
    L_413ba1:
        mov ecx, dword ptr [esi + 0x270]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        mov dword ptr [esi + 0x310], ebp
        mov eax, dword ptr [ebx]
        add eax, -0x7a
        add esp, 0xc
        cmp eax, 0x5b
        ja L_413beb
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_416288]
        cmp ecx, 0
        je L_413bd7
        cmp ecx, 1
        je L_413beb
        int 3  // Sprungtabelle 0x416280 (2 Einträge), ecx vorher geprüft
    L_413bd7:
        push ebp
        push 0xb9
        push 0x23c
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_413beb:
        cmp dword ptr [esp + 0x10], ebp
        jz L_413cba
        mov dword ptr [esi + 0x30c], 0x42a710
        mov eax, dword ptr [esi + 0x28]
        or eax, 0x20000
        jmp L_415f8e
    L_413c0c:
        push 0x561118
        jmp L_413a6e
    L_413c16:
        push 0x561120
        push 0x5b188c
        push eax
        jmp L_413a6f
    L_413c26:
        push 0x5612d4
        push 0x5b188c
        push eax
        jmp L_413a6f
    L_413c36:
        mov ebx, 0x1
    L_413c3b:
        mov edx, dword ptr [esp + 0xb4]
        mov edi, dword ptr [edx]
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        push 0x5612d4
        shl ecx, 0x3
        sub ecx, edi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_413c67
        push 0x56111c
        jmp L_413c6c
    L_413c67:
        push 0x561118
    L_413c6c:
        push edi
        call dword ptr [pow_path_by_unit_type_49b850]
        add esp, 0xc
        cmp ebx, ebp
        mov edi, eax
        mov dword ptr [esp + 0x10], 0x1
        jz L_413a79
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x50]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5610d8
        jmp L_413a96
    L_413ca9:
        push 0x561120
        push 0x561118
        push 0x7a
        jmp L_413a6f
    L_413cba:
        mov dword ptr [esi + 0x30c], 0x424f70
        jmp L_415f91
    L_413cc9:
        mov eax, dword ptr [esi + 0x1f8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_413ce4
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_413ce4:
        mov eax, dword ptr [esi + 0x2f4]
        cmp eax, ebp
        jz L_413cf7
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_413cf7:
        push esi
        call dword ptr [target_release_1c15_416590]
        lea edx, dword ptr [esi + 0x2b8]
        push edx
        call dword ptr [obj_release_nodes_408730]
        lea eax, dword ptr [esi + 0x27c]
        push eax
        call dword ptr [obj_reset_407a80]
        mov eax, dword ptr [esi + 0x1ac]
        add esp, 0xc
        cmp eax, ebp
        jz L_413d31
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_413d31:
        mov ecx, dword ptr [esi + 0xac]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push edx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0xb0]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ecx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_413d73
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_413d73:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x26c]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_415f91
    L_413d94:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_413d94
        jmp L_415f91
    L_413dbf:
        mov ebx, dword ptr [esp + 0xb0]
        mov eax, dword ptr [ebx + 0x10]
        sub eax, 0x3
        jz L_413e09
        sub eax, 0x2
        jnz L_415f91
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        mov ecx, ebx
        add eax, 0x20
        push ecx
        mov ecx, dword ptr [eax + 0xa4]
        add ecx, 0x54
        push edx
        push ecx
        add esi, 0x2b8
        push eax
        push esi
        call dword ptr [draw_anchor_quads_4087c0]
        add esp, 0x14
        jmp L_415f98
    L_413e09:
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x14]
        push 0x0
        push edx
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        mov eax, dword ptr [ebx + 0x8]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x10
        jmp L_415f98
    L_413e5f:
        mov eax, dword ptr [esi + 0x1ec]
        xor ebp, ebp
        cmp eax, ebp
        jg L_415f91
        mov ecx, dword ptr [esp + 0xb0]
        mov eax, dword ptr [ecx + 0x8]
        dec eax
        jz L_413eb2
        dec eax
        jnz L_415f91
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [ecx + 0x18]
        mov eax, dword ptr [esp + 0xb4]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [ecx + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_413eb2:
        fld dword ptr [ecx + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0xb4]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov edx, dword ptr [esi + 0x88]
        push edx
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], ebp
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_413f06:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_413fc1
        cmp eax, 0x9
        jz L_413fc1
        mov eax, dword ptr [esi + 0x1ec]
        xor ebp, ebp
        cmp eax, ebp
        jg L_415f91
        mov eax, dword ptr [esp + 0xb4]
        push ebp
        push ebp
        push 0x118
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x14]
        push edx
        call dword ptr [input_dispatch]
        mov edi, eax
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x14]
        push ebp
        push ecx
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_413f80
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_413f80:
        cmp edi, ebp
        jz L_415f33
        cmp eax, ebp
        jz L_415f33
        mov edx, dword ptr [eax + 0x18]
        mov eax, dword ptr [edi + 0x14]
        test edx, eax
        jz L_415f33
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [eax + 0x9c]
        fnstsw ax
        test ah, 0x41
        jnz L_413fc1
        cmp dword ptr [esi + 0x38], 0x18
        jnz L_415f33
    L_413fc1:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_413fd1:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_413fc1
        cmp eax, 0x9
        jz L_413fc1
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_413ff7:
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_414008:
        add eax, 0xfffffded
        cmp eax, 0x6
        ja L_415f91
        cmp eax, 0
        je L_41401d
        cmp eax, 1
        je L_414232
        cmp eax, 2
        je L_414246
        cmp eax, 3
        je L_4142bb
        cmp eax, 4
        je L_415f91
        cmp eax, 5
        je L_4142cf
        cmp eax, 6
        je L_4142fa
        int 3  // Sprungtabelle 0x4162e4 (7 Einträge), eax vorher geprüft
    L_41401d:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        cmp eax, 0x9
        jz L_41409e
        cmp eax, 0x8
        jz L_41409e
        mov eax, dword ptr [esi + 0x7c]
        push esi
        cmp eax, ebp
        jnz L_41405b
        mov ecx, dword ptr [esp + 0xa8]
        mov edx, dword ptr [esp + 0xb4]
        push ecx
        push edi
        push edx
        call dword ptr [esi + 0x30c]
        push 0x270
        push esi
        call dword ptr [dispatch_if_no_current_42cb70]
        add esp, 0x18
        jmp L_414074
    L_41405b:
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [esp + 0xb4]
        push eax
        push edi
        push ecx
        call dword ptr [unit_order_step_41fce0]
        add esp, 0x10
    L_414074:
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        push edx
        lea edx, dword ptr [esi + 0x2b8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push edx
        call dword ptr [state1_forward_409500_408620]
        add esp, 0x10
    L_41409e:
        mov eax, dword ptr [esi + 0x1bc]
        mov edi, 0x1
        cmp eax, edi
        jnz L_41416b
        lea ebx, dword ptr [esi + 0x27c]
        push ebx
        call dword ptr [field0_zero_408010]
        add esp, 0x4
        test al, 0x1
        jz L_4140ca
        mov dword ptr [esi + 0x2b4], ebp
    L_4140ca:
        cmp dword ptr [esi + 0x2b4], ebp
        jnz L_4140f9
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0xc]
        lea edx, dword ptr [esp + 0x18]
        push edx
        push ebx
        mov dword ptr [esp + 0x20], ecx
        call dword ptr [obj_init_table_407f40]
        add esp, 0xc
        mov dword ptr [esi + 0x2b4], edi
    L_4140f9:
        mov edx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push -0x1
        push ebp
        push 0xc
        push edx
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_414147
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x88]
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [esi + 0x290], eax
        mov dword ptr [esi + 0x294], ecx
        mov dword ptr [esi + 0x298], edx
        jmp L_414202
    L_414147:
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esi + 0x290]
        add eax, 0x20
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        jmp L_414202
    L_41416b:
        cmp dword ptr [esi + 0x2b4], edi
        jnz L_41420b
        lea ebx, dword ptr [esi + 0x27c]
        push ebx
        call dword ptr [obj_clear_list_407fe0]
        push ebx
        call dword ptr [field0_zero_408010]
        add esp, 0x8
        test al, 0x1
        jz L_414198
        mov dword ptr [esi + 0x2b4], ebp
        jmp L_41420b
    L_414198:
        mov eax, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x54]
        push ecx
        push edx
        push -0x1
        push ebp
        push 0xc
        push eax
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_4141e3
        mov ecx, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        mov dword ptr [esi + 0x290], ecx
        mov dword ptr [esi + 0x294], edx
        mov dword ptr [esi + 0x298], eax
        jmp L_414202
    L_4141e3:
        mov ecx, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x290]
        add ecx, 0x20
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
    L_414202:
        push ebx
        call dword ptr [effect_slots20_update_407ad0]
        add esp, 0x4
    L_41420b:
        cmp dword ptr [esi + 0x3c], 0x9
        jnz L_415f91
        mov edx, dword ptr [esi + 0x270]
        mov eax, dword ptr [esp + 0xa4]
        push esi
        push edx
        push eax
        call dword ptr [timer_wrap_420920]
        add esp, 0xc
        jmp L_415f91
    L_414232:
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_414246:
        lea ecx, dword ptr [esi + 0x27c]
        push ecx
        call dword ptr [always_true]
        mov ebx, dword ptr [esp + 0xa8]
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x270], eax
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x20
        add eax, 0x18
        add esp, 0x14
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_4142a6
        mov eax, dword ptr [esi + 0x270]
        push esi
        push eax
        push ebx
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
    L_4142a6:
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_415f98
    L_4142bb:
        push esi
        call dword ptr [list_first_field8_413910]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_4142cf:
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esp + 0xb0]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x54
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        jmp L_415f98
    L_4142fa:
        mov edi, 0x1
        xor ebp, ebp
        mov dword ptr [esi + 0x6c], edi
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        mov ebx, 0x8
        jz L_41431a
        cmp eax, 0x7
        jnz L_414431
    L_41431a:
        mov eax, dword ptr [esp + 0xb4]
        cmp eax, ebp
        jz L_414431
        cmp dword ptr [eax + 0x8], edi
        jnz L_41434f
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, eax
        add ecx, 0xc
        push ebp
        mov eax, dword ptr [edx + 0xcc]
        push ecx
        push 0x414
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41434f:
        mov ecx, dword ptr [esi + 0x26c]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_414431
        mov dword ptr [esi + 0x38], ebx
        mov dword ptr [esi + 0x3c], ebx
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edx, dword ptr [ecx + 0x10]
        push ebp
        push edx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2b8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x20
        cmp eax, ebp
        jz L_4143e3
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_4143e3:
        mov eax, dword ptr [esi + 0x2f4]
        cmp eax, ebp
        jz L_4143fc
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2f4], ebp
    L_4143fc:
        push esi
        call dword ptr [field1b8_one_42a400]
        push esi
        mov dword ptr [esi + 0x1bc], ebp
        call dword ptr [target_release_1c15_416590]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x8
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
    L_414431:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_415f91
        cmp eax, 0x7
        jz L_415f91
        cmp eax, ebx
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        mov eax, dword ptr [esp + 0xb4]
        cmp eax, ebp
        jz L_414689
        cmp dword ptr [eax + 0x8], edi
        jnz L_41448a
        mov ecx, dword ptr [esi + 0x26c]
        add eax, 0xc
        push ebp
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x414
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41448a:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_41449b
        mov eax, dword ptr [esi + 0x38]
        mov ecx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x40], eax
        mov dword ptr [esi + 0x44], ecx
    L_41449b:
        cmp dword ptr [esi + 0x38], edi
        jnz L_4144a5
        cmp dword ptr [esi + 0x3c], edi
        jz L_4144a8
    L_4144a5:
        mov dword ptr [esi + 0x48], ebp
    L_4144a8:
        mov ebx, dword ptr [esp + 0xb4]
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [ebx + 0xc]
        fstp dword ptr [edi]
        fld dword ptr [ebx + 0x10]
        fstp dword ptr [esi + 0x5c]
        push edi
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_414504
        mov word ptr [esi + 0x54], 0x1
        jmp L_414508
    L_414504:
        mov word ptr [esi + 0x54], bp
    L_414508:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_414619
        mov eax, 0x8
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc4], ebp
        push ebp
        push ebp
        mov eax, dword ptr [edx + 0xc8]
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edx, dword ptr [ecx + 0x10]
        push ebp
        push edx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2b8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x20
        cmp eax, ebp
        jz L_4145c9
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_4145c9:
        mov eax, dword ptr [esi + 0x2f4]
        cmp eax, ebp
        jz L_4145e2
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2f4], ebp
    L_4145e2:
        push esi
        call dword ptr [field1b8_one_42a400]
        push esi
        mov dword ptr [esi + 0x1bc], ebp
        call dword ptr [target_release_1c15_416590]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x8
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
        jmp L_41466a
    L_414619:
        mov eax, dword ptr [ebx + 0x34]
        test ah, 0x8
        jnz L_41466a
        test ah, 0x2
        jz L_41466a
        fld dword ptr [ebx]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_41463f
        mov eax, 0x6
    L_41463f:
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        push ebp
        mov ecx, dword ptr [eax + 0xc8]
        push ebp
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41466a:
        mov edx, dword ptr [esi + 0x270]
        mov eax, dword ptr [esp + 0xa4]
        push esi
        push edx
        push eax
        call dword ptr [unit_anim_state_update_4213a0]
        push ebx
        push esi
        call dword ptr [low_health_notify_42c760]
        add esp, 0x14
    L_414689:
        mov eax, dword ptr [esi + 0x2c]
        mov ebx, 0x100
        test eax, ebx
        jnz L_415f91
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_415f91
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, ebx
        mov dword ptr [esi + 0x2c], eax
        jmp L_415f91
    L_4146d5:
        test byte ptr [esi + 0x28], 0x10
        jnz L_413fc1
        test dword ptr [esi + 0x2c], 0x10000
        jnz L_413fc1
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_4146f9:
        add eax, 0xfffffde4
        cmp eax, 0x2f
        ja L_415f91
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_416338]
        cmp ecx, 0
        je L_4148c0
        cmp ecx, 1
        je L_4148e2
        cmp ecx, 2
        je L_414a88
        cmp ecx, 3
        je L_414d8c
        cmp ecx, 4
        je L_414d56
        cmp ecx, 5
        je L_414716
        cmp ecx, 6
        je L_41472c
        cmp ecx, 7
        je L_414b1b
        cmp ecx, 8
        je L_414b81
        cmp ecx, 9
        je L_414c33
        cmp ecx, 10
        je L_414d32
        cmp ecx, 11
        je L_414814
        cmp ecx, 12
        je L_414adb
        cmp ecx, 13
        je L_415f91
        int 3  // Sprungtabelle 0x416300 (14 Einträge), ecx vorher geprüft
    L_414716:
        mov edx, dword ptr [esp + 0xb0]
        push edx
        push esi
        call dword ptr [send_113_416750]
        add esp, 0x8
        jmp L_415f98
    L_41472c:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0xb0]
        xor ebp, ebp
        lea edx, dword ptr [esp + 0x54]
        mov ecx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x78], eax
        push ebp
        add eax, 0xd0
        push edx
        push 0x113
        mov dword ptr [esp + 0x64], ecx
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x80], eax
        mov dword ptr [esp + 0x88], 0x1
        mov dword ptr [esp + 0x9c], ebp
        mov dword ptr [esp + 0x8c], ebp
        mov dword ptr [esp + 0x90], 0x3f800000
        mov dword ptr [esp + 0x94], ebp
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x6c], ebp
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x74], ebp
        mov dword ptr [esp + 0x78], ebp
        mov dword ptr [esp + 0x7c], ebp
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_414807
        mov eax, dword ptr [edi + 0x10]
        mov ecx, dword ptr [edi + 0x1c]
        push eax
        push ecx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_4147db
        mov edx, dword ptr [edi + 0x10]
        push ebp
        push edx
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_4147db:
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0xa4]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        push ebx
        push esi
        push edx
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov eax, dword ptr [edi + 0x10]
        mov ecx, dword ptr [esi + 0x26c]
        push eax
        push ecx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_414807:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_414814:
        mov eax, dword ptr [esi + 0x310]
        xor ebp, ebp
        cmp eax, ebp
        jz L_414831
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push eax
        push edx
        call dword ptr [set_flag40_423ca0]
        add esp, 0xc
    L_414831:
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_atd0_423c80]
        mov ecx, dword ptr [esp + 0xb8]
        mov edx, dword ptr [esp + 0xb4]
        push ecx
        push edx
        push esi
        mov edi, eax
        call dword ptr [list_select_entry_423930]
        mov ecx, dword ptr [esi + 0x310]
        add esp, 0x10
        cmp ecx, ebp
        jz L_414888
        cmp eax, ebp
        jz L_414880
        mov eax, dword ptr [eax + 0x10]
        push 0x1
        mov dword ptr [esi + 0x310], eax
        push eax
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [set_flag40_423ca0]
        jmp L_41489e
    L_414880:
        mov dword ptr [esi + 0x310], ebp
        jmp L_4148a1
    L_414888:
        cmp edi, ebp
        jz L_4148a1
        cmp eax, ebp
        jz L_4148a1
        mov ecx, dword ptr [eax + 0x1c]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
    L_41489e:
        add esp, 0xc
    L_4148a1:
        mov ebx, dword ptr [esi + 0x2c]
        push ebp
        and bh, 0xfe
        mov dword ptr [esi + 0x2c], ebx
        mov eax, dword ptr [esi + 0x1b4]
        push eax
        push esi
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0xc
        jmp L_415f91
    L_4148c0:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_413fc1
        cmp esi, 0x9
        jz L_413fc1
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_4148e2:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        mov ecx, dword ptr [esi + 0x64]
        mov edx, dword ptr [esp + 0xb0]
        and ecx, 0x3
        cmp ecx, edx
        jnz L_414916
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        jmp L_415f98
    L_414916:
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_4149a4
        cmp eax, 0
        je L_414990
        cmp eax, 1
        je L_4149a4
        cmp eax, 2
        je L_414979
        cmp eax, 3
        je L_414946
        int 3  // Sprungtabelle 0x416368 (4 Einträge), eax vorher geprüft
    L_414946:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4149a4
    L_414979:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_4149a1
    L_414990:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_4149a1:
        fstp dword ptr [eax + 0x44]
    L_4149a4:
        mov eax, dword ptr [esi + 0x64]
        mov ebx, dword ptr [esp + 0xb0]
        and al, 0xfc
        mov dword ptr [esi + 0xc4], ebp
        or eax, ebx
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0xe8], ebp
        ja L_415f91
        cmp eax, 0
        je L_414a64
        cmp eax, 1
        je L_414a58
        cmp eax, 2
        je L_414a34
        cmp eax, 3
        je L_4149e1
        int 3  // Sprungtabelle 0x416378 (4 Einträge), eax vorher geprüft
    L_4149e1:
        mov edx, dword ptr [esp + 0xa4]
        mov eax, 0x11
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x270]
        push esi
        push ecx
        push edx
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        call dword ptr [unit_anim_state_update_4213a0]
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        fstp dword ptr [eax + 0x44]
        jmp L_415f98
    L_414a34:
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        fstp dword ptr [eax + 0x44]
        jmp L_415f98
    L_414a58:
        mov dword ptr [esi + 0x68], 0x3f800000
        jmp L_415f98
    L_414a64:
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [eax + 0x44]
        jmp L_415f98
    L_414a88:
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        cmp eax, ebp
        mov dword ptr [esi + 0xec], eax
        jle L_415f91
        mov eax, edi
        add esi, 0xf8
    L_414aa7:
        cmp ebp, 0x8
        jge L_415f91
        mov ecx, eax
        mov edx, esi
        inc ebp
        add eax, 0xc
        mov ebx, dword ptr [ecx]
        add esi, 0xc
        mov dword ptr [edx], ebx
        mov ebx, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], ebx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov ecx, dword ptr [esp + 0xb0]
        cmp ebp, ecx
        jl L_414aa7
        jmp L_415f98
    L_414adb:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0xb4]
        push edi
        push edx
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_415f98
    L_414b1b:
        mov eax, dword ptr [esi + 0x26c]
        xor ebp, ebp
        cmp edi, ebp
        jz L_414b57
        mov edx, dword ptr [eax + 0xc4]
        mov ebx, dword ptr [esi + 0x2b8]
        add esi, 0x2b8
        add edx, 0x54
        add eax, 0x20
        push edx
        push eax
        xor eax, eax
        cmp ebx, ebp
        setz al
        push eax
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_415f98
    L_414b57:
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [esp + 0xb0]
        add ecx, 0x54
        add eax, 0x20
        push ecx
        push eax
        add esi, 0x2b8
        push edx
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_415f98
    L_414b81:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        test byte ptr [esi + 0x28], 0x1
        jnz L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esp + 0xb8]
        add esp, 0x8
        sub eax, 0x3
        jz L_414be2
        dec eax
        jnz L_415f91
        mov eax, dword ptr [esi + 0x2f0]
        dec eax
        mov dword ptr [esi + 0x2f0], eax
        jnz L_415f91
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
        jmp L_415f98
    L_414be2:
        mov edx, dword ptr [esi + 0x2f0]
        push esi
        inc edx
        mov dword ptr [esi + 0x2f0], edx
        mov ecx, dword ptr [esi + 0x28]
        or ecx, 0x10
        mov dword ptr [esi + 0x28], ecx
        mov dword ptr [esi + 0x1bc], 0x0
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_415f91
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_415f98
    L_414c33:
        xor ebp, ebp
        cmp edi, ebp
        jz L_414c46
        mov eax, dword ptr [esi + 0x28]
        not eax
        shr eax, 0xe
        and eax, 0x1
        jmp L_414c4d
    L_414c46:
        mov eax, dword ptr [esp + 0xb0]
    L_414c4d:
        cmp eax, ebp
        jz L_414c9b
        mov ebx, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        or bh, 0x50
        mov dword ptr [esi + 0x28], ebx
        mov eax, dword ptr [esi + 0x270]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x2000000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x2f4]
        mov dword ptr [esi + 0x68], ebp
    L_414c7f:
        cmp eax, ebp
        jz L_415f91
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2f4], ebp
        jmp L_415f98
    L_414c9b:
        mov edx, dword ptr [esi + 0x28]
        and dh, 0xbf
        or dh, 0x10
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        mov ecx, 0x3f800000
        jz L_414cd2
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_414cd8
    L_414cd2:
        mov dword ptr [esi + 0x1b8], ecx
    L_414cd8:
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x3
        ja L_414cf6
        cmp eax, 0
        je L_414cef
        cmp eax, 1
        je L_414cea
        cmp eax, 2
        je L_414cea
        cmp eax, 3
        je L_414cea
        int 3  // Sprungtabelle 0x416388 (4 Einträge), eax vorher geprüft
    L_414cea:
        mov dword ptr [esi + 0x68], ecx
        jmp L_414cf6
    L_414cef:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_414cf6:
        cmp dword ptr [esi + 0x2f4], ebp
        jnz L_415f91
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x0
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        mov dword ptr [esp + 0x2c], 0xbf800000
        push ecx
    L_414d1c:
        mov ecx, dword ptr [esi + 0x270]
        push 0x3f19999a
        push 0x6f7
        push ecx
        jmp L_41555f
    L_414d32:
        mov eax, dword ptr [esp + 0xb0]
        test eax, eax
        mov eax, dword ptr [esi + 0x28]
        jz L_414d4b
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
        jmp L_415f98
    L_414d4b:
        and ah, 0xfe
        mov dword ptr [esi + 0x28], eax
        jmp L_415f98
    L_414d56:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        add esp, 0x4
        jmp L_415f98
    L_414d8c:
        mov edx, dword ptr [esp + 0xb0]
        push edx
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_414da8:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0xb0]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_414de8:
        cmp eax, 0x277
        ja L_4156c8
        jz L_415574
        add eax, 0xfffffdb1
        cmp eax, 0x21
        ja L_415f91
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4163d0]
        cmp edx, 0
        je L_413fc1
        cmp edx, 1
        je L_415507
        cmp edx, 2
        je L_414e16
        cmp edx, 3
        je L_415f91
        cmp edx, 4
        je L_415515
        cmp edx, 5
        je L_414e6b
        cmp edx, 6
        je L_414d56
        cmp edx, 7
        je L_415314
        cmp edx, 8
        je L_415198
        cmp edx, 9
        je L_41528d
        cmp edx, 10
        je L_414fbf
        cmp edx, 11
        je L_4150a8
        cmp edx, 12
        je L_41540a
        cmp edx, 13
        je L_415f91
        int 3  // Sprungtabelle 0x416398 (14 Einträge), edx vorher geprüft
    L_414e16:
        xor ebp, ebp
        cmp edi, ebp
        jz L_414e2b
        mov ecx, dword ptr [esi + 0x2f4]
        xor eax, eax
        cmp ecx, ebp
        setz al
        jmp L_414e32
    L_414e2b:
        mov eax, dword ptr [esp + 0xb0]
    L_414e32:
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x2f4]
        jz L_414c7f
        cmp eax, ebp
        jnz L_415f91
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x0
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        mov dword ptr [esp + 0x2c], 0xbf800000
        push 0x3f800000
        jmp L_414d1c
    L_414e6b:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        mov edx, dword ptr [esp + 0xb0]
        push edx
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x4
        cmp ebx, ebp
        jz L_415f91
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_414ec8
        cmp eax, 0x3
        ja L_414ec8
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_414ec8:
        mov eax, dword ptr [esp + 0xb0]
        cmp eax, ebp
        jz L_415f91
        push eax
        push edi
        push esi
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_414f0c
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_414f0c:
        push 0x30
        lea edx, dword ptr [esp + 0x58]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0xbc]
        lea ecx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x60], 0x1
        push ecx
        push edx
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x74], edi
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0xe8], ebp
        and al, 0xfd
        mov dword ptr [esi + 0x28], eax
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0xd0
        push eax
        call dword ptr [list_first]
        add esp, 0x18
        cmp eax, ebp
        jz L_414f85
        lea ecx, dword ptr [esp + 0x94]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push eax
        call dword ptr [locator_pos_dir_get_423de0]
        add esp, 0xc
        jmp L_414fa2
    L_414f85:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x18], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x1c], eax
    L_414fa2:
        lea ecx, dword ptr [esp + 0x20]
        push ebp
        lea edx, dword ptr [esi + 0x10]
        push ecx
        lea eax, dword ptr [esp + 0x1c]
        push edx
        push eax
        push ebx
        call dword ptr [locator_find_or_default_42d480]
        add esp, 0x14
        jmp L_4160a1
    L_414fbf:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0xb0]
        cmp dword ptr [edx + 0x10], eax
        jz L_415f91
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        push esi
        call dword ptr [clear_fields_424f10]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0xc
        cmp eax, ebp
        jz L_41503f
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41503f:
        push 0x30
        lea edx, dword ptr [esp + 0x58]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xbc]
        mov dword ptr [esi + 0x1bc], ebp
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        push edx
        mov dword ptr [esp + 0x68], 0x6
        mov dword ptr [esp + 0x6c], eax
        mov dword ptr [esp + 0x90], 0x40a00000
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x164], ebp
        mov dword ptr [esi + 0x16c], 0xbf800000
        mov dword ptr [esi + 0x48], ebp
        mov dword ptr [esi + 0xe8], ebp
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_4153e5
    L_4150a8:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_415111
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_415f91
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_415f98
    L_415111:
        push esi
        call dword ptr [target_release_1c15_416590]
        push esi
        call dword ptr [clear_fields_424f10]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0xc
        cmp eax, ebp
        jz L_415139
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_415139:
        push 0x30
        lea edx, dword ptr [esp + 0x24]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        add esp, 0xc
        cmp edi, ebp
        mov dword ptr [esp + 0x20], 0xb
        mov dword ptr [esi + 0x1bc], ebp
        jz L_41517b
        mov eax, edi
        mov dword ptr [esp + 0x2c], 0x1
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], eax
        jmp L_41517f
    L_41517b:
        mov dword ptr [esp + 0x2c], ebp
    L_41517f:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        push edx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
        jmp L_4153e5
    L_415198:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_4151e3
        cmp dword ptr [esp + 0xb0], ebp
        jz L_415f91
        cmp eax, 0x1
        jc L_415f91
    L_4151e3:
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [target_release_1c15_416590]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0xc
        cmp eax, ebp
        jz L_41520b
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41520b:
        push 0x30
        lea eax, dword ptr [esp + 0x58]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        push edx
        mov dword ptr [esp + 0x68], 0x5
        mov dword ptr [esp + 0x90], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esp + 0xc4]
        add esp, 0x14
        mov dword ptr [esi + 0x1bc], ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0xe8], ebp
        jz L_415260
        or eax, 0x100000
        jmp L_415265
    L_415260:
        and eax, 0xffefffff
    L_415265:
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x8000000
        mov ecx, dword ptr [eax + 0xcc]
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_415f98
    L_41528d:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x8
        cmp ecx, 0x5
        jnz L_415f91
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_4152f8
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_4152f8:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        xor ebp, ebp
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_415f98
    L_415314:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_415355
        cmp eax, 0x3
        ja L_415355
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_415355:
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        cmp eax, ebp
        jz L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        mov dword ptr [esi + 0x6c], ebp
        push esi
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x30]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esp + 0xc8]
        mov dword ptr [esp + 0x38], 0x3
        mov dword ptr [esp + 0x60], 0x3f800000
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x48], edx
        lea edx, dword ptr [esp + 0x38]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x50], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [ecx + 0x8]
        push eax
        mov dword ptr [esp + 0x58], ecx
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x20
        mov dword ptr [esi + 0xe8], ebp
    L_4153e5:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_415f91
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_415f98
    L_41540a:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        xor ebx, ebx
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        cmp eax, 0x78
        jz L_41544d
        cmp eax, 0x79
        jnz L_415f91
    L_41544d:
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x26c]
        push 0xe
        push eax
        call dword ptr [list_find_last_8_49af90]
        add esp, 0xc
        test eax, eax
        jz L_41546f
        mov ebx, 0x1
        jmp L_415478
    L_41546f:
        push esi
        call dword ptr [list_clear_1f0_42cae0]
        add esp, 0x4
    L_415478:
        mov ecx, dword ptr [esp + 0xb4]
        mov edx, dword ptr [esp + 0xb0]
        push 0x1
        push ecx
        push edx
        push esi
        call dword ptr [list_1f0_add_ids_42c960]
        push esi
        call dword ptr [list_first_value_42cac0]
        mov edi, eax
        add esp, 0x14
        cmp edi, ebp
        jz L_415f91
        cmp ebx, ebp
        jnz L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        push esi
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0xc
        cmp eax, ebp
        jz L_4154d3
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_4154d3:
        push 0x30
        lea ecx, dword ptr [esp + 0x58]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x60]
        mov dword ptr [esp + 0x60], 0xe
        mov dword ptr [esp + 0x64], edi
        mov dword ptr [esp + 0x88], 0x40a00000
        push edx
        jmp L_4158f7
    L_415507:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_415515:
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x2f4]
        jz L_414c7f
        cmp eax, ebp
        jnz L_415f91
        lea ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f800000
        push 0x3f19999a
        push 0x6f7
        mov dword ptr [esp + 0x34], ebp
        mov dword ptr [esp + 0x38], 0xbf800000
        push edx
    L_41555f:
        push 0x6
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x2f4], eax
        jmp L_415f98
    L_415574:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_415f91
        push edi
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_4155b4
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_415f98
    L_4155b4:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0xf
        cmp eax, ebx
        jnz L_4155da
        fild dword ptr [esp + 0xb0]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_4155da:
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jle L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        mov eax, dword ptr [esp + 0xa8]
        push ebp
        push 0x1
        push 0x21e
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x1c
        cmp eax, ebp
        jz L_41563b
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41563b:
        push 0x30
        lea edx, dword ptr [esp + 0x24]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x2c]
        fild dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x2c], 0x11
        mov ecx, dword ptr [eax + 0x10]
        push edx
        push eax
        fst dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x5c]
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x3c], edi
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x38], ebx
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x70], eax
        mov dword ptr [esi + 0x74], ebp
        mov edx, dword ptr [ecx + 0xcc]
        push ebp
        push 0x200
        push 0x283
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_415f98
    L_4156c8:
        cmp eax, 0x41a
        ja L_415cd0
        jz L_415cb2
        add eax, 0xfffffd86
        cmp eax, 0x5
        ja L_415f91
        cmp eax, 0
        je L_415774
        cmp eax, 1
        je L_4156ee
        cmp eax, 2
        je L_415f91
        cmp eax, 3
        je L_4159df
        cmp eax, 4
        je L_415c48
        cmp eax, 5
        je L_415c9d
        int 3  // Sprungtabelle 0x4163f4 (6 Einträge), eax vorher geprüft
    L_4156ee:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [target_release_1c15_416590]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_415740
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_415740:
        push 0x30
        lea ecx, dword ptr [esp + 0x58]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x60]
        push edx
        push eax
        mov dword ptr [esp + 0x68], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_415f98
    L_415774:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        mov ebx, 0x9
        cmp eax, ebx
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        mov edi, dword ptr [esp + 0xb0]
        cmp edi, 0xd0
        jc L_41581d
        cmp edi, 0xd1
        ja L_41581d
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        mov edx, dword ptr [esi + 0x25c]
        shl ecx, 0x3
        sub ecx, edi
        mov dword ptr [esp + 0x50], edx
        fld dword ptr [eax + ecx*4 + 0x44]
        fmul dword ptr ds:[0x55c370]
        fld dword ptr [esp + 0x50]
        mov eax, dword ptr [esi + 0x26c]
        fmul st, st(1)
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [esi + 0x26c]
        fstp st
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr [esp + 0x50]
        fnstsw ax
        test ah, 0x41
        jnz L_415807
        mov eax, edx
        mov dword ptr [ecx + 0x84], eax
    L_415807:
        push esi
        call dword ptr [clear_flag800_42c810]
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41581d:
        test byte ptr [esi + 0x28], 0x10
        jnz L_415f91
        mov ecx, dword ptr [esp + 0xb0]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        call dword ptr [list_find_msg_23d_423d50]
        mov edi, eax
        xor ebp, ebp
        add esp, 0x8
        cmp edi, ebp
        jz L_415f91
        push esi
        call dword ptr [target_release_1c15_416590]
        push esi
        call dword ptr [move_value_42b260]
        mov edi, dword ptr [edi + 0x1c]
        add esp, 0x8
        sub edi, 0xc3
        jz L_41591d
        dec edi
        jnz L_415f91
        push esi
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_415891
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_415891:
        push 0x30
        lea ecx, dword ptr [esp + 0x24]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xc0]
        mov edx, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x2c], ebx
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x34], ebp
        mov dword ptr [esp + 0x3c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x40], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [eax + 0x20]
        mov edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x48], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x4c], edx
        lea edx, dword ptr [esp + 0x2c]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x54], 0x40000000
        mov dword ptr [esp + 0x50], ecx
        push edx
    L_4158f7:
        push eax
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_415f91
    L_41591d:
        push esi
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esp + 0xb8]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebp
        jz L_415f91
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_415f91
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_415f91
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_41597f
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41597f:
        push 0x30
        lea eax, dword ptr [esp + 0x24]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esp + 0xbc]
        mov edx, dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], ebx
        push eax
        push ecx
        mov dword ptr [esp + 0x3c], edx
        mov dword ptr [esp + 0x5c], 0x41700000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_415f91
    L_4159df:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_415f91
        cmp eax, 0x9
        jz L_415f91
        cmp eax, 0xf
        jz L_415f91
        mov al, byte ptr [esi + 0x28]
        mov bl, 0x10
        test al, bl
        jnz L_415f91
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41fb90]
        add esp, 0x4
        test eax, eax
        jz L_415f91
        mov eax, dword ptr [esi + 0x1ec]
        xor ebp, ebp
        xor ecx, ecx
        cmp eax, ebp
        mov eax, dword ptr [esp + 0xb0]
        setg cl
        test al, 0x4
        jz L_415a47
        xor eax, eax
        cmp ecx, ebp
        setz al
        jmp L_415a51
    L_415a47:
        and eax, 0xff
        shr eax, 0x1
        and eax, 0x1
    L_415a51:
        cmp ecx, ebp
        jz L_415a77
        cmp eax, ebp
        jnz L_415f91
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        push esi
        call dword ptr [target_release_1c15_416590]
        add esp, 0x8
        jmp L_415f98
    L_415a77:
        cmp eax, ebp
        jz L_415f91
        test byte ptr [esp + 0xb0], bl
        jz L_415ae2
        mov edx, dword ptr [esp + 0xb4]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jz L_415f91
        mov eax, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x1c14
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_415f91
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0xcc]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x1
        push 0x1c15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_415aed
    L_415ae2:
        push esi
        call dword ptr [find_nearest_416410]
        add esp, 0x4
        mov edi, eax
    L_415aed:
        cmp edi, ebp
        jz L_415f91
        mov edx, dword ptr [esi + 0x28]
        push esi
        and edx, 0xff7fffff
        mov dword ptr [esi + 0x28], edx
        call dword ptr [move_value_42b260]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_415b23
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_415b23:
        push 0x30
        lea edx, dword ptr [esp + 0x24]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov dword ptr [esp + 0x2c], 0x13
        mov eax, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [edi + 0x1c]
        add esp, 0xc
        cmp eax, 0xc7
        jnz L_415bab
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x2c], 0x1
        mov eax, dword ptr [edi + 0xcc]
        push ebp
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x1c20
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x40], ecx
        lea ecx, dword ptr [esp + 0x40]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x48], edx
        mov edx, dword ptr ds:[0x5d20fc]
        mov eax, dword ptr [eax + 0x8]
        push edx
        mov dword ptr [esp + 0x50], eax
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0x18
        test eax, eax
        jz L_415f91
        push esi
        call dword ptr [input_dispatch_262_416530]
        add esp, 0x4
        jmp L_415bd9
    L_415bab:
        mov dword ptr [esp + 0x2c], ebp
        mov eax, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x1c16
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax]
        add esp, 0x10
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], eax
    L_415bd9:
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [edi + 0x10]
        push edx
        mov dword ptr [esi + 0x1ec], ecx
        call dword ptr [list_first_value_423c60]
        push 0x1
        mov dword ptr [esi + 0x310], eax
        push eax
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [set_flag40_423ca0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x30]
        push ecx
        push edx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x18
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_415f91
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_415f91
    L_415c48:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_415c6a
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_415c6a:
        mov ecx, dword ptr [esp + 0xb0]
        xor ebp, ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], ecx
        mov dword ptr [esi + 0x38], edi
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x7c], 0x1
        jmp L_415f98
    L_415c9d:
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        jmp L_415f98
    L_415cb2:
        test edi, edi
        jz L_415f91
        mov edx, dword ptr [esi + 0x270]
        push edx
        push edi
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_415f98
    L_415cd0:
        cmp eax, 0xc17
        ja L_415fe1
        jz L_415fd6
        sub eax, 0x426
        jz L_415e25
        dec eax
        jz L_415db5
        sub eax, 0x7ee
        jnz L_415f91
        mov edi, dword ptr [esp + 0xb0]
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x94]
        push eax
        lea edx, dword ptr [edi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0xa0], 0x0
        mov dword ptr [esp + 0xa4], 0xbf800000
        mov dword ptr [esp + 0xa8], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        test ah, 0x2
        jnz L_415d60
        fld dword ptr [edi + 0x4c]
        fsub dword ptr ds:[0x55c354]
        lea eax, dword ptr [edi + 0x44]
        push eax
        push esi
        fstp dword ptr [edi + 0x4c]
        call dword ptr [raise_to_ground_42aca0]
        add esp, 0x8
    L_415d60:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x14]
        add edi, 0x44
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x24]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push esi
        call dword ptr [yaw_sincos_set_420980]
        add esp, 0x18
        jmp L_415f91
    L_415db5:
        test byte ptr [esi + 0x28], 0x20
        jz L_415f91
        cmp edi, 0x1
        push 0x3f800000
        jnz L_415df7
        mov edx, dword ptr [esp + 0xb4]
        mov ecx, dword ptr [esi + 0x270]
        push 0x1
        push 0x0
        mov eax, dword ptr [esi + edx*4 + 0x2f8]
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        jmp L_415f98
    L_415df7:
        mov edx, dword ptr [esp + 0xb4]
        mov ecx, dword ptr [esi + 0x270]
        push 0x9
        push 0x0
        mov eax, dword ptr [esi + edx*4 + 0x2f8]
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x1c
        jmp L_415f98
    L_415e25:
        test byte ptr [esi + 0x28], 0x20
        jnz L_415f91
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x26c]
        mov edi, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_415e61
        mov ebx, dword ptr [eax + 0x8]
        push eax
        push edi
        call dword ptr [list_move_back_14_497300]
        push ebx
        call dword ptr [spw_object_free_53f970]
        add esp, 0xc
    L_415e61:
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x20]
        push ebp
        rep stosd
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x24], ecx
        lea ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [esi + 0x34]
        mov eax, dword ptr [eax + 0x8]
        push ebp
        mov dword ptr [esp + 0x34], eax
        push ebp
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c3b4]
        push edx
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x3f800000
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        fstp dword ptr [esp + 0x3c]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        add esp, 0x18
        cmp edi, ebp
        jnz L_415eee
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_415eee:
        lea eax, dword ptr [esi + 0x2f8]
        mov ebx, 0x561280
        mov dword ptr [esp + 0x10], eax
    L_415efd:
        mov ecx, dword ptr [ebx]
        push ecx
        push edi
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov ecx, dword ptr [esp + 0x18]
        add ebx, 0x4
        add esp, 0x8
        mov dword ptr [ecx], eax
        add ecx, 0x4
        cmp ebx, 0x561294
        mov dword ptr [esp + 0x10], ecx
        jc L_415efd
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x4
        cmp eax, ebp
        jnz L_415f40
    L_415f33:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_415f40:
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        mov ebx, 0x1
        push ebp
        push ebx
        push ebp
        push 0x53f5d0
        push -0x1
        push ebp
        push edi
        mov dword ptr [esi + 0x270], edi
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, 0x9
        add esp, 0x24
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc0], ebx
        or al, 0x20
    L_415f8e:
        mov dword ptr [esi + 0x28], eax
    L_415f91:
        mov edi, dword ptr [esp + 0xb4]
    L_415f98:
        mov eax, dword ptr [esp + 0xac]
        mov ecx, dword ptr [esp + 0xb0]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], edi
        mov edx, dword ptr [esp + 0xb4]
        push edx
        push eax
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_415fd6:
        mov eax, dword ptr [esi + 0x2c]
        or ah, 0x2
        mov dword ptr [esi + 0x2c], eax
        jmp L_415f98
    L_415fe1:
        sub eax, 0xc18
        jz L_4161a5
        sub eax, 0x100e
        jz L_4160c6
        dec eax
        jnz L_415f91
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_416018
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_416018:
        push 0x30
        lea ecx, dword ptr [esp + 0x24]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x2c], 0x13
        mov dword ptr [esp + 0x30], edi
        mov dword ptr [esp + 0x38], 0x1
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x44], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esi + 0x1ec], edi
        mov dword ptr [esp + 0x48], edx
        call dword ptr [list_first_value_423c60]
        mov dword ptr [esi + 0x310], eax
        mov ecx, dword ptr [esi + 0x26c]
        push 0x1
        push eax
        push ecx
        call dword ptr [set_flag40_423ca0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x3c]
        push edx
        push eax
        call dword ptr [entry_add_front_49b0c0]
        push esi
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        call dword ptr [input_dispatch_262_416530]
        add esp, 0x28
    L_4160a1:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_415f91
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_415f98
    L_4160c6:
        mov edx, dword ptr [esi + 0x26c]
        xor ebp, ebp
        push ebp
        push 0x1
        mov eax, dword ptr [edx + 0xcc]
        push 0x228
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esp + 0xc0]
        push ebp
        push ecx
        mov eax, dword ptr [edx + 0xcc]
        push 0x24b
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x1
        push 0x262
        mov ebx, dword ptr [eax + 0x18]
        or ebx, 0x400000
        mov dword ptr [eax + 0x18], ebx
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x314]
        add esp, 0x30
        cmp eax, ebp
        jz L_41615e
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x1
        push 0x244
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x314], ebp
    L_41615e:
        mov eax, dword ptr [esi + 0x310]
        cmp eax, ebp
        jz L_416179
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push eax
        push edx
        call dword ptr [set_flag40_423ca0]
        add esp, 0xc
    L_416179:
        mov eax, dword ptr [esi + 0x26c]
        push 0x1
        mov ecx, dword ptr [eax + 0xc4]
        push ecx
        call dword ptr [flag7c_bit8_update_49eb90]
        add esp, 0x8
        mov dword ptr [esi + 0x1ec], 0xffffffff
        mov dword ptr [esi + 0x310], ebp
        jmp L_415f98
    L_4161a5:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfd
        mov dword ptr [esi + 0x2c], eax
        jmp L_415f98
    }
}
RE_HOOK(0x413930, entry_c8_message_413930, "8b 44 24 04 81 ec 90 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xc9 (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. sprite_effects_init_408520, effects_sprites_init_407910, global_5b7b3c_get,
// pow_path_by_unit_type_49b850; Texte "manims", "EXPORT/Pows/TCapMaMAnims.pow"; 9 Sprungtabellen als cmp/je-Kette.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x416810
__declspec(naked) int __cdecl entry_c9_message_416810(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x8c
        push ebx
        mov ebx, dword ptr [esp + 0x94]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0xac]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xa8]
        cmp eax, 0x24b
        ja L_417b2b
        cmp eax, 0x24b
        jz L_417aeb
        cmp eax, 0x219
        ja L_41750a
        jz L_4170d8
        cmp eax, 0x118
        ja L_416dc0
        jz L_416daf
        dec eax
        cmp eax, 0x34
        ja L_418b59
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_418bbc]
        cmp ecx, 0
        je L_416886
        cmp ecx, 1
        je L_416ab1
        cmp ecx, 2
        je L_416ba1
        cmp ecx, 3
        je L_416cd2
        cmp ecx, 4
        je L_416d89
        cmp ecx, 5
        je L_416c3e
        cmp ecx, 6
        je L_418b59
        int 3  // Sprungtabelle 0x418ba0 (7 Einträge), ecx vorher geprüft
    L_416886:
        mov edx, dword ptr [esp + 0xa0]
        lea eax, dword ptr [esp + 0x20]
        lea ecx, dword ptr [esi + 0x2bc]
        xor ebp, ebp
        push eax
        mov dword ptr [esi + 0x26c], edi
        push ecx
        mov dword ptr [esi + 0x2f4], ebp
        mov dword ptr [esp + 0x30], 0x1
        mov dword ptr [esp + 0x34], 0xfffff0d9
        mov dword ptr [esp + 0x38], 0x41c80000
        mov dword ptr [esp + 0x3c], 0x40a00000
        mov dword ptr [esp + 0x2c], 0x5
        mov dword ptr [esp + 0x28], edx
        call dword ptr [sprite_effects_init_408520]
        lea edx, dword ptr [esi + 0x280]
        push edx
        call dword ptr [effects_sprites_init_407910]
        mov ebx, dword ptr [esp + 0xbc]
        mov dword ptr [esi + 0x2b8], ebp
        mov dword ptr [esi + 0x278], ebp
        mov dword ptr [esi + 0x2fc], ebp
        mov dword ptr [esi + 0x27c], 0x41f00000
        mov eax, dword ptr [ebx]
        add esp, 0xc
        cmp eax, 0x7c
        jc L_416944
        cmp eax, 0x7d
        ja L_416944
        mov edi, eax
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        push 0x561120
        shl ecx, 0x3
        sub ecx, edi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_41693c
        push 0x56111c
        push edi
        jmp L_416950
    L_41693c:
        push 0x561118
        push edi
        jmp L_416950
    L_416944:
        push 0x561120
        push 0x561118
        push 0x7c
    L_416950:
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov edi, eax
        lea ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5611c0
        push edi
        call dword ptr [file_load_dispatch_545ca0]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x34]
        lea edx, dword ptr [ebx + 0x8]
        rep stosd
        mov eax, dword ptr [edx]
        add esp, 0x14
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [edx + 0x4]
        push ebp
        push ebp
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [edx + 0x8]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x30], edx
        push eax
        fld dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push ebp
        push ecx
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        fstp dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x54], 0x3f4ccccd
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_416a1d
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_416a1d:
        mov eax, dword ptr [esp + 0xa0]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_416a45
        or dword ptr [eax + 0xc], 0x8000000
    L_416a45:
        mov ecx, dword ptr [esi + 0x270]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        mov ebx, dword ptr [ebx]
        add esp, 0xc
        cmp ebx, 0x7c
        jc L_416a83
        cmp ebx, 0x7d
        ja L_416a83
        mov eax, dword ptr [esp + 0xa0]
        push ebp
        push 0xb9
        push 0x23c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_416a83:
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x0
        push ecx
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f800000
        push 0x3f19999a
        push 0x6f7
        mov dword ptr [esp + 0x38], 0xbf800000
        push edi
        jmp L_417e44
    L_416ab1:
        mov eax, dword ptr [esi + 0x1f8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_416acc
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_416acc:
        mov eax, dword ptr [esi + 0x2f8]
        cmp eax, ebp
        jz L_416adf
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_416adf:
        lea edx, dword ptr [esi + 0x2bc]
        push edx
        call dword ptr [obj_release_nodes_408730]
        lea eax, dword ptr [esi + 0x280]
        push eax
        call dword ptr [obj_reset_407a80]
        mov eax, dword ptr [esi + 0x1ac]
        add esp, 0x8
        cmp eax, ebp
        jz L_416b13
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_416b13:
        mov ecx, dword ptr [esi + 0xac]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push edx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0xb0]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ecx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_416b55
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_416b55:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi + 0x26c]
        mov ebx, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_418b59
    L_416b76:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_416b76
        jmp L_418b59
    L_416ba1:
        mov eax, dword ptr [edi + 0x10]
        sub eax, 0x3
        jz L_416be2
        sub eax, 0x2
        jnz L_418b59
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esi + 0x270]
        push edi
        push ecx
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        add esi, 0x2bc
        push edx
        push eax
        push esi
        call dword ptr [draw_anchor_quads_4087c0]
        add esp, 0x14
        jmp L_418b59
    L_416be2:
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x14]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        lea eax, dword ptr [esp + 0x14]
        push 0x5610d4
        push eax
        call dword ptr [crt_sprintf]
        mov eax, dword ptr [edi + 0x8]
        lea ecx, dword ptr [esp + 0x20]
        push 0x0
        push ecx
        mov ecx, dword ptr [eax + 0x10]
        lea edx, dword ptr [esp + 0x24]
        push edx
        push ecx
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x1c
        jmp L_418b59
    L_416c3e:
        mov eax, dword ptr [edi + 0x8]
        dec eax
        jz L_416c7a
        dec eax
        jnz L_418b59
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0xb0]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [edi + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_416c7a:
        fld dword ptr [edi + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0xb0]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov edx, dword ptr [esi + 0x88]
        push edx
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_416cd2:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_416d79
        cmp eax, 0x9
        jz L_416d79
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        push ebp
        push ebp
        mov ecx, dword ptr [eax + 0x8]
        push 0x118
        mov edx, dword ptr [ecx + 0x14]
        push edx
        call dword ptr [input_dispatch]
        mov edi, eax
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x14]
        push ebp
        push ecx
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_416d3e
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_416d3e:
        cmp edi, ebp
        jz L_4187b9
        cmp eax, ebp
        jz L_4187b9
        mov edx, dword ptr [eax + 0x18]
        mov eax, dword ptr [edi + 0x14]
        test edx, eax
        jz L_4187b9
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [eax + 0x9c]
        fnstsw ax
        test ah, 0x41
        jz L_4187b9
    L_416d79:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_416d89:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_416d79
        cmp eax, 0x9
        jz L_416d79
    L_416d96:
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_416daf:
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_416dc0:
        add eax, 0xfffffded
        cmp eax, 0x5
        ja L_418b59
        cmp eax, 0
        je L_416dd5
        cmp eax, 1
        je L_417040
        cmp eax, 2
        je L_417054
        cmp eax, 3
        je L_4170a0
        cmp eax, 4
        je L_418b59
        cmp eax, 5
        je L_4170b4
        int 3  // Sprungtabelle 0x418bf4 (6 Einträge), eax vorher geprüft
    L_416dd5:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_417020
        cmp eax, 0x8
        jz L_417020
        mov eax, dword ptr [esi + 0x7c]
        xor ebp, ebp
        cmp eax, ebp
        push esi
        push ebx
        jnz L_416e05
        mov ecx, dword ptr [esp + 0xb8]
        push ecx
        push edi
        call dword ptr [unit_command_update_424f70]
        jmp L_416e13
    L_416e05:
        mov edx, dword ptr [esp + 0xb8]
        push edx
        push edi
        call dword ptr [unit_order_step_41fce0]
    L_416e13:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esi + 0x270]
        add esp, 0x10
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        push ecx
        push edx
        push eax
        lea eax, dword ptr [esi + 0x2bc]
        push eax
        call dword ptr [state1_forward_409500_408620]
        mov eax, dword ptr [esi + 0x1bc]
        mov edi, 0x1
        add esp, 0x10
        cmp eax, edi
        mov eax, dword ptr [esi + 0x2b8]
        jnz L_416f0a
        cmp eax, ebp
        jnz L_416e8a
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov edx, dword ptr [eax + 0xc]
        lea eax, dword ptr [esp + 0x18]
        lea ecx, dword ptr [esi + 0x280]
        push eax
        push ecx
        mov dword ptr [esp + 0x20], edx
        call dword ptr [obj_init_table_407f40]
        add esp, 0xc
        mov dword ptr [esi + 0x2b8], edi
    L_416e8a:
        mov ecx, dword ptr [esi + 0x270]
        lea edx, dword ptr [esp + 0x10]
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        push -0x1
        push ebp
        push 0xc
        push ecx
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_416edf
        mov edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x88]
        mov dword ptr [esi + 0x294], edx
        mov dword ptr [esi + 0x298], eax
        lea eax, dword ptr [esi + 0x280]
        mov dword ptr [esi + 0x29c], ecx
        push eax
        jmp L_416f9e
    L_416edf:
        mov edx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esi + 0x294]
        add edx, 0x20
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        lea eax, dword ptr [esi + 0x280]
        push eax
        jmp L_416f9e
    L_416f0a:
        cmp eax, edi
        jnz L_416fa6
        lea edi, dword ptr [esi + 0x280]
        push edi
        call dword ptr [obj_clear_list_407fe0]
        push edi
        call dword ptr [field0_zero_408010]
        add esp, 0x8
        test al, 0x1
        jz L_416f33
        mov dword ptr [esi + 0x2b8], ebp
        jmp L_416fa6
    L_416f33:
        mov eax, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x50]
        push ecx
        push edx
        push -0x1
        push ebp
        push 0xc
        push eax
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_416f7e
        mov ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [esp + 0x84]
        mov eax, dword ptr [esp + 0x88]
        mov dword ptr [esi + 0x294], ecx
        mov dword ptr [esi + 0x298], edx
        mov dword ptr [esi + 0x29c], eax
        jmp L_416f9d
    L_416f7e:
        mov ecx, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x294]
        add ecx, 0x20
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
    L_416f9d:
        push edi
    L_416f9e:
        call dword ptr [effect_slots20_update_407ad0]
        add esp, 0x4
    L_416fa6:
        test dword ptr [esi + 0x28], 0x4000000
        jz L_416fdf
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x27c]
        fst dword ptr [esi + 0x27c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_417020
        push ebp
        push ebp
        push 0x25d
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_417020
    L_416fdf:
        fld dword ptr [esi + 0x27c]
        fcomp dword ptr ds:[0x55c3bc]
        fnstsw ax
        test ah, 0x1
        jz L_417020
        call dword ptr [frame_seconds_avg]
        fmul dword ptr ds:[0x55c340]
        fadd dword ptr [esi + 0x27c]
        fst dword ptr [esi + 0x27c]
        fcomp dword ptr ds:[0x55c3bc]
        fnstsw ax
        test ah, 0x41
        jnz L_417020
        mov dword ptr [esi + 0x27c], 0x41f00000
    L_417020:
        cmp dword ptr [esi + 0x3c], 0x9
        jnz L_418b59
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push ebx
        call dword ptr [timer_wrap_420920]
        add esp, 0xc
        jmp L_418b59
    L_417040:
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_417054:
        lea eax, dword ptr [esi + 0x280]
        push eax
        call dword ptr [always_true]
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x4
        cmp eax, 0x9
        jz L_41708b
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        push esi
        push eax
        push ebx
        mov dword ptr [esi + 0x270], eax
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0x1c
    L_41708b:
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_418b59
    L_4170a0:
        push esi
        call dword ptr [list_pick_first_41b830]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4170b4:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x54
        mov ecx, dword ptr [eax]
        mov dword ptr [edi], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [edi + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edi + 0x8], eax
        jmp L_418b59
    L_4170d8:
        xor ebp, ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x6c], 0x1
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_4170f8
        cmp eax, 0x7
        jnz L_417237
    L_4170f8:
        mov ebx, dword ptr [esp + 0xb0]
        cmp ebx, ebp
        jz L_41723e
        cmp dword ptr [ebx + 0x8], 0x1
        jnz L_41712c
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [ebx + 0xc]
        push ebp
        push ecx
        mov eax, dword ptr [edx + 0xcc]
        push 0x414
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41712c:
        mov ecx, dword ptr [esi + 0x26c]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_41723e
        mov eax, 0x8
        push ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edx, dword ptr [ecx + 0x10]
        push ebp
        push edx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add edx, 0x54
        push edx
        push eax
        lea eax, dword ptr [esi + 0x2bc]
        push ebp
        push eax
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_4171df
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_4171df:
        mov eax, dword ptr [esi + 0x2f8]
        cmp eax, ebp
        jz L_4171f8
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2f8], ebp
    L_4171f8:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov ecx, dword ptr [esp + 0xa4]
        push ebp
        push ebp
        push 0x275
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x14
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
        jmp L_41723e
    L_417237:
        mov ebx, dword ptr [esp + 0xb0]
    L_41723e:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_418b59
        cmp eax, 0x7
        jz L_418b59
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp ebx, ebp
        jz L_4174b2
        mov eax, dword ptr [ebx + 0x8]
        mov edi, 0x1
        cmp eax, edi
        jnz L_417298
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [ebx + 0xc]
        push ebp
        push edx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x414
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_417298:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_4172a9
        mov edx, dword ptr [esi + 0x38]
        mov eax, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x40], edx
        mov dword ptr [esi + 0x44], eax
    L_4172a9:
        cmp dword ptr [esi + 0x38], edi
        jnz L_4172b3
        cmp dword ptr [esi + 0x3c], edi
        jz L_4172b6
    L_4172b3:
        mov dword ptr [esi + 0x48], ebp
    L_4172b6:
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [ebx + 0xc]
        fstp dword ptr [edi]
        fld dword ptr [ebx + 0x10]
        fstp dword ptr [esi + 0x5c]
        push edi
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_41730b
        mov word ptr [esi + 0x54], 0x1
        jmp L_41730f
    L_41730b:
        mov word ptr [esi + 0x54], bp
    L_41730f:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_417442
        mov eax, 0x8
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc4], ebp
        push ebp
        push ebp
        mov edx, dword ptr [ecx + 0xc8]
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x10]
        push ebp
        push ecx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2bc]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_4173ea
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_4173ea:
        mov eax, dword ptr [esi + 0x2f8]
        cmp eax, ebp
        jz L_417403
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2f8], ebp
    L_417403:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esp + 0xa4]
        push ebp
        push ebp
        push 0x275
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x14
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
        jmp L_417493
    L_417442:
        mov eax, dword ptr [ebx + 0x34]
        test ah, 0x8
        jnz L_417493
        test ah, 0x2
        jz L_417493
        fld dword ptr [ebx]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_417468
        mov eax, 0x6
    L_417468:
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        push ebp
        mov edx, dword ptr [ecx + 0xc8]
        push ebp
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_417493:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esp + 0xa0]
        push esi
        push eax
        push ecx
        call dword ptr [unit_anim_state_update_4213a0]
        push ebx
        push esi
        call dword ptr [low_health_notify_42c760]
        add esp, 0x14
    L_4174b2:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, 0x100
        test eax, edi
        jnz L_418b59
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_418b59
        cmp dword ptr [esi + 0x2fc], ebp
        jnz L_418b59
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, edi
        mov dword ptr [esi + 0x2c], eax
        jmp L_418b59
    L_41750a:
        add eax, 0xfffffde6
        cmp eax, 0x2c
        ja L_418b59
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_418c40]
        cmp ecx, 0
        je L_416d96
        cmp ecx, 1
        je L_41769c
        cmp ecx, 2
        je L_4176be
        cmp ecx, 3
        je L_417866
        cmp ecx, 4
        je L_417acf
        cmp ecx, 5
        je L_417527
        cmp ecx, 6
        je L_417536
        cmp ecx, 7
        je L_4178b2
        cmp ecx, 8
        je L_417918
        cmp ecx, 9
        je L_4179b2
        cmp ecx, 10
        je L_417ab2
        cmp ecx, 11
        je L_41761b
        cmp ecx, 12
        je L_418b59
        int 3  // Sprungtabelle 0x418c0c (13 Einträge), ecx vorher geprüft
    L_417527:
        push edi
        push esi
        call dword ptr [send_113_416750]
        add esp, 0x8
        jmp L_418b59
    L_417536:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0xac]
        xor ebp, ebp
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x74], eax
        add eax, 0xd0
        push ebp
        mov dword ptr [esp + 0x74], eax
        lea eax, dword ptr [esp + 0x54]
        push eax
        push 0x113
        mov dword ptr [esp + 0x60], edx
        mov dword ptr [esp + 0x5c], ebx
        mov dword ptr [esp + 0x98], ebp
        mov dword ptr [esp + 0x84], 0x1
        mov dword ptr [esp + 0x88], ebp
        mov dword ptr [esp + 0x8c], 0x3f800000
        mov dword ptr [esp + 0x90], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x6c], ebp
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x74], ebp
        mov dword ptr [esp + 0x78], ebp
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_41760e
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_4175e2
        mov eax, dword ptr [edi + 0x10]
        push ebp
        push eax
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_4175e2:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0xa0]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push esi
        push eax
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_41760e:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_41761b:
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x80
        jnz L_41768b
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_atd0_423c80]
        mov ecx, dword ptr [esp + 0xb4]
        mov edx, dword ptr [esp + 0xb0]
        push ecx
        push edx
        push esi
        mov edi, eax
        call dword ptr [list_select_entry_423930]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        push ebp
        push eax
        push esi
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0x1c
        cmp edi, ebp
        jz L_417675
        cmp ebx, ebp
        jz L_417675
        mov ecx, dword ptr [ebx + 0x1c]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
        add esp, 0xc
    L_417675:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfe
        mov dword ptr [esi + 0x2c], eax
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_41768b:
        mov ebx, dword ptr [esp + 0x10]
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_41769c:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_416d79
        cmp esi, 0x9
        jz L_416d79
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4176be:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        mov ecx, dword ptr [esi + 0x64]
        and ecx, 0x3
        cmp ecx, edi
        jnz L_4176eb
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        jmp L_418b59
    L_4176eb:
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_417779
        cmp eax, 0
        je L_417765
        cmp eax, 1
        je L_417779
        cmp eax, 2
        je L_41774e
        cmp eax, 3
        je L_41771b
        int 3  // Sprungtabelle 0x418c70 (4 Einträge), eax vorher geprüft
    L_41771b:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_417779
    L_41774e:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_417776
    L_417765:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_417776:
        fstp dword ptr [eax + 0x44]
    L_417779:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0x3c], 0x1
        and al, 0xfc
        mov dword ptr [esi + 0xc4], ebp
        or eax, edi
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        ja L_417841
        cmp eax, 0
        je L_417822
        cmp eax, 1
        je L_417819
        cmp eax, 2
        je L_4177fb
        cmp eax, 3
        je L_4177b5
        int 3  // Sprungtabelle 0x418c80 (4 Einträge), eax vorher geprüft
    L_4177b5:
        mov eax, 0x11
        push esi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x270]
        mov dword ptr [esi + 0xc4], ebp
        push ecx
        push ebx
        mov dword ptr [esi + 0xc0], ebp
        call dword ptr [unit_anim_state_update_4213a0]
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        jmp L_41783e
    L_4177fb:
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        jmp L_41783e
    L_417819:
        mov dword ptr [esi + 0x68], 0x3f800000
        jmp L_417841
    L_417822:
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
    L_41783e:
        fstp dword ptr [eax + 0x44]
    L_417841:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x80000
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_418b59
    L_417866:
        xor ebp, ebp
        xor eax, eax
        cmp edi, ebp
        mov dword ptr [esi + 0xec], edi
        jle L_418b59
        mov ecx, dword ptr [esp + 0xb0]
        lea edx, dword ptr [esi + 0xf8]
    L_417885:
        cmp eax, 0x8
        jge L_418b59
        mov esi, ecx
        mov ebx, edx
        inc eax
        add ecx, 0xc
        mov ebp, dword ptr [esi]
        add edx, 0xc
        mov dword ptr [ebx], ebp
        cmp eax, edi
        mov ebp, dword ptr [esi + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov esi, dword ptr [esi + 0x8]
        mov dword ptr [ebx + 0x8], esi
        jl L_417885
        jmp L_418b59
    L_4178b2:
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x26c]
        jz L_4178f5
        mov edx, dword ptr [eax + 0xc4]
        mov edi, dword ptr [esi + 0x2bc]
        lea ecx, dword ptr [esi + 0x2bc]
        add edx, 0x54
        add eax, 0x20
        push edx
        push eax
        xor eax, eax
        cmp edi, ebp
        setz al
        push eax
        push ecx
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_418b59
    L_4178f5:
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        add esi, 0x2bc
        push ecx
        push eax
        push edi
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_418b59
    L_417918:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        test byte ptr [esi + 0x28], 0x1
        jnz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        sub edi, 0x3
        jz L_41796c
        dec edi
        jnz L_418b59
        mov eax, dword ptr [esi + 0x2f4]
        dec eax
        mov dword ptr [esi + 0x2f4], eax
        jnz L_418b59
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
        jmp L_418b59
    L_41796c:
        mov ecx, dword ptr [esi + 0x2f4]
        push esi
        inc ecx
        mov dword ptr [esi + 0x2f4], ecx
        mov eax, dword ptr [esi + 0x28]
        or al, 0x10
        mov dword ptr [esi + 0x28], eax
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_418b59
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_418b59
    L_4179b2:
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        cmp eax, ebp
        jz L_4179ca
        mov edi, dword ptr [esi + 0x28]
        not edi
        shr edi, 0xe
        and edi, 0x1
    L_4179ca:
        cmp edi, ebp
        jz L_417a1b
        mov edi, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        or edi, 0x5000
        mov dword ptr [esi + 0x28], edi
        mov eax, dword ptr [esi + 0x270]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x2000000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x2f8]
        mov dword ptr [esi + 0x68], ebp
    L_4179ff:
        cmp eax, ebp
        jz L_418b59
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2f8], ebp
        jmp L_418b59
    L_417a1b:
        mov ecx, dword ptr [esi + 0x28]
        mov edi, 0x3f800000
        and ch, 0xbf
        or ch, 0x10
        mov dword ptr [esi + 0x28], ecx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        jz L_417a52
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_417a58
    L_417a52:
        mov dword ptr [esi + 0x1b8], edi
    L_417a58:
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x3
        ja L_417a76
        cmp eax, 0
        je L_417a6f
        cmp eax, 1
        je L_417a6a
        cmp eax, 2
        je L_417a6a
        cmp eax, 3
        je L_417a6a
        int 3  // Sprungtabelle 0x418c90 (4 Einträge), eax vorher geprüft
    L_417a6a:
        mov dword ptr [esi + 0x68], edi
        jmp L_417a76
    L_417a6f:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_417a76:
        cmp dword ptr [esi + 0x2f8], ebp
        jnz L_418b59
        lea edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push ebp
        push ebp
        push ebp
        push ebp
        push edi
        push 0x3f19999a
        push 0x6f7
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0xbf800000
        push eax
        jmp L_417e44
    L_417ab2:
        mov eax, dword ptr [esi + 0x28]
        test edi, edi
        jz L_417ac4
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
        jmp L_418b59
    L_417ac4:
        and ah, 0xfe
        mov dword ptr [esi + 0x28], eax
        jmp L_418b59
    L_417acf:
        mov ecx, dword ptr [esp + 0xac]
        push ecx
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_417aeb:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [esi + 0x26c]
        push edx
        push edi
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_418b59
    L_417b2b:
        cmp eax, 0x262
        ja L_417e59
        jz L_417e01
        add eax, 0xfffffdb3
        cmp eax, 0x10
        ja L_418b59
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_418cc0]
        cmp edx, 0
        je L_417b59
        cmp edx, 1
        je L_416d79
        cmp edx, 2
        je L_417df3
        cmp edx, 3
        je L_417ce3
        cmp edx, 4
        je L_417dc3
        cmp edx, 5
        je L_417d93
        cmp edx, 6
        je L_417b99
        cmp edx, 7
        je L_418b59
        int 3  // Sprungtabelle 0x418ca0 (8 Einträge), edx vorher geprüft
    L_417b59:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0xac]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_417b99:
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        cmp eax, ebp
        jz L_417bb1
        mov edi, dword ptr [esi + 0x28]
        not edi
        shr edi, 0x1a
        and edi, 0x1
    L_417bb1:
        mov edx, dword ptr [esi + 0x28]
        cmp edi, ebp
        jz L_417c35
        or edx, 0x4005000
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x20
        mov dword ptr [esi + 0x68], ebp
        push edx
        push 0x194
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x2f8]
        add esp, 0x8
        cmp eax, ebp
        jz L_417c10
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2f8], ebp
    L_417c10:
        push ebp
        push 0x100
    L_417c16:
        mov eax, dword ptr [esi + 0x26c]
        push 0x283
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_418b59
    L_417c35:
        and edx, 0xfbffbfff
        mov edi, 0x3f800000
        or dh, 0x10
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        jz L_417c6c
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_417c72
    L_417c6c:
        mov dword ptr [esi + 0x1b8], edi
    L_417c72:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        push eax
        push 0x195
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x8
        and eax, 0x3
        cmp eax, 0x3
        ja L_417ca7
        cmp eax, 0
        je L_417ca0
        cmp eax, 1
        je L_417c9b
        cmp eax, 2
        je L_417c9b
        cmp eax, 3
        je L_417c9b
        int 3  // Sprungtabelle 0x418cd4 (4 Einträge), eax vorher geprüft
    L_417c9b:
        mov dword ptr [esi + 0x68], edi
        jmp L_417ca7
    L_417ca0:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_417ca7:
        cmp dword ptr [esi + 0x2f8], ebp
        jnz L_418b59
        lea ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push ebp
        push ebp
        push ebp
        push ebp
        push edi
        push 0x3f19999a
        push 0x6f7
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0xbf800000
        push edx
        jmp L_417e44
    L_417ce3:
        mov eax, dword ptr [esi + 0x2fc]
        xor ebp, ebp
        push ebp
        push ebp
        mov ecx, dword ptr [eax + 0xcc]
        push 0x429
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [eax]
        mov ecx, dword ptr [esp + 0xc0]
        mov eax, edx
        mov dword ptr [esp + 0x20], edx
        mov edx, dword ptr [esi + 0x270]
        push eax
        push ecx
        push edi
        push edx
        push esi
        call dword ptr [look_delta_clamp_418d20]
        mov eax, dword ptr [esi + 0x2fc]
        add esp, 0x24
        cmp eax, ebp
        jz L_418b59
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        jz L_418b59
        lea ecx, dword ptr [esp + 0x14]
        lea edx, dword ptr [esp + 0x50]
        push ecx
        push edx
        push 0x56125c
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_418b59
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x50]
        add eax, 0x20
        push eax
        push ecx
        push 0x641
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_418b59
    L_417d93:
        mov esi, dword ptr [esi + 0x2fc]
        test esi, esi
        jz L_418b59
        mov edx, dword ptr [esp + 0xb0]
        mov eax, dword ptr [esi + 0xcc]
        push edx
        push edi
        push 0x254
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_418b59
    L_417dc3:
        mov esi, dword ptr [esi + 0x2fc]
        test esi, esi
        jz L_418b59
        mov ecx, dword ptr [esp + 0xb0]
        mov edx, dword ptr [esi + 0xcc]
        push ecx
        push edi
        push 0x428
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_418b59
    L_417df3:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_417e01:
        mov eax, dword ptr [esi + 0x2f8]
        xor ebp, ebp
        cmp edi, ebp
        jz L_4179ff
        cmp eax, ebp
        jnz L_418b59
        lea eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esi + 0x270]
        push eax
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f800000
        push 0x3f19999a
        push 0x6f7
        mov dword ptr [esp + 0x34], ebp
        mov dword ptr [esp + 0x38], 0xbf800000
        push ecx
    L_417e44:
        push 0x6
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x2f8], eax
        jmp L_418b59
    L_417e59:
        cmp eax, 0x27a
        ja L_41894c
        jz L_418728
        add eax, 0xfffffd9c
        cmp eax, 0x13
        ja L_418b59
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_418d08]
        cmp edx, 0
        je L_417e87
        cmp edx, 1
        je L_4182eb
        cmp edx, 2
        je L_41818f
        cmp edx, 3
        je L_418264
        cmp edx, 4
        je L_417fee
        cmp edx, 5
        je L_4180b9
        cmp edx, 6
        je L_4183ad
        cmp edx, 7
        je L_4185d3
        cmp edx, 8
        je L_418b59
        int 3  // Sprungtabelle 0x418ce4 (9 Einträge), edx vorher geprüft
    L_417e87:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        push edi
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x10], eax
        jz L_418b59
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_417edf
        cmp eax, 0x3
        ja L_417edf
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_417edf:
        cmp edi, ebp
        jz L_418b59
        mov ebx, dword ptr [esp + 0xb0]
        push edi
        push ebx
        push esi
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_418b59
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_417f1d
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_417f1d:
        push 0x30
        lea ecx, dword ptr [esp + 0x54]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x5c]
        push edx
        push eax
        mov dword ptr [esp + 0x64], 0x1
        mov dword ptr [esp + 0x68], edi
        mov dword ptr [esp + 0x70], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x28]
        and al, 0xfd
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x28], eax
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x18
        cmp eax, ebp
        jz L_417f90
        lea edx, dword ptr [esp + 0x90]
        lea ecx, dword ptr [esp + 0x14]
        push edx
        push ecx
        push eax
        call dword ptr [locator_pos_dir_get_423de0]
        add esp, 0xc
        jmp L_417fad
    L_417f90:
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x14], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x18], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x1c], edx
    L_417fad:
        lea eax, dword ptr [esp + 0x20]
        push ebp
        lea ecx, dword ptr [esi + 0x10]
        push eax
        mov eax, dword ptr [esp + 0x18]
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        push edx
        push eax
        call dword ptr [locator_find_or_default_42d480]
        add esp, 0x14
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_418b59
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_418b59
    L_417fee:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        mov edx, dword ptr [esi + 0x26c]
        cmp dword ptr [edx + 0x10], edi
        jz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_418b59
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41805a
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41805a:
        push 0x30
        lea ecx, dword ptr [esp + 0x54]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x5c]
        push edx
        push eax
        mov dword ptr [esp + 0x64], 0x6
        mov dword ptr [esp + 0x68], edi
        mov dword ptr [esp + 0x8c], 0x40a00000
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x164], ebp
        mov dword ptr [esi + 0x16c], 0xbf800000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_41816a
    L_4180b9:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_41810b
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41810b:
        push 0x30
        lea eax, dword ptr [esp + 0x24]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xbc]
        add esp, 0xc
        cmp eax, ebp
        mov dword ptr [esp + 0x20], 0xb
        mov dword ptr [esi + 0x1bc], ebp
        jz L_418152
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x2c], 0x1
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], eax
        jmp L_418156
    L_418152:
        mov dword ptr [esp + 0x2c], ebp
    L_418156:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x20]
        push ecx
        push edx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
    L_41816a:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_418b59
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_418b59
    L_41818f:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_4181d5
        cmp edi, ebp
        jz L_418b59
        cmp eax, 0x1
        jc L_418b59
    L_4181d5:
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_4181f7
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_4181f7:
        push 0x30
        lea eax, dword ptr [esp + 0x54]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x5c]
        push ecx
        push edx
        mov dword ptr [esp + 0x64], 0x5
        mov dword ptr [esp + 0x8c], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0x1bc], ebp
        mov eax, dword ptr [esi + 0x28]
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        jz L_418251
        or eax, 0x100000
        push ebp
        mov dword ptr [esi + 0x28], eax
        push 0x8000000
        jmp L_417c16
    L_418251:
        and eax, 0xffefffff
        push ebp
        mov dword ptr [esi + 0x28], eax
        push 0x8000000
        jmp L_417c16
    L_418264:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x8
        cmp ecx, 0x5
        jnz L_418b59
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_4182cf
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_4182cf:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        xor ebp, ebp
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_418b59
    L_4182eb:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_41832c
        cmp eax, 0x3
        ja L_41832c
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_41832c:
        xor ebp, ebp
        cmp edi, ebp
        jz L_418b59
        push esi
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x6c], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x2c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x34], 0x3
        mov dword ptr [esp + 0x44], ecx
        lea ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x4c], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x64], 0x3f800000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x1c
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_418b59
    L_4183ad:
        mov ecx, dword ptr [esi + 0x3c]
        cmp ecx, 0xf
        jz L_418b59
        mov eax, dword ptr [esi + 0x28]
        test al, 0x10
        jnz L_418b59
        mov edx, dword ptr [esp + 0xb0]
        xor ebp, ebp
        cmp edx, ebp
        jz L_4183ff
        mov esi, dword ptr [esi + 0x2fc]
        cmp esi, ebp
        jz L_418b59
        and eax, 0x4000
        push ebp
        push eax
        mov eax, dword ptr [esi + 0xcc]
        push 0x427
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_418b59
    L_4183ff:
        cmp edi, ebp
        jnz L_41847c
        and ah, 0x7f
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x2fc]
        cmp eax, ebp
        jz L_418b59
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x426
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x300]
        add esp, 0x10
        cmp eax, ebp
        jz L_418447
        push ebp
        push eax
        push 0x246
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_418447:
        push ebp
        push ebp
        push 0x636
        mov dword ptr [esi + 0x2fc], ebp
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push ebp
        push ebp
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_418b59
    L_41847c:
        cmp ecx, 0x8
        jz L_418b59
        cmp ecx, 0x9
        jz L_418b59
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_first_value_423c60]
        push 0x1
        push 0xc0
        push 0x246
        push ebx
        mov dword ptr [esi + 0x300], eax
        call dword ptr [input_dispatch]
        add esp, 0x14
        cmp eax, ebp
        mov dword ptr [esi + 0x2fc], eax
        jz L_418b59
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push 0x1
        push 0x426
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push ebp
        push 0x1
        push 0x636
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push ebp
        push ebp
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x1c
        cmp eax, ebp
        jz L_41852a
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41852a:
        push 0x30
        lea edx, dword ptr [esp + 0x54]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x5c]
        push eax
        push ecx
        mov dword ptr [esp + 0x64], 0x12
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x8c], 0x0
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0x1bc], ebp
        mov edi, dword ptr [esi + 0x28]
        or edi, 0x8000
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x28], edi
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x48], ebp
        mov eax, dword ptr [edx + 0xcc]
        push ebp
        push 0x100
        push 0x283
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x38], 0x1c
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esi + 0x270]
        push esi
        push ecx
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0x30
        jmp L_418b59
    L_4185d3:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_418b59
        mov ecx, dword ptr [esp + 0xb0]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_41861a
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_418b59
    L_41861a:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0xf
        cmp eax, ebx
        jnz L_418640
        fild dword ptr [esp + 0xac]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_418640:
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jle L_418b59
        mov edx, dword ptr [esp + 0xa0]
        push ebp
        push 0x1
        push 0x21e
        push edx
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x18
        cmp eax, ebp
        jz L_418694
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_418694:
        push 0x30
        lea ecx, dword ptr [esp + 0x24]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esp + 0xbc]
        fild dword ptr [esp + 0xb8]
        mov dword ptr [esp + 0x2c], 0x11
        mov edx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x30], edx
        lea edx, dword ptr [esp + 0x2c]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x54]
        push edx
        push eax
        mov dword ptr [esp + 0x3c], ecx
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x38], ebx
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x70], eax
        mov dword ptr [esi + 0x74], ebp
        mov edx, dword ptr [ecx + 0xcc]
        push ebp
        push 0x200
        push 0x283
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_418b59
    L_418728:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        cmp edi, 0xd0
        jc L_4187c6
        cmp edi, 0xd1
        ja L_4187c6
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        mov edx, dword ptr [esi + 0x25c]
        shl ecx, 0x3
        sub ecx, edi
        mov dword ptr [esp + 0x10], edx
        fld dword ptr [eax + ecx*4 + 0x44]
        fmul dword ptr ds:[0x55c370]
        fld dword ptr [esp + 0x10]
        mov eax, dword ptr [esi + 0x26c]
        fmul st, st(1)
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [esi + 0x26c]
        fstp st
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_4187b0
        mov eax, edx
        mov dword ptr [ecx + 0x84], eax
    L_4187b0:
        push esi
        call dword ptr [clear_flag800_42c810]
        add esp, 0x4
    L_4187b9:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    L_4187c6:
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        mov ecx, dword ptr [esi + 0x26c]
        push edi
        push ecx
        call dword ptr [list_find_msg_23d_423d50]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x8
        cmp ebx, ebp
        jz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        mov ebx, dword ptr [ebx + 0x1c]
        add esp, 0x4
        sub ebx, 0xc3
        jz L_4188b5
        dec ebx
        jnz L_418b59
        push esi
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41882d
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41882d:
        push 0x30
        lea eax, dword ptr [esp + 0x24]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x2c], 0x9
        mov dword ptr [esp + 0x30], edi
        mov dword ptr [esp + 0x34], ebp
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x3c], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x40], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [ecx + 0x8]
        lea edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x48], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x4c], ecx
        lea ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x54], 0x40000000
        mov dword ptr [esp + 0x50], edx
        push ecx
    L_41888f:
        push eax
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_418b59
    L_4188b5:
        push esi
        call dword ptr [reset_state_424f30]
        mov ebx, dword ptr [esp + 0xb4]
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebp
        jz L_418b59
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_418b59
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_418b59
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_418917
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_418917:
        push 0x30
        lea ecx, dword ptr [esp + 0x24]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x9
        mov dword ptr [esp + 0x30], edi
        mov dword ptr [esp + 0x34], ebx
        mov dword ptr [esp + 0x54], 0x41700000
        push edx
        jmp L_41888f
    L_41894c:
        cmp eax, 0x41a
        ja L_418a7f
        jz L_418a5a
        sub eax, 0x27b
        jz L_4189da
        sub eax, 0x3
        jz L_418985
        dec eax
        jnz L_418b59
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        jmp L_418b59
    L_418985:
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_4189a7
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_4189a7:
        mov eax, dword ptr [esp + 0xb0]
        xor ebp, ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x7c], 0x1
        jmp L_418b59
    L_4189da:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_418b59
        cmp eax, 0x9
        jz L_418b59
        cmp eax, 0xf
        jz L_418b59
        test byte ptr [esi + 0x28], 0x10
        jnz L_418b59
        push esi
        call dword ptr [move_value_42b260]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x8
        cmp eax, ebp
        jz L_418a26
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_418a26:
        push 0x30
        lea edx, dword ptr [esp + 0x54]
        push ebp
        push edx
        mov dword ptr [esi + 0x1bc], ebp
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x5c]
        push eax
        push ecx
        mov dword ptr [esp + 0x64], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_418b59
    L_418a5a:
        mov eax, dword ptr [esp + 0xb0]
        test eax, eax
        jz L_418b59
        mov edx, dword ptr [esi + 0x270]
        push edx
        push eax
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_418b59
    L_418a7f:
        sub eax, 0xc15
        jz L_418aae
        sub eax, 0x2
        jz L_418aa0
        dec eax
        jnz L_418b59
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfd
        mov dword ptr [esi + 0x2c], eax
        jmp L_418b59
    L_418aa0:
        mov eax, dword ptr [esi + 0x2c]
        or ah, 0x2
        mov dword ptr [esi + 0x2c], eax
        jmp L_418b59
    L_418aae:
        lea eax, dword ptr [esp + 0x14]
        lea ecx, dword ptr [esp + 0x90]
        push eax
        lea edx, dword ptr [edi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0x9c], 0x0
        mov dword ptr [esp + 0xa0], 0xbf800000
        mov dword ptr [esp + 0xa4], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        test ah, 0x2
        jnz L_418b09
        fld dword ptr [edi + 0x4c]
        fsub dword ptr ds:[0x55c354]
        lea eax, dword ptr [edi + 0x44]
        push eax
        push esi
        fstp dword ptr [edi + 0x4c]
        call dword ptr [raise_to_ground_42aca0]
        add esp, 0x8
    L_418b09:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x14]
        add edi, 0x44
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x24]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x2c]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push esi
        call dword ptr [yaw_sincos_set_420980]
        add esp, 0x18
    L_418b59:
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [esp + 0xac]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xbc]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0xb0]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0xb0]
        push edx
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x8c
        ret
    }
}
RE_HOOK(0x416810, entry_c9_message_416810, "81 ec 8c 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xcd (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. dispatch_computer_23_4080a0, sprite_effects_init_408520, effects_sprites_init_407910,
// sub_402450; Texte "sprites/effects/Flare01.ppm", "manims"; 9 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x418ed0
__declspec(naked) int __cdecl entry_cd_message_418ed0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x80
        push ebx
        mov ebx, dword ptr [esp + 0x88]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0xa0]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x9c]
        cmp eax, 0x246
        ja L_41a1f1
        cmp eax, 0x246
        jz L_41a19b
        cmp eax, 0x219
        ja L_419c2e
        jz L_4197f9
        cmp eax, 0x118
        ja L_41951f
        jz L_41950e
        dec eax
        cmp eax, 0x34
        ja L_41b237
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_41b298]
        cmp ecx, 0
        je L_418f46
        cmp ecx, 1
        je L_4191f8
        cmp ecx, 2
        je L_419300
        cmp ecx, 3
        je L_419431
        cmp ecx, 4
        je L_4194e8
        cmp ecx, 5
        je L_41939d
        cmp ecx, 6
        je L_41b237
        int 3  // Sprungtabelle 0x41b27c (7 Einträge), ecx vorher geprüft
    L_418f46:
        xor ebp, ebp
        mov dword ptr [esi + 0x26c], edi
        mov dword ptr [esi + 0x2f4], ebp
        call dword ptr [dispatch_computer_23_4080a0]
        mov edx, dword ptr [esp + 0x94]
        mov dword ptr [esi + 0x2f0], eax
        lea eax, dword ptr [esp + 0x34]
        lea ecx, dword ptr [esi + 0x2b8]
        push eax
        push ecx
        mov dword ptr [esi + 0x2f8], ebp
        mov dword ptr [esp + 0x44], 0x1
        mov dword ptr [esp + 0x48], 0xfffff0d9
        mov dword ptr [esp + 0x4c], 0x41c80000
        mov dword ptr [esp + 0x50], 0x40a00000
        mov dword ptr [esp + 0x40], 0x5
        mov dword ptr [esp + 0x3c], edx
        call dword ptr [sprite_effects_init_408520]
        lea edx, dword ptr [esi + 0x27c]
        push edx
        call dword ptr [effects_sprites_init_407910]
        add esp, 0xc
        mov dword ptr [esi + 0x2b4], ebp
        mov dword ptr [esi + 0x278], ebp
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x5612dc
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3f800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f800000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], eax
        push 0x41800000
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x40]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push 0x668
        push edx
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x58], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        mov ebx, dword ptr [esp + 0xd0]
        mov dword ptr [esi + 0x300], eax
        add esp, 0x2c
        mov eax, dword ptr [ebx]
        cmp eax, 0x7e
        jc L_41908e
        cmp eax, 0x7f
        ja L_41908e
        mov edi, eax
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [edi + edi*4]
        push 0x561120
        shl ecx, 0x3
        sub ecx, edi
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_419086
        push 0x56111c
        push edi
        jmp L_41909a
    L_419086:
        push 0x561118
        push edi
        jmp L_41909a
    L_41908e:
        push 0x561120
        push 0x561118
        push 0x7e
    L_41909a:
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov edi, eax
        lea ecx, dword ptr [esp + 0x10]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5611c0
        push edi
        call dword ptr [file_load_dispatch_545ca0]
        add ebx, 0x8
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x64]
        mov edx, dword ptr [ebx]
        add esp, 0x14
        rep stosd
        mov eax, dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x50], edx
        push ebp
        lea edx, dword ptr [esp + 0x54]
        mov ecx, dword ptr [ebx + 0x8]
        push ebp
        mov dword ptr [esp + 0x60], ecx
        mov dword ptr [esp + 0x5c], eax
        fld dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x55c3b4]
        mov eax, dword ptr [esp + 0x18]
        push edx
        push ebp
        push ebp
        push eax
        mov dword ptr [esp + 0x74], 0x0
        fstp dword ptr [esp + 0x70]
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x7c], 0x3f800000
        mov dword ptr [esp + 0x80], 0x0
        mov dword ptr [esp + 0x84], 0x3f4ccccd
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_41916d
        mov dword ptr [eax + 0x8], edi
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0x30
        push eax
        push ecx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_41916d:
        lea edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x34], 0x0
        push edx
        push ebp
        push ebp
        push ebp
        push ebp
        push 0x3f800000
        push 0x3f19999a
        push 0x6f7
        push edi
        push 0x6
        mov dword ptr [esp + 0x60], 0xbf800000
        call dword ptr [entry_create_493ca0]
        mov edi, dword ptr [esp + 0xbc]
        push ebp
        push ebp
        push 0x216
        push edi
        mov dword ptr [esi + 0x2fc], eax
        call dword ptr [input_dispatch]
        add esp, 0x38
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_4191cb
        or dword ptr [eax + 0xc], 0x8000000
    L_4191cb:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esi + 0x26c]
        push eax
        push ecx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        push ebp
        push 0xb9
        push 0x23c
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_41b237
    L_4191f8:
        mov eax, dword ptr [esi + 0x1f8]
        xor ebp, ebp
        cmp eax, ebp
        jz L_419213
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_419213:
        mov eax, dword ptr [esi + 0x2fc]
        cmp eax, ebp
        jz L_419226
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_419226:
        mov edx, dword ptr [esi + 0x2f0]
        push ebp
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea eax, dword ptr [esi + 0x2b8]
        push eax
        call dword ptr [obj_release_nodes_408730]
        lea ecx, dword ptr [esi + 0x27c]
        push ecx
        call dword ptr [obj_reset_407a80]
        mov eax, dword ptr [esi + 0x1ac]
        add esp, 0x18
        cmp eax, ebp
        jz L_419272
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_419272:
        mov edx, dword ptr [esi + 0xac]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push eax
        call dword ptr [free_block_and_field4_5407f0]
        mov ecx, dword ptr [esi + 0xb0]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push edx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_4192b4
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_4192b4:
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_41b237
    L_4192d5:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_4192d5
        jmp L_41b237
    L_419300:
        mov eax, dword ptr [edi + 0x10]
        sub eax, 0x3
        jz L_419341
        sub eax, 0x2
        jnz L_41b237
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        push edi
        push edx
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        add esi, 0x2b8
        push ecx
        push eax
        push esi
        call dword ptr [draw_anchor_quads_4087c0]
        add esp, 0x14
        jmp L_41b237
    L_419341:
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        lea edx, dword ptr [esp + 0x14]
        push 0x5610d4
        push edx
        call dword ptr [crt_sprintf]
        mov edx, dword ptr [edi + 0x8]
        lea eax, dword ptr [esp + 0x40]
        push 0x0
        push eax
        mov eax, dword ptr [edx + 0x10]
        lea ecx, dword ptr [esp + 0x24]
        push ecx
        push eax
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x1c
        jmp L_41b237
    L_41939d:
        mov eax, dword ptr [edi + 0x8]
        dec eax
        jz L_4193d9
        dec eax
        jnz L_41b237
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0xa4]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [edi + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_4193d9:
        fld dword ptr [edi + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0xa4]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov ecx, dword ptr [esi + 0x88]
        push ecx
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_419431:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_4194d8
        cmp eax, 0x9
        jz L_4194d8
        mov edx, dword ptr [esp + 0xa4]
        xor ebp, ebp
        push ebp
        push ebp
        mov eax, dword ptr [edx + 0x8]
        push 0x118
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edi, eax
        mov eax, dword ptr [edx + 0x14]
        push ebp
        push eax
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_41949d
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41949d:
        cmp edi, ebp
        jz L_41a666
        cmp eax, ebp
        jz L_41a666
        mov ecx, dword ptr [eax + 0x18]
        mov eax, dword ptr [edi + 0x14]
        test ecx, eax
        jz L_41a666
        mov edx, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [edx + 0x9c]
        fnstsw ax
        test ah, 0x41
        jz L_41a666
    L_4194d8:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_4194e8:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_4194d8
        cmp eax, 0x9
        jz L_4194d8
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41950e:
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41951f:
        add eax, 0xfffffded
        cmp eax, 0x5
        ja L_41b237
        cmp eax, 0
        je L_419534
        cmp eax, 1
        je L_41973f
        cmp eax, 2
        je L_419753
        cmp eax, 3
        je L_4197c1
        cmp eax, 4
        je L_41b237
        cmp eax, 5
        je L_4197d5
        int 3  // Sprungtabelle 0x41b2d0 (6 Einträge), eax vorher geprüft
    L_419534:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_41971f
        cmp eax, 0x8
        jz L_41971f
        mov eax, dword ptr [esi + 0x7c]
        xor ebp, ebp
        cmp eax, ebp
        push esi
        push ebx
        jnz L_419564
        mov eax, dword ptr [esp + 0xac]
        push eax
        push edi
        call dword ptr [unit_command_update_424f70]
        jmp L_419572
    L_419564:
        mov ecx, dword ptr [esp + 0xac]
        push ecx
        push edi
        call dword ptr [unit_order_step_41fce0]
    L_419572:
        add esp, 0x10
        push esi
        call dword ptr [fade_field8c_41b710]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x4
        test ah, 0x8
        jz L_41958f
        push esi
        call dword ptr [proximity_notify_41b650]
        add esp, 0x4
    L_41958f:
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        push edx
        lea edx, dword ptr [esi + 0x2b8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push edx
        call dword ptr [state1_forward_409500_408620]
        mov eax, dword ptr [esi + 0x1bc]
        mov edi, 0x1
        add esp, 0x10
        cmp eax, edi
        mov eax, dword ptr [esi + 0x2b4]
        jnz L_419683
        cmp eax, ebp
        jnz L_419603
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0xc]
        lea edx, dword ptr [esp + 0x38]
        lea eax, dword ptr [esi + 0x27c]
        push edx
        push eax
        mov dword ptr [esp + 0x40], ecx
        call dword ptr [obj_init_table_407f40]
        add esp, 0xc
        mov dword ptr [esi + 0x2b4], edi
    L_419603:
        mov eax, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x50]
        push ecx
        push edx
        push -0x1
        push ebp
        push 0xc
        push eax
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_419658
        mov ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [esp + 0x84]
        mov eax, dword ptr [esp + 0x88]
        mov dword ptr [esi + 0x290], ecx
        mov dword ptr [esi + 0x294], edx
        lea edx, dword ptr [esi + 0x27c]
        mov dword ptr [esi + 0x298], eax
        push edx
        jmp L_419717
    L_419658:
        mov ecx, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x290]
        add ecx, 0x20
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        lea edx, dword ptr [esi + 0x27c]
        push edx
        jmp L_419717
    L_419683:
        cmp eax, edi
        jnz L_41971f
        lea edi, dword ptr [esi + 0x27c]
        push edi
        call dword ptr [obj_clear_list_407fe0]
        push edi
        call dword ptr [field0_zero_408010]
        add esp, 0x8
        test al, 0x1
        jz L_4196ac
        mov dword ptr [esi + 0x2b4], ebp
        jmp L_41971f
    L_4196ac:
        mov edx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push -0x1
        push ebp
        push 0xc
        push edx
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_4196f7
        mov eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x88]
        mov dword ptr [esi + 0x290], eax
        mov dword ptr [esi + 0x294], ecx
        mov dword ptr [esi + 0x298], edx
        jmp L_419716
    L_4196f7:
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esi + 0x290]
        add eax, 0x20
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
    L_419716:
        push edi
    L_419717:
        call dword ptr [effect_slots20_update_407ad0]
        add esp, 0x4
    L_41971f:
        cmp dword ptr [esi + 0x3c], 0x9
        jnz L_41b237
        mov ecx, dword ptr [esi + 0x270]
        push esi
        push ecx
        push ebx
        call dword ptr [timer_wrap_420920]
        add esp, 0xc
        jmp L_41b237
    L_41973f:
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_419753:
        lea edx, dword ptr [esi + 0x27c]
        push edx
        call dword ptr [always_true]
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x270], eax
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0x20
        add eax, 0x18
        add esp, 0x14
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_4197ac
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push ebx
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
    L_4197ac:
        mov eax, dword ptr [esi + 0x270]
        push eax
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_41b237
    L_4197c1:
        push esi
        call dword ptr [list_pick_first_41b830]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_4197d5:
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov eax, dword ptr [edx]
        mov dword ptr [edi], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [edi + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [edi + 0x8], edx
        jmp L_41b237
    L_4197f9:
        mov dword ptr [esi + 0x6c], 0x1
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        cmp eax, 0x6
        jz L_419813
        cmp eax, 0x7
        jnz L_41995e
    L_419813:
        mov ebx, dword ptr [esp + 0xa4]
        cmp ebx, ebp
        jz L_419965
        cmp dword ptr [ebx + 0x8], 0x1
        jnz L_419847
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [ebx + 0xc]
        push ebp
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x414
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_419847:
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [eax + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_419965
        mov eax, 0x8
        push ebp
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x38], eax
        push ebp
        mov edx, dword ptr [ecx + 0xc8]
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0x10]
        push ebp
        push ecx
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2b8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_4198fa
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_4198fa:
        mov eax, dword ptr [esp + 0x94]
        push ebp
        push ebp
        push 0x25b
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x28]
        add esp, 0x10
        and dh, 0xf3
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x2fc]
        cmp eax, ebp
        jz L_419933
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2fc], ebp
    L_419933:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x4
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
        jmp L_419965
    L_41995e:
        mov ebx, dword ptr [esp + 0xa4]
    L_419965:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_41b237
        cmp eax, 0x7
        jz L_41b237
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp ebx, ebp
        jz L_419be5
        mov eax, dword ptr [ebx + 0x8]
        mov edi, 0x1
        cmp eax, edi
        jnz L_4199bf
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [ebx + 0xc]
        push ebp
        push ecx
        mov eax, dword ptr [edx + 0xcc]
        push 0x414
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4199bf:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_4199d0
        mov ecx, dword ptr [esi + 0x38]
        mov edx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x40], ecx
        mov dword ptr [esi + 0x44], edx
    L_4199d0:
        cmp dword ptr [esi + 0x38], edi
        jnz L_4199da
        cmp dword ptr [esi + 0x3c], edi
        jz L_4199dd
    L_4199da:
        mov dword ptr [esi + 0x48], ebp
    L_4199dd:
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [ebx + 0xc]
        fstp dword ptr [edi]
        fld dword ptr [ebx + 0x10]
        fstp dword ptr [esi + 0x5c]
        push edi
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_419a32
        mov word ptr [esi + 0x54], 0x1
        jmp L_419a36
    L_419a32:
        mov word ptr [esi + 0x54], bp
    L_419a36:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_419b75
        mov eax, 0x8
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xc4], ebp
        push ebp
        push ebp
        mov ecx, dword ptr [eax + 0xc8]
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov eax, dword ptr [edx + 0x10]
        push ebp
        push eax
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2b8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_419b11
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_419b11:
        mov eax, dword ptr [esp + 0x94]
        push ebp
        push ebp
        push 0x25b
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x28]
        add esp, 0x10
        and dh, 0xf3
        mov dword ptr [esi + 0x28], edx
        mov eax, dword ptr [esi + 0x2fc]
        cmp eax, ebp
        jz L_419b4a
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2fc], ebp
    L_419b4a:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esi + 0x26c]
        add esp, 0x4
        mov ecx, dword ptr [eax + 0x18]
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [esi + 0x274]
        or al, 0x40
        mov dword ptr [esi + 0x274], eax
        jmp L_419bc6
    L_419b75:
        mov eax, dword ptr [ebx + 0x34]
        test ah, 0x8
        jnz L_419bc6
        test ah, 0x2
        jz L_419bc6
        fld dword ptr [ebx]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_419b9b
        mov eax, 0x6
    L_419b9b:
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [ecx + 0xc8]
        push ebp
        push ebp
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_419bc6:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esp + 0x94]
        push esi
        push eax
        push ecx
        call dword ptr [unit_anim_state_update_4213a0]
        push ebx
        push esi
        call dword ptr [low_health_notify_42c760]
        add esp, 0x14
    L_419be5:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, 0x100
        test eax, edi
        jnz L_41b237
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_41b237
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, edi
        jmp L_41b234
    L_419c2e:
        add eax, 0xfffffde6
        cmp eax, 0x2a
        ja L_41b237
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_41b318]
        cmp ecx, 0
        je L_419d3f
        cmp ecx, 1
        je L_419d63
        cmp ecx, 2
        je L_419d85
        cmp ecx, 3
        je L_419f27
        cmp ecx, 4
        je L_41a17f
        cmp ecx, 5
        je L_419c4b
        cmp ecx, 6
        je L_419c5a
        cmp ecx, 7
        je L_419f73
        cmp ecx, 8
        je L_419fd9
        cmp ecx, 9
        je L_41a073
        cmp ecx, 10
        je L_41a162
        cmp ecx, 11
        je L_41b237
        int 3  // Sprungtabelle 0x41b2e8 (12 Einträge), ecx vorher geprüft
    L_419c4b:
        push edi
        push esi
        call dword ptr [engine_noop]
        add esp, 0x8
        jmp L_41b237
    L_419c5a:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0xa0]
        xor ebp, ebp
        mov edx, dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x74], eax
        add eax, 0xd0
        push ebp
        mov dword ptr [esp + 0x74], eax
        lea eax, dword ptr [esp + 0x54]
        push eax
        push 0x113
        mov dword ptr [esp + 0x60], edx
        mov dword ptr [esp + 0x5c], ebx
        mov dword ptr [esp + 0x84], 0x1
        mov dword ptr [esp + 0x98], ebp
        mov dword ptr [esp + 0x88], ebp
        mov dword ptr [esp + 0x8c], 0x3f800000
        mov dword ptr [esp + 0x90], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x6c], ebp
        mov dword ptr [esp + 0x70], ebp
        mov dword ptr [esp + 0x74], ebp
        mov dword ptr [esp + 0x78], ebp
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_419d32
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_419d06
        mov eax, dword ptr [edi + 0x10]
        push ebp
        push eax
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_419d06:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x94]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        push ebx
        push esi
        push eax
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov ecx, dword ptr [edi + 0x10]
        mov edx, dword ptr [esi + 0x26c]
        push ecx
        push edx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_419d32:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_419d3f:
        test byte ptr [esi + 0x28], 0x10
        jnz L_4194d8
        test dword ptr [esi + 0x2c], 0x10000
        jnz L_4194d8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_419d63:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_4194d8
        cmp esi, 0x9
        jz L_4194d8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_419d85:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        mov ecx, dword ptr [esi + 0x64]
        and ecx, 0x3
        cmp ecx, edi
        jnz L_419db2
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        jmp L_41b237
    L_419db2:
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_419e40
        cmp eax, 0
        je L_419e2c
        cmp eax, 1
        je L_419e40
        cmp eax, 2
        je L_419e15
        cmp eax, 3
        je L_419de2
        int 3  // Sprungtabelle 0x41b344 (4 Einträge), eax vorher geprüft
    L_419de2:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_419e40
    L_419e15:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_419e3d
    L_419e2c:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_419e3d:
        fstp dword ptr [eax + 0x44]
    L_419e40:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0xc4], ebp
        and al, 0xfc
        mov dword ptr [esi + 0xc0], ebp
        or eax, edi
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0xe8], ebp
        ja L_419f02
        cmp eax, 0
        je L_419ee3
        cmp eax, 1
        je L_419eda
        cmp eax, 2
        je L_419ebc
        cmp eax, 3
        je L_419e76
        int 3  // Sprungtabelle 0x41b354 (4 Einträge), eax vorher geprüft
    L_419e76:
        mov eax, 0x11
        push esi
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push ebx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        call dword ptr [unit_anim_state_update_4213a0]
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        jmp L_419eff
    L_419ebc:
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        jmp L_419eff
    L_419eda:
        mov dword ptr [esi + 0x68], 0x3f800000
        jmp L_419f02
    L_419ee3:
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
    L_419eff:
        fstp dword ptr [eax + 0x44]
    L_419f02:
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x80000
        push 0x283
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41b237
    L_419f27:
        xor ebp, ebp
        xor eax, eax
        cmp edi, ebp
        mov dword ptr [esi + 0xec], edi
        jle L_41b237
        mov ecx, dword ptr [esp + 0xa4]
        lea edx, dword ptr [esi + 0xf8]
    L_419f46:
        cmp eax, 0x8
        jge L_41b237
        mov esi, ecx
        mov ebx, edx
        inc eax
        add ecx, 0xc
        mov ebp, dword ptr [esi]
        add edx, 0xc
        mov dword ptr [ebx], ebp
        cmp eax, edi
        mov ebp, dword ptr [esi + 0x4]
        mov dword ptr [ebx + 0x4], ebp
        mov esi, dword ptr [esi + 0x8]
        mov dword ptr [ebx + 0x8], esi
        jl L_419f46
        jmp L_41b237
    L_419f73:
        mov eax, dword ptr [esp + 0xa4]
        xor ebp, ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x26c]
        jz L_419fb6
        mov edx, dword ptr [eax + 0xc4]
        mov edi, dword ptr [esi + 0x2b8]
        lea ecx, dword ptr [esi + 0x2b8]
        add edx, 0x54
        add eax, 0x20
        push edx
        push eax
        xor eax, eax
        cmp edi, ebp
        setz al
        push eax
        push ecx
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_41b237
    L_419fb6:
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        add esi, 0x2b8
        push ecx
        push eax
        push edi
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_41b237
    L_419fd9:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        test byte ptr [esi + 0x28], 0x1
        jnz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        sub edi, 0x3
        jz L_41a02d
        dec edi
        jnz L_41b237
        mov eax, dword ptr [esi + 0x2f8]
        dec eax
        mov dword ptr [esi + 0x2f8], eax
        jnz L_41b237
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
        jmp L_41b237
    L_41a02d:
        mov ecx, dword ptr [esi + 0x2f8]
        push esi
        inc ecx
        mov dword ptr [esi + 0x2f8], ecx
        mov eax, dword ptr [esi + 0x28]
        or al, 0x10
        mov dword ptr [esi + 0x28], eax
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_41b237
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_41b237
    L_41a073:
        mov eax, dword ptr [esp + 0xa4]
        xor ebp, ebp
        cmp eax, ebp
        jz L_41a08b
        mov edi, dword ptr [esi + 0x28]
        not edi
        shr edi, 0xe
        and edi, 0x1
    L_41a08b:
        cmp edi, ebp
        jz L_41a0dc
        mov edi, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        or edi, 0x5000
        mov dword ptr [esi + 0x28], edi
        mov eax, dword ptr [esi + 0x270]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x2000000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x2fc]
        mov dword ptr [esi + 0x68], ebp
    L_41a0c0:
        cmp eax, ebp
        jz L_41b237
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x2fc], ebp
        jmp L_41b237
    L_41a0dc:
        mov ecx, dword ptr [esi + 0x28]
        mov ebx, 0x3f800000
        and ch, 0xbf
        or ch, 0x10
        mov dword ptr [esi + 0x28], ecx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        jz L_41a113
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_41a119
    L_41a113:
        mov dword ptr [esi + 0x1b8], ebx
    L_41a119:
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x3
        ja L_41a137
        cmp eax, 0
        je L_41a130
        cmp eax, 1
        je L_41a12b
        cmp eax, 2
        je L_41a12b
        cmp eax, 3
        je L_41a12b
        int 3  // Sprungtabelle 0x41b364 (4 Einträge), eax vorher geprüft
    L_41a12b:
        mov dword ptr [esi + 0x68], ebx
        jmp L_41a137
    L_41a130:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_41a137:
        cmp dword ptr [esi + 0x2fc], ebp
        jnz L_41b237
        lea edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x34], 0x0
        push edx
        push ebp
        push ebp
        push ebp
        push ebp
        mov dword ptr [esp + 0x4c], 0xbf800000
        push ebx
        jmp L_41aa43
    L_41a162:
        mov eax, dword ptr [esi + 0x28]
        test edi, edi
        jz L_41a174
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
        jmp L_41b237
    L_41a174:
        and ah, 0xfe
        mov dword ptr [esi + 0x28], eax
        jmp L_41b237
    L_41a17f:
        mov ecx, dword ptr [esp + 0xa0]
        push ecx
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41a19b:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_first_atd0_423c80]
        mov ebx, eax
        mov eax, dword ptr [esp + 0xa8]
        push eax
        push edi
        push esi
        call dword ptr [list_select_entry_423930]
        mov ecx, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        push ebp
        push ecx
        push esi
        mov edi, eax
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0x1c
        cmp ebx, ebp
        jz L_41a1e6
        cmp edi, ebp
        jz L_41a1e6
        mov edx, dword ptr [edi + 0x1c]
        mov eax, dword ptr [ebx + 0x1c]
        push edx
        push eax
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
        add esp, 0xc
    L_41a1e6:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfe
        jmp L_41b234
    L_41a1f1:
        cmp eax, 0x26b
        ja L_41aaec
        jz L_41aa69
        add eax, 0xfffffdb5
        cmp eax, 0x1f
        ja L_41b237
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_41b3a8]
        cmp ecx, 0
        je L_41a459
        cmp ecx, 1
        je L_41a9c3
        cmp ecx, 2
        je L_4194d8
        cmp ecx, 3
        je L_41aa03
        cmp ecx, 4
        je L_41a619
        cmp ecx, 5
        je L_41a88a
        cmp ecx, 6
        je L_41a55b
        cmp ecx, 7
        je L_41a8c6
        cmp ecx, 8
        je L_41aa11
        cmp ecx, 9
        je L_41a21f
        cmp ecx, 10
        je L_41a499
        cmp ecx, 11
        je L_41a37c
        cmp ecx, 12
        je L_41b237
        int 3  // Sprungtabelle 0x41b374 (13 Einträge), ecx vorher geprüft
    L_41a21f:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        push edi
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x10], eax
        jz L_41b237
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_41a277
        cmp eax, 0x3
        ja L_41a277
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_41a277:
        cmp edi, ebp
        jz L_41b237
        mov ebx, dword ptr [esp + 0xa4]
        push edi
        push ebx
        push esi
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_41b237
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_41a2b5
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41a2b5:
        push 0x30
        lea eax, dword ptr [esp + 0x54]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x5c]
        push ecx
        push edx
        mov dword ptr [esp + 0x64], 0x1
        mov dword ptr [esp + 0x68], edi
        mov dword ptr [esp + 0x70], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0xe8], ebp
        and al, 0xfd
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0xd0
        push eax
        call dword ptr [list_first]
        add esp, 0x18
        cmp eax, ebp
        jz L_41a31e
        lea ecx, dword ptr [esp + 0x28]
        lea edx, dword ptr [esp + 0x34]
        push ecx
        push edx
        push eax
        call dword ptr [locator_pos_dir_get_423de0]
        add esp, 0xc
        jmp L_41a33b
    L_41a31e:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], eax
    L_41a33b:
        lea ecx, dword ptr [esp + 0x1c]
        push ebp
        lea edx, dword ptr [esi + 0x10]
        push ecx
        mov ecx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        push ecx
        call dword ptr [locator_find_or_default_42d480]
        add esp, 0x14
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_41b237
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_41b237
    L_41a37c:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_41a3c2
        cmp edi, ebp
        jz L_41b237
        cmp eax, 0x1
        jc L_41b237
    L_41a3c2:
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41a3e4
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41a3e4:
        push 0x30
        lea eax, dword ptr [esp + 0x54]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x5c]
        push ecx
        push edx
        mov dword ptr [esp + 0x64], 0x5
        mov dword ptr [esp + 0x8c], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x14
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        jz L_41a42c
        or eax, 0x100000
        jmp L_41a431
    L_41a42c:
        and eax, 0xffefffff
    L_41a431:
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x8000000
        mov ecx, dword ptr [eax + 0xcc]
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41b237
    L_41a459:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esp + 0xa8]
        mov eax, dword ptr [esi + 0x26c]
        push edx
        push edi
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_41b237
    L_41a499:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_41a4da
        cmp eax, 0x3
        ja L_41a4da
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_41a4da:
        xor ebp, ebp
        cmp edi, ebp
        jz L_41b237
        push esi
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x6c], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x5c]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x64], 0x3
        mov dword ptr [esp + 0x74], ecx
        lea ecx, dword ptr [esp + 0x64]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x7c], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x84], eax
        mov dword ptr [esp + 0x94], 0x3f800000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x1c
        mov dword ptr [esi + 0xe8], ebp
        jmp L_41b237
    L_41a55b:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esp + 0xa8]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_41a5c0
        mov eax, dword ptr [esi + 0x2f0]
        push eax
        call dword ptr [input_dispatch_1c16_4084f0]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x4
        lea ecx, dword ptr [esi + 0x2f4]
        test eax, eax
        mov eax, dword ptr [esi + 0x2f0]
        push ecx
        push edx
        push eax
        jnz L_41a607
        call dword ptr [hit_message_1c14_408110]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        or al, 0x4
        jmp L_41b234
    L_41a5c0:
        sub edi, ebp
        jz L_41a5f2
        dec edi
        jnz L_41b237
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esi + 0x2f0]
        lea ecx, dword ptr [esi + 0x2f4]
        push ecx
        push edx
        push eax
        call dword ptr [hit_message_1c14_408110]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        or al, 0x4
        jmp L_41b234
    L_41a5f2:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esi + 0x2f0]
        lea ecx, dword ptr [esi + 0x2f4]
        push ecx
        push edx
        push eax
    L_41a607:
        call dword ptr [hit_message_1c15_408350]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        and al, 0xfb
        jmp L_41b234
    L_41a619:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        push edi
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_41b237
        mov eax, dword ptr [edi + 0x1c]
        add eax, -0xd
        cmp eax, 0x7d
        ja L_41a673
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_41b3d0]
        cmp ecx, 0
        je L_41a666
        cmp ecx, 1
        je L_41a673
        int 3  // Sprungtabelle 0x41b3c8 (2 Einträge), ecx vorher geprüft
    L_41a666:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41a673:
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x20]
        fsub dword ptr [eax + 0x20]
        fld dword ptr [edi + 0x24]
        fsub dword ptr [eax + 0x24]
        fld dword ptr [edi + 0x28]
        fsub dword ptr [eax + 0x28]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c3c8]
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x41
        fstp st
        jz L_41b237
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [esi + 0x26c]
        mov ebx, eax
        mov eax, dword ptr [edi + 0x1c]
        fld dword ptr [ecx + 0x8c]
        lea edx, dword ptr [eax + eax*4]
        shl edx, 0x3
        sub edx, eax
        mov eax, dword ptr [ebx + 0xa0]
        fsub dword ptr [eax + edx*4 + 0x4c]
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_41b237
        test dword ptr [edi + 0x18], 0x20000
        jz L_41a751
        mov ecx, dword ptr [ecx + 0x14]
        fld dword ptr [esp + 0x10]
        push ecx
        call dword ptr [__ftol]
        mov edx, dword ptr [edi + 0xcc]
        push eax
        push 0x231
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0x1c]
        mov ecx, dword ptr [esi + 0x26c]
        push 0x19
        fld dword ptr [ecx + 0x8c]
        lea edx, dword ptr [eax + eax*4]
        shl edx, 0x3
        sub edx, eax
        mov eax, dword ptr [ebx + 0xa0]
        fsub dword ptr [eax + edx*4 + 0x4c]
        fstp dword ptr [ecx + 0x8c]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [send_235_field_cc_4f0c50]
        add esp, 0x18
        jmp L_41a773
    L_41a751:
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edi + 0xcc]
        push edx
        push -0x1
        push 0x277
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_41b237
    L_41a773:
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x40], 0x0
        add ecx, 0x20
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        push 0x180888
        mov edx, dword ptr [ecx]
        mov ebx, 0x3f800000
        mov dword ptr [esp + 0x38], edx
        push ebp
        mov eax, dword ptr [ecx + 0x4]
        push ebx
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esi + 0x300]
        mov ecx, dword ptr [ecx + 0x8]
        push 0x3e4ccccd
        mov dword ptr [esp + 0x4c], ecx
        lea edx, dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x4c]
        fadd dword ptr ds:[0x55c358]
        push 0x3e4ccccd
        push edx
        push eax
        mov dword ptr [esp + 0x68], 0x3f800000
        fstp dword ptr [esp + 0x58]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebp
        jz L_41a80a
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x41b480
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_41a80a:
        mov edx, dword ptr [edi + 0x28]
        mov eax, dword ptr [edi + 0x20]
        mov ecx, dword ptr [edi + 0x24]
        mov dword ptr [esp + 0x3c], edx
        fld dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c358]
        push 0x180888
        push ebp
        mov dword ptr [esp + 0x3c], eax
        push ebx
        mov dword ptr [esp + 0x44], ecx
        mov ecx, dword ptr [esi + 0x300]
        fstp dword ptr [esp + 0x48]
        push 0x3e4ccccd
        lea eax, dword ptr [esp + 0x44]
        push 0x3e4ccccd
        push eax
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebp
        jz L_41a86e
        mov edx, dword ptr [edi + 0x10]
        push edx
        push 0x41b480
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_41a86e:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        push eax
        push 0x19c
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_41b237
    L_41a88a:
        push esi
        push 0x41b4e0
        push 0x12b
        mov dword ptr ds:[0x5b1bd8], 0x0
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0x20
        push ecx
        push 0x199
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x18
        jmp L_41b237
    L_41a8c6:
        mov eax, dword ptr [esi + 0x28]
        mov edx, dword ptr [esp + 0xa4]
        mov ecx, eax
        xor ebp, ebp
        shr ecx, 0xb
        and ecx, 0x1
        cmp edx, ebp
        jz L_41a8e8
        test ah, 0x8
        jnz L_41a8f1
        or ah, 0x8
        jmp L_41a8f4
    L_41a8e8:
        cmp edi, ebp
        jz L_41a8f1
        or ah, 0x8
        jmp L_41a8f4
    L_41a8f1:
        and ah, 0xf7
    L_41a8f4:
        test ah, 0x8
        mov dword ptr [esi + 0x28], eax
        jz L_41a9b5
        cmp ecx, ebp
        jnz L_41a9b5
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x40], 0x0
        add edx, 0x20
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        push 0x180888
        mov eax, dword ptr [edx]
        push ebp
        mov dword ptr [esp + 0x3c], eax
        push 0x3f800000
        mov ecx, dword ptr [edx + 0x4]
        push 0x3e4ccccd
        mov dword ptr [esp + 0x48], ecx
        mov ecx, dword ptr [esi + 0x300]
        mov edx, dword ptr [edx + 0x8]
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x4c], edx
        push 0x3e4ccccd
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c358]
        push eax
        push ecx
        mov dword ptr [esp + 0x68], 0x3f800000
        fstp dword ptr [esp + 0x58]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        cmp eax, ebp
        jz L_41a99e
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [edx + 0x10]
        push ecx
        push 0x41b480
        push eax
        call dword ptr [fields58_5c_set_538ee0]
        add esp, 0xc
    L_41a99e:
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x20
        push edx
        push 0x19a
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_41a9b5:
        push esi
        call dword ptr [proximity_notify_41b650]
        add esp, 0x4
        jmp L_41b237
    L_41a9c3:
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x20
        mov ecx, eax
        mov eax, dword ptr [esp + 0xa0]
        mov edx, eax
        mov esi, dword ptr [ecx]
        mov dword ptr [edx], esi
        mov esi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], esi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41aa03:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41aa11:
        mov eax, dword ptr [esi + 0x2fc]
        xor ebp, ebp
        cmp edi, ebp
        jz L_41a0c0
        cmp eax, ebp
        jnz L_41b237
        lea edx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x34], ebp
        push edx
        push ebp
        push ebp
        push ebp
        push ebp
        mov dword ptr [esp + 0x4c], 0xbf800000
        push 0x3f800000
    L_41aa43:
        mov eax, dword ptr [esi + 0x270]
        push 0x3f19999a
        push 0x6f7
        push eax
        push 0x6
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x2fc], eax
        jmp L_41b237
    L_41aa69:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x8
        cmp ecx, 0x5
        jnz L_41b237
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_41aad4
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_41aad4:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        mov dword ptr [esi + 0xe8], 0x0
        jmp L_41b237
    L_41aaec:
        cmp eax, 0x27e
        ja L_41b122
        jz L_41b0cd
        add eax, 0xfffffd94
        cmp eax, 0xf
        ja L_41b237
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_41b468]
        cmp ecx, 0
        je L_41ab94
        cmp ecx, 1
        je L_41ac5c
        cmp ecx, 2
        je L_41af7d
        cmp ecx, 3
        je L_41ad2c
        cmp ecx, 4
        je L_41ab1a
        cmp ecx, 5
        je L_41b237
        int 3  // Sprungtabelle 0x41b450 (6 Einträge), ecx vorher geprüft
    L_41ab1a:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x8
        cmp eax, ebp
        jz L_41ab66
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41ab66:
        push 0x30
        lea eax, dword ptr [esp + 0x54]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x5c]
        push ecx
        push edx
        mov dword ptr [esp + 0x64], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_41b237
    L_41ab94:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        mov eax, dword ptr [esi + 0x26c]
        cmp dword ptr [eax + 0x10], edi
        jz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_41b237
        push esi
        call dword ptr [clear_fields_424f10]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41ac00
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41ac00:
        push 0x30
        lea edx, dword ptr [esp + 0x54]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x5c]
        push eax
        push ecx
        mov dword ptr [esp + 0x64], 0x6
        mov dword ptr [esp + 0x68], edi
        mov dword ptr [esp + 0x8c], 0x40a00000
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x164], ebp
        mov dword ptr [esi + 0x16c], 0xbf800000
        mov dword ptr [esi + 0x48], ebp
        mov dword ptr [esi + 0xe8], ebp
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_41ad07
    L_41ac5c:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_41acae
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41acae:
        push 0x30
        lea eax, dword ptr [esp + 0x54]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xb0]
        add esp, 0xc
        cmp eax, ebp
        mov dword ptr [esp + 0x50], 0xb
        jz L_41acef
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x5c], 0x1
        mov dword ptr [esp + 0x60], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x64], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x68], eax
        jmp L_41acf3
    L_41acef:
        mov dword ptr [esp + 0x5c], ebp
    L_41acf3:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x50]
        push ecx
        push edx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
    L_41ad07:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_41b237
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_41b237
    L_41ad2c:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        cmp eax, 0xf
        jz L_41b237
        cmp edi, 0xd0
        jc L_41adcc
        cmp edi, 0xd1
        ja L_41adcc
        call dword ptr [global_5b7b3c_get]
        lea edx, dword ptr [edi + edi*4]
        shl edx, 0x3
        sub edx, edi
        fld dword ptr [eax + edx*4 + 0x44]
        mov eax, dword ptr [esi + 0x25c]
        fmul dword ptr ds:[0x55c370]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [esi + 0x26c]
        fstp st
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_41adb6
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [ecx + 0x84], edx
    L_41adb6:
        push esi
        call dword ptr [clear_flag800_42c810]
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41adcc:
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        mov eax, dword ptr [esi + 0x26c]
        push edi
        push eax
        call dword ptr [list_find_msg_23d_423d50]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x8
        cmp ebx, ebp
        jz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        mov ebx, dword ptr [ebx + 0x1c]
        add esp, 0x4
        sub ebx, 0xc3
        jz L_41aec2
        dec ebx
        jnz L_41b237
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41ae33
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41ae33:
        push 0x30
        lea edx, dword ptr [esp + 0x54]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [esp + 0x5c], 0x9
        mov dword ptr [esp + 0x60], edi
        mov dword ptr [esp + 0x64], ebp
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x6c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x70], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x74], eax
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [eax + 0x20]
        mov edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x78], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x7c], edx
        lea edx, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push eax
        mov dword ptr [esp + 0x88], ecx
        mov dword ptr [esp + 0x8c], 0x40000000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_41b237
    L_41aec2:
        push esi
        call dword ptr [reset_state_424f30]
        mov ebx, dword ptr [esp + 0xa8]
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebp
        jz L_41b237
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_41b237
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_41b237
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_41af24
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41af24:
        push 0x30
        lea edx, dword ptr [esp + 0x54]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x5c]
        push eax
        push ecx
        mov dword ptr [esp + 0x64], 0x9
        mov dword ptr [esp + 0x68], edi
        mov dword ptr [esp + 0x6c], ebx
        mov dword ptr [esp + 0x8c], 0x41700000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_41b237
    L_41af7d:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41b237
        cmp eax, 0x9
        jz L_41b237
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41b237
        mov ebx, dword ptr [esp + 0xa4]
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_41afc4
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_41b237
    L_41afc4:
        cmp dword ptr [esi + 0x3c], 0xf
        jnz L_41afe4
        fild dword ptr [esp + 0xa0]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    L_41afe4:
        test byte ptr [esi + 0x28], 0x10
        jnz L_41b237
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jle L_41b237
        mov edx, dword ptr [esp + 0x94]
        push ebp
        push 0x1
        push 0x21e
        push edx
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x18
        cmp eax, ebp
        jz L_41b038
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41b038:
        push 0x30
        lea ecx, dword ptr [esp + 0x54]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x5c]
        fild dword ptr [esp + 0xac]
        mov dword ptr [esp + 0x5c], 0x11
        mov edx, dword ptr [eax + 0x10]
        push ecx
        push eax
        fst dword ptr [esp + 0x24]
        fstp dword ptr [esp + 0x8c]
        mov dword ptr [esp + 0x68], edx
        mov dword ptr [esp + 0x6c], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [esp + 0x24]
        mov eax, 0xf
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x70], edx
        mov dword ptr [esi + 0x74], ebp
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push 0x200
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_41b237
    L_41b0cd:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_41b0ef
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_41b0ef:
        mov ecx, dword ptr [esp + 0xa4]
        xor ebp, ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [esi + 0x7c], 0x1
        jmp L_41b237
    L_41b122:
        cmp eax, 0xc15
        ja L_41b21c
        jz L_41b17b
        cmp eax, 0x27f
        jz L_41b166
        cmp eax, 0x41a
        jnz L_41b237
        mov eax, dword ptr [esp + 0xa4]
        test eax, eax
        jz L_41b237
        mov edx, dword ptr [esi + 0x270]
        push edx
        push eax
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_41b237
    L_41b166:
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        jmp L_41b237
    L_41b17b:
        lea eax, dword ptr [esp + 0x34]
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [edi + 0x50]
        push ecx
        push edx
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x38], 0xbf800000
        mov dword ptr [esp + 0x3c], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        test ah, 0x2
        jnz L_41b1ca
        fld dword ptr [edi + 0x4c]
        fsub dword ptr ds:[0x55c354]
        lea eax, dword ptr [edi + 0x44]
        push eax
        push esi
        fstp dword ptr [edi + 0x4c]
        call dword ptr [raise_to_ground_42aca0]
        add esp, 0x8
    L_41b1ca:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x34]
        add edi, 0x44
        push ecx
        mov eax, dword ptr [edx + 0xc8]
        push edi
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0x44]
        mov edx, dword ptr [ecx + 0xc4]
        add edx, 0x54
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x48]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x4c]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push esi
        call dword ptr [yaw_sincos_set_420980]
        add esp, 0x18
        jmp L_41b237
    L_41b21c:
        sub eax, 0xc17
        jz L_41b22e
        dec eax
        jnz L_41b237
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfd
        jmp L_41b234
    L_41b22e:
        mov eax, dword ptr [esi + 0x2c]
        or ah, 0x2
    L_41b234:
        mov dword ptr [esi + 0x2c], eax
    L_41b237:
        mov eax, dword ptr [esp + 0x9c]
        mov ecx, dword ptr [esp + 0xa0]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xb0]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0xa4]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0xa4]
        push edx
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x80
        ret
    }
}
RE_HOOK(0x418ed0, entry_cd_message_418ed0, "81 ec 80 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xcc (eingetragen in text_49.cpp, k_entries_499db0_a), nur als Direktwert
// erreichbar. Ruft u. a. id_class_41fae0, sprite_effects_init_408520, sub_402450, effects_sprites_init_407910; Texte
// "sprites/effects/thrusters2.p", "manims"; 9 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x41b920
__declspec(naked) int __cdecl entry_cc_message_41b920(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x90
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xa8]
        push edi
        mov edi, dword ptr [esp + 0xb0]
        cmp eax, 0x246
        ja L_41d0e9
        cmp eax, 0x246
        jz L_41d090
        cmp eax, 0x219
        ja L_41caa3
        jz L_41c526
        cmp eax, 0x118
        ja L_41c21e
        jz L_41c20d
        dec eax
        cmp eax, 0x34
        ja L_41e200
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_41e264]
        cmp edx, 0
        je L_41b993
        cmp edx, 1
        je L_41bda5
        cmp edx, 2
        je L_41beea
        cmp edx, 3
        je L_41c130
        cmp edx, 4
        je L_41c1e7
        cmp edx, 5
        je L_41c09c
        cmp edx, 6
        je L_41e200
        int 3  // Sprungtabelle 0x41e248 (7 Einträge), edx vorher geprüft
    L_41b993:
        mov ebx, dword ptr [esp + 0xb4]
        xor ebp, ebp
        mov dword ptr [esi + 0x26c], edi
        mov dword ptr [esi + 0x300], ebp
        mov eax, dword ptr [ebx]
        push eax
        call dword ptr [id_class_41fae0]
        add esp, 0x4
        cmp eax, 0x1
        mov dword ptr [esp + 0x34], 0x42200000
        jz L_41b9c8
        mov dword ptr [esp + 0x34], 0x42020000
    L_41b9c8:
        mov ecx, dword ptr [esp + 0xa4]
        lea edx, dword ptr [esp + 0x24]
        lea eax, dword ptr [esi + 0x2c8]
        push edx
        push eax
        mov dword ptr [esp + 0x34], 0x1
        mov dword ptr [esp + 0x38], 0xfffff0d9
        mov dword ptr [esp + 0x40], 0x40a00000
        mov dword ptr [esp + 0x30], 0x5
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [sprite_effects_init_408520]
        add esp, 0x8
        mov dword ptr [esi + 0x27c], ebp
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0x280]
        push 0x1
        push edx
        mov edi, dword ptr [ecx + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea eax, dword ptr [esi + 0x28c]
        mov dword ptr [esi + 0x288], ebp
        push eax
        mov dword ptr [esi + 0x284], ebp
        call dword ptr [effects_sprites_init_407910]
        mov dword ptr [esi + 0x2c4], ebp
        lea edi, dword ptr [esi + 0x1b0]
        mov dword ptr [esi + 0x278], ebp
        mov dword ptr [esi + 0x308], 0xffffffff
        mov dword ptr [edi], ebp
        mov eax, dword ptr [ebx]
        add esp, 0x14
        lea ecx, dword ptr [eax - 0x68]
        cmp ecx, 0x5
        ja L_41bbb1
        cmp ecx, 0
        je L_41ba7d
        cmp ecx, 1
        je L_41ba7d
        cmp ecx, 2
        je L_41baec
        cmp ecx, 3
        je L_41baec
        cmp ecx, 4
        je L_41bb5b
        cmp ecx, 5
        je L_41bb5b
        int 3  // Sprungtabelle 0x41e29c (6 Einträge), ecx vorher geprüft
    L_41ba7d:
        push 0x561120
        push 0x5b188c
        push eax
        call dword ptr [pow_path_by_unit_type_49b850]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov dword ptr [esp + 0x10], eax
        lea eax, dword ptr [esi + 0x34]
        mov edx, dword ptr [ecx + 0xa4]
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x3
        push edi
        mov ebx, 0x5
        call dword ptr [pow_slots_alloc_458780]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea eax, dword ptr [esp + 0x20]
        mov edx, dword ptr [ecx + 0xa4]
        push edx
        push eax
        call dword ptr [sub_402450]
        mov ecx, dword ptr [esp + 0x18]
        push eax
        push 0x561318
        push ecx
        jmp L_41bbe7
    L_41baec:
        push 0x561120
        push 0x5b188c
        push eax
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov dword ptr [esp + 0x10], eax
        lea ecx, dword ptr [esi + 0x34]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x3
        push edi
        mov ebx, 0x1
        call dword ptr [pow_slots_alloc_458780]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x18
        lea ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0xa4]
        push eax
        push ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr [esp + 0x18]
        push eax
        push 0x5611e0
        push edx
        jmp L_41bbe7
    L_41bb5b:
        mov ebx, dword ptr [ebx]
        call dword ptr [global_5b7b3c_get]
        lea ecx, dword ptr [ebx + ebx*4]
        push 0x561120
        shl ecx, 0x3
        sub ecx, ebx
        test byte ptr [eax + ecx*4 + 0x94], 0x2
        jz L_41bb80
        push 0x56111c
        jmp L_41bb85
    L_41bb80:
        push 0x561118
    L_41bb85:
        push ebx
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov edi, eax
        lea ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0xa4]
        xor ebx, ebx
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5612f8
        jmp L_41bbe6
    L_41bbb1:
        push 0x561120
        push 0x561118
        push 0x6c
        call dword ptr [pow_path_by_unit_type_49b850]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0xc
        mov edi, eax
        lea ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [edx + 0xa4]
        xor ebx, ebx
        push eax
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5611c0
    L_41bbe6:
        push edi
    L_41bbe7:
        call dword ptr [file_load_dispatch_545ca0]
        mov edx, dword ptr [esp + 0xc8]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        add edx, 0x8
        add esp, 0x14
        rep stosd
        mov eax, dword ptr [edx]
        push ebx
        mov dword ptr [esp + 0x28], eax
        lea eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [edx + 0x4]
        push ebp
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [edx + 0x8]
        push eax
        mov dword ptr [esp + 0x38], edx
        push ebp
        fld dword ptr [esp + 0x3c]
        fadd dword ptr ds:[0x55c3b4]
        push ebp
        push ecx
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x0
        fstp dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x58], 0x3f4ccccd
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_arg7_540120]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x20
        cmp eax, ebp
        jz L_41bc93
        mov dword ptr [eax + 0x8], edi
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x30
        push eax
        push edx
        call dword ptr [list_push_back]
        add esp, 0x8
    L_41bc93:
        mov ebx, dword ptr [esp + 0xa4]
        push ebp
        push ebp
        push 0x216
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esi + 0x270], eax
        jz L_41bcbb
        or dword ptr [eax + 0xc], 0x8000000
    L_41bcbb:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esi + 0x26c]
        push eax
        push ecx
        push esi
        call dword ptr [unit_ai_init_4299a0]
        mov edx, dword ptr [esp + 0xc0]
        add esp, 0xc
        mov eax, dword ptr [edx]
        cmp eax, 0x6a
        jc L_41bcf9
        cmp eax, 0x6d
        ja L_41bcf9
        push ebp
        push 0xb9
        push 0x23c
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41bcf9:
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0xbf800000
        mov ecx, dword ptr [eax]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_41bd36
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [esp + 0x10], 0x3f666666
        mov eax, 0x8
        jmp L_41bd78
    L_41bd36:
        mov edx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [edx]
        push eax
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        test eax, eax
        jz L_41bd63
        mov dword ptr [esp + 0x20], 0x3f4ccccd
        mov dword ptr [esp + 0x10], 0x3f733333
        mov eax, 0x7
        jmp L_41bd78
    L_41bd63:
        mov dword ptr [esp + 0x20], 0x3f19999a
        mov dword ptr [esp + 0x10], 0x3f800000
        mov eax, 0x6
    L_41bd78:
        mov edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x14]
        push ecx
        mov ecx, dword ptr [esp + 0x24]
        push ebp
        push ebp
        push ebp
        push ebp
        push edx
        push ecx
        push 0x6f7
        push edi
        push eax
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x304], eax
        jmp L_41e200
    L_41bda5:
        xor ebp, ebp
        push ebp
        push ebp
        push 0x256
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x1f8]
        add esp, 0x10
        cmp eax, ebp
        jz L_41bdd0
        push eax
        call dword ptr [heap_free]
        add esp, 0x4
        mov dword ptr [esi + 0x1f8], ebp
    L_41bdd0:
        mov eax, dword ptr [esi + 0x304]
        cmp eax, ebp
        jz L_41bde3
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
    L_41bde3:
        mov eax, dword ptr [esi + 0xd8]
        cmp eax, -0x1
        jz L_41be01
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0xd8], 0xffffffff
    L_41be01:
        lea edx, dword ptr [esi + 0x2c8]
        push edx
        call dword ptr [obj_release_nodes_408730]
        lea eax, dword ptr [esi + 0x1b0]
        push 0x3
        push eax
        call dword ptr [free_array_4588f0]
        lea ecx, dword ptr [esi + 0x28c]
        push ecx
        call dword ptr [obj_reset_407a80]
        mov eax, dword ptr [esi + 0x27c]
        add esp, 0x10
        cmp eax, ebp
        jz L_41be43
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x27c], ebp
    L_41be43:
        mov eax, dword ptr [esi + 0x1ac]
        cmp eax, ebp
        jz L_41be5c
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1ac], ebp
    L_41be5c:
        mov edx, dword ptr [esi + 0xac]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push eax
        call dword ptr [free_block_and_field4_5407f0]
        mov ecx, dword ptr [esi + 0xb0]
        mov edx, dword ptr [esi + 0x270]
        push ecx
        push edx
        call dword ptr [free_block_and_field4_5407f0]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x10
        cmp eax, ebp
        jz L_41be9e
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_41be9e:
        call dword ptr [send_122_49ab00]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x26c]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        cmp eax, ebp
        jz L_41e200
    L_41bebf:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebx
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0x30
        push ecx
        call dword ptr [list_first]
        add esp, 0x10
        cmp eax, ebp
        jnz L_41bebf
        jmp L_41e200
    L_41beea:
        mov eax, dword ptr [edi + 0x10]
        dec eax
        jz L_41bf88
        sub eax, 0x2
        jz L_41bf32
        sub eax, 0x2
        jnz L_41e200
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        push edi
        push edx
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        add esi, 0x2c8
        push ecx
        push eax
        push esi
        call dword ptr [draw_anchor_quads_4087c0]
        add esp, 0x14
        jmp L_41e200
    L_41bf32:
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x14]
        push 0x0
        push edx
        fld dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [eax + 0x28]
        fadd dword ptr ds:[0x55c3b0]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esi + 0xe0]
        call dword ptr [__ftol]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        mov eax, dword ptr [edi + 0x8]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        call dword ptr [screen_quad_draw_427540]
        add esp, 0x10
        jmp L_41e200
    L_41bf88:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_41c010
        mov edx, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x14]
        push 0x5611b8
        push ecx
        push edx
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_41bfd3
        lea eax, dword ptr [esi + 0x280]
        lea ecx, dword ptr [esp + 0x14]
        push eax
        push ecx
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
    L_41bfd3:
        mov eax, dword ptr [esi + 0x270]
        lea edx, dword ptr [esp + 0x14]
        push 0x5611b4
        push edx
        push eax
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_41e200
        lea ecx, dword ptr [esi + 0x280]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
        jmp L_41e200
    L_41c010:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_41e200
        mov eax, dword ptr [esi + 0x270]
        lea edx, dword ptr [esp + 0x14]
        push 0x5611b8
        push edx
        push eax
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_41c05f
        lea ecx, dword ptr [esi + 0x280]
        lea edx, dword ptr [esp + 0x14]
        push ecx
        push edx
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
    L_41c05f:
        mov ecx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x14]
        push 0x5611b4
        push eax
        push ecx
        call dword ptr [locator_pos_get_427130]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_41e200
        lea edx, dword ptr [esi + 0x280]
        lea eax, dword ptr [esp + 0x14]
        push edx
        push eax
        push esi
        push edi
        call dword ptr [anim_quad_draw_427180]
        add esp, 0x10
        jmp L_41e200
    L_41c09c:
        mov eax, dword ptr [edi + 0x8]
        dec eax
        jz L_41c0d8
        dec eax
        jnz L_41e200
        fld dword ptr [esi + 0x21c]
        fmul dword ptr [edi + 0x18]
        mov eax, dword ptr [esp + 0xb4]
        fstp dword ptr [eax + 0x4]
        fld dword ptr [esi + 0x220]
        fmul dword ptr [edi + 0x18]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c0d8:
        fld dword ptr [edi + 0x18]
        fmul dword ptr ds:[0x55c3ac]
        mov eax, dword ptr [esp + 0xb4]
        fld st
        fmul dword ptr [esi + 0x90]
        fstp dword ptr [eax + 0x4]
        fld st
        fmul dword ptr [esi + 0x94]
        fstp dword ptr [eax + 0x8]
        fmul dword ptr [esi + 0x98]
        fstp dword ptr [eax + 0xc]
        mov ecx, dword ptr [esi + 0x88]
        push ecx
        call dword ptr [flags10_set20_4a0720]
        add esp, 0x4
        mov dword ptr [esi + 0x88], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c130:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41c1d7
        cmp eax, 0x9
        jz L_41c1d7
        mov edx, dword ptr [esp + 0xb4]
        xor ebp, ebp
        push ebp
        push ebp
        mov eax, dword ptr [edx + 0x8]
        push 0x118
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov edi, eax
        mov eax, dword ptr [edx + 0x14]
        push ebp
        push eax
        push 0x123
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov cl, byte ptr [esi + 0x28]
        add esp, 0x10
        test cl, 0x10
        jz L_41c19c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c19c:
        cmp edi, ebp
        jz L_41d1b6
        cmp eax, ebp
        jz L_41d1b6
        mov ecx, dword ptr [eax + 0x18]
        mov eax, dword ptr [edi + 0x14]
        test ecx, eax
        jz L_41d1b6
        mov edx, dword ptr [esi + 0x26c]
        fld dword ptr [edi + 0x9c]
        fcomp dword ptr [edx + 0x9c]
        fnstsw ax
        test ah, 0x41
        jz L_41d1b6
    L_41c1d7:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c1e7:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41c1d7
        cmp eax, 0x9
        jz L_41c1d7
    L_41c1f4:
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xff
        shr eax, 0x4
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c20d:
        mov eax, dword ptr [esi + 0x26c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c21e:
        add eax, 0xfffffded
        cmp eax, 0x5
        ja L_41e200
        cmp eax, 0
        je L_41c233
        cmp eax, 1
        je L_41c464
        cmp eax, 2
        je L_41c478
        cmp eax, 3
        je L_41c4ee
        cmp eax, 4
        je L_41e200
        cmp eax, 5
        je L_41c502
        int 3  // Sprungtabelle 0x41e2b4 (6 Einträge), eax vorher geprüft
    L_41c233:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x9
        jz L_41c437
        cmp eax, 0x8
        jz L_41c437
        mov eax, dword ptr [esi + 0x7c]
        xor ebp, ebp
        cmp eax, ebp
        push esi
        push ecx
        jnz L_41c263
        mov eax, dword ptr [esp + 0xbc]
        push eax
        push edi
        call dword ptr [unit_command_update_424f70]
        jmp L_41c271
    L_41c263:
        mov ecx, dword ptr [esp + 0xbc]
        push ecx
        push edi
        call dword ptr [unit_order_step_41fce0]
    L_41c271:
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esi + 0x270]
        add esp, 0x10
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push edx
        push ecx
        lea edx, dword ptr [esi + 0x2c8]
        push eax
        push edx
        call dword ptr [state1_forward_409500_408620]
        mov eax, dword ptr [esi + 0x1bc]
        mov edi, 0x1
        add esp, 0x10
        cmp eax, edi
        mov eax, dword ptr [esi + 0x2c4]
        jnz L_41c368
        cmp eax, ebp
        jnz L_41c2e8
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0xc]
        lea edx, dword ptr [esp + 0x18]
        lea eax, dword ptr [esi + 0x28c]
        push edx
        push eax
        mov dword ptr [esp + 0x20], ecx
        call dword ptr [obj_init_table_407f40]
        add esp, 0xc
        mov dword ptr [esi + 0x2c4], edi
    L_41c2e8:
        mov eax, dword ptr [esi + 0x270]
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x54]
        push ecx
        push edx
        push -0x1
        push ebp
        push 0xc
        push eax
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_41c33d
        mov ecx, dword ptr [esp + 0x84]
        mov edx, dword ptr [esp + 0x88]
        mov eax, dword ptr [esp + 0x8c]
        mov dword ptr [esi + 0x2a0], ecx
        mov dword ptr [esi + 0x2a4], edx
        lea edx, dword ptr [esi + 0x28c]
        mov dword ptr [esi + 0x2a8], eax
        push edx
        jmp L_41c3fc
    L_41c33d:
        mov ecx, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2a0]
        add ecx, 0x20
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        lea edx, dword ptr [esi + 0x28c]
        push edx
        jmp L_41c3fc
    L_41c368:
        cmp eax, edi
        jnz L_41c404
        lea edi, dword ptr [esi + 0x28c]
        push edi
        call dword ptr [obj_clear_list_407fe0]
        push edi
        call dword ptr [field0_zero_408010]
        add esp, 0x8
        test al, 0x1
        jz L_41c391
        mov dword ptr [esi + 0x2c4], ebp
        jmp L_41c404
    L_41c391:
        mov edx, dword ptr [esi + 0x270]
        lea eax, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x54]
        push eax
        push ecx
        push -0x1
        push ebp
        push 0xc
        push edx
        call dword ptr [fn_541430]
        add esp, 0x18
        test eax, eax
        jz L_41c3dc
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x88]
        mov edx, dword ptr [esp + 0x8c]
        mov dword ptr [esi + 0x2a0], eax
        mov dword ptr [esi + 0x2a4], ecx
        mov dword ptr [esi + 0x2a8], edx
        jmp L_41c3fb
    L_41c3dc:
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esi + 0x2a0]
        add eax, 0x20
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
    L_41c3fb:
        push edi
    L_41c3fc:
        call dword ptr [effect_slots20_update_407ad0]
        add esp, 0x4
    L_41c404:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        test eax, eax
        jnz L_41c430
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_class_41fae0]
        push eax
        lea eax, dword ptr [esi + 0x1a4]
        push eax
        call dword ptr [ramp_clamp_42b290]
        add esp, 0xc
    L_41c430:
        mov ecx, dword ptr [esp + 0xa4]
    L_41c437:
        cmp dword ptr [esi + 0x3c], 0x9
        jnz L_41c44e
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push ecx
        call dword ptr [timer_wrap_420920]
        add esp, 0xc
    L_41c44e:
        mov eax, dword ptr [esi + 0x1b0]
        push 0x3
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
        jmp L_41e200
    L_41c464:
        push esi
        call dword ptr [follow_target_4296c0]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c478:
        lea ecx, dword ptr [esi + 0x28c]
        push ecx
        call dword ptr [always_true]
        mov eax, dword ptr [esi + 0x3c]
        add esp, 0x4
        cmp eax, 0x9
        jz L_41c4d9
        mov edi, dword ptr [esp + 0xa4]
        xor ebp, ebp
        push ebp
        push ebp
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        push esi
        push eax
        push edi
        mov dword ptr [esi + 0x270], eax
        call dword ptr [unit_anim_state_update_4213a0]
        push esi
        call dword ptr [field3c_in_10_12]
        add esp, 0x20
        test eax, eax
        jnz L_41c4d9
        mov eax, dword ptr [esi + 0x27c]
        cmp eax, ebp
        jz L_41c4d9
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x27c], ebp
    L_41c4d9:
        mov edx, dword ptr [esi + 0x270]
        push edx
        push esi
        call dword ptr [ramp_timer_update_42a420]
        add esp, 0x8
        jmp L_41e200
    L_41c4ee:
        push esi
        call dword ptr [list_pick_first_41b830]
        add esp, 0x4
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41c502:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov edx, dword ptr [ecx]
        mov dword ptr [edi], edx
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edi + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edi + 0x8], ecx
        jmp L_41e200
    L_41c526:
        mov edi, 0x1
        xor ebp, ebp
        mov dword ptr [esi + 0x6c], edi
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        mov dword ptr [esp + 0x10], ebp
        jz L_41c545
        cmp eax, 0x7
        jnz L_41c6f6
    L_41c545:
        mov ebx, dword ptr [esp + 0xb4]
        cmp ebx, ebp
        jz L_41c6fd
        cmp dword ptr [ebx + 0x8], edi
        jnz L_41c578
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [ebx + 0xc]
        push ebp
        push edx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x414
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41c578:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f9f0]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        test eax, eax
        jnz L_41c5ad
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_41c6fd
        jmp L_41c5c4
    L_41c5ad:
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_41c6fd
    L_41c5c4:
        mov ecx, dword ptr [ecx + 0xc8]
        push ebp
        push ebp
        push 0x17
        push ecx
        mov dword ptr [esp + 0x20], edi
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x26c]
        add esp, 0x10
        mov eax, dword ptr [edx + 0x10]
        push ebp
        push eax
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2c8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_41c64d
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_41c64d:
        mov eax, dword ptr [esi + 0x304]
        cmp eax, ebp
        jz L_41c666
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x304], ebp
    L_41c666:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov edi, dword ptr [esp + 0xa8]
        push ebp
        push ebp
        push 0x256
        push edi
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [esi + 0x274]
        or ecx, 0x40
        mov eax, 0x8
        mov dword ptr [esi + 0x274], ecx
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_class_41fae0]
        add esp, 0x18
        cmp eax, 0x3
        jz L_41c6e0
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [esi + 0x270]
        push esi
        push edx
        push edi
        call dword ptr [unit_anim_state_update_4213a0]
        add esp, 0xc
    L_41c6e0:
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        mov edi, 0x1
        jmp L_41c6fd
    L_41c6f6:
        mov ebx, dword ptr [esp + 0xb4]
    L_41c6fd:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_41e200
        cmp eax, 0x7
        jz L_41e200
        cmp eax, 0xd
        jz L_41e200
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        cmp ebx, ebp
        jz L_41ca57
        cmp dword ptr [ebx + 0x8], edi
        jnz L_41c759
        mov ecx, dword ptr [esi + 0x26c]
        add ebx, 0xc
        push ebp
        push ebx
        mov edx, dword ptr [ecx + 0xcc]
        push 0x414
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41c759:
        cmp dword ptr [esi + 0x4c], ebp
        jz L_41c76a
        mov eax, dword ptr [esi + 0x38]
        mov dword ptr [esi + 0x40], eax
        mov ecx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x44], ecx
    L_41c76a:
        cmp dword ptr [esi + 0x38], edi
        jnz L_41c774
        cmp dword ptr [esi + 0x3c], edi
        jz L_41c777
    L_41c774:
        mov dword ptr [esi + 0x48], ebp
    L_41c777:
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [esi + 0x4c], ebp
        lea edi, dword ptr [esi + 0x58]
        fld dword ptr [eax + 0xc]
        lea ebx, dword ptr [eax + 0xc]
        push edi
        fstp dword ptr [edi]
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x5c]
        mov dword ptr [esi + 0x60], ebp
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        fstp st
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x5c]
        fmul dword ptr [esi + 0x60]
        fld dword ptr [eax + 0x58]
        fmul dword ptr [esi + 0x5c]
        faddp st(1), st
        fld dword ptr [eax + 0x54]
        fmul dword ptr [edi]
        faddp st(1), st
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_41c7d6
        mov word ptr [esi + 0x54], 0x1
        jmp L_41c7da
    L_41c7d6:
        mov word ptr [esi + 0x54], bp
    L_41c7da:
        fld dword ptr [edi]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [edi]
        fld dword ptr [esi + 0x5c]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x5c]
        fld dword ptr [esi + 0x60]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esi + 0x60]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f9f0]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x4
        test eax, eax
        jnz L_41c827
        fld dword ptr [ecx + 0x80]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_41c844
        jmp L_41c83a
    L_41c827:
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_41c844
    L_41c83a:
        cmp dword ptr [esp + 0x10], ebp
        jz L_41c9bc
    L_41c844:
        mov eax, dword ptr [ecx + 0x10]
        push ebp
        push eax
        push 0x91a
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x10
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esi + 0x2c8]
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        push ebp
        push edx
        call dword ptr [lights_state_set_408650]
        mov eax, dword ptr [esi + 0x278]
        add esp, 0x30
        cmp eax, ebp
        jz L_41c8b0
        push eax
        call dword ptr [dispatch_a14_491910]
        add esp, 0x4
        mov dword ptr [esi + 0x278], ebp
    L_41c8b0:
        mov eax, dword ptr [esi + 0x304]
        cmp eax, ebp
        jz L_41c8c9
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x304], ebp
    L_41c8c9:
        push esi
        call dword ptr [field1b8_one_42a400]
        mov eax, dword ptr [esp + 0xa8]
        push ebp
        push ebp
        push 0x256
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xff7fffff
        mov dword ptr [eax + 0x18], edx
        mov ecx, dword ptr [esi + 0x274]
        or ecx, 0x40
        mov dword ptr [esi + 0x274], ecx
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_41c974
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_41c974
        mov edi, dword ptr [esp + 0xb4]
        mov eax, 0xd
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [edi + 0x14], 0xc2c80000
        mov eax, dword ptr [esi + 0x26c]
        push 0x1
        push ebx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x414
        push ecx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        add esp, 0x10
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        jmp L_41ca38
    L_41c974:
        mov eax, 0x8
        push ebp
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        mov edi, dword ptr [esp + 0xc4]
        add esp, 0x10
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        add esp, 0x4
        jmp L_41ca38
    L_41c9bc:
        mov edi, dword ptr [esp + 0xb4]
        mov eax, dword ptr [edi + 0x34]
        test ah, 0x8
        jnz L_41ca38
        test ah, 0x2
        jz L_41ca38
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41ca2c
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jnz L_41ca08
        fld dword ptr [edi]
        fcomp dword ptr ds:[0x55c3a4]
        fnstsw ax
        test ah, 0x1
        mov eax, 0x7
        jnz L_41ca0d
    L_41ca08:
        mov eax, 0x6
    L_41ca0d:
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41ca2c:
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0xc4], ebp
    L_41ca38:
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [esp + 0xa4]
        push esi
        push eax
        push ecx
        call dword ptr [unit_anim_state_update_4213a0]
        push edi
        push esi
        call dword ptr [low_health_notify_42c760]
        add esp, 0x14
    L_41ca57:
        mov eax, dword ptr [esi + 0x2c]
        mov edi, 0x100
        test eax, edi
        jnz L_41e200
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [first_entry_type_in_set_42cfa0]
        add esp, 0x4
        test eax, eax
        jz L_41e200
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_first_value_423c60]
        push esi
        mov dword ptr [esi + 0x24], eax
        call dword ptr [select_best_entry_42b8b0]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or eax, edi
        mov dword ptr [esi + 0x2c], eax
        jmp L_41e200
    L_41caa3:
        add eax, 0xfffffde6
        cmp eax, 0x2a
        ja L_41e200
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_41e2fc]
        cmp ecx, 0
        je L_41c1f4
        cmp ecx, 1
        je L_41cbf4
        cmp ecx, 2
        je L_41cc16
        cmp ecx, 3
        je L_41cdd1
        cmp ecx, 4
        je L_41d074
        cmp ecx, 5
        je L_41cac0
        cmp ecx, 6
        je L_41cacf
        cmp ecx, 7
        je L_41ce1b
        cmp ecx, 8
        je L_41ce81
        cmp ecx, 9
        je L_41cf2d
        cmp ecx, 10
        je L_41d03d
        cmp ecx, 11
        je L_41e200
        int 3  // Sprungtabelle 0x41e2cc (12 Einträge), ecx vorher geprüft
    L_41cac0:
        push edi
        push esi
        call dword ptr [send_113_416750]
        add esp, 0x8
        jmp L_41e200
    L_41cacf:
        mov eax, dword ptr [esi + 0x26c]
        mov ebx, dword ptr [esp + 0xb0]
        xor ebp, ebp
        mov edx, dword ptr [eax + 0x14]
        lea ecx, dword ptr [eax + 0xd0]
        mov dword ptr [esp + 0x58], edx
        mov dword ptr [esp + 0x54], ebx
        mov dword ptr [esp + 0x90], ebp
        mov dword ptr [esp + 0x78], eax
        mov dword ptr [esp + 0x74], ecx
        mov dword ptr [esp + 0x7c], 0x1
        mov dword ptr [esp + 0x80], ebp
        mov dword ptr [esp + 0x84], 0x3f800000
        mov dword ptr [esp + 0x88], ebp
        mov dword ptr [esp + 0x5c], ebp
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x68], ebp
        mov dword ptr [esp + 0x6c], ebp
        mov dword ptr [esp + 0x70], ebp
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x62
        jz L_41cb58
        cmp eax, 0x63
        jz L_41cb58
        cmp eax, 0x5c
        jz L_41cb58
        cmp eax, 0x5d
        jz L_41cb58
        cmp eax, 0x68
        jz L_41cb58
        cmp eax, 0x69
        jnz L_41cb79
    L_41cb58:
        cmp dword ptr [esi + 0x20], ebp
        jl L_41cb6a
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41cb6a:
        mov dword ptr [esp + 0x54], 0xc2
        mov dword ptr [esp + 0x90], ebx
    L_41cb79:
        lea edx, dword ptr [esp + 0x54]
        push ebp
        push edx
        push 0x113
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebp
        jz L_41cbe7
        mov eax, dword ptr [edi + 0x10]
        mov ecx, dword ptr [edi + 0x1c]
        push eax
        push ecx
        push esi
        call dword ptr [set_field20_if_neg_42dec0]
        add esp, 0xc
        test eax, eax
        jz L_41cbbb
        mov edx, dword ptr [edi + 0x10]
        push ebp
        push edx
        push esi
        call dword ptr [list_select_entry_423930]
        add esp, 0xc
    L_41cbbb:
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0xa4]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        push ebx
        push esi
        push edx
        call dword ptr [dispatch_23d_with_mode_42bdc0]
        mov eax, dword ptr [edi + 0x10]
        mov ecx, dword ptr [esi + 0x26c]
        push eax
        push ecx
        call dword ptr [dispatch_244_if_empty_42be70]
        add esp, 0x18
    L_41cbe7:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41cbf4:
        mov esi, dword ptr [esi + 0x3c]
        cmp esi, 0x8
        jz L_41c1d7
        cmp esi, 0x9
        jz L_41c1d7
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41cc16:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        mov edx, dword ptr [esi + 0x64]
        push esi
        and edx, 0x3
        cmp edx, edi
        jnz L_41cc43
        call dword ptr [move_value_42b260]
        add esp, 0x4
        jmp L_41e200
    L_41cc43:
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        mov eax, dword ptr [esi + 0x64]
        add esp, 0x4
        and eax, 0x3
        xor ebp, ebp
        cmp eax, 0x3
        ja L_41cce3
        cmp eax, 0
        je L_41cccf
        cmp eax, 1
        je L_41cce3
        cmp eax, 2
        je L_41ccb8
        cmp eax, 3
        je L_41cc85
        int 3  // Sprungtabelle 0x41e328 (4 Einträge), eax vorher geprüft
    L_41cc85:
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c3a0]
        fstp dword ptr [eax + 0x44]
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41cce3
    L_41ccb8:
        mov eax, dword ptr [esi + 0x26c]
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c39c]
        jmp L_41cce0
    L_41cccf:
        mov ecx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fadd st, st
    L_41cce0:
        fstp dword ptr [eax + 0x44]
    L_41cce3:
        mov eax, dword ptr [esi + 0x64]
        mov dword ptr [esi + 0xc4], ebp
        and al, 0xfc
        mov dword ptr [esi + 0xc0], ebp
        or eax, edi
        mov dword ptr [esi + 0x3c], 0x1
        mov dword ptr [esi + 0x64], eax
        and eax, 0x3
        cmp eax, 0x3
        mov dword ptr [esi + 0xe8], ebp
        ja L_41cdac
        cmp eax, 0
        je L_41cd8d
        cmp eax, 1
        je L_41cd84
        cmp eax, 2
        je L_41cd66
        cmp eax, 3
        je L_41cd19
        int 3  // Sprungtabelle 0x41e338 (4 Einträge), eax vorher geprüft
    L_41cd19:
        mov eax, 0x11
        push esi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov edx, dword ptr [esi + 0x270]
        push edx
        push eax
        call dword ptr [unit_anim_state_update_4213a0]
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        add esp, 0xc
        mov eax, dword ptr [ecx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c354]
        jmp L_41cda9
    L_41cd66:
        mov edx, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f800000
        mov eax, dword ptr [edx + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c398]
        jmp L_41cda9
    L_41cd84:
        mov dword ptr [esi + 0x68], 0x3f800000
        jmp L_41cdac
    L_41cd8d:
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0x68], 0x3f000000
        mov eax, dword ptr [eax + 0xc4]
        fld dword ptr [eax + 0x44]
        fmul dword ptr ds:[0x55c308]
    L_41cda9:
        fstp dword ptr [eax + 0x44]
    L_41cdac:
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x80000
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41e200
    L_41cdd1:
        xor ebp, ebp
        mov dword ptr [esi + 0xec], edi
        cmp edi, ebp
        jle L_41e200
        mov eax, dword ptr [esp + 0xb4]
        add esi, 0xf8
    L_41cdee:
        cmp ebp, 0x8
        jge L_41e200
        mov ecx, eax
        mov edx, esi
        inc ebp
        add eax, 0xc
        mov ebx, dword ptr [ecx]
        add esi, 0xc
        mov dword ptr [edx], ebx
        cmp ebp, edi
        mov ebx, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], ebx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        jl L_41cdee
        jmp L_41e200
    L_41ce1b:
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x26c]
        jz L_41ce5e
        mov edx, dword ptr [eax + 0xc4]
        mov edi, dword ptr [esi + 0x2c8]
        add esi, 0x2c8
        add edx, 0x54
        add eax, 0x20
        push edx
        push eax
        xor eax, eax
        cmp edi, ebp
        setz al
        push eax
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_41e200
    L_41ce5e:
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        add esi, 0x2c8
        push ecx
        push eax
        push edi
        push esi
        call dword ptr [lights_state_set_408650]
        add esp, 0x10
        jmp L_41e200
    L_41ce81:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        test byte ptr [esi + 0x28], 0x1
        jnz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        sub edi, 0x3
        jz L_41cee7
        dec edi
        jnz L_41e200
        mov eax, dword ptr [esi + 0x300]
        dec eax
        mov dword ptr [esi + 0x300], eax
        jnz L_41e200
        mov eax, dword ptr [esi + 0x28]
        and al, 0xef
        mov dword ptr [esi + 0x28], eax
        jmp L_41e200
    L_41cee7:
        mov ecx, dword ptr [esi + 0x300]
        push esi
        inc ecx
        mov dword ptr [esi + 0x300], ecx
        mov eax, dword ptr [esi + 0x28]
        or al, 0x10
        mov dword ptr [esi + 0x28], eax
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        test eax, eax
        jz L_41e200
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        jmp L_41e200
    L_41cf2d:
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        cmp eax, ebp
        jz L_41cf45
        mov edi, dword ptr [esi + 0x28]
        not edi
        shr edi, 0xe
        and edi, 0x1
    L_41cf45:
        cmp edi, ebp
        jz L_41cf96
        mov edi, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x1b8], 0x3e2e147b
        or edi, 0x5000
        mov dword ptr [esi + 0x28], edi
        mov eax, dword ptr [esi + 0x270]
        mov edx, dword ptr [eax + 0xc]
        or edx, 0x2000000
        mov dword ptr [eax + 0xc], edx
        mov eax, dword ptr [esi + 0x304]
        mov dword ptr [esi + 0x68], ebp
    L_41cf7a:
        cmp eax, ebp
        jz L_41e200
        push eax
        call dword ptr [node_recycle_to_pool_493de0]
        add esp, 0x4
        mov dword ptr [esi + 0x304], ebp
        jmp L_41e200
    L_41cf96:
        mov ecx, dword ptr [esi + 0x28]
        and ch, 0xbf
        or ch, 0x10
        mov dword ptr [esi + 0x28], ecx
        mov eax, dword ptr [esi + 0x270]
        mov ecx, dword ptr [eax + 0xc]
        or ecx, 0x2000000
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        mov ecx, 0x3f800000
        jz L_41cfcd
        mov dword ptr [esi + 0x1b8], 0x3ecccccd
        jmp L_41cfd3
    L_41cfcd:
        mov dword ptr [esi + 0x1b8], ecx
    L_41cfd3:
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x3
        ja L_41cff1
        cmp eax, 0
        je L_41cfea
        cmp eax, 1
        je L_41cfe5
        cmp eax, 2
        je L_41cfe5
        cmp eax, 3
        je L_41cfe5
        int 3  // Sprungtabelle 0x41e348 (4 Einträge), eax vorher geprüft
    L_41cfe5:
        mov dword ptr [esi + 0x68], ecx
        jmp L_41cff1
    L_41cfea:
        mov dword ptr [esi + 0x68], 0x3f000000
    L_41cff1:
        cmp dword ptr [esi + 0x304], ebp
        jnz L_41e200
        lea edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esi + 0x270]
        push edx
        push ebp
        push ebp
        push ebp
        push ebp
        push ecx
        push 0x3f19999a
        push 0x6f7
        push eax
        push 0x6
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0xbf800000
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x304], eax
        jmp L_41e200
    L_41d03d:
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f9f0]
        add esp, 0x4
        test eax, eax
        jz L_41e200
        mov eax, dword ptr [esi + 0x28]
        test edi, edi
        jz L_41d069
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
        jmp L_41e200
    L_41d069:
        and ah, 0xfe
        mov dword ptr [esi + 0x28], eax
        jmp L_41e200
    L_41d074:
        mov eax, dword ptr [esp + 0xb0]
        push eax
        push esi
        call dword ptr [table_entry_valid_423070]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d090:
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_first_atd0_423c80]
        mov edx, dword ptr [esp + 0xb8]
        mov ebx, eax
        push edx
        push edi
        push esi
        call dword ptr [list_select_entry_423930]
        mov edi, eax
        mov eax, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        push ebp
        push eax
        push esi
        call dword ptr [flag_2000000_copy_128_42a520]
        add esp, 0x1c
        cmp ebx, ebp
        jz L_41d0db
        cmp edi, ebp
        jz L_41d0db
        mov ecx, dword ptr [edi + 0x1c]
        mov edx, dword ptr [ebx + 0x1c]
        push ecx
        push edx
        push esi
        call dword ptr [try_pop_if_group_changes_42c840]
        add esp, 0xc
    L_41d0db:
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfe
        mov dword ptr [esi + 0x2c], eax
        jmp L_41e200
    L_41d0e9:
        cmp eax, 0x262
        ja L_41d49d
        jz L_41d3d7
        add eax, 0xfffffdb5
        cmp eax, 0xd
        ja L_41e200
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_41e378]
        cmp ecx, 0
        je L_41d117
        cmp ecx, 1
        je L_41d157
        cmp ecx, 2
        je L_41c1d7
        cmp ecx, 3
        je L_41d3c9
        cmp ecx, 4
        je L_41d195
        cmp ecx, 5
        je L_41d332
        cmp ecx, 6
        je L_41d390
        cmp ecx, 7
        je L_41e200
        int 3  // Sprungtabelle 0x41e358 (8 Einträge), ecx vorher geprüft
    L_41d117:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esp + 0xb8]
        mov eax, dword ptr [esi + 0x26c]
        push edx
        push edi
        mov ecx, dword ptr [eax + 0xc8]
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_41e200
    L_41d157:
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [esp + 0xb0]
        add edx, 0x20
        mov ecx, eax
        mov esi, dword ptr [edx]
        mov dword ptr [ecx], esi
        mov esi, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], esi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        fld dword ptr [eax + 0x8]
        fadd qword ptr ds:[0x55c390]
        fstp dword ptr [eax + 0x8]
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d195:
        cmp dword ptr [esi + 0x3c], 0xf
        jnz L_41d1a8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d1a8:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_41d1c3
    L_41d1b6:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d1c3:
        mov eax, dword ptr [esp + 0xb4]
        xor ebp, ebp
        cmp eax, ebp
        mov eax, dword ptr [esi + 0x28]
        mov ebx, 0x2000000
        jz L_41d2ba
        not eax
        shr eax, 0x19
        and eax, 0x1
        cmp eax, ebp
        jz L_41d2e4
    L_41d1ec:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        call dword ptr [send_11b_49adc0]
        mov edx, eax
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x54]
        rep stosd
        mov dword ptr [esp + 0x78], ebp
        mov eax, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x58], eax
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x7c], 0x1
        mov dword ptr [esp + 0x74], ebp
        lea ecx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x54], 0xca
        push ebp
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x64], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x68], ecx
        mov edx, dword ptr [eax + 0xc4]
        add edx, 0x54
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x84], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x88], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x8c], edx
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x90], ecx
        mov edx, dword ptr [eax + 0x1c]
        lea eax, dword ptr [esp + 0x58]
        mov dword ptr [esp + 0x94], edx
        push eax
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x8
        mov dword ptr [esi + 0x308], ecx
        mov eax, dword ptr [esi + 0x28]
        or eax, ebx
        mov dword ptr [esi + 0x28], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d2ba:
        test eax, ebx
        jz L_41d2d7
        cmp dword ptr [esp + 0xb0], ebp
        jz L_41d2e4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d2d7:
        cmp edi, ebp
        jz L_41d1b6
        jmp L_41d1ec
    L_41d2e4:
        mov edx, dword ptr [esi + 0x308]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_41d30d
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x1c16
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_41d30d:
        mov dword ptr [esi + 0x308], 0xffffffff
        mov eax, dword ptr [esi + 0x28]
        and eax, 0xfdffffff
        mov dword ptr [esi + 0x28], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d332:
        mov ecx, dword ptr [esi + 0x308]
        push ecx
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        jz L_41e200
        fild dword ptr [esp + 0xb4]
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x18], ebp
        push ebp
        push edx
        fmul dword ptr ds:[0x55c3d8]
        push 0x1c14
        fstp dword ptr [esp + 0x20]
        fild dword ptr [esp + 0xbc]
        fmul dword ptr ds:[0x55c3d8]
        fstp dword ptr [esp + 0x28]
        mov eax, dword ptr [eax + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41e200
    L_41d390:
        mov ecx, dword ptr [esi + 0x308]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_41e200
        mov edx, dword ptr [esp + 0xb4]
        mov eax, dword ptr [eax + 0xcc]
        push edx
        push edi
        push 0x1c15
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41e200
    L_41d3c9:
        lea eax, dword ptr [esi + 0x68]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41d3d7:
        mov eax, dword ptr [esi + 0x304]
        xor ebp, ebp
        cmp edi, ebp
        jz L_41cf7a
        cmp eax, ebp
        jnz L_41e200
        mov ecx, dword ptr [esi + 0x26c]
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x18], 0xbf800000
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [id_in_set_41f960]
        add esp, 0x4
        test eax, eax
        jz L_41d428
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [esp + 0x10], 0x3f666666
        mov eax, 0x8
        jmp L_41d46a
    L_41d428:
        mov eax, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_in_set_41f9b0]
        add esp, 0x4
        test eax, eax
        jz L_41d455
        mov dword ptr [esp + 0x20], 0x3f4ccccd
        mov dword ptr [esp + 0x10], 0x3f733333
        mov eax, 0x7
        jmp L_41d46a
    L_41d455:
        mov dword ptr [esp + 0x20], 0x3f19999a
        mov dword ptr [esp + 0x10], 0x3f800000
        mov eax, 0x6
    L_41d46a:
        mov ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x14]
        push edx
        mov edx, dword ptr [esp + 0x24]
        push ebp
        push ebp
        push ebp
        push ebp
        push ecx
        mov ecx, dword ptr [esi + 0x270]
        push edx
        push 0x6f7
        push ecx
        push eax
        call dword ptr [entry_create_493ca0]
        add esp, 0x28
        mov dword ptr [esi + 0x304], eax
        jmp L_41e200
    L_41d49d:
        cmp eax, 0x27a
        ja L_41dfe6
        jz L_41dd9e
        add eax, 0xfffffd9c
        cmp eax, 0x13
        ja L_41e200
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_41e3ac]
        cmp edx, 0
        je L_41d4cb
        cmp edx, 1
        je L_41d980
        cmp edx, 2
        je L_41d7fa
        cmp edx, 3
        je L_41d8ea
        cmp edx, 4
        je L_41d63f
        cmp edx, 5
        je L_41d717
        cmp edx, 6
        je L_41da4f
        cmp edx, 7
        je L_41dc49
        cmp edx, 8
        je L_41e200
        int 3  // Sprungtabelle 0x41e388 (9 Einträge), edx vorher geprüft
    L_41d4cb:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        push edi
        call dword ptr [send_11a_49ad60]
        xor ebp, ebp
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [esp + 0x10], eax
        jz L_41e200
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_41d536
        cmp eax, 0x3
        ja L_41d536
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_41d536:
        cmp edi, ebp
        jz L_41e200
        mov ebx, dword ptr [esp + 0xb4]
        push edi
        push ebx
        push esi
        call dword ptr [dispatch_248_entries_42b3f0]
        add esp, 0xc
        test eax, eax
        jz L_41e200
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_41d574
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41d574:
        push 0x30
        lea ecx, dword ptr [esp + 0x58]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x60]
        push edx
        push eax
        mov dword ptr [esp + 0x68], 0x1
        mov dword ptr [esp + 0x6c], edi
        mov dword ptr [esp + 0x74], ebx
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0xe8], ebp
        and al, 0xfd
        mov dword ptr [esi + 0x28], eax
        mov ecx, dword ptr [esi + 0x26c]
        add ecx, 0xd0
        push ecx
        call dword ptr [list_first]
        add esp, 0x18
        cmp eax, ebp
        jz L_41d5e1
        lea edx, dword ptr [esp + 0x94]
        lea ecx, dword ptr [esp + 0x14]
        push edx
        push ecx
        push eax
        call dword ptr [locator_pos_dir_get_423de0]
        add esp, 0xc
        jmp L_41d5fe
    L_41d5e1:
        mov edx, dword ptr [esi + 0x26c]
        add edx, 0x20
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x14], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x18], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x1c], edx
    L_41d5fe:
        lea eax, dword ptr [esp + 0x24]
        push ebp
        lea ecx, dword ptr [esi + 0x10]
        push eax
        mov eax, dword ptr [esp + 0x18]
        lea edx, dword ptr [esp + 0x1c]
        push ecx
        push edx
        push eax
        call dword ptr [locator_find_or_default_42d480]
        add esp, 0x14
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_41e200
        push 0x2
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_41e200
    L_41d63f:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        mov edx, dword ptr [esi + 0x26c]
        cmp dword ptr [edx + 0x10], edi
        jz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_41e200
        push esi
        call dword ptr [clear_fields_424f10]
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41d6be
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41d6be:
        push 0x30
        lea ecx, dword ptr [esp + 0x58]
        push ebp
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        lea edx, dword ptr [esp + 0x60]
        push edx
        push eax
        mov dword ptr [esp + 0x68], 0x6
        mov dword ptr [esp + 0x6c], edi
        mov dword ptr [esp + 0x90], 0x40a00000
        mov dword ptr [esi + 0x168], ebp
        mov dword ptr [esi + 0x164], ebp
        mov dword ptr [esi + 0x16c], 0xbf800000
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        jmp L_41d7d5
    L_41d717:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        push esi
        call dword ptr [clear_fields_424f10]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_41d77c
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41d77c:
        push 0x30
        lea eax, dword ptr [esp + 0x28]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xc0]
        add esp, 0xc
        cmp eax, ebp
        mov dword ptr [esp + 0x24], 0xb
        jz L_41d7bd
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], 0x1
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], eax
        jmp L_41d7c1
    L_41d7bd:
        mov dword ptr [esp + 0x30], ebp
    L_41d7c1:
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x24]
        push ecx
        push edx
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x8
    L_41d7d5:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x5
        idiv ecx
        test edx, edx
        jz L_41e200
        push 0x1
        push esi
        call dword ptr [unit_state_sound_421ec0]
        add esp, 0x8
        jmp L_41e200
    L_41d7fa:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        mov eax, dword ptr [esi + 0xec]
        xor ebp, ebp
        cmp eax, 0x2
        jnc L_41d853
        cmp edi, ebp
        jz L_41e200
        cmp eax, 0x1
        jc L_41e200
    L_41d853:
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41d875
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41d875:
        push 0x30
        lea eax, dword ptr [esp + 0x58]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        push edx
        mov dword ptr [esp + 0x68], 0x5
        mov dword ptr [esp + 0x90], 0x40a00000
        call dword ptr [entry_add_front_49b0c0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x14
        cmp edi, ebp
        mov dword ptr [esi + 0xe8], ebp
        jz L_41d8bd
        or eax, 0x100000
        jmp L_41d8c2
    L_41d8bd:
        and eax, 0xffefffff
    L_41d8c2:
        mov dword ptr [esi + 0x28], eax
        mov eax, dword ptr [esi + 0x26c]
        push ebp
        push 0x8000000
        mov ecx, dword ptr [eax + 0xcc]
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41e200
    L_41d8ea:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x8
        cmp ecx, 0x5
        jnz L_41e200
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_41d968
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_41d968:
        push esi
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        mov dword ptr [esi + 0xe8], 0x0
        jmp L_41e200
    L_41d980:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        mov eax, dword ptr [esi + 0x64]
        and eax, 0x3
        cmp eax, 0x2
        jc L_41d9d4
        cmp eax, 0x3
        ja L_41d9d4
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
    L_41d9d4:
        xor ebp, ebp
        cmp edi, ebp
        jz L_41e200
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        push esi
        mov dword ptr [esi + 0x6c], ebp
        call dword ptr [dispatch_232_if_idle_42c070]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea eax, dword ptr [esp + 0x30]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [edi]
        mov dword ptr [esp + 0x38], 0x3
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [edi + 0x4]
        push ecx
        mov dword ptr [esp + 0x50], edx
        mov edx, dword ptr [esi + 0x26c]
        mov eax, dword ptr [edi + 0x8]
        push edx
        mov dword ptr [esp + 0x58], eax
        mov dword ptr [esp + 0x68], 0x3f800000
        call dword ptr [entry_add_back_49ae70]
        add esp, 0x1c
        mov dword ptr [esi + 0xe8], ebp
        jmp L_41e200
    L_41da4f:
        mov eax, dword ptr [esi + 0x3c]
        xor ebp, ebp
        xor ebx, ebx
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        mov eax, dword ptr [esi + 0x26c]
        push edi
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [id_node_not_flagged_41fbd0]
        add esp, 0x8
        test eax, eax
        jnz L_41da84
        mov ebx, 0x1
    L_41da84:
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        add esp, 0x4
        cmp ebx, ebp
        jnz L_41e200
        cmp edi, ebp
        jz L_41e200
        mov edx, dword ptr [esi + 0x26c]
        push ebp
        push ebp
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [dispatch_12a_pop_until_49b020]
        push 0x30
        lea edx, dword ptr [esp + 0x3c]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [edi]
        mov dword ptr [esp + 0x44], 0xc
        mov dword ptr [esp + 0x54], eax
        lea eax, dword ptr [esp + 0x44]
        mov ecx, dword ptr [edi + 0x4]
        push eax
        mov dword ptr [esp + 0x5c], ecx
        mov ecx, dword ptr [esi + 0x26c]
        mov edx, dword ptr [edi + 0x8]
        push ecx
        mov dword ptr [esp + 0x64], edx
        mov dword ptr [esp + 0x74], 0x3f800000
        call dword ptr [entry_add_front_49b0c0]
        mov ecx, dword ptr [esp + 0x60]
        mov eax, 0xa
        lea edi, dword ptr [esi + 0x18c]
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esp + 0x5c]
        mov edx, edi
        mov dword ptr [esi + 0xc4], ebp
        fld dword ptr [esp + 0x5c]
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x64]
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x174], ebp
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [esi + 0xe8], ebp
        lea ecx, dword ptr [esp + 0x3c]
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esi + 0x26c]
        push ecx
        fsub dword ptr [eax + 0x20]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esp + 0x64]
        fsub dword ptr [eax + 0x24]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esp + 0x68]
        fsub dword ptr [eax + 0x28]
        fstp dword ptr [esp + 0x48]
        call dword ptr [vec3_normalize_53ca50]
        mov edx, dword ptr [esi + 0x26c]
        mov ecx, dword ptr [esp + 0x40]
        fstp st
        mov eax, dword ptr [edx + 0xc4]
        add eax, 0x54
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x44]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x48]
        lea edx, dword ptr [esp + 0x40]
        mov dword ptr [eax + 0x8], ecx
        push edx
        fld dword ptr [edi]
        fstp dword ptr [esp + 0x44]
        fld dword ptr [esi + 0x190]
        fstp dword ptr [esp + 0x48]
        fld dword ptr [esi + 0x194]
        fstp dword ptr [esp + 0x4c]
        push esi
        call dword ptr [jump_arc_setup_424d90]
        fld dword ptr [esi + 0x178]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x34
        fnstsw ax
        test ah, 0x1
        jnz L_41dc20
        cmp dword ptr [esi + 0x27c], ebp
        jnz L_41dc20
        mov eax, dword ptr [esp + 0xa4]
        push 0x1
        push 0x1
        push ebp
        push eax
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x27c], eax
    L_41dc20:
        mov ecx, dword ptr [esi + 0x26c]
        push ebp
        push 0x40000
        push 0x283
        mov edx, dword ptr [ecx + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        push ebp
        push esi
        call dword ptr [unit_state_sound_421ec0]
        jmp L_41e1fd
    L_41dc49:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        mov eax, dword ptr [esp + 0xb4]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_41dc90
        mov dword ptr [esi + 0x70], 0xbf800000
        jmp L_41e200
    L_41dc90:
        mov eax, dword ptr [esi + 0x3c]
        mov ebx, 0xf
        cmp eax, ebx
        jnz L_41dcb6
        fild dword ptr [esp + 0xb0]
        mov eax, 0x1
        fstp dword ptr [esi + 0x70]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41dcb6:
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jle L_41e200
        mov ecx, dword ptr [esp + 0xa4]
        push ebp
        push 0x1
        push 0x21e
        push ecx
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [reset_state_424f30]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x18
        cmp eax, ebp
        jz L_41dd0a
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41dd0a:
        push 0x30
        lea eax, dword ptr [esp + 0x28]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0xc0]
        fild dword ptr [esp + 0xbc]
        mov dword ptr [esp + 0x30], 0x11
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x34], ecx
        lea ecx, dword ptr [esp + 0x30]
        fst dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x58]
        push ecx
        push eax
        mov dword ptr [esp + 0x40], edx
        call dword ptr [entry_add_front_49b0c0]
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x38], ebx
        mov eax, dword ptr [esi + 0x26c]
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x70], edx
        mov dword ptr [esi + 0x74], ebp
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push 0x200
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_41e200
    L_41dd9e:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        cmp eax, 0xf
        jz L_41e200
        cmp edi, 0xd0
        jc L_41de3e
        cmp edi, 0xd1
        ja L_41de3e
        call dword ptr [global_5b7b3c_get]
        lea edx, dword ptr [edi + edi*4]
        shl edx, 0x3
        sub edx, edi
        fld dword ptr [eax + edx*4 + 0x44]
        mov eax, dword ptr [esi + 0x25c]
        fmul dword ptr ds:[0x55c370]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esi + 0x26c]
        fld dword ptr [esp + 0x10]
        fmul st, st(1)
        fadd dword ptr [eax + 0x84]
        fstp dword ptr [eax + 0x84]
        mov ecx, dword ptr [esi + 0x26c]
        fstp st
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_41de28
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [ecx + 0x84], edx
    L_41de28:
        push esi
        call dword ptr [clear_flag800_42c810]
        add esp, 0x4
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    L_41de3e:
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        mov eax, dword ptr [esi + 0x26c]
        push edi
        push eax
        call dword ptr [list_find_msg_23d_423d50]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x8
        cmp ebx, ebp
        jz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        mov ebx, dword ptr [ebx + 0x1c]
        add esp, 0x4
        sub ebx, 0xc3
        jz L_41df2e
        dec ebx
        jnz L_41e200
        push esi
        call dword ptr [reset_state_424f30]
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x8
        cmp eax, ebp
        jz L_41dea5
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41dea5:
        push 0x30
        lea edx, dword ptr [esp + 0x28]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esp + 0xc0]
        mov dword ptr [esp + 0x30], 0x9
        mov dword ptr [esp + 0x34], edi
        mov dword ptr [esp + 0x38], ebp
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x40], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x44], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x48], eax
        mov eax, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [eax + 0x20]
        mov edx, dword ptr [eax + 0x20]
        mov dword ptr [esp + 0x4c], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x50], edx
        lea edx, dword ptr [esp + 0x30]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push eax
        mov dword ptr [esp + 0x5c], ecx
        mov dword ptr [esp + 0x60], 0x40000000
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_41e200
    L_41df2e:
        push esi
        call dword ptr [reset_state_424f30]
        mov ebx, dword ptr [esp + 0xb8]
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebp
        jz L_41e200
        cmp dword ptr [eax + 0x1c], 0x22
        jnz L_41e200
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_41e200
        mov ecx, dword ptr [esi + 0x26c]
        push ecx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        cmp eax, ebp
        jz L_41df90
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41df90:
        push 0x30
        lea edx, dword ptr [esp + 0x28]
        push ebp
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x30]
        push eax
        push ecx
        mov dword ptr [esp + 0x38], 0x9
        mov dword ptr [esp + 0x3c], edi
        mov dword ptr [esp + 0x40], ebx
        mov dword ptr [esp + 0x60], 0x41700000
        call dword ptr [entry_add_front_49b0c0]
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        add esp, 0x14
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x1bc], ebp
        jmp L_41e200
    L_41dfe6:
        cmp eax, 0x41a
        ja L_41e126
        jz L_41e101
        sub eax, 0x27b
        jz L_41e074
        sub eax, 0x3
        jz L_41e01f
        dec eax
        jnz L_41e200
        push esi
        mov dword ptr [esi + 0x7c], 0x0
        call dword ptr [reset_state_424f30]
        add esp, 0x4
        jmp L_41e200
    L_41e01f:
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        add esp, 0x4
        test eax, eax
        jz L_41e041
        mov eax, dword ptr [esi + 0x26c]
        push eax
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
    L_41e041:
        mov ecx, dword ptr [esp + 0xb4]
        xor ebp, ebp
        mov dword ptr [esi + 0xc4], ebp
        mov dword ptr [esi + 0xc0], ebp
        mov dword ptr [esi + 0x1bc], ebp
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x38], ecx
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x7c], 0x1
        jmp L_41e200
    L_41e074:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_41e200
        cmp eax, 0x9
        jz L_41e200
        push esi
        call dword ptr [field3c_in_10_14]
        add esp, 0x4
        cmp eax, 0x1
        jz L_41e200
        cmp dword ptr [esi + 0x3c], 0xf
        jz L_41e200
        test byte ptr [esi + 0x28], 0x10
        jnz L_41e200
        push esi
        call dword ptr [move_value_42b260]
        mov edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [list_rotate_last_to_front_49b080]
        xor ebp, ebp
        add esp, 0x8
        cmp eax, ebp
        jz L_41e0d3
        push eax
        call dword ptr [set_flag8_unless_12a_49b110]
        add esp, 0x4
    L_41e0d3:
        push 0x30
        lea eax, dword ptr [esp + 0x58]
        push ebp
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi + 0x26c]
        lea ecx, dword ptr [esp + 0x60]
        push ecx
        push edx
        mov dword ptr [esp + 0x68], 0xa
        call dword ptr [entry_add_front_49b0c0]
        add esp, 0x14
        jmp L_41e200
    L_41e101:
        mov eax, dword ptr [esp + 0xb4]
        test eax, eax
        jz L_41e200
        mov ecx, dword ptr [esi + 0x270]
        push ecx
        push eax
        push esi
        call dword ptr [list3_add_42a200]
        add esp, 0xc
        jmp L_41e200
    L_41e126:
        sub eax, 0xc15
        jz L_41e155
        sub eax, 0x2
        jz L_41e147
        dec eax
        jnz L_41e200
        mov eax, dword ptr [esi + 0x2c]
        and ah, 0xfd
        mov dword ptr [esi + 0x2c], eax
        jmp L_41e200
    L_41e147:
        mov eax, dword ptr [esi + 0x2c]
        or ah, 0x2
        mov dword ptr [esi + 0x2c], eax
        jmp L_41e200
    L_41e155:
        lea edx, dword ptr [esp + 0x14]
        lea eax, dword ptr [esp + 0x94]
        push edx
        lea ecx, dword ptr [edi + 0x50]
        push eax
        push ecx
        mov dword ptr [esp + 0xa0], 0x0
        mov dword ptr [esp + 0xa4], 0xbf800000
        mov dword ptr [esp + 0xa8], 0x0
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0xc
        test ah, 0x2
        jnz L_41e1b0
        fld dword ptr [edi + 0x4c]
        fsub dword ptr ds:[0x55c354]
        lea edx, dword ptr [edi + 0x44]
        push edx
        push esi
        fstp dword ptr [edi + 0x4c]
        call dword ptr [raise_to_ground_42aca0]
        add esp, 0x8
    L_41e1b0:
        mov ecx, dword ptr [esi + 0x26c]
        lea eax, dword ptr [esp + 0x14]
        add edi, 0x44
        push eax
        mov edx, dword ptr [ecx + 0xc8]
        push edi
        push 0x14
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x26c]
        mov edx, dword ptr [esp + 0x24]
        mov ecx, dword ptr [eax + 0xc4]
        add ecx, 0x54
        mov dword ptr [ecx], edx
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [esp + 0x2c]
        mov dword ptr [ecx + 0x8], edx
        mov eax, dword ptr [esi + 0x270]
        push eax
        push esi
        call dword ptr [yaw_sincos_set_420980]
    L_41e1fd:
        add esp, 0x18
    L_41e200:
        mov edx, dword ptr [esp + 0xac]
        mov eax, dword ptr [esp + 0xb0]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0xc0]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0xb4]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0xb4]
        push ecx
        call dword ptr [unit_message_427ad0]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x90
        ret
    }
}
RE_HOOK(0x41b920, entry_cc_message_41b920, "8b 4c 24 04 81 ec 90 00 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_41.cpp, volume_ramp_410c00).
// Ruft u. a. node_release_492030, sample_stop_4f4c70, send_122_49ab00, list_first; Texte "Export/Pows/grenade.pow",
// "sprites/effects/circle.ppm"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x41e420
__declspec(naked) int __cdecl fn_41e420() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x48
        mov ecx, dword ptr [eax + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x60]
        push ebp
        mov ebp, dword ptr [esp + 0x5c]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        cmp ebp, 0x215
        push edi
        ja L_41e8d9
        cmp ebp, 0x215
        jz L_41e887
        cmp ebp, 0x10
        ja L_41e7bf
        jz L_41e7a2
        mov eax, ebp
        dec eax
        jz L_41e4fe
        dec eax
        jnz L_41e4d3
        mov eax, dword ptr [esi + 0x1c]
        test eax, eax
        jz L_41e483
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], 0x0
    L_41e483:
        mov eax, dword ptr [esi + 0x34]
        cmp eax, -0x1
        jz L_41e494
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_41e494:
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [esi]
        mov ebp, eax
        add edx, 0x30
        push edx
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_41e4cf
    L_41e4ad:
        mov edi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push edi
        call dword ptr [spw_object_free_53f970]
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_41e4ad
    L_41e4cf:
        mov ebp, dword ptr [esp + 0x64]
    L_41e4d3:
        mov edx, dword ptr [esp + 0x68]
        sub esp, 0xc
        mov ecx, esp
        mov eax, dword ptr [esp + 0x6c]
        push eax
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], ebx
        mov ecx, dword ptr [esp + 0x6c]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_41e4fe:
        mov eax, dword ptr [esp + 0x68]
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esi], eax
        mov ecx, dword ptr [eax + 0xa4]
        push ecx
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561350
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov ecx, 0x8
        xor eax, eax
        lea edi, dword ptr [esp + 0x48]
        lea ebp, dword ptr [ebx + 0x8]
        rep stosd
        mov eax, ebp
        lea edi, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x64], 0x3f800000
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x48], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x4c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edi], 0x3fc90fdb
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esi + 0x14], 0x0
        fld dword ptr [esp + 0x50]
        fadd dword ptr ds:[0x55c3ec]
        mov ecx, dword ptr [ebx + 0x2c]
        mov edx, dword ptr [ebx + 0x30]
        push ecx
        push edx
        fstp dword ptr [esp + 0x58]
        call dword ptr [fpu_atan2]
        fsub dword ptr ds:[0x55c3c0]
        lea eax, dword ptr [esp + 0x5c]
        push eax
        push edi
        fstp dword ptr [esi + 0x18]
        call dword ptr [euler_xyz_to_quat_53d170]
        mov edx, dword ptr [esp + 0x30]
        add esp, 0x20
        lea ecx, dword ptr [esp + 0x38]
        push 0x0
        push ecx
        push 0x0
        push 0x0
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        mov edi, eax
        call dword ptr [send_122_49ab00]
        push eax
        call dword ptr [list_take_first_14_497330]
        add esp, 0x1c
        test eax, eax
        jz L_41e5d1
        mov dword ptr [eax + 0x8], edi
        push eax
        mov eax, dword ptr [esi]
        add eax, 0x30
        push eax
        call dword ptr [list_push_back]
        add esp, 0x8
    L_41e5d1:
        mov edi, dword ptr [esp + 0x5c]
        push 0x0
        push 0x0
        push 0x216
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x4], eax
        push 0x0
        push 0x1
        push 0x636
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [send_714_4a71d0]
        push 0x0
        call dword ptr [swap_5b1cd0_47a520]
        add esp, 0x14
        push 0x1
        push 0x3
        push 0x0
        push edi
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        add esp, 0x14
        mov dword ptr [esi + 0x1c], eax
        call dword ptr [global_5b7f14_get]
        mov edi, eax
        call dword ptr [global_5b7f28_addr]
        fld dword ptr [eax + 0xa0]
        test edi, edi
        fst dword ptr [esi + 0x20]
        fst dword ptr [esi + 0x24]
        jz L_41e679
        mov ecx, dword ptr [edi + 0xe0]
        mov edx, dword ptr [ecx + 0x18]
        fld dword ptr [edx + 0x8]
        fsub st, st(1)
        fstp dword ptr [esi + 0x28]
        mov eax, dword ptr [edi + 0xe0]
        mov ecx, dword ptr [eax + 0x18]
        fld dword ptr [ecx + 0xc]
        fsub st, st(1)
        jmp L_41e684
    L_41e679:
        fld dword ptr ds:[0x55c3e8]
        fsub st, st(1)
        fst dword ptr [esi + 0x28]
    L_41e684:
        fstp dword ptr [esi + 0x2c]
        fcom dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x1
        jz L_41e6aa
        fcomp dword ptr ds:[0x55c308]
        fnstsw ax
        test ah, 0x41
        jnz L_41e6ac
        mov dword ptr [esi + 0x40], 0x42200000
        jmp L_41e6b3
    L_41e6aa:
        fstp st
    L_41e6ac:
        mov dword ptr [esi + 0x40], 0x42c80000
    L_41e6b3:
        call dword ptr [global_5b7e94_get]
        mov edx, dword ptr [eax + 0x54]
        push 0x3fc6d3f2
        mov edi, dword ptr [edx + 0x8]
        mov eax, dword ptr [edi + 0x9c]
        mov dword ptr [esi + 0x44], eax
        mov ecx, dword ptr [edi + 0xa0]
        mov dword ptr [esi + 0x48], ecx
        call dword ptr [sub_402450]
        push eax
        call dword ptr [atan_ratio_tan_tan_535640]
        fst dword ptr [edi + 0x9c]
        fmul dword ptr ds:[0x55c308]
        add esp, 0x4
        mov dword ptr [edi + 0xa0], 0x3fc6d3f2
        fstp dword ptr [esp]
        call dword ptr [fpu_tan]
        fstp dword ptr [edi + 0xa4]
        push 0x3f46d3f2
        call dword ptr [fpu_tan]
        fstp dword ptr [edi + 0xa8]
        add esp, 0x8
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x30]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x561334
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esi + 0x8], 0x0
        mov ecx, dword ptr [ebx + 0x38]
        push ebp
        push 0x19e
        mov dword ptr [esi + 0xc], ecx
        call dword ptr [sound_play_slot_plain_4f4870]
        mov dword ptr [esi + 0x34], eax
        mov eax, dword ptr [ebx + 0x3c]
        add eax, -0x68
        add esp, 0x18
        cmp eax, 0x5
        ja L_41e78f
        cmp eax, 0
        je L_41e769
        cmp eax, 1
        je L_41e769
        cmp eax, 2
        je L_41e78f
        cmp eax, 3
        je L_41e78f
        cmp eax, 4
        je L_41e77c
        cmp eax, 5
        je L_41e77c
        int 3  // Sprungtabelle 0x41ebc4 (6 Einträge), eax vorher geprüft
    L_41e769:
        mov dword ptr [esi + 0x38], 0x40f00000
        mov dword ptr [esi + 0x3c], 0x3f800000
        jmp L_41e4cf
    L_41e77c:
        mov dword ptr [esi + 0x38], 0x41f00000
        mov dword ptr [esi + 0x3c], 0x40800000
        jmp L_41e4cf
    L_41e78f:
        mov dword ptr [esi + 0x38], 0x41700000
        mov dword ptr [esi + 0x3c], 0x40000000
        jmp L_41e4cf
    L_41e7a2:
        mov eax, dword ptr [esp + 0x68]
        cmp dword ptr [eax + 0x10], 0x3
        jnz L_41e4d3
        push esi
        push eax
        call dword ptr [snooper_hud_draw_41eed0]
        add esp, 0x8
        jmp L_41e4d3
    L_41e7bf:
        cmp ebp, 0x213
        jnz L_41e4d3
        mov edi, dword ptr [esi]
        fld dword ptr [edi + 0x84]
        fcomp qword ptr ds:[0x55c3e0]
        fnstsw ax
        test ah, 0x41
        jnz L_41e4d3
        test byte ptr [esi + 0x8], 0x1
        jz L_41e80a
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [esi + 0x38]
        mov edx, dword ptr [esi]
        fsubr dword ptr [edi + 0x84]
        fstp dword ptr [edx + 0x84]
        mov eax, dword ptr [esi + 0x8]
        and al, 0xfe
        mov dword ptr [esi + 0x8], eax
        jmp L_41e820
    L_41e80a:
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [esi + 0x3c]
        mov eax, dword ptr [esi]
        fsubr dword ptr [edi + 0x84]
        fstp dword ptr [eax + 0x84]
    L_41e820:
        mov ecx, dword ptr [esi]
        fld dword ptr [ecx + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_41e4d3
        mov dword ptr [ecx + 0x84], 0x0
        mov ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        push 0x0
        push 0x0
        jnz L_41e86e
        mov edx, dword ptr [esp + 0x64]
        push 0x1c16
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41e4d3
    L_41e86e:
        mov eax, dword ptr [eax + 0xcc]
        push 0x256
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41e4d3
    L_41e887:
        call dword ptr [global_5b7f18_get]
        test eax, eax
        jz L_41e4d3
        mov ecx, dword ptr [esi + 0x4]
        test ecx, ecx
        jz L_41e4d3
        add ecx, 0x18
        lea edx, dword ptr [eax + 0x18]
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi + 0x4]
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
        jmp L_41e4d3
    L_41e8d9:
        cmp ebp, 0x1c15
        ja L_41eadd
        jz L_41e972
        cmp ebp, 0x216
        jz L_41e951
        cmp ebp, 0x1c14
        jnz L_41e4d3
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_41e4d3
        mov ecx, dword ptr [esp + 0x68]
        lea edi, dword ptr [esi + 0x10]
        add eax, 0x24
        fld dword ptr [ecx]
        fadd dword ptr [edi]
        push eax
        push edi
        fstp dword ptr [edi]
        fld dword ptr [ecx + 0x4]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [ecx + 0x8]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        call dword ptr [euler_xyz_to_quat_53d170]
        add esp, 0x8
        push 0x0
        push edi
        push 0x63a
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_41e4d3
    L_41e951:
        mov eax, dword ptr [esi]
        xor edi, edi
        add eax, 0x30
        push eax
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_41e968
        mov edi, dword ptr [eax + 0x8]
    L_41e968:
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_41e972:
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esp + 0x14], 0x0
        test eax, eax
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0x0
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x3f800000
        jz L_41e4d3
        lea ecx, dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        add eax, 0x24
        push edx
        push eax
        call dword ptr [quat_rotate_vec3_53d050]
        mov eax, dword ptr [esp + 0x74]
        add esp, 0xc
        test ah, 0x1
        jz L_41ea16
        fld dword ptr [esp + 0x20]
        fchs
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x24]
        fchs
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x28]
        fchs
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x20]
        fld dword ptr [esp + 0x24]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x28]
        fmul dword ptr ds:[0x55c3a8]
        fstp dword ptr [esp + 0x28]
        jmp L_41ea32
    L_41ea16:
        test al, 0x4
        jz L_41ea32
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], edx
    L_41ea32:
        call dword ptr [frame_seconds_avg]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x18
        lea edx, dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x90]
        push ecx
        push edx
        fst dword ptr [esp + 0x18]
        fmul dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x18]
        push eax
        push esi
        fstp dword ptr [esp + 0x24]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x28]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [esp + 0x2c]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [ray_or_ground_check_41ebe0]
        add esp, 0x10
        test eax, eax
        jnz L_41eaa8
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x14]
        fadd dword ptr [eax + 0x18]
        fstp dword ptr [eax + 0x18]
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x18]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, dword ptr [esi + 0x4]
        fld dword ptr [esp + 0x1c]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
    L_41eaa8:
        mov ecx, dword ptr [esi + 0x4]
        add ecx, 0x18
        push ecx
        push esi
        call dword ptr [clamp_to_bounds_ground_41ed80]
        mov eax, dword ptr [esi + 0x34]
        add esp, 0x8
        cmp eax, -0x1
        jz L_41ead0
        mov edx, dword ptr [esi + 0x4]
        add edx, 0x18
        push edx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
    L_41ead0:
        mov eax, dword ptr [esi + 0x8]
        or al, 0x1
        mov dword ptr [esi + 0x8], eax
        jmp L_41e4d3
    L_41eadd:
        cmp ebp, 0x1c16
        jnz L_41e4d3
        push 0x0
        push 0x0
        push 0x735
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x636
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x640
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        push 0x1
        call dword ptr [swap_5b1cd0_47a520]
        call dword ptr [send_713_4a71f0]
        call dword ptr [global_5b7e94_get]
        mov eax, dword ptr [eax + 0x54]
        mov ecx, dword ptr [esi + 0x44]
        add esp, 0x10
        mov edi, dword ptr [eax + 0x8]
        mov dword ptr [edi + 0x9c], ecx
        mov edx, dword ptr [esi + 0x48]
        fld dword ptr [edi + 0x9c]
        fmul dword ptr ds:[0x55c308]
        mov dword ptr [edi + 0xa0], edx
        fstp dword ptr [esp]
        call dword ptr [fpu_tan]
        fstp dword ptr [edi + 0xa4]
        fld dword ptr [edi + 0xa0]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp]
        call dword ptr [fpu_tan]
        fstp dword ptr [edi + 0xa8]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x4
        test eax, eax
        jz L_41eba5
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x1c], 0x0
    L_41eba5:
        mov eax, dword ptr [esi]
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_41e4d3
    }
}
RE_HOOK(0x41e420, fn_41e420, "8b 44 24 04 83 ec 48");

// Rückruf, nur als Direktwert erreichbar (Fundstelle laut work/x_inventory.txt eine andere Rückruffunktion).
// Ruft u. a. list_last_or_dispatch_12a_49ae40, frame_seconds_avg, debug_num_attackers_429d00, send_122_49ab00; 1
// Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die
// Exe verglichen).
// FUNCTION: STTA 0x42a710
__declspec(naked) int __cdecl fn_42a710() {
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x28]
        push edi
        mov edi, dword ptr [esi]
        push edi
        call dword ptr [list_last_or_dispatch_12a_49ae40]
        mov ebx, eax
        mov eax, dword ptr [esi + 0x4c]
        add esp, 0x4
        test eax, eax
        jz L_42a73b
        mov eax, dword ptr [esi + 0x38]
        mov ecx, dword ptr [esi + 0x3c]
        mov dword ptr [esi + 0x40], eax
        mov dword ptr [esi + 0x44], ecx
    L_42a73b:
        mov eax, dword ptr [esi + 0x38]
        mov ebp, 0x1
        cmp eax, ebp
        jnz L_42a74c
        cmp dword ptr [esi + 0x3c], ebp
        jz L_42a753
    L_42a74c:
        mov dword ptr [esi + 0x48], 0x0
    L_42a753:
        call dword ptr [frame_seconds_avg]
        fstp dword ptr [esp + 0x2c]
        push esi
        call dword ptr [debug_num_attackers_429d00]
        add esp, 0x4
        call dword ptr [send_122_49ab00]
        test byte ptr [eax + 0x80], 0x4
        jz L_42a792
        mov eax, dword ptr [esi]
        mov edx, dword ptr [edi + 0x88]
        push edx
        mov ecx, dword ptr [eax + 0xc4]
        add eax, 0x20
        add ecx, 0x54
        push ecx
        push eax
        call dword ptr [draw_dir_line_4277e0]
        add esp, 0xc
    L_42a792:
        mov eax, dword ptr [ebx + 0x8]
        test eax, eax
        jz L_42a7a0
        mov dword ptr [esi + 0x48], 0x0
    L_42a7a0:
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esi + 0x80]
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x4
        fstp dword ptr [esi + 0x80]
        jz L_42a7c1
        push esi
        call dword ptr [target_list_prune_42a290]
        add esp, 0x4
    L_42a7c1:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x8
        jz L_42a903
        cmp eax, 0x9
        jz L_42a903
        fld dword ptr [esi + 0x84]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_42a7fa
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x84]
        fstp dword ptr [esi + 0x84]
    L_42a7fa:
        mov eax, dword ptr [esi + 0x3c]
        cmp eax, 0x6
        jz L_42a903
        cmp eax, 0x7
        jz L_42a903
        cmp eax, 0xd
        jz L_42a903
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x1
        jz L_42a829
        push esi
        call dword ptr [effect_timer_spawn_409dd0]
        add esp, 0x4
    L_42a829:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, 0x15
        ja L_42ac4e
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_42ac7c]
        cmp edx, 0
        je L_42a844
        cmp edx, 1
        je L_42ab94
        cmp edx, 2
        je L_42aa13
        cmp edx, 3
        je L_42ac21
        cmp edx, 4
        je L_42abf8
        cmp edx, 5
        je L_42ac4e
        int 3  // Sprungtabelle 0x42ac64 (6 Einträge), edx vorher geprüft
    L_42a844:
        push esi
        call dword ptr [kind_class_423db0]
        push 0x0
        push 0x0
        push esi
        mov ebp, eax
        call dword ptr [target_find_nearest_423260]
        mov ebx, eax
        add esp, 0x10
        test ebx, ebx
        jz L_42a8c6
        test ebp, ebp
        jnz L_42a903
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esi + 0x48]
        lea eax, dword ptr [ebx + 0x20]
        push ebp
        push eax
        push 0x15
        fstp dword ptr [esi + 0x48]
        mov ecx, dword ptr [edi + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        mov eax, 0x5
        lea edx, dword ptr [esi + 0xc]
        push 0x1
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov eax, dword ptr [esp + 0x3c]
        push edx
        push ebx
        push esi
        push eax
        call dword ptr [cmd_target_step_4241d0]
        mov ecx, dword ptr [ebx + 0x10]
        add esp, 0x24
        mov dword ptr [esi + 0x8], ecx
        mov dword ptr [esi + 0xe8], ebp
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42a8c6:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_42a910
        push eax
        call dword ptr [send_11a_49ad60]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_42a90d
        mov edx, dword ptr [edi + 0xc8]
        add eax, 0x20
        push ebx
        push eax
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        mov eax, 0x5
        add esp, 0x10
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xe8], ebx
    L_42a903:
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0xc
        ret
    L_42a90d:
        mov dword ptr [esi + 0x8], ebx
    L_42a910:
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esi + 0x48]
        mov eax, dword ptr [esi + 0xe8]
        xor ebx, ebx
        cmp eax, ebx
        fstp dword ptr [esi + 0x48]
        jz L_42a9cc
        mov ecx, dword ptr [edi + 0xc4]
        fld dword ptr [ecx + 0x1c]
        fsub dword ptr [eax]
        fld dword ptr [ecx + 0x20]
        fsub dword ptr [eax + 0x4]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c43c]
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_42a99f
    L_42a956:
        mov eax, dword ptr [edi + 0xc8]
        push 0x0
        push 0x0
        push 0x1d
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xe8], eax
        test eax, eax
        jnz L_42a991
        inc ebx
        cmp ebx, 0xa
        jc L_42a956
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42a991:
        mov ecx, dword ptr [edi + 0xc8]
        push 0x0
        push eax
        push 0x15
        push ecx
        jmp L_42a9f5
    L_42a99f:
        mov eax, 0x5
        push edi
        mov dword ptr [esi + 0x38], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42a9cc:
        mov edx, dword ptr [edi + 0xc8]
        push ebx
        push ebx
        push 0x1d
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xe8], eax
        test eax, eax
        jz L_42a9fd
        push 0x0
        push eax
        mov eax, dword ptr [edi + 0xc8]
        push 0x15
        push eax
    L_42a9f5:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_42a9fd:
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42aa13:
        test byte ptr [ebx + 0x34], 0x8
        jz L_42aa2c
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42aa2c:
        test dword ptr [esi + 0x28], 0x800000
        jz L_42aa6d
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x70]
        mov eax, 0x18
        push ebx
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        xor eax, eax
        push esi
        fstp dword ptr [esi + 0x70]
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0xc0], eax
        call dword ptr [unit_aim_nearest_42ad40]
        add esp, 0x8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42aa6d:
        mov eax, dword ptr [edi + 0xc4]
        lea ebp, dword ptr [ebx + 0x18]
        fld dword ptr [eax + 0x1c]
        fsub dword ptr [ebp]
        fld dword ptr [eax + 0x20]
        fsub dword ptr [ebx + 0x1c]
        fld dword ptr [eax + 0x24]
        fsub dword ptr [ebx + 0x20]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fcomp dword ptr ds:[0x55c404]
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_42ab62
        mov eax, 0x1
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x38], eax
        mov ecx, dword ptr [ebx + 0xc]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov ebx, eax
        xor ebp, ebp
        add esp, 0x4
        cmp ebx, ebp
        jz L_42ab47
        mov edx, dword ptr [ebx + 0xcc]
        push ebp
        push ebp
        push 0x1c17
        push edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax]
        push ebp
        mov dword ptr [esp + 0x24], ecx
        lea ecx, dword ptr [esp + 0x24]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [edi + 0xc8]
        mov eax, dword ptr [eax + 0x8]
        push 0x1f
        push edx
        mov dword ptr [esp + 0x38], eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0xcc]
        push ebp
        push ebp
        push 0x1c16
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax]
        push ebp
        mov dword ptr [esp + 0x44], ecx
        lea ecx, dword ptr [esp + 0x44]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x4c], edx
        mov edx, dword ptr [edi + 0xc8]
        mov eax, dword ptr [eax + 0x8]
        push 0x13
        push edx
        mov dword ptr [esp + 0x58], eax
        call dword ptr [input_dispatch]
        add esp, 0x40
    L_42ab47:
        mov eax, dword ptr [esi + 0x28]
        mov dword ptr [esi + 0x74], ebp
        or eax, 0x800000
        mov dword ptr [esi + 0x70], ebp
        mov dword ptr [esi + 0x28], eax
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0xc
        ret
    L_42ab62:
        xor eax, eax
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0xc0], eax
        push eax
        mov eax, dword ptr [edi + 0xc8]
        push ebp
        push 0x15
        push eax
        call dword ptr [input_dispatch]
        push ebp
        push esi
        call dword ptr [dispatch_by_mode64_429e90]
        add esp, 0x18
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42ab94:
        test byte ptr [ebx + 0x34], 0x8
        jz L_42abad
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42abad:
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        mov ecx, dword ptr [edi + 0xc8]
        push 0x0
        push 0x0
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        push 0x0
        push 0x0
        push esi
        call dword ptr [target_find_nearest_423260]
        add esp, 0x1c
        test eax, eax
        jz L_42a903
        lea edx, dword ptr [esi + 0xc]
        push ebp
        push edx
        push eax
        mov eax, dword ptr [esp + 0x34]
        push esi
        push eax
        call dword ptr [cmd_target_step_4241d0]
        add esp, 0x14
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42abf8:
        test byte ptr [ebx + 0x34], 0x8
        jz L_42ac11
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_42ac11:
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        pop edi
        pop esi
        pop ebp
        xor eax, eax
        pop ebx
        add esp, 0xc
        ret
    L_42ac21:
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x38], ebp
        mov eax, dword ptr [ebx + 0x14]
        test eax, eax
        jz L_42a903
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [ebx + 0x30]
        fst dword ptr [ebx + 0x30]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_42a903
    L_42ac4e:
        push edi
        call dword ptr [entry_pop_last_49afd0]
        add esp, 0x4
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    }
}
RE_HOOK(0x42a710, fn_42a710, "83 ec 0c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x86 (eingetragen in text_43.cpp, table_entry_set_86_4313e0), nur als
// Direktwert erreichbar. Ruft u. a. list_free_all, timer_delete, list_init, list_find_byte_e_488520; Texte
// "[AMBUSH_ZONES]_Error:_Specif", "[AMBUSH_ZONE]_Error:_Ambush_". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x431510
__declspec(naked) int __cdecl entry_86_message_431510(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x14
        push ebx
        mov ebx, dword ptr [esp + 0x24]
        push ebp
        mov ebp, dword ptr [esp + 0x20]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        cmp ebx, 0x1c14
        mov edi, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x28], edi
        ja L_43175f
        jz L_431750
        cmp ebx, 0x8
        ja L_43165b
        jz L_431602
        mov eax, ebx
        dec eax
        jz L_43156d
        dec eax
        jnz L_431772
        push edi
        call dword ptr [list_free_all]
        mov ecx, dword ptr [edi + 0x8]
        push ecx
        call dword ptr [timer_delete]
        add esp, 0x8
        jmp L_431772
    L_43156d:
        push edi
        call dword ptr [list_init]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0xb
        push edx
        call dword ptr [list_find_byte_e_488520]
        mov esi, eax
        add esp, 0xc
        test esi, esi
        jz L_4315eb
        mov edi, 0xf
    L_43158f:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_4315cd
        mov dword ptr [esp + 0x20], edi
        mov ecx, dword ptr [eax + 0x1c]
        add eax, 0x10
        mov dword ptr [esp + 0x1c], ecx
        push 0x0
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x14], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x18], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x14]
        push eax
        push 0x1c13
        push ebp
        mov dword ptr [esp + 0x28], edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4315cd:
        mov ecx, dword ptr ds:[0x5d20fc]
        push esi
        push ecx
        call dword ptr [next_same_byte_488560]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_43158f
        mov edi, dword ptr [esp + 0x28]
        mov ebx, dword ptr [esp + 0x30]
    L_4315eb:
        push 0x1
        push 0x0
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        add esp, 0x10
        mov dword ptr [edi + 0x8], eax
        jmp L_431772
    L_431602:
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_431772
        mov bl, 0x2
    L_431617:
        push esi
        call dword ptr [ambush_zone_update_431b00]
        mov al, byte ptr [esi + 0xc]
        add esp, 0x4
        test al, bl
        jz L_431642
        push esi
        call dword ptr [ambush_zone_check_431cd0]
        mov al, byte ptr [esi + 0xc]
        add esp, 0x4
        test al, 0x4
        jz L_431642
        push 0x1b
        push esi
        call dword ptr [ambush_zone_send_335_431d30]
        add esp, 0x8
    L_431642:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_431617
        mov ebx, dword ptr [esp + 0x30]
        jmp L_431772
    L_43165b:
        cmp ebx, 0x1c13
        jnz L_431772
        mov ebx, dword ptr [esp + 0x34]
        xor ebp, ebp
        cmp ebx, ebp
        jnz L_43167b
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43167b:
        mov eax, dword ptr [ebx + 0x10]
        mov edi, 0xf
        cmp eax, edi
        jbe L_431698
        push eax
        push 0x5636a4
        call dword ptr [bt_log]
        add esp, 0x8
        mov dword ptr [ebx + 0x10], edi
    L_431698:
        mov edx, dword ptr ds:[0x869d64]
        push 0x218
        push edx
        call dword ptr [heap_alloc]
        mov esi, eax
        add esp, 0x8
        cmp esi, ebp
        jz L_4317d8
        mov ecx, 0x86
        xor eax, eax
        mov edi, esi
        rep stosd
        lea eax, dword ptr [esi + 0x10]
        mov ecx, ebx
        mov edx, eax
        push eax
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [ebx + 0xc]
        mov dword ptr [esi + 0x1c], edx
        mov ecx, dword ptr [ebx + 0x10]
        mov dword ptr [esi + 0x28], ecx
        mov dword ptr [esi + 0xc], 0x1
        mov dword ptr [esi + 0x2c], ebp
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0x8
        cmp eax, ebp
        mov dword ptr [esi + 0x8], eax
        jnz L_431722
        push 0x56362c
        call dword ptr [bt_message]
        push esi
        call dword ptr [heap_free]
        add esp, 0x8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_431722:
        push esi
        mov dword ptr [esi + 0x30], ebp
        mov dword ptr [esi + 0x34], ebp
        mov dword ptr [esi + 0x20], 0x5bb1a2bc
        call dword ptr [ring_probe_431940]
        mov eax, dword ptr [esp + 0x2c]
        push esi
        push eax
        call dword ptr [list_push_front]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_431750:
        mov ecx, dword ptr [esp + 0x34]
        push ecx
        call dword ptr [list_delete]
        add esp, 0x4
        jmp L_431772
    L_43175f:
        mov eax, ebx
        sub eax, 0x1c15
        jz L_431854
        dec eax
        jz L_4317e2
        dec eax
        jz L_43179d
    L_431772:
        mov eax, dword ptr [esp + 0x34]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x44]
        mov edx, esp
        mov dword ptr [edx], ebx
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x38]
        push edx
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43179d:
        push edi
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4317d8
        mov ebx, dword ptr [esp + 0x34]
    L_4317ae:
        mov esi, dword ptr [eax + 0x2c]
        xor ecx, ecx
        test esi, esi
        jbe L_4317ca
        lea edx, dword ptr [eax + 0x38]
    L_4317ba:
        cmp dword ptr [edx], ebx
        jz L_43188c
        inc ecx
        add edx, 0x4
        cmp ecx, esi
        jc L_4317ba
    L_4317ca:
        push eax
        push edi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_4317ae
    L_4317d8:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_4317e2:
        push edi
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4317d8
        mov ebx, dword ptr [esp + 0x34]
    L_4317f3:
        mov esi, dword ptr [eax + 0x2c]
        xor ecx, ecx
        test esi, esi
        jbe L_43180b
        lea edx, dword ptr [eax + 0x38]
    L_4317ff:
        cmp dword ptr [edx], ebx
        jz L_431821
        inc ecx
        add edx, 0x4
        cmp ecx, esi
        jc L_4317ff
    L_43180b:
        push eax
        push edi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_4317f3
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_431821:
        mov esi, dword ptr [eax + 0x2c]
        mov edx, ecx
        dec esi
        cmp ecx, esi
        jnc L_431840
        lea ecx, dword ptr [eax + ecx*4 + 0x38]
    L_43182f:
        mov esi, dword ptr [ecx + 0x4]
        inc edx
        mov dword ptr [ecx], esi
        mov esi, dword ptr [eax + 0x2c]
        add ecx, 0x4
        dec esi
        cmp edx, esi
        jc L_43182f
    L_431840:
        mov ecx, dword ptr [eax + 0x2c]
        dec ecx
        mov dword ptr [eax + 0x2c], ecx
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_431854:
        mov esi, dword ptr [esp + 0x34]
        push esi
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_43186d
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    L_43186d:
        add eax, 0x20
        push eax
        push edi
        call dword ptr [nearest_flagged_in_list_4318a0]
        add esp, 0x8
        test eax, eax
        jz L_43188c
        mov ecx, dword ptr [eax + 0x2c]
        mov dword ptr [eax + ecx*4 + 0x38], esi
        mov ecx, dword ptr [eax + 0x2c]
        inc ecx
        mov dword ptr [eax + 0x2c], ecx
    L_43188c:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x14
        ret
    }
}
RE_HOOK(0x431510, entry_86_message_431510, "83 ec 14 53 8b 5c 24 24");
