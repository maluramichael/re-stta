// Nachbauten aus Welle 24, Paket 7 (0x49b920 bis 0x4c2db0): Rückrufe, die nur als Direktwert vorkommen
// (meist Nachrichtenfunktionen von Tabelleneinträgen), alle als naked asm 1:1 aus dem Listing. Beleg ghidra/dump.py
// <adresse>.
#include "re.h"

#include <windows.h>

#include <cstdint>
#include "switch_tables.h"

namespace {
auto* const locale_get_string = re::orig<const char* __cdecl(int)>(0x401730);
auto* const locale_get_string_offset = re::orig<const char* __cdecl(int base, int offset)>(0x401740);
auto* const sub_402450 = re::orig<void* __cdecl()>(0x402450);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const names_lists_create_403610 =
    re::orig<void* __cdecl(int p1, int p2, void* p3, uint8_t* p4, int p5, int count)>(0x403610);
auto* const names_lists_free_403730 = re::orig<int __cdecl(void* s)>(0x403730);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const chain_405570 = re::orig<int __cdecl(int)>(0x405570);
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const pow_slots_alloc_458780 = re::orig<int __cdecl(int* pp, unsigned count)>(0x458780);
auto* const pow_slots_call_458ff0_458830 = re::orig<int __cdecl(int* p, unsigned n)>(0x458830);
auto* const pow_slots_call_459260_458870 = re::orig<int __cdecl(int* p, unsigned n)>(0x458870);
auto* const free_array_4588f0 = re::orig<int __cdecl(void** pp, uint32_t n)>(0x4588f0);
auto* const flags_clear_all_458940 = re::orig<void __cdecl(uint8_t* a, uint32_t n, uint32_t* out)>(0x458940);
auto* const input_dispatch_14_479fe0 = re::orig<int __cdecl(uint32_t)>(0x479fe0);
auto* const input_dispatch_16_47a150 = re::orig<int __cdecl(int a, int b)>(0x47a150);
auto* const input_dispatch_17_47a170 = re::orig<int __cdecl(int a)>(0x47a170);
auto* const call_47a170_47a510 = re::orig<int __cdecl(int a)>(0x47a510);
auto* const min_dist_4811e0 = re::orig<float __cdecl()>(0x4811e0);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, const char*)>(0x488110);
auto* const find_entry_containing_point_488dc0 = re::orig<void* __cdecl(void*, int)>(0x488dc0);
auto* const find_node_with_marked_488f40 = re::orig<void* __cdecl(void* node, void* mark, const float* pt)>(0x488f40);
auto* const ground_height_objects_488fd0 = re::orig<int __cdecl(int, void*, int, float*, float*, int)>(0x488fd0);
auto* const list_first_48ae90 = re::orig<void* __cdecl(void* h)>(0x48ae90);
auto* const list_next_48aea0 = re::orig<void* __cdecl(void*, void*)>(0x48aea0);
auto* const list_append_all_at30_48aef0 = re::orig<void* __cdecl(void*, void*)>(0x48aef0);
auto* const list_foreach_others_48d950 = re::orig<int __cdecl(void*, int, void*, void*)>(0x48d950);
auto* const store_prog_direction_48e910 = re::orig<int __cdecl(int a, const char* name)>(0x48e910);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const align_prog_to_entry_48edf0 = re::orig<int __cdecl(int target, const char* name)>(0x48edf0);
auto* const prog_sync_from_prog0_48ef10 = re::orig<int __cdecl(int target, int name)>(0x48ef10);
auto* const progs_assign_units_48f270 = re::orig<void __cdecl(int target, uint8_t* squad)>(0x48f270);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const dispatch_f15_493a60 = re::orig<int __cdecl()>(0x493a60);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(uint32_t, const int*, const int*, const int*, int)>(0x4948e0);
auto* const list_set_flag1_5b7edc_494a90 = re::orig<void* __cdecl(int)>(0x494a90);
auto* const list_remove_by_key_494b10 = re::orig<int __cdecl(int)>(0x494b10);
auto* const unit_count_flag_filter_497ba0 = re::orig<int __cdecl(int, uint32_t, uint32_t)>(0x497ba0);
auto* const send_125_49ab80 = re::orig<int __cdecl(int, int, int)>(0x49ab80);
auto* const send_127_49ad10 = re::orig<int __cdecl(int, int, int, int, int)>(0x49ad10);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const dispatch_113_49ade0 = re::orig<int __cdecl(int, int)>(0x49ade0);
auto* const frame_seconds_snapshot_49bdd0 = re::orig<void __cdecl()>(0x49bdd0);
auto* const time_step_5b463c_49bdf0 = re::orig<int __cdecl()>(0x49bdf0);
auto* const orthonormalize_axes_49bed0 = re::orig<int __cdecl(int unused, void* p)>(0x49bed0);
auto* const unit_steer_velocity_49c040 = re::orig<void __cdecl(int a, void* obj, float* target)>(0x49c040);
auto* const unit_vec_from_dir_49c140 = re::orig<void __cdecl(void*, float*)>(0x49c140);
auto* const object_set_heading_49c470 = re::orig<void __cdecl(void* obj, float* h)>(0x49c470);
auto* const object_heading_from_velocity_49c650 = re::orig<void __cdecl(uint8_t* o)>(0x49c650);
auto* const vec3_decay_length_49c690 = re::orig<void __cdecl(void*)>(0x49c690);
auto* const object_steer_avoid_49cc60 = re::orig<int __cdecl(int /*ctx*/, void* /*obj*/, float* /*acc*/)>(0x49cc60);
auto* const node_list_rebuild_49cef0 = re::orig<int __cdecl(int* self, int p2, int p3, int p4, int* p5)>(0x49cef0);
auto* const object_apply_motion_command_49cfd0 = re::orig<void __cdecl(uint8_t* o, uint8_t* c)>(0x49cfd0);
auto* const object_follow_route_ahead_49d180 =
    re::orig<int __cdecl(int* route, int unit, void* list, void* node, int ahead, int check)>(0x49d180);
auto* const object_step_to_best_link_49d500 =
    re::orig<int __cdecl(int* /*route*/, void* /*node*/, float /*scale*/)>(0x49d500);
auto* const obj9c_flag_one_or_three_49d6c0 = re::orig<int __cdecl(void* p)>(0x49d6c0);
auto* const obj9c_has_flag_80000000_49d6f0 = re::orig<int __cdecl(void* p)>(0x49d6f0);
auto* const store_frame_time_49ea60 = re::orig<int __cdecl()>(0x49ea60);
auto* const time_step_5cee0c_49ea90 = re::orig<int __cdecl()>(0x49ea90);
auto* const vec3_unit_z_49eb70 = re::orig<float* __cdecl(int, int, int, int, float* v)>(0x49eb70);
auto* const fn_49fc60 =
    re::orig<int __cdecl(void*, int, int, int, void*, void*, void*, void*, void*, int*, int)>(0x49fc60);
auto* const list_acquire_node_a0_4a0560 = re::orig<void* __cdecl(void* p)>(0x4a0560);
auto* const node_requeue_into_14_4a05c0 = re::orig<int __cdecl(void* a, void* b)>(0x4a05c0);
auto* const anim_list_step_4a07c0 = re::orig<int __cdecl(void* p, uint32_t* out)>(0x4a07c0);
auto* const vehicle_set_node_4a0bf0 = re::orig<void __cdecl(int, int v, int node)>(0x4a0bf0);
auto* const spline_draw_4a3780 = re::orig<void __cdecl(void* /*ctx*/, int /*unused*/, void* /*obj*/)>(0x4a3780);
auto* const list_move_front_14_4a4350 = re::orig<int __cdecl(void* a, void* b)>(0x4a4350);
auto* const trail_points_update_4a4370 = re::orig<void __cdecl(uint8_t* p, float dt)>(0x4a4370);
auto* const node_add_pos_pair_4a46f0 = re::orig<int __cdecl(void*, const int*, const int*)>(0x4a46f0);
auto* const marker_obj_create_4a4800 = re::orig<void __cdecl(void* self, void* src, const int* pos)>(0x4a4800);
auto* const float_pair_step_4a5660 = re::orig<void __cdecl(void*, const float*, int)>(0x4a5660);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const command_buttons_update_4a98f0 = re::orig<void __cdecl()>(0x4a98f0);
auto* const slots_refresh_4ab0c0 = re::orig<void __cdecl(int, void* owner, void* p)>(0x4ab0c0);
auto* const entry_flag1_or_minus1_4ab320 = re::orig<int __cdecl(void* p)>(0x4ab320);
auto* const panel_slots_refresh_4ab3c0 = re::orig<int __cdecl(int, int, uint8_t* p)>(0x4ab3c0);
auto* const panel_slot_buttons_update_4ab6f0 =
    re::orig<void __cdecl(int /*a1*/, int /*a2*/, void* /*panel*/)>(0x4ab6f0);
auto* const slot_icons_submit_4abdb0 = re::orig<void __cdecl(int surf, int panel)>(0x4abdb0);
auto* const panel_draw_slot_icons_4abe30 =
    re::orig<void __cdecl(int /*dev*/, void* /*panel*/, int /*a3*/, float /*x*/, float /*y*/)>(0x4abe30);
auto* const slot_entry_draw_4ac7a0 = re::orig<void __cdecl(int surf, int panel, int* color)>(0x4ac7a0);
auto* const slot_fade_quad_4ac960 = re::orig<void __cdecl(int dev, void* p)>(0x4ac960);
auto* const slots_draw_all_4acc00 = re::orig<void __cdecl(int dev, void* p)>(0x4acc00);
auto* const draw_quad_offset_4accf0 = re::orig<void __cdecl(int, int, int, int, int, int)>(0x4accf0);
auto* const slots_dispatch_6_plus_1_4ace30 = re::orig<int __cdecl(void* p, int n, int msg)>(0x4ace30);
auto* const rects_update_screen_4ad1f0 = re::orig<int __cdecl(void* p)>(0x4ad1f0);
auto* const panel_build_4ad2a0 = re::orig<int __cdecl(void* self, int parent)>(0x4ad2a0);
auto* const panel_init_1644_4ad520 = re::orig<int __cdecl(uint8_t* p, int parent)>(0x4ad520);
auto* const panel_init_obj_slots_4ad880 = re::orig<void __cdecl(void* p, void* parent)>(0x4ad880);
auto* const panel_slots_init_4ada40 = re::orig<uint32_t __cdecl(void* a, int b)>(0x4ada40);
auto* const draw_rotated_quad_4adbc0 =
    re::orig<void __cdecl(int dev, int img, float x, float y, float angle, float scale)>(0x4adbc0);
auto* const send_72b_4add70 = re::orig<int __cdecl(const char*, int)>(0x4add70);
auto* const fieldf70_clear_4addf0 = re::orig<void* __cdecl(void* p)>(0x4addf0);
auto* const owner_set_mode_f70_4ade10 = re::orig<int __cdecl(int)>(0x4ade10);
auto* const owner_flag28_bit7_4adea0 = re::orig<int __cdecl(int)>(0x4adea0);
auto* const owner_flag28_bit8_4aded0 = re::orig<int __cdecl(int)>(0x4aded0);
auto* const set_switch_4ae020 = re::orig<int __cdecl(int idx)>(0x4ae020);
auto* const dispatch_737_d15_4ae0e0 = re::orig<int __cdecl(int)>(0x4ae0e0);
auto* const dispatch_738_then_723_4ae120 = re::orig<int __cdecl(int)>(0x4ae120);
auto* const dispatch_739_then_723_4ae140 = re::orig<int __cdecl(int)>(0x4ae140);
auto* const dispatch_73a_then_723_4ae1c0 = re::orig<int __cdecl(int a)>(0x4ae1c0);
auto* const owner_flag28_set_send_733_4ae210 = re::orig<int __cdecl()>(0x4ae210);
auto* const owner_slots_flag400_set_4ae240 = re::orig<int __cdecl()>(0x4ae240);
auto* const send_11a_field40_4ae370 = re::orig<uint8_t* __cdecl(void*)>(0x4ae370);
auto* const send_11a_if_cc_4ae390 = re::orig<int __cdecl(void* p)>(0x4ae390);
auto* const owner_flags28_bit24_4ae3c0 = re::orig<uint32_t __cdecl(uint32_t* out)>(0x4ae3c0);
auto* const owner_flags28_bit23_4ae3f0 = re::orig<uint32_t __cdecl(uint32_t* out)>(0x4ae3f0);
auto* const renderer_view_reset_4aebb0 = re::orig<int __cdecl(int, int, int)>(0x4aebb0);
auto* const entry_kind_check_4aeca0 = re::orig<int __cdecl(void*)>(0x4aeca0);
auto* const locale_text_1a7 = re::orig<const char* __cdecl(int)>(0x4aed10);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const table_592488_entry = re::orig<int __cdecl(int)>(0x4b0040);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const slot_by_field40_from_24_4b03e0 = re::orig<int __cdecl(int, int)>(0x4b03e0);
auto* const slots_swap_best_count6_all_4b0850 = re::orig<int __cdecl(int)>(0x4b0850);
auto* const slot_default_ac_4b1650 = re::orig<int __cdecl(int)>(0x4b1650);
auto* const computer_state3_send_353_4b2d30 = re::orig<int __cdecl()>(0x4b2d30);
auto* const spawn_three_troopers_4b2db0 = re::orig<int __cdecl(int, float* pos, int* ids, int* objs)>(0x4b2db0);
auto* const c1m3_state_update_4b3ba0 = re::orig<int __cdecl(int a, void* p)>(0x4b3ba0);
auto* const fn_4b3d30 = re::orig<int __cdecl(int a, void* pv, int ev)>(0x4b3d30);
auto* const c1m3_create_in_game_units_4b4070 = re::orig<int __cdecl(void* p)>(0x4b4070);
auto* const c1m3_find_special_units_4b41a0 = re::orig<void __cdecl(void* p)>(0x4b41a0);
auto* const c1m3_init_event_icons_4b4270 = re::orig<void __cdecl(void* obj)>(0x4b4270);
auto* const list_slots_init_4b4330 = re::orig<uint32_t __cdecl(void* p)>(0x4b4330);
auto* const slot_clear_by_key_4b43c0 = re::orig<int __cdecl(void* p, int key)>(0x4b43c0);
auto* const c1m3_set_retrieval_zone_4b4410 = re::orig<int __cdecl(void* a)>(0x4b4410);
auto* const find_slot_tablecc_4b4460 = re::orig<int __cdecl(void* p, int value)>(0x4b4460);
auto* const c1m3_begin_camp_fire_scene_4b4490 = re::orig<int __cdecl(int a, uint8_t* p)>(0x4b4490);
auto* const field70_set_reciprocal_timer4_4b4bc0 = re::orig<void __cdecl(void* p)>(0x4b4bc0);
auto* const c1m3_timer_reset_4b4e90 = re::orig<int __cdecl(int a, void* p)>(0x4b4e90);
auto* const c1m3_halt_mission_4b4f10 = re::orig<int __cdecl(void* p)>(0x4b4f10);
auto* const timer_random_effect_near_5b7f18_4b4f60 = re::orig<int __cdecl(int a, uint8_t* p)>(0x4b4f60);
auto* const select_first_one_4b6550 = re::orig<int __cdecl(void* p)>(0x4b6550);
auto* const check_player_unit_set_state_4b6580 = re::orig<int __cdecl(void* p)>(0x4b6580);
auto* const mitransport_reset_4b6620 = re::orig<int __cdecl(void* a, int b)>(0x4b6620);
auto* const load_truck_sprites_4b66b0 = re::orig<int __cdecl(void* p)>(0x4b66b0);
auto* const billboard_quad_draw_4b67e0 = re::orig<void __cdecl(void* obj)>(0x4b67e0);
auto* const mission_transports_launch_4b6a60 = re::orig<int __cdecl(int, void* p)>(0x4b6a60);
auto* const foreach_others_79c0_4b6c90 = re::orig<int __cdecl(void* a, int b)>(0x4b6c90);
auto* const dispatch_113_create_6_objects_4b7dc0 = re::orig<int __cdecl(void* obj)>(0x4b7dc0);
auto* const computer_state2_send_35b_4b8030 = re::orig<int __cdecl()>(0x4b8030);
auto* const dispatch_113_computer_4b80b0 = re::orig<int __cdecl()>(0x4b80b0);
auto* const computer_state2_send_342_4b8180 = re::orig<int __cdecl()>(0x4b8180);
auto* const state2_clear_flags_4b8200 = re::orig<int __cdecl(int, void* b)>(0x4b8200);
auto* const foreach_others_79c0_4b8260 = re::orig<int __cdecl(void* a, int b)>(0x4b8260);
auto* const c2m6_state_update_4b9270 = re::orig<int __cdecl(int a, void* p)>(0x4b9270);
auto* const c2m6_trigger_event_4b95c0 = re::orig<int __cdecl(int, void*, uint32_t)>(0x4b95c0);
auto* const c2m6_create_in_game_units_4b9bb0 = re::orig<int __cdecl(void* p)>(0x4b9bb0);
auto* const c2m6_find_special_units_4b9be0 = re::orig<int __cdecl(int a)>(0x4b9be0);
auto* const c2m6_init_event_icons_4b9dc0 = re::orig<int __cdecl(void* obj)>(0x4b9dc0);
auto* const list_entries_c0_c4_4b9e40 = re::orig<int __cdecl(void* a)>(0x4b9e40);
auto* const c2m6_set_retrieval_zone_4b9ec0 = re::orig<int __cdecl(void* a)>(0x4b9ec0);
auto* const clear_fields_110_4b9f10 = re::orig<void* __cdecl(void* p)>(0x4b9f10);
auto* const field110_clear_4b9f30 = re::orig<void* __cdecl(void* p)>(0x4b9f30);
auto* const field70_set_reciprocal_timer1_4b9f50 = re::orig<void __cdecl(void* p)>(0x4b9f50);
auto* const c2m6_start_fire_ball_4ba290 = re::orig<int __cdecl(int a, void* p)>(0x4ba290);
auto* const c2m6_fire_ball_update_4ba3a0 = re::orig<int __cdecl(int a, void* p)>(0x4ba3a0);
auto* const c2m6_activate_unit_e8_f4_4ba720 = re::orig<int __cdecl(void* p)>(0x4ba720);
auto* const c2m6_activate_unit_ec_f8_4ba780 = re::orig<int __cdecl(void* p)>(0x4ba780);
auto* const c2m6_activate_unit_f0_fc_4ba7e0 = re::orig<int __cdecl(void* p)>(0x4ba7e0);
auto* const c2m6_resurrect_targets_4ba930 = re::orig<int __cdecl(int, void* b)>(0x4ba930);
auto* const c2m6_halt_mission_4baa40 = re::orig<void* __cdecl(void* p)>(0x4baa40);
auto* const msgs_1914_1915_4baa80 = re::orig<int __cdecl(void*, int)>(0x4baa80);
auto* const c2m3_shield_flag8_set_4bcc50 = re::orig<int __cdecl()>(0x4bcc50);
auto* const dgate_foreach_cb4d4c70_4bcc90 = re::orig<int __cdecl()>(0x4bcc90);
auto* const dgate_foreach_cb4d4c10_4bccd0 = re::orig<int __cdecl()>(0x4bccd0);
auto* const check_player_unit_set_state_1f4_4bcd10 = re::orig<int __cdecl(void* p)>(0x4bcd10);
auto* const c2m3_create_dome_4bcdb0 = re::orig<int __cdecl(void* p)>(0x4bcdb0);
auto* const pulse_value_134_4bcf50 = re::orig<int __cdecl(void* p)>(0x4bcf50);
auto* const clear_and_flag40_4bd060 = re::orig<void* __cdecl(void* p)>(0x4bd060);
auto* const computer_collect_bugholes_4bd080 = re::orig<int __cdecl(void* p)>(0x4bd080);
auto* const handles_notify_4bd130 = re::orig<unsigned __cdecl(void* p)>(0x4bd130);
auto* const oscillate_values_4bd1a0 = re::orig<void __cdecl(void* p)>(0x4bd1a0);
auto* const effects_at_point_5705a0_4bd230 = re::orig<int __cdecl(uint8_t* o, int idx, uint32_t s)>(0x4bd230);
auto* const create_bishop_unit_4bd6e0 = re::orig<int __cdecl(void* p)>(0x4bd6e0);
auto* const send_target_sequence_4bd780 = re::orig<int __cdecl(void* p, float* a, float* b)>(0x4bd780);
auto* const sound_effect_groups_fill_4bd840 = re::orig<void __cdecl(void* p)>(0x4bd840);
auto* const grid_visit_cells_radius150_4bdb70 = re::orig<int __cdecl(const float* pos)>(0x4bdb70);
auto* const mission_create_units_bishop_4bf560 = re::orig<int __cdecl(uint8_t* p)>(0x4bf560);
auto* const mission_create_warriors_bsw_4bf910 = re::orig<int __cdecl(uint8_t* p)>(0x4bf910);
auto* const c2m5_request_selected_volunteer_4bfc60 = re::orig<int __cdecl(void* self)>(0x4bfc60);
auto* const linked_flags_clear_4bfee0 = re::orig<int __cdecl(int, void* b)>(0x4bfee0);
auto* const mission_setup_computer_bishop_4c2160 = re::orig<void __cdecl(void* /*mission*/)>(0x4c2160);
auto* const c2m7_num_zombies_4c2780 = re::orig<int __cdecl(void* p)>(0x4c2780);
auto* const send_target_sequence_4c2960 = re::orig<int __cdecl(void* p, float* a, float* b)>(0x4c2960);
auto* const c2m7_possess_toggle_4c2a20 = re::orig<int __cdecl(void* p, int id, int flag)>(0x4c2a20);
auto* const c2m7_possess_bishop_4c2aa0 = re::orig<int __cdecl(void* p, int flag)>(0x4c2aa0);
auto* const scientists_boat_create_clear_flags_4c2b30 = re::orig<int __cdecl(void* p)>(0x4c2b30);
auto* const scientists_boat_create_4c2bc0 = re::orig<int __cdecl(void* p)>(0x4c2bc0);
auto* const c2m4_scientists_boat_init_4c2c30 = re::orig<int __cdecl(uint8_t* p)>(0x4c2c30);
auto* const set_state_2_clear_flag_4c2d20 = re::orig<int __cdecl(int, void* p)>(0x4c2d20);
auto* const c2m4_fire_effect_groups_fill_4c4150 = re::orig<void __cdecl(void* p)>(0x4c4150);
auto* const c2m4_derrick_timers_tick_4c43a0 = re::orig<void __cdecl(void* p)>(0x4c43a0);
auto* const clear_flags_18_send_272_4c45f0 = re::orig<int __cdecl(int, void* o)>(0x4c45f0);
auto* const c2m2_hide_objects_visit_grid_4c4650 = re::orig<int __cdecl(int a)>(0x4c4650);
auto* const unit_check_11b_count_4c4a50 = re::orig<int __cdecl(void* p)>(0x4c4a50);
auto* const derrick_swing_arms_create_4c4b00 = re::orig<int __cdecl(void* p)>(0x4c4b00);
auto* const spw_slots6_free_4c4c00 = re::orig<int __cdecl(uint8_t* p)>(0x4c4c00);
auto* const oilworkers_boat_create_114_4c4c30 = re::orig<int __cdecl(void* p)>(0x4c4c30);
auto* const oilworkers_boat_create_118_4c4c90 = re::orig<int __cdecl(void* p)>(0x4c4c90);
auto* const c2m4_oil_workers_boat_init_4c4cf0 = re::orig<int __cdecl(uint8_t* p)>(0x4c4cf0);
auto* const c2m2_nuked_setup_4c4d50 = re::orig<void* __cdecl(void* p)>(0x4c4d50);
auto* const count_units_74_75_4c4e90 = re::orig<int __cdecl(void* p)>(0x4c4e90);
auto* const c2m2_laser01_flag4_4c4ee0 = re::orig<void* __cdecl(void* p)>(0x4c4ee0);
auto* const effect_alpha_smoke_create_4c4f70 = re::orig<void* __cdecl(void* p)>(0x4c4f70);
auto* const create_effect_1c13_4c5120 = re::orig<int __cdecl(void* a, uint32_t* v, int idx)>(0x4c5120);
auto* const message_queue_clear_slot_1c14_4c5210 = re::orig<void __cdecl(void* a, int i)>(0x4c5210);
auto* const set_state_2_clear_flag_4c5250 = re::orig<int __cdecl(int, void* p)>(0x4c5250);
auto* const send_cmd_35fff_4cdac0 = re::orig<int __cdecl(int, int, int)>(0x4cdac0);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ed8_get = re::orig<int __cdecl()>(0x4eff50);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7e94_get = re::orig<int __cdecl()>(0x4f0000);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7ed0_get = re::orig<void* __cdecl()>(0x4f0040);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7ff0_get = re::orig<int __cdecl()>(0x4f00c0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const send_126_244_4f0c30 = re::orig<int __cdecl(int a)>(0x4f0c30);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const node_foreach_others_set_flag31_4f15d0 = re::orig<int __cdecl(int, int)>(0x4f15d0);
auto* const grid_visit_collect_4f1610 = re::orig<int __cdecl(const float*, float, uint32_t, uint32_t, int)>(0x4f1610);
auto* const bug_holes_collect_5b8374_4f1860 = re::orig<int __cdecl()>(0x4f1860);
auto* const camera_control_setup_4f18b0 =
    re::orig<int __cdecl(const void*, const void*, const void*, const void*, uint32_t)>(0x4f18b0);
auto* const camera_control_end_4f1bc0 = re::orig<int __cdecl()>(0x4f1bc0);
auto* const camera_control_update_4f1c20 = re::orig<int __cdecl()>(0x4f1c20);
auto* const global_5b859c_addr = re::orig<void* __cdecl()>(0x4f1e20);
auto* const unit_slot_assign_4f1fa0 = re::orig<int __cdecl(void*)>(0x4f1fa0);
auto* const counter_below_field_9c_4f22a0 = re::orig<int __cdecl()>(0x4f22a0);
auto* const field_9c_minus_counter_clamped_4f22c0 = re::orig<int __cdecl()>(0x4f22c0);
auto* const global_5b7e90_set_field_410_4f22f0 = re::orig<uint8_t* __cdecl()>(0x4f22f0);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const sound_stream_close_then_play_8_4f2350 = re::orig<int __cdecl()>(0x4f2350);
auto* const set_string_copy_4f25b0 = re::orig<char* __cdecl(int)>(0x4f25b0);
auto* const table_add_entry_4f2a80 = re::orig<int __cdecl(int, int, int)>(0x4f2a80);
auto* const table_value_not_positive_4f2cc0 = re::orig<int __cdecl(int)>(0x4f2cc0);
auto* const table_entry_flag4_set_4f2d00 = re::orig<int __cdecl(int)>(0x4f2d00);
auto* const table_entry_deactivate_4f2da0 = re::orig<int __cdecl(int)>(0x4f2da0);
auto* const missioncont_unlock_rzone_4f3180 = re::orig<int __cdecl(int)>(0x4f3180);
auto* const misscont_lock_rzone_4f3290 = re::orig<void __cdecl(uint8_t*)>(0x4f3290);
auto* const table_set_flag80_4f33e0 = re::orig<int __cdecl(int)>(0x4f33e0);
auto* const units_flag_800000_dispatch_4f3840 = re::orig<int __cdecl(int, int a2, int a3)>(0x4f3840);
auto* const global_5b7e84_get = re::orig<int __cdecl()>(0x4f3a30);
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const sound_table_597c80_by_mask_4f4550 = re::orig<int __cdecl(uint32_t)>(0x4f4550);
auto* const sample_free_by_mask_4f4590 = re::orig<void __cdecl(uint32_t)>(0x4f4590);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_buffer_get = re::orig<int __cdecl()>(0x4f4f20);
auto* const sound_init_block_4f4f40 = re::orig<int* __cdecl(int)>(0x4f4f40);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_stream_play_4f5260 = re::orig<int __cdecl(int)>(0x4f5260);
auto* const sound_say_channel_4f5350 = re::orig<int __cdecl(int a, int b, int c)>(0x4f5350);
auto* const sound_set_entry_value_4f5410 = re::orig<int __cdecl(int, int)>(0x4f5410);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const send_b16_via_5b7f00_4f59c0 = re::orig<int __cdecl()>(0x4f59c0);
auto* const list_entry_add_flags_400_4f78f0 = re::orig<int __cdecl(int)>(0x4f78f0);
auto* const list_entry_add_4f9b40 = re::orig<int __cdecl(void*, int, int, uint32_t, uint32_t, int)>(0x4f9b40);
auto* const list_delete_by_key_4f9c20 = re::orig<int __cdecl(int)>(0x4f9c20);
auto* const list_entry_set_flag20_4f9c70 = re::orig<int __cdecl(int)>(0x4f9c70);
auto* const list_entry_clear_flag20_4f9c90 = re::orig<int __cdecl(int)>(0x4f9c90);
auto* const list_entry_set_flag200_4f9cb0 = re::orig<int __cdecl(int, int)>(0x4f9cb0);
auto* const set_view_params_4f9ce0 = re::orig<int __cdecl(int, int, int, int, int)>(0x4f9ce0);
auto* const send_b1d_via_5b7efc_4f9d90 = re::orig<int __cdecl()>(0x4f9d90);
auto* const send_b1e_via_5b7efc_4f9db0 = re::orig<int __cdecl()>(0x4f9db0);
auto* const sound_get_volume_4f9dd0 = re::orig<double __cdecl()>(0x4f9dd0);
auto* const send_b23_then_b1f_1_4f9e00 = re::orig<int __cdecl()>(0x4f9e00);
auto* const send_b24_then_b1f_0_4f9e40 = re::orig<int __cdecl()>(0x4f9e40);
auto* const send_b27_then_b1c_4f9e80 = re::orig<int __cdecl(int a, int b)>(0x4f9e80);
auto* const send_b28_then_b1e_4f9eb0 = re::orig<void __cdecl(int v)>(0x4f9eb0);
auto* const sample_fade_step_4fa8b0 = re::orig<void __cdecl(uint8_t* p)>(0x4fa8b0);
auto* const heap_free_field8_4fa920 = re::orig<int __cdecl(void* p)>(0x4fa920);
auto* const height_raise_z_4fc030 = re::orig<void __cdecl(float*)>(0x4fc030);
auto* const sound_play_random_near_camera_4fe810 = re::orig<int __cdecl(uint8_t* p)>(0x4fe810);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const scripted_sequence_load_51ad50 = re::orig<uint8_t* __cdecl(const char* path)>(0x51ad50);
auto* const free_entries_and_self_51b960 = re::orig<int __cdecl(void*)>(0x51b960);
auto* const table_instance_new_1f_51ba50 = re::orig<int __cdecl(int, int, int)>(0x51ba50);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const field30_exchangef_51cbf0 = re::orig<float __cdecl(void*, int)>(0x51cbf0);
auto* const send_msg2_530c50 = re::orig<int __cdecl(void*)>(0x530c50);
auto* const send_1713_530c70 = re::orig<int __cdecl(int, int)>(0x530c70);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const heap_alloc = re::orig<void* __cdecl(void*, int)>(0x532310);
auto* const table280_bit7_533480 = re::orig<int __cdecl(void*, uint32_t)>(0x533480);
auto* const input_device_at = re::orig<uint32_t* __cdecl(int)>(0x5337a0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const view_node_release_535950 = re::orig<int __cdecl(uint8_t* p)>(0x535950);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const node_delete_535cc0 = re::orig<int __cdecl(void*)>(0x535cc0);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const ref_block_new_537910 = re::orig<void* __cdecl(void*, int)>(0x537910);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const message_deliver_children_537d10 = re::orig<int __cdecl(void* obj, int* msg, int a, int b, int c)>(0x537d10);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const string_draw_5386a0 = re::orig<int __cdecl(int, int, const char*, float, float, float, uint32_t)>(0x5386a0);
auto* const string_draw_minus_width_538730 =
    re::orig<int __cdecl(int, int, int, float, float, float, uint32_t)>(0x538730);
auto* const list_d0_add_entry_538f00 =
    re::orig<void* __cdecl(int, int, const int*, int, int, int, const int*, uint32_t)>(0x538f00);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const object_remove_by_key_5391e0 = re::orig<int __cdecl(int)>(0x5391e0);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(int, int)>(0x53a010);
auto* const quad_submit_53a900 = re::orig<int __cdecl(int, void*, int, int, int, int)>(0x53a900);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_free_all = re::orig<int __cdecl(void* list)>(0x53bf50);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_remove = re::orig<void __cdecl(void* node)>(0x53c030);
auto* const list_push_front = re::orig<int __cdecl(void*, void*)>(0x53c0c0);
auto* const list_push_back = re::orig<void __cdecl(void* list, void* node)>(0x53c0e0);
auto* const list_take_first = re::orig<void* __cdecl(void*)>(0x53c100);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const vec3_rotate_toward_53c3e0 = re::orig<void __cdecl(const float*, const float*, float, float*)>(0x53c3e0);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const vec3_normalize_to_53cac0 = re::orig<float __cdecl(const float*, float*)>(0x53cac0);
auto* const vec4_normalize_53cd80 = re::orig<void __cdecl(float*)>(0x53cd80);
auto* const quat_rotate_vec3_53d050 = re::orig<float* __cdecl(const float*, const float*, float*)>(0x53d050);
auto* const light_entry_add_53ed30 = re::orig<void* __cdecl(int, const uint32_t*, float, uint32_t, int, int)>(0x53ed30);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const strcpy_5453b0 = re::orig<void* __cdecl(void*, const char*)>(0x5453b0);
auto* const fill_bytes_backward_5455a0 = re::orig<void* __cdecl(void*, int, int)>(0x5455a0);
auto* const memcmp_5455d0 = re::orig<int __cdecl(const uint8_t* a, const uint8_t* b, uint32_t n)>(0x5455d0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const tree_find_by_key_field_ec_54a410 = re::orig<void* __cdecl(void*, const char*)>(0x54a410);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const obj_nearest_by_name8_54ad00 = re::orig<int __cdecl(int, const char*, const float*, void**)>(0x54ad00);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
}  // namespace

// Nachrichtenfunktion des Tabelleneintrags 0x88 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. unit_vec_from_dir_49c140, message_on_2_release_notify_538140,
// frame_seconds_snapshot_49bdd0, time_step_5b463c_49bdf0; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x49b920
__declspec(naked) int __cdecl entry_88_message_49b920(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov edx, dword ptr [esp + 0xc]
        sub esp, 0x64
        mov ecx, dword ptr [eax + 0x2c]
        lea eax, dword ptr [edx - 0x1]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x84]
        cmp eax, 0x1a
        ja L_49ba25
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_49bdac]
        cmp ecx, 0
        je L_49bbf3
        cmp ecx, 1
        je L_49bd66
        cmp ecx, 2
        je L_49b988
        cmp ecx, 3
        je L_49ba60
        cmp ecx, 4
        je L_49baba
        cmp ecx, 5
        je L_49b957
        cmp ecx, 6
        je L_49bd7a
        cmp ecx, 7
        je L_49bbc6
        cmp ecx, 8
        je L_49bae2
        cmp ecx, 9
        je L_49ba25
        int 3  // Sprungtabelle 0x49bd84 (10 Einträge), ecx vorher geprüft
    L_49b957:
        mov edx, dword ptr [esi]
        xor ebx, ebx
        mov dword ptr [edx + 0x3c], ebx
        mov eax, dword ptr [esi]
        mov dword ptr [eax + 0x38], ebx
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esi + 0xc]
        mov dword ptr [ecx + 0x34], ebx
        mov edx, dword ptr [esi]
        add edx, 0x1c
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [eax + 0x8], edx
        jmp L_49ba25
    L_49b988:
        xor ebx, ebx
        cmp edi, ebx
        jz L_49b9bd
        mov eax, dword ptr [esi]
        mov ecx, edi
        add eax, 0x28
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi]
        lea edx, dword ptr [eax + 0x28]
        add eax, 0x1c
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
    L_49b9bd:
        mov eax, dword ptr [esp + 0x88]
        cmp eax, ebx
        jz L_49ba25
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax]
        add ecx, 0x54
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
    L_49b9dd:
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [eax + 0x60]
        push ecx
        push eax
        call dword ptr [unit_vec_from_dir_49c140]
        mov eax, dword ptr [esi]
        add esp, 0x8
        fld dword ptr [eax + 0x68]
        fmul dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x64]
        fmul dword ptr [eax + 0x5c]
        fsubp st(1), st
        fstp dword ptr [eax + 0x6c]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x60]
        fmul dword ptr [eax + 0x5c]
        fld dword ptr [eax + 0x68]
        fmul dword ptr [eax + 0x54]
        fsubp st(1), st
        fstp dword ptr [eax + 0x70]
        mov esi, dword ptr [esi]
        fld dword ptr [esi + 0x64]
        fmul dword ptr [esi + 0x54]
        fld dword ptr [esi + 0x60]
        fmul dword ptr [esi + 0x58]
        fsubp st(1), st
        fstp dword ptr [esi + 0x74]
    L_49ba25:
        mov eax, dword ptr [esp + 0x80]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x94]
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x84]
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x88]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_49ba60:
        xor ebx, ebx
        cmp edi, ebx
        jz L_49ba95
        mov eax, dword ptr [esi]
        lea edx, dword ptr [eax + 0x1c]
        add eax, 0x28
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov ecx, edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esi]
        mov edx, dword ptr [ecx]
        add eax, 0x1c
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
    L_49ba95:
        mov eax, dword ptr [esp + 0x88]
        cmp eax, ebx
        jz L_49ba25
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [eax]
        add edx, 0x54
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        jmp L_49b9dd
    L_49baba:
        mov edx, edi
        mov dword ptr [esi + 0x20], 0x0
        mov dword ptr [esi + 0x4], 0x1
        add esi, 0xc
        mov eax, dword ptr [edx]
        mov dword ptr [esi], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esi + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esi + 0x8], edx
        jmp L_49ba25
    L_49bae2:
        mov eax, dword ptr [esi]
        xor ebx, ebx
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebx
        jz L_49ba25
        call dword ptr [frame_seconds_snapshot_49bdd0]
        push ebx
        call dword ptr [time_step_5b463c_49bdf0]
        add esp, 0x4
        test eax, eax
        jz L_49ba25
        lea ebp, dword ptr [esi + 0xc]
    L_49bb20:
        mov eax, dword ptr [esi]
        mov edx, dword ptr ds:[0x5b4640]
        push ebp
        push eax
        push esi
        mov dword ptr [esp + 0x1c], edx
        call dword ptr [unit_steer_velocity_49c040]
        mov eax, dword ptr [esi]
        push ebp
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x34]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x38]
        fstp dword ptr [esp + 0x28]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x3c]
        fstp dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x28]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        mov ecx, dword ptr [esi]
        add ecx, 0x1c
        push ecx
        call dword ptr [vec3_dist_sq_53c960]
        mov ecx, dword ptr [esi]
        add esp, 0x14
        fld dword ptr [ecx + 0x50]
        fld st
        fmul st, st(1)
        fxch st(1)
        fxch st(2)
        fcompp
        fnstsw ax
        test ah, 0x1
        fstp st
        jz L_49bbb0
        mov edx, dword ptr [esp + 0x78]
        mov eax, dword ptr [edx + 0x14]
        cmp eax, ebx
        jz L_49bbb0
        push ebx
        push ecx
        push 0x2c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_49bbb0:
        push ebx
        call dword ptr [time_step_5b463c_49bdf0]
        add esp, 0x4
        test eax, eax
        jnz L_49bb20
        jmp L_49ba25
    L_49bbc6:
        mov eax, dword ptr [esp + 0x84]
        add esi, 0x3c
        mov ecx, dword ptr [esi]
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esi + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esi + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [eax + 0xc], edx
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_49bbf3:
        lea eax, dword ptr [edi + 0x4]
        xor ebx, ebx
        mov ecx, eax
        mov ebp, dword ptr [ecx]
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x2c], edx
        mov edx, dword ptr [edi + 0x3c]
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x24], edx
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x8], ebx
        mov edx, dword ptr [eax]
        lea ecx, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0xc], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x20], ebx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [list_acquire_node_a0_4a0560]
        mov dword ptr [esi], eax
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [eax + 0x10], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edi + 0x34]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [eax + 0x14], ecx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edi + 0x20]
        mov dword ptr [edx + 0x4c], eax
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edi + 0x24]
        mov dword ptr [ecx + 0x50], edx
        mov eax, dword ptr [esi]
        fdiv dword ptr [edi + 0x34]
        fstp dword ptr [eax + 0x18]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edi + 0x1c]
        mov dword ptr [ecx + 0x44], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edi + 0x18]
        mov dword ptr [eax + 0x40], ecx
        mov edx, dword ptr [esi]
        lea eax, dword ptr [edi + 0x40]
        mov dword ptr [edx + 0x78], 0x49c1a0
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [eax]
        add ecx, 0x54
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esi]
        mov eax, 0x3f800000
        mov dword ptr [ecx + 0x6c], eax
        mov edx, dword ptr [esi]
        mov dword ptr [edx + 0x70], ebx
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x74], ebx
        mov edx, dword ptr [esi]
        mov dword ptr [edx + 0x60], ebx
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x64], ebx
        mov edx, dword ptr [esi]
        mov dword ptr [edx + 0x68], eax
        mov eax, dword ptr [esi]
        mov dword ptr [eax + 0x34], ebx
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x38], ebx
        mov edx, dword ptr [esi]
        mov dword ptr [edx + 0x3c], ebx
        mov eax, dword ptr [esi]
        mov dword ptr [eax + 0x80], ebx
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edi + 0x28]
        mov dword ptr [ecx + 0x84], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [edi + 0x2c]
        mov dword ptr [eax + 0x88], ecx
        mov edx, dword ptr [esi]
        mov dword ptr [edx + 0x7c], 0x10
        mov eax, dword ptr [esi]
        mov dword ptr [eax + 0x8c], ebx
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x90], ebx
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [esp + 0x7c]
        mov dword ptr [edx + 0x9c], ebx
        mov eax, dword ptr [esi]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi]
        add edx, 0x94
        push edx
        call dword ptr [list_init]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [esp + 0x38]
        add eax, 0x28
        mov edx, eax
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esi]
        add edx, 0x1c
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov eax, dword ptr [esi]
        push eax
        push esi
        call dword ptr [orthonormalize_axes_49bed0]
        push 0xc
        lea eax, dword ptr [esi + 0xc]
        push ebx
        push eax
        call dword ptr [fill_bytes_backward_5455a0]
        add esi, 0x18
        push esi
        call dword ptr [list_init]
        add esp, 0x20
        jmp L_49ba25
    L_49bd66:
        mov esi, dword ptr [esi]
        push esi
        mov ecx, dword ptr [esi + 0xc]
        push ecx
        call dword ptr [node_requeue_into_14_4a05c0]
        add esp, 0x8
        jmp L_49ba25
    L_49bd7a:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    }
}
RE_HOOK(0x49b920, entry_88_message_49b920, "8b 44 24 04 8b 54 24 0c");

// Nachrichtenfunktion des Tabelleneintrags 0x87 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. fill_bytes_backward_5455a0, vec3_unit_z_49eb70, find_entry_containing_point_488dc0,
// vehicle_set_node_4a0bf0; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x49d710
__declspec(naked) int __cdecl entry_87_message_49d710(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        mov edx, dword ptr [esp + 0xc]
        sub esp, 0xb8
        mov ecx, dword ptr [eax + 0x2c]
        lea eax, dword ptr [edx - 0x1]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0xd0]
        push esi
        mov esi, dword ptr [ecx + 0x8]
        push edi
        mov edi, dword ptr [esp + 0xdc]
        cmp eax, 0x26
        ja L_49d88a
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_49e840]
        cmp ecx, 0
        je L_49e560
        cmp ecx, 1
        je L_49e721
        cmp ecx, 2
        je L_49d7b5
        cmp ecx, 3
        je L_49d751
        cmp ecx, 4
        je L_49d903
        cmp ecx, 5
        je L_49d8c8
        cmp ecx, 6
        je L_49e759
        cmp ecx, 7
        je L_49e552
        cmp ecx, 8
        je L_49dc6e
        cmp ecx, 9
        je L_49d966
        cmp ecx, 10
        je L_49da97
        cmp ecx, 11
        je L_49daa3
        cmp ecx, 12
        je L_49e774
        cmp ecx, 13
        je L_49e766
        cmp ecx, 14
        je L_49e796
        cmp ecx, 15
        je L_49e7b8
        cmp ecx, 16
        je L_49e7c6
        cmp ecx, 17
        je L_49e7de
        cmp ecx, 18
        je L_49daf1
        cmp ecx, 19
        je L_49dc60
        cmp ecx, 20
        je L_49d88a
        int 3  // Sprungtabelle 0x49e7ec (21 Einträge), ecx vorher geprüft
    L_49d751:
        test ebp, ebp
        jz L_49d796
        mov edx, dword ptr [esi]
        push 0xc
        add edx, 0x34
        push 0x0
        push edx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi]
        add esp, 0xc
        lea ecx, dword ptr [eax + 0x1c]
        add eax, 0x28
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi]
        mov eax, ebp
        add edx, 0x1c
        mov ecx, dword ptr [eax]
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
    L_49d796:
        test edi, edi
        jz L_49d867
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [edi]
        add ecx, 0x54
        mov dword ptr [ecx], edx
        mov eax, dword ptr [edi + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [edi + 0x8]
        mov dword ptr [ecx + 0x8], edx
        jmp L_49d813
    L_49d7b5:
        test ebp, ebp
        jz L_49d7fa
        mov ecx, dword ptr [esi]
        push 0xc
        add ecx, 0x34
        push 0x0
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov edx, dword ptr [esi]
        mov eax, ebp
        add edx, 0x28
        add esp, 0xc
        mov ecx, dword ptr [eax]
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [eax + 0x28]
        add eax, 0x1c
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
    L_49d7fa:
        test edi, edi
        jz L_49d867
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edi]
        add edx, 0x54
        mov dword ptr [edx], eax
        mov ecx, dword ptr [edi + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [edi + 0x8]
        mov dword ptr [edx + 0x8], eax
    L_49d813:
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [eax + 0x60]
        lea edx, dword ptr [eax + 0x54]
        push ecx
        push edx
        lea ecx, dword ptr [eax + 0x34]
        lea edx, dword ptr [eax + 0x1c]
        push ecx
        push edx
        push eax
        call dword ptr [vec3_unit_z_49eb70]
        mov eax, dword ptr [esi]
        add esp, 0x14
        fld dword ptr [eax + 0x68]
        fmul dword ptr [eax + 0x58]
        fld dword ptr [eax + 0x64]
        fmul dword ptr [eax + 0x5c]
        fsubp st(1), st
        fstp dword ptr [eax + 0x6c]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x60]
        fmul dword ptr [eax + 0x5c]
        fld dword ptr [eax + 0x68]
        fmul dword ptr [eax + 0x54]
        fsubp st(1), st
        fstp dword ptr [eax + 0x70]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x64]
        fmul dword ptr [eax + 0x54]
        fld dword ptr [eax + 0x60]
        fmul dword ptr [eax + 0x58]
        fsubp st(1), st
        fstp dword ptr [eax + 0x74]
    L_49d867:
        test ebp, ebp
        jz L_49d88a
        mov eax, dword ptr [esi]
        push ebp
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [ecx + 0x28]
        push edx
        call dword ptr [find_entry_containing_point_488dc0]
        mov esi, dword ptr [esi]
        push eax
        push esi
        mov eax, dword ptr [esi + 0xc]
        push eax
        call dword ptr [vehicle_set_node_4a0bf0]
        add esp, 0x14
    L_49d88a:
        mov eax, dword ptr [esp + 0xd4]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xe8]
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xd8]
        mov dword ptr [edx + 0x4], ebp
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xdc]
        push edx
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49d8c8:
        mov ecx, dword ptr [esi]
        xor edi, edi
        push edi
        push edi
        mov dword ptr [ecx + 0x3c], edi
        mov edx, dword ptr [esi]
        push edi
        push edi
        mov dword ptr [edx + 0x38], edi
        mov eax, dword ptr [esi]
        push esi
        mov dword ptr [eax + 0x34], edi
        call dword ptr [node_list_rebuild_49cef0]
        mov ecx, dword ptr [esi]
        add esp, 0x14
        add ecx, 0x1c
        lea edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x4], edi
        mov dword ptr [edx + 0x8], ecx
        jmp L_49d88a
    L_49d903:
        mov edi, dword ptr [esp + 0xd8]
        lea edx, dword ptr [esi + 0xc]
        push 0xc
        push edx
        push edi
        call dword ptr [memcmp_5455d0]
        add esp, 0xc
        test eax, eax
        jnz L_49d934
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_49d934
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49d934:
        mov eax, dword ptr [esi]
        push edi
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [ecx + 0x28]
        push edx
        call dword ptr [find_entry_containing_point_488dc0]
        mov ecx, dword ptr [esi]
        push edi
        lea edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        mov eax, dword ptr [ecx + 0x9c]
        push eax
        push esi
        call dword ptr [node_list_rebuild_49cef0]
        add esp, 0x1c
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49d966:
        mov ecx, dword ptr [esi]
        mov esi, dword ptr [ecx + 0xc]
        mov eax, dword ptr [esi + 0x34]
        test eax, eax
        jbe L_49e545
        mov eax, dword ptr [esp + 0xd8]
        test eax, eax
        jz L_49da5b
        call dword ptr [crt_rand_54e0bf]
        xor edx, edx
        div dword ptr [esi + 0x34]
        mov edi, edx
        mov dword ptr [esp + 0x64], edi
        call dword ptr [crt_rand_54e0bf]
        xor edx, edx
        div dword ptr [esi + 0x34]
        mov dword ptr [esp + 0x68], edx
        call dword ptr [crt_rand_54e0bf]
        xor edx, edx
        div dword ptr [esi + 0x34]
        mov dword ptr [esp + 0x6c], edx
        call dword ptr [crt_rand_54e0bf]
        xor edx, edx
        div dword ptr [esi + 0x34]
        mov dword ptr [esp + 0x70], edx
        call dword ptr [crt_rand_54e0bf]
        xor edx, edx
        mov ecx, dword ptr [esp + 0xdc]
        div dword ptr [esi + 0x34]
        fld dword ptr [ecx]
        mov esi, dword ptr [esi + 0x30]
        mov ebx, edi
        mov ebp, 0x4
        mov dword ptr [esp + 0x74], edx
        lea edx, dword ptr [edi + edi*2]
        lea edi, dword ptr [esp + 0x68]
        fsub dword ptr [esi + edx*4]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [esi + edx*4 + 0x4]
        fld dword ptr [ecx + 0x8]
        lea eax, dword ptr [esi + edx*4]
        fsub dword ptr [eax + 0x8]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fstp st(3)
        fstp st
        fstp st
    L_49da10:
        mov edx, dword ptr [edi]
        fld dword ptr [ecx]
        lea eax, dword ptr [edx + edx*2]
        fsub dword ptr [esi + eax*4]
        fld dword ptr [ecx + 0x4]
        fsub dword ptr [esi + eax*4 + 0x4]
        fld dword ptr [ecx + 0x8]
        lea eax, dword ptr [esi + eax*4]
        fsub dword ptr [eax + 0x8]
        fld st
        fmul st, st(1)
        fld st(2)
        fmul st, st(3)
        faddp st(1), st
        fld st(3)
        fmul st, st(4)
        faddp st(1), st
        fcomp st(4)
        fstp st
        fnstsw ax
        fstp st
        test ah, 0x1
        fstp st
        jz L_49da4b
        mov ebx, edx
    L_49da4b:
        add edi, 0x4
        dec ebp
        jnz L_49da10
        lea ecx, dword ptr [ebx + ebx*2]
        fstp st
        lea edx, dword ptr [esi + ecx*4]
        jmp L_49da6e
    L_49da5b:
        call dword ptr [crt_rand_54e0bf]
        xor edx, edx
        mov ecx, dword ptr [esi + 0x30]
        div dword ptr [esi + 0x34]
        lea eax, dword ptr [edx + edx*2]
        lea edx, dword ptr [ecx + eax*4]
    L_49da6e:
        mov eax, dword ptr [edx]
        mov dword ptr ds:[0x5b4650], eax
        mov eax, 0x5b4650
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr ds:[0x5b4654], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr ds:[0x5b4658], edx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49da97:
        mov dword ptr [esi + 0x28], 0x0
        jmp L_49d88a
    L_49daa3:
        xor edi, edi
        cmp ebp, edi
        jz L_49d88a
        lea eax, dword ptr [esi + 0x2c]
        mov ecx, ebp
        mov edx, eax
        push eax
        mov ebx, dword ptr [ecx]
        mov dword ptr [edx], ebx
        mov ebx, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], ebx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        mov dword ptr [esi + 0x34], edi
        call dword ptr [vec3_normalize_53ca50]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x4
        fnstsw ax
        test ah, 0x41
        jnz L_49dae9
        mov dword ptr [esi + 0x28], 0x1
        jmp L_49d88a
    L_49dae9:
        mov dword ptr [esi + 0x28], edi
        jmp L_49d88a
    L_49daf1:
        mov edx, dword ptr [esi + 0x60]
        xor eax, eax
        shr edx, 0x10
        and edx, 0xff
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], edx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr ds:[0x5b465c]
        mov ecx, dword ptr [esi + 0x64]
        shr ecx, 0x10
        and ecx, 0xff
        mov dword ptr [esp + 0x10], ecx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        fadd dword ptr ds:[0x5b465c]
        fstp dword ptr ds:[0x5b465c]
        mov edx, dword ptr [esi + 0x68]
        shr edx, 0x10
        and edx, 0xff
        mov dword ptr [esp + 0x10], edx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        fadd dword ptr ds:[0x5b465c]
        fstp dword ptr ds:[0x5b465c]
        mov ecx, dword ptr [esi + 0x60]
        shr ecx, 0x8
        and ecx, 0xff
        mov dword ptr [esp + 0x10], ecx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr ds:[0x5b4660]
        mov edx, dword ptr [esi + 0x64]
        shr edx, 0x8
        and edx, 0xff
        mov dword ptr [esp + 0x10], edx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        fadd dword ptr ds:[0x5b4660]
        fstp dword ptr ds:[0x5b4660]
        mov ecx, dword ptr [esi + 0x68]
        shr ecx, 0x8
        and ecx, 0xff
        mov dword ptr [esp + 0x10], ecx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        fadd dword ptr ds:[0x5b4660]
        fstp dword ptr ds:[0x5b4660]
        mov edx, dword ptr [esi + 0x60]
        and edx, 0xff
        mov dword ptr [esp + 0x10], edx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        fstp dword ptr ds:[0x5b4664]
        mov ecx, dword ptr [esi + 0x64]
        and ecx, 0xff
        mov dword ptr [esp + 0x10], ecx
        fild qword ptr [esp + 0x10]
        mov dword ptr [esp + 0x14], eax
        mov eax, 0x5b465c
        fadd dword ptr ds:[0x5b4664]
        fstp dword ptr ds:[0x5b4664]
        mov edx, dword ptr [esi + 0x68]
        mov dword ptr ds:[0x5b4668], 0x437f0000
        and edx, 0xff
        mov dword ptr [esp + 0x10], edx
        fild qword ptr [esp + 0x10]
        fadd dword ptr ds:[0x5b4664]
        fld dword ptr ds:[0x5b465c]
        fmul dword ptr ds:[0x55c4f8]
        fstp dword ptr ds:[0x5b465c]
        fld dword ptr ds:[0x5b4660]
        fmul dword ptr ds:[0x55c4f8]
        fstp dword ptr ds:[0x5b4660]
        fmul dword ptr ds:[0x55c4f8]
        fstp dword ptr ds:[0x5b4664]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49dc60:
        lea eax, dword ptr [esi + 0x60]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49dc6e:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x80]
        test ecx, ecx
        jz L_49dc81
        dec ecx
        mov dword ptr [eax + 0x80], ecx
    L_49dc81:
        xor edi, edi
        call dword ptr [store_frame_time_49ea60]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x9c]
        test ecx, ecx
        jnz L_49dcc6
        mov edx, dword ptr [eax + 0xc]
        lea ecx, dword ptr [eax + 0x1c]
        push ecx
        mov eax, dword ptr [edx + 0x28]
        push eax
        call dword ptr [find_entry_containing_point_488dc0]
        add esp, 0x8
        test eax, eax
        jnz L_49dcb6
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49dcb6:
        mov ecx, dword ptr [esi]
        push eax
        push ecx
        mov ecx, dword ptr [ecx + 0xc]
        push ecx
        call dword ptr [vehicle_set_node_4a0bf0]
        add esp, 0xc
    L_49dcc6:
        push 0x0
        call dword ptr [time_step_5cee0c_49ea90]
        add esp, 0x4
        test eax, eax
        jz L_49e507
    L_49dcd8:
        test edi, edi
        jnz L_49dcf4
        mov eax, dword ptr [esi]
        lea edx, dword ptr [eax + 0x1c]
        add eax, 0x28
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
    L_49dcf4:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr ds:[0x5cee10]
        inc edi
        push ecx
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x20], eax
        call dword ptr [obj9c_has_flag_80000000_49d6f0]
        add esp, 0x4
        test eax, eax
        jnz L_49e459
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_49e08c
        mov edx, dword ptr [esi]
        lea edi, dword ptr [esi + 0x18]
        push edi
        mov eax, dword ptr [edx + 0x9c]
        mov dword ptr [esp + 0x1c], eax
        call dword ptr [list_first_48ae90]
        add esp, 0x4
        xor ebx, ebx
        test eax, eax
        jz L_49e545
    L_49dd42:
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [esp + 0x18]
        cmp ecx, edx
        jz L_49dd5f
        push eax
        push edi
        mov ebx, ecx
        call dword ptr [list_next_48aea0]
        add esp, 0x8
        test eax, eax
        jnz L_49dd42
        jmp L_49dd63
    L_49dd5f:
        test eax, eax
        jnz L_49ddcc
    L_49dd63:
        test ebx, ebx
        jz L_49e545
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esp + 0x18]
        lea ecx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [eax + 0xc]
        push ecx
        push edx
        mov ecx, dword ptr [eax + 0x28]
        push ecx
        call dword ptr [find_node_with_marked_488f40]
        add esp, 0xc
        test eax, eax
        jz L_49e534
        mov ecx, dword ptr [esi]
        push eax
        push ecx
        mov edx, dword ptr [ecx + 0xc]
        push edx
        call dword ptr [vehicle_set_node_4a0bf0]
        mov eax, dword ptr [esi]
        push 0x0
        mov edx, dword ptr [eax + 0x9c]
        lea ecx, dword ptr [eax + 0x1c]
        push ecx
        push ebx
        push edx
        push esi
        call dword ptr [node_list_rebuild_49cef0]
        add esp, 0x20
        test eax, eax
        jz L_49e545
        push edi
        call dword ptr [list_first_48ae90]
        add esp, 0x4
        test eax, eax
        jz L_49e545
    L_49ddcc:
        mov ecx, dword ptr [esi + 0x5c]
        mov edx, dword ptr [esi + 0x58]
        mov ebx, dword ptr [esp + 0xcc]
        push ecx
        push edx
        push eax
        push edi
        push ebx
        push esi
        call dword ptr [object_follow_route_ahead_49d180]
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [eax + 0x1c]
        mov edx, dword ptr [eax + 0x1c]
        mov dword ptr [esp + 0x48], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x4c], edx
        lea edx, dword ptr [esp + 0xc0]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push eax
        mov dword ptr [esp + 0x58], ecx
        call dword ptr [anim_list_step_4a07c0]
        add esp, 0x20
        test eax, eax
        jz L_49de26
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0xa8]
        push eax
        push ecx
        call dword ptr [object_apply_motion_command_49cfd0]
        add esp, 0x8
    L_49de26:
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x34]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x38]
        push edx
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x3c]
        fstp dword ptr [esp + 0x58]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        mov eax, dword ptr [esi]
        push eax
        mov eax, dword ptr [eax + 0xc]
        mov ecx, dword ptr [eax + 0x28]
        push ecx
        call dword ptr [object_steer_avoid_49cc60]
        add esp, 0xc
        test eax, eax
        jz L_49dea2
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
    L_49dea2:
        mov eax, dword ptr [esi]
        mov edi, dword ptr [esi]
        add eax, 0x1c
        push edi
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x24], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x28], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [obj9c_flag_one_or_three_49d6c0]
        push eax
        lea eax, dword ptr [esp + 0x34]
        lea ecx, dword ptr [esp + 0x44]
        push eax
        lea edx, dword ptr [edi + 0x1c]
        push ecx
        lea eax, dword ptr [edi + 0x34]
        push edx
        lea ecx, dword ptr [esp + 0x34]
        push eax
        mov eax, dword ptr [esi + 0x38]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        mov ecx, dword ptr [edi + 0x10]
        push edx
        mov edx, dword ptr [edi + 0x9c]
        push eax
        mov eax, dword ptr [edi + 0xc]
        push ecx
        push edx
        mov ecx, dword ptr [eax + 0x28]
        push ecx
        call dword ptr [fn_49fc60]
        mov edi, eax
        mov eax, dword ptr [esp + 0x5c]
        add esp, 0x30
        test eax, eax
        jz L_49dfa7
        lea edx, dword ptr [esp + 0x9c]
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        call dword ptr [vec3_normalize_to_53cac0]
        fst dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x40
        mov eax, dword ptr [esi]
        jnz L_49df90
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x88]
        lea ecx, dword ptr [esp + 0x84]
        lea edx, dword ptr [esp + 0x9c]
        push ecx
        push ecx
        add eax, 0x54
        fstp dword ptr [esp]
        push edx
        push eax
        call dword ptr [vec3_rotate_toward_53c3e0]
        fld dword ptr [esp + 0x94]
        fmul dword ptr [esp + 0x28]
        mov eax, dword ptr [esi]
        add esp, 0x10
        fstp dword ptr [eax + 0x34]
        fld dword ptr [esp + 0x88]
        fmul dword ptr [esp + 0x18]
        mov ecx, dword ptr [esi]
        fstp dword ptr [ecx + 0x38]
        fld dword ptr [esp + 0x8c]
        fmul dword ptr [esp + 0x18]
        mov edx, dword ptr [esi]
        fstp dword ptr [edx + 0x3c]
        jmp L_49dfa7
    L_49df90:
        mov ecx, dword ptr [esp + 0x3c]
        add eax, 0x34
        mov dword ptr [eax], ecx
        mov edx, dword ptr [esp + 0x40]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [esp + 0x44]
        mov dword ptr [eax + 0x8], ecx
    L_49dfa7:
        test edi, edi
        jz L_49e534
        mov edx, dword ptr [esi]
        add edx, 0x1c
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x30], eax
        mov eax, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x38], ecx
        push edi
        mov edx, dword ptr [edx + 0x8]
        push esi
        mov dword ptr [esp + 0x44], edx
        call dword ptr [object_step_to_best_link_49d500]
        add esp, 0xc
        test eax, eax
        jz L_49e031
        mov eax, dword ptr [esi]
        push 0x1
        lea ecx, dword ptr [eax + 0x1c]
        mov edx, ecx
        mov edi, dword ptr [edx]
        mov dword ptr [esp + 0x24], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x28], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x2c], edx
        lea edx, dword ptr [esp + 0x30]
        push edx
        lea edx, dword ptr [esp + 0x44]
        push edx
        push ecx
        lea ecx, dword ptr [eax + 0x34]
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        mov edx, dword ptr [esi + 0x38]
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        mov ecx, dword ptr [eax + 0x10]
        push edx
        mov edx, dword ptr [eax + 0x9c]
        mov eax, dword ptr [eax + 0xc]
        push ecx
        push edx
        mov ecx, dword ptr [eax + 0x28]
        push ecx
        call dword ptr [fn_49fc60]
        add esp, 0x2c
        mov edi, eax
    L_49e031:
        mov eax, dword ptr [esi]
        push edi
        push eax
        mov edx, dword ptr [eax + 0xc]
        push edx
        call dword ptr [vehicle_set_node_4a0bf0]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [object_heading_from_velocity_49c650]
        mov ecx, dword ptr [ebx + 0x14]
        add esp, 0x10
        test ecx, ecx
        jz L_49e4f2
        mov edx, dword ptr [esi]
        fld dword ptr [esp + 0x20]
        fcomp dword ptr [edx + 0x1c]
        fnstsw ax
        test ah, 0x40
        jz L_49e076
        fld dword ptr [esp + 0x24]
        fcomp dword ptr [edx + 0x20]
        fnstsw ax
        test ah, 0x40
        jnz L_49e4f2
    L_49e076:
        lea eax, dword ptr [esp + 0x20]
        push eax
        push edx
        push 0x2e
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_49e4f2
    L_49e08c:
        mov eax, dword ptr [esi]
        mov ebx, 0x1
        mov dword ptr [esp + 0x48], 0x0
        mov edi, ebx
        lea ecx, dword ptr [eax + 0x1c]
        mov edx, dword ptr [eax + 0x1c]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x34], edx
        lea edx, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [ecx + 0x8]
        push edx
        push eax
        mov dword ptr [esp + 0x40], ecx
        call dword ptr [anim_list_step_4a07c0]
        add esp, 0x8
        test eax, eax
        jz L_49e0ec
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0xa8]
        push eax
        push ecx
        call dword ptr [object_apply_motion_command_49cfd0]
        mov eax, dword ptr [esi]
        add esp, 0x8
        xor edi, edi
        mov ecx, dword ptr [eax + 0x7c]
        and cl, 0x7f
        xor ebx, ebx
        mov dword ptr [eax + 0x7c], ecx
    L_49e0ec:
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x58]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x34]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x38]
        push edx
        fstp dword ptr [esp + 0x54]
        fld dword ptr [esp + 0x20]
        fmul dword ptr [eax + 0x3c]
        fstp dword ptr [esp + 0x58]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x54]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        mov eax, dword ptr [esi]
        push eax
        mov eax, dword ptr [eax + 0xc]
        mov ecx, dword ptr [eax + 0x28]
        push ecx
        call dword ptr [object_steer_avoid_49cc60]
        add esp, 0xc
        test eax, eax
        jz L_49e197
        test edi, edi
        jz L_49e16e
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [ecx + 0x7c]
        test al, 0x80
        jnz L_49e16e
        or al, 0x80
        mov dword ptr [ecx + 0x7c], eax
        mov edx, dword ptr [esi]
        add edx, 0x1c
        lea eax, dword ptr [esi + 0xc]
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
    L_49e16e:
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x58]
        fadd dword ptr [eax + 0x1c]
        fstp dword ptr [eax + 0x1c]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x5c]
        fadd dword ptr [eax + 0x20]
        fstp dword ptr [eax + 0x20]
        mov eax, dword ptr [esi]
        fld dword ptr [esp + 0x60]
        fadd dword ptr [eax + 0x24]
        fstp dword ptr [eax + 0x24]
        jmp L_49e224
    L_49e197:
        mov eax, dword ptr [esi + 0x28]
        test eax, eax
        jz L_49e214
        mov eax, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x90]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x84]
        push ecx
        push ecx
        lea edi, dword ptr [esi + 0x2c]
        add eax, 0x54
        fstp dword ptr [esp]
        push edi
        push eax
        call dword ptr [vec3_rotate_toward_53c3e0]
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0xa0]
        push edx
        push eax
        call dword ptr [object_set_heading_49c470]
        mov ecx, dword ptr [esi]
        add esp, 0x18
        fld dword ptr [edi]
        fcomp dword ptr [ecx + 0x54]
        fnstsw ax
        test ah, 0x40
        jz L_49e214
        fld dword ptr [esi + 0x30]
        fcomp dword ptr [ecx + 0x58]
        fnstsw ax
        test ah, 0x40
        jz L_49e214
        mov edx, dword ptr [esp + 0xcc]
        mov dword ptr [esi + 0x28], 0x0
        mov eax, dword ptr [edx + 0x14]
        test eax, eax
        jz L_49e214
        push 0x0
        push ecx
        push 0x2d
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_49e214:
        mov eax, dword ptr [esi]
        test byte ptr [eax + 0x7c], 0x80
        jz L_49e226
        mov dword ptr [esp + 0x48], 0x1
    L_49e224:
        xor ebx, ebx
    L_49e226:
        mov eax, dword ptr [esi]
        mov edi, dword ptr [esi]
        add eax, 0x1c
        push edi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x24], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x28], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x2c], eax
        call dword ptr [obj9c_flag_one_or_three_49d6c0]
        lea ecx, dword ptr [esp + 0x30]
        push eax
        lea edx, dword ptr [esp + 0x44]
        push ecx
        lea eax, dword ptr [edi + 0x1c]
        push edx
        lea ecx, dword ptr [edi + 0x34]
        push eax
        lea edx, dword ptr [esp + 0x34]
        push ecx
        mov ecx, dword ptr [esi + 0x38]
        lea eax, dword ptr [esp + 0x48]
        push edx
        mov edx, dword ptr [edi + 0x10]
        push eax
        mov eax, dword ptr [edi + 0x9c]
        push ecx
        mov ecx, dword ptr [edi + 0xc]
        push edx
        push eax
        mov edx, dword ptr [ecx + 0x28]
        push edx
        call dword ptr [fn_49fc60]
        mov edi, eax
        mov eax, dword ptr [esp + 0x5c]
        add esp, 0x30
        test eax, eax
        jz L_49e321
        lea eax, dword ptr [esp + 0x64]
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        push ecx
        call dword ptr [vec3_normalize_to_53cac0]
        fst dword ptr [esp + 0x20]
        fcomp dword ptr ds:[0x55c324]
        add esp, 0x8
        fnstsw ax
        test ah, 0x40
        jnz L_49e308
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esp + 0x78]
        fld dword ptr [esp + 0x1c]
        fmul dword ptr [eax + 0x88]
        push edx
        push ecx
        lea ecx, dword ptr [esp + 0x6c]
        add eax, 0x54
        fstp dword ptr [esp]
        push ecx
        push eax
        call dword ptr [vec3_rotate_toward_53c3e0]
        fld dword ptr [esp + 0x88]
        fmul dword ptr [esp + 0x28]
        mov edx, dword ptr [esi]
        add esp, 0x10
        fstp dword ptr [edx + 0x34]
        fld dword ptr [esp + 0x7c]
        fmul dword ptr [esp + 0x18]
        mov eax, dword ptr [esi]
        fstp dword ptr [eax + 0x38]
        fld dword ptr [esp + 0x80]
        fmul dword ptr [esp + 0x18]
        mov ecx, dword ptr [esi]
        fstp dword ptr [ecx + 0x3c]
        jmp L_49e321
    L_49e308:
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0x3c]
        add edx, 0x34
        mov dword ptr [edx], eax
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [esp + 0x44]
        mov dword ptr [edx + 0x8], eax
    L_49e321:
        test edi, edi
        jz L_49e534
        mov ecx, dword ptr [esi]
        add ecx, 0x1c
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0x1c]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x38], eax
        push edi
        mov ecx, dword ptr [ecx + 0x8]
        push esi
        mov dword ptr [esp + 0x44], ecx
        call dword ptr [object_step_to_best_link_49d500]
        add esp, 0xc
        test eax, eax
        jz L_49e3ab
        mov eax, dword ptr [esi]
        push 0x1
        lea ecx, dword ptr [eax + 0x1c]
        mov edx, ecx
        mov edi, dword ptr [edx]
        mov dword ptr [esp + 0x24], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x28], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x2c], edx
        lea edx, dword ptr [esp + 0x30]
        push edx
        lea edx, dword ptr [esp + 0x44]
        push edx
        push ecx
        lea ecx, dword ptr [eax + 0x34]
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        mov edx, dword ptr [esi + 0x38]
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        mov ecx, dword ptr [eax + 0x10]
        push edx
        mov edx, dword ptr [eax + 0x9c]
        mov eax, dword ptr [eax + 0xc]
        push ecx
        push edx
        mov ecx, dword ptr [eax + 0x28]
        push ecx
        call dword ptr [fn_49fc60]
        add esp, 0x2c
        mov edi, eax
    L_49e3ab:
        mov eax, dword ptr [esi]
        push edi
        push eax
        mov edx, dword ptr [eax + 0xc]
        push edx
        call dword ptr [vehicle_set_node_4a0bf0]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [object_heading_from_velocity_49c650]
        mov ecx, dword ptr [esp + 0xdc]
        add esp, 0x10
        mov ecx, dword ptr [ecx + 0x14]
        test ecx, ecx
        jz L_49e400
        mov edx, dword ptr [esi]
        fld dword ptr [esp + 0x20]
        fcomp dword ptr [edx + 0x1c]
        fnstsw ax
        test ah, 0x40
        jz L_49e3ef
        fld dword ptr [esp + 0x24]
        fcomp dword ptr [edx + 0x20]
        fnstsw ax
        test ah, 0x40
        jnz L_49e400
    L_49e3ef:
        lea eax, dword ptr [esp + 0x20]
        push eax
        push edx
        push 0x2e
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_49e400:
        mov eax, dword ptr [esp + 0x48]
        test eax, eax
        jz L_49e441
        mov eax, dword ptr [esi]
        lea edi, dword ptr [esi + 0xc]
        push edi
        mov edx, dword ptr [eax + 0xc]
        mov ecx, dword ptr [eax + 0x9c]
        push ecx
        mov eax, dword ptr [edx + 0x28]
        push eax
        call dword ptr [find_node_with_marked_488f40]
        mov ecx, dword ptr [esi]
        push edi
        lea edx, dword ptr [ecx + 0x1c]
        push edx
        push eax
        mov eax, dword ptr [ecx + 0x9c]
        push eax
        push esi
        call dword ptr [node_list_rebuild_49cef0]
        add esp, 0x20
        test eax, eax
        jz L_49e545
    L_49e441:
        test ebx, ebx
        jz L_49e4f2
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [vec3_decay_length_49c690]
        add esp, 0x4
        jmp L_49e4f2
    L_49e459:
        mov eax, dword ptr [esi]
        lea edx, dword ptr [eax + 0x1c]
        mov ecx, dword ptr [eax + 0x1c]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x38], edx
        mov edi, dword ptr [eax + 0x9c]
        mov eax, dword ptr [esp + 0x1c]
        push eax
        push edi
        push esi
        call dword ptr [object_step_to_best_link_49d500]
        add esp, 0xc
        test eax, eax
        jz L_49e4e2
        mov eax, dword ptr [esi]
        push 0x1
        lea ecx, dword ptr [eax + 0x1c]
        mov edx, ecx
        mov edi, dword ptr [edx]
        mov dword ptr [esp + 0x24], edi
        mov edi, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x28], edi
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x2c], edx
        lea edx, dword ptr [esp + 0x30]
        push edx
        lea edx, dword ptr [esp + 0x44]
        push edx
        push ecx
        lea ecx, dword ptr [eax + 0x34]
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        mov edx, dword ptr [esi + 0x38]
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        mov ecx, dword ptr [eax + 0x10]
        push edx
        mov edx, dword ptr [eax + 0x9c]
        mov eax, dword ptr [eax + 0xc]
        push ecx
        push edx
        mov ecx, dword ptr [eax + 0x28]
        push ecx
        call dword ptr [fn_49fc60]
        add esp, 0x2c
        mov edi, eax
    L_49e4e2:
        mov eax, dword ptr [esi]
        push edi
        push eax
        mov edx, dword ptr [eax + 0xc]
        push edx
        call dword ptr [vehicle_set_node_4a0bf0]
        add esp, 0xc
    L_49e4f2:
        mov edi, dword ptr [esp + 0x10]
        push edi
        call dword ptr [time_step_5cee0c_49ea90]
        add esp, 0x4
        test eax, eax
        jnz L_49dcd8
    L_49e507:
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esi + 0x60]
        push edx
        add esi, 0x4c
        mov ecx, dword ptr [eax + 0xc]
        lea edx, dword ptr [eax + 0x1c]
        mov eax, dword ptr [eax + 0x9c]
        push esi
        push edx
        mov edx, dword ptr [ecx + 0x28]
        push eax
        mov eax, dword ptr [ecx + 0x24]
        push edx
        push eax
        call dword ptr [ground_height_objects_488fd0]
        add esp, 0x18
        jmp L_49d88a
    L_49e534:
        push 0x0
        push 0x0
        push 0x0
        push 0x0
        push esi
        call dword ptr [node_list_rebuild_49cef0]
        add esp, 0x14
    L_49e545:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e552:
        lea eax, dword ptr [esi + 0x4c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e560:
        mov ecx, dword ptr [ebp + 0x3c]
        lea ebx, dword ptr [ebp + 0x4]
        mov dword ptr [esi + 0x24], ecx
        xor eax, eax
        mov ecx, ebx
        mov dword ptr [esi + 0x28], eax
        lea edx, dword ptr [esi + 0xc]
        mov edi, dword ptr [ecx]
        mov dword ptr [edx], edi
        mov edi, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov ecx, 0x3f800000
        mov dword ptr [esi + 0x20], eax
        mov dword ptr [esi + 0x38], 0x1
        mov dword ptr [esi + 0x58], eax
        mov dword ptr [esi + 0x5c], eax
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x40], eax
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x48], ecx
        mov dword ptr [esi + 0x4c], eax
        mov dword ptr [esi + 0x50], eax
        mov dword ptr [esi + 0x54], ecx
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [list_acquire_node_a0_4a0560]
        fld dword ptr ds:[0x55c30c]
        mov dword ptr [esi], eax
        mov ecx, dword ptr [ebp + 0x10]
        mov dword ptr [eax + 0x10], ecx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x34]
        lea edi, dword ptr [ebp + 0x40]
        mov dword ptr [edx + 0x14], eax
        mov ecx, dword ptr [esi]
        fdiv dword ptr [ebp + 0x34]
        fstp dword ptr [ecx + 0x18]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x20]
        mov dword ptr [edx + 0x4c], eax
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebp + 0x24]
        mov dword ptr [ecx + 0x50], edx
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [ebp + 0x1c]
        mov dword ptr [eax + 0x44], ecx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x18]
        mov dword ptr [edx + 0x40], eax
        mov ecx, dword ptr [esi]
        mov eax, edi
        mov dword ptr [ecx + 0x78], 0x49eb70
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [eax]
        add edx, 0x54
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x80], 0x0
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x28]
        mov dword ptr [edx + 0x84], eax
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ebp + 0x2c]
        mov dword ptr [ecx + 0x88], edx
        mov eax, dword ptr [esi]
        mov edx, ebx
        mov dword ptr [eax + 0x7c], 0x1
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [edx]
        add ecx, 0x28
        mov dword ptr [ecx], eax
        mov eax, dword ptr [edx + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [ecx + 0x8], edx
        mov eax, dword ptr [esi]
        push 0xc
        push 0x0
        lea ecx, dword ptr [eax + 0x28]
        add eax, 0x1c
        mov edx, dword ptr [ecx]
        mov dword ptr [eax], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [eax + 0x8], ecx
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esp + 0xd8]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr [esi]
        mov dword ptr [ecx + 0x9c], 0x0
        mov edx, dword ptr [esi]
        mov eax, dword ptr [ebp + 0x30]
        mov dword ptr [edx + 0x48], eax
        mov ecx, dword ptr [esi]
        add ecx, 0x34
        push ecx
        call dword ptr [fill_bytes_backward_5455a0]
        mov eax, dword ptr [esi]
        lea edx, dword ptr [eax + 0x60]
        lea ecx, dword ptr [eax + 0x54]
        push edx
        push ecx
        lea edx, dword ptr [eax + 0x34]
        lea ecx, dword ptr [eax + 0x1c]
        push edx
        push ecx
        push eax
        call dword ptr [vec3_unit_z_49eb70]
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esi + 0x18]
        push edx
        fld dword ptr [eax + 0x68]
        fmul dword ptr [ebp + 0x44]
        fld dword ptr [eax + 0x64]
        fmul dword ptr [ebp + 0x48]
        fsubp st(1), st
        fstp dword ptr [eax + 0x6c]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x60]
        fmul dword ptr [ebp + 0x48]
        fld dword ptr [eax + 0x68]
        fmul dword ptr [edi]
        fsubp st(1), st
        fstp dword ptr [eax + 0x70]
        mov eax, dword ptr [esi]
        fld dword ptr [eax + 0x64]
        fmul dword ptr [edi]
        fld dword ptr [eax + 0x60]
        fmul dword ptr [ebp + 0x44]
        fsubp st(1), st
        fstp dword ptr [eax + 0x74]
        call dword ptr [list_init]
        mov eax, dword ptr [esi]
        add eax, 0x94
        push eax
        call dword ptr [list_init]
        mov ecx, dword ptr [esp + 0xf8]
        push edi
        push ebx
        push 0x13
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x3c
        jmp L_49d88a
    L_49e721:
        mov eax, dword ptr [esi + 0x20]
        xor edi, edi
        cmp eax, edi
        jz L_49e745
        mov eax, dword ptr [esi]
        lea edx, dword ptr [esi + 0x18]
        push edx
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [ecx + 0x2c]
        push edx
        call dword ptr [list_append_all_at30_48aef0]
        add esp, 0x8
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0x4], edi
    L_49e745:
        mov esi, dword ptr [esi]
        push esi
        mov eax, dword ptr [esi + 0xc]
        push eax
        call dword ptr [node_requeue_into_14_4a05c0]
        add esp, 0x8
        jmp L_49d88a
    L_49e759:
        mov eax, dword ptr [esi]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e766:
        mov eax, dword ptr [esi + 0x38]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e774:
        mov ecx, dword ptr [esp + 0xd8]
        mov eax, dword ptr [esi + 0x38]
        cmp ecx, 0x7
        jbe L_49e788
        mov ecx, 0x4
    L_49e788:
        mov dword ptr [esi + 0x38], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e796:
        mov ecx, dword ptr [esp + 0xd8]
        cmp ecx, 0xa
        jbe L_49e7a7
        mov ecx, 0xa
    L_49e7a7:
        mov eax, dword ptr [esi + 0x58]
        mov dword ptr [esi + 0x58], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e7b8:
        mov eax, dword ptr [esi + 0x58]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e7c6:
        mov ecx, dword ptr [esp + 0xd8]
        mov eax, dword ptr [esi + 0x5c]
        mov dword ptr [esi + 0x5c], ecx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    L_49e7de:
        mov eax, dword ptr [esi + 0x5c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xb8
        ret
    }
}
RE_HOOK(0x49d710, entry_87_message_49d710, "8b 44 24 04 8b 54 24 0c");

// Nachrichtenfunktion des Tabelleneintrags 0xf2 (eingetragen in text_40.cpp, tables_register_all_403110), nur als
// Direktwert erreichbar. Ruft u. a. list_init, global_5b7f1c_get, node_acquire_491fa0, timer_add_537610; Texte
// "sprites/effects/smoketrail01", "sprites/effects/smoketrail02"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4a4b10
__declspec(naked) int __cdecl entry_f2_message_4a4b10(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x10
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x20]
        push edi
        mov eax, dword ptr [esi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x2c]
        cmp eax, 0x1313
        ja L_4a51a7
        jz L_4a4d85
        dec eax
        cmp eax, 0xf
        ja L_4a5222
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4a526c]
        cmp ecx, 0
        je L_4a4b4f
        cmp ecx, 1
        je L_4a4c32
        cmp ecx, 2
        je L_4a4cfd
        cmp ecx, 3
        je L_4a4d3e
        cmp ecx, 4
        je L_4a5222
        int 3  // Sprungtabelle 0x4a5258 (5 Einträge), ecx vorher geprüft
    L_4a4b4f:
        lea edx, dword ptr [ebx + 0x14]
        push edx
        call dword ptr [list_init]
        lea eax, dword ptr [ebx + 0xc]
        push eax
        call dword ptr [list_init]
        lea ecx, dword ptr [ebx + 0x4]
        push ecx
        call dword ptr [list_init]
        mov edx, dword ptr ds:[0x869d3c]
        add esp, 0xc
        mov dword ptr [ebx], edx
        push 0x1
        push 0x0
        push 0x0
        push esi
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push 0x1
        push 0x0
        push 0x1
        push esi
        mov dword ptr [ebx + 0x1c], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx + 0x20], eax
        mov eax, dword ptr ds:[0x56bba0]
        add esp, 0x24
        test eax, eax
        jz L_4a5222
        mov ebp, 0x3
        xor esi, esi
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x18], esi
    L_4a4bb8:
        xor edi, edi
        cmp esi, 0xffffff70
        mov dword ptr [esp + 0x10], edi
        jle L_4a4c0f
        fild dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
    L_4a4bce:
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c47c]
        fdiv dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x10]
        mov ebx, dword ptr [esp + 0x10]
        push ebx
        call dword ptr [fpu_sin]
        fstp dword ptr [esi + 0x5b7494]
        push ebx
        call dword ptr [fpu_cos]
        fstp dword ptr [esi + 0x5b7704]
        add esp, 0x8
        inc edi
        add esi, 0x4
        cmp edi, ebp
        mov dword ptr [esp + 0x10], edi
        jl L_4a4bce
        mov esi, dword ptr [esp + 0x18]
    L_4a4c0f:
        add esi, 0x30
        inc ebp
        cmp esi, 0x1b0
        mov dword ptr [esp + 0x14], ebp
        mov dword ptr [esp + 0x18], esi
        jl L_4a4bb8
        mov dword ptr ds:[0x56bba0], 0x0
        jmp L_4a5222
    L_4a4c32:
        lea eax, dword ptr [ebx + 0x4]
        push eax
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4a4cbb
    L_4a4c44:
        lea eax, dword ptr [ebx + 0x4]
        push edi
        push eax
        call dword ptr [list_next]
        lea ebp, dword ptr [edi + 0x18]
        mov dword ptr [esp + 0x20], eax
        push ebp
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0xc
        test esi, esi
        jz L_4a4c83
    L_4a4c64:
        push esi
        call dword ptr [list_remove]
        lea eax, dword ptr [ebx + 0x14]
        push esi
        push eax
        call dword ptr [list_push_front]
        push ebp
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x10
        test esi, esi
        jnz L_4a4c64
    L_4a4c83:
        mov eax, dword ptr [edi + 0xa0]
        test eax, eax
        jz L_4a4ca0
        push eax
        call dword ptr [send_msg2_530c50]
        add esp, 0x4
        mov dword ptr [edi + 0xa0], 0x0
    L_4a4ca0:
        push edi
        call dword ptr [list_remove]
        lea eax, dword ptr [ebx + 0xc]
        push edi
        push eax
        call dword ptr [list_push_back]
        mov edi, dword ptr [esp + 0x24]
        add esp, 0xc
        test edi, edi
        jnz L_4a4c44
    L_4a4cbb:
        mov eax, dword ptr [ebx + 0x1c]
        xor esi, esi
        cmp eax, esi
        jz L_4a4cd0
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [ebx + 0x1c], esi
    L_4a4cd0:
        mov eax, dword ptr [ebx + 0x20]
        cmp eax, esi
        jz L_4a4ce3
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x20], esi
    L_4a4ce3:
        lea ecx, dword ptr [ebx + 0xc]
        push ecx
        call dword ptr [list_free_all]
        add ebx, 0x14
        push ebx
        call dword ptr [list_free_all]
        add esp, 0x8
        jmp L_4a5222
    L_4a4cfd:
        call dword ptr [frame_seconds_avg]
        fstp dword ptr [esp + 0x18]
        add ebx, 0x4
        push ebx
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4a5222
        mov ebp, dword ptr [esp + 0x18]
    L_4a4d20:
        push esi
        push ebx
        call dword ptr [list_next]
        push ebp
        push esi
        mov edi, eax
        call dword ptr [trail_points_update_4a4370]
        add esp, 0x10
        mov esi, edi
        test edi, edi
        jnz L_4a4d20
        jmp L_4a5222
    L_4a4d3e:
        call dword ptr [global_5b7e94_get]
        lea ebp, dword ptr [ebx + 0x4]
        mov dword ptr [esp + 0x18], eax
        push ebp
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4a5222
    L_4a4d5d:
        push esi
        push ebp
        call dword ptr [list_next]
        mov edx, dword ptr [esp + 0x38]
        mov edi, eax
        mov eax, dword ptr [esp + 0x20]
        push edx
        push esi
        push ebx
        push eax
        call dword ptr [spline_draw_4a3780]
        add esp, 0x18
        mov esi, edi
        test edi, edi
        jnz L_4a4d5d
        jmp L_4a5222
    L_4a4d85:
        mov edi, dword ptr [esp + 0x30]
        xor ebp, ebp
        xor esi, esi
        cmp edi, ebp
        jz L_4a519d
        lea ecx, dword ptr [ebx + 0xc]
        push ecx
        call dword ptr [list_take_first]
        mov esi, eax
        add esp, 0x4
        cmp esi, ebp
        jnz L_4a4dc1
        mov edx, dword ptr [ebx]
        push 0xdc
        push edx
        call dword ptr [heap_alloc]
        mov esi, eax
        add esp, 0x8
        cmp esi, ebp
        jz L_4a519d
    L_4a4dc1:
        lea eax, dword ptr [ebx + 0x4]
        push esi
        push eax
        call dword ptr [list_push_back]
        mov ecx, dword ptr [edi + 0x54]
        mov dword ptr [esi + 0xd4], ebp
        mov dword ptr [esi + 0xd8], ecx
        mov al, byte ptr [edi + 0x54]
        add esp, 0x8
        test al, 0x4
        jz L_4a4e0c
        mov eax, dword ptr [edi + 0x48]
        cmp eax, 0x3
        mov dword ptr [esi + 0xc8], eax
        jnc L_4a4dfc
        mov dword ptr [esi + 0xc8], 0x3
    L_4a4dfc:
        mov eax, dword ptr [edi + 0x4c]
        cmp eax, 0x18
        mov dword ptr [esi + 0xcc], eax
        jbe L_4a4e20
        jmp L_4a4e16
    L_4a4e0c:
        mov dword ptr [esi + 0xc8], 0x3
    L_4a4e16:
        mov dword ptr [esi + 0xcc], 0x18
    L_4a4e20:
        mov eax, dword ptr [edi + 0x54]
        test ah, 0x40
        jz L_4a4eb8
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x8]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x56bc10
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        lea edx, dword ptr [esi + 0xc]
        push 0x1
        push edx
        mov ebp, dword ptr [ecx + 0x8]
        push 0x56bbec
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esi + 0x10]
        push 0x1
        push ecx
        mov ebp, dword ptr [eax + 0x8]
        push 0x56bbc8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esi + 0x14]
        push 0x1
        push eax
        mov ebp, dword ptr [edx + 0x8]
        push 0x56bba4
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        add esp, 0x10
        xor ebp, ebp
        jmp L_4a4ec4
    L_4a4eb8:
        mov dword ptr [esi + 0x14], ebp
        mov dword ptr [esi + 0x10], ebp
        mov dword ptr [esi + 0xc], ebp
        mov dword ptr [esi + 0x8], ebp
    L_4a4ec4:
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0xd0], ebp
        mov dword ptr [esi + 0x9c], ebp
        mov dword ptr [esi + 0x28], ecx
        mov dword ptr [esi + 0x24], ebx
        mov edx, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0x2c], edx
        mov al, byte ptr [edi + 0x54]
        test al, 0x41
        jnz L_4a4eef
        mov eax, dword ptr [edi + 0x18]
        mov dword ptr [esi + 0x30], eax
        jmp L_4a4ef5
    L_4a4eef:
        mov ecx, dword ptr [edi + 0x1c]
        mov dword ptr [esi + 0x30], ecx
    L_4a4ef5:
        mov edx, dword ptr [edi + 0x20]
        mov dword ptr [esi + 0x34], edx
        mov eax, dword ptr [edi + 0x24]
        mov dword ptr [esi + 0x38], eax
        mov ecx, dword ptr [edi + 0x28]
        mov dword ptr [esi + 0xb4], ecx
        mov edx, dword ptr [edi + 0x38]
        mov dword ptr [esi + 0xb8], edx
        mov eax, dword ptr [edi + 0x40]
        mov dword ptr [esi + 0xc0], eax
        mov al, byte ptr [edi + 0x54]
        test al, 0x42
        jnz L_4a4f37
        mov ecx, dword ptr [edi + 0x38]
        mov dword ptr [esi + 0xbc], ecx
        mov edx, dword ptr [edi + 0x40]
        mov dword ptr [esi + 0xc4], edx
        jmp L_4a4f49
    L_4a4f37:
        mov eax, dword ptr [edi + 0x3c]
        mov dword ptr [esi + 0xbc], eax
        mov ecx, dword ptr [edi + 0x44]
        mov dword ptr [esi + 0xc4], ecx
    L_4a4f49:
        test dword ptr [edi + 0x54], 0x842
        jz L_4a5129
        mov eax, dword ptr [esi + 0xb8]
        mov dword ptr [esp + 0x30], ebp
        mov edx, eax
        mov ecx, eax
        and edx, 0xff
        mov dword ptr [esp + 0x1c], ebp
        mov dword ptr [esp + 0x2c], edx
        mov edx, eax
        fild qword ptr [esp + 0x2c]
        shr ecx, 0x8
        and ecx, 0xff
        mov dword ptr [esp + 0x30], ebp
        fst dword ptr [esi + 0x5c]
        mov dword ptr [esp + 0x2c], ecx
        fild qword ptr [esp + 0x2c]
        shr edx, 0x10
        and edx, 0xff
        mov dword ptr [esp + 0x30], ebp
        fst dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x58]
        mov dword ptr [esp + 0x2c], edx
        fild qword ptr [esp + 0x2c]
        shr eax, 0x18
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esi + 0xbc]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esi + 0x54]
        mov dword ptr [esp + 0x30], ebp
        mov ecx, eax
        fild qword ptr [esp + 0x2c]
        and ecx, 0xff
        mov edx, eax
        mov dword ptr [esp + 0x18], ecx
        mov ecx, eax
        fst dword ptr [esp + 0x2c]
        fstp dword ptr [esi + 0x60]
        fild qword ptr [esp + 0x18]
        shr edx, 0x8
        and edx, 0xff
        mov dword ptr [esp + 0x1c], ebp
        fsub st, st(1)
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x30], ebp
        shr ecx, 0x10
        and ecx, 0xff
        fstp dword ptr [esi + 0x6c]
        shr eax, 0x18
        fstp st
        fild qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], ebp
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x68]
        fild qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esi + 0xc0]
        mov dword ptr [esp + 0x1c], ebp
        mov edx, eax
        fsub dword ptr [esp + 0x28]
        and edx, 0xff
        mov ecx, eax
        shr ecx, 0x8
        and ecx, 0xff
        fstp dword ptr [esi + 0x64]
        fild qword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], edx
        mov edx, eax
        shr edx, 0x10
        and edx, 0xff
        fstp dword ptr [esi + 0x70]
        fild qword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], ecx
        mov dword ptr [esp + 0x30], ebp
        fst dword ptr [esi + 0x7c]
        fild qword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x30], ebp
        fst dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x78]
        fild qword ptr [esp + 0x2c]
        fst dword ptr [esp + 0x28]
        fstp dword ptr [esi + 0x74]
        shr eax, 0x18
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [esi + 0xc4]
        mov dword ptr [esp + 0x30], ebp
        mov ecx, eax
        fild qword ptr [esp + 0x2c]
        and ecx, 0xff
        mov dword ptr [esp + 0x1c], ebp
        mov dword ptr [esp + 0x18], ecx
        mov edx, eax
        fst dword ptr [esp + 0x2c]
        fstp dword ptr [esi + 0x80]
        fild qword ptr [esp + 0x18]
        shr edx, 0x8
        and edx, 0xff
        mov dword ptr [esp + 0x1c], ebp
        fsub st, st(1)
        mov dword ptr [esp + 0x18], edx
        mov ecx, eax
        shr ecx, 0x10
        and ecx, 0xff
        fstp dword ptr [esi + 0x8c]
        shr eax, 0x18
        fstp st
        fild qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x1c], ebp
        fsub dword ptr [esp + 0x24]
        fstp dword ptr [esi + 0x88]
        fild qword ptr [esp + 0x18]
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x1c], ebp
        fsub dword ptr [esp + 0x28]
        fstp dword ptr [esi + 0x84]
        fild qword ptr [esp + 0x18]
        fsub dword ptr [esp + 0x2c]
        fstp dword ptr [esi + 0x90]
    L_4a5129:
        mov dword ptr [esi + 0x3c], ebp
        mov edx, dword ptr [edi + 0x2c]
        mov dword ptr [esi + 0x44], edx
        fld dword ptr [edi + 0x2c]
        fcomp dword ptr ds:[0x55c324]
        fld dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x40
        jnz L_4a514b
        fdiv dword ptr [edi + 0x2c]
    L_4a514b:
        fstp dword ptr [esi + 0x50]
        fld dword ptr [edi + 0x30]
        fmul dword ptr [esi + 0x44]
        lea eax, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x20], ebp
        push eax
        mov dword ptr [esi + 0xa0], ebp
        fstp dword ptr [esi + 0x48]
        call dword ptr [list_init]
        mov eax, dword ptr [esi + 0xd8]
        add esp, 0x4
        test ah, 0x2
        jz L_4a518f
        mov ecx, dword ptr [edi + 0x50]
        push edi
        push ecx
        push esi
        call dword ptr [marker_obj_create_4a4800]
        add esp, 0xc
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    L_4a518f:
        lea edx, dword ptr [edi + 0xc]
        push edx
        push edi
        push esi
        call dword ptr [node_add_pos_pair_4a46f0]
        add esp, 0xc
    L_4a519d:
        mov eax, esi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    L_4a51a7:
        sub eax, 0x1314
        jz L_4a51c7
        sub eax, 0x2
        jz L_4a5222
        dec eax
        jnz L_4a5222
        mov eax, dword ptr [esp + 0x30]
        test eax, eax
        jz L_4a5222
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr [eax + 0x8], ecx
        jmp L_4a5222
    L_4a51c7:
        mov esi, dword ptr [esp + 0x30]
        lea edi, dword ptr [esi + 0x18]
        push edi
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4a51f2
    L_4a51db:
        mov edx, dword ptr [esi + 0x24]
        push eax
        push edx
        call dword ptr [list_move_front_14_4a4350]
        push edi
        call dword ptr [list_first]
        add esp, 0xc
        test eax, eax
        jnz L_4a51db
    L_4a51f2:
        mov eax, dword ptr [esi + 0xa0]
        test eax, eax
        jz L_4a520f
        push eax
        call dword ptr [send_msg2_530c50]
        add esp, 0x4
        mov dword ptr [esi + 0xa0], 0x0
    L_4a520f:
        push esi
        call dword ptr [list_remove]
        add ebx, 0xc
        push esi
        push ebx
        call dword ptr [list_push_back]
        add esp, 0xc
    L_4a5222:
        mov ecx, dword ptr [esp + 0x2c]
        mov edx, dword ptr [esp + 0x30]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x40]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x34]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x34]
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x10
        ret
    }
}
RE_HOOK(0x4a4b10, entry_f2_message_4a4b10, "83 ec 10 53 55 56");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4a.cpp, slot_ready_bit10_4acf10).
// Ruft u. a. message_deliver_children_537d10, chain_405570, input_dispatch_82f_all_4055b0, object_remove_by_key_5391e0;
// Texte "hud/hud.b2d", ">>>>>>>>>>>>>>%s"; 7 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4a73d0
__declspec(naked) int __cdecl fn_4a73d0() {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x188
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x1a0]
        push ebp
        mov ebp, dword ptr [eax + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x1a0]
        push edi
        mov edi, dword ptr [esp + 0x1a8]
        cmp esi, 0x72c
        ja L_4a8008
        cmp esi, 0x72c
        jz L_4a7fe4
        cmp esi, 0x71e
        ja L_4a7b3f
        jz L_4a7b14
        cmp esi, 0x715
        ja L_4a7964
        jz L_4a7933
        cmp esi, 0x8
        ja L_4a7896
        jz L_4a7806
        mov eax, esi
        dec eax
        jz L_4a756c
        dec eax
        jz L_4a747c
        sub eax, 0x5
        jnz L_4a8f63
        mov eax, dword ptr [esp + 0x1a0]
        sub esp, 0xc
        mov edx, esp
        push eax
        push ecx
        mov dword ptr [edx], esi
        mov dword ptr [edx + 0x4], edi
        mov dword ptr [edx + 0x8], ebx
        call dword ptr [message_deliver_children_537d10]
        add esp, 0x14
        jmp L_4a8f63
    L_4a747c:
        xor eax, eax
        lea ebx, dword ptr [ebp + 0x44]
        mov dword ptr [ebp + 0x3058], eax
        mov dword ptr [ebp + 0x305c], eax
        mov dword ptr [esp + 0x18], 0x15
    L_4a7495:
        mov ecx, dword ptr [ebx]
        push ecx
        call dword ptr [chain_405570]
        mov edx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        add esp, 0x4
        mov edx, dword ptr [edx + 0x64]
        add ebx, 0x4
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea edi, dword ptr [eax + 0x94]
        mov eax, dword ptr [esp + 0x18]
        lea esi, dword ptr [edx + 0x68]
        mov ecx, 0xd
        dec eax
        rep movsd
        mov dword ptr [esp + 0x18], eax
        jnz L_4a7495
        mov eax, dword ptr [ebp + 0x40]
        xor esi, esi
        push esi
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [ebp + 0x1644]
        push esi
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [ebp + 0x1d1c]
        push esi
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebp + 0x1120]
        push esi
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        push 0x27072707
        call dword ptr [object_remove_by_key_5391e0]
        mov eax, dword ptr [ebp + 0xc]
        add esp, 0x24
        cmp eax, esi
        jz L_4a752f
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebp + 0xc], esi
    L_4a752f:
        mov ecx, dword ptr [ebp + 0x10]
        push ecx
        call dword ptr [names_lists_free_403730]
        mov eax, dword ptr [ebp + 0x8]
        add esp, 0x4
        cmp eax, esi
        jz L_4a754e
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebp + 0x8], esi
    L_4a754e:
        mov eax, dword ptr [ebp + 0x4]
        cmp eax, esi
        jz L_4a7561
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebp + 0x4], esi
    L_4a7561:
        mov dword ptr ds:[0x5b79c0], esi
        jmp L_4a8f63
    L_4a756c:
        mov ebx, dword ptr [esp + 0x19c]
        mov ecx, 0xc1f
        xor eax, eax
        mov edi, ebp
        mov dword ptr ds:[0x5b79c0], ebx
        rep stosd
        mov dword ptr [ebp], ebx
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x34]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x3c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x38]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x40]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x28]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x2c]
        push 0x0
        lea eax, dword ptr [esp + 0x4c]
        push edx
        push eax
        push 0x41200000
        push 0x4
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebp + 0x4], eax
        mov edx, dword ptr [ebx + 0x2c]
        push edx
        push 0x0
        push 0x4a90f0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov dword ptr [ebp + 0x8], eax
        or eax, 0xffffffff
        mov dword ptr [ebp + 0x38], eax
        mov dword ptr [ebp + 0x2e3c], eax
        mov dword ptr [ebp + 0x2e40], eax
        mov edi, 0x1
        mov dword ptr [ebp + 0x2e44], eax
        mov dword ptr [ebp + 0x1d10], edi
        mov edx, dword ptr [ebp + 0x1c]
        mov eax, 0x380
        or edx, 0x40
        push ebp
        mov dword ptr [ebp + 0x1c], edx
        mov dword ptr [ebp + 0x28], eax
        mov dword ptr [ebp + 0x2c], eax
        call dword ptr [fieldf70_clear_4addf0]
        push 0x56c92c
        push 0x56c918
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x4]
        add esp, 0x44
        push 0x16
        push 0x56be60
        push 0x56bd58
        push eax
        push ebx
        push 0x56c92c
        call dword ptr [names_lists_create_403610]
        push ebx
        push ebp
        mov dword ptr [ebp + 0x10], eax
        mov dword ptr [ebp + 0x14], 0x0
        call dword ptr [panel_build_4ad2a0]
        push ebx
        push ebp
        call dword ptr [panel_init_1644_4ad520]
        push ebx
        push ebp
        call dword ptr [panel_init_obj_slots_4ad880]
        push ebx
        push ebp
        call dword ptr [panel_slots_init_4ada40]
        push ebp
        call dword ptr [owner_slots_flag400_set_4ae240]
        mov esi, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [esi + 0xc]
        mov eax, dword ptr [ecx + 0x18]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [ebp + 0x20], eax
        mov edx, dword ptr [esi + 0xc]
        add esp, 0x40
        mov eax, dword ptr [edx + 0x48]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        mov dword ptr [ebp + 0x24], eax
        mov eax, dword ptr [esi + 0xc]
        mov eax, dword ptr [eax + 0x3c]
        add eax, 0x58
        push eax
        call dword ptr [list_first]
        push 0x0
        push 0x0
        push 0x723
        push ebx
        mov dword ptr [ebp + 0x2e34], eax
        call dword ptr [input_dispatch]
        push edi
        push 0x0
        push edi
        push ebx
        mov dword ptr [ebp + 0x18], edi
        mov dword ptr [ebp + 0x3068], 0x0
        call dword ptr [timer_add_537610]
        lea esi, dword ptr [ebp + 0x2f4c]
        push 0x5b188c
        push esi
        mov dword ptr [ebp + 0xc], eax
        call dword ptr [strcpy_5453b0]
        push 0x0
        mov dword ptr [ebp + 0x2e48], esi
        call dword ptr [input_dispatch_14_479fe0]
        add esp, 0x34
        mov dword ptr [esp + 0x2c], 0x3f800000
        mov dword ptr [esp + 0x30], 0x3f800000
        mov dword ptr [esp + 0x20], 0x0
        mov dword ptr [esp + 0x24], 0x0
        mov dword ptr [esp + 0x10], 0x3f800000
        mov dword ptr [esp + 0x14], 0x3f800000
        lea esi, dword ptr [ebp + 0x3070]
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push edi
        push esi
        push 0x56c8fc
        mov ebx, dword ptr [ecx + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov eax, dword ptr [esi]
        add esp, 0x10
        test eax, eax
        jnz L_4a77cb
        push 0x56c8fc
        push 0x56c8d8
        call dword ptr [bt_log]
        add esp, 0x8
    L_4a77cb:
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        lea eax, dword ptr [esp + 0x14]
        push edx
        lea ecx, dword ptr [esp + 0x34]
        push eax
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push 0x27072707
        push 0x27072707
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x1c
        mov dword ptr [ebp + 0x3074], eax
        call dword ptr [frame_stats_warmup]
        jmp L_4a8f63
    L_4a7806:
        call dword ptr [frame_seconds_get]
        fld st
        fadd dword ptr [ebp + 0x3078]
        xor ecx, ecx
        fstp dword ptr [ebp + 0x3078]
        fld st
        fadd dword ptr [ebp + 0x14]
        fstp dword ptr [ebp + 0x14]
        fld dword ptr [ebp + 0x304c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a7857
        fld dword ptr [ebp + 0x304c]
        fsub st, st(1)
        fst dword ptr [ebp + 0x304c]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4a7857
        mov dword ptr [ebp + 0x304c], ecx
    L_4a7857:
        fld dword ptr [ebp + 0x3050]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a8f61
        fsubr dword ptr [ebp + 0x3050]
        fst dword ptr [ebp + 0x3050]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jz L_4a8f63
        mov dword ptr [ebp + 0x3050], ecx
        jmp L_4a8f63
    L_4a7896:
        sub esi, 0x713
        jz L_4a78e0
        dec esi
        jnz L_4a8f63
        mov eax, dword ptr [ebp + 0x40]
        push 0x0
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [ebp + 0x1644]
        push 0x0
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [ebp + 0x1d1c]
        push 0x0
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x18
        mov dword ptr [ebp + 0x18], 0x0
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4a8f63
    L_4a78e0:
        mov eax, dword ptr [ebp + 0x30]
        push eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov ecx, dword ptr [ebp + 0x40]
        push 0x1
        push ecx
        mov esi, eax
        mov dword ptr [ebp + 0x18], 0x1
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        test esi, esi
        jz L_4a7929
        mov edx, dword ptr [ebp + 0x1644]
        push 0x1
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebp + 0x1d1c]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
    L_4a7929:
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4a8f63
    L_4a7933:
        mov eax, dword ptr [ebp + 0x18]
        push 0x0
        test eax, eax
        push 0x0
        jz L_4a7951
        push 0x714
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a7951:
        push 0x713
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a7964:
        add esi, 0xfffff8ea
        cmp esi, 0x7
        ja L_4a8f63
        cmp esi, 0
        je L_4a7af0
        cmp esi, 1
        je L_4a7afe
        cmp esi, 2
        je L_4a8f63
        cmp esi, 3
        je L_4a8f63
        cmp esi, 4
        je L_4a797a
        cmp esi, 5
        je L_4a79bc
        cmp esi, 6
        je L_4a7a91
        cmp esi, 7
        je L_4a7ad4
        int 3  // Sprungtabelle 0x4a8fa8 (8 Einträge), esi vorher geprüft
    L_4a797a:
        cmp edi, 0x1
        jc L_4a8357
        cmp edi, 0x9
        ja L_4a8357
        push edi
        push 0x56c8c4
        call dword ptr [bt_log]
        mov ecx, dword ptr [edi*4 + 0x56bd10]
        add esp, 0x8
        push ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog_sync_from_prog0_48ef10]
        mov ecx, dword ptr [esp + 0x1a4]
        add esp, 0x8
        jmp L_4a8357
    L_4a79bc:
        cmp edi, 0x1
        mov dword ptr [esp + 0x18], 0x0
        jc L_4a7a88
        cmp edi, 0x9
        ja L_4a7a88
        lea esi, dword ptr [esp + 0x44]
        lea ebx, dword ptr [ebp + 0xdbc]
        mov dword ptr [esp + 0x10], 0x15
    L_4a79e8:
        mov edx, dword ptr [ebx]
        push edx
        call dword ptr [send_11a_field40_4ae370]
        add esp, 0x4
        test eax, eax
        jz L_4a7a11
        test dword ptr [eax + 0x18], 0x800000
        jz L_4a7a11
        mov ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x10]
        inc ecx
        mov dword ptr [esi], eax
        mov dword ptr [esp + 0x18], ecx
        add esi, 0x4
    L_4a7a11:
        mov eax, dword ptr [esp + 0x10]
        add ebx, 0x14
        dec eax
        mov dword ptr [esp + 0x10], eax
        jnz L_4a79e8
        push edi
        push 0x56c8c4
        call dword ptr [bt_log]
        mov ecx, dword ptr [edi*4 + 0x56bd10]
        add esp, 0x8
        push ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog_sync_from_prog0_48ef10]
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x8
        test eax, eax
        jle L_4a7a88
        lea esi, dword ptr [esp + 0x44]
        mov edi, eax
    L_4a7a51:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4a7a82
        mov ecx, dword ptr [eax + 0xcc]
        test ecx, ecx
        jz L_4a7a82
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        push eax
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4a7a82:
        add esi, 0x4
        dec edi
        jnz L_4a7a51
    L_4a7a88:
        or dword ptr [ebp + 0x28], 0x8
        jmp L_4a7ce8
    L_4a7a91:
        cmp edi, 0x1
        jc L_4a8f63
        cmp edi, 0x9
        ja L_4a8f63
        push edi
        push 0x56c8b0
        call dword ptr [bt_log]
        mov eax, dword ptr [edi*4 + 0x56bd10]
        add esp, 0x8
        push eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [store_prog_direction_48e910]
        add esp, 0x8
        lea ecx, dword ptr [edi + 0x7]
        mov edx, 0x1
        jmp L_4a8880
    L_4a7ad4:
        mov ebp, dword ptr [ebp + 0xdbc]
        test ebp, ebp
        jz L_4a8104
        mov eax, dword ptr [ebp + 0x40]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a7af0:
        mov eax, dword ptr [ebp + 0x18]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a7afe:
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [eax + 0xc]
        mov edx, dword ptr [ecx]
        mov eax, dword ptr [edx + 0x50]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a7b14:
        mov eax, dword ptr [ebp + 0xdbc]
        push eax
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        test eax, eax
        jz L_4a8104
        mov eax, dword ptr [eax + 0x18]
        shr eax, 0x17
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a7b3f:
        add esi, 0xfffff8e1
        cmp esi, 0xc
        ja L_4a8f63
        cmp esi, 0
        je L_4a7d06
        cmp esi, 1
        je L_4a7ca7
        cmp esi, 2
        je L_4a7cbf
        cmp esi, 3
        je L_4a8f63
        cmp esi, 4
        je L_4a7b55
        cmp esi, 5
        je L_4a7bff
        cmp esi, 6
        je L_4a7c0a
        cmp esi, 7
        je L_4a7c6c
        cmp esi, 8
        je L_4a7d30
        cmp esi, 9
        je L_4a7f7b
        cmp esi, 10
        je L_4a7f6e
        cmp esi, 11
        je L_4a7f61
        cmp esi, 12
        je L_4a7fb6
        int 3  // Sprungtabelle 0x4a8fc8 (13 Einträge), esi vorher geprüft
    L_4a7b55:
        push ebp
        call dword ptr [rects_update_screen_4ad1f0]
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slots_swap_best_count6_all_4b0850]
        add esp, 0x8
        push ebp
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [ebp + 0x40]
        push eax
        push ecx
        call dword ptr [slots_refresh_4ab0c0]
        add esp, 0xc
        push ebp
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edx, dword ptr [ebp + 0x1644]
        push eax
        push edx
        call dword ptr [panel_slots_refresh_4ab3c0]
        add esp, 0xc
        push ebp
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        mov eax, dword ptr [ebp + 0x1d1c]
        push eax
        call dword ptr [panel_slot_buttons_update_4ab6f0]
        mov eax, dword ptr [ebp + 0x18]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4a8f63
        mov ecx, dword ptr [ebp + 0x30]
        push ecx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov edx, dword ptr [ebp + 0x40]
        push 0x1
        push edx
        mov esi, eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        test esi, esi
        jz L_4a8f63
        mov eax, dword ptr [ebp + 0x1644]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [ebp + 0x1d1c]
        push 0x1
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        jmp L_4a8f63
    L_4a7bff:
        mov dword ptr [ebp + 0x306c], edi
        jmp L_4a8357
    L_4a7c0a:
        lea edi, dword ptr [ebp + 0xdbc]
        mov ebx, 0x15
    L_4a7c15:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [send_11a_if_cc_4ae390]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4a7c64
        test dword ptr [esi + 0x18], 0x800000
        jnz L_4a7c37
        mov eax, dword ptr [ebp + 0x28]
        or al, 0x8
        mov dword ptr [ebp + 0x28], eax
    L_4a7c37:
        mov eax, dword ptr [esi + 0x14]
        push eax
        push esi
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x1
        push 0x283
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4a7c64:
        add edi, 0x14
        dec ebx
        jnz L_4a7c15
        jmp L_4a7ce8
    L_4a7c6c:
        push 0x0
        push 0x0
        push 0x11e
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ebx, dword ptr [ebp + 0x28]
        mov eax, dword ptr [esp + 0x1ac]
        push 0x0
        push 0x0
        or ebx, 0x8
        push 0x723
        push eax
        mov dword ptr [ebp + 0x28], ebx
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_4a8f63
    L_4a7ca7:
        push ebp
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [ebp + 0x40]
        push eax
        push ecx
        call dword ptr [slots_refresh_4ab0c0]
        add esp, 0xc
        jmp L_4a8f63
    L_4a7cbf:
        push edi
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4a7ce8
        mov eax, dword ptr [eax + 0xcc]
        test eax, eax
        jz L_4a7ce8
        push 0x0
        push 0x0
        push 0x419
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4a7ce8:
        mov edx, dword ptr [esp + 0x19c]
        push 0x0
        push 0x0
        push 0x723
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a7d06:
        mov eax, dword ptr [ebp + 0xdbc]
        push eax
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        test eax, eax
        jz L_4a8104
        mov eax, dword ptr [eax + 0x18]
        shr eax, 0x1
        and eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a7d30:
        mov esi, 0x1
        mov ecx, ebx
        shl esi, cl
        mov ecx, dword ptr [ebp + 0x30]
        push ecx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        add esp, 0x8
        test eax, eax
        jz L_4a8f63
        mov eax, dword ptr [ebp + 0x38]
        cmp eax, -0x1
        jz L_4a8f63
        test edi, edi
        jz L_4a7d98
        lea edx, dword ptr [eax + eax*4 + 0x370]
        test dword ptr [ebp + edx*4], esi
        jz L_4a8f63
        mov eax, dword ptr [ebp + ebx*4 + 0x1d20]
        mov ecx, dword ptr [esp + 0x19c]
        push 0x0
        push eax
        push 0x81f
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a7d98:
        lea edx, dword ptr [eax + eax*4]
        mov ebx, dword ptr [ebp + edx*4 + 0xdc4]
        test ebx, esi
        jz L_4a7e5e
        xor edi, edi
        test esi, 0x10000
        jz L_4a7deb
        lea eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr [owner_flags28_bit24_4ae3c0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4a8f63
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jnz L_4a7deb
    L_4a7dd2:
        push 0x0
        push 0x10000000
        push 0x283
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        jmp L_4a8f63
    L_4a7deb:
        test esi, 0x80000000
        jz L_4a7e26
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        call dword ptr [owner_flags28_bit23_4ae3f0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4a7e26
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jnz L_4a7e26
    L_4a7e0d:
        push 0x0
        push 0x20000000
        push 0x283
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        jmp L_4a8f63
    L_4a7e26:
        cmp esi, 0x1
        jz L_4a7e3a
    L_4a7e2b:
        test bl, 0x1
        jz L_4a7e31
        inc edi
    L_4a7e31:
        shr esi, 0x1
        shr ebx, 0x1
        cmp esi, 0x1
        jnz L_4a7e2b
    L_4a7e3a:
        mov edx, dword ptr [ebp + edi*4 + 0x1d54]
        mov eax, dword ptr [esp + 0x19c]
        push 0x0
        push edx
        push 0x81f
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a7e5e:
        test esi, 0x10000
        jz L_4a7ebc
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        call dword ptr [owner_flags28_bit24_4ae3c0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4a8f63
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jz L_4a7dd2
        call dword ptr [global_5b7ed0_get]
        mov edx, dword ptr [eax + 0x2c]
        push 0x0
        push 0x3b
        mov esi, dword ptr [edx + 0x8]
        call dword ptr [sound_play_slot_plain_4f4870]
        push 0x56c888
        call dword ptr [bt_log]
        add esp, 0xc
        mov dword ptr [esi + 0x50], 0x2
        mov dword ptr [esi + 0x68], 0x20
        jmp L_4a8f63
    L_4a7ebc:
        test esi, 0x8000
        jz L_4a7f11
        lea eax, dword ptr [esp + 0x10]
        push eax
        call dword ptr [owner_flags28_bit23_4ae3f0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4a8f63
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jz L_4a7e0d
        call dword ptr [global_5b7ed0_get]
        mov ecx, dword ptr [eax + 0x2c]
        push 0x56c85c
        mov esi, dword ptr [ecx + 0x8]
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x2
        mov dword ptr [esi + 0x68], 0x1f
        jmp L_4a8f63
    L_4a7f11:
        test esi, 0x2000
        jz L_4a8f63
        mov eax, dword ptr [ebp + 0x28]
        test ah, 0x8
        jnz L_4a8f63
        call dword ptr [counter_below_field_9c_4f22a0]
        test eax, eax
        jz L_4a8f63
        call dword ptr [global_5b7ed0_get]
        mov edx, dword ptr [eax + 0x2c]
        push 0x56c834
        mov esi, dword ptr [edx + 0x8]
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x4
        mov dword ptr [esi + 0x68], 0x1c
        jmp L_4a8f63
    L_4a7f61:
        mov eax, dword ptr [ebp + 0x1c]
        and al, 0xbf
        mov dword ptr [ebp + 0x1c], eax
        jmp L_4a8f63
    L_4a7f6e:
        mov eax, dword ptr [ebp + 0x1c]
        or al, 0x40
        mov dword ptr [ebp + 0x1c], eax
        jmp L_4a8f63
    L_4a7f7b:
        push 0x0
        push edi
        push 0x21e
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        call dword ptr [min_dist_4811e0]
        fstp dword ptr [esp + 0x10]
        cmp edi, 0x1
        ja L_4a8f63
        lea eax, dword ptr [esp + 0x10]
        push 0x0
        push eax
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        jmp L_4a8f63
    L_4a7fb6:
        lea ecx, dword ptr [ebp + 0x2f4c]
        push edi
        push ecx
        call dword ptr [strcpy_5453b0]
        mov eax, dword ptr [ebp + 0x28]
        add esp, 0x8
        test ebx, ebx
        jz L_4a7ffb
        and eax, 0xffefffff
        mov dword ptr [ebp + 0x3050], 0x3f800000
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a7fe4:
        mov eax, dword ptr [ebp + 0x28]
        test eax, 0x100000
        jz L_4a7ffb
        and eax, 0xffefffff
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a7ffb:
        or eax, 0x100000
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a8008:
        cmp esi, 0x81f
        ja L_4a8b4b
        jz L_4a8552
        add esi, 0xfffff8d3
        cmp esi, 0x11
        ja L_4a8f63
        cmp esi, 0
        je L_4a8121
        cmp esi, 1
        je L_4a82f4
        cmp esi, 2
        je L_4a831c
        cmp esi, 3
        je L_4a8076
        cmp esi, 4
        je L_4a8030
        cmp esi, 5
        je L_4a815d
        cmp esi, 6
        je L_4a818f
        cmp esi, 7
        je L_4a8344
        cmp esi, 8
        je L_4a836e
        cmp esi, 9
        je L_4a8389
        cmp esi, 10
        je L_4a8397
        cmp esi, 11
        je L_4a83b5
        cmp esi, 12
        je L_4a83d3
        cmp esi, 13
        je L_4a83f1
        cmp esi, 14
        je L_4a840f
        cmp esi, 15
        je L_4a8431
        cmp esi, 16
        je L_4a8f63
        cmp esi, 17
        je L_4a848f
        int 3  // Sprungtabelle 0x4a8ffc (18 Einträge), esi vorher geprüft
    L_4a8030:
        mov edx, dword ptr [edi*4 + 0x56bd38]
        push edx
        push edi
        push 0x56c81c
        call dword ptr [bt_log]
        mov eax, dword ptr [edi*4 + 0x56bd38]
        add esp, 0xc
        push eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [align_prog_to_entry_48edf0]
        push 0x2
        push 0x4
        push 0x283
        call dword ptr [send_125_49ab80]
        add esp, 0x14
        mov edx, 0x1
        mov ecx, edi
        jmp L_4a8880
    L_4a8076:
        mov edi, dword ptr [esp + 0x1a8]
        mov esi, 0x1f4
    L_4a8082:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov eax, dword ptr [eax + esi*1]
        cmp dword ptr [eax + 0x40], edi
        jz L_4a80b9
        add esi, 0x4
        cmp esi, 0x20c
        jl L_4a8082
        mov esi, 0x20c
    L_4a809f:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [eax + esi*1]
        cmp dword ptr [ecx + 0x40], edi
        jz L_4a80c9
        add esi, 0x4
        cmp esi, 0x224
        jl L_4a809f
        jmp L_4a80d9
    L_4a80b9:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a80c9:
        mov eax, 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a80d9:
        mov esi, 0x224
    L_4a80de:
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edx, dword ptr [eax + esi*1]
        cmp dword ptr [edx + 0x40], edi
        jz L_4a8111
        add esi, 0x4
        cmp esi, 0x23c
        jl L_4a80de
        push edi
        push 0x56c7cc
        call dword ptr [bt_log]
        add esp, 0x8
    L_4a8104:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a8111:
        mov eax, 0x3
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a8121:
        mov dword ptr [esp + 0x20], ebx
        mov dword ptr [esp + 0x24], 0x0
        fild qword ptr [esp + 0x20]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4a8f61
        fstp dword ptr [ebp + 0x304c]
        add ebp, 0x2e4c
        push edi
        push ebp
        call dword ptr [strcpy_5453b0]
        add esp, 0x8
        jmp L_4a8f63
    L_4a815d:
        push 0x0
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        test ebx, ebx
        jz L_4a817e
    L_4a816d:
        mov eax, dword ptr [ebp + 0x1c]
        test al, 0x8
        jz L_4a8185
    L_4a8174:
        and al, 0xf7
        mov dword ptr [ebp + 0x1c], eax
        jmp L_4a8f63
    L_4a817e:
        mov eax, dword ptr [ebp + 0x1c]
        test edi, edi
        jz L_4a8174
    L_4a8185:
        or al, 0x8
        mov dword ptr [ebp + 0x1c], eax
        jmp L_4a8f63
    L_4a818f:
        xor ebx, ebx
        xor esi, esi
        mov dword ptr [esp + 0x10], ebx
        call dword ptr [global_5b7ec4_get]
        mov eax, dword ptr [edi + 0x1c]
        test al, 0x1
        jz L_4a81a5
        mov esi, edi
    L_4a81a5:
        test al, 0x2
        jz L_4a81c2
        mov ecx, dword ptr [edi + 0xc]
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [edi + 0x14]
        mov dword ptr [esp + 0x24], edx
        mov dword ptr [esp + 0x28], ecx
        lea ebx, dword ptr [esp + 0x20]
    L_4a81c2:
        test al, 0x4
        jz L_4a81cd
        lea edx, dword ptr [edi + 0x18]
        mov dword ptr [esp + 0x10], edx
    L_4a81cd:
        mov eax, dword ptr [ebp + 0x28]
        test al, 0x40
        jnz L_4a82ce
        or al, 0x40
        mov dword ptr [ebp + 0x28], eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [progs_assign_units_48f270]
        add esp, 0x8
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [progs_assign_units_48f270]
        add esp, 0x8
        push 0x0
        push 0x0
        push 0x725
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        add esp, 0x14
        test esi, esi
        jz L_4a8269
        fld dword ptr [esi + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x4]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [esi]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x56c798
        call dword ptr [bt_log]
        add esp, 0x1c
    L_4a8269:
        test ebx, ebx
        jz L_4a8294
        fld dword ptr [ebx + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebx + 0x4]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebx]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x56c764
        call dword ptr [bt_log]
        add esp, 0x1c
    L_4a8294:
        mov eax, dword ptr [esp + 0x10]
        test eax, eax
        jz L_4a82b1
        fld dword ptr [eax]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x56c740
        call dword ptr [bt_log]
        add esp, 0xc
    L_4a82b1:
        mov edi, dword ptr [edi + 0x20]
        test edi, edi
        jz L_4a82bb
        push edi
        jmp L_4a82c1
    L_4a82bb:
        mov eax, dword ptr ds:[0x56bd38]
        push eax
    L_4a82c1:
        push 0x56c724
        call dword ptr [bt_log]
        add esp, 0x8
    L_4a82ce:
        mov eax, dword ptr [ebp + 0x1c]
        mov ecx, dword ptr [esp + 0x19c]
        push 0x0
        push 0x0
        or al, 0x8
        push 0x723
        push ecx
        mov dword ptr [ebp + 0x1c], eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a82f4:
        call dword ptr [global_5b7ed0_get]
        mov edx, dword ptr [eax + 0x2c]
        push 0x0
        push 0x0
        push 0x275
        mov eax, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x50], 0x0
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        jmp L_4a8f63
    L_4a831c:
        call dword ptr [global_5b7ed0_get]
        mov ecx, dword ptr [eax + 0x2c]
        push 0x0
        push 0x0
        push 0x256
        mov edx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x50], 0x0
        call dword ptr [send_125_49ab80]
        add esp, 0xc
        jmp L_4a8f63
    L_4a8344:
        mov eax, dword ptr [ebp + 0x28]
        test ah, 0x2
        jz L_4a8351
        and ah, 0xfd
        jmp L_4a8354
    L_4a8351:
        or ah, 0x2
    L_4a8354:
        mov dword ptr [ebp + 0x28], eax
    L_4a8357:
        push 0x0
        push 0x0
        push 0x723
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a836e:
        call dword ptr [global_5b7ed0_get]
        mov eax, dword ptr [eax + 0x2c]
        xor ecx, ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ebp + 0x2e38], ecx
        mov dword ptr [eax + 0x50], ecx
        jmp L_4a8f63
    L_4a8389:
        mov eax, dword ptr [ebp + 0x3c]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a8397:
        mov eax, dword ptr [ebp + 0x28]
        cmp edi, 0x1
        jnz L_4a83aa
        and ah, 0xfb
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a83aa:
        or ah, 0x4
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a83b5:
        mov eax, dword ptr [ebp + 0x28]
        cmp edi, 0x1
        jnz L_4a83c8
        and ah, 0xf7
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a83c8:
        or ah, 0x8
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a83d3:
        mov eax, dword ptr [ebp + 0x28]
        cmp edi, 0x1
        jnz L_4a83e6
        and ah, 0xbf
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a83e6:
        or ah, 0x40
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a83f1:
        mov eax, dword ptr [ebp + 0x28]
        cmp edi, 0x1
        jnz L_4a8404
        or ah, 0x80
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a8404:
        and ah, 0x7f
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a840f:
        mov eax, dword ptr [ebp + 0x28]
        cmp edi, 0x1
        jnz L_4a8424
        and eax, 0xfffeffff
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a8424:
        or eax, 0x10000
        mov dword ptr [ebp + 0x28], eax
        jmp L_4a8f63
    L_4a8431:
        push edi
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        add esp, 0x8
        test eax, eax
        jz L_4a8f63
        mov dword ptr [ebp + 0x1d14], 0x0
        mov ecx, dword ptr [eax + 0x44]
        test cl, 0x80
        jnz L_4a8472
        cmp dword ptr [eax + 0x90], ebx
        jnz L_4a8472
        or cl, 0x80
        mov dword ptr [eax + 0x44], ecx
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4a8f63
    L_4a8472:
        test ch, 0x1
        jnz L_4a8485
        cmp dword ptr [eax + 0x94], ebx
        jnz L_4a8485
        or ch, 0x1
        mov dword ptr [eax + 0x44], ecx
    L_4a8485:
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4a8f63
    L_4a848f:
        push 0x0
        push 0x3b
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        add ebp, 0xdbc
        mov ebx, 0x15
    L_4a84a6:
        mov esi, dword ptr [ebp]
        push esi
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        mov edi, eax
        test esi, esi
        jz L_4a853e
        test edi, edi
        jz L_4a853e
        test dword ptr [edi + 0x18], 0x800000
        jz L_4a853e
        mov ecx, dword ptr [esi + 0x8c]
        mov edx, dword ptr [esi + 0x88]
        mov eax, dword ptr [edi + 0xcc]
        push ecx
        push edx
        push 0x247
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4a853e
        push eax
        call dword ptr [entry_flag1_or_minus1_4ab320]
        add esp, 0x4
        sub eax, 0x0
        jz L_4a851c
        dec eax
        jnz L_4a853e
        mov esi, dword ptr [esi + 0x88]
        cmp esi, -0x1
        jz L_4a853e
        mov ecx, dword ptr [edi + 0xcc]
        push 0x1
        push esi
        push 0x246
        push ecx
        jmp L_4a8536
    L_4a851c:
        mov esi, dword ptr [esi + 0x8c]
        cmp esi, -0x1
        jz L_4a853e
        mov edx, dword ptr [edi + 0xcc]
        push 0x1
        push esi
        push 0x246
        push edx
    L_4a8536:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4a853e:
        add ebp, 0x14
        dec ebx
        jnz L_4a84a6
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4a8f63
    L_4a8552:
        mov dword ptr [esp + 0x18], 0x0
        call dword ptr [global_5b7ed0_get]
        mov eax, dword ptr [eax + 0x2c]
        push 0x0
        push 0x3b
        mov ebx, dword ptr [eax + 0x8]
        call dword ptr [sound_play_slot_plain_4f4870]
        push 0x1
        call dword ptr [input_device_at]
        add esp, 0xc
        mov dword ptr [esp + 0x10], eax
        test eax, eax
        jz L_4a85af
        mov ecx, eax
        push 0x1d
        push ecx
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jnz L_4a85a7
        mov edx, dword ptr [esp + 0x10]
        push 0x9d
        push edx
        call dword ptr [table280_bit7_533480]
        add esp, 0x8
        test eax, eax
        jz L_4a85af
    L_4a85a7:
        mov dword ptr [esp + 0x18], 0x1
    L_4a85af:
        mov eax, dword ptr [ebx + 0x50]
        dec eax
        cmp eax, 0x4
        ja L_4a8651
        cmp eax, 0
        je L_4a85d9
        cmp eax, 1
        je L_4a864a
        cmp eax, 2
        je L_4a8651
        cmp eax, 3
        je L_4a864a
        cmp eax, 4
        je L_4a85c3
        int 3  // Sprungtabelle 0x4a9044 (5 Einträge), eax vorher geprüft
    L_4a85c3:
        mov eax, dword ptr [edi + 0x10]
        cmp eax, 0x20
        jz L_4a85d0
        cmp eax, 0x21
        jnz L_4a864a
    L_4a85d0:
        mov dword ptr [ebx + 0x50], 0xc
        jmp L_4a8651
    L_4a85d9:
        mov eax, dword ptr [edi + 0x10]
        test eax, eax
        jl L_4a864a
        cmp eax, 0x14
        jg L_4a864a
        mov eax, dword ptr [edi + 0x64]
        mov dword ptr [esp + 0x10], eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [ecx + 0x9c]
        mov eax, dword ptr [eax + edx*4 + 0x164]
        test eax, eax
        jz L_4a864a
        mov eax, dword ptr [eax + 0x40]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x1b8]
        mov ecx, esp
        mov dword ptr [ebx + 0x6c], eax
        mov eax, dword ptr [esp + 0x1ac]
        mov dword ptr [ecx], esi
        push eax
        mov dword ptr [ebx + 0x50], 0x8
        mov dword ptr [ecx + 0x4], edi
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x1ac]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a864a:
        mov dword ptr [ebx + 0x50], 0x0
    L_4a8651:
        mov eax, dword ptr [edi + 0x10]
        test eax, eax
        jl L_4a876f
        cmp eax, 0x14
        jg L_4a876f
        lea edx, dword ptr [eax + eax*4]
        mov eax, dword ptr [ebp + edx*4 + 0xdbc]
        push eax
        call dword ptr [send_11a_if_cc_4ae390]
        mov esi, eax
        mov eax, dword ptr [esp + 0x1c]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4a8702
        test esi, esi
        jz L_4a87a4
        test dword ptr [esi + 0x18], 0x800000
        jz L_4a86ae
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        push esi
        push 0x120
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a86db
    L_4a86ae:
        mov edx, dword ptr [esi + 0x14]
        push edx
        push esi
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x1
        push 0x283
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4a86db:
        mov edx, dword ptr [ebp + 0x28]
        mov ecx, dword ptr [esp + 0x19c]
        push 0x0
        push 0x0
        or edx, 0x8
        push 0x723
        push ecx
        mov dword ptr [ebp + 0x28], edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a87a4
    L_4a8702:
        test esi, esi
        jz L_4a87a4
        push 0x0
        push 0x0
        push 0x11e
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x14]
        add esp, 0x10
        push edx
        push esi
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x1
        push 0x283
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebp + 0x28]
        mov ecx, dword ptr [esp + 0x1bc]
        push 0x0
        push 0x0
        or edx, 0x8
        push 0x723
        push ecx
        mov dword ptr [ebp + 0x28], edx
        call dword ptr [input_dispatch]
        add esp, 0x30
        jmp L_4a87a4
    L_4a876f:
        cmp eax, 0x19
        jl L_4a87a4
        cmp eax, 0x29
        jg L_4a87a4
        mov dword ptr [ebp + 0x2e38], edi
        mov edx, dword ptr [edi + 0x10]
        mov dword ptr [ebp + 0x2e3c], edx
        mov eax, dword ptr [edi + 0x10]
        mov dword ptr [ebp + 0x2e40], eax
        mov eax, dword ptr [edi + 0x64]
        test eax, eax
        jz L_4a87a4
        mov ecx, dword ptr [eax + 0x9c]
        mov dword ptr [ebp + 0x2e44], ecx
    L_4a87a4:
        mov esi, dword ptr [edi + 0x10]
        lea eax, dword ptr [esi - 0x15]
        cmp eax, 0x25
        ja L_4a8f63
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4a9084]
        cmp edx, 0
        je L_4a87c2
        cmp edx, 1
        je L_4a816d
        cmp edx, 2
        je L_4a88b3
        cmp edx, 3
        je L_4a892a
        cmp edx, 4
        je L_4a8a97
        cmp edx, 5
        je L_4a8ad1
        cmp edx, 6
        je L_4a8b0b
        cmp edx, 7
        je L_4a8b2b
        cmp edx, 8
        je L_4a882b
        cmp edx, 9
        je L_4a8895
        cmp edx, 10
        je L_4a8f63
        int 3  // Sprungtabelle 0x4a9058 (11 Einträge), edx vorher geprüft
    L_4a87c2:
        add esi, -0x14
        push esi
        push 0x56c708
        call dword ptr [bt_log]
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x8
        cmp eax, 0x1
        jz L_4a87f3
        push 0x0
        push 0x0
        push 0x11e
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4a87f3:
        mov eax, dword ptr [edi + 0x10]
        push 0x11f
        sub eax, 0x14
        push eax
        push ebp
        call dword ptr [slots_dispatch_6_plus_1_4ace30]
        mov eax, dword ptr [ebp + 0x28]
        mov ecx, dword ptr [esp + 0x1a8]
        push 0x0
        push 0x0
        or al, 0x8
        push 0x723
        push ecx
        mov dword ptr [ebp + 0x28], eax
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_4a8f63
    L_4a882b:
        mov edx, dword ptr [esi*4 + 0x56bc70]
        add esi, -0x32
        push edx
        lea eax, dword ptr [esi + 0x1]
        push eax
        push 0x56c6e8
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi*4 + 0x56bd38]
        add esp, 0xc
        push ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [align_prog_to_entry_48edf0]
        push 0x2
        push 0x4
        push 0x283
        mov dword ptr [ebx + 0x50], 0x0
        mov dword ptr [ebx + 0x68], 0xf
        call dword ptr [send_125_49ab80]
        add esp, 0x14
        mov edx, 0x1
        mov ecx, esi
    L_4a8880:
        mov eax, dword ptr [ebp + 0x3060]
        shl edx, cl
        or eax, edx
        mov dword ptr [ebp + 0x3060], eax
        jmp L_4a8f63
    L_4a8895:
        mov eax, dword ptr [esp + 0x19c]
        push 0x0
        push 0x0
        push 0x734
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a88b3:
        mov ecx, dword ptr [ebp + 0x30]
        push ecx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov edi, dword ptr [edi + 0x10]
        mov esi, eax
        sub edi, 0x2a
        lea edx, dword ptr [edi + 0x1]
        push edx
        push 0x56c6cc
        call dword ptr [bt_log]
        add esp, 0x10
        test esi, esi
        jz L_4a8f63
        cmp dword ptr [esi + edi*4 + 0x88], -0x1
        jz L_4a8f63
        push esi
        call dword ptr [send_11a_if_cc_4ae390]
        add esp, 0x4
        test eax, eax
        jz L_4a8f63
        mov ecx, dword ptr [esi + edi*4 + 0x88]
        mov edx, dword ptr [eax + 0xcc]
        push 0x1
        push ecx
        push 0x246
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4a8f63
    L_4a892a:
        mov eax, dword ptr [ebp + 0x30]
        push eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov ecx, dword ptr [esp + 0x1b0]
        mov esi, eax
        mov edi, dword ptr [ecx + 0x10]
        sub edi, 0x2c
        lea edx, dword ptr [edi + 0x1]
        push edx
        push 0x56c6b4
        call dword ptr [bt_log]
        add esp, 0x10
        test esi, esi
        jz L_4a8f63
        mov eax, dword ptr [esp + 0x1a8]
        mov edi, dword ptr [esi + edi*4 + 0x90]
        mov dword ptr [esp + 0x10], edi
        mov eax, dword ptr [eax + 0x10]
        cmp eax, 0x2c
        jnz L_4a8985
        test byte ptr [esi + 0x44], 0x80
        jnz L_4a8f63
    L_4a8985:
        cmp eax, 0x2d
        jnz L_4a8996
        mov eax, dword ptr [esi + 0x44]
        test ah, 0x1
        jnz L_4a8f63
    L_4a8996:
        cmp edi, -0x1
        jz L_4a8f63
        push esi
        call dword ptr [send_11a_if_cc_4ae390]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4a8f63
        mov ecx, dword ptr [ebp + 0x1d14]
        xor eax, eax
        cmp ecx, eax
        jz L_4a89cf
        mov dword ptr [ebp + 0x1d14], eax
        mov dword ptr [ebx + 0x50], eax
        mov dword ptr [ebx + 0x68], eax
        jmp L_4a8a79
    L_4a89cf:
        mov ecx, dword ptr [esp + 0x10]
        add ecx, 0xffffff3d
        cmp ecx, 0xe
        ja L_4a8a79
        xor edx, edx
        mov dl, byte ptr [ecx + re_sw_4a90bc]
        cmp edx, 0
        je L_4a89f1
        cmp edx, 1
        je L_4a8a14
        cmp edx, 2
        je L_4a8a3a
        cmp edx, 3
        je L_4a8a79
        int 3  // Sprungtabelle 0x4a90ac (4 Einträge), edx vorher geprüft
    L_4a89f1:
        mov eax, dword ptr [esp + 0x1a8]
        mov dword ptr [ebp + 0x1d14], eax
        mov eax, 0x6
        mov dword ptr [ebx + 0x50], eax
        mov dword ptr [ebx + 0x68], eax
        mov ecx, dword ptr [esi + 0x40]
        mov dword ptr [ebp + 0x1d18], ecx
        jmp L_4a8a79
    L_4a8a14:
        mov edx, dword ptr [esp + 0x1a8]
        mov dword ptr [ebp + 0x1d14], edx
        mov dword ptr [ebx + 0x50], 0x4
        mov dword ptr [ebx + 0x68], 0x21
        mov eax, dword ptr [esi + 0x40]
        mov dword ptr [ebp + 0x1d18], eax
        jmp L_4a8a79
    L_4a8a3a:
        mov ecx, dword ptr [esp + 0x1a8]
        cmp dword ptr [ecx + 0x10], 0x2c
        jnz L_4a8a4f
        mov eax, dword ptr [esi + 0x44]
        or al, 0x80
        mov dword ptr [esi + 0x44], eax
    L_4a8a4f:
        cmp dword ptr [ecx + 0x10], 0x2d
        jnz L_4a8a5e
        mov eax, dword ptr [esi + 0x44]
        or ah, 0x1
        mov dword ptr [esi + 0x44], eax
    L_4a8a5e:
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [edi + 0xcc]
        push 0x0
        push ecx
        push 0x27a
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4a8a79:
        mov eax, dword ptr [esp + 0x19c]
        push 0x0
        push 0x0
        push 0x723
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4a8f63
    L_4a8a97:
        push 0x56c69c
        call dword ptr [bt_log]
        push 0x0
        push 0x0
        push 0x21e
        call dword ptr [send_125_49ab80]
        call dword ptr [min_dist_4811e0]
        fstp dword ptr [esp + 0x20]
        lea ecx, dword ptr [esp + 0x20]
        push 0x0
        push ecx
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0x1c
        jmp L_4a8f63
    L_4a8ad1:
        push 0x56c684
        call dword ptr [bt_log]
        push 0x0
        push 0x1
        push 0x21e
        call dword ptr [send_125_49ab80]
        call dword ptr [min_dist_4811e0]
        fstp dword ptr [esp + 0x20]
        lea edx, dword ptr [esp + 0x20]
        push 0x0
        push edx
        push 0x251
        call dword ptr [send_125_49ab80]
        add esp, 0x1c
        jmp L_4a8f63
    L_4a8b0b:
        push 0x56c66c
        call dword ptr [bt_log]
        push 0x0
        push 0x2
        push 0x21e
        call dword ptr [send_125_49ab80]
        add esp, 0x10
        jmp L_4a8f63
    L_4a8b2b:
        push 0x56c654
        call dword ptr [bt_log]
        push 0x0
        push 0x3
        push 0x21e
        call dword ptr [send_125_49ab80]
        add esp, 0x10
        jmp L_4a8f63
    L_4a8b4b:
        cmp esi, 0x82e
        ja L_4a8f4a
        jz L_4a8c5e
        add esi, 0xfffff7df
        cmp esi, 0x5
        ja L_4a8f63
        cmp esi, 0
        je L_4a8b73
        cmp esi, 1
        je L_4a8f63
        cmp esi, 2
        je L_4a8f63
        cmp esi, 3
        je L_4a8b97
        cmp esi, 4
        je L_4a8bbc
        cmp esi, 5
        je L_4a8bcd
        int 3  // Sprungtabelle 0x4a90cc (6 Einträge), esi vorher geprüft
    L_4a8b73:
        call dword ptr [global_5b7ed0_get]
        mov eax, dword ptr [edi + 0x10]
        test eax, eax
        jl L_4a8f63
        cmp eax, 0x14
        jg L_4a8f63
        mov dword ptr [ebp + 0xf7c], edi
        jmp L_4a8f63
    L_4a8b97:
        mov eax, dword ptr [esp + 0x1ac]
        mov ecx, dword ptr [esp + 0x1a8]
        push eax
        push ecx
        call dword ptr [input_dispatch_16_47a150]
        add esp, 0x8
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    L_4a8bbc:
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_16_47a150]
        add esp, 0x8
        jmp L_4a8f63
    L_4a8bcd:
        mov edx, dword ptr [esp + 0x1ac]
        mov esi, dword ptr [edi + 0x64]
        mov ebp, dword ptr [edx + 0x64]
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [esi + 0x9c]
        mov ebx, dword ptr [eax + ecx*4 + 0x164]
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edx, dword ptr [ebp + 0x9c]
        mov edi, dword ptr [edi + 0x10]
        test edi, edi
        mov eax, dword ptr [eax + edx*4 + 0x164]
        mov dword ptr [esp + 0x10], eax
        jle L_4a8f63
        cmp edi, 0x11
        jg L_4a8f63
        mov ecx, dword ptr [esp + 0x1ac]
        mov eax, dword ptr [ecx + 0x10]
        test eax, eax
        jle L_4a8f63
        cmp eax, 0x11
        jg L_4a8f63
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edx, dword ptr [esi + 0x9c]
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [eax + edx*4 + 0x164], ecx
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edx, dword ptr [ebp + 0x9c]
        mov dword ptr [eax + edx*4 + 0x164], ebx
        jmp L_4a8a79
    L_4a8c5e:
        mov eax, dword ptr [edi + 0x10]
        test eax, eax
        jl L_4a8d6a
        cmp eax, 0x14
        jg L_4a8d6a
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [edi + 0x10]
        mov esi, dword ptr [eax + ecx*4 + 0x1f4]
        test esi, esi
        jz L_4a8f63
        mov eax, dword ptr [ebp + 0x28]
        test ah, 0x2
        jz L_4a8d2c
        mov edx, dword ptr [esi + 0x54]
        push esi
        push edx
        call dword ptr [locale_text_1a7]
        add esp, 0x4
        push eax
        lea eax, dword ptr [esp + 0xa0]
        push 0x56c64c
        push eax
        call dword ptr [crt_sprintf]
        mov eax, dword ptr [esi + 0x88]
        add esp, 0x10
        cmp eax, -0x1
        jz L_4a8d17
        push eax
        push 0x0
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        test eax, eax
        jz L_4a8d17
        push eax
        push 0x404
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [va_format]
        mov edi, eax
        or ecx, 0xffffffff
        xor eax, eax
        add esp, 0x8
        repne scasb
        not ecx
        sub edi, ecx
        lea edx, dword ptr [esp + 0x98]
        mov esi, edi
        mov ebx, ecx
        mov edi, edx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, ebx
        dec edi
        shr ecx, 0x2
        rep movsd
        mov ecx, ebx
        and ecx, 0x3
        rep movsb
    L_4a8d17:
        lea eax, dword ptr [esp + 0x98]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x4
        jmp L_4a8f63
    L_4a8d2c:
        xor eax, eax
        lea edx, dword ptr [ebp + 0xdbc]
    L_4a8d34:
        mov ecx, dword ptr [edx]
        test ecx, ecx
        jz L_4a8d44
        mov ecx, dword ptr [ecx + 0x40]
        mov edi, dword ptr [esi + 0x40]
        cmp ecx, edi
        jz L_4a8d52
    L_4a8d44:
        inc eax
        add edx, 0x14
        cmp eax, 0x15
        jl L_4a8d34
        jmp L_4a8f63
    L_4a8d52:
        lea edx, dword ptr [eax + eax*4]
        mov ebp, dword ptr [ebp + edx*4 + 0xdc8]
        test ebp, ebp
        jle L_4a8f63
        push ebp
        jmp L_4a8ef2
    L_4a8d6a:
        cmp eax, 0x19
        jl L_4a8da6
        cmp eax, 0x22
        jg L_4a8da6
        mov ecx, dword ptr [eax*4 + 0x56c0c8]
        add eax, -0x19
        push ecx
        push eax
        push 0x23f
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56c64c
        call dword ptr [va_format]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x10
        jmp L_4a8f63
    L_4a8da6:
        cmp eax, 0x23
        jl L_4a8de2
        cmp eax, 0x24
        jg L_4a8de2
        mov edx, dword ptr [eax*4 + 0x56c0c8]
        add eax, -0x23
        push edx
        push eax
        push 0x24a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56c64c
        call dword ptr [va_format]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x10
        jmp L_4a8f63
    L_4a8de2:
        cmp eax, 0x25
        jnz L_4a8e19
        mov eax, dword ptr [ebp + 0x38]
        add eax, 0xb0
        lea eax, dword ptr [eax + eax*4]
        mov ecx, dword ptr [ebp + eax*4]
        test ch, 0x10
        jz L_4a8f63
        push 0x2
        push 0x24a
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_4a8f63
    L_4a8e19:
        cmp eax, 0x26
        jl L_4a8e7b
        cmp eax, 0x29
        jg L_4a8e7b
        mov ecx, dword ptr [ebp + 0x38]
        add eax, -0x26
        lea ecx, dword ptr [ecx + ecx*4]
        mov edx, dword ptr [ebp + ecx*4 + 0xdc4]
        xor ecx, ecx
    L_4a8e35:
        test dl, 0x1
        jz L_4a8e3f
        test eax, eax
        jz L_4a8e4c
        dec eax
    L_4a8e3f:
        shr edx, 0x1
        inc ecx
        cmp ecx, 0x11
        jl L_4a8e35
        jmp L_4a8f63
    L_4a8e4c:
        mov edx, dword ptr [ecx*4 + 0x56c160]
        push edx
        push ecx
        push 0x24e
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56c64c
        call dword ptr [va_format]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x10
        jmp L_4a8f63
    L_4a8e7b:
        cmp eax, 0x2a
        jl L_4a8eb5
        cmp eax, 0x2b
        jg L_4a8eb5
        mov eax, dword ptr [ebp + 0x30]
        push eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        add esp, 0x8
        test eax, eax
        jz L_4a8f63
        cmp dword ptr [edi + 0x10], 0x2a
        jnz L_4a8ead
        mov eax, dword ptr [eax + 0x88]
        jmp L_4a8eed
    L_4a8ead:
        mov eax, dword ptr [eax + 0x8c]
        jmp L_4a8eed
    L_4a8eb5:
        cmp eax, 0x2c
        jl L_4a8f04
        cmp eax, 0x2d
        jg L_4a8f04
        mov ecx, dword ptr [ebp + 0x30]
        push ecx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        add esp, 0x8
        test eax, eax
        jz L_4a8f63
        cmp dword ptr [edi + 0x10], 0x2c
        jnz L_4a8ee7
        mov eax, dword ptr [eax + 0x90]
        jmp L_4a8eed
    L_4a8ee7:
        mov eax, dword ptr [eax + 0x94]
    L_4a8eed:
        test eax, eax
        jl L_4a8f63
        push eax
    L_4a8ef2:
        push 0x0
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_4a8f63
    L_4a8f04:
        mov ecx, dword ptr [eax*4 + 0x56c040]
        test ecx, ecx
        jz L_4a8f34
        push ecx
        push eax
        push 0x203
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56c64c
        call dword ptr [va_format]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x10
        jmp L_4a8f63
    L_4a8f34:
        push eax
        push 0x203
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_4a8f63
    L_4a8f4a:
        cmp esi, 0x924
        jnz L_4a8f63
        dec edi
        jnz L_4a8f63
        mov dword ptr [ebp + 0x3068], 0x1
        jmp L_4a8f63
    L_4a8f61:
        fstp st
    L_4a8f63:
        mov eax, dword ptr [esp + 0x1a4]
        mov ecx, dword ptr [esp + 0x1a8]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x1b8]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x1ac]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x1ac]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x188
        ret
    }
}
RE_HOOK(0x4a73d0, fn_4a73d0, "8b 4c 24 04 81 ec 88 01 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle laut work/x_inventory.txt eine andere Rückruffunktion).
// Ruft u. a. global_5b7ed0_get, global_5b7e90_field_94_4f0290, slot_by_field40_from_24_4b03e0, send_cmd_35fff_4cdac0.
// naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4a90f0
__declspec(naked) int __cdecl fn_4a90f0() {
    __asm {
        sub esp, 0x18
        mov eax, dword ptr ds:[0x5b79c0]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x28]
        mov ecx, dword ptr [eax + 0x2c]
        push edi
        mov edx, dword ptr [esi + 0x50]
        mov edi, dword ptr [ecx + 0x8]
        mov eax, dword ptr [edx + 0x74]
        mov ebx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20], ebx
        call dword ptr [global_5b7ed0_get]
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [edi + 0x10]
        mov dword ptr [esp + 0x10], eax
        mov edx, dword ptr [ecx + 0x8]
        mov ecx, dword ptr [edi + 0x30]
        push ecx
        mov dword ptr [esp + 0x28], edx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_by_field40_from_24_4b03e0]
        mov edx, dword ptr [esi + 0x50]
        mov ebp, eax
        push edx
        mov dword ptr [esp + 0x20], ebp
        call dword ptr [ebx + 0x44]
        mov eax, dword ptr [esi + 0x50]
        push eax
        call dword ptr [ebx + 0x48]
        mov ecx, dword ptr [esi + 0x50]
        push ecx
        call dword ptr [ebx + 0x4c]
        mov ecx, dword ptr [edi + 0x3068]
        mov eax, 0x1
        add esp, 0x14
        cmp ecx, eax
        jz L_4a980a
        mov ebx, dword ptr [esp + 0x34]
        mov edx, dword ptr [esp + 0x30]
        push ebx
        push edx
        push esi
        call dword ptr [send_cmd_35fff_4cdac0]
        mov eax, dword ptr [esp + 0x3c]
        push ebx
        push eax
        push esi
        call dword ptr [command_buttons_update_4a98f0]
        add esp, 0x18
        test ebp, ebp
        push 0x0
        jz L_4a9194
        mov ecx, dword ptr [ebp + 0x40]
        push ecx
        jmp L_4a9196
    L_4a9194:
        push 0x0
    L_4a9196:
        push 0xd13
        call dword ptr [global_5b7ed8_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0x28]
        mov ebp, dword ptr [esp + 0x20]
        add esp, 0x10
        test eax, 0x40000
        jnz L_4a9369
        mov edx, dword ptr [ebp + 0xc]
        mov ebx, dword ptr [edx]
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x30], eax
        fld dword ptr [esp + 0x30]
        fisub dword ptr [ebx + 0x4c]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fild dword ptr [ebx + 0x50]
        fsubr dword ptr [eax + 0x14]
        test byte ptr [edi + 0x1c], 0x40
        fst dword ptr [esp + 0x34]
        fstp dword ptr [esp + 0x2c]
        jz L_4a9296
        call dword ptr [send_b16_via_5b7f00_4f59c0]
        test eax, eax
        jz L_4a9217
        cmp eax, 0x1
        jnz L_4a9296
        fld dword ptr [esp + 0x34]
        fcomp dword ptr ds:[0x55c814]
        fnstsw ax
        test ah, 0x1
        jnz L_4a9296
    L_4a9217:
        fld dword ptr [esp + 0x30]
        fcomp dword ptr ds:[0x55c810]
        mov dword ptr [esp + 0x18], 0x3f800000
        fnstsw ax
        test ah, 0x1
        jz L_4a9238
        mov dword ptr [esp + 0x18], 0x3f000000
    L_4a9238:
        mov ecx, dword ptr [ebp + 0xc]
        push 0x0
        push 0x0
        push 0x639
        mov eax, dword ptr [ecx + 0x3c]
        fild dword ptr [eax + 0x4c]
        fmul dword ptr [esp + 0x24]
        fsubr dword ptr [esp + 0x3c]
        fstp dword ptr [esp + 0x3c]
        fild dword ptr [eax + 0x50]
        fsubr dword ptr [esp + 0x40]
        fstp dword ptr [esp + 0x40]
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4a9296
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [esp + 0x34]
        push edx
        mov edx, dword ptr [esp + 0x34]
        push eax
        mov eax, dword ptr [edi + 0x2e34]
        push ecx
        push edx
        push eax
        push esi
        call dword ptr [draw_rotated_quad_4adbc0]
        add esp, 0x18
    L_4a9296:
        mov ecx, dword ptr [edi + 0x10]
        push 0x40000000
        push 0x0
        push 0x0
        mov edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [edx + 0x10]
        push eax
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [esp + 0x38]
        add esp, 0x14
        cmp dword ptr [ecx + 0x50], 0xf
        jz L_4a9369
        mov eax, dword ptr [edi + 0x28]
        test eax, 0x8000000
        jz L_4a92d1
        and eax, 0xf7ffffff
        jmp L_4a92d6
    L_4a92d1:
        or eax, 0x8000000
    L_4a92d6:
        fld dword ptr [edi + 0x304c]
        fcomp dword ptr ds:[0x55c324]
        mov edx, eax
        mov dword ptr [edi + 0x28], eax
        test edx, 0x100000
        fnstsw ax
        jz L_4a9319
        test ah, 0x41
        jnz L_4a9369
    L_4a92f6:
        push 0xffcfe1ff
        push 0x3f800000
        lea eax, dword ptr [edi + 0x2e4c]
        push 0x3f800000
        push 0x3f800000
        mov dword ptr [edi + 0x2e48], eax
        push eax
        jmp L_4a935a
    L_4a9319:
        test ah, 0x41
        jz L_4a92f6
        fld dword ptr [edi + 0x3050]
        fcomp dword ptr ds:[0x55c324]
        lea ecx, dword ptr [edi + 0x2f4c]
        mov dword ptr [edi + 0x2e48], ecx
        fnstsw ax
        test ah, 0x41
        jnz L_4a9345
        test edx, 0x8000000
        jz L_4a9369
    L_4a9345:
        push 0xffcfe1ff
        push 0x3f800000
        push 0x3f800000
        push 0x3f800000
        push ecx
    L_4a935a:
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_5386a0]
        add esp, 0x1c
    L_4a9369:
        mov eax, dword ptr [edi + 0x18]
        test eax, eax
        jnz L_4a9387
        mov dword ptr [edi + 0xf7c], 0x0
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x18
        ret
    L_4a9387:
        mov eax, dword ptr [ebp + 0xc]
        mov edx, dword ptr [esp + 0x2c]
        mov ebx, dword ptr [esp + 0x1c]
        push 0x40000000
        mov ecx, dword ptr [eax]
        push edx
        push ebx
        push ecx
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov al, byte ptr [edi + 0x1c]
        add esp, 0x14
        test al, 0x8
        jz L_4a93be
        mov edx, dword ptr [ebp + 0xc]
        mov eax, dword ptr [esp + 0x2c]
        push 0x40000000
        push eax
        mov ebp, dword ptr [edx + 0x8]
        jmp L_4a93ce
    L_4a93be:
        mov ecx, dword ptr [ebp + 0xc]
        mov edx, dword ptr [esp + 0x2c]
        push 0x40000000
        push edx
        mov ebp, dword ptr [ecx + 0x4]
    L_4a93ce:
        push ebx
        push ebp
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [esp + 0x24]
        add esp, 0x14
        mov ecx, dword ptr [eax + 0x10]
        push -0x1
        mov edx, dword ptr [ecx]
        push edx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        push edi
        push esi
        call dword ptr [slots_draw_all_4acc00]
        push edi
        push esi
        call dword ptr [slot_icons_submit_4abdb0]
        mov eax, dword ptr [esp + 0x48]
        add ebp, 0x54
        push eax
        push ebx
        push ebp
        push edi
        push esi
        call dword ptr [panel_draw_slot_icons_4abe30]
        mov eax, dword ptr [edi + 0x1d14]
        mov ebp, dword ptr [esp + 0x44]
        xor ebx, ebx
        add esp, 0x30
        cmp eax, ebx
        jz L_4a9457
        cmp ebp, ebx
        jnz L_4a9429
        mov dword ptr [edi + 0x1d14], ebx
        jmp L_4a94a1
    L_4a9429:
        mov ecx, dword ptr [edi + 0x1d18]
        mov edx, dword ptr [ebp + 0x40]
        cmp ecx, edx
        jnz L_4a9451
        mov edx, dword ptr [edi + 0x20]
        push 0x3fcccccd
        push edi
        push 0xffff0000
        push edx
        push eax
        push esi
        call dword ptr [draw_quad_offset_4accf0]
        add esp, 0x18
        jmp L_4a9457
    L_4a9451:
        mov dword ptr [edi + 0x1d14], ebx
    L_4a9457:
        cmp ebp, ebx
        jz L_4a94a1
        test byte ptr [ebp + 0x44], 0x80
        jz L_4a947d
        mov eax, dword ptr [edi + 0x24]
        mov ecx, dword ptr [edi + 0x1790]
        push 0x3f99999a
        push edi
        push -0x1
        push eax
        push ecx
        push esi
        call dword ptr [draw_quad_offset_4accf0]
        add esp, 0x18
    L_4a947d:
        mov eax, dword ptr [ebp + 0x44]
        test ah, 0x1
        jz L_4a94a1
        mov edx, dword ptr [edi + 0x24]
        mov eax, dword ptr [edi + 0x1794]
        push 0x3f99999a
        push edi
        push -0x1
        push edx
        push eax
        push esi
        call dword ptr [draw_quad_offset_4accf0]
        add esp, 0x18
    L_4a94a1:
        test byte ptr [edi + 0x1c], 0x8
        jz L_4a94e5
        mov ebx, dword ptr [esp + 0x10]
        mov edx, dword ptr [esp + 0x2c]
        push 0x40000000
        push edx
        mov ecx, dword ptr [ebx + 0xc]
        push ecx
        mov eax, dword ptr [ecx + 0x34]
        fild dword ptr [eax + 0x4c]
        fsub dword ptr ds:[0x55c758]
        fsubr dword ptr [esp + 0x28]
        fstp dword ptr [esp]
        push eax
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov eax, dword ptr [ebx + 0x10]
        push -0x1
        mov ecx, dword ptr [eax + 0x34]
        push ecx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0x20
    L_4a94e5:
        test ebp, ebp
        jz L_4a9805
        mov ebx, dword ptr [edi + 0x10]
        mov edx, dword ptr [ebx + 0xc]
        mov ebp, dword ptr [edx + 0xc]
        call dword ptr [sub_402450]
        fild dword ptr [ebp + 0x50]
        push 0x40000000
        fsubr dword ptr [eax + 0x14]
        fstp dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x34]
        push eax
        push 0x0
        push ebp
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov ecx, dword ptr [ebx + 0x10]
        push -0x1
        mov edx, dword ptr [ecx + 0xc]
        push edx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        mov eax, dword ptr [edi + 0x2e38]
        add esp, 0x20
        test eax, eax
        jz L_4a954d
        mov ecx, dword ptr [edi + 0x20]
        push 0x40000000
        push edi
        push 0xffff0000
        push ecx
        push eax
        push esi
        call dword ptr [draw_quad_offset_4accf0]
        add esp, 0x18
    L_4a954d:
        mov edx, dword ptr [esi + 0x50]
        mov eax, dword ptr [esp + 0x20]
        push edx
        call dword ptr [eax + 0x4c]
        mov eax, dword ptr [edi + 0x1c]
        add esp, 0x4
        test ah, 0x2
        jz L_4a95d0
        mov eax, dword ptr [edi + 0x2e1c]
        test eax, eax
        jz L_4a95d0
        fild dword ptr [eax + 0x28]
        push 0xffffff00
        push 0x3f800000
        fadd dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        fadd dword ptr [esi + 0x20]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x34]
        fild dword ptr [eax + 0x2c]
        mov edx, dword ptr [esp + 0x34]
        fadd dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        fadd dword ptr [esi + 0x24]
        fsub dword ptr ds:[0x55c380]
        fstp dword ptr [esp + 0x38]
        mov ecx, dword ptr [esp + 0x38]
        push ecx
        push edx
        call dword ptr [field_9c_minus_counter_clamped_4f22c0]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_width_538730]
        add esp, 0x1c
    L_4a95d0:
        mov eax, dword ptr [edi + 0x1c]
        test ah, 0x4
        jz L_4a9645
        mov eax, dword ptr [edi + 0x2e20]
        test eax, eax
        jz L_4a9645
        fild dword ptr [eax + 0x28]
        push 0xffffff00
        push 0x3f800000
        fadd dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        fadd dword ptr [esi + 0x20]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x34]
        fild dword ptr [eax + 0x2c]
        mov ecx, dword ptr [esp + 0x34]
        fadd dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        fadd dword ptr [esi + 0x24]
        fsub dword ptr ds:[0x55c380]
        fstp dword ptr [esp + 0x38]
        mov eax, dword ptr [esp + 0x38]
        push eax
        push ecx
        call dword ptr [dispatch_f15_493a60]
        push eax
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_width_538730]
        add esp, 0x1c
    L_4a9645:
        mov eax, dword ptr [edi + 0x1c]
        test ah, 0x8
        jz L_4a96bb
        mov eax, dword ptr [edi + 0x2e24]
        test eax, eax
        jz L_4a96bb
        fild dword ptr [eax + 0x28]
        mov ecx, dword ptr [edi + 0x2e2c]
        push 0xffffff00
        push 0x3f800000
        fadd dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        fadd dword ptr [esi + 0x20]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x34]
        fild dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        mov eax, dword ptr [esp + 0x34]
        fadd dword ptr [esi + 0x24]
        fsub dword ptr ds:[0x55c380]
        fstp dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0x38]
        push edx
        push eax
        push ecx
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_width_538730]
        add esp, 0x1c
    L_4a96bb:
        mov eax, dword ptr [edi + 0x1c]
        test ah, 0x10
        jz L_4a9731
        mov eax, dword ptr [edi + 0x2e28]
        test eax, eax
        jz L_4a9731
        fild dword ptr [eax + 0x28]
        mov ecx, dword ptr [edi + 0x2e30]
        push 0xffffff00
        push 0x3f800000
        fadd dword ptr [eax + 0x40]
        fadd dword ptr [eax + 0x30]
        fadd dword ptr [esi + 0x20]
        fsub dword ptr ds:[0x55c30c]
        fstp dword ptr [esp + 0x34]
        fild dword ptr [eax + 0x2c]
        fadd dword ptr [eax + 0x44]
        fadd dword ptr [eax + 0x34]
        mov eax, dword ptr [esp + 0x34]
        fadd dword ptr [esi + 0x24]
        fsub dword ptr ds:[0x55c380]
        fstp dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0x38]
        push edx
        push eax
        push ecx
        push 0x5610d4
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_width_538730]
        add esp, 0x1c
    L_4a9731:
        mov edx, dword ptr [esp + 0x14]
        push edx
        call dword ptr [send_11a_if_cc_4ae390]
        mov dword ptr [esp + 0x34], eax
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [eax + 0xc]
        mov ebp, dword ptr [ecx + 0x14]
        lea ebx, dword ptr [ebp + 0x54]
        push ebx
        push edi
        push esi
        call dword ptr [slot_fade_quad_4ac960]
        mov edx, dword ptr [esi + 0x50]
        mov eax, dword ptr [esp + 0x30]
        push edx
        call dword ptr [eax + 0x4c]
        push 0x3fe66666
        push 0x0
        push 0x0
        push ebp
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov ebp, dword ptr [esp + 0x3c]
        lea ecx, dword ptr [ebp + 0x48]
        push ecx
        call dword ptr [entry_kind_check_4aeca0]
        mov edx, dword ptr [ebp + 0x84]
        add esp, 0x2c
        push eax
        push edx
        call dword ptr [table_592488_entry]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7ff0_get]
        push eax
        call dword ptr [renderer_view_reset_4aebb0]
        mov ecx, dword ptr [ebx]
        push ecx
        push 0x3f800000
        push 0x42600000
        push 0x42240000
        push eax
        push esi
        call dword ptr [quad_submit_53a900]
        mov edx, dword ptr [esp + 0x34]
        push -0x1
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        push ebx
        push edi
        push esi
        call dword ptr [slot_entry_draw_4ac7a0]
        mov eax, dword ptr [esp + 0x6c]
        add esp, 0x3c
        test eax, eax
        jz L_4a9805
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x255
        push edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0x1d10]
        add esp, 0x10
        cmp ecx, eax
        jz L_4a9805
        push eax
        call dword ptr [set_switch_4ae020]
        add esp, 0x4
    L_4a9805:
        mov eax, 0x1
    L_4a980a:
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x4a90f0, fn_4a90f0, "83 ec 18 a1 c0 79 5b 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_9_4b19d0).
// Ruft u. a. frame_seconds_get, crt_rand_54e0bf, sound_play_random_near_camera_4fe810, global_5b7f18_get; Texte
// "Export/SSE/c1m2/DropShip.SSE", "Export/SSE/c1m2/ss2B.SSE"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4b1a30
__declspec(naked) int __cdecl fn_4b1a30() {
    __asm {
        sub esp, 0x48
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x54]
        mov ebx, dword ptr [esp + 0x64]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x64]
        cmp eax, 0x918
        ja L_4b2a7e
        cmp eax, 0x918
        jz L_4b2982
        cmp eax, 0x913
        ja L_4b290d
        jz L_4b2710
        dec eax
        jz L_4b23a2
        dec eax
        jz L_4b22a2
        sub eax, 0x6
        jnz L_4b2c8d
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x224]
        fstp dword ptr [esi + 0x224]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x17
        mov edi, 0x1
        idiv ecx
        cmp edx, edi
        jnz L_4b1ad3
        lea edx, dword ptr [esi + 0x26c]
        push edx
        call dword ptr [sound_play_random_near_camera_4fe810]
        add esp, 0x4
    L_4b1ad3:
        mov eax, dword ptr [esi + 0x18]
        cmp eax, 0x5
        ja L_4b2c8d
        cmp eax, 0
        je L_4b1ae6
        cmp eax, 1
        je L_4b1b20
        cmp eax, 2
        je L_4b1b3b
        cmp eax, 3
        je L_4b1c72
        cmp eax, 4
        je L_4b1d67
        cmp eax, 5
        je L_4b2273
        int 3  // Sprungtabelle 0x4b2cc0 (6 Einträge), eax vorher geprüft
    L_4b1ae6:
        fld dword ptr [esi + 0xc]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4b2c8d
        mov eax, dword ptr [esi + 0x28]
        test eax, eax
        jnz L_4b2c8d
        mov dword ptr [esi + 0x28], edi
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x7d
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_4b2c8d
    L_4b1b20:
        mov dword ptr [esi + 0x18], 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        push 0xb
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0x4
        jmp L_4b2c8d
    L_4b1b3b:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x260]
        fst dword ptr [esi + 0x260]
        fcomp dword ptr ds:[0x55c4b0]
        fnstsw ax
        test ah, 0x41
        jnz L_4b1b97
        mov eax, dword ptr [esi + 0x34]
        test eax, eax
        jnz L_4b1b97
        xor ebx, ebx
        lea edi, dword ptr [esi + 0x230]
    L_4b1b68:
        mov eax, dword ptr [edi]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_4b1b82
        inc ebx
        add edi, 0x4
        cmp ebx, 0x3
        jc L_4b1b68
        jmp L_4b1b97
    L_4b1b82:
        add eax, 0x20
        push eax
        push 0x7e
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [esi + 0x34], 0x1
    L_4b1b97:
        fld dword ptr [esi + 0x260]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4b2c8d
        cmp dword ptr [esi + 0x30], 0x1
        jnz L_4b2c8d
        mov eax, dword ptr [esi + 0x264]
        test eax, eax
        jnz L_4b2c8d
        xor ebp, ebp
        lea ebx, dword ptr [esi + 0x230]
    L_4b1bce:
        mov ecx, dword ptr [ebx]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jnz L_4b1bea
        inc ebp
        add ebx, 0x4
        cmp ebp, 0x3
        jc L_4b1bce
        jmp L_4b1c53
    L_4b1bea:
        lea edx, dword ptr [edi + 0x20]
        push 0x1
        push 0xac
        push 0x246
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x30], eax
        fld dword ptr [esp + 0x30]
        mov ecx, dword ptr [edx + 0x4]
        fsub dword ptr ds:[0x55c308]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x38], edx
        fstp dword ptr [esp + 0x30]
        mov eax, dword ptr [edi + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0xcc]
        lea ecx, dword ptr [esp + 0x34]
        push 0x14
        push ecx
        push 0x265
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x264], 0x1
        mov dword ptr [esi + 0x18], 0x4
    L_4b1c53:
        cmp ebp, 0x3
        jnz L_4b2c8d
        mov dword ptr [esi + 0x264], 0x1
        mov dword ptr [esi + 0x18], 0x4
        jmp L_4b2c8d
    L_4b1c72:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x260]
        fst dword ptr [esi + 0x260]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4b2c8d
        cmp dword ptr [esi + 0x38], edi
        jnz L_4b2c8d
        mov eax, dword ptr [esi + 0x268]
        test eax, eax
        jnz L_4b2c8d
        xor ebx, ebx
        lea ebp, dword ptr [esi + 0x23c]
        mov dword ptr [esp + 0x10], ebx
    L_4b1cb7:
        mov eax, dword ptr [ebp]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jnz L_4b1cdd
        mov edi, dword ptr [esp + 0x10]
        add ebp, 0x4
        inc edi
        inc ebx
        cmp ebx, 0x3
        mov dword ptr [esp + 0x10], edi
        jc L_4b1cb7
        jmp L_4b1d46
    L_4b1cdd:
        lea ecx, dword ptr [edi + 0x20]
        push 0x1
        push 0xac
        push 0x246
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x30], edx
        fld dword ptr [esp + 0x30]
        mov eax, dword ptr [ecx + 0x4]
        fadd dword ptr ds:[0x55c30c]
        mov dword ptr [esp + 0x34], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x38], ecx
        fstp dword ptr [esp + 0x30]
        mov edx, dword ptr [edi + 0xcc]
        push edx
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0xcc]
        lea eax, dword ptr [esp + 0x34]
        push 0x14
        push eax
        push 0x265
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x268], 0x1
        mov dword ptr [esi + 0x18], 0x4
    L_4b1d46:
        cmp dword ptr [esp + 0x10], 0x3
        jnz L_4b2c8d
        mov dword ptr [esi + 0x268], 0x1
        mov dword ptr [esi + 0x18], 0x4
        jmp L_4b2c8d
    L_4b1d67:
        fld dword ptr [esi + 0x224]
        fcomp dword ptr [esi + 0x228]
        xor ebx, ebx
        fnstsw ax
        test ah, 0x41
        jnz L_4b1e8b
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x18], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x1c], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20], edx
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b1dad
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b1dad:
        jz L_4b1dca
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x18]
        jmp L_4b1de3
    L_4b1dca:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x18]
    L_4b1de3:
        fstp dword ptr [esp + 0x18]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b1df8
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b1df8:
        jz L_4b1e15
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x1c]
        jmp L_4b1e2e
    L_4b1e15:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x1c]
    L_4b1e2e:
        fstp dword ptr [esp + 0x1c]
        lea edi, dword ptr [esp + 0x18]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        neg edx
        sbb edx, edx
        neg edx
        push edx
        push edi
        push ebx
        push ebp
        push 0xef
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x22c], eax
        mov dword ptr [esi + 0x224], ebx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esi + 0x228]
    L_4b1e8b:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x29c]
        fst dword ptr [esi + 0x29c]
        fcomp dword ptr [esi + 0x298]
        fnstsw ax
        test ah, 0x41
        jnz L_4b2c8d
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b1ebe
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b1ebe:
        jz L_4b2060
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], edx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c47c]
        fstp dword ptr [esp + 0x10]
        mov edi, dword ptr [esp + 0x10]
        push edi
        call dword ptr [fpu_cos]
        fstp dword ptr [esp + 0x1c]
        push edi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x24]
        add esp, 0x8
        mov dword ptr [esp + 0x20], 0x0
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c52c]
        fmul dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c52c]
        fmul dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [crt_rand_54e0bf]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], 0x42f00000
        fstp dword ptr [esp + 0x18]
        fld dword ptr [esp + 0x34]
        fadd dword ptr [esp + 0x1c]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b1f9c
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b1f9c:
        jz L_4b1fb9
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x18]
        jmp L_4b1fd2
    L_4b1fb9:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x18]
    L_4b1fd2:
        fadd dword ptr ds:[0x55c4c4]
        fstp dword ptr [esp + 0x24]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b1fed
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b1fed:
        jz L_4b200a
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x1c]
        jmp L_4b2023
    L_4b200a:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x1c]
    L_4b2023:
        fadd dword ptr ds:[0x55c4c4]
        lea edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x2c], 0x0
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [height_raise_z_4fc030]
        lea ecx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x1c]
        push ecx
        push eax
        push ebx
        push ebp
        push 0x7b
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x18
        mov dword ptr [esi + 0x2a0], eax
        jmp L_4b2243
    L_4b2060:
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x18], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x1c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x20], eax
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b208d
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b208d:
        jz L_4b20b0
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x96
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x18]
        fadd dword ptr ds:[0x55c640]
        jmp L_4b20cf
    L_4b20b0:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x96
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c640]
        fsubr dword ptr [esp + 0x18]
    L_4b20cf:
        fstp dword ptr [esp + 0x18]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b20e4
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b20e4:
        jz L_4b2107
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x96
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x1c]
        fadd dword ptr ds:[0x55c640]
        jmp L_4b2126
    L_4b2107:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x96
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c640]
        fsubr dword ptr [esp + 0x1c]
    L_4b2126:
        fstp dword ptr [esp + 0x1c]
        lea edx, dword ptr [esp + 0x18]
        mov dword ptr [esp + 0x20], 0x0
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x18]
        fild dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x1c]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        fmul dword ptr ds:[0x55c4ac]
        mov dword ptr [esp + 0x30], eax
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x48], 0x3f800000
        fmul dword ptr ds:[0x55c310]
        fadd dword ptr [esp + 0x20]
        fadd dword ptr ds:[0x55c310]
        fstp dword ptr [esp + 0x20]
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x38], edx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x10]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b21d8
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b21d8:
        mov eax, dword ptr [esp + 0x10]
        push 0x180a88
        push ebx
        push 0x3fc00000
        push eax
        push eax
        jz L_4b21f4
        lea eax, dword ptr [esp + 0x44]
        push eax
        push 0x23
        jmp L_4b21fb
    L_4b21f4:
        lea ecx, dword ptr [esp + 0x44]
        push ecx
        push 0x24
    L_4b21fb:
        call dword ptr [table_5bb148_int]
        add esp, 0x4
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4b2223
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4b2223:
        jz L_4b2231
        lea edx, dword ptr [esp + 0x18]
        push edx
        push 0x315
        jmp L_4b223b
    L_4b2231:
        lea eax, dword ptr [esp + 0x18]
        push eax
        push 0x317
    L_4b223b:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4b2243:
        mov dword ptr [esi + 0x29c], ebx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esi + 0x298]
        jmp L_4b2c8d
    L_4b2273:
        fld dword ptr [esi + 0xc]
        fcomp dword ptr ds:[0x55c3f0]
        fnstsw ax
        test ah, 0x41
        jnz L_4b2c8d
        push 0x0
        push edi
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4b2c8d
    L_4b22a2:
        mov eax, dword ptr [esi + 0x2a4]
        xor ebp, ebp
        cmp eax, ebp
        jl L_4b22b7
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4b22b7:
        lea edi, dword ptr [esi + 0x248]
        mov ebx, 0x3
    L_4b22c2:
        mov ecx, dword ptr [edi - 0x18]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_4b22e7
        push ebp
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4b22e7:
        mov edx, dword ptr [edi - 0xc]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_4b230c
        push ebp
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4b230c:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4b231d
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4b231d:
        mov eax, dword ptr [edi + 0xc]
        cmp eax, ebp
        jz L_4b2330
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [edi + 0xc], ebp
    L_4b2330:
        add edi, 0x4
        dec ebx
        jnz L_4b22c2
        push 0x40
        call dword ptr [sample_free_by_mask_4f4590]
        call dword ptr [sound_stream_close_all_4f5230]
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [view_node_release_535950]
        add esp, 0x8
        lea edi, dword ptr [esi + 0x16c]
        mov ebx, 0xe
    L_4b2358:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4b2369
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4b2369:
        add edi, 0x4
        dec ebx
        jnz L_4b2358
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebp
        jz L_4b2382
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebp
    L_4b2382:
        mov esi, dword ptr [esi + 0x22c]
        cmp esi, ebp
        jz L_4b2c8d
        push ebp
        push ebp
        push 0x2
        push esi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4b2c8d
    L_4b23a2:
        mov ecx, 0xaa
        xor eax, eax
        mov edi, esi
        rep stosd
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x30]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x38]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x34]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x3c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x10]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        xor ebx, ebx
        push ebx
        push ebx
        fstp dword ptr [esp + 0x1c]
        push ebx
        call dword ptr [sub_402450]
        push eax
        push ebx
        lea ecx, dword ptr [esp + 0x24]
        push ebx
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x41200000
        push 0x4
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        push 0x4
        push ebx
        mov dword ptr [esi], eax
        call dword ptr [ref_block_new_537910]
        mov dword ptr [esi + 0x20], eax
        mov ecx, dword ptr [eax + 0x8]
        mov dword ptr [ecx], esi
        mov edx, dword ptr [esi + 0x20]
        mov eax, dword ptr [esi]
        push edx
        push ebx
        push 0x4b2ce0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x40
        mov dword ptr [esi + 0x4], eax
        push 0x1
        push ebx
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        push 0x56de98
        mov dword ptr [esi + 0x8], eax
        call dword ptr [scripted_sequence_load_51ad50]
        mov dword ptr [esi + 0x16c], eax
        push 0x56de7c
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56de60
        mov dword ptr [esi + 0x184], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x1c
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x194], eax
        mov dword ptr [esi + 0x1dc], ebx
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edi, dword ptr [esi + 0x21c]
        lea edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x30], 0x4397f148
        push edi
        push edx
        push 0x56dde0
        mov dword ptr [esp + 0x40], 0x4426e042
        mov dword ptr [esp + 0x44], 0x4169db23
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [edi]
        add esp, 0x10
        lea edi, dword ptr [esi + 0x220]
        lea ecx, dword ptr [esp + 0x30]
        mov eax, dword ptr [eax + 0x8]
        push edi
        push ecx
        push 0x56ddd4
        mov edx, dword ptr [eax + 0x20]
        or edx, 0x4
        mov dword ptr [eax + 0x20], edx
        mov dword ptr [esp + 0x3c], 0x3f800000
        mov dword ptr [esp + 0x40], ebx
        mov dword ptr [esp + 0x44], ebx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name8_54ad00]
        mov edi, dword ptr [edi]
        add esp, 0x10
        cmp edi, ebx
        jz L_4b25b6
        mov edi, dword ptr [edi + 0x8]
        mov eax, dword ptr [edi + 0x20]
        or al, 0x4
        mov dword ptr [edi + 0x20], eax
    L_4b25b6:
        lea eax, dword ptr [esi + 0x1e4]
        mov ecx, 0xe
        or edi, 0xffffffff
    L_4b25c4:
        mov dword ptr [eax - 0x1c0], ebx
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_4b25c4
        push ebx
        push ebx
        mov dword ptr [esi + 0x5c], ebx
        push 0x134
        mov dword ptr [esi + 0x14], ebx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x60], eax
        mov dword ptr [esi + 0x27c], 0xbf800000
        mov dword ptr [esi + 0x274], edi
        mov dword ptr [esi + 0x29c], ebx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x20], eax
        fild dword ptr [esp + 0x20]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esi + 0x298]
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x18
        cmp eax, ebx
        mov dword ptr [esi + 0x168], eax
        jz L_4b2657
        push ebx
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4b2657:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddc4
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebx
        jz L_4b2689
        lea ecx, dword ptr [esi + 0x248]
        lea edx, dword ptr [esi + 0x230]
        push ecx
        add eax, 0x10
        push edx
        push eax
        push esi
        call dword ptr [spawn_three_troopers_4b2db0]
        add esp, 0x10
    L_4b2689:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddbc
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebx
        jz L_4b26bb
        lea ecx, dword ptr [esi + 0x254]
        lea edx, dword ptr [esi + 0x23c]
        push ecx
        add eax, 0x10
        push edx
        push eax
        push esi
        call dword ptr [spawn_three_troopers_4b2db0]
        add esp, 0x10
    L_4b26bb:
        mov dword ptr [esi + 0x2a4], edi
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x40
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        mov edi, 0x1
        push ebx
        mov dword ptr [esi + 0x1dc], edi
        mov eax, dword ptr [esi + 0x16c]
        push ebx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x14
        mov dword ptr [esi + 0x1a4], eax
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x4c], edi
        call dword ptr [frame_stats_warmup]
        jmp L_4b2c8d
    L_4b2710:
        test ebx, ebx
        jz L_4b2c8d
        mov eax, dword ptr [ebx + 0x18]
        mov ebp, 0x1
        test eax, 0x10000
        jz L_4b2903
        mov ecx, dword ptr [esp + 0x68]
        push 0x56ddb8
        lea edi, dword ptr [ecx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b27ea
        mov eax, dword ptr [esi + 0x30]
        test eax, eax
        jnz L_4b2903
        push 0x56dda4
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x30], ebp
        add esp, 0x4
        mov dword ptr [esi + 0x260], 0x0
        mov dword ptr [esi + 0x18], 0x2
        lea edi, dword ptr [esi + 0x230]
        mov ebx, 0x3
        mov ebp, 0x600000
    L_4b2784:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4b27b6
        mov ecx, dword ptr [eax + 0x18]
        push 0x1
        or ecx, ebp
        push 0xac
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [eax + 0xcc]
        push 0x246
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4b27b6:
        add edi, 0x4
        dec ebx
        jnz L_4b2784
        push esi
        push 0x4b2d00
        push 0x12b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [computer_state3_send_353_4b2d30]
        mov ebp, 0x1
        add esp, 0x14
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_4b27ea:
        push 0x56dd9c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b287b
        mov eax, dword ptr [esi + 0x38]
        test eax, eax
        jnz L_4b2903
        push 0x56dd84
        call dword ptr [bt_log]
        mov edi, 0x3
        add esp, 0x4
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x260], 0x0
        mov dword ptr [esi + 0x18], edi
        add esi, 0x23c
        mov ebp, 0x600000
    L_4b2834:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4b2866
        mov edx, dword ptr [eax + 0x18]
        push 0x1
        or edx, ebp
        push 0xac
        mov dword ptr [eax + 0x18], edx
        mov edx, dword ptr [eax + 0xcc]
        push 0x246
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4b2866:
        add esi, 0x4
        dec edi
        jnz L_4b2834
        mov ebp, 0x1
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_4b287b:
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b28d4
        mov eax, dword ptr [esi + 0x3c]
        test eax, eax
        jnz L_4b2903
        mov eax, dword ptr [esi + 0x1dc]
        test eax, eax
        jnz L_4b2903
        push 0x56dd6c
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x1dc], ebp
        mov eax, dword ptr [esi + 0x184]
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esi + 0x3c], ebp
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x1bc], eax
        add esp, 0x10
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_4b28d4:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b2903
        mov eax, dword ptr [esi + 0x40]
        test eax, eax
        jnz L_4b2903
        push 0x56dce8
        mov dword ptr [esi + 0x40], ebp
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
    L_4b2903:
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_4b290d:
        sub eax, 0x914
        jz L_4b2943
        dec eax
        jz L_4b2930
        dec eax
        jnz L_4b2c8d
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4b2c8d
    L_4b2930:
        mov dword ptr [esi + 0x18], 0x1
        mov dword ptr [esi + 0xc], 0x0
        jmp L_4b2c8d
    L_4b2943:
        mov ecx, dword ptr [esp + 0x6c]
        test dword ptr [ecx + 0x18], 0x10000
        jz L_4b2975
        mov edx, dword ptr [esp + 0x68]
        push 0x56dd50
        add edx, 0x44
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b2975
        cmp dword ptr [esi + 0x48], 0x1
        jnz L_4b2975
        dec dword ptr [esi + 0x1e0]
    L_4b2975:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_4b2982:
        mov eax, dword ptr [esi + 0x60]
        dec eax
        mov dword ptr [esi + 0x60], eax
        jnz L_4b2a14
        push 0x290
        lea edi, dword ptr [esi + 0x68]
        call dword ptr [locale_get_string]
        push eax
        push edi
        call dword ptr [strcpy_5453b0]
        mov eax, dword ptr [esi + 0x48]
        xor ebx, ebx
        add esp, 0xc
        cmp eax, ebx
        jnz L_4b2a6e
        push 0x56dd3c
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x48], 0x1
        push 0x56dd00
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push 0x1
        push 0x294
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi + 0x168]
        mov dword ptr [esi + 0xc], ebx
        push eax
        mov dword ptr [esi + 0x4c], ebx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0xc
        push 0x1
        push edi
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4b2c8d
    L_4b2a14:
        cmp eax, 0x1
        lea edi, dword ptr [esi + 0x68]
        jnz L_4b2a40
        push 0x291
        call dword ptr [locale_get_string]
        push eax
        push edi
        call dword ptr [strcpy_5453b0]
        add esp, 0xc
        push 0x1
        push edi
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4b2c8d
    L_4b2a40:
        push 0x293
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esi + 0x60]
        add esp, 0x4
        push eax
        push ecx
        push 0x292
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x56dd30
        push edi
        call dword ptr [crt_sprintf]
        add esp, 0x14
    L_4b2a6e:
        push 0x1
        push edi
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4b2c8d
    L_4b2a7e:
        cmp eax, 0x939
        ja L_4b2b3e
        jz L_4b2b33
        sub eax, 0x919
        jz L_4b2b28
        sub eax, 0xf
        jz L_4b2b03
        sub eax, 0x4
        jnz L_4b2c8d
        mov esi, dword ptr [esi + 0x1a4]
        xor edx, edx
        cmp esi, edx
        jz L_4b2c8d
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x30]
        rep stosd
        mov eax, dword ptr [esp + 0x68]
        mov ecx, dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x30], eax
        lea eax, dword ptr [esp + 0x30]
        push ecx
        push eax
        push edx
        push ebp
        push 0xf4
        mov dword ptr [esp + 0x48], esi
        mov dword ptr [esp + 0x50], edx
        mov dword ptr [esp + 0x4c], edx
        mov dword ptr [esp + 0x54], 0x11
        mov dword ptr [esp + 0x60], ebx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4b2c8d
    L_4b2b03:
        mov edx, dword ptr [esi + 0x194]
        push 0x0
        push 0x0
        push edx
        mov dword ptr [esi + 0x4c], 0x1
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x1cc], eax
        jmp L_4b2c8d
    L_4b2b28:
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x10], eax
        jmp L_4b2c8d
    L_4b2b33:
        mov ecx, dword ptr [esi + 0x10]
        mov dword ptr [esi + 0xc], ecx
        jmp L_4b2c8d
    L_4b2b3e:
        cmp eax, 0x93a
        jz L_4b2c7c
        cmp eax, 0xc13
        jz L_4b2b72
        cmp eax, 0x1c14
        jnz L_4b2c8d
        mov dword ptr [esi + 0x22c], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    L_4b2b72:
        xor edi, edi
        mov dword ptr [esi + 0x1dc], edi
        mov eax, dword ptr [esi + 0x194]
        cmp ebx, eax
        jnz L_4b2bc7
        cmp dword ptr [esi + 0x54], edi
        jnz L_4b2c8d
        push 0x56dd18
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x220]
        add esp, 0x8
        cmp eax, edi
        mov dword ptr [esi + 0x54], 0x1
        jz L_4b2bb8
        mov eax, dword ptr [eax + 0x8]
        and dword ptr [eax + 0x20], 0xfffffffb
    L_4b2bb8:
        mov dword ptr [esi + 0x18], 0x5
        mov dword ptr [esi + 0xc], edi
        jmp L_4b2c8d
    L_4b2bc7:
        cmp ebx, dword ptr [esi + 0x16c]
        jnz L_4b2c8d
        cmp dword ptr [esi + 0x2c], edi
        jnz L_4b2c8d
        push 0x56dcd0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov dword ptr [esi + 0x2c], 0x1
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x323
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov dword ptr [esi + 0x2a4], eax
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x20], eax
        mov dword ptr [esi + 0x1a4], edi
        fild dword ptr [esp + 0x20]
        push 0x293
        mov dword ptr [esi + 0x224], 0x41f00000
        lea edi, dword ptr [esi + 0x68]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c310]
        fadd dword ptr ds:[0x55c310]
        fstp dword ptr [esi + 0x228]
        call dword ptr [locale_get_string]
        mov edx, dword ptr [esi + 0x60]
        add esp, 0x14
        push eax
        push edx
        push 0x292
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x56dd30
        push edi
        call dword ptr [crt_sprintf]
        push 0x1
        push edi
        call dword ptr [send_72b_4add70]
        add esp, 0x1c
        jmp L_4b2c8d
    L_4b2c7c:
        mov esi, dword ptr [esi + 0x21c]
        test esi, esi
        jz L_4b2c8d
        mov eax, dword ptr [esi + 0x8]
        and dword ptr [eax + 0x20], 0xfffffffb
    L_4b2c8d:
        mov ecx, dword ptr [esp + 0x64]
        mov edx, dword ptr [esp + 0x68]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x78]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x6c]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x6c]
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x48
        ret
    }
}
RE_HOOK(0x4b1a30, fn_4b1a30, "83 ec 48 53 55 8b 6c 24 54");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_10_4b2f80).
// Ruft u. a. bt_log, sample_stop_4f4c70, sample_free_by_mask_4f4590, sound_stream_close_all_4f5230; Texte
// "C1M3:_Destroy", "C1M3:_Create"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4b2fe0
__declspec(naked) int __cdecl fn_4b2fe0() {
    __asm {
        push ecx
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x18]
        mov ebp, dword ptr [esp + 0x28]
        mov ebx, dword ptr [esp + 0x24]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x20]
        cmp eax, 0x927
        ja L_4b3760
        cmp eax, 0x927
        jz L_4b35f7
        cmp eax, 0x915
        ja L_4b345c
        jz L_4b33ee
        cmp eax, 0x8
        ja L_4b33d8
        jz L_4b3361
        dec eax
        jz L_4b3154
        dec eax
        jnz L_4b3b2f
        push 0x56e5f8
        call dword ptr [bt_log]
        add esp, 0x4
        lea edi, dword ptr [esi + 0xb8]
        mov ebx, 0x5
    L_4b3057:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4b3067
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4b3067:
        add edi, 0x4
        dec ebx
        jnz L_4b3057
        push 0x80
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea edi, dword ptr [esi + 0xc]
        mov ebx, 0x3
        xor ebp, ebp
    L_4b3089:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4b309a
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4b309a:
        add edi, 0x4
        dec ebx
        jnz L_4b3089
        mov eax, dword ptr [esi + 0x64]
        cmp eax, -0x1
        jz L_4b30b1
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4b30b1:
        lea edi, dword ptr [esi + 0x68]
        mov ebx, 0x7
    L_4b30b9:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4b30c9
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4b30c9:
        add edi, 0x4
        dec ebx
        jnz L_4b30b9
        mov eax, dword ptr [esi + 0x118]
        cmp eax, ebp
        jz L_4b30e6
        push ebp
        push ebp
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4b30e6:
        lea edi, dword ptr [esi + 0x13c]
        mov ebx, 0x4
    L_4b30f1:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4b3100
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_4b3100:
        add edi, 0x4
        dec ebx
        jnz L_4b30f1
        xor ebx, ebx
        lea edi, dword ptr [esi + 0xec]
    L_4b310e:
        mov eax, dword ptr [esi + 0x4]
        mov edx, 0x1
        mov ecx, ebx
        shl edx, cl
        test edx, eax
        jnz L_4b312f
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4b312f
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4b312f:
        inc ebx
        add edi, 0x4
        cmp ebx, 0x6
        jc L_4b310e
        mov eax, dword ptr [esi + 0x48]
        cmp eax, ebp
        jz L_4b3b2f
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x48], ebp
        jmp L_4b3b2f
    L_4b3154:
        push 0x56e5e8
        call dword ptr [bt_log]
        mov ecx, 0x5c
        xor eax, eax
        mov edi, esi
        xor ebp, ebp
        rep stosd
        push esi
        mov dword ptr [esi], ebp
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x8], ebp
        mov dword ptr [esi + 0x24], ebp
        mov dword ptr [esi + 0x28], ebp
        mov dword ptr [esi + 0x2c], ebp
        mov dword ptr [esi + 0x30], ebp
        mov dword ptr [esi + 0x34], ebp
        mov dword ptr [esi + 0x38], ebp
        mov dword ptr [esi + 0x3c], ebp
        mov dword ptr [esi + 0x40], ebp
        mov dword ptr [esi + 0x44], ebp
        call dword ptr [c1m3_set_retrieval_zone_4b4410]
        add esp, 0x8
        or eax, 0xffffffff
        mov dword ptr [esi + 0x48], ebp
        mov dword ptr [esi + 0x4c], ebp
        mov dword ptr [esi + 0x50], ebp
        mov dword ptr [esi + 0x54], ebp
        mov dword ptr [esi + 0x58], ebp
        mov dword ptr [esi + 0x5c], ebp
        mov dword ptr [esi + 0x60], ebp
        mov dword ptr [esi + 0xb4], ebp
        mov dword ptr [esi + 0xb8], eax
        mov ecx, 0x6
        mov dword ptr [esi + 0xbc], eax
        mov dword ptr [esi + 0xc0], eax
        mov dword ptr [esi + 0xc4], eax
        mov dword ptr [esi + 0xc8], eax
        lea eax, dword ptr [esi + 0xec]
    L_4b31de:
        mov dword ptr [eax - 0x20], ebp
        mov dword ptr [eax], ebp
        add eax, 0x4
        dec ecx
        jnz L_4b31de
        xor ecx, ecx
        mov dword ptr [esi + 0xe4], ebp
        mov dword ptr [esi + 0xe8], ebp
        mov dword ptr [esi + 0x104], ebp
        mov dword ptr [esi + 0x108], ebp
        mov dword ptr [esi + 0x10c], ecx
        mov dword ptr [esi + 0x110], ecx
        mov dword ptr [esi + 0x114], ecx
        mov dword ptr [esi + 0x118], ebp
        mov dword ptr [esi + 0x11c], ebp
        mov dword ptr [esi + 0x120], ebp
        mov dword ptr [esi + 0x128], ebp
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        lea eax, dword ptr [esi + 0x13c]
        fild dword ptr [esp + 0x10]
        mov ecx, 0x4
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esi + 0x124]
    L_4b325d:
        mov dword ptr [eax - 0x10], ebp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x20], ebp
        add eax, 0x4
        dec ecx
        jnz L_4b325d
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x80
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        mov edx, dword ptr [esp + 0x20]
        push 0x1
        push ebp
        push 0x1
        push edx
        call dword ptr [timer_add_537610]
        lea edi, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x48], eax
        add esp, 0x18
        mov eax, edi
        mov ecx, 0x3
    L_4b329f:
        mov dword ptr [eax + 0xc], ebp
        mov dword ptr [eax], ebp
        add eax, 0x4
        dec ecx
        jnz L_4b329f
        push 0x56e5c8
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56e5ac
        mov dword ptr [edi], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56e590
        mov dword ptr [esi + 0x10], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0xc
        mov dword ptr [esi + 0x14], eax
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x56e574
        call dword ptr [bt_log]
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c1m3_create_in_game_units_4b4070]
        push esi
        call dword ptr [c1m3_find_special_units_4b41a0]
        push esi
        call dword ptr [c1m3_init_event_icons_4b4270]
        push esi
        call dword ptr [list_slots_init_4b4330]
        call dword ptr [bug_holes_collect_5b8374_4f1860]
        push ebp
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebp
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebp
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebp
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebp
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x38
        jmp L_4b3b2f
    L_4b3361:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4c]
        mov al, byte ptr [esi]
        xor ebp, ebp
        test al, 0x2
        fstp dword ptr [esi + 0x4c]
        jz L_4b33ab
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xb4]
        fst dword ptr [esi + 0xb4]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4b33ab
        push 0x56e558
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi + 0xb4], ebp
        mov dword ptr [esi], eax
    L_4b33ab:
        push esi
        push edi
        call dword ptr [c1m3_state_update_4b3ba0]
        push esi
        call dword ptr [field70_set_reciprocal_timer4_4b4bc0]
        mov eax, dword ptr [esi + 0x104]
        add esp, 0xc
        cmp eax, ebp
        jbe L_4b3b2f
        push esi
        push edi
        call dword ptr [timer_random_effect_near_5b7f18_4b4f60]
        add esp, 0x8
        jmp L_4b3b2f
    L_4b33d8:
        cmp eax, 0x913
        jnz L_4b3b2f
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4b33ee:
        push 0x56e540
        call dword ptr [bt_log]
        fld dword ptr [ebp + 0x8]
        push ecx
        fstp qword ptr [esp]
        fld dword ptr [ebp + 0x4]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebp]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebx + 0x8]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebx + 0x4]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [ebx]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x56e508
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x5c]
        xor ebp, ebp
        add esp, 0x34
        cmp eax, ebp
        jnz L_4b3b2f
        push esi
        push edi
        call dword ptr [c1m3_begin_camp_fire_scene_4b4490]
        add esp, 0x8
        call dword ptr [owner_flag28_set_send_733_4ae210]
        mov dword ptr [esi + 0x4c], ebp
        jmp L_4b3b2f
    L_4b345c:
        add eax, 0xfffff6e8
        cmp eax, 0x4
        ja L_4b3b2f
        cmp eax, 0
        je L_4b35cc
        cmp eax, 1
        je L_4b35df
        cmp eax, 2
        je L_4b3471
        cmp eax, 3
        je L_4b3b2f
        cmp eax, 4
        je L_4b34a9
        int 3  // Sprungtabelle 0x4b3b60 (5 Einträge), eax vorher geprüft
    L_4b3471:
        push ebx
        push 0x56e4e4
        call dword ptr [bt_log]
        push ebx
        push esi
        call dword ptr [find_slot_tablecc_4b4460]
        add esp, 0x10
        cmp eax, -0x1
        jz L_4b3b2f
        mov edx, dword ptr [eax*4 + 0x56df94]
        push edx
        push 0x56e4c0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4b3b2f
    L_4b34a9:
        cmp ebp, 0x15
        jnz L_4b3b2f
        mov eax, dword ptr [esi + 0x104]
        dec eax
        push eax
        push ebx
        push 0x56e494
        call dword ptr [bt_log]
        add esp, 0xc
        xor ebp, ebp
        xor edi, edi
        lea eax, dword ptr [esi + 0x10c]
    L_4b34d2:
        cmp dword ptr [eax], ebx
        jz L_4b34e1
        inc edi
        add eax, 0x4
        cmp edi, 0x3
        jc L_4b34d2
        jmp L_4b34fe
    L_4b34e1:
        mov ecx, dword ptr [esi + edi*4 + 0x68]
        push ebx
        push ecx
        push 0x56e46c
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + edi*4 + 0x68]
        push edx
        call dword ptr [list_entry_clear_flag20_4f9c90]
        add esp, 0x10
    L_4b34fe:
        mov edx, dword ptr [esi + 0x104]
        mov ecx, 0x2
        dec edx
        mov eax, edx
        mov dword ptr [esi + 0x104], edx
        sub eax, ebp
        jz L_4b355e
        dec eax
        jz L_4b353d
        dec eax
        jnz L_4b3571
        mov eax, dword ptr [esi]
        test al, 0x1
        jnz L_4b3571
        cmp dword ptr [esi + 0x5c], ecx
        jnz L_4b3571
        test al, 0x10
        jnz L_4b3571
        mov eax, dword ptr [esp + 0x18]
        push 0x10
        push esi
        push eax
        call dword ptr [fn_4b3d30]
        add esp, 0xc
        jmp L_4b3571
    L_4b353d:
        mov eax, dword ptr [esi]
        test al, 0x1
        jnz L_4b3571
        cmp dword ptr [esi + 0x5c], ecx
        jnz L_4b3571
        test al, 0x20
        jnz L_4b3571
        mov ecx, dword ptr [esp + 0x18]
        push 0x20
        push esi
        push ecx
        call dword ptr [fn_4b3d30]
        add esp, 0xc
        jmp L_4b3571
    L_4b355e:
        push 0x56e44c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x40
        mov dword ptr [esi], eax
    L_4b3571:
        cmp dword ptr [esi + 0x5c], 0x2
        jnz L_4b3b2f
        cmp dword ptr [esi + 0x104], ebp
        jbe L_4b35c4
        push 0x29c
        call dword ptr [locale_get_string]
        mov edx, dword ptr [esi + 0x104]
        add esp, 0x4
        push eax
        mov eax, dword ptr [esi + 0x5c]
        push edx
        push eax
        push 0x295
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x18
        jmp L_4b3b2f
    L_4b35c4:
        push ebp
        push 0x2
        jmp L_4b3723
    L_4b35cc:
        push ebx
        push 0x56e41c
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4b3b2f
    L_4b35df:
        push 0x56e400
        call dword ptr [bt_log]
        push esi
        call dword ptr [c1m3_halt_mission_4b4f10]
        add esp, 0x8
        jmp L_4b3b2f
    L_4b35f7:
        mov edi, dword ptr [esp + 0x24]
        push edi
        push 0x56e3e0
        call dword ptr [bt_log]
        push edi
        push esi
        call dword ptr [find_slot_tablecc_4b4460]
        mov ebx, eax
        add esp, 0x10
        cmp ebx, -0x1
        jz L_4b3b2f
        mov ecx, edi
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        xor ebp, ebp
        add esp, 0x4
        cmp edi, ebp
        jz L_4b368e
        mov ecx, dword ptr [edi + 0x18]
        mov edx, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        or ecx, 0x10e00000
        push 0x41e
        push edx
        mov dword ptr [edi + 0x18], ecx
        call dword ptr [input_dispatch]
        add edi, 0x20
        push edi
        push 0x183
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [esi + ebx*4 + 0xec]
        add esp, 0x18
        cmp eax, ebp
        jz L_4b368e
        mov ecx, dword ptr [eax + 0x40]
        mov edx, dword ptr [esp + 0x24]
        cmp ecx, edx
        jnz L_4b368e
        push eax
        call dword ptr [unit_slot_assign_4f1fa0]
        mov eax, dword ptr [esi + 0x4]
        mov edx, 0x1
        mov ecx, ebx
        add esp, 0x4
        shl edx, cl
        or eax, edx
        mov dword ptr [esi + 0x4], eax
    L_4b368e:
        mov eax, dword ptr [esp + 0x24]
        push eax
        push esi
        call dword ptr [slot_clear_by_key_4b43c0]
        mov eax, dword ptr [esi + 0xe8]
        add esp, 0x8
        dec eax
        mov dword ptr [esi + 0xe8], eax
        jnz L_4b373e
        test byte ptr [esi], 0x8
        jnz L_4b3b2f
        mov ecx, dword ptr [esp + 0x18]
        push 0x8
        push esi
        push ecx
        call dword ptr [fn_4b3d30]
        mov eax, dword ptr [esi + 0x104]
        add esp, 0xc
        cmp eax, ebp
        jbe L_4b371a
        push 0x29c
        mov dword ptr [esi + 0x5c], 0x2
        call dword ptr [locale_get_string]
        mov edx, dword ptr [esi + 0x104]
        add esp, 0x4
        push eax
        mov eax, dword ptr [esi + 0x5c]
        push edx
        push eax
    L_4b36f2:
        push 0x295
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x18
        jmp L_4b3b2f
    L_4b371a:
        push ebp
        mov dword ptr [esi + 0x5c], 0x1
        push ebp
    L_4b3723:
        push 0x295
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4b3b2f
    L_4b373e:
        push 0x29c
        mov dword ptr [esi + 0x5c], 0x1
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esi + 0xe8]
        mov edx, dword ptr [esi + 0x5c]
        add esp, 0x4
        push eax
        push ecx
        push edx
        jmp L_4b36f2
    L_4b3760:
        cmp eax, 0xc13
        ja L_4b3917
        jz L_4b38ca
        add eax, 0xfffff6d8
        cmp eax, 0x11
        ja L_4b3b2f
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4b3b88]
        cmp ecx, 0
        je L_4b378e
        cmp ecx, 1
        je L_4b37f1
        cmp ecx, 2
        je L_4b3872
        cmp ecx, 3
        je L_4b385c
        cmp ecx, 4
        je L_4b3b2f
        int 3  // Sprungtabelle 0x4b3b74 (5 Einträge), ecx vorher geprüft
    L_4b378e:
        push 0x56e3b0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x2
        mov eax, 0x56e3ac
        jnz L_4b37ac
        mov eax, 0x56e3a4
    L_4b37ac:
        push eax
        push 0x56e37c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test ah, 0x1
        mov eax, 0x56e3ac
        jnz L_4b37cb
        mov eax, 0x56e3a4
    L_4b37cb:
        push eax
        push 0x56e350
        call dword ptr [bt_log]
        push 0x200
        push esi
        push edi
        call dword ptr [fn_4b3d30]
        add esp, 0x14
        mov dword ptr [esi + 0x5c], 0x4
        jmp L_4b3b2f
    L_4b37f1:
        push 0x56e31c
        call dword ptr [bt_log]
        add esp, 0x4
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b3b2f
        mov eax, dword ptr [esi]
        test ah, 0x8
        jnz L_4b3b2f
        push 0x56e2f4
        call dword ptr [bt_log]
        push 0x29d
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0xc
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x5c]
        add esp, 0x10
        mov dword ptr [esi + 0x60], edx
        mov dword ptr [esi + 0x5c], 0x5
        jmp L_4b3b2f
    L_4b385c:
        push 0x56e2e0
        call dword ptr [bt_log]
        push esi
        push edi
        call dword ptr [c1m3_timer_reset_4b4e90]
        jmp L_4b3b2c
    L_4b3872:
        push 0x56e2c8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test al, 0x1
        jnz L_4b3b2f
        test ah, 0x1
        jnz L_4b389d
        push 0x100
        push esi
        push edi
        call dword ptr [fn_4b3d30]
        add esp, 0xc
    L_4b389d:
        push 0x1
        push 0x3
        push 0x295
        mov dword ptr [esi + 0x5c], 0x3
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0x4c], 0x0
        jmp L_4b3b2f
    L_4b38ca:
        push ebp
        push ebx
        push 0x56e28c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0xc
        cmp ebp, eax
        jnz L_4b38fc
        mov eax, dword ptr [esi]
        test ah, 0x4
        jnz L_4b3b2f
        push 0x400
        push esi
        push edi
        call dword ptr [fn_4b3d30]
        jmp L_4b3b2c
    L_4b38fc:
        cmp ebp, dword ptr [esi + 0x14]
        jnz L_4b3b2f
        push 0x56e264
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4b3b2f
    L_4b3917:
        cmp eax, 0x1413
        jz L_4b3b20
        cmp eax, 0x1717
        jz L_4b3956
        cmp eax, 0x1c14
        jnz L_4b3b2f
        push 0x56e250
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x118], 0x0
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4b3956:
        push ebx
        push ebp
        push 0x56e20c
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b3b2f
        xor ebp, ebp
        cmp ebx, 0x56dec0
        jnz L_4b39a6
        push 0x56e1cc
        call dword ptr [bt_log]
        push 0x29c
        mov dword ptr [esi + 0x5c], 0x1
        call dword ptr [locale_get_string]
        add esp, 0x8
        push eax
        mov eax, dword ptr [esi + 0xe8]
        jmp L_4b3a34
    L_4b39a6:
        cmp ebx, 0x56ded8
        jnz L_4b3a98
        push 0x56e180
        call dword ptr [bt_log]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x68]
        mov ebx, 0x3
    L_4b39c7:
        mov edx, dword ptr [edi + 0xa4]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_4b3a09
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4b3a09
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [edi]
        push 0x1
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0xc
    L_4b3a09:
        add edi, 0x4
        dec ebx
        jnz L_4b39c7
        mov eax, dword ptr [esi + 0x104]
        mov dword ptr [esi + 0x5c], 0x2
        cmp eax, ebp
        jbe L_4b3a6d
        push 0x29c
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        mov eax, dword ptr [esi + 0x104]
    L_4b3a34:
        mov ecx, dword ptr [esi + 0x5c]
        push eax
        push ecx
        push 0x295
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x18
        or al, 0x2
        mov dword ptr [esi + 0xb4], ebp
        mov dword ptr [esi], eax
        jmp L_4b3b2f
    L_4b3a6d:
        push 0x1
        push 0x2
    L_4b3a71:
        push 0x295
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi + 0xb4], ebp
        mov dword ptr [esi], eax
        jmp L_4b3b2f
    L_4b3a98:
        cmp ebx, 0x56def0
        jnz L_4b3aee
        push 0x56e144
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x1
        jnz L_4b3ac3
        push 0x100
        push esi
        push edi
        call dword ptr [fn_4b3d30]
        add esp, 0xc
    L_4b3ac3:
        lea edi, dword ptr [esi + 0x68]
        mov ebx, 0x3
    L_4b3acb:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4b3adb
        push eax
        call dword ptr [list_entry_clear_flag20_4f9c90]
        add esp, 0x4
    L_4b3adb:
        add edi, 0x4
        dec ebx
        jnz L_4b3acb
        push 0x1
        mov dword ptr [esi + 0x5c], 0x3
        push 0x3
        jmp L_4b3a71
    L_4b3aee:
        cmp ebx, 0x56df08
        jnz L_4b3afd
        push 0x56e108
        jmp L_4b3b0a
    L_4b3afd:
        cmp ebx, 0x56df20
        jnz L_4b3b12
        push 0x56e0cc
    L_4b3b0a:
        call dword ptr [bt_log]
        add esp, 0x4
    L_4b3b12:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0xb4], ebp
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_4b3b2f
    L_4b3b20:
        push ebp
        push ebx
        push 0x56e09c
        call dword ptr [bt_log]
    L_4b3b2c:
        add esp, 0xc
    L_4b3b2f:
        mov eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [esp + 0x24]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x28]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x28]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    }
}
RE_HOOK(0x4b2fe0, fn_4b2fe0, "51 53 55 56 57 8b 7c 24 18");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_11_4b5400).
// Ruft u. a. bt_log, sample_free_by_mask_4f4590, node_release_492030, object_remove_by_key_5391e0; Texte
// "C1M4:_Mission_destroyed", "C1M4:_Mission_Created_-_Obje"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4b5460
__declspec(naked) int __cdecl fn_4b5460() {
    __asm {
        sub esp, 0x50
        push ebx
        mov ebx, dword ptr [esp + 0x58]
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x6c]
        cmp eax, 0x928
        ja L_4b6150
        cmp eax, 0x928
        jz L_4b6138
        cmp eax, 0x914
        ja L_4b5fb9
        jz L_4b5f90
        cmp eax, 0x8
        ja L_4b5ece
        jz L_4b5a66
        dec eax
        jz L_4b556b
        dec eax
        jnz L_4b64c9
        push 0x56ecb0
        call dword ptr [bt_log]
        push 0x100
        call dword ptr [sample_free_by_mask_4f4590]
        mov ecx, dword ptr [esi + 0xd4]
        push ecx
        call dword ptr [node_release_492030]
        push 0x69bf
        call dword ptr [object_remove_by_key_5391e0]
        push 0x69c0
        call dword ptr [object_remove_by_key_5391e0]
        add esp, 0x14
        lea edi, dword ptr [esi + 0x80]
        mov ebx, 0x3
    L_4b54ff:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4b5524
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4b5524:
        add edi, 0x4
        dec ebx
        jnz L_4b54ff
        lea edi, dword ptr [esi + 0x28]
        mov ebx, 0x5
    L_4b5532:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_4b5547
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], 0x0
    L_4b5547:
        add edi, 0x4
        dec ebx
        jnz L_4b5532
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4b64c9
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
        jmp L_4b64c9
    L_4b556b:
        push 0x56ec1c
        call dword ptr [bt_log]
        push 0x56ebd0
        call dword ptr [bt_log]
        mov ecx, 0x3d
        xor eax, eax
        mov edi, esi
        push 0x56ebac
        rep stosd
        mov dword ptr [esi + 0xcc], 0xffffffff
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56eb8c
        mov dword ptr [esi + 0x28], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56eb68
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56eb48
        mov dword ptr [esi + 0x30], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56eb28
        mov dword ptr [esi + 0x34], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x1c
        mov dword ptr [esi + 0x38], eax
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56eb10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        lea ebx, dword ptr [esi + 0x74]
        xor edx, edx
        mov eax, ebx
        mov dword ptr [esi + 0x50], 0x0
        mov dword ptr [esi + 0x8c], 0x3
        mov dword ptr [eax], edx
        mov dword ptr [eax + 0x4], edx
        push edx
        push edx
        mov dword ptr [eax + 0x8], edx
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x1c
        mov dword ptr [esi + 0x40], eax
        call dword ptr [send_11b_49adc0]
        mov dword ptr [esp + 0x10], eax
        mov dword ptr [esp + 0x14], 0x0
        mov dword ptr [esp + 0x18], 0xbf800000
        mov dword ptr [esp + 0x1c], 0x0
        mov ebp, 0x56e9d4
    L_4b56bd:
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x20]
        rep stosd
        mov dword ptr [esp + 0x44], eax
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0x2c]
        mov edx, dword ptr [eax + 0x8]
        add eax, 0xc
        mov dword ptr [esp + 0x40], eax
        mov eax, dword ptr [ebp]
        push eax
        push ecx
        mov dword ptr [esp + 0x2c], edx
        mov dword ptr [esp + 0x50], 0x1
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x28], 0xc9
        call dword ptr [table_entry_by_name_51bb70]
        lea edx, dword ptr [eax + 0x44]
        add eax, 0x50
        mov ecx, dword ptr [edx]
        mov dword ptr [esp + 0x30], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x34], ecx
        lea ecx, dword ptr [esp + 0x54]
        mov edx, dword ptr [edx + 0x8]
        push ecx
        mov dword ptr [esp + 0x3c], edx
        lea edx, dword ptr [esp + 0x20]
        push edx
        push eax
        call dword ptr [quat_rotate_vec3_53d050]
        lea eax, dword ptr [esp + 0x34]
        push 0x0
        push eax
        call dword ptr [dispatch_113_49ade0]
        mov dword ptr [ebx], eax
        mov ecx, dword ptr [eax + 0x10]
        mov dword ptr [ebx + 0xc], ecx
        mov eax, dword ptr [ebx]
        push 0x1
        push 0x0
        mov ecx, dword ptr [eax + 0x18]
        push 0x1c14
        and ecx, 0xffbfffff
        mov dword ptr [eax + 0x18], ecx
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add ebp, 0x4
        add esp, 0x2c
        add ebx, 0x4
        cmp ebp, 0x56e9e0
        jc L_4b56bd
        lea ebp, dword ptr [esi + 0x94]
        mov dword ptr [esi + 0x6c], 0xffffffff
        mov eax, ebp
        mov ecx, 0x5
        xor ebx, ebx
    L_4b57a3:
        mov dword ptr [eax - 0x88], ebx
        mov dword ptr [eax], 0xffffffff
        add eax, 0x4
        dec ecx
        jnz L_4b57a3
        lea edi, dword ptr [esi + 0x54]
        mov ecx, 0x6
        xor eax, eax
        rep stosd
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x100
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        mov ecx, dword ptr [esi + 0x28]
        push ebx
        push ebx
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x20], ebx
        mov dword ptr [esi + 0x24], ebx
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5690b8
        push edx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        mov eax, edi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x34], ecx
        lea ecx, dword ptr [esp + 0x34]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x3c], edx
        push ebx
        mov eax, dword ptr [eax + 0x8]
        push ebx
        push 0x2
        mov dword ptr [esp + 0x4c], eax
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffffff00
        push 0x400
        push 0x11
        push ebx
        push edi
        mov dword ptr [ebp], eax
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x48
        mov dword ptr [esi + 0xac], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56eb08
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push eax
        push 0x8e
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56eb00
        push eax
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push eax
        push 0x8e
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56eaf8
        push ecx
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr ds:[0x5d20fc]
        push ebx
        push 0x4b6670
        push eax
        push edx
        call dword ptr [list_foreach_others_48d950]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56eaf0
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x40
        push ebx
        push 0x4b6670
        mov ecx, dword ptr ds:[0x5d20fc]
        push eax
        push ecx
        call dword ptr [list_foreach_others_48d950]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56eae8
        push edx
        call dword ptr [foreach_result_488110]
        push ebx
        push 0x4b6670
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [list_foreach_others_48d950]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56eae0
        push ecx
        call dword ptr [foreach_result_488110]
        lea edx, dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x40], ebx
        push edx
        push 0x4b8230
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [list_foreach_others_48d950]
        mov eax, dword ptr [esp + 0x50]
        add esp, 0x40
        mov dword ptr [esi + 0xe8], eax
        push ebx
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56ead8
        push ecx
        call dword ptr [foreach_result_488110]
        lea edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x24], ebx
        push edx
        push 0x4b8230
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [list_foreach_others_48d950]
        mov eax, dword ptr [esp + 0x34]
        push ebx
        push ebx
        push eax
        mov dword ptr [esi + 0xec], eax
        call dword ptr [table_add_entry_4f2a80]
        mov ecx, dword ptr [esi + 0xec]
        push ecx
        call dword ptr [table_set_flag80_4f33e0]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ead0
        push edx
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr ds:[0x5d20fc]
        lea ecx, dword ptr [esp + 0x4c]
        push ecx
        push 0x4b8230
        push eax
        push edx
        mov dword ptr [esp + 0x5c], ebx
        call dword ptr [list_foreach_others_48d950]
        mov eax, dword ptr [esp + 0x5c]
        add esp, 0x4c
        mov dword ptr [esi + 0xf0], eax
        push ebx
        push ebx
        push eax
        call dword ptr [table_add_entry_4f2a80]
        mov eax, dword ptr [esi + 0xf0]
        push eax
        call dword ptr [table_set_flag80_4f33e0]
        push ebx
        push 0xffffff00
        push 0x400
        push 0x11
        push ebx
        mov ecx, dword ptr [esi + 0xf0]
        add ecx, 0x10
        push ecx
        call dword ptr [list_entry_add_4f9b40]
        mov edx, dword ptr [esi + 0x50]
        add esp, 0x28
        mov dword ptr [esi + 0xb0], eax
        push 0x1
        push edx
        push 0x29e
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        push ebx
        mov dword ptr [esi + 0xc8], 0x4
        mov dword ptr [esi + 0xc4], ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push esi
        call dword ptr [load_truck_sprites_4b66b0]
        mov edi, dword ptr [esp + 0x78]
        add esp, 0x14
        push 0x1
        push ebx
        push ebx
        push edi
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push 0x1
        push ebx
        push 0x1
        push edi
        mov dword ptr [esi + 0xd4], eax
        call dword ptr [timer_add_537610]
        add esp, 0x24
        mov dword ptr [esi], eax
        call dword ptr [frame_stats_warmup]
        jmp L_4b64c9
    L_4b5a66:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0x50]
        mov ebp, 0x1
        cmp eax, 0x2
        fstp dword ptr [esi + 0x8]
        jnz L_4b5af8
        test byte ptr [esi + 0xe4], 0x20
        jnz L_4b5af8
        mov eax, dword ptr [esi + 0xec]
        push eax
        call dword ptr [table_value_not_positive_4f2cc0]
        add esp, 0x4
        test eax, eax
        jz L_4b5af8
        mov ecx, dword ptr [esi + 0xf0]
        push ecx
        call dword ptr [table_value_not_positive_4f2cc0]
        add esp, 0x4
        test eax, eax
        jz L_4b5af8
        mov ebx, dword ptr [esi + 0xe4]
        mov edx, dword ptr [esi + 0xec]
        or ebx, 0x20
        push edx
        mov dword ptr [esi + 0xe4], ebx
        call dword ptr [misscont_lock_rzone_4f3290]
        mov eax, dword ptr [esi + 0xf0]
        push eax
        call dword ptr [misscont_lock_rzone_4f3290]
        mov ecx, dword ptr [esi + 0x44]
        push 0x3f4ccccd
        push ecx
        call dword ptr [field30_exchangef_51cbf0]
        fstp st
        add esp, 0x10
        mov dword ptr [esi + 0xc8], ebp
    L_4b5af8:
        mov eax, dword ptr [esi + 0xcc]
        xor edi, edi
        cmp eax, edi
        jl L_4b5b14
        mov edx, dword ptr [esi + 0x7c]
        add edx, 0x20
        push edx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
    L_4b5b14:
        mov ecx, dword ptr [esi + 0x44]
        mov ebx, 0x4
        cmp ecx, edi
        jz L_4b5bf9
        mov eax, dword ptr [esi + 0xc8]
        cmp eax, ebp
        jnz L_4b5b9e
        fld dword ptr [esi + 0xc4]
        fcomp dword ptr ds:[0x55c330]
        fnstsw ax
        test ah, 0x1
        jz L_4b5b83
        fld dword ptr [esi + 0xc4]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_4b5b5a
        mov dword ptr [esi + 0xc4], edi
    L_4b5b5a:
        mov eax, dword ptr [esi + 0xc4]
        push eax
        push ecx
        call dword ptr [field30_exchangef_51cbf0]
        fstp st
        fld dword ptr [esi + 0x4]
        fmul dword ptr ds:[0x55c84c]
        add esp, 0x8
        fadd dword ptr [esi + 0xc4]
        fstp dword ptr [esi + 0xc4]
        jmp L_4b5bf9
    L_4b5b83:
        mov dword ptr [esi + 0xc4], 0x3f4ccccd
        mov dword ptr [esi + 0xc8], 0x8
        push 0x3f4ccccd
        jmp L_4b5bee
    L_4b5b9e:
        cmp eax, 0x2
        jnz L_4b5bf9
        fld dword ptr [esi + 0xc4]
        fst dword ptr [esp + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x41
        jnz L_4b5be1
        mov edx, dword ptr [esp + 0x10]
        push edx
        push ecx
        call dword ptr [field30_exchangef_51cbf0]
        fstp st
        fld dword ptr [esi + 0x4]
        fmul dword ptr ds:[0x55c84c]
        add esp, 0x8
        fsubr dword ptr [esi + 0xc4]
        fstp dword ptr [esi + 0xc4]
        jmp L_4b5bf9
    L_4b5be1:
        mov dword ptr [esi + 0xc4], edi
        mov dword ptr [esi + 0xc8], ebx
        push edi
    L_4b5bee:
        push ecx
        call dword ptr [field30_exchangef_51cbf0]
        fstp st
        add esp, 0x8
    L_4b5bf9:
        cmp dword ptr [esi + 0x50], ebx
        jnz L_4b5c10
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b5c10
        push esi
        call dword ptr [check_player_unit_set_state_4b6580]
        add esp, 0x4
    L_4b5c10:
        cmp dword ptr [esi + 0x6c], edi
        jl L_4b5e36
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x70]
        fst dword ptr [esi + 0x70]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_4b5e3f
        cmp dword ptr [esi + 0x6c], edi
        jnz L_4b5e2f
        cmp dword ptr [esi + 0x50], ebp
        jz L_4b5e2f
        test byte ptr [esi + 0xe4], 0x10
        jnz L_4b5e2f
        push 0x56eab4
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea ebx, dword ptr [eax + 0xc]
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x14
        test edi, edi
        jz L_4b5cde
        mov ebp, 0x22
    L_4b5c8f:
        cmp dword ptr [edi + 0x1c], ebp
        jnz L_4b5cc9
        mov eax, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x34e
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_4b5cc9
        mov ecx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x358
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4b5cc9:
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_4b5c8f
        mov ebp, 0x1
    L_4b5cde:
        mov edx, dword ptr [esi + 0x7c]
        add edx, 0x20
        push edx
        push 0x30d
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov ebx, dword ptr [esi + 0xe4]
        mov dword ptr [esi + 0xcc], eax
        mov eax, dword ptr [esi + 0x30]
        push 0x0
        or ebx, 0x10
        push 0x0
        push eax
        mov dword ptr [esi + 0xe4], ebx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x44], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56eaf8
        push ecx
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x0
        push 0x4b6690
        push eax
        push edx
        call dword ptr [list_foreach_others_48d950]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56eaf0
        push eax
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x0
        push 0x4b6690
        push eax
        push ecx
        call dword ptr [list_foreach_others_48d950]
        mov edx, dword ptr ds:[0x5d20fc]
        add esp, 0x44
        push 0x56eae8
        push edx
        call dword ptr [foreach_result_488110]
        push 0x0
        push 0x4b6690
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [list_foreach_others_48d950]
        mov ecx, dword ptr [esi + 0x44]
        push 0x0
        push ecx
        call dword ptr [field30_exchangef_51cbf0]
        push ebp
        mov dword ptr [esi + 0xc8], 0x4
        fstp st
        call dword ptr [owner_set_mode_f70_4ade10]
        mov dword ptr [esi + 0xe0], ebp
        mov dword ptr [esi + 0x50], ebp
        add esp, 0x24
        mov ebx, 0x56e9d4
        lea edi, dword ptr [esi + 0x74]
        mov ebp, 0x400000
    L_4b5dba:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [eax + 0x18]
        or ecx, ebp
        mov dword ptr [eax + 0x18], ecx
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x30]
        push edx
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        mov ecx, dword ptr [edi]
        and edx, 0xfffffffc
        mov dword ptr [eax + 0x90], ecx
        or edx, 0x4
        push 0x1
        mov dword ptr [eax + 0x40], edx
        mov eax, dword ptr [edi]
        push 0x0
        push 0x1c14
        mov ecx, dword ptr [eax + 0xcc]
        push ecx
        call dword ptr [input_dispatch]
        add ebx, 0x4
        add esp, 0x18
        add edi, 0x4
        cmp ebx, 0x56e9e0
        jc L_4b5dba
        mov edx, dword ptr [esi + 0x50]
        push 0x1
        push edx
        push 0x29e
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov ebp, 0x1
        xor edi, edi
    L_4b5e2f:
        mov eax, dword ptr [esi + 0x6c]
        mov dword ptr [esi + eax*4 + 0x54], edi
    L_4b5e36:
        push esi
        call dword ptr [select_first_one_4b6550]
        add esp, 0x4
    L_4b5e3f:
        mov eax, dword ptr [esi + 0xd0]
        cmp eax, 0x4
        ja L_4b64c9
        cmp eax, 0
        je L_4b5e55
        cmp eax, 1
        je L_4b64c9
        cmp eax, 2
        je L_4b5e60
        cmp eax, 3
        je L_4b5e78
        cmp eax, 4
        je L_4b5eb5
        int 3  // Sprungtabelle 0x4b6500 (5 Einträge), eax vorher geprüft
    L_4b5e55:
        mov dword ptr [esi + 0xd0], ebp
        jmp L_4b64c9
    L_4b5e60:
        mov ecx, dword ptr [esp + 0x64]
        push 0x0
        push 0x0
        push 0x2
        push ecx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4b64c9
    L_4b5e78:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4b64c9
        push 0x0
        push 0x2
    L_4b5e90:
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0xd0], ebp
        mov dword ptr [esi + 0x4], 0x0
        jmp L_4b64c9
    L_4b5eb5:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c758]
        fnstsw ax
        test ah, 0x41
        jnz L_4b64c9
        push 0x0
        push ebp
        jmp L_4b5e90
    L_4b5ece:
        cmp eax, 0x10
        jz L_4b5f9d
        cmp eax, 0x913
        jnz L_4b64c9
        test ebp, ebp
        jnz L_4b5ef3
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b64c9
    L_4b5ef3:
        test dword ptr [ebp + 0x18], 0x10000
        jz L_4b5f90
        mov edx, dword ptr [esp + 0x70]
        push 0x5690b8
        add edx, 0x44
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b5f90
        mov eax, dword ptr [esi + 0x50]
        test eax, eax
        jnz L_4b5f90
        cmp dword ptr [ebp + 0x1c], 0xc9
        jz L_4b5f90
        mov eax, dword ptr [esi + 0x54]
        test eax, eax
        jnz L_4b5f90
        push 0x56ea98
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x56e9e8
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x94]
        mov dword ptr [esi + 0x54], 0x1
        push eax
        mov dword ptr [esi + 0x70], 0x41700000
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0xac]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov edx, dword ptr [esi + 0xb0]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0xb0]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x1c
    L_4b5f90:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4b5f9d:
        mov eax, dword ptr [esi + 0xe0]
        test eax, eax
        jz L_4b64c9
        push esi
        call dword ptr [billboard_quad_draw_4b67e0]
        add esp, 0x4
        jmp L_4b64c9
    L_4b5fb9:
        add eax, 0xfffff6eb
        cmp eax, 0x5
        ja L_4b64c9
        cmp eax, 0
        je L_4b5fce
        cmp eax, 1
        je L_4b5fd8
        cmp eax, 2
        je L_4b64c9
        cmp eax, 3
        je L_4b64c9
        cmp eax, 4
        je L_4b6113
        cmp eax, 5
        je L_4b5fea
        int 3  // Sprungtabelle 0x4b6514 (6 Einträge), eax vorher geprüft
    L_4b5fce:
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        jmp L_4b64c9
    L_4b5fd8:
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4b64c9
    L_4b5fea:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b64c9
        mov eax, dword ptr [esi + 0x7c]
        mov ecx, dword ptr [esp + 0x70]
        cmp ecx, dword ptr [eax + 0x10]
        jnz L_4b6057
        add eax, 0x20
        push eax
        push 0x30e
        call dword ptr [sound_play_slot_plain_4f4870]
        push 0x2
        push esi
        call dword ptr [mitransport_reset_4b6620]
        push 0x2a5
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        mov ecx, dword ptr [esi + 0x20]
        xor eax, eax
        add esp, 0x18
        cmp ecx, eax
        jnz L_4b6042
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi + 0xd0], 0x3
    L_4b6042:
        mov dword ptr [esi + 0xc8], 0x2
        mov dword ptr [esi + 0xc4], eax
        jmp L_4b64c9
    L_4b6057:
        xor ebx, ebx
        lea edi, dword ptr [esi + 0x74]
        mov ebp, 0x40
    L_4b6061:
        mov edx, dword ptr [edi]
        mov eax, dword ptr [esp + 0x70]
        cmp eax, dword ptr [edx + 0x10]
        jnz L_4b6101
        mov ecx, dword ptr [esi + 0x8c]
        dec ecx
        mov dword ptr [esi + 0x8c], ecx
        mov ecx, dword ptr [edi]
        add ecx, 0x20
        push ecx
        push 0x30e
        call dword ptr [sound_play_slot_plain_4f4870]
        push ebx
        push esi
        call dword ptr [mitransport_reset_4b6620]
        mov eax, dword ptr [edi]
        push 0x0
        push 0x0
        push 0x1c15
        mov edx, dword ptr [eax + 0x18]
        and edx, 0xffbfffff
        mov dword ptr [eax + 0x18], edx
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [eax + 0x18]
        or ecx, ebp
        mov dword ptr [eax + 0x18], ecx
        mov edx, dword ptr [edi]
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x6c]
        add esp, 0x20
        test eax, eax
        jge L_4b6101
        mov eax, dword ptr [esi + 0x8c]
        cmp eax, 0x2
        jnz L_4b60df
        push 0x56ea00
        jmp L_4b60e9
    L_4b60df:
        cmp eax, 0x1
        jnz L_4b60f7
        push 0x56ea18
    L_4b60e9:
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
    L_4b60f7:
        mov dword ptr [esi + 0x6c], ebx
        mov dword ptr [esi + 0x70], 0x40a00000
    L_4b6101:
        inc ebx
        add edi, 0x4
        cmp ebx, 0x3
        jc L_4b6061
        jmp L_4b64c9
    L_4b6113:
        mov ecx, dword ptr [esi + 0x50]
        mov eax, 0x2
        cmp ecx, eax
        jz L_4b64c9
        mov dword ptr [esi + 0xc8], eax
        mov dword ptr [esi + 0xc4], 0x0
        jmp L_4b64c9
    L_4b6138:
        mov ecx, dword ptr [esi + 0x34]
        push 0x0
        push 0x0
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x48], eax
        jmp L_4b64c9
    L_4b6150:
        cmp eax, 0x93a
        ja L_4b62a0
        jz L_4b6231
        add eax, 0xfffff6d5
        cmp eax, 0xe
        ja L_4b64c9
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4b6540]
        cmp edx, 0
        je L_4b6199
        cmp edx, 1
        je L_4b61ca
        cmp edx, 2
        je L_4b617e
        cmp edx, 3
        je L_4b6222
        cmp edx, 4
        je L_4b64c9
        int 3  // Sprungtabelle 0x4b652c (5 Einträge), edx vorher geprüft
    L_4b617e:
        mov eax, dword ptr [esi + 0xe8]
        mov dword ptr [esi + 0x50], 0x3
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x4
        jmp L_4b64c9
    L_4b6199:
        mov eax, dword ptr [esi + 0x44]
        test eax, eax
        jz L_4b64c9
        mov eax, dword ptr [esp + 0x70]
        test eax, eax
        jz L_4b61bb
        mov dword ptr [esi + 0xc8], 0x1
        jmp L_4b64c9
    L_4b61bb:
        mov dword ptr [esi + 0xc8], 0x2
        jmp L_4b64c9
    L_4b61ca:
        mov esi, dword ptr [esi + 0x3c]
        xor edx, edx
        cmp esi, edx
        jz L_4b64c9
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x20]
        rep stosd
        mov ecx, dword ptr [esp + 0x70]
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x20], ecx
        mov ecx, dword ptr [esp + 0x70]
        push ecx
        push eax
        push edx
        push ebx
        push 0xf4
        mov dword ptr [esp + 0x38], esi
        mov dword ptr [esp + 0x40], edx
        mov dword ptr [esp + 0x3c], edx
        mov dword ptr [esp + 0x44], 0x11
        mov dword ptr [esp + 0x50], ebp
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4b64c9
    L_4b6222:
        push esi
        push ebx
        call dword ptr [mission_transports_launch_4b6a60]
        add esp, 0x8
        jmp L_4b64c9
    L_4b6231:
        push 0x0
        mov dword ptr [esi + 0xe0], 0x0
        call dword ptr [owner_set_mode_f70_4ade10]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x2
        push 0x0
        push 0x0
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x44]
        push 0x0
        push edx
        call dword ptr [field30_exchangef_51cbf0]
        add esp, 0x18
        fstp st
        push 0x56ea30
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0xec]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov ecx, dword ptr [esi + 0xf0]
        push ecx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x10
        jmp L_4b64c9
    L_4b62a0:
        cmp eax, 0x93d
        ja L_4b6461
        jz L_4b63f4
        sub eax, 0x93b
        jz L_4b63b8
        dec eax
        jnz L_4b64c9
        mov edx, dword ptr [esi + 0xb0]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
        mov edi, 0x56e9d4
        xor ebp, ebp
        mov ebx, 0xfffffff8
    L_4b62de:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esi + 0x30]
        push eax
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        add edi, 0x4
        add esp, 0x8
        and edx, ebx
        cmp edi, 0x56e9e0
        mov dword ptr [eax + 0x90], ebp
        mov dword ptr [eax + 0x40], edx
        jl L_4b62de
        lea ebx, dword ptr [esi + 0x80]
        mov dword ptr [esp + 0x10], 0x3
    L_4b6314:
        mov edx, dword ptr [ebx]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jz L_4b637a
        mov eax, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebp
        jz L_4b6343
        or dword ptr [eax + 0xc], 0x40
    L_4b6343:
        mov ecx, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x1c15
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0x18]
        add esp, 0x10
        and edx, 0xffbfffff
        push ebp
        push edi
        push 0x114
        mov dword ptr [edi + 0x18], edx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4b637a:
        mov eax, dword ptr [esp + 0x10]
        add ebx, 0x4
        dec eax
        mov dword ptr [esp + 0x10], eax
        jnz L_4b6314
        mov eax, dword ptr [esi + 0xcc]
        cmp eax, ebp
        jl L_4b63a5
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0xcc], 0xffffffff
    L_4b63a5:
        mov eax, dword ptr [esi + 0xe4]
        or al, 0x40
        mov dword ptr [esi + 0xe4], eax
        jmp L_4b64c9
    L_4b63b8:
        mov edx, dword ptr [esi + 0xec]
        push edx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        mov eax, dword ptr [esi + 0xf0]
        push eax
        call dword ptr [missioncont_unlock_rzone_4f3180]
        mov ecx, dword ptr [esi + 0xec]
        push 0x5
        push ecx
        call dword ptr [foreach_others_79c0_4b6c90]
        mov edx, dword ptr [esi + 0xf0]
        push 0x5
        push edx
        call dword ptr [foreach_others_79c0_4b6c90]
        add esp, 0x18
        jmp L_4b64c9
    L_4b63f4:
        cmp dword ptr [esi + 0x50], 0x2
        jnz L_4b64c9
        push 0x1
        push 0x3
        push 0x29e
        mov dword ptr [esi + 0x50], 0x3
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi + 0xe8]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov ecx, dword ptr [esi + 0xec]
        push ecx
        call dword ptr [table_entry_deactivate_4f2da0]
        mov edx, dword ptr [esi + 0xf0]
        push edx
        call dword ptr [table_entry_deactivate_4f2da0]
        mov eax, dword ptr [esi + 0xec]
        push 0x1
        push eax
        call dword ptr [foreach_others_79c0_4b6c90]
        mov ecx, dword ptr [esi + 0xf0]
        push 0x1
        push ecx
        call dword ptr [foreach_others_79c0_4b6c90]
        add esp, 0x24
        jmp L_4b64c9
    L_4b6461:
        cmp eax, 0xc13
        jnz L_4b64c9
        cmp ebp, dword ptr [esi + 0x2c]
        jz L_4b64c9
        cmp ebp, dword ptr [esi + 0x28]
        jnz L_4b649b
        mov edx, dword ptr [esi + 0x50]
        push 0x1
        push edx
        push 0x29e
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        xor eax, eax
        mov dword ptr [esi + 0xd0], eax
        mov dword ptr [esi + 0x3c], eax
        jmp L_4b64c9
    L_4b649b:
        cmp ebp, dword ptr [esi + 0x38]
        jz L_4b64c9
        cmp ebp, dword ptr [esi + 0x34]
        jnz L_4b64bd
        mov eax, dword ptr [esi + 0xe8]
        push eax
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x4
        mov dword ptr [esi + 0x50], 0x4
        jmp L_4b64c9
    L_4b64bd:
        cmp ebp, dword ptr [esi + 0x30]
        jnz L_4b64c9
        mov dword ptr [esi + 0x44], 0x0
    L_4b64c9:
        mov edx, dword ptr [esp + 0x6c]
        mov eax, dword ptr [esp + 0x70]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x80]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x74]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x74]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x4b5460, fn_4b5460, "83 ec 50 53 8b 5c 24 58");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_12_4b6cc0).
// Ruft u. a. bt_log, sample_stop_4f4c70, send_11a_49ad60, global_5b7ec4_get; Texte "C1M5:_Mission_Destroyed",
// "C1M5:_Mission_Created_-_Obje"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4b6d20
__declspec(naked) int __cdecl fn_4b6d20() {
    __asm {
        sub esp, 0x2c
        push ebx
        mov ebx, dword ptr [esp + 0x34]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x48]
        cmp eax, 0x91c
        ja L_4b7af7
        jz L_4b7ae2
        cmp eax, 0x914
        ja L_4b7973
        jz L_4b7966
        cmp eax, 0x8
        ja L_4b7603
        jz L_4b7218
        dec eax
        jz L_4b6e76
        dec eax
        jnz L_4b7d20
        push 0x56f114
        call dword ptr [bt_log]
        add esp, 0x4
        mov edi, 0x5
        xor ebp, ebp
    L_4b6d88:
        mov eax, dword ptr [esi + 0xfc]
        cmp eax, ebp
        jl L_4b6d9b
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4b6d9b:
        dec edi
        jnz L_4b6d88
        lea edi, dword ptr [esi + 0x98]
        mov ebx, 0x3
    L_4b6da9:
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_4b6dcd
        push ebp
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4b6dcd:
        add edi, 0x4
        dec ebx
        jnz L_4b6da9
        lea edi, dword ptr [esi + 0xbc]
        mov ebx, 0x2
    L_4b6dde:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_4b6e02
        push ebp
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4b6e02:
        add edi, 0x4
        dec ebx
        jnz L_4b6dde
        mov eax, dword ptr [esi + 0xcc]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_4b6e30
        push ebp
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4b6e30:
        push 0x200
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x20]
        mov ebx, 0x8
    L_4b6e45:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4b6e56
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4b6e56:
        add edi, 0x4
        dec ebx
        jnz L_4b6e45
        mov eax, dword ptr [esi]
        cmp eax, ebp
        jz L_4b7d20
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], ebp
        jmp L_4b7d20
    L_4b6e76:
        push 0x56f090
        call dword ptr [bt_log]
        push 0x56f04c
        call dword ptr [bt_log]
        xor ebp, ebp
        push 0x1
        mov ecx, 0x4b
        xor eax, eax
        mov edi, esi
        push ebp
        push 0x1
        push ebx
        rep stosd
        call dword ptr [timer_add_537610]
        mov dword ptr [esi], eax
        call dword ptr [send_11b_49adc0]
        mov dword ptr [esi + 0x84], eax
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x200
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        push esi
        call dword ptr [dispatch_113_create_6_objects_4b7dc0]
        push 0x56f024
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56f004
        mov dword ptr [esi + 0x20], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56efec
        mov dword ptr [esi + 0x24], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56efd4
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56efbc
        mov dword ptr [esi + 0x30], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56efa0
        mov dword ptr [esi + 0x34], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56ef84
        mov dword ptr [esi + 0x38], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x40
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x3c], eax
        mov dword ptr [esi + 0x88], 0x1
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov edx, dword ptr [esi + 0xd0]
        push ebp
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [esi + 0x20]
        push eax
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x40], eax
        mov edx, dword ptr [esi + 0x24]
        push ebp
        push ebp
        push edx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x44], eax
        lea edi, dword ptr [esi + 0x60]
        mov ecx, 0x8
        xor eax, eax
        rep stosd
        mov dword ptr [esi + 0x94], ebp
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x10], ebp
        mov dword ptr [esi + 0x14], ebp
        mov dword ptr [esi + 0x18], ebp
        push esi
        mov dword ptr [esi + 0x1c], ebp
        call dword ptr [computer_state2_send_35b_4b8030]
        mov ecx, dword ptr [esi + 0xfc]
        add esp, 0x2c
        mov eax, 0x5
        or ebx, 0xffffffff
    L_4b7005:
        dec eax
        mov ecx, ebx
        jnz L_4b7005
        push 0x56edb0
        push 0x95
        mov dword ptr [esi + 0xfc], ecx
        mov dword ptr [esi + 0xe0], ebp
        mov dword ptr [esi + 0xe4], 0x1
        call dword ptr [sound_play_plain_volume_4f4c10]
        lea edi, dword ptr [esi + 0x100]
        mov dword ptr [esi + 0xe8], eax
        mov eax, edi
        push 0x5690b8
        mov dword ptr [eax], ebx
        mov dword ptr [eax + 0x4], ebx
        mov dword ptr [eax + 0x8], ebx
        mov dword ptr [eax + 0xc], ebx
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        push 0x1
        push 0x56ed98
        push ebp
        push ebp
        push ebp
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffffff00
        push 0x400
        push 0xf
        push ebp
        push 0x56ed98
        mov dword ptr [edi], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x110], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ddb8
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x44
        mov edi, eax
        push ebp
        push 0x56ed88
        push ebp
        push ebp
        push 0x2
        call dword ptr [world_icon_add_4948e0]
        push ebp
        push 0xffffff00
        push 0x400
        push 0xf
        add edi, 0x10
        push ebp
        push edi
        mov dword ptr [esi + 0x104], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x114], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd68
        push eax
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebp
        push edi
        push ebp
        push ebp
        push 0x2
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x48
        mov dword ptr [esi + 0x108], eax
        push ebp
        push 0xffffff00
        push 0x400
        push 0x11
        push ebp
        push edi
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x118], eax
        mov edx, dword ptr [edi]
        lea ecx, dword ptr [esi + 0xd4]
        mov dword ptr [esi + 0xd4], edx
        mov eax, dword ptr [edi + 0x4]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr [edi + 0x8]
        push ebp
        push 0xffffff00
        push 0x400
        push 0x11
        push ebp
        push 0x56ed78
        mov dword ptr [ecx + 0x8], edx
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x11c], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ef7c
        push eax
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr ds:[0x5d20fc]
        lea ecx, dword ptr [esp + 0x48]
        push ecx
        push 0x4b8230
        push eax
        push edx
        mov dword ptr [esp + 0x58], ebp
        call dword ptr [list_foreach_others_48d950]
        mov eax, dword ptr [esp + 0x58]
        add esp, 0x48
        mov dword ptr [esi + 0x120], eax
        push ebp
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ef74
        push eax
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr ds:[0x5d20fc]
        lea ecx, dword ptr [esp + 0x24]
        push ecx
        push 0x4b8230
        push eax
        push edx
        mov dword ptr [esp + 0x34], ebp
        call dword ptr [list_foreach_others_48d950]
        mov eax, dword ptr [esp + 0x34]
        push ebp
        push ebp
        push eax
        mov dword ptr [esi + 0x124], eax
        call dword ptr [table_add_entry_4f2a80]
        mov eax, dword ptr [esi + 0x124]
        push eax
        call dword ptr [table_set_flag80_4f33e0]
        push 0x1
        mov dword ptr [esi + 0xfc], ebp
        mov dword ptr [esi + 0x8c], ebp
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        add esp, 0x38
        push 0x1
        push 0x2a7
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push ebp
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebp
        call dword ptr [owner_flag28_bit7_4adea0]
        add esp, 0x10
        call dword ptr [frame_stats_warmup]
        jmp L_4b7d20
    L_4b7218:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc]
        fstp dword ptr [esi + 0xc]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x8]
        mov eax, dword ptr [esi + 0xe4]
        mov ebx, 0x5
        xor ebp, ebp
        cmp eax, ebx
        fstp dword ptr [esi + 0x8]
        jge L_4b72a6
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0xe0]
        fst dword ptr [esi + 0xe0]
        fcomp dword ptr ds:[0x55c850]
        fnstsw ax
        test ah, 0x41
        jnz L_4b72a6
        mov eax, dword ptr [esi + 0xe4]
        mov dword ptr [esi + 0xe0], ebp
        lea ecx, dword ptr [eax + eax*2]
        lea edx, dword ptr [ecx*4 + 0x56edb0]
        push edx
        push 0x95
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov ecx, dword ptr [esi + 0xe4]
        add esp, 0x8
        mov dword ptr [esi + ecx*4 + 0xe8], eax
        mov eax, dword ptr [esi + 0xe4]
        inc eax
        mov dword ptr [esi + 0xe4], eax
    L_4b72a6:
        mov ecx, dword ptr [esi + 0x94]
        test cl, 0x8
        jz L_4b72d5
        test cl, 0x10
        jnz L_4b72d5
        fld dword ptr [esi + 0x8]
        fcomp dword ptr ds:[0x55c4e4]
        fnstsw ax
        test ah, 0x41
        jnz L_4b72d5
        or ecx, 0x10
        mov dword ptr [esi + 0x8c], ebp
        mov dword ptr [esi + 0x94], ecx
    L_4b72d5:
        mov eax, dword ptr [esi + 0x90]
        mov edi, 0x1
        add eax, -0x3
        cmp eax, 0x4
        ja L_4b74f4
        cmp eax, 0
        je L_4b72f3
        cmp eax, 1
        je L_4b7459
        cmp eax, 2
        je L_4b73fe
        cmp eax, 3
        je L_4b74f4
        cmp eax, 4
        je L_4b7480
        int 3  // Sprungtabelle 0x4b7d54 (5 Einträge), eax vorher geprüft
    L_4b72f3:
        push ebp
        push 0x10140cc
        push 0x400000
        lea edx, dword ptr [esi + 0xd4]
        push 0x41200000
        push edx
        call dword ptr [grid_visit_collect_4f1610]
        add esp, 0x14
        test eax, eax
        jnz L_4b74f4
        cmp dword ptr [esi + 0x6c], ebp
        jz L_4b74f4
        cmp dword ptr [esi + 0x74], ebp
        jnz L_4b74f4
        cmp dword ptr [esi + 0x88], ebp
        jnz L_4b74f4
        mov eax, dword ptr [esi + 0x108]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x118]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        push 0x56ef48
        mov dword ptr [esi + 0x88], edi
        call dword ptr [bt_log]
        add esp, 0xc
        push 0x56ee20
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr [esi + 0x34]
        lea edx, dword ptr [esi + 0xbc]
        lea eax, dword ptr [esi + 0x98]
        push edx
        push eax
        push ecx
        mov dword ptr [esi + 0x74], edi
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x10], 0x6
        push esi
        mov dword ptr [esi + 0x54], eax
        mov dword ptr [esi + 0xfc], edi
        call dword ptr [computer_state2_send_342_4b8180]
        mov edx, dword ptr [esi + 0x11c]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x11c]
        push edi
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x24
        mov dword ptr [esi + 0x90], 0x4
        call dword ptr [dispatch_113_computer_4b80b0]
        call dword ptr [dispatch_113_computer_4b80b0]
        call dword ptr [dispatch_113_computer_4b80b0]
        mov ecx, dword ptr [esi + 0x90]
        push edi
        push ecx
        push 0x2a6
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4b74f4
    L_4b73fe:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4b74f4
        push 0x56ee48
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        mov dword ptr [esi + 0x90], 0x6
        push edi
        push 0x6
        push 0x2a6
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov edx, dword ptr [esi + 0x120]
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0xc
        jmp L_4b74f4
    L_4b7459:
        test byte ptr [esi + 0x94], 0x1
        jz L_4b74f4
        mov eax, dword ptr [esi + 0x11c]
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
        mov dword ptr [esi + 0x90], ebx
        mov dword ptr [esi + 0x4], ebp
        jmp L_4b74f4
    L_4b7480:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b74f4
        cmp dword ptr [esi + 0x7c], ebp
        jnz L_4b74f4
        cmp dword ptr [esi + 0x88], ebp
        jnz L_4b74f4
        call dword ptr [send_11b_49adc0]
        cmp eax, ebp
        jz L_4b74f4
        mov ecx, dword ptr [eax + 0x8]
        push 0x10000000
        push 0x1004000
        push ecx
        call dword ptr [unit_count_flag_filter_497ba0]
        add esp, 0xc
        test eax, eax
        ja L_4b74f4
        cmp dword ptr [esi + 0x7c], ebp
        jnz L_4b74f4
        push 0x56ef20
        mov dword ptr [esi + 0x88], edi
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x3c]
        push ebp
        push ebp
        push edx
        mov dword ptr [esi + 0x7c], edi
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x10
        mov dword ptr [esi + 0x5c], eax
        call dword ptr [sound_stream_close_then_play_8_4f2350]
        mov dword ptr [esi + 0x10], 0xc
        mov dword ptr [esi + 0x4], ebp
        mov dword ptr [esi + 0x1c], edi
    L_4b74f4:
        mov eax, dword ptr [esi + 0x10]
        dec eax
        cmp eax, 0xb
        ja L_4b7d20
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4b7d80]
        cmp ecx, 0
        je L_4b7510
        cmp ecx, 1
        je L_4b7530
        cmp ecx, 2
        je L_4b759b
        cmp ecx, 3
        je L_4b75b1
        cmp ecx, 4
        je L_4b75ea
        cmp ecx, 5
        je L_4b7d20
        int 3  // Sprungtabelle 0x4b7d68 (6 Einträge), ecx vorher geprüft
    L_4b7510:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_4b7d20
        mov dword ptr [esi + 0x10], 0x2
        jmp L_4b7d20
    L_4b7530:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c550]
        fnstsw ax
        test ah, 0x41
        jnz L_4b7d20
        mov eax, dword ptr [esi + 0x94]
        test al, 0x4
        jnz L_4b7565
        mov edx, dword ptr [esi + 0x124]
        or al, 0x4
        push edx
        mov dword ptr [esi + 0x94], eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x4
    L_4b7565:
        mov eax, dword ptr [esi + 0x124]
        push eax
        call dword ptr [table_value_not_positive_4f2cc0]
        add esp, 0x4
        test eax, eax
        jz L_4b7d20
        mov ecx, dword ptr [esi + 0x54]
        push 0x3f800000
        push ecx
        call dword ptr [field30_exchangef_51cbf0]
        fstp st
        add esp, 0x8
        mov dword ptr [esi + 0x10], 0x7
        jmp L_4b7d20
    L_4b759b:
        mov edx, dword ptr [esp + 0x40]
        push ebp
        push ebp
        push 0x2
        push edx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4b7d20
    L_4b75b1:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4b7d20
        push ebp
        push 0x2
    L_4b75c8:
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x4], ebp
        add esp, 0x10
        mov dword ptr [esi + 0x10], 0x2
        jmp L_4b7d20
    L_4b75ea:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4b7d20
        push ebx
        push 0x1
        jmp L_4b75c8
    L_4b7603:
        cmp eax, 0x913
        jnz L_4b7d20
        mov eax, dword ptr [esp + 0x50]
        xor ebp, ebp
        cmp eax, ebp
        jz L_4b7d20
        mov ebx, eax
        test dword ptr [ebx + 0x18], 0x10000
        jz L_4b7966
        mov eax, dword ptr [esp + 0x4c]
        push 0x5690b8
        lea edi, dword ptr [eax + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b778c
        cmp dword ptr [esi + 0x68], ebp
        jnz L_4b7966
        cmp dword ptr [esi + 0x88], ebp
        jnz L_4b7966
        mov ecx, dword ptr [esi + 0x100]
        mov edi, 0x1
        push ecx
        mov dword ptr [esi + 0x68], edi
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x110]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov eax, dword ptr [esi + 0x104]
        push eax
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov ecx, dword ptr [esi + 0x114]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [esi + 0x114]
        push edi
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        push 0x56eefc
        call dword ptr [bt_log]
        add esp, 0x1c
        push 0x56edf0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push ebp
        push ebp
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x90], edi
        push edi
        push edi
        push 0x2a6
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        push ebp
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea edi, dword ptr [eax + 0xc]
        push edi
        call dword ptr [list_first]
        mov esi, eax
        add esp, 0x14
        cmp esi, ebp
        jz L_4b7966
        mov ebx, 0x22
    L_4b7726:
        cmp dword ptr [esi + 0x1c], ebx
        jnz L_4b776f
        mov eax, dword ptr [esi + 0xcc]
        push ebp
        push ebp
        push 0x34e
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x3
        jnz L_4b776f
        mov ecx, dword ptr [esi + 0xcc]
        push ebp
        push ebp
        push 0x344
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0xcc]
        push ebp
        push ebp
        push 0x342
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4b776f:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        cmp esi, ebp
        jnz L_4b7726
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4b778c:
        push 0x56ddb8
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b7866
        cmp dword ptr [esi + 0x6c], ebp
        jnz L_4b7966
        cmp dword ptr [esi + 0x88], ebp
        jnz L_4b7966
        mov eax, dword ptr [esi + 0x68]
        mov edi, 0x1
        cmp eax, ebp
        jnz L_4b77e1
        mov eax, dword ptr [esi + 0x100]
        mov dword ptr [esi + 0x68], edi
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x110]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x8
    L_4b77e1:
        mov edx, dword ptr [esi + 0x104]
        mov dword ptr [esi + 0x88], edi
        push edx
        mov dword ptr [esi + 0x6c], edi
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr [esi + 0x114]
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        mov ecx, dword ptr [esi + 0x108]
        push ecx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov edx, dword ptr [esi + 0x118]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x118]
        push edi
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        push 0x56eecc
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0xcc]
        mov eax, dword ptr [esi + 0x2c]
        lea edx, dword ptr [esi + 0x98]
        push ecx
        push edx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x28
        mov dword ptr [esi + 0x4c], eax
        mov dword ptr [esi + 0x80], edi
        mov dword ptr [esi + 0x90], 0x2
        push edi
        push 0x2
        jmp L_4b7950
    L_4b7866:
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b790f
        cmp dword ptr [ebx + 0x1c], 0x74
        jz L_4b7966
        cmp dword ptr [esi + 0x6c], ebp
        jz L_4b7966
        cmp dword ptr [esi + 0x70], ebp
        jnz L_4b7966
        cmp dword ptr [esi + 0x74], ebp
        jnz L_4b7966
        cmp dword ptr [esi + 0x88], ebp
        jnz L_4b7966
        mov edi, 0x1
        push 0x56eea4
        mov dword ptr [esi + 0x88], edi
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x30]
        push ebp
        push ebp
        push ecx
        mov dword ptr [esi + 0x80], edi
        mov dword ptr [esi + 0x70], edi
        call dword ptr [table_instance_new_1f_51ba50]
        push 0x40000000
        push eax
        mov dword ptr [esi + 0x50], eax
        call dword ptr [field30_exchangef_51cbf0]
        mov edx, dword ptr [esi + 0x30]
        push 0x56ee9c
        push edx
        fstp st
        call dword ptr [table_entry_by_name_51bb70]
        add eax, 0x44
        push eax
        push 0x94
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x28
        mov eax, edi
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4b790f:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b7966
        cmp dword ptr [ebx + 0x1c], 0x74
        jz L_4b7966
        cmp dword ptr [esi + 0x90], 0x2
        jnz L_4b7966
        cmp dword ptr [esi + 0x80], ebp
        jnz L_4b7966
        push 0x1
        mov dword ptr [esi + 0x8c], 0x1
        mov dword ptr [esi + 0x90], 0x3
        push 0x3
    L_4b7950:
        push 0x2a6
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4b7966:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4b7973:
        sub eax, 0x915
        jz L_4b7aca
        dec eax
        jz L_4b7ab8
        sub eax, 0x4
        jnz L_4b7d20
        mov edx, dword ptr [esp + 0x4c]
        xor ebp, ebp
        mov dword ptr [esi + 0x128], edx
        xor eax, eax
        lea ecx, dword ptr [esi + 0x98]
    L_4b79a2:
        cmp edx, dword ptr [ecx]
        jz L_4b79b1
        inc eax
        add ecx, 0x4
        cmp eax, 0x3
        jl L_4b79a2
        jmp L_4b79d7
    L_4b79b1:
        mov eax, dword ptr [eax*4 + 0x56eda4]
        mov ecx, dword ptr [esi + 0x2c]
        push eax
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [eax + 0x40]
        add esp, 0x8
        and edx, 0xfffffffc
        mov dword ptr [eax + 0x90], ebp
        or edx, 0x4
        mov dword ptr [eax + 0x40], edx
    L_4b79d7:
        test byte ptr [esi + 0x94], 0x1
        jnz L_4b7d20
        xor ebx, ebx
        mov dword ptr [esp + 0x10], 0x1f4
    L_4b79ee:
        cmp ebx, ebp
        jnz L_4b7d20
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov ecx, dword ptr [esp + 0x10]
        mov edi, dword ptr [eax + ecx*1]
        cmp edi, ebp
        jz L_4b7a65
        mov edx, dword ptr [edi + 0x40]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        jz L_4b7a65
        mov ecx, dword ptr [esp + 0x4c]
        mov edx, dword ptr [eax + 0x10]
        cmp ecx, edx
        jz L_4b7a65
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4b7a65
        xor edx, edx
        lea ecx, dword ptr [edi + 0x88]
    L_4b7a43:
        cmp ebx, ebp
        jnz L_4b7a65
        mov eax, dword ptr [ecx]
        cmp eax, 0xba
        jl L_4b7a5c
        cmp eax, 0xbb
        jg L_4b7a5c
        mov ebx, 0x1
    L_4b7a5c:
        inc edx
        add ecx, 0x4
        cmp edx, 0x1
        jle L_4b7a43
    L_4b7a65:
        mov eax, dword ptr [esp + 0x10]
        add eax, 0x4
        cmp eax, 0x20c
        mov dword ptr [esp + 0x10], eax
        jl L_4b79ee
        cmp ebx, ebp
        jnz L_4b7d20
        mov ebx, dword ptr [esi + 0x94]
        push 0x2b0
        or ebx, 0x2
        mov dword ptr [esi + 0x94], ebx
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        mov dword ptr [esi + 0x4], 0x41200000
        add esp, 0x8
        mov dword ptr [esi + 0x10], 0xb
        jmp L_4b7d20
    L_4b7ab8:
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4b7d20
    L_4b7aca:
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        mov dword ptr [esi + 0x10], 0x1
        mov dword ptr [esi + 0x4], 0x0
        jmp L_4b7d20
    L_4b7ae2:
        cmp dword ptr [esp + 0x50], 0x13
        jnz L_4b7d20
        call dword ptr [dispatch_113_computer_4b80b0]
        jmp L_4b7d20
    L_4b7af7:
        cmp eax, 0x939
        ja L_4b7c25
        jz L_4b7c19
        add eax, 0xfffff6e1
        cmp eax, 0x16
        ja L_4b7d20
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4b7da0]
        cmp ecx, 0
        je L_4b7ba3
        cmp ecx, 1
        je L_4b7bd8
        cmp ecx, 2
        je L_4b7b43
        cmp ecx, 3
        je L_4b7b25
        cmp ecx, 4
        je L_4b7d20
        int 3  // Sprungtabelle 0x4b7d8c (5 Einträge), ecx vorher geprüft
    L_4b7b25:
        mov edx, dword ptr [esi + 0x120]
        mov dword ptr [esi + 0x90], 0x6
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x4
        jmp L_4b7d20
    L_4b7b43:
        mov esi, dword ptr [esi + 0x44]
        xor ebp, ebp
        cmp esi, ebp
        jz L_4b7d20
        mov edx, dword ptr [esp + 0x4c]
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x14]
        rep stosd
        mov eax, dword ptr [esp + 0x4c]
        mov ecx, dword ptr [esp + 0x50]
        mov dword ptr [esp + 0x14], eax
        lea eax, dword ptr [esp + 0x14]
        push edx
        push eax
        mov eax, dword ptr [esp + 0x48]
        push ebp
        push eax
        push 0xf4
        mov dword ptr [esp + 0x2c], esi
        mov dword ptr [esp + 0x34], ebp
        mov dword ptr [esp + 0x30], ebp
        mov dword ptr [esp + 0x38], 0x11
        mov dword ptr [esp + 0x44], ecx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4b7d20
    L_4b7ba3:
        cmp dword ptr [esp + 0x50], 0x13
        jnz L_4b7d20
        xor ebp, ebp
        push ebp
        push ebp
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x94]
        add esp, 0x10
        or al, 0x1
        mov dword ptr [esi + 0x94], eax
        jmp L_4b7d20
    L_4b7bd8:
        push 0x56ee78
        call dword ptr [bt_log]
        mov edi, 0x1
        xor ebp, ebp
        mov dword ptr [esi + 0x88], edi
        mov ecx, dword ptr [esi + 0x38]
        push ebp
        push ebp
        push ecx
        mov dword ptr [esi + 0x90], 0x7
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x10
        mov dword ptr [esi + 0x58], eax
        mov dword ptr [esi + 0x78], edi
        mov dword ptr [esi + 0x10], 0xa
        jmp L_4b7d20
    L_4b7c19:
        push esi
        push ebx
        call dword ptr [state2_clear_flags_4b8200]
        jmp L_4b7d1d
    L_4b7c25:
        sub eax, 0x93a
        jz L_4b7d0d
        dec eax
        jz L_4b7cee
        sub eax, 0x2d8
        jnz L_4b7d20
        mov eax, dword ptr [esp + 0x4c]
        xor ebp, ebp
        mov dword ptr [esi + 0x88], ebp
        mov ecx, dword ptr [esi + 0x44]
        cmp eax, ecx
        jnz L_4b7c7c
        mov edx, dword ptr [esi + 0x90]
        push 0x1
        push edx
        push 0x2a6
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0x44], ebp
        jmp L_4b7d20
    L_4b7c7c:
        cmp eax, dword ptr [esi + 0x58]
        jnz L_4b7c9f
        mov eax, dword ptr [esi + 0x120]
        push eax
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x4
        mov dword ptr [esi + 0x90], 0x7
        jmp L_4b7d20
    L_4b7c9f:
        cmp eax, dword ptr [esi + 0x4c]
        jnz L_4b7cbd
        mov eax, dword ptr [esi + 0x94]
        mov dword ptr [esi + 0x8], ebp
        or al, 0x8
        mov dword ptr [esi + 0x80], ebp
        mov dword ptr [esi + 0x94], eax
        jmp L_4b7d20
    L_4b7cbd:
        cmp eax, dword ptr [esi + 0x54]
        jnz L_4b7ce1
        mov ecx, dword ptr [esi + 0x124]
        push ecx
        call dword ptr [table_entry_deactivate_4f2da0]
        mov edx, dword ptr [esi + 0x124]
        push 0x1
        push edx
        call dword ptr [foreach_others_79c0_4b8260]
        add esp, 0xc
        jmp L_4b7d20
    L_4b7ce1:
        cmp dword ptr [esi + 0x30], ebp
        jz L_4b7d20
        mov dword ptr [esi + 0x80], ebp
        jmp L_4b7d20
    L_4b7cee:
        mov eax, dword ptr [esi + 0x124]
        push eax
        call dword ptr [missioncont_unlock_rzone_4f3180]
        mov ecx, dword ptr [esi + 0x124]
        push 0x5
        push ecx
        call dword ptr [foreach_others_79c0_4b8260]
        add esp, 0xc
        jmp L_4b7d20
    L_4b7d0d:
        push 0x56ee08
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
    L_4b7d1d:
        add esp, 0x8
    L_4b7d20:
        mov eax, dword ptr [esp + 0x48]
        mov ecx, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x5c]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x50]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x50]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    }
}
RE_HOOK(0x4b6d20, fn_4b6d20, "83 ec 2c 53 8b 5c 24 34");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_20_4b8290).
// Ruft u. a. bt_log, sample_stop_4f4c70, sample_free_by_mask_4f4590, sound_stream_close_all_4f5230; Texte
// "C2M6:_Destroy", "C2M6:_Create"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4b82f0
__declspec(naked) int __cdecl fn_4b82f0() {
    __asm {
        sub esp, 0x44
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x58]
        mov ebp, dword ptr [esp + 0x64]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x60]
        cmp eax, 0x928
        ja L_4b8c90
        cmp eax, 0x928
        jz L_4b8c26
        cmp eax, 0x918
        ja L_4b8a68
        jz L_4b8a55
        cmp eax, 0x8
        ja L_4b893e
        jz L_4b8839
        dec eax
        jz L_4b84ae
        dec eax
        jnz L_4b91f5
        push 0x56fe10
        call dword ptr [bt_log]
        add esp, 0x4
        lea edi, dword ptr [esi + 0xcc]
        mov ebx, 0x7
    L_4b8365:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4b8375
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4b8375:
        add edi, 0x4
        dec ebx
        jnz L_4b8365
        push 0x20000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea edi, dword ptr [esi + 0xc]
        mov ebp, 0xb
        xor ebx, ebx
    L_4b8397:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4b83a8
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4b83a8:
        add edi, 0x4
        dec ebp
        jnz L_4b8397
        lea edi, dword ptr [esi + 0xb4]
        mov ebp, 0x3
    L_4b83b9:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4b83c9
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4b83c9:
        add edi, 0x4
        dec ebp
        jnz L_4b83b9
        lea edi, dword ptr [esi + 0xc0]
        mov ebp, 0x2
    L_4b83da:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4b83ea
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4b83ea:
        add edi, 0x4
        dec ebp
        jnz L_4b83da
        push esi
        call dword ptr [field110_clear_4b9f30]
        mov eax, dword ptr [esi + 0x120]
        add esp, 0x4
        cmp eax, ebx
        jz L_4b8416
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x120], ebx
    L_4b8416:
        mov eax, dword ptr [esi + 0x124]
        cmp eax, ebx
        jz L_4b842f
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x124], ebx
    L_4b842f:
        test byte ptr [esi + 0x8], 0x1
        jnz L_4b844e
        mov eax, dword ptr [esi + 0xf4]
        cmp eax, ebx
        jz L_4b844e
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0xf4], ebx
    L_4b844e:
        test byte ptr [esi + 0x8], 0x2
        jnz L_4b846d
        mov eax, dword ptr [esi + 0xf8]
        cmp eax, ebx
        jz L_4b846d
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0xf8], ebx
    L_4b846d:
        test byte ptr [esi + 0x8], 0x4
        jnz L_4b848c
        mov eax, dword ptr [esi + 0xfc]
        cmp eax, ebx
        jz L_4b848c
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0xfc], ebx
    L_4b848c:
        mov eax, dword ptr [esi + 0x88]
        cmp eax, ebx
        jz L_4b91f5
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x88], ebx
        jmp L_4b91f5
    L_4b84ae:
        push 0x56fe00
        call dword ptr [bt_log]
        mov ecx, 0x52
        xor eax, eax
        mov edi, esi
        xor ebx, ebx
        rep stosd
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x8], ebx
        mov dword ptr [esi + 0x64], ebx
        mov dword ptr [esi + 0x68], ebx
        mov dword ptr [esi + 0x6c], ebx
        mov dword ptr [esi + 0x70], ebx
        mov dword ptr [esi + 0x74], ebx
        mov dword ptr [esi + 0x78], ebx
        mov dword ptr [esi + 0x7c], ebx
        mov dword ptr [esi + 0x80], ebx
        push esi
        mov dword ptr [esi + 0x84], ebx
        call dword ptr [c2m6_set_retrieval_zone_4b9ec0]
        mov dword ptr [esi + 0x88], ebx
        mov dword ptr [esi + 0x8c], ebx
        mov dword ptr [esi + 0x90], ebx
        mov dword ptr [esi + 0x94], ebx
        mov dword ptr [esi + 0x98], ebx
        mov dword ptr [esi + 0x9c], ebx
        mov dword ptr [esi + 0xa0], ebx
        mov dword ptr [esi + 0xa4], ebx
        mov dword ptr [esi + 0xa8], ebx
        mov ebp, dword ptr [esp + 0x60]
        mov dword ptr [esi + 0xac], ebx
        lea edi, dword ptr [esi + 0xcc]
        mov ecx, 0x7
        or eax, 0xffffffff
        mov dword ptr [esi + 0xb0], ebx
        mov dword ptr [esi + 0xc8], ebx
        rep stosd
        xor ecx, ecx
        xor eax, eax
        push ecx
        push eax
        push ebx
        push ebp
        push 0x7a
        mov dword ptr [esi + 0xe8], ebx
        mov dword ptr [esi + 0xec], ebx
        mov dword ptr [esi + 0xf0], ebx
        mov dword ptr [esi + 0xf4], ebx
        mov dword ptr [esi + 0xf8], ebx
        mov dword ptr [esi + 0xfc], ebx
        mov dword ptr [esi + 0x100], ebx
        mov dword ptr [esi + 0x104], ebx
        mov dword ptr [esi + 0x108], ebx
        mov dword ptr [esi + 0x10c], ebx
        mov dword ptr [esi + 0x120], ebx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x1c
        mov dword ptr [esi + 0x120], eax
        mov dword ptr [esi + 0x124], ebx
        mov dword ptr [esi + 0x128], ebx
        mov dword ptr [esi + 0x12c], ebx
        mov dword ptr [esi + 0x130], 0xbf800000
        mov dword ptr [esi + 0x134], ebx
        mov dword ptr [esi + 0x138], ebx
        mov dword ptr [esi + 0x13c], ebx
        mov dword ptr [esi + 0x140], ebx
        mov edi, 0x56f270
    L_4b85e3:
        push edi
        call dword ptr [vec4_normalize_53cd80]
        add edi, 0x10
        add esp, 0x4
        cmp edi, 0x56f2c0
        jl L_4b85e3
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x20000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0x1
        push ebx
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        lea edi, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x88], eax
        add esp, 0x18
        mov eax, edi
        mov ecx, 0xb
    L_4b862a:
        mov dword ptr [eax + 0x2c], ebx
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        jnz L_4b862a
        push 0x56fde0
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56fdc4
        mov dword ptr [edi], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56fda8
        mov dword ptr [esi + 0x24], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56fd8c
        mov dword ptr [esi + 0x28], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56fd70
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x56fd54
        mov dword ptr [esi + 0x30], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x18
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x34], eax
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd18
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56fcf8
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56fcd8
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56fcc0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f99999a
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56fca0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esi + 0x24]
        push ebx
        push ebx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        push 0x56fc84
        mov dword ptr [esi + 0x104], eax
        call dword ptr [bt_log]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c2m6_create_in_game_units_4b9bb0]
        push esi
        call dword ptr [c2m6_find_special_units_4b9be0]
        push esi
        call dword ptr [c2m6_init_event_icons_4b9dc0]
        push esi
        call dword ptr [list_entries_c0_c4_4b9e40]
        push esi
        call dword ptr [clear_fields_110_4b9f10]
        call dword ptr [bug_holes_collect_5b8374_4f1860]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebx
        call dword ptr [dispatch_737_d15_4ae0e0]
        add esp, 0x40
        push ebx
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebx
        call dword ptr [dispatch_739_then_723_4ae140]
        push 0x1
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        add esp, 0xc
        jmp L_4b91f5
    L_4b8839:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x8c]
        xor ebx, ebx
        fstp dword ptr [esi + 0x8c]
        test byte ptr [esi], 0x2
        jz L_4b8888
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc8]
        fst dword ptr [esi + 0xc8]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4b8888
        push 0x56fc68
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi + 0xc8], ebx
        mov dword ptr [esi], eax
    L_4b8888:
        push esi
        push edi
        call dword ptr [c2m6_state_update_4b9270]
        push esi
        call dword ptr [field70_set_reciprocal_timer1_4b9f50]
        add esp, 0xc
        call dword ptr [global_5b859c_addr]
        cmp eax, ebx
        jz L_4b88ab
        test byte ptr [eax], 0x1
        jz L_4b88ab
        call dword ptr [camera_control_update_4f1c20]
    L_4b88ab:
        mov eax, dword ptr [esi]
        test ah, 0x40
        jz L_4b88f3
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x9c]
        fst dword ptr [esi + 0x9c]
        test dword ptr [esi], 0x20000
        jz L_4b88d6
        push esi
        push edi
        fstp st
        call dword ptr [c2m6_fire_ball_update_4ba3a0]
        jmp L_4b88f0
    L_4b88d6:
        fcomp dword ptr [esi + 0x138]
        fnstsw ax
        test ah, 0x41
        jnz L_4b88f3
        push esi
        push edi
        mov dword ptr [esi + 0x9c], ebx
        call dword ptr [c2m6_start_fire_ball_4ba290]
    L_4b88f0:
        add esp, 0x8
    L_4b88f3:
        mov eax, dword ptr [esi]
        test ah, 0x40
        jnz L_4b91f5
        test ah, 0x20
        jz L_4b91f5
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xa0]
        fst dword ptr [esi + 0xa0]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4b91f5
        push ebx
        push esi
        mov dword ptr [esi + 0xa0], ebx
        call dword ptr [msgs_1914_1915_4baa80]
        add esp, 0x8
        jmp L_4b91f5
    L_4b893e:
        cmp eax, 0x913
        jnz L_4b91f5
        mov ebp, dword ptr [esp + 0x68]
        xor ebx, ebx
        cmp ebp, ebx
        jnz L_4b8960
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4b8960:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b91f5
        test dword ptr [ebp + 0x18], 0x10000
        jz L_4b8a48
        call dword ptr [send_11b_49adc0]
        cmp eax, ebx
        jz L_4b8a48
        mov ecx, dword ptr [ebp + 0x14]
        mov edx, dword ptr [eax + 0x8]
        cmp ecx, edx
        jnz L_4b8a48
        mov edx, dword ptr [esp + 0x64]
        push 0x56ddb8
        lea edi, dword ptr [edx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b89d7
        test byte ptr [esi], 0x10
        jnz L_4b8a48
        push 0x56fc50
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x10
        mov dword ptr [esi], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4b89d7:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4b8a28
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [esi + 0xf0]
        cmp eax, ecx
        jz L_4b8a48
        mov ecx, dword ptr [esi]
        test ch, 0x2
        jnz L_4b8a48
        test ch, 0x1
        jz L_4b8a48
        mov dword ptr [esi + 0x108], eax
        mov eax, dword ptr [esp + 0x58]
        push 0x200
        push esi
        push eax
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4b8a28:
        push 0x56fc4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4b8a48
        push 0x56fc48
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
    L_4b8a48:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4b8a55:
        push ebp
        push 0x56fc24
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4b91f5
    L_4b8a68:
        add eax, 0xfffff6e7
        cmp eax, 0xe
        ja L_4b91f5
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4b923c]
        cmp ecx, 0
        je L_4b8c0e
        cmp ecx, 1
        je L_4b8aad
        cmp ecx, 2
        je L_4b8b61
        cmp ecx, 3
        je L_4b8a85
        cmp ecx, 4
        je L_4b91f5
        int 3  // Sprungtabelle 0x4b9228 (5 Einträge), ecx vorher geprüft
    L_4b8a85:
        push ebp
        push 0x56fc04
        call dword ptr [bt_log]
        push ebp
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        test eax, eax
        jz L_4b91f5
        or dword ptr [eax + 0x18], 0xc00000
        jmp L_4b91f5
    L_4b8aad:
        push ebp
        push 0x56fbe0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xe8]
        add esp, 0x8
        cmp ebp, eax
        jz L_4b8ad9
        cmp ebp, dword ptr [esi + 0xec]
        jz L_4b8ad9
        cmp ebp, dword ptr [esi + 0xf0]
        jnz L_4b91f5
    L_4b8ad9:
        push 0x56fbac
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xe8]
        add esp, 0x4
        cmp ebp, eax
        jnz L_4b8b01
        push 0x56fb84
        call dword ptr [bt_log]
        push 0x324
        jmp L_4b8b31
    L_4b8b01:
        cmp ebp, dword ptr [esi + 0xec]
        jnz L_4b8b1a
        push 0x56fb5c
        call dword ptr [bt_log]
        push 0x326
        jmp L_4b8b31
    L_4b8b1a:
        cmp ebp, dword ptr [esi + 0xf0]
        jnz L_4b8b3f
        push 0x56fb34
        call dword ptr [bt_log]
        push 0x325
    L_4b8b31:
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0xc
    L_4b8b3f:
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [c2m6_halt_mission_4baa40]
        add esp, 0x14
        jmp L_4b91f5
    L_4b8b61:
        cmp dword ptr [esp + 0x68], 0x15
        jnz L_4b91f5
        mov edx, dword ptr [esi + 0x100]
        dec edx
        push edx
        push 0x56fb10
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x100]
        add esp, 0x8
        dec eax
        mov dword ptr [esi + 0x100], eax
        jnz L_4b8bbd
        push 0x56faf0
        call dword ptr [bt_log]
        mov al, byte ptr [esi]
        add esp, 0x4
        test al, 0x40
        jnz L_4b8baf
        push 0x40
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
    L_4b8baf:
        mov eax, dword ptr [esi + 0xac]
        push 0x1
        push eax
        jmp L_4b8f4a
    L_4b8bbd:
        cmp dword ptr [esi + 0xac], 0x2
        jnz L_4b91f5
        push 0x323
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esi + 0x100]
        mov edx, dword ptr [esi + 0xac]
        add esp, 0x4
        push eax
        push ecx
        push edx
        push 0x31a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x18
        jmp L_4b91f5
    L_4b8c0e:
        push 0x56fad4
        call dword ptr [bt_log]
        push esi
        call dword ptr [c2m6_halt_mission_4baa40]
        add esp, 0x8
        jmp L_4b91f5
    L_4b8c26:
        push 0x56faa4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x800000
        mov eax, 0x56e3ac
        jnz L_4b8c46
        mov eax, 0x56e3a4
    L_4b8c46:
        push eax
        push 0x56fa7c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x400000
        mov eax, 0x56e3ac
        jnz L_4b8c67
        mov eax, 0x56e3a4
    L_4b8c67:
        push eax
        push 0x56fa50
        call dword ptr [bt_log]
        push 0x800000
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0x14
        mov dword ptr [esi + 0xac], 0x6
        jmp L_4b91f5
    L_4b8c90:
        cmp eax, 0x93d
        ja L_4b8e8d
        jz L_4b8e6d
        add eax, 0xfffff6d4
        cmp eax, 0xd
        ja L_4b91f5
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4b9260]
        cmp ecx, 0
        je L_4b8cbe
        cmp ecx, 1
        je L_4b8dfa
        cmp ecx, 2
        je L_4b8d9a
        cmp ecx, 3
        je L_4b8d81
        cmp ecx, 4
        je L_4b91f5
        int 3  // Sprungtabelle 0x4b924c (5 Einträge), ecx vorher geprüft
    L_4b8cbe:
        fld dword ptr [ebp + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ebp + 0x8]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [ebp + 0x14]
        mov edx, dword ptr [ebp]
        push 0x56fa34
        fstp dword ptr [esp + 0x28]
        fld dword ptr [ebp + 0x18]
        fstp dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x18], edx
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xac]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4b8d03
        cmp eax, 0x1
        jnz L_4b91f5
    L_4b8d03:
        push esi
        call dword ptr [c2m6_activate_unit_e8_f4_4ba720]
        mov edx, dword ptr [esi + 0x38]
        add esp, 0x4
        cmp edx, ebx
        jz L_4b8d59
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        rep stosd
        mov eax, dword ptr [esp + 0x68]
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x48], eax
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0x58]
        push ecx
        push eax
        push ebx
        push edx
        push 0xf4
        mov dword ptr [esp + 0x40], ebp
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x50], 0x11
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
    L_4b8d59:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [esi + 0x64], eax
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x68], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esi + 0x6c], edx
        mov dword ptr [esi + 0x74], eax
        mov dword ptr [esi + 0x78], ecx
        jmp L_4b91f5
    L_4b8d81:
        push 0x56fa20
        call dword ptr [bt_log]
        push esi
        push edi
        call dword ptr [c2m6_resurrect_targets_4ba930]
        add esp, 0xc
        jmp L_4b91f5
    L_4b8d9a:
        push 0x56fa08
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test al, 0x1
        jnz L_4b91f5
        test eax, 0x400000
        jnz L_4b8dc7
        push 0x400000
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
    L_4b8dc7:
        push 0x1
        push 0x6
        push 0x31a
        mov dword ptr [esi + 0xac], 0x6
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0x8c], 0x0
        jmp L_4b91f5
    L_4b8dfa:
        push ebp
        push 0x56f9e8
        call dword ptr [bt_log]
        add esp, 0x8
        test ebp, ebp
        jnz L_4b8e44
        call dword ptr [global_5b859c_addr]
        push 0x41100000
        push 0x56f290
        push 0x56f248
        push 0x56f280
        push 0x56f23c
        mov dword ptr [eax + 0x68], 0x1
        mov dword ptr [eax], 0xc0
        call dword ptr [camera_control_setup_4f18b0]
        add esp, 0x14
        jmp L_4b91f5
    L_4b8e44:
        cmp ebp, 0x1
        jnz L_4b91f5
        mov eax, dword ptr [esi]
        test ah, 0x40
        jnz L_4b8e63
        push 0x4000
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
    L_4b8e63:
        call dword ptr [camera_control_end_4f1bc0]
        jmp L_4b91f5
    L_4b8e6d:
        test dword ptr [esi], 0x200000
        jnz L_4b91f5
        push 0x200000
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
        jmp L_4b91f5
    L_4b8e8d:
        cmp eax, 0x1413
        ja L_4b8ff5
        jz L_4b8f80
        sub eax, 0xc13
        jz L_4b8ec9
        sub eax, 0x9
        jnz L_4b91f5
        push 0x56f9cc
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or eax, 0x8000000
        mov dword ptr [esi], eax
        jmp L_4b91f5
    L_4b8ec9:
        mov ebx, dword ptr [esp + 0x68]
        push ebx
        push ebp
        push 0x56f990
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0xc
        cmp ebx, eax
        jnz L_4b8f04
        test byte ptr [esi], 0x4
        jnz L_4b91f5
        push 0x4
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
        mov dword ptr [esi + 0x38], 0x0
        jmp L_4b91f5
    L_4b8f04:
        cmp ebx, dword ptr [esi + 0x28]
        jnz L_4b8f17
        push esi
        call dword ptr [c2m6_activate_unit_f0_fc_4ba7e0]
        add esp, 0x4
        jmp L_4b91f5
    L_4b8f17:
        cmp ebx, dword ptr [esi + 0x2c]
        jz L_4b91f5
        cmp ebx, dword ptr [esi + 0x30]
        jnz L_4b8f65
        test dword ptr [esi], 0x1000000
        jnz L_4b8f3c
        push 0x1000000
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
    L_4b8f3c:
        push 0x1
        mov dword ptr [esi + 0xac], 0x6
        push 0x6
    L_4b8f4a:
        push 0x31a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4b91f5
    L_4b8f65:
        cmp ebx, dword ptr [esi + 0x34]
        jnz L_4b91f5
        push 0x56f968
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4b91f5
    L_4b8f80:
        mov ebx, dword ptr [esp + 0x68]
        push ebx
        push ebp
        push 0x56f938
        call dword ptr [bt_log]
        mov eax, ebx
        add esp, 0xc
        sub eax, 0x115
        jz L_4b8fbf
        dec eax
        jnz L_4b91f5
        push 0x56f904
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0xd4], 0xffffffff
        jmp L_4b91f5
    L_4b8fbf:
        push 0x56f8c8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x20
        mov dword ptr [esi + 0xd0], 0xffffffff
        jnz L_4b91f5
        push 0x2000
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
        jmp L_4b91f5
    L_4b8ff5:
        cmp eax, 0x1717
        jnz L_4b91f5
        mov edx, dword ptr [esp + 0x68]
        push ebp
        push edx
        push 0x56f884
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4b91f5
        xor ebx, ebx
        cmp ebp, 0x56f130
        jnz L_4b904a
        push 0x56f838
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0xac], 0x1
        push 0x1
        push 0x1
        jmp L_4b91cd
    L_4b904a:
        cmp ebp, 0x56f148
        jnz L_4b90aa
        push 0x56f7ec
        call dword ptr [bt_log]
        push 0x323
        mov dword ptr [esi + 0xac], 0x2
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esi + 0xac]
        add esp, 0x8
        push eax
        mov eax, dword ptr [esi + 0x100]
        push eax
        push ecx
        push 0x31a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x18
        jmp L_4b91e9
    L_4b90aa:
        cmp ebp, 0x56f188
        jnz L_4b9117
        push 0x56f7a4
        call dword ptr [bt_log]
        mov al, byte ptr [esi]
        add esp, 0x4
        test al, 0x80
        jnz L_4b90d4
        push 0x80
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
    L_4b90d4:
        mov eax, dword ptr [esi]
        test ah, 0x1
        jnz L_4b90ee
        test al, 0x80
        jz L_4b90ee
        push 0x100
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
    L_4b90ee:
        push 0x1
        push 0x3
        push 0x31a
        mov dword ptr [esi + 0xac], 0x3
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4b91e9
    L_4b9117:
        cmp ebp, 0x56f1b8
        jnz L_4b9138
        push 0x56f76c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or ah, 0x4
        mov dword ptr [esi], eax
        jmp L_4b91e3
    L_4b9138:
        cmp ebp, 0x56f1d0
        jnz L_4b9183
        push 0x56f728
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0xbc]
        push edx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov eax, dword ptr [esi + 0xc4]
        push eax
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov ecx, dword ptr [esi + 0xc4]
        push 0x1
        push ecx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x14
        mov dword ptr [esi + 0xac], 0x4
        push 0x1
        push 0x4
        jmp L_4b91cd
    L_4b9183:
        cmp ebp, 0x56f1e8
        jnz L_4b91e9
        push 0x56f6ec
        call dword ptr [bt_log]
        and dword ptr [esi + 0x4], 0xfffffffe
        call dword ptr [camera_control_end_4f1bc0]
        push esi
        call dword ptr [c2m6_activate_unit_ec_f8_4ba780]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x400000
        jnz L_4b91bf
        push 0x400000
        push esi
        push edi
        call dword ptr [c2m6_trigger_event_4b95c0]
        add esp, 0xc
    L_4b91bf:
        push 0x1
        mov dword ptr [esi + 0xac], 0x6
        push 0x6
    L_4b91cd:
        push 0x31a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4b91e3:
        mov dword ptr [esi + 0x8c], ebx
    L_4b91e9:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0xc8], ebx
        or al, 0x2
        mov dword ptr [esi], eax
    L_4b91f5:
        mov eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x64]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x74]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x68]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x68]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    }
}
RE_HOOK(0x4b82f0, fn_4b82f0, "83 ec 44 53 55 56");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_17_4bae50).
// Ruft u. a. scripted_sequence_load_51ad50, sub_402450, file_load_dispatch_wrapper_545d20, sound_buffer_get; Texte
// "Export/SSE/c2m3/c2m3_initial", "Export/SSE/c2m3/c2m3_DropShi"; 5 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4baeb0
__declspec(naked) int __cdecl fn_4baeb0() {
    __asm {
        mov eax, dword ptr [esp + 0x4]
        sub esp, 0x50
        mov ecx, dword ptr [eax + 0x2c]
        mov eax, dword ptr [esp + 0x5c]
        push ebx
        mov ebx, dword ptr [esp + 0x64]
        push ebp
        push esi
        mov esi, dword ptr [ecx + 0x8]
        push edi
        mov edi, dword ptr [esp + 0x74]
        cmp eax, 0x91a
        ja L_4bc516
        cmp eax, 0x91a
        jz L_4bc3d6
        cmp eax, 0x913
        ja L_4bc35e
        jz L_4bb95b
        dec eax
        cmp eax, 0xf
        ja L_4bcb75
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4bcbc0]
        cmp edx, 0
        je L_4baf0d
        cmp edx, 1
        je L_4bb32b
        cmp edx, 2
        je L_4bb446
        cmp edx, 3
        je L_4bb426
        cmp edx, 4
        je L_4bcb75
        int 3  // Sprungtabelle 0x4bcbac (5 Einträge), edx vorher geprüft
    L_4baf0d:
        mov ecx, 0x10d
        xor eax, eax
        mov edi, esi
        xor ebx, ebx
        rep stosd
        lea edi, dword ptr [esi + 0xe0]
        mov ecx, 0x14
        mov dword ptr [esi + 0x228], ebx
        push 0x570eb4
        rep stosd
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x570e90
        mov dword ptr [esi + 0x90], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x570e70
        mov dword ptr [esi + 0x94], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x570e50
        mov dword ptr [esi + 0xa0], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x570e30
        mov dword ptr [esi + 0xac], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x570e10
        mov dword ptr [esi + 0xbc], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x570df0
        mov dword ptr [esi + 0xd8], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x1c
        mov dword ptr [esi + 0xdc], eax
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        xor eax, eax
        mov dword ptr [esi + 0x240], eax
        mov dword ptr [esi + 0x244], eax
        mov dword ptr [esi + 0x248], eax
        mov dword ptr [esi + 0x24c], eax
        mov dword ptr [esi + 0x250], eax
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x4000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        add esp, 0x18
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        lea eax, dword ptr [esi + 0x140]
        mov ecx, 0x14
    L_4bb03c:
        mov dword ptr [eax - 0x114], ebx
        mov dword ptr [eax], 0xffffffff
        add eax, 0x4
        dec ecx
        jnz L_4bb03c
        mov dword ptr [esi + 0x1e8], 0xffffffff
        lea edi, dword ptr [esi + 0x310]
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x570dd0
        mov ebp, dword ptr [ecx + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        lea edx, dword ptr [esp + 0x28]
        push 0x41800000
        lea eax, dword ptr [esp + 0x24]
        push edx
        lea ecx, dword ptr [esp + 0x38]
        push eax
        mov eax, dword ptr [edi]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x669
        push eax
        mov dword ptr [esp + 0x58], 0x3b800000
        mov dword ptr [esp + 0x5c], 0x3b800000
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x3c], 0x3e800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e780000
        mov dword ptr [esp + 0x48], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x314], eax
        lea edi, dword ptr [esi + 0x318]
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x565780
        mov ebp, dword ptr [ecx + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        lea edx, dword ptr [esp + 0x28]
        push 0x41800000
        lea eax, dword ptr [esp + 0x24]
        push edx
        lea ecx, dword ptr [esp + 0x38]
        push eax
        mov eax, dword ptr [edi]
        lea edx, dword ptr [esp + 0x48]
        push ecx
        push edx
        push 0x669
        push eax
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x4c], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x3c], 0x3e800000
        mov dword ptr [esp + 0x40], 0x3e400000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e400000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x31c], eax
        lea edi, dword ptr [esi + 0x320]
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x74]
        push 0x1
        push edi
        push 0x5651b0
        mov ebp, dword ptr [ecx + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebp + 0x7c]
        mov dword ptr [esp + 0x3c], 0x0
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x30], 0x3f800000
        mov dword ptr [esp + 0x34], 0x3f800000
        mov dword ptr [esp + 0x20], 0x3e800000
        mov edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], edx
        lea ecx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], eax
        push 0x41700000
        lea edx, dword ptr [esp + 0x24]
        push ecx
        lea eax, dword ptr [esp + 0x38]
        push edx
        mov edx, dword ptr [edi]
        lea ecx, dword ptr [esp + 0x48]
        push eax
        push ecx
        push 0x667
        push edx
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0x324], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x570dc8
        push eax
        call dword ptr [foreach_result_488110]
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esp + 0x60]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esp + 0x64]
        fld dword ptr [eax + 0x18]
        mov edi, 0x1
        lea ecx, dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x55c344]
        push edi
        push ecx
        push ebx
        push ebx
        push ebx
        fstp dword ptr [esp + 0x7c]
        call dword ptr [world_icon_add_4948e0]
        mov ebp, dword ptr [esp + 0xac]
        mov dword ptr [esi + 0x148], eax
        mov dword ptr [esi + 0x38], edi
        add esp, 0x48
        mov dword ptr [esi + 0x1c], ebx
        mov dword ptr [esi + 0x80], ebp
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0x8c], eax
        jz L_4bb28b
        push ebx
        push edi
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4bb28b:
        push esi
        call dword ptr [create_bishop_unit_4bd6e0]
        push esi
        call dword ptr [computer_collect_bugholes_4bd080]
        lea eax, dword ptr [esi + 0x308]
        push 0x1f
        push eax
        mov dword ptr [eax], ebx
        call dword ptr [pow_slots_alloc_458780]
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        mov eax, dword ptr [esi + 0x90]
        push ebp
        push ebx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0xe0], eax
        mov dword ptr [esi + 0x130], edi
        mov ecx, dword ptr [esi + 0x94]
        push ebx
        push ebx
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x28
        mov dword ptr [esi + 0xe4], eax
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x20], ebx
        push edi
        push edi
        push ebx
        push ebp
        mov dword ptr [esi + 0x24], ebx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push edi
        push ebx
        push edi
        push ebp
        mov dword ptr [esi + 0x134], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0x8], eax
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c2m3_create_dome_4bcdb0]
        add esp, 0x28
        call dword ptr [dgate_foreach_cb4d4c10_4bccd0]
        call dword ptr [c2m3_shield_flag8_set_4bcc50]
        mov byte ptr [esi + 0x42c], 0x50
        jmp L_4bcb75
    L_4bb32b:
        lea edx, dword ptr [esi + 0x308]
        push 0x1f
        push edx
        call dword ptr [free_array_4588f0]
        lea eax, dword ptr [esi + 0x30c]
        push 0x1f
        push eax
        call dword ptr [free_array_4588f0]
        push 0x4000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x14
        call dword ptr [sound_stream_close_all_4f5230]
        mov eax, dword ptr [esi + 0x228]
        xor ebp, ebp
        cmp eax, ebp
        jnz L_4bb37e
        mov eax, dword ptr [esi + 0x220]
        cmp eax, ebp
        jz L_4bb37e
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0x220], ebp
    L_4bb37e:
        lea edi, dword ptr [esi + 0x240]
        mov ebx, 0x5
    L_4bb389:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4bb398
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_4bb398:
        add edi, 0x4
        dec ebx
        jnz L_4bb389
        mov eax, dword ptr [esi + 0x208]
        cmp eax, ebp
        jz L_4bb3b7
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x208], ebp
    L_4bb3b7:
        lea edi, dword ptr [esi + 0x368]
        mov ebx, 0x6
    L_4bb3c2:
        push edi
        call dword ptr [heap_free_field8_4fa920]
        add esp, 0x4
        add edi, 0x18
        dec ebx
        jnz L_4bb3c2
        mov ecx, dword ptr [esi + 0x134]
        push ecx
        call dword ptr [node_release_492030]
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [view_node_release_535950]
        add esp, 0x8
        lea edi, dword ptr [esi + 0x90]
        mov ebx, 0x14
    L_4bb3f3:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4bb404
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4bb404:
        add edi, 0x4
        dec ebx
        jnz L_4bb3f3
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebp
        jz L_4bcb75
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebp
        jmp L_4bcb75
    L_4bb426:
        cmp dword ptr [ebx + 0x10], 0x3
        jnz L_4bcb75
        mov eax, dword ptr [esi + 0x308]
        push 0x1f
        push eax
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
        jmp L_4bcb75
    L_4bb446:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x1c]
        lea edi, dword ptr [esi + 0x240]
        fstp dword ptr [esi + 0x1c]
        cmp dword ptr [edi], 0x0
        jz L_4bb470
        push esi
        call dword ptr [oscillate_values_4bd1a0]
        add esp, 0x4
    L_4bb470:
        mov eax, dword ptr [esi + 0x208]
        test eax, eax
        jz L_4bb483
        push esi
        call dword ptr [pulse_value_134_4bcf50]
        add esp, 0x4
    L_4bb483:
        mov eax, dword ptr [esi + 0x138]
        mov ebx, 0x1
        sub eax, 0x5
        jz L_4bb72f
        sub eax, 0x4
        jz L_4bb6f3
        dec eax
        jnz L_4bb8f6
        call dword ptr [sound_get_volume_4f9dd0]
        fcom dword ptr ds:[0x55c524]
        fnstsw ax
        test ah, 0x41
        jz L_4bb4c9
        mov eax, dword ptr [esi + 0x35c]
        test eax, eax
        jnz L_4bb4c9
        mov dword ptr [esi + 0x35c], ebx
    L_4bb4c9:
        fcomp dword ptr ds:[0x55c550]
        fnstsw ax
        test ah, 0x41
        jz L_4bb4e6
        mov eax, dword ptr [esi + 0x360]
        test eax, eax
        jnz L_4bb4e6
        mov dword ptr [esi + 0x360], ebx
    L_4bb4e6:
        push esi
        call dword ptr [check_player_unit_set_state_1f4_4bcd10]
        mov eax, dword ptr [esi + 0x364]
        add esp, 0x4
        cmp eax, ebx
        jnz L_4bb8f6
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x328]
        fst dword ptr [esi + 0x328]
        fcomp dword ptr ds:[0x55c310]
        fnstsw ax
        test ah, 0x1
        jz L_4bb555
        mov eax, dword ptr [esi + 0x32c]
        test eax, eax
        jnz L_4bb555
        push 0x78
        push 0x0
        push esi
        mov dword ptr [esi + 0x32c], ebx
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x5705a0
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        push 0x78
        push ebx
        push esi
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x5705ac
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        add esp, 0x20
    L_4bb555:
        fld dword ptr [esi + 0x328]
        fcomp dword ptr ds:[0x55c6b8]
        fnstsw ax
        test ah, 0x1
        jz L_4bb5a3
        mov eax, dword ptr [esi + 0x330]
        test eax, eax
        jnz L_4bb5a3
        push 0x78
        push 0x2
        push esi
        mov dword ptr [esi + 0x330], ebx
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x5705b8
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        push 0x78
        push 0x3
        push esi
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x5705c4
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        add esp, 0x20
    L_4bb5a3:
        fld dword ptr [esi + 0x328]
        fcomp dword ptr ds:[0x55c568]
        fnstsw ax
        test ah, 0x1
        jz L_4bb5cf
        mov eax, dword ptr [esi + 0x334]
        test eax, eax
        jnz L_4bb5cf
        push esi
        mov dword ptr [esi + 0x334], ebx
        call dword ptr [sound_effect_groups_fill_4bd840]
        add esp, 0x4
    L_4bb5cf:
        fld dword ptr [esi + 0x328]
        fcomp dword ptr ds:[0x55c728]
        fnstsw ax
        test ah, 0x1
        jz L_4bb61d
        mov eax, dword ptr [esi + 0x338]
        test eax, eax
        jnz L_4bb61d
        push 0x78
        push 0x2
        push esi
        mov dword ptr [esi + 0x338], ebx
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x5705b8
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        push 0x78
        push 0x3
        push esi
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x5705c4
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        add esp, 0x20
    L_4bb61d:
        fld dword ptr [esi + 0x328]
        fcomp dword ptr ds:[0x55c85c]
        fnstsw ax
        test ah, 0x1
        jz L_4bb657
        mov eax, dword ptr [esi + 0x34c]
        test eax, eax
        jnz L_4bb657
        push 0x78
        push 0x1b
        push esi
        mov dword ptr [esi + 0x34c], ebx
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x78
        push 0x1c
        push esi
        call dword ptr [effects_at_point_5705a0_4bd230]
        add esp, 0x18
    L_4bb657:
        fld dword ptr [esi + 0x328]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x1
        jz L_4bb6a8
        mov eax, dword ptr [esi + 0x350]
        test eax, eax
        jnz L_4bb6a8
        push 0x78
        push 0x1d
        push esi
        mov dword ptr [esi + 0x350], ebx
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x5706fc
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        push 0x78
        push 0x1e
        push esi
        call dword ptr [effects_at_point_5705a0_4bd230]
        push 0x570708
        call dword ptr [grid_visit_cells_radius150_4bdb70]
        add esp, 0x20
        mov dword ptr [esi + 0x7c], ebx
    L_4bb6a8:
        mov ecx, dword ptr [esi + 0x30c]
        push 0x1f
        push ecx
        call dword ptr [pow_slots_call_458ff0_458830]
        mov edx, dword ptr [esi + 0x308]
        push 0x1f
        push edx
        call dword ptr [pow_slots_call_458ff0_458830]
        mov eax, dword ptr [esi + 0x308]
        add esp, 0x10
        cmp dword ptr [eax + 0x5c], ebx
        jnz L_4bb8f6
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], 0x2
        push ecx
        push 0x1f
        push eax
        call dword ptr [flags_clear_all_458940]
        add esp, 0xc
        jmp L_4bb8f6
    L_4bb6f3:
        call dword ptr [sound_get_volume_4f9dd0]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jz L_4bb8f6
        mov eax, dword ptr [esi + 0x64]
        test eax, eax
        jnz L_4bb8f6
        push 0x5709f8
        mov dword ptr [esi + 0x64], ebx
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        jmp L_4bb8f6
    L_4bb72f:
        mov eax, dword ptr [esi + 0x4c]
        test eax, eax
        jnz L_4bb805
        fld dword ptr [esi + 0x18]
        fcomp dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x1
        jnz L_4bb805
        mov dword ptr [esi + 0x4c], ebx
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x570dc0
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4bb78f
        add eax, 0x10
        push eax
        push 0xd6
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        cmp eax, -0x1
        jz L_4bb78f
        mov ebp, dword ptr [esp + 0x64]
        push ebp
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
        jmp L_4bb793
    L_4bb78f:
        mov ebp, dword ptr [esp + 0x64]
    L_4bb793:
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x43600000
        push eax
        push 0xd2
        mov dword ptr [esp + 0x38], 0x43454ccd
        mov dword ptr [esp + 0x3c], 0x41af3333
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        cmp eax, -0x1
        jz L_4bb7cc
        push ebp
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
    L_4bb7cc:
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x43763333
        push ecx
        push 0xd4
        mov dword ptr [esp + 0x38], 0x435b0000
        mov dword ptr [esp + 0x3c], 0x419c0000
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        cmp eax, -0x1
        jz L_4bb805
        push ebp
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
    L_4bb805:
        cmp dword ptr [esi + 0x48], ebx
        jnz L_4bb8f6
        fld dword ptr [esi + 0x18]
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x1
        jnz L_4bb8f6
        mov eax, dword ptr [esi + 0x1f0]
        or dword ptr [eax + 0x18], 0x10e00000
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        add esp, 0x4
        mov dword ptr [esi + 0x138], 0x6
        push 0x1
        push 0x2ed
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov edx, dword ptr [esi + 0x27c]
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x1
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x1c
        mov ebp, 0x5708cc
        mov dword ptr [esp + 0x10], 0x570890
        mov ebx, 0x5708f4
    L_4bb898:
        cmp dword ptr [edi], 0x0
        jnz L_4bb8bd
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [ebp]
        mov eax, dword ptr [esp + 0x10]
        push 0x0
        push 0x1
        push ecx
        push edx
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [light_entry_add_53ed30]
        add esp, 0x18
        mov dword ptr [edi], eax
    L_4bb8bd:
        mov ecx, dword ptr [ebp]
        xor eax, eax
        mov dword ptr [edi + 0x14], ecx
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [edi + 0x28], eax
        add ebx, 0x4
        add edi, 0x4
        add ecx, 0xc
        add ebp, 0x8
        cmp ebx, 0x570908
        mov dword ptr [esp + 0x10], ecx
        jc L_4bb898
        mov dword ptr [esi + 0x430], 0x1
        mov dword ptr [esi + 0x18], eax
        mov ebx, 0x1
    L_4bb8f6:
        mov eax, dword ptr [esi + 0x20]
        cmp eax, 0xf
        ja L_4bcb75
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4bcbe4]
        cmp edx, 0
        je L_4bcb75
        cmp edx, 1
        je L_4bb911
        cmp edx, 2
        je L_4bb91d
        cmp edx, 3
        je L_4bb940
        cmp edx, 4
        je L_4bcb75
        int 3  // Sprungtabelle 0x4bcbd0 (5 Einträge), edx vorher geprüft
    L_4bb911:
        mov dword ptr [esi + 0x20], 0x2
        jmp L_4bcb75
    L_4bb91d:
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x20], 0x2
        jmp L_4bcb75
    L_4bb940:
        push 0x0
        push ebx
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4bcb75
    L_4bb95b:
        test edi, edi
        jz L_4bcb75
        mov ebp, dword ptr [esp + 0x74]
        mov ebx, 0x1
        test dword ptr [ebp + 0x18], 0x10000
        jz L_4bc354
        mov eax, dword ptr [esp + 0x70]
        push 0x570dc8
        lea edi, dword ptr [eax + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bb9d0
        mov eax, dword ptr [esi + 0x34]
        test eax, eax
        jnz L_4bc354
        push 0x570920
        mov dword ptr [esi + 0x34], ebx
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr [esi + 0x148]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0xc
        mov dword ptr [esi + 0x38], 0x0
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bb9d0:
        push 0x570db8
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bba0d
        mov eax, dword ptr [esi + 0x38]
        test eax, eax
        jnz L_4bc354
        push 0x570938
        mov dword ptr [esi + 0x38], ebx
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bba0d:
        push 0x56ddb8
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bbaeb
        cmp dword ptr [esi + 0x138], 0x2
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x3c]
        test eax, eax
        jnz L_4bc354
        push 0x570d8c
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x150]
        mov dword ptr [esi + 0x3c], ebx
        push edx
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr [esi + 0x1a0]
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0xc
        push 0x570950
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov dword ptr [esi + 0x138], 0x3
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffff0000
        push 0x400
        push 0xf
        push 0x0
        push edi
        mov dword ptr [esi + 0x154], eax
        call dword ptr [list_entry_add_4f9b40]
        push ebx
        push 0xf
        mov dword ptr [esi + 0x1a4], eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x44
        push ebx
        push 0x2ea
    L_4bbad0:
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bbaeb:
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bbbd0
        cmp dword ptr [esi + 0x138], 0x3
        jnz L_4bc354
        cmp dword ptr [esi + 0x3c], ebx
        jnz L_4bc354
        push 0x570d50
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x570968
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov edx, dword ptr [esi + 0x21c]
        mov eax, dword ptr [esp + 0x6c]
        push 0x418c0000
        push edx
        push eax
        call dword ptr [units_flag_800000_dispatch_4f3840]
        mov ecx, dword ptr [esi + 0x154]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x1a4]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov dword ptr [esi + 0x1e0], 0x41700000
        mov dword ptr [esi + 0x138], 0x4
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd68
        push eax
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffff0000
        push 0x400
        push 0xf
        push 0x0
        push edi
        mov dword ptr [esi + 0x15c], eax
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x50
        mov dword ptr [esi + 0x1ac], eax
        push ebx
        push 0xf
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x8
        push ebx
        push 0x2eb
        jmp L_4bbad0
    L_4bbbd0:
        push 0x56fc4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bbd09
        cmp dword ptr [esi + 0x138], 0x6
        jnz L_4bc354
        cmp dword ptr [esi + 0x48], ebx
        jnz L_4bc354
        mov ecx, dword ptr [esi + 0x218]
        mov edx, dword ptr [ebp + 0x10]
        cmp edx, dword ptr [ecx + 0x10]
        jz L_4bc354
        mov eax, dword ptr [esi + 0x16c]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x1bc]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x8
        push 0x0
        push 0x0
        push 0x11e
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push ebp
        push 0x11f
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebp + 0xcc]
        push 0x0
        push 0x0
        push 0xc17
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0xbc]
        push 0x0
        push ebp
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x2c
        mov dword ptr [esi + 0x10c], eax
        push 0x570998
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr [ebp + 0x10]
        add esp, 0x8
        mov dword ptr [esi + 0x1ec], ecx
        mov dword ptr [esi + 0x138], 0x7
        push ebx
        push 0x2ee
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x570d4c
        push edx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffff0000
        push 0x400
        push 0xf
        push 0x0
        push edi
        mov dword ptr [esi + 0x170], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x1c0], eax
        add esp, 0x3c
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bbd09:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bbdb1
        cmp dword ptr [esi + 0x138], 0x4
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x44]
        test eax, eax
        jnz L_4bc354
        push 0x570d24
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x15c]
        mov dword ptr [esi + 0x44], ebx
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x1ac]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov edx, dword ptr [esi + 0x27c]
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push ebx
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x1f0], ebp
        mov ecx, dword ptr [ebp + 0xc8]
        push 0x0
        push 0x4
        push 0x20
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x30
        mov dword ptr [esi + 0x138], 0x5
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bbdb1:
        push 0x570d1c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bbecd
        cmp dword ptr [esi + 0x138], 0x6
        jnz L_4bc354
        mov edx, dword ptr [esi + 0x1f0]
        mov eax, dword ptr [ebp + 0x10]
        cmp eax, dword ptr [edx + 0x10]
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x54]
        test eax, eax
        jnz L_4bc354
        mov ecx, dword ptr [esi + 0x27c]
        mov dword ptr [esi + 0x54], ebx
        push ecx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push ebx
        push 0x23c
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x1f0]
        push 0x0
        push ebx
        push 0x20
        mov ecx, dword ptr [eax + 0xc8]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x24
        push 0x570980
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56fc4c
        push edx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        mov eax, edi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x80], ecx
        lea ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x88], edx
        push 0x0
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x94], eax
        push 0x0
        fld dword ptr [esp + 0x98]
        fadd dword ptr ds:[0x55c344]
        fstp dword ptr [esp + 0x98]
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffff0000
        push 0x400
        push 0xf
        push 0x0
        push edi
        mov dword ptr [esi + 0x16c], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x1bc], eax
        add esp, 0x3c
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bbecd:
        push 0x570d4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bbfeb
        cmp dword ptr [esi + 0x138], 0x7
        jnz L_4bc354
        push 0x570cf0
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x170]
        mov dword ptr [esi + 0x138], 0x8
        push edx
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr [esi + 0x1c0]
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0xc
        push 0x5709b0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd50
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffff0000
        push 0x400
        push 0xf
        push 0x0
        push edi
        mov dword ptr [esi + 0x174], eax
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x3c
        mov dword ptr [esi + 0x1c4], eax
        push ebx
        push 0x2ef
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        call dword ptr [dgate_foreach_cb4d4c70_4bcc90]
        mov eax, dword ptr [esi + 0x214]
        test eax, eax
        jl L_4bbfad
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x214], 0xffffffff
    L_4bbfad:
        mov edx, dword ptr [esi + 0x208]
        mov dword ptr [esi + 0x20c], ebx
        add edx, 0x18
        push edx
        push 0xd1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        cmp eax, -0x1
        jz L_4bc354
        mov ecx, dword ptr [esp + 0x64]
        push ecx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bbfeb:
        push 0x56dd50
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bc0cb
        mov eax, dword ptr [esi + 0x60]
        test eax, eax
        jnz L_4bc0cb
        cmp dword ptr [esi + 0x138], 0x8
        jnz L_4bc354
        mov edx, dword ptr [esi + 0x218]
        mov eax, dword ptr [ebp + 0x10]
        cmp eax, dword ptr [edx + 0x10]
        jnz L_4bc354
        mov ecx, dword ptr [esi + 0x174]
        mov dword ptr [esi + 0x60], ebx
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x1c4]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov ecx, dword ptr [ebp + 0x18]
        add esp, 0x8
        and ecx, 0xef9fffff
        mov dword ptr [ebp + 0x18], ecx
        mov eax, dword ptr [esi + 0x218]
        push 0x0
        push eax
        push 0x120
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebp + 0xc8]
        push 0x0
        push 0x0
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x218], ebp
        mov edx, dword ptr [ebp + 0xc8]
        push 0x0
        push 0x4
        push 0x20
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x280]
        push eax
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push ebx
        push 0x23b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x44
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bc0cb:
        push 0x570ce8
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bc179
        cmp dword ptr [esi + 0x138], 0xa
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x68]
        test eax, eax
        jnz L_4bc354
        mov edx, dword ptr [esi + 0x218]
        mov eax, dword ptr [ebp + 0x10]
        cmp eax, dword ptr [edx + 0x10]
        jnz L_4bc354
        mov ecx, dword ptr [esi + 0x280]
        mov dword ptr [esi + 0x68], ebx
        push ecx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push ebx
        push 0x23b
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x570ce0
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x1c
        test eax, eax
        jz L_4bc354
        mov ecx, dword ptr [esi + 0x218]
        add eax, 0x10
        push 0x0
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x266
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bc179:
        push 0x570cd8
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bc23b
        cmp dword ptr [esi + 0x138], 0x8
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x218]
        mov ecx, dword ptr [ebp + 0x10]
        cmp ecx, dword ptr [eax + 0x10]
        jnz L_4bc354
        mov edx, dword ptr [esi + 0x280]
        mov dword ptr [esi + 0x138], 0x9
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push ebx
        push 0x23c
        push eax
        call dword ptr [input_dispatch]
        push 0xff289cff
        push ebx
        push 0x0
        push 0x0
        push 0x42f00000
        call dword ptr [set_view_params_4f9ce0]
        add esp, 0x28
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        push 0x5709c8
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push ebx
        push 0x2f6
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x2
        push esi
        call dword ptr [handles_notify_4bd130]
        add esp, 0x10
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bc23b:
        push 0x570ce0
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bc2f8
        cmp dword ptr [esi + 0x138], 0xa
        jnz L_4bc2f8
        mov eax, dword ptr [esi + 0x6c]
        test eax, eax
        jnz L_4bc354
        mov ecx, dword ptr [esi + 0x218]
        mov edx, dword ptr [ebp + 0x10]
        cmp edx, dword ptr [ecx + 0x10]
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x280]
        mov dword ptr [esi + 0x6c], ebx
        push eax
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push ebx
        push 0x23c
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x218]
        or dword ptr [eax + 0x18], 0x10600000
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        mov edx, dword ptr [esi + 0x218]
        push 0x0
        push 0x0
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x218]
        push 0x0
        push ebx
        push 0x20
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x38
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bc2f8:
        push 0x560c38
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bc354
        cmp dword ptr [esi + 0x138], 0x5
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x50]
        test eax, eax
        jnz L_4bc354
        mov eax, dword ptr [esi + 0x1f0]
        mov ecx, dword ptr [ebp + 0x10]
        cmp ecx, dword ptr [eax + 0x10]
        jnz L_4bc354
        mov edx, dword ptr [esi + 0x27c]
        mov dword ptr [esi + 0x50], ebx
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esi + 0x288], eax
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push ebx
        push 0x23c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x14
    L_4bc354:
        mov eax, ebx
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bc35e:
        add eax, 0xfffff6ec
        cmp eax, 0x5
        ja L_4bcb75
        cmp eax, 0
        je L_4bc3a5
        cmp eax, 1
        je L_4bc373
        cmp eax, 2
        je L_4bc393
        cmp eax, 3
        je L_4bcb75
        cmp eax, 4
        je L_4bcb75
        cmp eax, 5
        je L_4bc3b2
        int 3  // Sprungtabelle 0x4bcbf4 (6 Einträge), eax vorher geprüft
    L_4bc373:
        push 0x570cc4
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x20], 0x1
        add esp, 0x4
        mov dword ptr [esi + 0x18], 0x0
        jmp L_4bcb75
    L_4bc393:
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4bcb75
    L_4bc3a5:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4bc3b2:
        mov ecx, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x1e4], ecx
        mov edx, dword ptr [esi + 0x138]
        mov dword ptr [esi + 0x13c], edx
        mov dword ptr [esi + 0x138], 0xe
        jmp L_4bcb75
    L_4bc3d6:
        cmp dword ptr [esi + 0x138], 0x7
        jnz L_4bc4a8
        cmp ebx, dword ptr [esi + 0x1ec]
        jnz L_4bc4a8
        push 0x5709e0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x170]
        mov dword ptr [esi + 0x138], 0x6
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x1c0]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56fc4c
        push edx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        mov eax, edi
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x48], ecx
        lea ecx, dword ptr [esp + 0x48]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x50], edx
        push 0x0
        mov eax, dword ptr [eax + 0x8]
        push 0x0
        mov dword ptr [esp + 0x5c], eax
        push 0x0
        fld dword ptr [esp + 0x60]
        fadd dword ptr ds:[0x55c344]
        fstp dword ptr [esp + 0x60]
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffff0000
        push 0x400
        push 0xf
        push 0x0
        push edi
        mov dword ptr [esi + 0x16c], eax
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x44
        mov dword ptr [esi + 0x1bc], eax
        push 0x1
        push 0x2ed
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4bc4a8:
        mov eax, dword ptr [esi + 0x218]
        test eax, eax
        jz L_4bcb75
        cmp dword ptr [eax + 0x10], ebx
        jnz L_4bcb75
        push 0x0
        push 0x3f
        call dword ptr [global_5b7f28_addr]
        mov edx, dword ptr [eax + 0x18]
        push edx
        call dword ptr [sound_say_channel_4f5350]
        mov eax, dword ptr [esi + 0x18]
        push 0x319
        mov dword ptr [esi + 0x1e4], eax
        mov ecx, dword ptr [esi + 0x138]
        mov eax, 0xe
        mov dword ptr [esi + 0x13c], ecx
        mov dword ptr [esi + 0x138], eax
        mov dword ptr [esi + 0x224], 0x1
        mov dword ptr [esi + 0x20], eax
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x14
        jmp L_4bcb75
    L_4bc516:
        cmp eax, 0x939
        ja L_4bc8c6
        jz L_4bc885
        add eax, 0xfffff6df
        cmp eax, 0xb
        ja L_4bcb75
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4bcc20]
        cmp edx, 0
        je L_4bc776
        cmp edx, 1
        je L_4bc751
        cmp edx, 2
        je L_4bc544
        cmp edx, 3
        je L_4bc6ac
        cmp edx, 4
        je L_4bcb75
        int 3  // Sprungtabelle 0x4bcc0c (5 Einträge), edx vorher geprüft
    L_4bc544:
        push 0x570c90
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x138]
        add esp, 0x4
        cmp eax, 0x9
        jnz L_4bc66d
        mov ecx, dword ptr [esi + 0x70]
        test ecx, ecx
        jnz L_4bc66d
        mov dword ptr [esi + 0x70], 0x1
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4bc595
        add eax, 0x10
        push eax
        call dword ptr [list_entry_add_flags_400_4f78f0]
        add esp, 0x4
    L_4bc595:
        mov ecx, dword ptr [esi + 0x8c]
        push ecx
        call dword ptr [table_entry_flag4_set_4f2d00]
        push 0xffff0000
        push 0x1
        push 0x0
        push 0x0
        mov dword ptr [esi + 0x138], 0xa
        push 0x42f00000
        mov dword ptr [esi + 0x364], 0x0
        call dword ptr [set_view_params_4f9ce0]
        push 0x1
        call dword ptr [send_b28_then_b1e_4f9eb0]
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x7
        call dword ptr [sound_stream_play_4f5260]
        lea edx, dword ptr [esp + 0x4c]
        mov dword ptr [esi + 0x328], 0x41a00000
        push edx
        push 0x31e
        mov dword ptr [esp + 0x54], 0x4409c000
        mov dword ptr [esp + 0x58], 0x43fb8000
        mov dword ptr [esp + 0x5c], 0x4215999a
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov dword ptr [esi + 0x1e8], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x570ce8
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x30
        test eax, eax
        jz L_4bc650
        mov ecx, dword ptr [esi + 0x218]
        add eax, 0x10
        push 0x0
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x266
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4bc650:
        push 0x1
        push 0x2f7
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4bcb75
    L_4bc66d:
        cmp eax, 0xa
        jnz L_4bcb75
        mov eax, dword ptr [esi + 0x364]
        test eax, eax
        jnz L_4bcb75
        mov dword ptr [esi + 0x364], 0x1
        mov eax, dword ptr [esi + 0x1e8]
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x1e8], 0xffffffff
        jmp L_4bcb75
    L_4bc6ac:
        mov eax, dword ptr [esi + 0xe4]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4bcb75
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        lea edx, dword ptr [esp + 0x2c]
        rep stosd
        mov edi, dword ptr [esp + 0x70]
        lea eax, dword ptr [esp + 0x20]
        push edx
        push eax
        fld dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x2c]
        fld dword ptr [edi + 0x8]
        fstp dword ptr [esp + 0x30]
        fld dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [edi + 0x14]
        mov ecx, dword ptr [edi]
        push esi
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [edi + 0x18]
        fstp dword ptr [esp + 0x40]
        mov dword ptr [esp + 0x2c], ecx
        call dword ptr [send_target_sequence_4bd780]
        mov ecx, dword ptr [esi + 0xe4]
        mov edx, dword ptr [esp + 0x80]
        mov dword ptr [esp + 0x48], ecx
        mov ecx, dword ptr [esp + 0x7c]
        lea eax, dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x60], edx
        mov edx, dword ptr [esp + 0x70]
        push ecx
        push eax
        push ebx
        push edx
        push 0xf4
        mov dword ptr [esp + 0x58], edi
        mov dword ptr [esp + 0x64], ebx
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x68], 0x11
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x20
        jmp L_4bcb75
    L_4bc751:
        mov eax, dword ptr [esi + 0xdc]
        push 0x0
        push 0x0
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x12c], eax
        mov dword ptr [esi + 0x78], 0x1
        jmp L_4bcb75
    L_4bc776:
        mov ecx, dword ptr [esi + 0x280]
        mov edx, 0x6
        cmp ebx, ecx
        jnz L_4bc795
        test edi, edi
        jnz L_4bc795
        cmp dword ptr [esi + 0x138], edx
        jz L_4bcb75
    L_4bc795:
        mov eax, dword ptr [esi + 0x27c]
        cmp ebx, eax
        jnz L_4bc7b3
        cmp edi, 0x1
        jnz L_4bc7b3
        cmp dword ptr [esi + 0x138], edx
        jnz L_4bc7b3
        push 0x570d1c
        jmp L_4bc7ed
    L_4bc7b3:
        cmp ebx, eax
        mov edx, 0x5
        jnz L_4bc829
        test edi, edi
        jnz L_4bc7d7
        cmp dword ptr [esi + 0x138], edx
        jnz L_4bc7d7
        mov dword ptr [esi + 0x48], 0x1
        mov dword ptr [esi + 0x18], edi
        jmp L_4bcb75
    L_4bc7d7:
        cmp ebx, eax
        jnz L_4bc829
        cmp edi, 0x1
        jnz L_4bc829
        cmp dword ptr [esi + 0x138], edx
        jnz L_4bc829
        push 0x570dc0
    L_4bc7ed:
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4bcb75
        mov edx, dword ptr [esi + 0x1f0]
        add eax, 0x10
        push 0x0
        push eax
        mov eax, dword ptr [edx + 0xcc]
        push 0x266
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4bcb75
    L_4bc829:
        cmp ebx, ecx
        jnz L_4bcb75
        cmp edi, 0x1
        jnz L_4bcb75
        cmp dword ptr [esi + 0x138], 0x8
        jnz L_4bcb75
        mov edx, dword ptr [esi + 0x218]
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x4409f99a
        mov dword ptr [esp + 0x30], 0x43f1c000
        mov dword ptr [esp + 0x34], 0x41de6666
        mov eax, dword ptr [edx + 0xcc]
        push 0x0
        push ecx
        push 0x266
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4bcb75
    L_4bc885:
        mov ecx, dword ptr [esi + 0x13c]
        mov dword ptr [esi + 0x138], ecx
        mov edx, dword ptr [esi + 0x1e4]
        mov dword ptr [esi + 0x18], edx
        mov eax, dword ptr [esi + 0x224]
        test eax, eax
        jz L_4bcb75
        mov dword ptr [esi + 0x224], 0x0
        mov eax, dword ptr [esi + 0x21c]
        push eax
        call dword ptr [unit_send_263_clear_flags_4f3a40]
        add esp, 0x4
        jmp L_4bcb75
    L_4bc8c6:
        cmp eax, 0x1413
        ja L_4bcb52
        jz L_4bca98
        cmp eax, 0x93c
        jz L_4bca2f
        cmp eax, 0xc13
        jnz L_4bcb75
        mov ebp, dword ptr [esp + 0x74]
        xor ebx, ebx
        mov dword ptr [esi + 0x130], ebx
        mov eax, dword ptr [esi + 0x94]
        cmp ebp, eax
        jnz L_4bc98b
        push 0x570908
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov dword ptr [esi + 0x138], 0x2
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56ddb8
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        push edi
        push ebx
        push ebx
        push ebx
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffff0000
        push 0x400
        push 0x10
        push ebx
        push edi
        mov dword ptr [esi + 0x150], eax
        call dword ptr [list_entry_add_4f9b40]
        push 0x1
        push 0x10
        mov dword ptr [esi + 0x1a0], eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x44
        push 0x1
        push 0x2e9
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0xe4], ebx
    L_4bc98b:
        cmp ebp, dword ptr [esi + 0xa0]
        jnz L_4bc99f
        mov dword ptr [esi + 0x3c], 0x1
        jmp L_4bcb75
    L_4bc99f:
        cmp ebp, dword ptr [esi + 0xbc]
        jnz L_4bc9ce
        mov edx, dword ptr [esi + 0x1ec]
        push edx
        call dword ptr [send_11a_49ad60]
        mov eax, dword ptr [eax + 0xcc]
        push ebx
        push ebx
        push 0xc18
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_4bcb75
    L_4bc9ce:
        mov eax, dword ptr [esi + 0xdc]
        cmp ebp, eax
        jnz L_4bca17
        push 0x570c84
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        cmp eax, ebx
        jz L_4bca03
        add eax, 0x44
        lea ecx, dword ptr [esi + 0x1f8]
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
    L_4bca03:
        mov ecx, dword ptr [esi + 0x8c]
        push ecx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x4
        jmp L_4bcb75
    L_4bca17:
        cmp ebp, dword ptr [esi + 0xd8]
        jnz L_4bcb75
        mov dword ptr [esi + 0x20], 0xf
        jmp L_4bcb75
    L_4bca2f:
        cmp edi, 0x1
        jnz L_4bca42
        mov edx, dword ptr [ebx + 0x10]
        mov dword ptr [esi + 0x27c], edx
        jmp L_4bcb75
    L_4bca42:
        test edi, edi
        jnz L_4bcb75
        mov eax, dword ptr [esi + 0x284]
        test eax, eax
        jnz L_4bca63
        mov dword ptr [esi + 0x284], 0x1
        jmp L_4bcb75
    L_4bca63:
        cmp eax, 0x1
        jnz L_4bca80
        mov eax, dword ptr [ebx + 0x10]
        mov dword ptr [esi + 0x284], 0x2
        mov dword ptr [esi + 0x280], eax
        jmp L_4bcb75
    L_4bca80:
        cmp eax, 0x2
        jnz L_4bcb75
        mov dword ptr [esi + 0x284], 0x3
        jmp L_4bcb75
    L_4bca98:
        push edi
        push ebx
        push 0x570c54
        call dword ptr [bt_log]
        lea eax, dword ptr [edi - 0xd1]
        add esp, 0xc
        cmp eax, 0x5
        ja L_4bcb75
        cmp eax, 0
        je L_4bcaef
        cmp eax, 1
        je L_4bcafa
        cmp eax, 2
        je L_4bcb75
        cmp eax, 3
        je L_4bcb26
        cmp eax, 4
        je L_4bcb75
        cmp eax, 5
        je L_4bcabd
        int 3  // Sprungtabelle 0x4bcc2c (6 Einträge), eax vorher geprüft
    L_4bcabd:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x570dc0
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4bcb75
        add eax, 0x10
        push eax
        push 0xd7
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        jmp L_4bcb75
    L_4bcaef:
        push esi
        call dword ptr [clear_and_flag40_4bd060]
        add esp, 0x4
        jmp L_4bcb75
    L_4bcafa:
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x43600000
        push edx
        push 0xd3
        mov dword ptr [esp + 0x38], 0x43454ccd
        mov dword ptr [esp + 0x3c], 0x41af3333
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        jmp L_4bcb75
    L_4bcb26:
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x43763333
        push eax
        push 0xd5
        mov dword ptr [esp + 0x38], 0x435b0000
        mov dword ptr [esp + 0x3c], 0x419c0000
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        jmp L_4bcb75
    L_4bcb52:
        cmp eax, 0x1717
        jnz L_4bcb75
        push ebx
        push edi
        push 0x570c10
        call dword ptr [bt_log]
        add esp, 0xc
        cmp ebx, 0x570908
        jnz L_4bcb75
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
    L_4bcb75:
        mov edx, dword ptr [esp + 0x6c]
        mov eax, dword ptr [esp + 0x70]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x80]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x74]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x74]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    }
}
RE_HOOK(0x4baeb0, fn_4baeb0, "8b 44 24 04 83 ec 50");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_19_4bdba0).
// Ruft u. a. sample_free_by_mask_4f4590, send_11a_49ad60, global_5b7ec4_get, message_queue_add_norc_5381f0; Texte
// "Missions/c1m2/2d/c1m2.b2d", "GameOver"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit
// cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4bdc00
__declspec(naked) int __cdecl fn_4bdc00() {
    __asm {
        sub esp, 0x64
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x70]
        mov ebx, dword ptr [esp + 0x80]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x84]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x80]
        cmp eax, 0x92c
        ja L_4bf145
        cmp eax, 0x92c
        jz L_4bf0e7
        cmp eax, 0x915
        ja L_4beeeb
        jz L_4beeba
        cmp eax, 0x8
        ja L_4beb51
        jz L_4be1b6
        dec eax
        jz L_4bdd72
        dec eax
        jnz L_4bf485
        push 0x40
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        lea edi, dword ptr [esi + 0xdc]
        mov ebp, 0x6
    L_4bdc7f:
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4bdca4
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4bdca4:
        add edi, 0x4
        dec ebp
        jnz L_4bdc7f
        mov edx, dword ptr [esi + 0xf8]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4bdcd3
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4bdcd3:
        mov eax, dword ptr [esi + 0x118]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4bdcfc
        push 0x0
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4bdcfc:
        lea edi, dword ptr [esi + 0x4c]
        mov ebp, 0x9
    L_4bdd04:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_4bdd19
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], 0x0
    L_4bdd19:
        add edi, 0x4
        dec ebp
        jnz L_4bdd04
        test byte ptr [esi + 0x12c], 0x40
        jnz L_4bdd54
        mov eax, dword ptr [esi + 0xe8]
        test eax, eax
        jz L_4bdd54
        lea edi, dword ptr [esi + 0xc4]
        mov ebp, 0x6
    L_4bdd3d:
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [heap_free_4aee60]
        mov dword ptr [edi], 0x0
        add esp, 0x4
        add edi, 0x4
        dec ebp
        jnz L_4bdd3d
    L_4bdd54:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4bf485
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
        jmp L_4bf485
    L_4bdd72:
        mov ecx, 0x59
        xor eax, eax
        mov edi, esi
        rep stosd
        call dword ptr [sub_402450]
        push eax
        push 0x571398
        call dword ptr [call_53a030_zero_53a010]
        push 0x57138c
        push eax
        mov dword ptr [esi + 0x4], eax
        call dword ptr [list_4_find_by_name_539ed0]
        xor ebx, ebx
        push 0x1
        push ebx
        push 0x1
        push ebp
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        push esi
        mov dword ptr [esi], eax
        call dword ptr [mission_create_units_bishop_4bf560]
        push 0x57136c
        call dword ptr [scripted_sequence_load_51ad50]
        mov dword ptr [esi + 0x4c], eax
        mov edx, dword ptr [esi + 0xf8]
        push ebp
        push edx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        push 0x571348
        mov dword ptr [esi + 0x70], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571328
        mov dword ptr [esi + 0x50], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571308
        mov dword ptr [esi + 0x54], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x40
        mov dword ptr [esi + 0x58], eax
        push 0x5712e8
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5712c8
        mov dword ptr [esi + 0x5c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5712a8
        mov dword ptr [esi + 0x60], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571288
        mov dword ptr [esi + 0x64], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571268
        mov dword ptr [esi + 0x68], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x14
        mov dword ptr [esi + 0x6c], eax
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        mov dword ptr [esi + 0x94], ebx
        push 0x1
        push ebx
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x10000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        add esp, 0x10
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x5651b0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3e800000
        mov eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], eax
        push 0x41700000
        lea edx, dword ptr [esp + 0x28]
        push ecx
        lea eax, dword ptr [esp + 0x3c]
        push edx
        mov edx, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x4c]
        push eax
        push ecx
        push 0x667
        push edx
        mov dword ptr [esp + 0x5c], ebx
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x154], eax
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esp + 0x10]
        push 0x1
        push ecx
        mov edi, dword ptr [eax + 0x8]
        push 0x570dd0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea edx, dword ptr [esp + 0x2c]
        push 0x41800000
        lea eax, dword ptr [esp + 0x28]
        push edx
        lea ecx, dword ptr [esp + 0x3c]
        push eax
        mov eax, dword ptr [esp + 0x2c]
        lea edx, dword ptr [esp + 0x4c]
        push ecx
        push edx
        push 0x667
        push eax
        mov dword ptr [esp + 0x5c], ebx
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f800000
        mov dword ptr [esp + 0x40], 0x3e800000
        mov dword ptr [esp + 0x44], 0x3e800000
        mov dword ptr [esp + 0x48], 0x3e780000
        mov dword ptr [esp + 0x4c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0x158], eax
        mov ecx, dword ptr [esi + 0x50]
        push ebx
        push ebx
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x74], eax
        lea edi, dword ptr [esi + 0x18]
        mov ecx, 0x9
        xor eax, eax
        add esp, 0x38
        rep stosd
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x48], ebx
        push ebx
        mov dword ptr [esi + 0x3c], ebx
        push ebx
        mov dword ptr [esi + 0x40], ebx
        push 0x134
        mov dword ptr [esi + 0x14], ebx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea ebp, dword ptr [esi + 0x13c]
        add esp, 0x10
        mov dword ptr [esi + 0x44], eax
        mov dword ptr [esi + 0x128], ebx
        mov eax, ebp
        mov ecx, 0x3
        or edx, 0xffffffff
    L_4be08f:
        mov dword ptr [eax - 0xc], edx
        mov dword ptr [eax], edx
        add eax, 0x4
        dec ecx
        jnz L_4be08f
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push edx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        push edi
        push ebx
        push ebx
        push 0x2
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffffff00
        push 0x400
        push 0x1
        push ebx
        push edi
        mov dword ptr [esi + 0x130], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [ebp], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd68
        push eax
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push ebx
        push ebx
        push 0x2
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x50
        mov dword ptr [esi + 0x134], eax
        push ebx
        push 0xffffff00
        push 0x400
        push 0x1
        push ebx
        push edi
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x140], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56fc4c
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push ebx
        push ebx
        push ebx
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffffff00
        push 0x400
        push 0x1
        push ebx
        push edi
        mov dword ptr [esi + 0x138], eax
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x4c
        mov dword ptr [esi + 0x144], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0x15c], eax
        jz L_4be184
        push ebx
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4be184:
        push 0x1
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebx
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebx
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebx
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x18
        call dword ptr [frame_stats_warmup]
        jmp L_4bf485
    L_4be1b6:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x14c]
        fst dword ptr [esi + 0x14c]
        fcomp dword ptr [esi + 0x148]
        fnstsw ax
        test ah, 0x41
        jnz L_4be5fd
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be1ff
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be1ff:
        jz L_4be3ad
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], eax
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be232
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be232:
        jz L_4be255
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3c
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c3ec]
        jmp L_4be274
    L_4be255:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3c
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c3ec]
        fsubr dword ptr [esp + 0x30]
    L_4be274:
        fstp dword ptr [esp + 0x30]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be289
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be289:
        jz L_4be2ac
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3c
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c3ec]
        jmp L_4be2cb
    L_4be2ac:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3c
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c3ec]
        fsubr dword ptr [esp + 0x34]
    L_4be2cb:
        fstp dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x38], 0x42f00000
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be2e8
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be2e8:
        jz L_4be305
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x30]
        jmp L_4be31e
    L_4be305:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x30]
    L_4be31e:
        fadd dword ptr ds:[0x55c4c4]
        fstp dword ptr [esp + 0x24]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be339
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be339:
        jz L_4be356
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x34]
        jmp L_4be36f
    L_4be356:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x34]
    L_4be36f:
        fadd dword ptr ds:[0x55c4c4]
        lea edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x2c], 0x0
        push edx
        fstp dword ptr [esp + 0x2c]
        call dword ptr [height_raise_z_4fc030]
        lea ecx, dword ptr [esp + 0x28]
        lea eax, dword ptr [esp + 0x34]
        push ecx
        push eax
        push 0x0
        push ebp
        push 0x7b
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x18
        mov dword ptr [esi + 0x150], eax
        jmp L_4be5ce
    L_4be3ad:
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x38], eax
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be3da
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be3da:
        jz L_4be3fd
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x30]
        fadd dword ptr ds:[0x55c4c4]
        jmp L_4be41c
    L_4be3fd:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esp + 0x30]
    L_4be41c:
        fstp dword ptr [esp + 0x30]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be431
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be431:
        jz L_4be454
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x34]
        fadd dword ptr ds:[0x55c4c4]
        jmp L_4be473
    L_4be454:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x32
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c4c4]
        fsubr dword ptr [esp + 0x34]
    L_4be473:
        fstp dword ptr [esp + 0x34]
        lea edx, dword ptr [esp + 0x30]
        mov dword ptr [esp + 0x38], 0x0
        push edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esp + 0x30]
        fild dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        fmul dword ptr ds:[0x55c4ac]
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x40], ecx
        mov dword ptr [esp + 0x54], 0x3f800000
        fmul dword ptr ds:[0x55c310]
        fadd dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c310]
        fstp dword ptr [esp + 0x38]
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x44], edx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        mov ecx, dword ptr [esi + 0x154]
        fild dword ptr [esp + 0x10]
        push 0x180a88
        push 0x0
        push 0x3f333333
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x1c]
        mov eax, dword ptr [esp + 0x1c]
        push eax
        push eax
        lea eax, dword ptr [esp + 0x50]
        push eax
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        push 0x180a88
        fild dword ptr [esp + 0x14]
        push 0x0
        push 0x3f333333
        lea edx, dword ptr [esp + 0x48]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [esp + 0x50]
        mov eax, dword ptr [esp + 0x1c]
        fadd dword ptr ds:[0x55c358]
        push eax
        push eax
        mov eax, dword ptr [esi + 0x154]
        push edx
        push eax
        fstp dword ptr [esp + 0x60]
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_d0_add_entry_538f00]
        add esp, 0x20
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4be5ae
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4be5ae:
        jz L_4be5bc
        lea ecx, dword ptr [esp + 0x30]
        push ecx
        push 0x315
        jmp L_4be5c6
    L_4be5bc:
        lea edx, dword ptr [esp + 0x30]
        push edx
        push 0x317
    L_4be5c6:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4be5ce:
        mov dword ptr [esi + 0x14c], 0x0
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c310]
        fstp dword ptr [esi + 0x148]
    L_4be5fd:
        mov eax, dword ptr [esi + 0x94]
        cmp eax, 0x3
        jnz L_4be6a8
        mov eax, dword ptr [esi + 0xf8]
        push 0x0
        push 0x10140cc
        push 0x400000
        push 0x41200000
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        add eax, 0x20
        push eax
        call dword ptr [grid_visit_collect_4f1610]
        add esp, 0x14
        test eax, eax
        jnz L_4be980
        mov ecx, dword ptr [esi + 0xf8]
        mov edx, dword ptr [esi + 0xdc]
        mov eax, dword ptr [esi + 0x58]
        push ecx
        push edx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov ecx, dword ptr [esi + 0x134]
        mov dword ptr [esi + 0x7c], eax
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x140]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x14
        mov dword ptr [esi + 0x94], 0x4
        push 0x1
        push 0x4
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        push 0x571240
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4be980
    L_4be6a8:
        cmp eax, 0x1
        jnz L_4be7cd
        mov eax, dword ptr [esi + 0xdc]
        push 0x0
        push 0x10140cc
        push 0x400000
        push 0x41a00000
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        add eax, 0x20
        push eax
        call dword ptr [grid_visit_collect_4f1610]
        add esp, 0x14
        test eax, eax
        jnz L_4be980
        push eax
        push eax
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x94], 0x2
        push 0x1
        push 0x2
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov ecx, dword ptr [esi + 0x130]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x13c]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov eax, dword ptr [esi + 0x134]
        push eax
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov ecx, dword ptr [esi + 0x140]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [esi + 0x140]
        push 0x1
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        mov eax, dword ptr [esi + 0x12c]
        add esp, 0x20
        or al, 0x10
        lea edi, dword ptr [esi + 0xac]
        mov dword ptr [esi + 0x12c], eax
        mov ebp, 0x6
        mov ebx, 0x10600000
    L_4be77a:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_4be7a2
        mov ecx, dword ptr [eax + 0x18]
        or ecx, ebx
        mov dword ptr [eax + 0x18], ecx
        mov eax, dword ptr [edi + 0x18]
        push eax
        call dword ptr [unit_slot_assign_4f1fa0]
        mov eax, dword ptr [esi + 0x12c]
        add esp, 0x4
        or al, 0x40
        mov dword ptr [esi + 0x12c], eax
    L_4be7a2:
        add edi, 0x4
        dec ebp
        jnz L_4be77a
        push 0x57120c
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x570fa8
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        jmp L_4be980
    L_4be7cd:
        cmp eax, 0x5
        jnz L_4be869
        test byte ptr [esi + 0x12c], 0x2
        jz L_4be869
        mov ebx, 0x1
        xor edi, edi
        lea ebp, dword ptr [esi + 0xfc]
    L_4be7f0:
        mov ecx, dword ptr [ebp]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jnz L_4be80b
        inc edi
        add ebp, 0x4
        cmp edi, 0x5
        jl L_4be7f0
        jmp L_4be80d
    L_4be80b:
        xor ebx, ebx
    L_4be80d:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c51c]
        fnstsw ax
        test ah, 0x41
        jz L_4be825
        test ebx, ebx
        jz L_4be980
    L_4be825:
        push 0x5711f4
        mov dword ptr [esi + 0x48], 0x8
        call dword ptr [bt_log]
        push 0xffff0000
        push 0x1
        push 0x0
        push 0x0
        push 0x42700000
        call dword ptr [set_view_params_4f9ce0]
        add esp, 0x18
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        mov dword ptr [esi + 0x10], 0x0
        mov dword ptr [esi + 0x94], 0x6
        jmp L_4be980
    L_4be869:
        cmp eax, 0x7
        jz L_4be873
        cmp eax, 0x8
        jnz L_4be88a
    L_4be873:
        test byte ptr [esi + 0x12c], 0x1
        jnz L_4be88a
        push ebp
        call dword ptr [c2m5_request_selected_volunteer_4bfc60]
        add esp, 0x4
        jmp L_4be980
    L_4be88a:
        cmp eax, 0xb
        jnz L_4be980
        test byte ptr [esi + 0x12c], 0x4
        jz L_4be980
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4be980
        call dword ptr [send_11b_49adc0]
        test eax, eax
        jz L_4be980
        mov edx, dword ptr [eax + 0x8]
        push 0x10000000
        push 0x1004000
        push edx
        call dword ptr [unit_count_flag_filter_497ba0]
        add esp, 0xc
        test eax, eax
        ja L_4be980
        push 0x56ef20
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x120]
        mov dword ptr [esi + 0x94], 0xc
        mov ecx, dword ptr [esi + 0x6c]
        push 0x0
        push eax
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x10
        mov dword ptr [esi + 0x90], eax
        mov dword ptr [esi + 0x40], 0x1
        call dword ptr [sound_stream_close_then_play_8_4f2350]
        push 0x571038
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea ebp, dword ptr [eax + 0xc]
        push ebp
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x14
        test edi, edi
        jz L_4be972
    L_4be94f:
        push 0x0
        push edi
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        push edi
        push ebp
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x18
        test edi, edi
        jnz L_4be94f
    L_4be972:
        mov dword ptr [esi + 0x48], 0xf
        mov dword ptr [esi + 0x10], 0x0
    L_4be980:
        mov eax, dword ptr [esi + 0x48]
        cmp eax, 0xf
        ja L_4bf485
        cmp eax, 0
        je L_4bf485
        cmp eax, 1
        je L_4be993
        cmp eax, 2
        je L_4bf485
        cmp eax, 3
        je L_4be9b3
        cmp eax, 4
        je L_4be9b3
        cmp eax, 5
        je L_4be9b3
        cmp eax, 6
        je L_4be9b3
        cmp eax, 7
        je L_4be9da
        cmp eax, 8
        je L_4bea11
        cmp eax, 9
        je L_4bea4a
        cmp eax, 10
        je L_4bea76
        cmp eax, 11
        je L_4be9b3
        cmp eax, 12
        je L_4be9b3
        cmp eax, 13
        je L_4beae1
        cmp eax, 14
        je L_4beaf9
        cmp eax, 15
        je L_4beb37
        int 3  // Sprungtabelle 0x4bf4c8 (16 Einträge), eax vorher geprüft
    L_4be993:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        mov dword ptr [esi + 0x48], 0x2
        jmp L_4bf485
    L_4be9b3:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        mov dword ptr [esi + 0x48], 0x2
        mov dword ptr [esi + 0x10], 0x0
        jmp L_4bf485
    L_4be9da:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c4e4]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        mov dword ptr [esi + 0x48], 0x2
        push 0x5711d4
        mov dword ptr [esi + 0x10], 0x0
        call dword ptr [bt_log]
        push esi
        call dword ptr [mission_create_warriors_bsw_4bf910]
        jmp L_4bf482
    L_4bea11:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        mov dword ptr [esi + 0x48], 0x9
        mov dword ptr [esi + 0x10], 0x0
        call dword ptr [send_b1e_via_5b7efc_4f9db0]
        push 0x5711bc
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4bf485
    L_4bea4a:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        mov dword ptr [esi + 0x48], 0xa
        mov dword ptr [esi + 0x10], 0x0
        push 0x571008
        jmp L_4bf477
    L_4bea76:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c4d8]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        mov edx, dword ptr [esi + 0xdc]
        mov dword ptr [esi + 0x48], 0xb
        mov dword ptr [esi + 0x10], 0x0
        mov eax, dword ptr [esi + 0x60]
        push 0x0
        push edx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov ecx, dword ptr [esi + 0x94]
        add esp, 0xc
        mov dword ptr [esi + 0x84], eax
        push 0x1
        push ecx
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        push 0x571198
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4bf485
    L_4beae1:
        mov edx, dword ptr [esp + 0x78]
        push 0x0
        push 0x0
        push 0x2
        push edx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4bf485
    L_4beaf9:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        push 0x0
        push 0x2
    L_4beb11:
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x10], 0x0
        add esp, 0x10
        mov dword ptr [esi + 0x48], 0x2
        jmp L_4bf485
    L_4beb37:
        fld dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c864]
        fnstsw ax
        test ah, 0x41
        jnz L_4bf485
        push 0x0
        push 0x1
        jmp L_4beb11
    L_4beb51:
        sub eax, 0x913
        jz L_4beb6c
        dec eax
        jnz L_4bf485
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4beb6c:
        test ebx, ebx
        jz L_4bf485
        test dword ptr [ebx + 0x18], 0x10000
        jz L_4beead
        mov eax, dword ptr [esp + 0x84]
        push 0x56ddb8
        lea edi, dword ptr [eax + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bebf7
        mov eax, dword ptr [esi + 0x20]
        test eax, eax
        jnz L_4beead
        mov ecx, dword ptr [esi + 0x54]
        push ebp
        push 0x0
        push ecx
        mov dword ptr [esi + 0x20], 0x1
        call dword ptr [table_instance_new_1f_51ba50]
        mov edx, dword ptr [esi + 0x94]
        add esp, 0xc
        mov dword ptr [esi + 0x78], eax
        push 0x1
        push edx
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        push 0x571178
        call dword ptr [bt_log]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4bebf7:
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4bec52
        mov eax, dword ptr [esi + 0x94]
        test eax, eax
        jnz L_4beead
        push 0x1
        push 0x1
        push 0x30a
        mov dword ptr [esi + 0x94], 0x1
        mov dword ptr [esi + 0x9c], 0x5
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4bec52:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4becc2
        cmp dword ptr [esi + 0x94], 0x2
        jnz L_4beead
        cmp dword ptr [esi + 0xac], ebx
        jnz L_4beead
        push 0x1
        push 0x3
        push 0x30a
        mov dword ptr [esi + 0x94], 0x3
        mov dword ptr [esi + 0x9c], 0x5
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        push 0x57115c
        call dword ptr [bt_log]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4becc2:
        push 0x56fc4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4beead
        mov eax, dword ptr [esi + 0x94]
        cmp eax, 0x4
        jnz L_4bed79
        cmp dword ptr [esi + 0xac], ebx
        jnz L_4bed79
        mov eax, dword ptr [esi + 0x138]
        mov dword ptr [esi + 0x94], 0x5
        push eax
        mov dword ptr [esi + 0x10], 0x0
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x144]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x8
        push 0x570ff0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov edx, dword ptr [esi + 0xdc]
        mov eax, dword ptr [esi + 0x5c]
        push 0x0
        push edx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov ecx, dword ptr [esi + 0xdc]
        mov dword ptr [esi + 0x80], eax
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [eax + 0x18]
        push 0x571128
        and edx, 0xef1fffff
        mov dword ptr [eax + 0x18], edx
        call dword ptr [bt_log]
        add esp, 0x1c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4bed79:
        cmp eax, 0x9
        jnz L_4beead
        test byte ptr [esi + 0x12c], 0x1
        jz L_4beead
        cmp ebx, dword ptr [esi + 0x114]
        jnz L_4beead
        push 0x0
        push 0x0
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x15c]
        mov dword ptr [esi + 0x94], 0xa
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        push 0x571104
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x216
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax + 0xc]
        push 0x0
        or ecx, 0x40
        mov dword ptr [esp + 0x68], 0xc47a0000
        mov dword ptr [eax + 0xc], ecx
        mov ebp, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [esp + 0x68]
        and ebp, 0xef1fffff
        push ecx
        push ebx
        mov dword ptr [ebx + 0x18], ebp
        mov dword ptr [esp + 0x74], 0xc1200000
        mov dword ptr [esp + 0x78], 0x0
        mov dword ptr [esp + 0x7c], 0x0
        mov dword ptr [esp + 0x80], 0x0
        mov dword ptr [esp + 0x84], 0x0
        mov dword ptr [esp + 0xa0], 0xffffffff
        call dword ptr [float_pair_step_4a5660]
        mov eax, dword ptr [ebx + 0x10]
        mov ecx, dword ptr [ebx + 0xcc]
        lea edx, dword ptr [esp + 0x70]
        push edx
        push eax
        push 0x219
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x120]
        mov eax, dword ptr [esi + 0xdc]
        mov ecx, dword ptr [esi + 0x64]
        add esp, 0x44
        push edx
        push eax
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov edx, dword ptr [esi + 0x94]
        add esp, 0xc
        mov dword ptr [esi + 0x88], eax
        push 0x1
        push edx
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        push 0x5710dc
        call dword ptr [bt_log]
        add esp, 0xc
    L_4beead:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4beeba:
        mov eax, dword ptr [esi + 0x12c]
        test al, 0x20
        jnz L_4bf485
        or al, 0x20
        mov dword ptr [esi + 0x12c], eax
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        push 0x1
        mov dword ptr [esi + 0x48], 0x1
        call dword ptr [send_126_244_4f0c30]
        add esp, 0x4
        jmp L_4bf485
    L_4beeeb:
        add eax, 0xfffff6ea
        cmp eax, 0x12
        ja L_4bf485
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4bf520]
        cmp ecx, 0
        je L_4bef08
        cmp ecx, 1
        je L_4bef1a
        cmp ecx, 2
        je L_4bef31
        cmp ecx, 3
        je L_4bf07a
        cmp ecx, 4
        je L_4bf0c2
        cmp ecx, 5
        je L_4bf485
        int 3  // Sprungtabelle 0x4bf508 (6 Einträge), ecx vorher geprüft
    L_4bef08:
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4bf485
    L_4bef1a:
        mov eax, dword ptr [esi + 0x44]
        test eax, eax
        jle L_4bef25
        dec eax
        mov dword ptr [esi + 0x44], eax
    L_4bef25:
        mov dword ptr [esi + 0x14], 0x0
        jmp L_4bf485
    L_4bef31:
        mov eax, dword ptr [esi + 0x94]
        mov dword ptr [esi + 0x160], edi
        cmp eax, 0x9
        mov ebp, 0x1
        jnz L_4befbc
        mov eax, dword ptr [esi + 0x110]
        test eax, eax
        jz L_4befbc
        push 0x571080
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x12c]
        mov edx, dword ptr [esi + 0xdc]
        and al, 0xfe
        push edx
        mov dword ptr [esi + 0x94], 0x7
        mov dword ptr [esi + 0x114], 0x0
        mov dword ptr [esi + 0x12c], eax
        call dword ptr [send_11a_49ad60]
        mov ebx, dword ptr [eax + 0x18]
        add esp, 0xc
        or ebx, 0x10e00000
        mov dword ptr [eax + 0x18], ebx
        mov eax, dword ptr [esi + 0x94]
        push ebp
        push eax
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4befbc:
        mov eax, dword ptr [esi + 0xdc]
        mov ebx, 0xe
        cmp edi, eax
        jnz L_4beff9
        mov eax, dword ptr [esi + 0x12c]
        push 0x319
        or al, 0x80
        mov dword ptr [esi + 0x12c], eax
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x10], 0x41200000
        add esp, 0x8
        mov dword ptr [esi + 0x3c], ebp
    L_4beff9:
        test byte ptr [esi + 0x12c], 0x10
        jz L_4bf485
        cmp dword ptr [esi + 0x94], 0xa
        jnc L_4bf485
        push 0x0
        push 0x0
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [eax + 0x8]
        push 0x10000000
        push 0x1004000
        push ecx
        call dword ptr [unit_count_flag_filter_497ba0]
        add esp, 0x1c
        cmp eax, 0x2
        ja L_4bf485
        push 0x318
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        mov eax, dword ptr [esi + 0x12c]
        add esp, 0x8
        or ah, 0x1
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x10], 0x40a00000
        mov dword ptr [esi + 0x12c], eax
        mov dword ptr [esi + 0x3c], ebp
        jmp L_4bf485
    L_4bf07a:
        cmp ebx, 0x15
        jnz L_4bf485
        cmp dword ptr [esi + 0xa8], edi
        jnz L_4bf092
        mov dword ptr [esi + 0x20], 0x1
    L_4bf092:
        mov eax, dword ptr [esi + 0x128]
        dec eax
        mov dword ptr [esi + 0x128], eax
        jnz L_4bf485
        push 0x1
        call dword ptr [dispatch_737_d15_4ae0e0]
        push 0x1
        call dword ptr [dispatch_738_then_723_4ae120]
        push 0x1
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0xc
        jmp L_4bf485
    L_4bf0c2:
        mov edx, dword ptr [esi + 0x68]
        push 0x0
        push 0x0
        push edx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x8c], eax
        mov dword ptr [esi + 0x94], 0xb
        jmp L_4bf485
    L_4bf0e7:
        mov esi, dword ptr [esi + 0x74]
        xor edx, edx
        cmp esi, edx
        jz L_4bf485
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x3c]
        rep stosd
        mov eax, dword ptr [esp + 0x84]
        mov ecx, dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x3c], eax
        lea eax, dword ptr [esp + 0x3c]
        push ecx
        push eax
        push edx
        push ebp
        push 0xf4
        mov dword ptr [esp + 0x54], esi
        mov dword ptr [esp + 0x5c], edx
        mov dword ptr [esp + 0x58], edx
        mov dword ptr [esp + 0x60], 0x11
        mov dword ptr [esp + 0x6c], ebx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4bf485
    L_4bf145:
        cmp eax, 0x93d
        ja L_4bf1d8
        jz L_4bf1ca
        add eax, 0xfffff6cb
        cmp eax, 0x7
        ja L_4bf485
        cmp eax, 0
        je L_4bf167
        cmp eax, 1
        je L_4bf485
        cmp eax, 2
        je L_4bf485
        cmp eax, 3
        je L_4bf485
        cmp eax, 4
        je L_4bf1be
        cmp eax, 5
        je L_4bf185
        cmp eax, 6
        je L_4bf198
        cmp eax, 7
        je L_4bf1b0
        int 3  // Sprungtabelle 0x4bf534 (8 Einträge), eax vorher geprüft
    L_4bf167:
        mov edx, dword ptr [esi + 0x15c]
        mov dword ptr [esi + 0x94], 0xa
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x4
        jmp L_4bf485
    L_4bf185:
        test ebx, ebx
        jnz L_4bf485
        mov dword ptr [esi + 0xa4], edi
        jmp L_4bf485
    L_4bf198:
        cmp dword ptr [edi + 0x1c], 0x15
        jnz L_4bf485
        mov eax, dword ptr [edi + 0x10]
        mov dword ptr [esi + 0xa8], eax
        jmp L_4bf485
    L_4bf1b0:
        mov eax, dword ptr [esi + 0xa4]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4bf1be:
        push esi
        push ebp
        call dword ptr [linked_flags_clear_4bfee0]
        jmp L_4bf482
    L_4bf1ca:
        mov eax, dword ptr [esi + 0xa8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4bf1d8:
        cmp eax, 0x940
        ja L_4bf2c1
        jz L_4bf219
        sub eax, 0x93e
        jz L_4bf201
        dec eax
        jnz L_4bf485
        mov eax, dword ptr [esi + 0xf8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x64
        ret
    L_4bf201:
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x102
        call dword ptr [sound_play_slot_plain_4f4870]
        jmp L_4bf482
    L_4bf219:
        test byte ptr [esi + 0x12c], 0x1
        jnz L_4bf485
        push edi
        mov dword ptr [esi + 0x110], edi
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        mov dword ptr [esi + 0x114], eax
        test eax, eax
        jz L_4bf485
        push 0x571020
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        mov dword ptr [esi + 0x94], 0x9
        push 0x1
        push 0x9
        push 0x30a
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov edx, dword ptr [esi + 0x12c]
        mov ecx, dword ptr [esi + 0x114]
        or edx, 0x1
        push 0x0
        mov dword ptr [esi + 0x12c], edx
        mov edx, dword ptr [ecx + 0xcc]
        push 0x0
        push 0x244
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0xa0]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [eax + 0x18]
        add esp, 0x1c
        and ecx, 0xefffffff
        mov dword ptr [eax + 0x18], ecx
        jmp L_4bf485
    L_4bf2c1:
        cmp eax, 0x941
        jz L_4bf472
        cmp eax, 0xc13
        jnz L_4bf485
        cmp ebx, dword ptr [esi + 0x68]
        jnz L_4bf2fe
        mov ecx, dword ptr [esi + 0x15c]
        push ecx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        mov eax, dword ptr [esi + 0x12c]
        add esp, 0x4
        or al, 0x4
        mov dword ptr [esi + 0x12c], eax
        jmp L_4bf485
    L_4bf2fe:
        cmp ebx, dword ptr [esi + 0x64]
        jnz L_4bf361
        mov edx, dword ptr [esi + 0x110]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4bf320
        mov dword ptr [eax + 0x84], 0xbf800000
    L_4bf320:
        mov eax, dword ptr [esi + 0xa0]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ebp, dword ptr [eax + 0x18]
        add esp, 0x4
        or ebp, 0x10000000
        push 0x1
        push 0xa
        mov dword ptr [eax + 0x18], ebp
        push 0x30a
        mov dword ptr [esi + 0x94], 0xa
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        jmp L_4bf482
    L_4bf361:
        cmp ebx, dword ptr [esi + 0x60]
        jnz L_4bf3db
        push 0x1
        push 0x7
        push 0x30a
        mov dword ptr [esi + 0x94], 0x7
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov ecx, dword ptr [esi + 0xdc]
        push ecx
        call dword ptr [send_11a_49ad60]
        or dword ptr [eax + 0x18], 0x10e00000
        call dword ptr [send_11b_49adc0]
        lea esi, dword ptr [eax + 0xc]
        push esi
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jz L_4bf3d1
    L_4bf3af:
        mov ecx, dword ptr [eax + 0x18]
        test ecx, 0x800000
        jz L_4bf3c3
        and ecx, 0xff7fffff
        mov dword ptr [eax + 0x18], ecx
    L_4bf3c3:
        push eax
        push esi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_4bf3af
    L_4bf3d1:
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4bf485
    L_4bf3db:
        cmp ebx, dword ptr [esi + 0x5c]
        jnz L_4bf414
        push 0x1
        push 0x5
        push 0x30a
        mov dword ptr [esi + 0x94], 0x5
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov dword ptr [esi + 0x48], 0x7
        add esp, 0x8
        mov dword ptr [esi + 0x10], 0x0
        jmp L_4bf485
    L_4bf414:
        cmp ebx, dword ptr [esi + 0x58]
        jnz L_4bf444
        mov edx, dword ptr [esi + 0x138]
        push edx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov eax, dword ptr [esi + 0x144]
        push eax
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov ecx, dword ptr [esi + 0x144]
        push 0x1
        push ecx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x10
        jmp L_4bf485
    L_4bf444:
        cmp ebx, dword ptr [esi + 0x50]
        jnz L_4bf485
        push 0x5710b8
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x570f90
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        mov dword ptr [esi + 0x74], 0x0
        jmp L_4bf485
    L_4bf472:
        push 0x570fc0
    L_4bf477:
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
    L_4bf482:
        add esp, 0x8
    L_4bf485:
        mov eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [esp + 0x84]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x94]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x88]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x88]
        push edx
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
RE_HOOK(0x4bdc00, fn_4bdc00, "83 ec 64 53 55 8b 6c 24 70");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_4b.cpp, table_register_21_4bff30).
// Ruft u. a. bt_log, timer_add_537610, scripted_sequence_load_51ad50, sub_402450; Texte "c2m7_start!",
// "Export/SSE/c2m7/c2m7_dropshi"; 4 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4bffa0
__declspec(naked) int __cdecl fn_4bffa0() {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0xa4
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xbc]
        cmp eax, 0x918
        push edi
        ja L_4c1869
        jz L_4c1861
        cmp eax, 0x913
        ja L_4c17af
        jz L_4c109d
        dec eax
        cmp eax, 0x7
        ja L_4c2082
        cmp eax, 0
        je L_4bffee
        cmp eax, 1
        je L_4c046a
        cmp eax, 2
        je L_4c2082
        cmp eax, 3
        je L_4c2082
        cmp eax, 4
        je L_4c2082
        cmp eax, 5
        je L_4c0509
        cmp eax, 6
        je L_4c2082
        cmp eax, 7
        je L_4c0518
        int 3  // Sprungtabelle 0x4c20c8 (8 Einträge), eax vorher geprüft
    L_4bffee:
        push 0x571b14
        call dword ptr [bt_log]
        mov ecx, 0xef
        xor eax, eax
        mov edi, esi
        mov ebp, 0x1
        rep stosd
        mov ecx, dword ptr [esp + 0xbc]
        xor ebx, ebx
        push ebp
        push ebx
        push ebp
        push ecx
        mov dword ptr [esi + 0x108], ebx
        call dword ptr [timer_add_537610]
        push 0x571af0
        mov dword ptr [esi], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571ad4
        mov dword ptr [esi + 0x20], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571ab8
        mov dword ptr [esi + 0x38], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a98
        mov dword ptr [esi + 0x3c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a78
        mov dword ptr [esi + 0x58], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a54
        mov dword ptr [esi + 0x5c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a30
        mov dword ptr [esi + 0x48], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a08
        mov dword ptr [esi + 0x4c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5719e0
        mov dword ptr [esi + 0x50], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5719c4
        mov dword ptr [esi + 0x54], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x3c
        lea edx, dword ptr [esp + 0x50]
        mov dword ptr [esi + 0x60], eax
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x50]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x50]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x50]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x50]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x50]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push esi
        call dword ptr [c2m7_num_zombies_4c2780]
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x40000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        mov dword ptr [esi + 0xac], ebp
        mov edx, dword ptr [esi + 0x20]
        push ebx
        push ebx
        push edx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x68], eax
        add esp, 0x28
        lea eax, dword ptr [esi + 0x310]
        mov ecx, 0x12
    L_4c0194:
        mov dword ptr [eax - 0x260], ebx
        mov dword ptr [eax], 0xffffffff
        mov dword ptr [eax + 0x48], 0xffffffff
        add eax, 0x4
        dec ecx
        jnz L_4c0194
        push ebp
        mov dword ptr [esi + 0x4], ebx
        push ebx
        mov dword ptr [esi + 0x100], ebx
        push 0x327
        mov dword ptr [esi + 0x104], ebx
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x10], ebx
        mov eax, dword ptr ds:[0x5d20fc]
        push ebx
        push 0x4d4c10
        push 0x5719bc
        push eax
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr ds:[0x5d20fc]
        add esp, 0x8
        push eax
        push ecx
        call dword ptr [list_foreach_others_48d950]
        mov edx, dword ptr ds:[0x5d20fc]
        add esp, 0x10
        push ebx
        push 0x4d4c10
        push 0x5719b4
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [list_foreach_others_48d950]
        add esp, 0x10
        call dword ptr [frame_stats_warmup]
        push ebx
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        cmp edi, ebx
        jz L_4c027f
        mov ecx, dword ptr [edi + 0x8]
        push ebx
        push 0x2
        push 0x27d
        push ecx
        push 0x87
        call dword ptr [send_127_49ad10]
        mov edx, dword ptr [edi + 0x8]
        push ebx
        push 0x2
        push 0x27d
        push edx
        push 0x88
        call dword ptr [send_127_49ad10]
        add esp, 0x28
    L_4c027f:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push ebx
        push ebx
        push ebx
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push ebx
        push ebx
        push 0xf
        push ebx
        push edi
        mov dword ptr [esi + 0x320], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x368], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd68
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push ebx
        push ebx
        push 0x6
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x50
        mov dword ptr [esi + 0x324], eax
        push ebx
        push 0xffffff00
        push 0x400
        push 0xf
        push ebx
        push edi
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x36c], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56dd50
        push edx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push ebx
        push edi
        push ebx
        push ebx
        push ebx
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffffff00
        push 0x400
        push 0xf
        push ebx
        push edi
        mov dword ptr [esi + 0x330], eax
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x4c
        mov dword ptr [esi + 0x378], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0x3b0], eax
        jz L_4c035f
        push ebx
        push ebp
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4c035f:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5719b4
        push ecx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        lea edx, dword ptr [esi + 0x2ec]
        mov ecx, eax
        push ebx
        push 0xffffff00
        push 0x400
        mov edi, dword ptr [ecx]
        push 0x11
        mov dword ptr [edx], edi
        push ebx
        mov edi, dword ptr [ecx + 0x4]
        push eax
        mov dword ptr [edx + 0x4], edi
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x384], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5719ac
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        lea ecx, dword ptr [esi + 0x2f8]
        push 0x5719a4
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        lea edx, dword ptr [esi + 0x304]
        push esi
        mov ecx, dword ptr [eax]
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x3ac], ebx
        mov dword ptr [edx + 0x8], eax
        call dword ptr [mission_setup_computer_bishop_4c2160]
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebx
        call dword ptr [dispatch_738_then_723_4ae120]
        add esp, 0x40
        push ebp
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xb4
        push ebx
        idiv ecx
        push ebx
        push 0x161e
        mov dword ptr [esi + 0x3a4], ebp
        mov dword ptr [esi + 0x3a8], ebx
        mov dword ptr [esp + 0x5c], edx
        fild dword ptr [esp + 0x5c]
        fadd dword ptr ds:[0x55c524]
        fstp dword ptr [esi + 0x3a0]
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4c2082
    L_4c046a:
        push 0x571994
        call dword ptr [bt_log]
        push 0x40000
        call dword ptr [sample_free_by_mask_4f4590]
        mov edx, dword ptr [esi + 0x128]
        push edx
        call dword ptr [send_11a_49ad60]
        xor ebx, ebx
        add esp, 0xc
        cmp eax, ebx
        jz L_4c04a8
        push ebx
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4c04a8:
        mov eax, dword ptr [esi + 0x130]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_4c04d0
        push ebx
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4c04d0:
        lea edi, dword ptr [esi + 0x1c]
        mov ebp, 0x12
    L_4c04d8:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4c04e9
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4c04e9:
        add edi, 0x4
        dec ebp
        jnz L_4c04d8
        mov eax, dword ptr [esi]
        cmp eax, ebx
        jz L_4c2082
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], ebx
        jmp L_4c2082
    L_4c0509:
        mov dword ptr [esi + 0xfc], 0x0
        jmp L_4c2082
    L_4c0518:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x3a8]
        fstp dword ptr [esi + 0x3a8]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x8]
        xor ebx, ebx
        mov ebp, 0x1
        fstp dword ptr [esi + 0x8]
        fld dword ptr [esi + 0x3a8]
        fcomp dword ptr [esi + 0x3a0]
        fnstsw ax
        test ah, 0x41
        jnz L_4c057c
        cmp dword ptr [esi + 0x3a4], ebp
        jnz L_4c057c
        push ebx
        push ebx
        push 0x161a
        mov dword ptr [esi + 0x3a4], ebx
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4c057c:
        mov eax, dword ptr [esi + 0x2e8]
        test al, 0x8
        jz L_4c083c
        test eax, 0x30000
        jnz L_4c083c
        test al, 0x40
        jnz L_4c083c
        mov ecx, dword ptr [esi + 0x124]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esp + 0x54], eax
        lea ecx, dword ptr [esi + 0x304]
        add eax, 0x20
        push ecx
        push eax
        call dword ptr [vec3_distance_53c990]
        fcomp dword ptr ds:[0x55c550]
        add esp, 0xc
        fnstsw ax
        test ah, 0x1
        jz L_4c083c
        push ebx
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ebp, eax
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x274
        call dword ptr [sound_play_slot_plain_4f4870]
        fld dword ptr [esi + 0x304]
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x28]
        push ebx
        rep stosd
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x308]
        fstp dword ptr [esp + 0x38]
        fld dword ptr [esi + 0x30c]
        fstp dword ptr [esp + 0x3c]
        mov dword ptr [esp + 0x58], eax
        mov dword ptr [esp + 0x5c], 0x3f800000
        mov dword ptr [esp + 0x60], eax
        mov dword ptr [esp + 0x40], eax
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x50], ebx
        mov edx, dword ptr [ebp + 0x8]
        lea ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [ebp + 0xc]
        push ecx
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x58], 0x1
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x30], 0xe
        mov dword ptr [esp + 0x68], ebx
        mov dword ptr [esp + 0x6c], ebx
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [ecx + 0x7c]
        and dl, 0x7f
        mov dword ptr [ecx + 0x7c], edx
        mov ecx, dword ptr [eax + 0xc4]
        mov edi, dword ptr [ecx + 0x7c]
        or edi, 0x8
        mov dword ptr [ecx + 0x7c], edi
        mov eax, dword ptr [eax + 0x10]
        push eax
        mov dword ptr [esi + 0x128], eax
        call dword ptr [send_11a_49ad60]
        fld dword ptr [esi + 0x304]
        fadd dword ptr ds:[0x55c3ec]
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x34]
        rep stosd
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 0x308]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x30c]
        fstp dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x60], eax
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], eax
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x58], ebx
        mov edx, dword ptr [ebp + 0x8]
        mov ebp, 0x1
        mov dword ptr [esp + 0x38], edx
        mov dword ptr [esp + 0x5c], ebp
        lea eax, dword ptr [esp + 0x34]
        push ebx
        push eax
        mov dword ptr [esp + 0x3c], 0xd
        call dword ptr [dispatch_113_49ade0]
        mov edx, dword ptr [esi + 0x60]
        mov ecx, dword ptr [eax + 0x10]
        push ebx
        push ebx
        push edx
        mov dword ptr [esi + 0x130], ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0xa8], eax
        mov eax, dword ptr [esi + 0x60]
        push 0x57198c
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [esi + 0x128]
        add esp, 0x40
        mov edi, eax
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [edi + 0x40]
        push 0x571974
        and edx, 0xfffffffc
        mov dword ptr [edi + 0x90], eax
        or edx, 0x4
        mov dword ptr [edi + 0x40], edx
        call dword ptr [bt_log]
        lea eax, dword ptr [esp + 0x18]
        push 0x5649e8
        push eax
        mov dword ptr [esp + 0x44], ebp
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [crt_sprintf]
        mov edx, dword ptr [edi + 0x90]
        lea ecx, dword ptr [esp + 0x20]
        push ebx
        push ecx
        mov eax, dword ptr [edx + 0xcc]
        push 0x318
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x60]
        push 0x571964
        push ecx
        call dword ptr [table_entry_by_name_51bb70]
        mov edx, dword ptr [esi + 0x130]
        mov edi, eax
        push edx
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [edi + 0x40]
        push 0x571950
        and ecx, 0xfffffffc
        mov dword ptr [edi + 0x90], eax
        or ecx, 0x4
        mov dword ptr [edi + 0x40], ecx
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x60]
        push 0x571948
        push edx
        call dword ptr [table_entry_by_name_51bb70]
        mov ebp, dword ptr [esp + 0x88]
        mov edi, eax
        mov eax, dword ptr [ebp + 0x10]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [ebp + 0x10]
        push 0x571934
        mov dword ptr [esi + 0x138], ecx
        mov edx, dword ptr [edi + 0x40]
        and edx, 0xfffffffc
        mov dword ptr [edi + 0x90], eax
        or edx, 0x4
        mov dword ptr [edi + 0x40], edx
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x40
        or al, 0x40
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x2e8], eax
        mov ebp, 0x1
    L_4c083c:
        mov ecx, dword ptr [esi + 0x2e8]
        test ecx, 0x2000000
        jz L_4c0986
        test ecx, 0x4000000
        jnz L_4c0986
        fld dword ptr ds:[0x55c3ec]
        fcomp dword ptr [esi + 0x4]
        fnstsw ax
        test ah, 0x1
        jz L_4c0986
        or ecx, 0x4000000
        mov dword ptr [esi + 0x2e8], ecx
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x274
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        push ebx
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, eax
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x20]
        rep stosd
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x34], eax
        mov dword ptr [esp + 0x38], eax
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x44], ebx
        mov eax, dword ptr [edx + 0x8]
        lea ecx, dword ptr [esp + 0x20]
        add edx, 0xc
        push ebx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        mov dword ptr [esp + 0x50], ebp
        mov dword ptr [esp + 0x48], edx
        mov dword ptr [esp + 0x28], 0xf
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x64], ebx
        mov dword ptr [esp + 0x30], 0x448cf666
        mov dword ptr [esp + 0x34], 0x4355e666
        mov dword ptr [esp + 0x38], 0x41380000
        call dword ptr [dispatch_113_49ade0]
        lea edx, dword ptr [esp + 0x28]
        push ebx
        push edx
        mov dword ptr [esp + 0x38], 0x448d7666
        mov dword ptr [esp + 0x3c], 0x4367e666
        mov dword ptr [esp + 0x40], 0x41280000
        call dword ptr [dispatch_113_49ade0]
        lea eax, dword ptr [esp + 0x30]
        push ebx
        push eax
        mov dword ptr [esp + 0x40], 0x448e5666
        mov dword ptr [esp + 0x44], 0x437de666
        mov dword ptr [esp + 0x48], 0x41280000
        call dword ptr [dispatch_113_49ade0]
        lea ecx, dword ptr [esp + 0x38]
        push ebx
        push ecx
        mov dword ptr [esp + 0x48], 0x44921666
        mov dword ptr [esp + 0x4c], 0x437de666
        mov dword ptr [esp + 0x50], 0x41380000
        call dword ptr [dispatch_113_49ade0]
        add esp, 0x30
    L_4c0986:
        test dword ptr [esi + 0x2e8], 0x80000
        jz L_4c09e5
        fld dword ptr [esi + 0x4]
        fcomp dword ptr [esi + 0x3b8]
        fnstsw ax
        test ah, 0x41
        jnz L_4c09e5
        cmp dword ptr [esi + 0x3b4], ebp
        jnz L_4c09d2
        mov edx, dword ptr [esi + 0x124]
        mov ebp, dword ptr [esp + 0xb8]
        push 0x41b00000
        push edx
        push ebp
        mov dword ptr [esi + 0x3b4], 0x64
        call dword ptr [units_flag_800000_dispatch_4f3840]
        add esp, 0xc
        jmp L_4c09d9
    L_4c09d2:
        mov ebp, dword ptr [esp + 0xb8]
    L_4c09d9:
        and dword ptr [esi + 0x2e8], 0xfff7ffff
        jmp L_4c09ec
    L_4c09e5:
        mov ebp, dword ptr [esp + 0xb8]
    L_4c09ec:
        mov ecx, dword ptr [esi + 0x2e8]
        mov edi, 0x2
        test ecx, 0x200000
        jz L_4c0a6e
        test ecx, 0x400000
        jnz L_4c0a6e
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0a6e
        or ecx, 0x400000
        push ebx
        push esi
        mov dword ptr [esi + 0x2e8], ecx
        call dword ptr [c2m7_possess_bishop_4c2aa0]
        add esp, 0x8
        push 0x5715c8
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x124]
        push 0x41a00000
        push eax
        push ebp
        call dword ptr [units_flag_800000_dispatch_4f3840]
        mov ecx, dword ptr [esi + 0x380]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov dword ptr [esi + 0x104], edi
        add esp, 0x18
        mov dword ptr [esi + 0x100], 0x14
    L_4c0a6e:
        mov eax, dword ptr [esi + 0x2e8]
        test al, 0x8
        jz L_4c0c1e
        test eax, 0x30000
        jnz L_4c0c1e
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c868]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0c1e
        push 0x571540
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        push 0x571908
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        push 0x5718f8
        or eax, 0x10100
        mov dword ptr [esi + 0x2e8], eax
        call dword ptr [bt_log]
        add esp, 0x10
        push ebx
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        fld dword ptr [esi + 0x304]
        mov edx, eax
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x84]
        rep stosd
        fstp dword ptr [esp + 0x8c]
        fld dword ptr [esi + 0x308]
        fstp dword ptr [esp + 0x90]
        fld dword ptr [esi + 0x30c]
        fstp dword ptr [esp + 0x94]
        mov dword ptr [esp + 0xb0], eax
        mov dword ptr [esp + 0xb4], 0x3f800000
        mov dword ptr [esp + 0xb8], eax
        mov dword ptr [esp + 0x98], eax
        mov dword ptr [esp + 0x9c], eax
        mov dword ptr [esp + 0xa0], eax
        mov dword ptr [esp + 0xa8], ebx
        mov eax, dword ptr [edx + 0x8]
        lea ecx, dword ptr [esp + 0x84]
        add edx, 0xc
        push ebx
        push ecx
        mov dword ptr [esp + 0x90], eax
        mov dword ptr [esp + 0xb4], 0x1
        mov dword ptr [esp + 0xac], edx
        mov dword ptr [esp + 0x8c], 0xe
        mov dword ptr [esp + 0xc4], ebx
        mov dword ptr [esp + 0xc8], ebx
        call dword ptr [dispatch_113_49ade0]
        mov eax, dword ptr [eax + 0x10]
        push eax
        mov dword ptr [esi + 0x128], eax
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [esi + 0x128]
        mov edi, eax
        mov eax, dword ptr [esi + 0x3c]
        push ebp
        push edx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        lea ecx, dword ptr [esp + 0x38]
        push 0x564a18
        push ecx
        mov dword ptr [esi + 0x84], eax
        mov dword ptr [esp + 0x64], 0x1
        mov dword ptr [esp + 0x60], 0x3f800000
        call dword ptr [crt_sprintf]
        mov eax, dword ptr [edi + 0xcc]
        lea edx, dword ptr [esp + 0x40]
        push ebx
        push edx
        push 0x318
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x330]
        add esp, 0x40
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x378]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x8
        mov edi, 0x2
    L_4c0c1e:
        mov eax, dword ptr [esi + 0x100]
        dec eax
        cmp eax, 0x13
        ja L_4c0fd7
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4c210c]
        cmp ecx, 0
        je L_4c0c3d
        cmp ecx, 1
        je L_4c0d35
        cmp ecx, 2
        je L_4c0dd3
        cmp ecx, 3
        je L_4c0f56
        cmp ecx, 4
        je L_4c0f86
        cmp ecx, 5
        je L_4c0f94
        cmp ecx, 6
        je L_4c0fa8
        cmp ecx, 7
        je L_4c0c94
        cmp ecx, 8
        je L_4c0fd7
        int 3  // Sprungtabelle 0x4c20e8 (9 Einträge), ecx vorher geprüft
    L_4c0c3d:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0c53
        mov dword ptr [esi + 0x100], edi
    L_4c0c53:
        cmp dword ptr [esi + 0xfc], ebx
        jnz L_4c0fd7
        test byte ptr [esi + 0x2e8], 0x1
        jnz L_4c0fd7
        push 0x5718c8
        call dword ptr [bt_log]
        push ebx
        push 0x4
        call dword ptr [send_b27_then_b1c_4f9e80]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0xc
        or al, 0x1
        mov dword ptr [esi + 0x2e8], eax
        jmp L_4c0fd7
    L_4c0c94:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4c0fd7
        call dword ptr [send_11b_49adc0]
        mov edi, eax
        cmp edi, ebx
        jz L_4c0fd7
        mov edx, dword ptr [edi + 0x8]
        push 0x10000000
        push 0x1004000
        push edx
        call dword ptr [unit_count_flag_filter_497ba0]
        mov eax, dword ptr [edi + 0x8]
        push 0x10000000
        push 0x1004000
        push eax
        call dword ptr [unit_count_flag_filter_497ba0]
        add esp, 0x18
        test eax, eax
        ja L_4c0fd7
        cmp dword ptr [esi + 0x10], ebx
        jnz L_4c0fd7
        push 0x56ef20
        call dword ptr [bt_log]
        call dword ptr [global_5b7e84_get]
        mov ecx, dword ptr [esi + 0x5c]
        push ebx
        push ebx
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x10
        mov dword ptr [esi + 0x10], 0x1
        mov dword ptr [esi + 0xa4], eax
        mov dword ptr [esi + 0x100], 0x2
        call dword ptr [sound_stream_close_then_play_8_4f2350]
        mov dword ptr [esi + 0x100], 0xf
        mov dword ptr [esi + 0x4], ebx
        jmp L_4c0fd7
    L_4c0d35:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c71c]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0fd7
        push ebx
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea ebp, dword ptr [eax + 0xc]
        push ebp
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x14
        cmp edi, ebx
        jz L_4c0dcb
    L_4c0d71:
        cmp dword ptr [edi + 0x1c], 0x22
        jnz L_4c0dbb
        mov edx, dword ptr [edi + 0xcc]
        push ebx
        push ebx
        push 0x34e
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x2
        jnz L_4c0dbb
        mov eax, dword ptr [edi + 0xcc]
        push ebx
        push ebx
        push 0x344
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0xcc]
        push ebx
        push ebx
        push 0x342
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4c0dbb:
        push edi
        push ebp
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        cmp edi, ebx
        jnz L_4c0d71
    L_4c0dcb:
        mov dword ptr [esi + 0x4], ebx
        jmp L_4c0fd7
    L_4c0dd3:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c43c]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0fd7
        mov eax, dword ptr [esi + 0x2e8]
        test ah, 0x58
        jnz L_4c0fd7
        or ah, 0x8
        mov dword ptr [esi + 0x100], 0x9
        push 0x5715e0
        mov dword ptr [esi + 0x2e8], eax
        mov dword ptr [esi + 0x4], ebx
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push 0x1
        push 0x32a
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov edx, dword ptr ds:[0x5d20fc]
        add esp, 0x8
        push ebx
        push 0x4b6690
        push 0x5719bc
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        push eax
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [list_foreach_others_48d950]
        mov ecx, dword ptr ds:[0x5d20fc]
        add esp, 0x10
        push ebx
        push 0x4b6690
        push 0x5719b4
        push ecx
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr ds:[0x5d20fc]
        add esp, 0x8
        push eax
        push edx
        call dword ptr [list_foreach_others_48d950]
        add esp, 0x10
        lea edi, dword ptr [esi + 0x10c]
        mov ebp, 0x5
    L_4c0e95:
        mov eax, dword ptr [edi]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_4c0eab
        or dword ptr [eax + 0x18], 0x600000
    L_4c0eab:
        add edi, 0x4
        dec ebp
        jnz L_4c0e95
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5719b4
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        mov edi, eax
        push ebx
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [eax + 0x8]
        push ebx
        push edi
        push 0x317
        push edx
        push 0x14
        call dword ptr [send_127_49ad10]
        add esp, 0x24
        mov edi, 0x1
        mov ebp, 0x4
    L_4c0efc:
        push edi
        push 0x5718bc
        lea eax, dword ptr [esp + 0x18]
        push 0x5718b4
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push ecx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [tree_find_by_key_field_ec_54a410]
        add esp, 0x8
        cmp eax, ebx
        jz L_4c0f2e
        or dword ptr [eax + 0x20], ebp
    L_4c0f2e:
        inc edi
        cmp edi, 0x1b
        jle L_4c0efc
        mov edx, dword ptr [esi + 0x384]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x384]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0xc
        jmp L_4c0fd7
    L_4c0f56:
        mov eax, dword ptr [esi + 0x2e8]
        test ah, 0x10
        jz L_4c0fd7
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c43c]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0fd7
        push esi
        call dword ptr [scientists_boat_create_clear_flags_4c2b30]
        add esp, 0x4
        mov dword ptr [esi + 0x100], 0x5
        jmp L_4c0fd7
    L_4c0f86:
        push ebx
        push ebx
        push edi
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4c0fd7
    L_4c0f94:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0fd7
        push ebx
        push edi
        jmp L_4c0fbb
    L_4c0fa8:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4c0fd7
        push ebx
        push 0x1
    L_4c0fbb:
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x4], ebx
        add esp, 0x10
        mov dword ptr [esi + 0x100], edi
    L_4c0fd7:
        mov eax, dword ptr [esi + 0x2e8]
        test al, 0x40
        jz L_4c2082
        test eax, 0x10000
        jnz L_4c2082
        test eax, 0x20000
        jnz L_4c1049
        mov ecx, dword ptr [esi + 0x330]
        or eax, 0x20000
        push ecx
        mov dword ptr [esi + 0x2e8], eax
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x378]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov eax, dword ptr [esi + 0x124]
        mov ecx, dword ptr [esp + 0xc0]
        push 0x420c0000
        push eax
        push ecx
        call dword ptr [units_flag_800000_dispatch_4f3840]
        add esp, 0x14
        push 0x571588
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
    L_4c1049:
        mov eax, dword ptr [esi + 0x2e8]
        mov edi, 0x40000
        test eax, edi
        jnz L_4c2082
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c43c]
        fnstsw ax
        test ah, 0x41
        jnz L_4c2082
        mov edx, dword ptr [esi + 0x138]
        push 0x1
        push edx
        push esi
        call dword ptr [c2m7_possess_toggle_4c2a20]
        push 0x1
        push esi
        call dword ptr [c2m7_possess_bishop_4c2aa0]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x14
        or eax, edi
        mov dword ptr [esi + 0x2e8], eax
        jmp L_4c2082
    L_4c109d:
        mov eax, dword ptr [esp + 0xc8]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4c2082
        mov eax, dword ptr [esp + 0xc4]
        push 0x56dd50
        lea edi, dword ptr [eax + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        mov ebp, dword ptr [esp + 0xd0]
        add esp, 0x8
        test dword ptr [ebp + 0x18], 0x10000
        jz L_4c179f
        push 0x5718b0
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c1155
        mov eax, dword ptr [esi + 0x2e8]
        test al, 0x4
        jz L_4c179f
        test ah, 0x8
        jz L_4c179f
        test ah, 0x50
        jnz L_4c179f
        or ah, 0x10
        push 0x571608
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x2e8], eax
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr [esi + 0x36c]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [esi + 0x36c]
        push 0x1
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x14
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    L_4c1155:
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c1234
        mov eax, dword ptr [esi + 0x2e8]
        test al, 0x4
        jnz L_4c179f
        test al, 0x2
        jz L_4c179f
        push 0x57188c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x36c]
        push eax
        call dword ptr [list_entry_clear_flag20_4f9c90]
        mov ecx, dword ptr [esi + 0x36c]
        push ebx
        push ecx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        push 0x1
        push 0x4
        call dword ptr [send_b27_then_b1c_4f9e80]
        add esp, 0x18
        push 0x571510
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov dword ptr [esi + 0x100], 0x8
        push 0x1
        mov dword ptr [esi + 0x4], ebx
        call dword ptr [dispatch_738_then_723_4ae120]
        mov edx, dword ptr [esi + 0x320]
        push edx
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr [esi + 0x368]
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        mov ecx, dword ptr [esi + 0x2e8]
        or ecx, 0x4
        mov dword ptr [esi + 0x2e8], ecx
        mov ecx, dword ptr [esi + 0x324]
        push ecx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov edx, dword ptr [esi + 0x36c]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x36c]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x24
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    L_4c1234:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c12fd
        mov eax, dword ptr [esi + 0x2e8]
        test al, 0x8
        jnz L_4c179f
        test al, 0x4
        jz L_4c179f
        push 0x571864
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x1
        push 0x32b
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        push 0x571528
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr [esi + 0x324]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x36c]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov eax, dword ptr [esi + 0x378]
        push eax
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov ecx, dword ptr [esi + 0x378]
        push 0x1
        push ecx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        mov ecx, dword ptr [esi + 0x2e8]
        mov dword ptr [esi + 0x4], ebx
        mov edx, dword ptr [esi + 0x50]
        push ebx
        or ecx, 0x8
        push ebx
        push edx
        mov dword ptr [esi + 0x2e8], ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x98], eax
        add esp, 0x28
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    L_4c12fd:
        push 0x56fc4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c13c0
        test byte ptr [esi + 0x2e8], 0x10
        jnz L_4c179f
        push 0x571838
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x120]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        lea ecx, dword ptr [edi + 0x20]
        push ecx
        push 0x13b
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [edi + 0xcc]
        push ebx
        push ebx
        push 0x1c17
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x571830
        push eax
        call dword ptr [node_foreach_others_set_flag31_4f15d0]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x28
        or al, 0x10
        mov edi, 0x5
        mov dword ptr [esi + 0x2e8], eax
        add esi, 0x150
    L_4c1385:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_4c13aa
        mov edx, dword ptr [eax + 0xcc]
        push ebx
        push ebx
        push 0x360
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4c13aa:
        add esi, 0x4
        dec edi
        jnz L_4c1385
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    L_4c13c0:
        push 0x570d4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c1410
        mov al, byte ptr [esi + 0x2e8]
        mov ebx, 0x20
        test al, bl
        jnz L_4c179f
        push 0x5717f8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x4
        or eax, ebx
        mov dword ptr [esi + 0x2e8], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    L_4c1410:
        push 0x5717f0
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c16ce
        mov eax, dword ptr [esi + 0x2e8]
        test al, 0x8
        jz L_4c179f
        test eax, 0x30000
        jnz L_4c179f
        test al, 0x40
        jnz L_4c179f
        mov eax, dword ptr [ebp + 0x10]
        mov ecx, dword ptr [esi + 0x124]
        cmp eax, ecx
        jnz L_4c179f
        push ebx
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ebp, eax
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x274
        call dword ptr [sound_play_slot_plain_4f4870]
        fld dword ptr [esi + 0x304]
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x28]
        lea edx, dword ptr [ebp + 0xc]
        rep stosd
        fstp dword ptr [esp + 0x30]
        fld dword ptr [esi + 0x308]
        fstp dword ptr [esp + 0x34]
        fld dword ptr [esi + 0x30c]
        fstp dword ptr [esp + 0x38]
        mov dword ptr [esp + 0x54], eax
        mov dword ptr [esp + 0x5c], eax
        mov dword ptr [esp + 0x3c], eax
        mov dword ptr [esp + 0x40], eax
        mov dword ptr [esp + 0x44], eax
        mov dword ptr [esp + 0x58], 0x3f800000
        mov dword ptr [esp + 0x4c], ebx
        mov ecx, dword ptr [ebp + 0x8]
        lea eax, dword ptr [esp + 0x28]
        push ebx
        push eax
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x58], 0x1
        mov dword ptr [esp + 0x50], edx
        mov dword ptr [esp + 0x30], 0xe
        mov dword ptr [esp + 0x68], ebx
        mov dword ptr [esp + 0x6c], ebx
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [eax + 0xc4]
        mov edx, dword ptr [ecx + 0x7c]
        and dl, 0x7f
        mov dword ptr [ecx + 0x7c], edx
        mov ecx, dword ptr [eax + 0xc4]
        mov edi, dword ptr [ecx + 0x7c]
        or edi, 0x8
        mov dword ptr [ecx + 0x7c], edi
        mov eax, dword ptr [eax + 0x10]
        push eax
        mov dword ptr [esi + 0x128], eax
        call dword ptr [send_11a_49ad60]
        fld dword ptr [esi + 0x304]
        fadd dword ptr ds:[0x55c3ec]
        mov ecx, 0x10
        xor eax, eax
        lea edi, dword ptr [esp + 0x34]
        rep stosd
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 0x308]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x30c]
        fstp dword ptr [esp + 0x44]
        mov dword ptr [esp + 0x60], eax
        mov dword ptr [esp + 0x64], 0x3f800000
        mov dword ptr [esp + 0x68], eax
        mov dword ptr [esp + 0x48], eax
        mov dword ptr [esp + 0x4c], eax
        mov dword ptr [esp + 0x50], eax
        mov dword ptr [esp + 0x58], ebx
        mov ecx, dword ptr [ebp + 0x8]
        mov ebp, 0x1
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [esp + 0x5c], ebp
        lea edx, dword ptr [esp + 0x34]
        push ebx
        push edx
        mov dword ptr [esp + 0x3c], 0xd
        call dword ptr [dispatch_113_49ade0]
        mov ecx, dword ptr [esi + 0x60]
        mov eax, dword ptr [eax + 0x10]
        push ebx
        push ebx
        push ecx
        mov dword ptr [esi + 0x130], eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov edx, dword ptr [esi + 0x60]
        push 0x57198c
        push edx
        mov dword ptr [esi + 0xa8], eax
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x40
        mov edi, eax
        mov eax, dword ptr [esi + 0x128]
        push eax
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [edi + 0x40]
        push 0x571974
        and ecx, 0xfffffffc
        mov dword ptr [edi + 0x90], eax
        or ecx, 0x4
        mov dword ptr [edi + 0x40], ecx
        call dword ptr [bt_log]
        lea edx, dword ptr [esp + 0x18]
        push 0x5649e8
        push edx
        mov dword ptr [esp + 0x44], ebp
        mov dword ptr [esp + 0x40], 0x3f800000
        call dword ptr [crt_sprintf]
        mov ecx, dword ptr [edi + 0x90]
        lea eax, dword ptr [esp + 0x20]
        push ebx
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x318
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x60]
        push 0x571964
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ecx, dword ptr [esi + 0x130]
        mov edi, eax
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [edi + 0x40]
        push 0x571950
        and edx, 0xfffffffc
        mov dword ptr [edi + 0x90], eax
        or edx, 0x4
        mov dword ptr [edi + 0x40], edx
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x60]
        push 0x571948
        push eax
        call dword ptr [table_entry_by_name_51bb70]
        mov ebp, dword ptr [esp + 0x100]
        mov edi, eax
        mov ecx, dword ptr [ebp + 0x10]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [ebp + 0x10]
        push 0x571934
        mov dword ptr [esi + 0x138], edx
        mov ecx, dword ptr [edi + 0x40]
        and ecx, 0xfffffffc
        mov dword ptr [edi + 0x90], eax
        or ecx, 0x4
        mov dword ptr [edi + 0x40], ecx
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x40
        or al, 0x40
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x2e8], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    L_4c16ce:
        push 0x5717ec
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4c179f
        push 0x564780
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c179f
        mov eax, dword ptr [ebp + 0x1c]
        xor edi, edi
        cmp eax, 0x8c
        jz L_4c1711
        cmp eax, 0x8d
        jnz L_4c179f
    L_4c1711:
        lea eax, dword ptr [esi + 0x10c]
        mov edx, 0x5
    L_4c171c:
        mov ecx, dword ptr [eax]
        cmp ecx, -0x1
        jnz L_4c1724
        inc edi
    L_4c1724:
        cmp dword ptr [ebp + 0x10], ecx
        jnz L_4c1730
        mov dword ptr [eax], 0xffffffff
        inc edi
    L_4c1730:
        add eax, 0x4
        dec edx
        jnz L_4c171c
        push ebx
        push ebp
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        mov edx, dword ptr [esi + 0x2e8]
        add esp, 0x10
        or edx, 0x1000000
        cmp edi, 0x5
        mov dword ptr [esi + 0x2e8], edx
        mov eax, edx
        jl L_4c179f
        test ah, 0x40
        jnz L_4c179f
        or ah, 0x40
        mov dword ptr [esi + 0x2e8], eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_default_ac_4b1650]
        push esi
        call dword ptr [scientists_boat_create_4c2bc0]
        add esp, 0x8
        push 0x1
        push ebx
        push 0x327
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4c179f:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    L_4c17af:
        add eax, 0xfffff6ec
        cmp eax, 0x3
        ja L_4c2082
        cmp eax, 0
        je L_4c179f
        cmp eax, 1
        je L_4c17c4
        cmp eax, 2
        je L_4c184f
        cmp eax, 3
        je L_4c182e
        int 3  // Sprungtabelle 0x4c2120 (4 Einträge), eax vorher geprüft
    L_4c17c4:
        test byte ptr [esi + 0x2e8], 0x1
        jnz L_4c2082
        push 0x571448
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov edx, dword ptr [esi + 0x134]
        mov eax, dword ptr [esp + 0xc0]
        push 0x41700000
        push edx
        push eax
        call dword ptr [units_flag_800000_dispatch_4f3840]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x14
        or eax, 0x80001
        mov dword ptr [esi + 0x3b8], 0x41700000
        mov dword ptr [esi + 0x3b4], 0x1
        mov dword ptr [esi + 0x4], 0x0
        mov dword ptr [esi + 0x2e8], eax
        jmp L_4c2082
    L_4c182e:
        push 0x5717cc
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x4
        or ah, 0x4
        mov dword ptr [esi + 0x2e8], eax
        jmp L_4c2082
    L_4c184f:
        push 0x5717b0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4c2082
    L_4c1861:
        inc dword ptr [esi + 0x14]
        jmp L_4c2082
    L_4c1869:
        cmp eax, 0x935
        ja L_4c1ddf
        jz L_4c1da8
        add eax, 0xfffff6e6
        cmp eax, 0x12
        ja L_4c2082
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4c2144]
        cmp ecx, 0
        je L_4c1a22
        cmp ecx, 1
        je L_4c1897
        cmp ecx, 2
        je L_4c1d8d
        cmp ecx, 3
        je L_4c1cc6
        cmp ecx, 4
        je L_4c2082
        int 3  // Sprungtabelle 0x4c2130 (5 Einträge), ecx vorher geprüft
    L_4c1897:
        mov edi, dword ptr [esp + 0xc4]
        push edi
        push 0x571798
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x8
        test ah, 0x1
        jnz L_4c18db
        cmp edi, dword ptr [esi + 0x128]
        jnz L_4c18db
        push 0x571780
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x4
        or ah, 0x1
        mov dword ptr [esi + 0x2e8], eax
    L_4c18db:
        mov eax, dword ptr [esi + 0x2e8]
        mov ebp, 0x100000
        test eax, ebp
        jnz L_4c190d
        cmp edi, dword ptr [esi + 0x130]
        jnz L_4c190d
        push 0x57176c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x4
        or eax, ebp
        mov dword ptr [esi + 0x2e8], eax
    L_4c190d:
        mov eax, dword ptr [esi + 0x2e8]
        xor ebx, ebx
        test eax, ebp
        jz L_4c195f
        test ah, 0x1
        jz L_4c195f
        test eax, 0x810000
        jnz L_4c195f
        push ebx
        push ebx
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x54]
        push ebx
        push ebx
        push edx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x9c], eax
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x1c
        or eax, 0xa00000
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x2e8], eax
    L_4c195f:
        mov edi, dword ptr [esp + 0xc4]
        lea ebp, dword ptr [esi + 0x150]
        xor edx, edx
        xor eax, eax
        mov ecx, ebp
    L_4c1972:
        cmp edx, ebx
        jnz L_4c1988
        cmp edi, dword ptr [ecx]
        jnz L_4c197f
        mov edx, 0x1
    L_4c197f:
        inc eax
        add ecx, 0x4
        cmp eax, 0x5
        jl L_4c1972
    L_4c1988:
        cmp edx, 0x1
        jnz L_4c2082
        push 0x571838
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x120]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        lea ecx, dword ptr [edi + 0x20]
        push ecx
        push 0x13b
        call dword ptr [sound_play_slot_plain_4f4870]
        mov edx, dword ptr [edi + 0xcc]
        push ebx
        push ebx
        push 0x1c17
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x571830
        push eax
        call dword ptr [node_foreach_others_set_flag31_4f15d0]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x28
        or al, 0x10
        mov edi, 0x5
        mov dword ptr [esi + 0x2e8], eax
        mov esi, ebp
    L_4c19f2:
        mov ecx, dword ptr [esi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_4c1a17
        mov edx, dword ptr [eax + 0xcc]
        push ebx
        push ebx
        push 0x360
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4c1a17:
        add esi, 0x4
        dec edi
        jnz L_4c19f2
        jmp L_4c2082
    L_4c1a22:
        mov edi, dword ptr [esp + 0xc4]
        mov eax, dword ptr [esi + 0x124]
        xor ebx, ebx
        xor ebp, ebp
        cmp edi, eax
        jnz L_4c1a93
        push 0x571754
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x4
        test ah, 0x2
        jnz L_4c1a93
        push 0x571714
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x2e8]
        push 0x319
        or ch, 0x80
        mov dword ptr [esi + 0x2e8], ecx
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        mov dword ptr [esi + 0x100], 0xe
        mov dword ptr [esi + 0x4], 0x41200000
        add esp, 0xc
        mov dword ptr [esi + 0xc], 0x1
    L_4c1a93:
        test byte ptr [esi + 0x2e8], 0x2
        jnz L_4c1be0
        push edi
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebx
        jz L_4c1be0
        test byte ptr [esi + 0x2e8], 0x2
        jnz L_4c1be0
        mov ecx, dword ptr [eax + 0x1c]
        cmp ecx, 0x87
        jz L_4c1ae5
        cmp ecx, 0x88
        jz L_4c1ae5
        cmp ecx, 0x89
        jz L_4c1ae5
        cmp ecx, 0x8a
        jnz L_4c1be0
    L_4c1ae5:
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr [esi + 0x134]
        cmp eax, ecx
        mov eax, 0x571704
        jz L_4c1afc
        mov eax, 0x5b188c
    L_4c1afc:
        mov ecx, dword ptr [esi + 0x108]
        push eax
        push ecx
        push 0x5716dc
        call dword ptr [bt_log]
        add esp, 0xc
        push 0x1
        push 0x329
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov ecx, dword ptr [esi + 0x108]
        add esp, 0x8
        dec ecx
        mov eax, ecx
        mov dword ptr [esi + 0x108], ecx
        cmp eax, ebx
        jg L_4c1be0
        push ebx
        push ebx
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x1
        push 0x328
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x5716cc
        call dword ptr [bt_log]
        add esp, 0xc
        push 0x5714a0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov edx, dword ptr [esi + 0x124]
        mov eax, dword ptr [esp + 0xc0]
        push 0x41000000
        push edx
        push eax
        call dword ptr [units_flag_800000_dispatch_4f3840]
        mov eax, dword ptr [esi + 0x2e8]
        mov dword ptr [esi + 0xac], 0x1
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x100], 0x7
        mov ecx, dword ptr [esi + 0x320]
        or al, 0x2
        push ecx
        mov dword ptr [esi + 0x2e8], eax
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov edx, dword ptr [esi + 0x368]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        add esp, 0x1c
    L_4c1be0:
        test byte ptr [esi + 0x2e8], 0x40
        jnz L_4c2082
        mov edi, dword ptr [esp + 0xc4]
        lea eax, dword ptr [esi + 0x10c]
        mov edx, 0x5
    L_4c1bff:
        mov ecx, dword ptr [eax]
        cmp ecx, -0x1
        jnz L_4c1c07
        inc ebp
    L_4c1c07:
        cmp edi, ecx
        jnz L_4c1c12
        mov dword ptr [eax], 0xffffffff
        inc ebp
    L_4c1c12:
        add eax, 0x4
        dec edx
        jnz L_4c1bff
        cmp ebp, 0x5
        jl L_4c2082
        mov eax, dword ptr [esi + 0x2e8]
        test ah, 0x40
        jnz L_4c2082
        or ah, 0x40
        push esi
        mov dword ptr [esi + 0x2e8], eax
        call dword ptr [scientists_boat_create_4c2bc0]
        add esp, 0x4
        push 0x1
        push ebx
        push 0x327
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi + 0x2e8]
        add esp, 0x8
        test eax, 0x1000000
        jz L_4c1c7b
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_default_ac_4b1650]
        add esp, 0x4
        jmp L_4c2082
    L_4c1c7b:
        push 0x571630
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x124]
        mov ecx, dword ptr [esp + 0xc0]
        push 0x41200000
        push eax
        push ecx
        call dword ptr [units_flag_800000_dispatch_4f3840]
        mov edx, dword ptr [esi + 0x36c]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x36c]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x20
        jmp L_4c2082
    L_4c1cc6:
        test byte ptr [esi + 0x2e8], 0x1
        jnz L_4c2082
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x50]
        rep stosd
        mov edi, dword ptr [esp + 0xc4]
        lea eax, dword ptr [esp + 0x5c]
        push edx
        push eax
        fld dword ptr [edi + 0x4]
        fstp dword ptr [esp + 0x68]
        fld dword ptr [edi + 0x8]
        fstp dword ptr [esp + 0x6c]
        fld dword ptr [edi + 0x10]
        fstp dword ptr [esp + 0x58]
        fld dword ptr [edi + 0x14]
        mov ecx, dword ptr [edi]
        push esi
        fstp dword ptr [esp + 0x60]
        fld dword ptr [edi + 0x18]
        fstp dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x68], ecx
        call dword ptr [send_target_sequence_4c2960]
        mov eax, dword ptr [esi + 0x68]
        xor ebx, ebx
        add esp, 0xc
        cmp eax, ebx
        jz L_4c1d6f
        mov edx, dword ptr [esp + 0x54]
        mov ecx, dword ptr [esp + 0xc8]
        mov dword ptr [esp + 0x14], eax
        lea eax, dword ptr [esp + 0x10]
        push edx
        push eax
        mov eax, dword ptr [esp + 0xc0]
        push ebx
        push eax
        push 0xf4
        mov dword ptr [esp + 0x24], edi
        mov dword ptr [esp + 0x30], ebx
        mov dword ptr [esp + 0x2c], ebx
        mov dword ptr [esp + 0x34], 0x11
        mov dword ptr [esp + 0x40], ecx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
    L_4c1d6f:
        push esi
        push 0x4c2c90
        push 0x12b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4c2082
    L_4c1d8d:
        mov ecx, dword ptr [esi + 0x58]
        xor ebx, ebx
        push ebx
        push ebx
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0xa0], eax
        jmp L_4c2082
    L_4c1da8:
        mov edx, dword ptr [esi + 0x2e8]
        mov dword ptr [esi + 0x104], 0x2
        or dh, 0x2
        mov dword ptr [esi + 0x100], 0x14
        mov dword ptr [esi + 0x2e8], edx
        mov edx, dword ptr [esi + 0x3b0]
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x4
        jmp L_4c2082
    L_4c1ddf:
        sub eax, 0x939
        jz L_4c2078
        sub eax, 0x5
        jz L_4c202c
        sub eax, 0x2d5
        jnz L_4c2082
        mov eax, dword ptr [esp + 0xc8]
        mov ecx, dword ptr [esi + 0x3c]
        cmp eax, ecx
        jnz L_4c1eca
        push 0x5716a8
        call dword ptr [bt_log]
        mov edi, dword ptr [esi + 0x2e8]
        add esp, 0x4
        or edi, 0x200
        mov dword ptr [esi + 0x104], 0x2
        push 0x5715c8
        mov dword ptr [esi + 0x2e8], edi
        mov dword ptr [esi + 0x100], 0x14
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x124]
        mov ecx, dword ptr [esp + 0xc0]
        push 0x41a00000
        push eax
        push ecx
        call dword ptr [units_flag_800000_dispatch_4f3840]
        mov edx, dword ptr [esi + 0x104]
        add esp, 0x14
        push 0x1
        push edx
        push 0x327
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi + 0x3b0]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov ecx, dword ptr [esi + 0x128]
        push ecx
        call dword ptr [send_11a_49ad60]
        xor ebx, ebx
        add esp, 0x10
        cmp eax, ebx
        jz L_4c2082
        push ebx
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4c2082
    L_4c1eca:
        cmp eax, dword ptr [esi + 0x60]
        jnz L_4c1f33
        mov ebx, dword ptr [esi + 0x2e8]
        mov edx, dword ptr [esi + 0x124]
        or ebx, 0x2000000
        push edx
        mov dword ptr [esi + 0x2e8], ebx
        xor ebx, ebx
        mov dword ptr [esi + 0x4], ebx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebx
        jz L_4c2082
        mov eax, dword ptr [edi + 0xcc]
        push ebx
        push ebx
        push 0x27f
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x128]
        mov edx, dword ptr [edi + 0xcc]
        push ecx
        push ebx
        push 0x277
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_4c2082
    L_4c1f33:
        cmp eax, dword ptr [esi + 0x54]
        jnz L_4c1f4c
        mov eax, dword ptr [esi + 0x3b0]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x4
        jmp L_4c2082
    L_4c1f4c:
        cmp eax, dword ptr [esi + 0x58]
        jnz L_4c1f79
        push 0x571688
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x3b0]
        push ecx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x8
        mov dword ptr [esi + 0x104], 0x3
        jmp L_4c2082
    L_4c1f79:
        cmp eax, dword ptr [esi + 0x5c]
        jnz L_4c1f90
        push 0x571654
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4c2082
    L_4c1f90:
        cmp eax, dword ptr [esi + 0x20]
        jnz L_4c1fb1
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        xor ebx, ebx
        mov dword ptr [esi + 0x100], 0x1
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x68], ebx
        jmp L_4c2082
    L_4c1fb1:
        cmp eax, dword ptr [esi + 0x48]
        jnz L_4c2082
        mov edx, dword ptr [esi + 0x2e8]
        push esi
        or dh, 0x20
        mov dword ptr [esi + 0x2e8], edx
        call dword ptr [c2m4_scientists_boat_init_4c2c30]
        add esp, 0x4
        lea ebp, dword ptr [esi + 0x10c]
        mov dword ptr [esp + 0x50], 0x5
        xor ebx, ebx
    L_4c1fe2:
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebx
        jz L_4c201c
        mov ecx, dword ptr [edi + 0xcc]
        lea eax, dword ptr [esi + 0x2f8]
        push 0x1
        push eax
        push 0x266
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0x18]
        add esp, 0x10
        or eax, 0x600000
        mov dword ptr [edi + 0x18], eax
    L_4c201c:
        mov eax, dword ptr [esp + 0x50]
        add ebp, 0x4
        dec eax
        mov dword ptr [esp + 0x50], eax
        jnz L_4c1fe2
        jmp L_4c2082
    L_4c202c:
        xor ebx, ebx
        lea edx, dword ptr [esp + 0x5c]
        push ebx
        push edx
        push 0x161d
        mov dword ptr [esp + 0x68], ebx
        mov dword ptr [esp + 0x70], 0x3f000000
        mov dword ptr [esp + 0x74], 0x40000000
        mov dword ptr [esp + 0x78], 0x3f800000
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x30e
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x18
        jmp L_4c2082
    L_4c2078:
        push esi
        push ecx
        call dword ptr [set_state_2_clear_flag_4c2d20]
        add esp, 0x8
    L_4c2082:
        mov ecx, dword ptr [esp + 0xc0]
        mov edx, dword ptr [esp + 0xc4]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xd4]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0xc8]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0xc8]
        push eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xa4
        ret
    }
}
RE_HOOK(0x4bffa0, fn_4bffa0, "8b 4c 24 04 81 ec a4 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x10 (eingetragen in text_4c.cpp, table_entry_set_10_4c2d50), nur als
// Direktwert erreichbar. Ruft u. a. frame_seconds_get, crt_rand_54e0bf, sound_play_random_near_camera_4fe810,
// locale_get_string_offset; Texte "Computer", "Export/SSE/c2m2/c2m2_DropShi"; 1 Sprungtabelle als cmp/je-Kette. naked
// asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4c2db0
__declspec(naked) int __cdecl entry_10_message_4c2db0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x3c
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x48]
        mov ebx, dword ptr [esp + 0x58]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x58]
        cmp eax, 0x916
        ja L_4c3df5
        cmp eax, 0x916
        jz L_4c3de3
        cmp eax, 0x913
        ja L_4c3d87
        jz L_4c3780
        dec eax
        jz L_4c319e
        dec eax
        jz L_4c310e
        sub eax, 0x6
        jnz L_4c40fd
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4]
        fstp dword ptr [esi + 0x4]
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x17
        idiv ecx
        cmp edx, 0x1
        jnz L_4c2e33
        lea edx, dword ptr [esi + 0x1d4]
        push edx
        call dword ptr [sound_play_random_near_camera_4fe810]
        add esp, 0x4
    L_4c2e33:
        mov eax, dword ptr [esi + 0x1b4]
        test al, 0x10
        jz L_4c2e84
        test al, 0x20
        jz L_4c2e84
        test al, 0x40
        jnz L_4c2e84
        test ah, 0x1
        jnz L_4c2e84
        and al, 0xdf
        push 0x1
        or al, 0x40
        push 0x3
        push 0x2dd
        mov dword ptr [esi + 0x1b4], eax
        mov dword ptr [esi + 0x154], 0x3
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi + 0x380]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0xc
    L_4c2e84:
        mov eax, dword ptr [esi + 0x1b4]
        xor ebp, ebp
        test al, 0x10
        jz L_4c2f43
        test al, 0x20
        jnz L_4c2f43
        push ebp
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        lea ebx, dword ptr [eax + 0xc]
        mov dword ptr [esi + 0xc], ebp
        push ebx
        call dword ptr [list_first]
        mov edi, eax
        add esp, 0x14
        cmp edi, ebp
        jz L_4c2f30
    L_4c2ec7:
        cmp dword ptr [edi + 0x1c], 0x22
        jnz L_4c2f20
        mov ecx, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x355
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x3
        jz L_4c2f20
        mov edx, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x354
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4c2f1d
        mov eax, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x355
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4c2f20
    L_4c2f1d:
        inc dword ptr [esi + 0xc]
    L_4c2f20:
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        cmp edi, ebp
        jnz L_4c2ec7
    L_4c2f30:
        cmp dword ptr [esi + 0xc], ebp
        jnz L_4c2f43
        mov eax, dword ptr [esi + 0x1b4]
        or al, 0x20
        mov dword ptr [esi + 0x1b4], eax
    L_4c2f43:
        mov eax, dword ptr [esi + 0x1a8]
        mov ecx, 0x1
        cmp eax, ecx
        jnz L_4c2fa5
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c570]
        fnstsw ax
        test ah, 0x41
        jnz L_4c2fa5
        cmp dword ptr [esi + 0x1ac], ebp
        jnz L_4c2fa5
        mov dword ptr [esi + 0x1ac], ecx
        lea ecx, dword ptr [esp + 0x14]
        push ebp
        push ecx
        push 0x161d
        mov dword ptr [esp + 0x20], ebp
        mov dword ptr [esp + 0x28], 0x3f000000
        mov dword ptr [esp + 0x2c], 0x3f800000
        mov dword ptr [esp + 0x30], 0x3f800000
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4c2fa5:
        mov al, byte ptr [esi + 0x1b4]
        mov ebp, 0x4
        test al, 0x4
        jz L_4c2fff
        mov eax, dword ptr [esi + 0x1a8]
        test eax, eax
        jnz L_4c2fff
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c844]
        fnstsw ax
        test ah, 0x41
        jnz L_4c2fff
        mov edi, 0x1
        push 0x0
        mov dword ptr [esi + 0x148], edi
        mov edx, dword ptr [esi + 0x11c]
        push 0x0
        push edx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x1a8], edi
        add esp, 0xc
        mov dword ptr [esi + 0x138], eax
        mov dword ptr [esi + 0x4], 0x0
    L_4c2fff:
        push esi
        call dword ptr [c2m4_derrick_timers_tick_4c43a0]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x200]
        mov ebx, 0x5
    L_4c3013:
        push edi
        call dword ptr [sample_fade_step_4fa8b0]
        add esp, 0x4
        add edi, 0x18
        dec ebx
        jnz L_4c3013
        cmp dword ptr [esi + 0x154], ebp
        jnz L_4c303c
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4c303c
        push esi
        call dword ptr [unit_check_11b_count_4c4a50]
        add esp, 0x4
    L_4c303c:
        mov eax, dword ptr [esi + 0x14c]
        cmp eax, 0x6
        ja L_4c40fd
        cmp eax, 0
        je L_4c40fd
        cmp eax, 1
        je L_4c3052
        cmp eax, 2
        je L_4c40fd
        cmp eax, 3
        je L_4c3075
        cmp eax, 4
        je L_4c309b
        cmp eax, 5
        je L_4c30b3
        cmp eax, 6
        je L_4c30f4
        int 3  // Sprungtabelle 0x4c4130 (7 Einträge), eax vorher geprüft
    L_4c3052:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c380]
        fnstsw ax
        test ah, 0x41
        jnz L_4c40fd
        mov dword ptr [esi + 0x14c], 0x2
        jmp L_4c40fd
    L_4c3075:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4c40fd
        mov dword ptr [esi + 0x4], 0x0
        mov dword ptr [esi + 0x14c], ebp
        jmp L_4c40fd
    L_4c309b:
        mov eax, dword ptr [esp + 0x50]
        push 0x0
        push 0x0
        push 0x2
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4c40fd
    L_4c30b3:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4c40fd
        push 0x0
        push 0x2
    L_4c30cb:
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [esi + 0x14c], 0x2
        add esp, 0x10
        mov dword ptr [esi + 0x4], 0x0
        jmp L_4c40fd
    L_4c30f4:
        fld dword ptr [esi + 0x4]
        fcomp dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x41
        jnz L_4c40fd
        push 0x0
        push 0x1
        jmp L_4c30cb
    L_4c310e:
        lea edi, dword ptr [esi + 0x320]
        mov ebx, 0x6
    L_4c3119:
        mov eax, dword ptr [edi]
        test eax, eax
        jl L_4c3128
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4c3128:
        add edi, 0x4
        dec ebx
        jnz L_4c3119
        lea edi, dword ptr [esi + 0x200]
        mov ebx, 0x5
    L_4c3139:
        push edi
        call dword ptr [heap_free_field8_4fa920]
        add esp, 0x4
        add edi, 0x18
        dec ebx
        jnz L_4c3139
        push 0x2000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x110]
        mov ebx, 0x7
    L_4c3160:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_4c3175
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], 0x0
    L_4c3175:
        add edi, 0x4
        dec ebx
        jnz L_4c3160
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4c3190
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_4c3190:
        push esi
        call dword ptr [spw_slots6_free_4c4c00]
        add esp, 0x4
        jmp L_4c40fd
    L_4c319e:
        mov ecx, 0xe1
        xor eax, eax
        mov edi, esi
        push 0x57212c
        rep stosd
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a54
        mov dword ptr [esi + 0x110], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a30
        mov dword ptr [esi + 0x114], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57210c
        mov dword ptr [esi + 0x118], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5720ec
        mov dword ptr [esi + 0x11c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5720cc
        mov dword ptr [esi + 0x120], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5720ac
        mov dword ptr [esi + 0x124], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x1c
        lea ecx, dword ptr [esp + 0x10]
        xor ebx, ebx
        mov dword ptr [esi + 0x128], eax
        push 0x3f800000
        push ecx
        mov dword ptr [esi + 0x148], ebx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x561188
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov dword ptr [esi + 0x154], ebx
        mov dword ptr [esi + 0x1a8], ebx
        mov ecx, 0x5
        mov dword ptr [esi + 0x1ac], ebx
        add esp, 0x10
        mov dword ptr [esi + 0x1b0], ecx
        lea eax, dword ptr [esi + 0x180]
    L_4c332f:
        mov dword ptr [eax - 0x28], ebx
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        jnz L_4c332f
        push esi
        call dword ptr [derrick_swing_arms_create_4c4b00]
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x2000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        mov dword ptr [esi + 0x148], 0x1
        mov eax, dword ptr [esi + 0x110]
        push ebx
        push ebx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov ecx, dword ptr [esp + 0x68]
        mov dword ptr [esi + 0x12c], eax
        mov dword ptr [esi + 0x4], ebx
        push 0x1
        mov dword ptr [esi + 0x14c], ebx
        push ebx
        mov dword ptr [esi + 0x8], ebx
        push 0x1
        mov dword ptr [esi + 0x378], ebx
        push ecx
        mov dword ptr [esi + 0x37c], ebx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi], eax
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [effect_alpha_smoke_create_4c4f70]
        push esi
        call dword ptr [c2m4_fire_effect_groups_fill_4c4150]
        add esp, 0x30
        mov edi, 0x571e80
        lea ebp, dword ptr [esi + 0x320]
    L_4c33c0:
        push edi
        push 0xc2
        call dword ptr [sound_play_plain_volume_4f4c10]
        mov dword ptr [ebp], eax
        add edi, 0xc
        add esp, 0x8
        add ebp, 0x4
        cmp edi, 0x571ec8
        jl L_4c33c0
        lea edi, dword ptr [esi + 0x350]
        or edx, 0xffffffff
        mov eax, edi
        push 0x5720a4
        mov dword ptr [eax], edx
        mov dword ptr [eax + 0x4], edx
        mov dword ptr [eax + 0x8], edx
        mov dword ptr [eax + 0xc], edx
        mov dword ptr [eax + 0x10], edx
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        lea ebp, dword ptr [eax + 0x10]
        push 0x1
        mov edx, ebp
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x28], ecx
        push ebx
        mov edx, dword ptr [edx + 0x8]
        push ebx
        mov dword ptr [esp + 0x34], edx
        push 0x4
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esp + 0x38]
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffffff00
        push ebx
        push 0x12
        push ebx
        push ebp
        mov dword ptr [edi], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x364], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x57209c
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x54], eax
        lea eax, dword ptr [esp + 0x54]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x5c], ecx
        push ebx
        mov edx, dword ptr [edx + 0x8]
        push ebx
        mov dword ptr [esp + 0x68], edx
        push 0x4
        fld dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esp + 0x6c]
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x50
        mov dword ptr [esi + 0x354], eax
        push 0x1
        push 0xffffff00
        push ebx
        push 0x12
        push ebx
        push edi
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x368], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x572094
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x34], eax
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [esp + 0x38], ecx
        mov edx, dword ptr [edx + 0x8]
        lea eax, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x3c], edx
        push 0x1
        fld dword ptr [esp + 0x40]
        fadd dword ptr ds:[0x55c358]
        push eax
        push ebx
        push ebx
        push 0x4
        fstp dword ptr [esp + 0x50]
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffffff00
        push ebx
        push 0x12
        push ebx
        push edi
        mov dword ptr [esi + 0x358], eax
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x4c
        mov dword ptr [esi + 0x36c], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x57208c
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x28], ecx
        push ebx
        mov edx, dword ptr [edx + 0x8]
        push ebx
        mov dword ptr [esp + 0x34], edx
        push 0x4
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esp + 0x38]
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0xffffff00
        push ebx
        push 0x12
        push ebx
        push edi
        mov dword ptr [esi + 0x35c], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x370], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x572084
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        mov edx, edi
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x54], eax
        lea eax, dword ptr [esp + 0x54]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x5c], ecx
        push ebx
        mov edx, dword ptr [edx + 0x8]
        push ebx
        mov dword ptr [esp + 0x68], edx
        push 0x4
        fld dword ptr [esp + 0x6c]
        fadd dword ptr ds:[0x55c358]
        fstp dword ptr [esp + 0x6c]
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x50
        mov dword ptr [esi + 0x360], eax
        push 0x1
        push 0xffffff00
        push ebx
        push 0x12
        push ebx
        push edi
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [esi + 0x374], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x20
        cmp eax, ebx
        mov dword ptr [esi + 0x380], eax
        jz L_4c3620
        push ebx
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4c3620:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x57207c
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        lea ecx, dword ptr [esi + 0x300]
        push 0x572074
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        lea edx, dword ptr [esi + 0x30c]
        push 0x572070
        mov ecx, dword ptr [eax]
        mov dword ptr [edx], ecx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [edx + 0x8], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        push esi
        call dword ptr [c2m2_nuked_setup_4c4d50]
        push esi
        mov dword ptr [esi + 0x1e4], 0xbf800000
        mov dword ptr [esi + 0x1dc], 0xffffffff
        mov dword ptr [esi + 0x1b4], ebx
        mov dword ptr [esi + 0x2dc], ebx
        call dword ptr [count_units_74_75_4c4e90]
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        lea edx, dword ptr [esp + 0x3c]
        push ebx
        push edx
        push esi
        mov dword ptr [esp + 0x48], 0x43010000
        mov dword ptr [esp + 0x4c], 0x44290000
        mov dword ptr [esp + 0x50], 0x41700000
        call dword ptr [create_effect_1c13_4c5120]
        lea eax, dword ptr [esp + 0x48]
        push 0x1
        push eax
        push esi
        mov dword ptr [esp + 0x54], 0x44424000
        mov dword ptr [esp + 0x58], 0x444c4000
        mov dword ptr [esp + 0x5c], 0x41800000
        call dword ptr [create_effect_1c13_4c5120]
        add esp, 0x40
        lea ecx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x44424000
        mov dword ptr [esp + 0x18], 0x43cb8000
        push 0x2
        push ecx
        push esi
        mov dword ptr [esp + 0x28], 0x40a00000
        call dword ptr [create_effect_1c13_4c5120]
        lea edx, dword ptr [esp + 0x20]
        push 0x3
        push edx
        push esi
        mov dword ptr [esp + 0x2c], 0x43180000
        mov dword ptr [esp + 0x30], 0x43878000
        mov dword ptr [esp + 0x34], 0x41980000
        call dword ptr [create_effect_1c13_4c5120]
        lea eax, dword ptr [esp + 0x2c]
        push 0x4
        push eax
        push esi
        mov dword ptr [esp + 0x38], 0x44150000
        mov dword ptr [esp + 0x3c], 0x432f0000
        mov dword ptr [esp + 0x40], 0x41880000
        call dword ptr [create_effect_1c13_4c5120]
        add esp, 0x24
        jmp L_4c40fd
    L_4c3780:
        test ebx, ebx
        jz L_4c40fd
        mov eax, dword ptr [ebx + 0x18]
        mov ebp, 0x4
        test eax, 0x10000
        jz L_4c3cdb
        mov ecx, dword ptr [esp + 0x5c]
        push 0x5690b8
        lea edi, dword ptr [ecx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4c3cdb
        push 0x5720a4
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c3855
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, 0x74
        jz L_4c37df
        cmp eax, 0x75
        jnz L_4c40fd
    L_4c37df:
        mov eax, dword ptr [esi + 0x154]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x158]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x180]
        test eax, eax
        jnz L_4c3cdb
        push 0x0
        push esi
        call dword ptr [message_queue_clear_slot_1c14_4c5210]
        mov dword ptr [esi + 0x180], 0x1
        mov dword ptr [esi + 0x194], 0x41200000
        mov edx, dword ptr [ebx + 0x10]
        push ebx
        push esi
        mov dword ptr [esi + 0x16c], edx
        call dword ptr [clear_flags_18_send_272_4c45f0]
        mov eax, dword ptr [esi + 0x350]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x364]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x18
        jmp L_4c3cdb
    L_4c3855:
        push 0x57209c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c38f2
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, 0x74
        jz L_4c387c
        cmp eax, 0x75
        jnz L_4c40fd
    L_4c387c:
        mov eax, dword ptr [esi + 0x154]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x15c]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x184]
        test eax, eax
        jnz L_4c3cdb
        push 0x1
        push esi
        call dword ptr [message_queue_clear_slot_1c14_4c5210]
        mov dword ptr [esi + 0x184], 0x1
        mov dword ptr [esi + 0x198], 0x41200000
        mov edx, dword ptr [ebx + 0x10]
        push ebx
        push esi
        mov dword ptr [esi + 0x170], edx
        call dword ptr [clear_flags_18_send_272_4c45f0]
        mov eax, dword ptr [esi + 0x354]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x368]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x18
        jmp L_4c3cdb
    L_4c38f2:
        push 0x572094
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c39a4
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, 0x74
        jz L_4c3919
        cmp eax, 0x75
        jnz L_4c40fd
    L_4c3919:
        mov eax, dword ptr [esi + 0x154]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x160]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x188]
        test eax, eax
        jnz L_4c3cdb
        push 0x2
        push esi
        call dword ptr [message_queue_clear_slot_1c14_4c5210]
        mov edx, dword ptr [esi + 0x1b4]
        mov dword ptr [esi + 0x4], 0x0
        or edx, ebp
        mov dword ptr [esi + 0x188], 0x1
        mov dword ptr [esi + 0x1b4], edx
        mov dword ptr [esi + 0x19c], 0x41200000
        mov edx, dword ptr [ebx + 0x10]
        push ebx
        push esi
        mov dword ptr [esi + 0x174], edx
        call dword ptr [clear_flags_18_send_272_4c45f0]
        mov eax, dword ptr [esi + 0x358]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x36c]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x18
        jmp L_4c3cdb
    L_4c39a4:
        push 0x57208c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c3a41
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, 0x74
        jz L_4c39cb
        cmp eax, 0x75
        jnz L_4c40fd
    L_4c39cb:
        mov eax, dword ptr [esi + 0x154]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x164]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x18c]
        test eax, eax
        jnz L_4c3cdb
        push 0x3
        push esi
        call dword ptr [message_queue_clear_slot_1c14_4c5210]
        mov dword ptr [esi + 0x18c], 0x1
        mov dword ptr [esi + 0x1a0], 0x41200000
        mov edx, dword ptr [ebx + 0x10]
        push ebx
        push esi
        mov dword ptr [esi + 0x178], edx
        call dword ptr [clear_flags_18_send_272_4c45f0]
        mov eax, dword ptr [esi + 0x35c]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x370]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x18
        jmp L_4c3cdb
    L_4c3a41:
        push 0x572084
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c3add
        mov eax, dword ptr [ebx + 0x1c]
        cmp eax, 0x74
        jz L_4c3a68
        cmp eax, 0x75
        jnz L_4c40fd
    L_4c3a68:
        mov eax, dword ptr [esi + 0x154]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x168]
        test eax, eax
        jnz L_4c3cdb
        mov eax, dword ptr [esi + 0x190]
        test eax, eax
        jnz L_4c3cdb
        push ebp
        push esi
        call dword ptr [message_queue_clear_slot_1c14_4c5210]
        mov dword ptr [esi + 0x190], 0x1
        mov dword ptr [esi + 0x1a4], 0x41200000
        mov edx, dword ptr [ebx + 0x10]
        push ebx
        push esi
        mov dword ptr [esi + 0x17c], edx
        call dword ptr [clear_flags_18_send_272_4c45f0]
        mov eax, dword ptr [esi + 0x360]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [esi + 0x374]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x18
        jmp L_4c3cdb
    L_4c3add:
        push 0x572074
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c3ba2
        cmp dword ptr [ebx + 0x1c], 0x72
        jz L_4c3cdb
        mov eax, dword ptr [esi + 0x1b4]
        test ah, 0x1
        jnz L_4c3cdb
        or ah, 0x1
        lea edi, dword ptr [esi + 0x1c0]
        mov dword ptr [esi + 0x1b4], eax
        mov ebx, 0x600000
    L_4c3b20:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [eax + 0x18]
        add esp, 0x4
        or edx, ebx
        add edi, 0x4
        dec ebp
        mov dword ptr [eax + 0x18], edx
        jnz L_4c3b20
        test byte ptr [esi + 0x1b4], 0x8
        jnz L_4c3b6a
        push 0x571fb8
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov edx, dword ptr [esi + 0x1b4]
        push esi
        or edx, 0x8
        mov dword ptr [esi + 0x1b4], edx
        call dword ptr [c2m2_laser01_flag4_4c4ee0]
        add esp, 0xc
    L_4c3b6a:
        mov eax, dword ptr [esi + 0x1b4]
        test al, 0x1
        jnz L_4c3cdb
        push 0x1
        or al, 0x1
        push 0x1
        push 0x2dd
        mov dword ptr [esi + 0x1b4], eax
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        push esi
        call dword ptr [oilworkers_boat_create_114_4c4c30]
        jmp L_4c3cd8
    L_4c3ba2:
        push 0x57207c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c3c74
        mov eax, dword ptr [ebx + 0x1c]
        xor edi, edi
        cmp eax, 0x72
        jnz L_4c3cdb
        lea eax, dword ptr [esi + 0x1c0]
        mov edx, ebp
    L_4c3bce:
        mov ecx, dword ptr [eax]
        cmp ecx, -0x1
        jnz L_4c3bd6
        inc edi
    L_4c3bd6:
        cmp dword ptr [ebx + 0x10], ecx
        jnz L_4c3be2
        mov dword ptr [eax], 0xffffffff
        inc edi
    L_4c3be2:
        add eax, ebp
        dec edx
        jnz L_4c3bce
        push 0x0
        push ebx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        cmp edi, ebp
        jl L_4c3cdb
        mov eax, dword ptr [esi + 0x1b4]
        test al, 0x2
        jnz L_4c3cdb
        and ah, 0xfe
        mov dword ptr [esi + 0x1b4], eax
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_default_ac_4b1650]
        add esp, 0x4
        push 0x571fd0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x1b4]
        push esi
        and al, 0xbf
        or al, 0x2
        mov dword ptr [esi + 0x1b4], eax
        call dword ptr [oilworkers_boat_create_118_4c4c90]
        mov ecx, dword ptr [esi + 0x154]
        add esp, 0xc
        push 0x1
        push ecx
        push 0x2dd
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4c3cdb
    L_4c3c74:
        push 0x572070
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c3cdb
        test byte ptr [esi + 0x1b4], 0x8
        jnz L_4c3cdb
        lea edi, dword ptr [esi + 0x1c0]
        mov ebx, 0x600000
    L_4c3c9a:
        mov edx, dword ptr [edi]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edx, dword ptr [eax + 0x18]
        add esp, 0x4
        or edx, ebx
        add edi, 0x4
        dec ebp
        mov dword ptr [eax + 0x18], edx
        jnz L_4c3c9a
        push 0x571fb8
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov edx, dword ptr [esi + 0x1b4]
        push esi
        or edx, 0x8
        mov dword ptr [esi + 0x1b4], edx
        call dword ptr [c2m2_laser01_flag4_4c4ee0]
    L_4c3cd8:
        add esp, 0xc
    L_4c3cdb:
        mov eax, dword ptr [esp + 0x5c]
        mov ebx, dword ptr [esp + 0x60]
        mov edi, 0x571e6c
        add esi, 0x158
        lea ebp, dword ptr [eax + 0x44]
    L_4c3cf1:
        mov ecx, dword ptr [edi]
        push ecx
        push ebp
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c3d68
        cmp dword ptr [esi], 0x0
        jnz L_4c3d68
        lea edx, dword ptr [esp + 0x14]
        push 0x0
        push edx
        push ebx
        mov dword ptr [esp + 0x20], 0xc47a0000
        mov dword ptr [esp + 0x24], 0xc1200000
        mov dword ptr [esp + 0x28], 0x0
        mov dword ptr [esp + 0x2c], 0x0
        mov dword ptr [esp + 0x30], 0x0
        mov dword ptr [esp + 0x34], 0x0
        mov dword ptr [esp + 0x50], 0xffffffff
        call dword ptr [float_pair_step_4a5660]
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [ebx + 0xcc]
        lea eax, dword ptr [esp + 0x20]
        push eax
        push ecx
        push 0x219
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_4c3d68:
        add edi, 0x4
        add esi, 0x4
        cmp edi, 0x571e80
        jc L_4c3cf1
    L_4c3d7a:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    L_4c3d87:
        sub eax, 0x914
        jz L_4c3d7a
        dec eax
        jnz L_4c40fd
        mov edi, 0x1
        mov dword ptr [esi + 0x14c], edi
        mov dword ptr [esi + 0x4], 0x0
        mov eax, dword ptr [esi + 0x378]
        test eax, eax
        jnz L_4c40fd
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        mov eax, dword ptr [esi + 0x154]
        push edi
        push eax
        push 0x2dd
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0x378], edi
        jmp L_4c40fd
    L_4c3de3:
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4c40fd
    L_4c3df5:
        cmp eax, 0x935
        ja L_4c3fee
        jz L_4c3fc1
        sub eax, 0x91a
        jz L_4c3ea2
        sub eax, 0xe
        jz L_4c3e7a
        sub eax, 0x4
        jnz L_4c40fd
        mov esi, dword ptr [esi + 0x12c]
        xor edx, edx
        cmp esi, edx
        jz L_4c40fd
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x14]
        rep stosd
        mov ecx, dword ptr [esp + 0x5c]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], ecx
        mov ecx, dword ptr [esp + 0x5c]
        push ecx
        push eax
        push edx
        push ebp
        push 0xf4
        mov dword ptr [esp + 0x2c], esi
        mov dword ptr [esp + 0x34], edx
        mov dword ptr [esp + 0x30], edx
        mov dword ptr [esp + 0x38], 0x11
        mov dword ptr [esp + 0x44], ebx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4c40fd
    L_4c3e7a:
        mov edx, dword ptr [esi + 0x120]
        push 0x0
        push 0x0
        push edx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x13c], eax
        mov dword ptr [esi + 0x154], 0x4
        jmp L_4c40fd
    L_4c3ea2:
        mov eax, dword ptr [esi + 0x1b0]
        mov ebx, dword ptr [esp + 0x5c]
        xor edi, edi
        mov dword ptr [esi + 0x150], ebx
        test eax, eax
        jbe L_4c3f29
        push ebx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4c3f29
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x74
        jz L_4c3ed2
        cmp eax, 0x75
        jnz L_4c3f29
    L_4c3ed2:
        mov ecx, dword ptr [esi + 0x318]
        push 0x2e5
        dec ecx
        mov dword ptr [esi + 0x318], ecx
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        mov eax, dword ptr [esi + 0x318]
        add esp, 0x8
        test eax, eax
        jg L_4c3f29
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jnz L_4c3f29
        mov eax, dword ptr [esi + 0x1b4]
        mov dword ptr [esi + 0x8], 0x1
        or al, 0x80
        mov dword ptr [esi + 0x14c], 0x5
        mov dword ptr [esi + 0x1b4], eax
        mov dword ptr [esi + 0x4], 0x41200000
    L_4c3f29:
        lea eax, dword ptr [esi + 0x1c0]
        mov edx, 0x4
    L_4c3f34:
        mov ecx, dword ptr [eax]
        cmp ecx, -0x1
        jnz L_4c3f3c
        inc edi
    L_4c3f3c:
        cmp ebx, ecx
        jnz L_4c3f47
        mov dword ptr [eax], 0xffffffff
        inc edi
    L_4c3f47:
        add eax, 0x4
        dec edx
        jnz L_4c3f34
        cmp edi, 0x4
        jl L_4c40fd
        mov eax, dword ptr [esi + 0x1b4]
        test al, 0x1
        jz L_4c40fd
        test al, 0x2
        jnz L_4c40fd
        and eax, 0xfffffebf
        push 0x571fe8
        mov dword ptr [esi + 0x1b4], eax
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x1b4]
        push esi
        and al, 0xfe
        or al, 0x2
        mov dword ptr [esi + 0x1b4], eax
        call dword ptr [oilworkers_boat_create_118_4c4c90]
        mov ecx, dword ptr [esi + 0x154]
        add esp, 0xc
        push 0x1
        push ecx
        push 0x2dd
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        jmp L_4c40fa
    L_4c3fc1:
        mov edx, dword ptr [esi + 0x1b4]
        mov dword ptr [esi + 0x154], 0x3
        or edx, 0x40
        mov dword ptr [esi + 0x1b4], edx
        mov edx, dword ptr [esi + 0x380]
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x4
        jmp L_4c40fd
    L_4c3fee:
        cmp eax, 0x939
        jz L_4c40f3
        cmp eax, 0xc13
        jnz L_4c40fd
        xor edi, edi
        mov dword ptr [esi + 0x148], edi
        mov eax, dword ptr [esi + 0x110]
        cmp ebx, eax
        jnz L_4c401c
        mov dword ptr [esi + 0x12c], edi
    L_4c401c:
        cmp ebx, dword ptr [esi + 0x124]
        jnz L_4c402e
        mov dword ptr [esi + 0x14c], 0x6
    L_4c402e:
        cmp ebx, dword ptr [esi + 0x11c]
        jnz L_4c408c
        push 0x42200000
        push edi
        push ebp
        call dword ptr [units_flag_800000_dispatch_4f3840]
        add esp, 0xc
        push 0x571ef8
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x31c]
        push eax
        call dword ptr [c2m2_hide_objects_visit_grid_4c4650]
        mov ecx, dword ptr [esi + 0x33c]
        push ecx
        call dword ptr [spw_object_free_53f970]
        mov edx, dword ptr [esi + 0x324]
        mov dword ptr [esi + 0x33c], edi
        push edx
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x14
        mov dword ptr [esi + 0x324], 0xffffffff
    L_4c408c:
        cmp ebx, dword ptr [esi + 0x120]
        jnz L_4c40a3
        mov eax, dword ptr [esi + 0x380]
        push eax
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x4
    L_4c40a3:
        cmp ebx, dword ptr [esi + 0x114]
        jnz L_4c40fd
        push esi
        call dword ptr [c2m4_oil_workers_boat_init_4c4cf0]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x1c0]
        mov ebx, 0x4
    L_4c40bf:
        mov ecx, dword ptr [edi]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4c40eb
        mov eax, dword ptr [eax + 0xcc]
        lea edx, dword ptr [esi + 0x300]
        push 0x1
        push edx
        push 0x266
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4c40eb:
        add edi, 0x4
        dec ebx
        jnz L_4c40bf
        jmp L_4c40fd
    L_4c40f3:
        push esi
        push ebp
        call dword ptr [set_state_2_clear_flag_4c5250]
    L_4c40fa:
        add esp, 0x8
    L_4c40fd:
        mov edx, dword ptr [esp + 0x58]
        mov eax, dword ptr [esp + 0x5c]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x6c]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x60]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x60]
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x3c
        ret
    }
}
RE_HOOK(0x4c2db0, entry_10_message_4c2db0, "83 ec 3c 53 55 8b 6c 24 48");
