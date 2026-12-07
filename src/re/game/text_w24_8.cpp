// Nachbauten aus Welle 24, Paket 8 (0x4c52f0 bis 0x4ecc50): Rückrufe, die nur als Direktwert vorkommen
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
auto* const renderer_table = re::orig<uint8_t* __cdecl()>(0x402460);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const input_dispatch_1014_p4_404210 = re::orig<int __cdecl(int, int, int, int, int)>(0x404210);
auto* const input_dispatch_1018_1017_404250 = re::orig<int __cdecl(int a)>(0x404250);
auto* const state_name_index_427880 = re::orig<int __cdecl(const char*)>(0x427880);
auto* const anim_name_index_427990 = re::orig<int __cdecl(const char*)>(0x427990);
auto* const pow_slots_alloc_458780 = re::orig<int __cdecl(int* pp, unsigned count)>(0x458780);
auto* const pow_slots_call_458ff0_458830 = re::orig<int __cdecl(int* p, unsigned n)>(0x458830);
auto* const pow_slots_call_459260_458870 = re::orig<int __cdecl(int* p, unsigned n)>(0x458870);
auto* const free_array_4588f0 = re::orig<int __cdecl(void** pp, uint32_t n)>(0x4588f0);
auto* const flags_clear_all_458940 = re::orig<void __cdecl(uint8_t* a, uint32_t n, uint32_t* out)>(0x458940);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const foreach_result_488110 = re::orig<int __cdecl(void*, const char*)>(0x488110);
auto* const prog0_setup_48ec20 = re::orig<int __cdecl(int)>(0x48ec20);
auto* const node_acquire_491fa0 =
    re::orig<void* __cdecl(int list, int a2, int* counter, int a4, uint32_t flags)>(0x491fa0);
auto* const node_release_492030 = re::orig<void __cdecl(void*)>(0x492030);
auto* const world_icon_add_4948e0 = re::orig<int __cdecl(uint32_t, const int*, const int*, const int*, int)>(0x4948e0);
auto* const list_set_flag1_5b7edc_494a90 = re::orig<void* __cdecl(int)>(0x494a90);
auto* const list_clear_flag1_5b7edc_494ad0 = re::orig<void* __cdecl(int)>(0x494ad0);
auto* const list_remove_by_key_494b10 = re::orig<int __cdecl(int)>(0x494b10);
auto* const dispatch_d14_0_496ed0 = re::orig<int __cdecl()>(0x496ed0);
auto* const global_5b4634_exchange = re::orig<int __cdecl(int)>(0x4972d0);
auto* const list_move_back_14_497300 = re::orig<int __cdecl(void*, void*)>(0x497300);
auto* const dispatch_133_497b60 = re::orig<int __cdecl(const char*, void*, const float*)>(0x497b60);
auto* const send_122_49ab00 = re::orig<void* __cdecl()>(0x49ab00);
auto* const send_126_49ac20 = re::orig<int __cdecl(int, int, int)>(0x49ac20);
auto* const send_126_computer_49ac80 = re::orig<int __cdecl(int, int, int)>(0x49ac80);
auto* const send_127_49ad10 = re::orig<int __cdecl(int, int, int, int, int)>(0x49ad10);
auto* const send_11a_49ad60 = re::orig<void* __cdecl(int)>(0x49ad60);
auto* const send_11a_dispatch_21c_49ad80 = re::orig<int __cdecl(int a)>(0x49ad80);
auto* const send_11b_49adc0 = re::orig<void* __cdecl()>(0x49adc0);
auto* const float_pair_step_4a5660 = re::orig<void __cdecl(void*, const float*, int)>(0x4a5660);
auto* const chain_140_move_front_8_4a6c40 = re::orig<int __cdecl(void*, void*)>(0x4a6c40);
auto* const grid_object_cells_update_4a6ca0 = re::orig<void __cdecl(int, void*)>(0x4a6ca0);
auto* const global_5b7f08_thunk_4a71c0 = re::orig<int __cdecl()>(0x4a71c0);
auto* const send_714_4a71d0 = re::orig<int __cdecl()>(0x4a71d0);
auto* const send_72a_4a7230 = re::orig<int __cdecl()>(0x4a7230);
auto* const dispatch_723_if_marked_4a7270 = re::orig<int __cdecl()>(0x4a7270);
auto* const send_72b_4add70 = re::orig<int __cdecl(const char*, int)>(0x4add70);
auto* const owner_flag28_bit7_4adea0 = re::orig<int __cdecl(int)>(0x4adea0);
auto* const owner_flag28_bit8_4aded0 = re::orig<int __cdecl(int)>(0x4aded0);
auto* const send_733_flag0_4adf00 = re::orig<int __cdecl(const int* a, const int* b, const int* c)>(0x4adf00);
auto* const dispatch_737_d15_4ae0e0 = re::orig<int __cdecl(int)>(0x4ae0e0);
auto* const dispatch_738_then_723_4ae120 = re::orig<int __cdecl(int)>(0x4ae120);
auto* const dispatch_739_then_723_4ae140 = re::orig<int __cdecl(int)>(0x4ae140);
auto* const dispatch_73b_then_723_4ae160 = re::orig<int __cdecl(int a)>(0x4ae160);
auto* const dispatch_73a_then_723_4ae1c0 = re::orig<int __cdecl(int a)>(0x4ae1c0);
auto* const owner_flag28_set_send_733_4ae210 = re::orig<int __cdecl()>(0x4ae210);
auto* const owner_flag80000_set_4ae340 = re::orig<int __cdecl(int)>(0x4ae340);
auto* const owner_flag3054_set4_4ae560 = re::orig<int __cdecl()>(0x4ae560);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const slot_default_ac_4b1650 = re::orig<int __cdecl(int)>(0x4b1650);
auto* const slot_default_b0_4b1680 = re::orig<int __cdecl(void* p)>(0x4b1680);
auto* const sound_entry_find_play_4b48b0 = re::orig<int __cdecl(int, int, int, const char*, int, int)>(0x4b48b0);
auto* const c2m4_update_4c6760 = re::orig<int __cdecl(int a, uint32_t* p)>(0x4c6760);
auto* const fn_4c6c40 = re::orig<int __cdecl(int /*a*/, void* /*p*/, uint32_t /*ev*/)>(0x4c6c40);
auto* const c2m4_create_ingame_units_4c7420 = re::orig<int __cdecl(void* p)>(0x4c7420);
auto* const c2m4_find_special_units_4c7460 = re::orig<uint32_t __cdecl(void* p)>(0x4c7460);
auto* const c2m4_airstrip_unit_id_4c75a0 = re::orig<void __cdecl(void* p)>(0x4c75a0);
auto* const c2m4_init_event_icons_4c75f0 = re::orig<int __cdecl(void* p)>(0x4c75f0);
auto* const c2m4_list_entries_add_4c7750 = re::orig<int __cdecl(void* p)>(0x4c7750);
auto* const c2m4_set_retrieval_zones_4c78c0 = re::orig<int __cdecl(void* p)>(0x4c78c0);
auto* const c2m4_set_retrieval_zone_ability_4c7980 = re::orig<int __cdecl(void* a, int b)>(0x4c7980);
auto* const c2m4_set_heli_pad_ability_4c7a00 = re::orig<void __cdecl()>(0x4c7a00);
auto* const c2m4_enable_camera_crew_4c7a60 = re::orig<uint32_t __cdecl(void* p)>(0x4c7a60);
auto* const c2m4_set_camera_crew_ability_4c7af0 = re::orig<int __cdecl(void* p, uint32_t v)>(0x4c7af0);
auto* const c2m4_camera_crew_protection_4c7bb0 = re::orig<uint32_t __cdecl(void* p, int flag)>(0x4c7bb0);
auto* const c2m4_settlers_for_farm_protection_4c7c50 = re::orig<uint32_t __cdecl(void* p, int flag, int idx)>(0x4c7c50);
auto* const c2m4_farm_update_4c7f90 = re::orig<int __cdecl(int a0, uint8_t* p, int idx)>(0x4c7f90);
auto* const c2m4_farm_event_4c83f0 = re::orig<int __cdecl(int a0, uint8_t* p, uint32_t ev, int idx)>(0x4c83f0);
auto* const c2m4_farm_beacon_toggle_4c89a0 = re::orig<void* __cdecl(int idx, int flag)>(0x4c89a0);
auto* const c2m4_farm_settler_done_4c8f90 = re::orig<int __cdecl(void* p, uint32_t idx, int id, int mode)>(0x4c8f90);
auto* const c2m4_settler_killed_4c91b0 = re::orig<int __cdecl(void* p, int v)>(0x4c91b0);
auto* const group_remove_id_4c9430 = re::orig<uint8_t* __cdecl(void* p, int v)>(0x4c9430);
auto* const entry_volume_update_4c9560 = re::orig<void __cdecl(int a, int idx)>(0x4c9560);
auto* const c2m4_farm_dome_restart_sound_4c97b0 = re::orig<int __cdecl(int a0, void* p, uint32_t v)>(0x4c97b0);
auto* const clear_entry_by_4c_4c9810 = re::orig<void* __cdecl(int, void* p, uint32_t v)>(0x4c9810);
auto* const computer_units_send_266_4c9860 = re::orig<int __cdecl(uint8_t* a, int idx)>(0x4c9860);
auto* const count_units_74_75_no_21c_4c9950 = re::orig<int __cdecl()>(0x4c9950);
auto* const c2m4_water_drum_create_4c99b0 = re::orig<uint32_t __cdecl(void* p)>(0x4c99b0);
auto* const spw_types_blend_step_4c9ae0 = re::orig<void __cdecl(uint8_t* p)>(0x4c9ae0);
auto* const world_icon_at_object_4c9ce0 = re::orig<int __cdecl(void* p)>(0x4c9ce0);
auto* const c2m4_farm_find_unit_in_range_4c9e60 = re::orig<int __cdecl(void* p, int k)>(0x4c9e60);
auto* const c2m4_show_camera_icons_4ca0b0 = re::orig<unsigned __cdecl(void* p)>(0x4ca0b0);
auto* const c2m4_hide_camera_icons_4ca100 = re::orig<unsigned __cdecl(void* p)>(0x4ca100);
auto* const c2m4_camera_comment_4ca150 = re::orig<void __cdecl(int a0, void* p, const char* name)>(0x4ca150);
auto* const c2m4_comment_clear_4ca220 = re::orig<int __cdecl(int a0, void* p, int v)>(0x4ca220);
auto* const send_262_to_group_4ca450 = re::orig<uint32_t __cdecl(void* p, int a)>(0x4ca450);
auto* const obj_120_toggle_20000_4ca4e0 = re::orig<int __cdecl(void* p, int mode)>(0x4ca4e0);
auto* const send_21c_release_units_4ca660 = re::orig<int __cdecl(int, void* p)>(0x4ca660);
auto* const c2m4_halt_mission_4ca720 = re::orig<void* __cdecl(void* p)>(0x4ca720);
auto* const c2m4_dam_waterfall_create_4ca760 = re::orig<uint32_t __cdecl(void* p)>(0x4ca760);
auto* const spawn_three_units_4cdb80 = re::orig<uint8_t* __cdecl(void* p)>(0x4cdb80);
auto* const ice_blocks_update_pos_4cdd00 = re::orig<int __cdecl(uint8_t* p)>(0x4cdd00);
auto* const effect_spawn_at_573be0_4ce0d0 = re::orig<int __cdecl(uint8_t* p, int idx, uint32_t power)>(0x4ce0d0);
auto* const effects_at_point_573c20_4ce440 = re::orig<int __cdecl(uint8_t* o, int idx)>(0x4ce440);
auto* const unit_spawn_named_npc_4ce8a0 = re::orig<void* __cdecl(void* p)>(0x4ce8a0);
auto* const set_flags_and_1dc_4ce940 = re::orig<int __cdecl(void* p)>(0x4ce940);
auto* const computer_register_units_352_4ce980 = re::orig<int __cdecl(void* p)>(0x4ce980);
auto* const collect_units_c7_4cea30 = re::orig<int __cdecl(void* p)>(0x4cea30);
auto* const c2_computer_setup_4ceb50 = re::orig<int __cdecl(void* p)>(0x4ceb50);
auto* const props_reset_by_variant_4cec70 = re::orig<int __cdecl(uint8_t* p)>(0x4cec70);
auto* const spawn_two_units_set_2c8_4cefe0 = re::orig<int __cdecl(uint8_t* p)>(0x4cefe0);
auto* const unit_check_11b_count_4cf3f0 = re::orig<int __cdecl(void* p)>(0x4cf3f0);
auto* const node_flag31_set_by_name_4cf470 = re::orig<int __cdecl(const void* name)>(0x4cf470);
auto* const node_flag31_clear_by_name_4cf4c0 = re::orig<int __cdecl(const void* name)>(0x4cf4c0);
auto* const melting_bridge_create_4cf5b0 = re::orig<uint32_t __cdecl(void* p, int which)>(0x4cf5b0);
auto* const call_4cf720_for_0_to_8_4cf700 = re::orig<int __cdecl(int a)>(0x4cf700);
auto* const c2m2_dust_effects_at_points_4cf8b0 = re::orig<int __cdecl(void* p)>(0x4cf8b0);
auto* const c2m2_base_d_flag4_set_4cfa30 = re::orig<void __cdecl()>(0x4cfa30);
auto* const c2m2_base_flag4_toggle_4cfa90 = re::orig<void __cdecl()>(0x4cfa90);
auto* const c2m2_corridor18_flag4_toggle_4cfb20 = re::orig<void __cdecl()>(0x4cfb20);
auto* const c2m2_corridor12_flag4_toggle_4cfbb0 = re::orig<void __cdecl()>(0x4cfbb0);
auto* const c2m2_corridor01_flag4_toggle_4cfc40 = re::orig<void __cdecl()>(0x4cfc40);
auto* const grid_visit_radius150_4cfcd0 = re::orig<int __cdecl(void* a)>(0x4cfcd0);
auto* const grid_visit_radius300_4cfe60 = re::orig<int __cdecl(void* a)>(0x4cfe60);
auto* const has_unit_type_9e_9f_4cfec0 = re::orig<int __cdecl()>(0x4cfec0);
auto* const c1m7_create_in_game_units_4d0bc0 = re::orig<void* __cdecl(void* p)>(0x4d0bc0);
auto* const send_12b_callback_4d0cd0 = re::orig<int __cdecl(int arg)>(0x4d0cd0);
auto* const c1m7_init_event_icons_4d0e50 = re::orig<int __cdecl(void* p)>(0x4d0e50);
auto* const c1m7_init_list_entries_74_4d0ec0 = re::orig<int __cdecl(void* p)>(0x4d0ec0);
auto* const c1m7_set_retrieval_zone_4d0f30 = re::orig<int __cdecl(void* p)>(0x4d0f30);
auto* const c1m7_update_4d0f80 = re::orig<int __cdecl(int a, uint32_t* p)>(0x4d0f80);
auto* const fn_4d1470 = re::orig<int __cdecl(int a, void* pv, uint32_t e)>(0x4d1470);
auto* const c1m7_protect_sigma5_4d1d40 = re::orig<int __cdecl(void* p)>(0x4d1d40);
auto* const c1m7_protect_escorts_4d1dc0 = re::orig<int __cdecl(void* p)>(0x4d1dc0);
auto* const c1m7_enable_escorts_4d2180 = re::orig<int __cdecl(void* p)>(0x4d2180);
auto* const c1m7_units_fade_421_4d2570 = re::orig<int __cdecl(int a, void* p)>(0x4d2570);
auto* const icon_timers_tick_4_4d2950 = re::orig<void __cdecl(void*)>(0x4d2950);
auto* const c1m7_nodes_aim_at_units_4d2af0 = re::orig<int __cdecl(void* p)>(0x4d2af0);
auto* const load_rope_fx01_sprites_4d2c60 = re::orig<void* __cdecl(void* p)>(0x4d2c60);
auto* const spawn_effects_table_4d3070 = re::orig<void __cdecl(void*)>(0x4d3070);
auto* const release_npc_88_c0_4d3270 = re::orig<int __cdecl(void* p)>(0x4d3270);
auto* const c1m7_wall_links_4d32d0 = re::orig<int __cdecl(int enable)>(0x4d32d0);
auto* const in_table_a8_4d35f0 = re::orig<int __cdecl(void* p, int value)>(0x4d35f0);
auto* const c1m7_resurrect_ensign_4d3680 = re::orig<int __cdecl(int, void* p)>(0x4d3680);
auto* const c1m7_halt_mission_4d36f0 = re::orig<void* __cdecl(void* p)>(0x4d36f0);
auto* const count_units_set_30_4d40d0 = re::orig<uint32_t __cdecl(int, void* p)>(0x4d40d0);
auto* const repeat_4d4170_while_1_4d4130 = re::orig<int __cdecl(int a, void* b)>(0x4d4130);
auto* const phase_enter_set_timer_4d4b00 = re::orig<int __cdecl(int a, void* p, int idx)>(0x4d4b00);
auto* const mission_state_reset_4d4b70 = re::orig<int __cdecl(int unused, void* p, int v)>(0x4d4b70);
auto* const foreach_node_cb_4d4c10_4d4bd0 = re::orig<int __cdecl(int name)>(0x4d4bd0);
auto* const markers_reached_by_units_4d4e70 = re::orig<int __cdecl(int, void* p)>(0x4d4e70);
auto* const unit_clear_flag200_send_263_4d4fc0 = re::orig<uint32_t __cdecl(int, void* p)>(0x4d4fc0);
auto* const icon_timers_tick_2_4d4ff0 = re::orig<void __cdecl(void*)>(0x4d4ff0);
auto* const load_fx01_sprite_354_4d5080 = re::orig<void* __cdecl(void* p)>(0x4d5080);
auto* const spawn_effects_table_4d5130 = re::orig<void __cdecl(void*)>(0x4d5130);
auto* const c3m1_create_flares_4d5290 = re::orig<int __cdecl(void* p, uint32_t lo, uint32_t hi)>(0x4d5290);
auto* const notify_three_on_4d6b00 = re::orig<int __cdecl(void* p)>(0x4d6b00);
auto* const notify_three_off_4d6ba0 = re::orig<int __cdecl(void* p)>(0x4d6ba0);
auto* const collect_computer_units_4d6c20 = re::orig<int __cdecl(void* p)>(0x4d6c20);
auto* const c3m2_enter_state0_4d6d10 = re::orig<int __cdecl(void* p, int arg)>(0x4d6d10);
auto* const fn_4d6d70 = re::orig<int __cdecl(void* p, int arg)>(0x4d6d70);
auto* const spawn_4f_scatter_1c13_4d7080 = re::orig<int __cdecl(const float* pos)>(0x4d7080);
auto* const marker_spawn_color_4d73c0 = re::orig<void* __cdecl(void* obj, const int* pos, uint32_t kind)>(0x4d73c0);
auto* const c3m2_generate_bug_4d7610 = re::orig<int __cdecl(void* p, const float* pos, int kind, int a4)>(0x4d7610);
auto* const c3m3_update_4d8e00 = re::orig<int __cdecl(int a, void* pv)>(0x4d8e00);
auto* const c3m3_mission_event_4d9560 = re::orig<int __cdecl(int a, void* pv, uint32_t e)>(0x4d9560);
auto* const c3m3_trigger_4d9d30 = re::orig<int __cdecl(int, void*, int)>(0x4d9d30);
auto* const c3m3_truck_event_4d9fd0 = re::orig<int __cdecl(int, void* p, int code)>(0x4d9fd0);
auto* const c3m3_create_in_game_units_4da0b0 = re::orig<int __cdecl(uint8_t* p)>(0x4da0b0);
auto* const c3m3_find_special_units_4da400 = re::orig<void* __cdecl(void* p)>(0x4da400);
auto* const c3m3_init_event_icons_4da540 = re::orig<void __cdecl(void*)>(0x4da540);
auto* const c3m3_init_list_entries_d8_4da660 = re::orig<int __cdecl(void* p)>(0x4da660);
auto* const c3m3_set_retrieval_zones_4da6d0 = re::orig<int __cdecl(void* p)>(0x4da6d0);
auto* const c3m3_set_retrieval_zone_ability_4da7e0 = re::orig<int __cdecl(void* p, int v)>(0x4da7e0);
auto* const in_table_100_4da820 = re::orig<int __cdecl(void* p, int value)>(0x4da820);
auto* const in_table_120_4da850 = re::orig<int __cdecl(void* p, int value)>(0x4da850);
auto* const light_pulse_update_4da940 = re::orig<void __cdecl(void*)>(0x4da940);
auto* const c3m3_enable_technician_4daa50 = re::orig<int __cdecl(void* p)>(0x4daa50);
auto* const c3m3_enable_students_4dab40 = re::orig<int __cdecl(void* p)>(0x4dab40);
auto* const units7_dispatch_262_4dabc0 = re::orig<int __cdecl(void* p, int v)>(0x4dabc0);
auto* const c3m3_student_truck_retrieved_4dac10 = re::orig<int __cdecl(void* p)>(0x4dac10);
auto* const c3m3_send_student_to_truck_4dad00 = re::orig<int __cdecl(void* p)>(0x4dad00);
auto* const c3m3_cheng_activates_psi_4db0e0 = re::orig<int __cdecl(void* p)>(0x4db0e0);
auto* const c3m3_restore_state_4dbf30 = re::orig<int __cdecl(int, void* p)>(0x4dbf30);
auto* const c3m3_halt_mission_4dc070 = re::orig<int __cdecl(void* p)>(0x4dc070);
auto* const c3m3_truck_release_4dc160 = re::orig<void* __cdecl(void* p)>(0x4dc160);
auto* const c3m3_load_truck_sprites_4dc1c0 = re::orig<int __cdecl(void* p)>(0x4dc1c0);
auto* const draw_quad_at_object_4dc2f0 = re::orig<void __cdecl(void*)>(0x4dc2f0);
auto* const set_flag_204_4dc610 = re::orig<int __cdecl(void* p, int value)>(0x4dc610);
auto* const c3m3_truck_unit_reset_4dc640 = re::orig<void __cdecl(void* p)>(0x4dc640);
auto* const fade_field_208_4dc700 = re::orig<void __cdecl(void* p)>(0x4dc700);
auto* const c3m3_assign_bug_holes_4dc8b0 = re::orig<int __cdecl(void* p)>(0x4dc8b0);
auto* const c3m4_update_4ddc50 = re::orig<int __cdecl(int a, void* p)>(0x4ddc50);
auto* const fn_4dde50 = re::orig<int __cdecl(int, void*, int)>(0x4dde50);
auto* const c3m4_create_in_game_units_4de200 = re::orig<int __cdecl(void* p)>(0x4de200);
auto* const c3m4_find_special_units_4de220 = re::orig<int __cdecl(void* p)>(0x4de220);
auto* const c3m4_init_event_icons_4de4d0 = re::orig<int __cdecl(void* p)>(0x4de4d0);
auto* const c3m4_init_list_entries_b8_4de5a0 = re::orig<int __cdecl(void* p)>(0x4de5a0);
auto* const c3m4_set_retrieval_zone_4de610 = re::orig<int __cdecl(void* p)>(0x4de610);
auto* const c3m4_set_retrieval_zone_ability_4de650 = re::orig<int __cdecl(void* p, int v)>(0x4de650);
auto* const list_set_flag1_slots_98_4de770 = re::orig<int __cdecl(void* p)>(0x4de770);
auto* const c3m4_find_user_nodes_4de7d0 = re::orig<void* __cdecl(void* p)>(0x4de7d0);
auto* const c3m4_consort_killed_4dea70 = re::orig<int __cdecl(void* p, int id)>(0x4dea70);
auto* const c3m4_update_battle_nodes_4ded30 = re::orig<int __cdecl(void* p)>(0x4ded30);
auto* const send_332_by_distance_4dedd0 = re::orig<int __cdecl(void* p)>(0x4dedd0);
auto* const c3m4_resend_consort_to_ramp_4df050 = re::orig<int __cdecl(void*)>(0x4df050);
auto* const c3m4_enable_dropship_4df3e0 = re::orig<int __cdecl(void* p)>(0x4df3e0);
auto* const clear_state_arrays_4df4c0 = re::orig<void* __cdecl(void* p)>(0x4df4c0);
auto* const c3m4_free_random_patrol_node_4df7e0 = re::orig<int __cdecl(void* p)>(0x4df7e0);
auto* const c3m4_change_repair_node_4df860 = re::orig<int __cdecl(void* p)>(0x4df860);
auto* const c3m4_free_random_bounce_node_4df8f0 = re::orig<int __cdecl(void* p)>(0x4df8f0);
auto* const send_272_clear_flags_4df970 = re::orig<uint32_t __cdecl(int id)>(0x4df970);
auto* const find_pair_index_4dfbe0 = re::orig<int __cdecl(void* p, int a, int b)>(0x4dfbe0);
auto* const c3m4_consort_bug_holes_4dfc30 = re::orig<int __cdecl(void* p)>(0x4dfc30);
auto* const c3m4_send_341_random_consort_4dfcd0 = re::orig<int __cdecl(void*)>(0x4dfcd0);
auto* const c3m4_set_camera_crew_ability_4dfdb0 = re::orig<int __cdecl(void* p, uint32_t v)>(0x4dfdb0);
auto* const c3m4_check_computer_units_4dfe70 = re::orig<int __cdecl(int)>(0x4dfe70);
auto* const c3m4_consort_respawn_state_4dff80 = re::orig<int __cdecl(void*, int)>(0x4dff80);
auto* const c3m4_respawn_step_4e0060 = re::orig<int __cdecl(int ctx, void* p)>(0x4e0060);
auto* const c3m4_halt_mission_4e0380 = re::orig<int __cdecl(void*)>(0x4e0380);
auto* const send_262_to_group_4e04c0 = re::orig<uint32_t __cdecl(void* p, int a)>(0x4e04c0);
auto* const c3m5_update_4e0ff0 = re::orig<int __cdecl(int a, void* p)>(0x4e0ff0);
auto* const fn_4e1280 = re::orig<int __cdecl(int ctx, void* pv, int evi)>(0x4e1280);
auto* const c3m5_create_in_game_units_4e16c0 = re::orig<int __cdecl(void* p)>(0x4e16c0);
auto* const c3m5_find_special_units_4e16e0 = re::orig<int __cdecl(void* p)>(0x4e16e0);
auto* const c3m5_init_event_icons = re::orig<void* __cdecl(void* p)>(0x4e17f0);
auto* const rdoor_entry_add_4e1810 = re::orig<int __cdecl(void* p)>(0x4e1810);
auto* const c3m5_set_retrieval_zone_4e1850 = re::orig<int __cdecl(void* p)>(0x4e1850);
auto* const c3m5_restart_consort_moving_4e1a60 = re::orig<int __cdecl(void* p)>(0x4e1a60);
auto* const c3m5_set_create_callbacks_4e1f60 = re::orig<uint32_t __cdecl(void* p)>(0x4e1f60);
auto* const c3m5_cheng_send_225_4e2250 = re::orig<int __cdecl(void* p)>(0x4e2250);
auto* const c3m5_consort_respawn_state_4e2300 = re::orig<int __cdecl(void* p, int state)>(0x4e2300);
auto* const dispatch_629_set_vec3_4e2440 = re::orig<void __cdecl(void* v)>(0x4e2440);
auto* const c3m5_resurrect_cheng_4e2490 = re::orig<int __cdecl(int /*a*/, void* p)>(0x4e2490);
auto* const c3m5_halt_mission_4e2690 = re::orig<int __cdecl(void* p)>(0x4e2690);
auto* const collect_type_22_by_34e_4e3430 = re::orig<int __cdecl(void* p)>(0x4e3430);
auto* const c1m6_change_state_1_4e3560 = re::orig<int __cdecl(void* p, int arg)>(0x4e3560);
auto* const c1m6_change_state_4e3580 = re::orig<int __cdecl(void* p, int state, int arg)>(0x4e3580);
auto* const fn_4e35f0 = re::orig<int __cdecl(void* pv, int a)>(0x4e35f0);
auto* const flag_40000_set_138_4e3e10 = re::orig<uint32_t __cdecl(int unused, void* p, int v)>(0x4e3e10);
auto* const clear_flag200000_4e3e60 = re::orig<void* __cdecl(int, void* b)>(0x4e3e60);
auto* const spawn_12_objects_4e4ed0 = re::orig<int __cdecl(void* p)>(0x4e4ed0);
auto* const units_follow_path_points_4e4fe0 =
    re::orig<int __cdecl(void* p, int, int key, const int* pos, const float* dir)>(0x4e4fe0);
auto* const spawn_type_19_pair_4e5190 = re::orig<int __cdecl(void* p)>(0x4e5190);
auto* const foreach_others_cb4d4c10_4e5290 = re::orig<int __cdecl(const void* key)>(0x4e5290);
auto* const foreach_others_cb4d4c70_4e52d0 = re::orig<int __cdecl(const void* key)>(0x4e52d0);
auto* const computer_units_15_dispatch_360_4e5310 = re::orig<int __cdecl()>(0x4e5310);
auto* const c3m6_create_dome_4e5370 = re::orig<int __cdecl(void* p)>(0x4e5370);
auto* const pulse_field134_by_cos_4e5470 = re::orig<void __cdecl(void* p)>(0x4e5470);
auto* const clear_and_flag40_4e5580 = re::orig<void* __cdecl(void* p)>(0x4e5580);
auto* const check_units_set_state5_4e6360 = re::orig<int __cdecl(void* p)>(0x4e6360);
auto* const computer_collect_types_22_0d_4e63c0 = re::orig<int __cdecl(void* p)>(0x4e63c0);
auto* const create_teleporter_effect_4e64d0 = re::orig<int __cdecl(void* p)>(0x4e64d0);
auto* const spw_reset_obj1e8_4e66e0 = re::orig<uint32_t __cdecl(void* p)>(0x4e66e0);
auto* const c3m7_create_queen_4e6790 = re::orig<int __cdecl(void* p)>(0x4e6790);
auto* const count_type_c4_to_2a8_4e6910 = re::orig<int __cdecl(void* p)>(0x4e6910);
auto* const timers_pulse_4e6980 = re::orig<int __cdecl(void* p)>(0x4e6980);
auto* const dispatch_637_161d_at_5b7f18_4e6a10 = re::orig<int __cdecl()>(0x4e6a10);
auto* const c1m1b_launch_v_start_4e9760 = re::orig<int __cdecl(int ctx, void* p)>(0x4e9760);
auto* const c1m1b_state_step_4e9810 = re::orig<int __cdecl(int /*ctx*/, void* /*p*/)>(0x4e9810);
auto* const set_flag1_send_1713_4e9980 = re::orig<uint32_t* __cdecl(uint32_t* a, int b)>(0x4e9980);
auto* const computer_types_2a_2c_collect_4e99a0 = re::orig<int __cdecl(void* p)>(0x4e99a0);
auto* const mission_update_4ea5d0 = re::orig<int __cdecl(int a, void* p)>(0x4ea5d0);
auto* const c1m1c_create_in_game_units_4ea7d0 = re::orig<int __cdecl()>(0x4ea7d0);
auto* const c1m1c_find_special_units_4ea7f0 = re::orig<int __cdecl(void* p)>(0x4ea7f0);
auto* const c1m1c_init_event_icons_4ea8b0 = re::orig<void* __cdecl(void* p)>(0x4ea8b0);
auto* const field130_reset_4ea8d0 = re::orig<void* __cdecl(void* p)>(0x4ea8d0);
auto* const set_flag1000_4ea8e0 = re::orig<uint32_t* __cdecl(int, uint32_t* flags, int c)>(0x4ea8e0);
auto* const c1m1c_units_touched_4ea910 = re::orig<int __cdecl(int ctx, void* pv)>(0x4ea910);
auto* const spw_entries_reset_5_4eae20 = re::orig<int __cdecl(void* p)>(0x4eae20);
auto* const computer_units_1c_scale_4eae80 = re::orig<int __cdecl()>(0x4eae80);
auto* const deploy_units_from_slots_4eafd0 = re::orig<int __cdecl(int /*a*/, void* p)>(0x4eafd0);
auto* const name_list_draw_4ed240 = re::orig<int __cdecl(void* ctx, void* st)>(0x4ed240);
auto* const dispatch_effect_1c13_4ed5b0 = re::orig<int __cdecl(int idx)>(0x4ed5b0);
auto* const ships_set_flag4_4ed6b0 = re::orig<void* __cdecl()>(0x4ed6b0);
auto* const orbit_camera_update_4ed6e0 = re::orig<void __cdecl()>(0x4ed6e0);
auto* const set_flags_clear_unit_bits_4ed860 = re::orig<int __cdecl()>(0x4ed860);
auto* const global_5b7ec8_get = re::orig<int __cdecl()>(0x4edae0);
auto* const global_5b7ef0_get = re::orig<int __cdecl()>(0x4eff90);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7ec4_get = re::orig<void* __cdecl()>(0x4f0020);
auto* const global_5b7ecc_get = re::orig<int __cdecl()>(0x4f0030);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const global_5b7f18_get = re::orig<int __cdecl()>(0x4f0090);
auto* const global_5b7f1c_get = re::orig<int __cdecl()>(0x4f00b0);
auto* const global_5b7f28_addr = re::orig<void* __cdecl()>(0x4f00d0);
auto* const global_5b7e90_field_94_4f0290 = re::orig<int __cdecl()>(0x4f0290);
auto* const zone_wall_mark_by_5b861c_4f0410 = re::orig<void __cdecl(uint8_t* a, uint8_t* node)>(0x4f0410);
auto* const rzone_foreach_others_4d4c70_4f0510 = re::orig<int __cdecl()>(0x4f0510);
auto* const global_5b861c_init_4f0570 = re::orig<int __cdecl()>(0x4f0570);
auto* const send_126_244_4f0c30 = re::orig<int __cdecl(int a)>(0x4f0c30);
auto* const global_5b82c8_get = re::orig<int __cdecl()>(0x4f0cc0);
auto* const node_foreach_others_set_flag31_4f15d0 = re::orig<int __cdecl(int, int)>(0x4f15d0);
auto* const grid_visit_collect_4f1610 = re::orig<int __cdecl(const float*, float, uint32_t, uint32_t, int)>(0x4f1610);
auto* const target_in_range_4f16d0 = re::orig<int __cdecl(int, int, const float*, float)>(0x4f16d0);
auto* const units_set_flag_800000_4f17d0 = re::orig<void __cdecl()>(0x4f17d0);
auto* const bug_holes_collect_5b8374_4f1860 = re::orig<int __cdecl()>(0x4f1860);
auto* const global_5b8374_addr = re::orig<uint32_t* __cdecl()>(0x4f18a0);
auto* const camera_control_end_4f1bc0 = re::orig<int __cdecl()>(0x4f1bc0);
auto* const camera_control_update_4f1c20 = re::orig<int __cdecl()>(0x4f1c20);
auto* const global_5b859c_addr = re::orig<void* __cdecl()>(0x4f1e20);
auto* const global_5b7e90_set_field_410_4f22f0 = re::orig<uint8_t* __cdecl()>(0x4f22f0);
auto* const sound_stream_close_then_play_field_74_4f2330 = re::orig<int __cdecl()>(0x4f2330);
auto* const global_5b7e90_field_77c_4f2580 = re::orig<int __cdecl()>(0x4f2580);
auto* const set_string_copy_4f25b0 = re::orig<char* __cdecl(int)>(0x4f25b0);
auto* const table_add_entry_4f2a80 = re::orig<int __cdecl(int, int, int)>(0x4f2a80);
auto* const table_entry_flag4_set_4f2d00 = re::orig<int __cdecl(int)>(0x4f2d00);
auto* const table_entry_deactivate_4f2da0 = re::orig<int __cdecl(int)>(0x4f2da0);
auto* const table_clear_flag4_4f2e60 = re::orig<void __cdecl(int id)>(0x4f2e60);
auto* const missioncont_unlock_rzone_4f3180 = re::orig<int __cdecl(int)>(0x4f3180);
auto* const global_5b7e84_get = re::orig<int __cdecl()>(0x4f3a30);
auto* const unit_send_263_clear_flags_4f3a40 = re::orig<int __cdecl(int)>(0x4f3a40);
auto* const sound_effect_load_4f42d0 = re::orig<int __cdecl(int)>(0x4f42d0);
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
auto* const list_entry_add_flags_400_4f78f0 = re::orig<int __cdecl(int)>(0x4f78f0);
auto* const list_entry_add_4f9b40 = re::orig<int __cdecl(void*, int, int, uint32_t, uint32_t, int)>(0x4f9b40);
auto* const list_delete_by_key_4f9c20 = re::orig<int __cdecl(int)>(0x4f9c20);
auto* const list_entry_set_flag20_4f9c70 = re::orig<int __cdecl(int)>(0x4f9c70);
auto* const list_entry_clear_flag20_4f9c90 = re::orig<int __cdecl(int)>(0x4f9c90);
auto* const list_entry_set_flag200_4f9cb0 = re::orig<int __cdecl(int, int)>(0x4f9cb0);
auto* const set_view_params_4f9ce0 = re::orig<int __cdecl(int, int, int, int, int)>(0x4f9ce0);
auto* const send_b1d_via_5b7efc_4f9d90 = re::orig<int __cdecl()>(0x4f9d90);
auto* const send_b1e_via_5b7efc_4f9db0 = re::orig<int __cdecl()>(0x4f9db0);
auto* const send_b23_then_b1f_1_4f9e00 = re::orig<int __cdecl()>(0x4f9e00);
auto* const send_b24_then_b1f_0_4f9e40 = re::orig<int __cdecl()>(0x4f9e40);
auto* const send_b28_then_b1e_4f9eb0 = re::orig<void __cdecl(int v)>(0x4f9eb0);
auto* const send_b2c_then_b21_4f9f30 = re::orig<int __cdecl(int)>(0x4f9f30);
auto* const heap_free_field8_4fa920 = re::orig<int __cdecl(void* p)>(0x4fa920);
auto* const lighting_sprites_load_4fbaf0 = re::orig<void* __cdecl(void* self)>(0x4fbaf0);
auto* const effect_spawn_near_camera_4fbcc0 = re::orig<void* __cdecl(uint8_t* p)>(0x4fbcc0);
auto* const strike_stop_4fbf20 = re::orig<void __cdecl(uint8_t* p)>(0x4fbf20);
auto* const pulse_color_4fbfb0 = re::orig<void __cdecl(void* p)>(0x4fbfb0);
auto* const height_raise_z_4fc030 = re::orig<void __cdecl(float*)>(0x4fc030);
auto* const sound_random_near_player_4fea60 = re::orig<int __cdecl(uint8_t* p)>(0x4fea60);
auto* const alloc_block_field4_500800 = re::orig<int __cdecl(void* p)>(0x500800);
auto* const heap_free_field4_500900 = re::orig<int __cdecl(void* p)>(0x500900);
auto* const scripted_sequence_load_51ad50 = re::orig<uint8_t* __cdecl(const char* path)>(0x51ad50);
auto* const free_entries_and_self_51b960 = re::orig<int __cdecl(void*)>(0x51b960);
auto* const table_instance_new_1f_51ba50 = re::orig<int __cdecl(int, int, int)>(0x51ba50);
auto* const table_entry_by_name_51bb70 = re::orig<char* __cdecl(uint8_t*, const char*)>(0x51bb70);
auto* const send_1213_to_5b7ffc_52cf50 = re::orig<int __cdecl(int, int)>(0x52cf50);
auto* const set_input_locked_52cfe0 = re::orig<int __cdecl(int)>(0x52cfe0);
auto* const send_1713_530c70 = re::orig<int __cdecl(int, int)>(0x530c70);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_seconds_avg = re::orig<float __cdecl()>(0x533f10);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const view_node_release_535950 = re::orig<int __cdecl(uint8_t* p)>(0x535950);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const timer_ms_add_e0_537530 = re::orig<void* __cdecl(int, int, int*, int)>(0x537530);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const ref_block_new_537910 = re::orig<void* __cdecl(void*, int)>(0x537910);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const list_869d20_add_entry_539020 =
    re::orig<void* __cdecl(int, int, const int*, const int*, const int*, const int*, int)>(0x539020);
auto* const object_remove_by_key_5391e0 = re::orig<int __cdecl(int)>(0x5391e0);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(int, int)>(0x53a010);
auto* const list_init = re::orig<void __cdecl(void* list)>(0x53bf30);
auto* const list_next = re::orig<void* __cdecl(void* list, void* node)>(0x53bf90);
auto* const list_first = re::orig<void* __cdecl(void* list)>(0x53c140);
auto* const vec3_dist_sq_53c960 = re::orig<double __cdecl(const float*, const float*)>(0x53c960);
auto* const vec3_distance_53c990 = re::orig<double __cdecl(const float*, const float*)>(0x53c990);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const vec3_normalize_53ca50 = re::orig<double __cdecl(float*)>(0x53ca50);
auto* const vec4_normalize_53cd80 = re::orig<void __cdecl(float*)>(0x53cd80);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const obj_nearest_by_name1c_54aa40 = re::orig<int __cdecl(void*, const char*, const float*, void*)>(0x54aa40);
auto* const obj_nearest_by_name1c_c8_54ab50 =
    re::orig<int __cdecl(uint8_t* p, const char* name, const float* pos, void** out)>(0x54ab50);
auto* const obj_nearest_by_name8_54ad00 = re::orig<int __cdecl(int, const char*, const float*, void**)>(0x54ad00);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_rand_54e0bf = re::orig<int __cdecl()>(0x54e0bf);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
}  // namespace

// Nachrichtenfunktion des Tabelleneintrags 0x12 (eingetragen in text_4c.cpp, table_entry_set_12_4c5290), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, sample_stop_4f4c70, sample_free_by_mask_4f4590,
// sound_stream_close_all_4f5230; Texte "C2M4:_Destroy", "C2M4:_Create"; 3 Sprungtabellen als cmp/je-Kette. naked asm
// 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4c52f0
__declspec(naked) int __cdecl entry_12_message_4c52f0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x44
        push ebx
        mov ebx, dword ptr [esp + 0x4c]
        push ebp
        mov ebp, dword ptr [esp + 0x5c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x68]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x60]
        cmp eax, 0x927
        ja L_4c5da6
        cmp eax, 0x927
        jz L_4c5d6d
        cmp eax, 0x915
        ja L_4c5bec
        jz L_4c5bdd
        cmp eax, 0x8
        ja L_4c5983
        jz L_4c584c
        dec eax
        jz L_4c54fc
        dec eax
        jnz L_4c6623
        push 0x573004
        call dword ptr [bt_log]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x110]
        mov ebx, 0x4
    L_4c5369:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4c5379
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4c5379:
        add edi, 0x4
        dec ebx
        jnz L_4c5369
        push 0x8000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea edi, dword ptr [esi + 0xc]
        mov ebp, 0x6
        xor ebx, ebx
    L_4c539b:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4c53ac
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4c53ac:
        add edi, 0x4
        dec ebp
        jnz L_4c539b
        lea ebp, dword ptr [esi + 0x1c0]
        lea edi, dword ptr [esi + 0x6c]
        mov dword ptr [esp + 0x10], 0x6
    L_4c53c3:
        mov eax, dword ptr [edi - 0x30]
        cmp eax, ebx
        jz L_4c53d6
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi - 0x30], ebx
    L_4c53d6:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4c53e7
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4c53e7:
        mov eax, dword ptr [ebp]
        cmp eax, ebx
        jz L_4c53fa
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [ebp], ebx
    L_4c53fa:
        mov eax, dword ptr [esp + 0x10]
        add edi, 0x4
        add ebp, 0xac
        dec eax
        mov dword ptr [esp + 0x10], eax
        jnz L_4c53c3
        lea edi, dword ptr [esi + 0xd8]
        mov ebp, 0xa
    L_4c5419:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4c5429
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4c5429:
        add edi, 0x4
        dec ebp
        jnz L_4c5419
        lea edi, dword ptr [esi + 0x5d8]
        mov ebp, 0xa
    L_4c543a:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4c544a
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4c544a:
        add edi, 0x4
        dec ebp
        jnz L_4c543a
        lea edi, dword ptr [esi + 0x100]
        mov ebp, 0x3
    L_4c545b:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4c546b
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4c546b:
        add edi, 0x4
        dec ebp
        jnz L_4c545b
        xor edi, edi
        lea ebp, dword ptr [esi + 0x13c]
    L_4c5479:
        mov eax, dword ptr [esi + 0x8]
        mov edx, 0x1
        mov ecx, edi
        shl edx, cl
        test edx, eax
        jnz L_4c5499
        mov eax, dword ptr [ebp]
        cmp eax, ebx
        jz L_4c5499
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
    L_4c5499:
        inc edi
        add ebp, 0x4
        cmp edi, 0x3
        jc L_4c5479
        test byte ptr [esi + 0x8], 0x8
        jnz L_4c54c1
        mov eax, dword ptr [esi + 0x138]
        cmp eax, ebx
        jz L_4c54c1
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0x138], ebx
    L_4c54c1:
        mov eax, dword ptr [esi + 0x5d0]
        cmp eax, ebx
        jz L_4c54da
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x5d0], ebx
    L_4c54da:
        mov eax, dword ptr [esi + 0xc0]
        cmp eax, ebx
        jz L_4c6623
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc0], ebx
        jmp L_4c6623
    L_4c54fc:
        push 0x572ff4
        call dword ptr [bt_log]
        mov ecx, 0x18c
        xor eax, eax
        mov edi, esi
        xor ebx, ebx
        rep stosd
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x8], ebx
        mov dword ptr [esi + 0x9c], ebx
        mov dword ptr [esi + 0xa0], ebx
        mov dword ptr [esi + 0xa4], ebx
        mov dword ptr [esi + 0xa8], ebx
        mov dword ptr [esi + 0xac], ebx
        mov dword ptr [esi + 0xb0], ebx
        mov dword ptr [esi + 0xb4], ebx
        mov dword ptr [esi + 0xb8], ebx
        push esi
        mov dword ptr [esi + 0xbc], ebx
        call dword ptr [c2m4_set_retrieval_zones_4c78c0]
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc8], ebx
        mov dword ptr [esi + 0xcc], ebx
        add esp, 0x8
        mov dword ptr [esi + 0xd0], ebx
        mov dword ptr [esi + 0xd4], ebx
        or eax, 0xffffffff
        mov dword ptr [esi + 0x10c], ebx
        mov dword ptr [esi + 0x110], eax
        mov dword ptr [esi + 0x114], eax
        mov ecx, 0x3
        mov dword ptr [esi + 0x118], eax
        mov dword ptr [esi + 0x11c], eax
        mov dword ptr [esi + 0x120], ebx
        lea eax, dword ptr [esi + 0x13c]
    L_4c55b0:
        mov dword ptr [eax - 0x18], ebx
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        jnz L_4c55b0
        mov dword ptr [esi + 0x138], ebx
        mov dword ptr [esi + 0x130], ebx
        mov dword ptr [esi + 0x134], ebx
        mov dword ptr [esi + 0x148], ebx
        mov dword ptr [esi + 0x14c], ebx
        mov dword ptr [esi + 0x150], ebx
        mov dword ptr [esi + 0x154], ebx
        mov dword ptr [esi + 0x158], ebx
        mov dword ptr [esi + 0x564], ebx
        mov dword ptr [esi + 0x584], ebx
        push 0x572670
        mov dword ptr [esi + 0x588], ebx
        mov dword ptr [esi + 0x5a8], ebx
        mov dword ptr [esi + 0x5ac], ebx
        mov dword ptr [esi + 0x5cc], ebx
        mov dword ptr [esi + 0x5d0], ebx
        mov dword ptr [esi + 0x5d4], ebx
        mov dword ptr [esi + 0x624], ebx
        mov dword ptr [esi + 0x608], ebx
        mov dword ptr [esi + 0x60c], ebx
        mov dword ptr [esi + 0x610], ebx
        mov dword ptr [esi + 0x614], ebx
        mov dword ptr [esi + 0x618], ebx
        mov dword ptr [esi + 0x61c], ebx
        mov dword ptr [esi + 0x620], ebx
        call dword ptr [vec4_normalize_53cd80]
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x8000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        mov ecx, dword ptr [esp + 0x64]
        push 0x1
        push ebx
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0xc0], eax
        add esp, 0x1c
        lea eax, dword ptr [esi + 0xc]
        mov ecx, 0x6
    L_4c568a:
        mov dword ptr [eax + 0x18], ebx
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        jnz L_4c568a
        lea edi, dword ptr [esi + 0x6c]
        mov ebp, 0x6
    L_4c569d:
        push 0x571a54
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x571a30
        mov dword ptr [edi - 0x30], eax
        call dword ptr [scripted_sequence_load_51ad50]
        mov dword ptr [edi], eax
        mov dword ptr [edi - 0x18], ebx
        mov dword ptr [edi + 0x18], ebx
        add esp, 0x8
        add edi, 0x4
        dec ebp
        jnz L_4c569d
        push 0x572fd0
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x572fa8
        mov dword ptr [esi + 0x10], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x572f88
        mov dword ptr [esi + 0x14], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x572f68
        mov dword ptr [esi + 0x18], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x572f44
        mov dword ptr [esi + 0xc], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x572f20
        mov dword ptr [esi + 0x1c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x18
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x20], eax
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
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
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x572f00
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x572ee4
        call dword ptr [bt_log]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c2m4_create_ingame_units_4c7420]
        push esi
        call dword ptr [c2m4_find_special_units_4c7460]
        push esi
        call dword ptr [c2m4_init_event_icons_4c75f0]
        push esi
        call dword ptr [c2m4_list_entries_add_4c7750]
        push esi
        call dword ptr [c2m4_water_drum_create_4c99b0]
        push esi
        call dword ptr [c2m4_dam_waterfall_create_4ca760]
        push ebx
        push esi
        call dword ptr [send_262_to_group_4ca450]
        push 0x1
        push esi
        call dword ptr [c2m4_camera_crew_protection_4c7bb0]
        call dword ptr [c2m4_set_heli_pad_ability_4c7a00]
        call dword ptr [bug_holes_collect_5b8374_4f1860]
        push esi
        call dword ptr [c2m4_airstrip_unit_id_4c75a0]
        add esp, 0x40
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        add esp, 0x8
        jmp L_4c6623
    L_4c584c:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xc4]
        xor ebx, ebx
        fstp dword ptr [esi + 0xc4]
        test byte ptr [esi], 0x2
        jz L_4c589b
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10c]
        fst dword ptr [esi + 0x10c]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4c589b
        push 0x572ec8
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x10c], ebx
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi], eax
    L_4c589b:
        mov eax, dword ptr [esp + 0x58]
        push esi
        push eax
        call dword ptr [c2m4_update_4c6760]
        add esp, 0x8
        xor edi, edi
        lea ebp, dword ptr [esi + 0x164]
    L_4c58b1:
        test byte ptr [ebp - 0x8], 0x1
        jz L_4c5903
        mov ecx, dword ptr [esp + 0x58]
        push edi
        push esi
        push ecx
        call dword ptr [c2m4_farm_update_4c7f90]
        mov eax, dword ptr [ebp + 0x10]
        add esp, 0xc
        cmp eax, ebx
        jz L_4c58d2
        cmp eax, 0x1
        jnz L_4c5903
    L_4c58d2:
        push edi
        push esi
        call dword ptr [c2m4_farm_find_unit_in_range_4c9e60]
        add esp, 0x8
        cmp eax, ebx
        jz L_4c5903
        push 0x2
        push eax
        push edi
        push esi
        call dword ptr [c2m4_farm_settler_done_4c8f90]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4c5903
        lea edx, dword ptr [edi + 0x1]
        push edx
        push 0x572ea8
        call dword ptr [bt_log]
        add esp, 0x8
    L_4c5903:
        mov eax, dword ptr [ebp - 0x8]
        test ah, 0x10
        jz L_4c5943
        push edi
        push esi
        call dword ptr [entry_volume_update_4c9560]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x1000000
        jz L_4c5943
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebp]
        fst dword ptr [ebp]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4c5943
        push edi
        push esi
        mov dword ptr [ebp], ebx
        call dword ptr [computer_units_send_266_4c9860]
        add esp, 0x8
    L_4c5943:
        inc edi
        add ebp, 0xac
        cmp edi, 0x6
        jc L_4c58b1
        mov eax, dword ptr [esi]
        test ah, 0x2
        jz L_4c5963
        push esi
        call dword ptr [spw_types_blend_step_4c9ae0]
        add esp, 0x4
    L_4c5963:
        call dword ptr [global_5b859c_addr]
        cmp eax, ebx
        jz L_4c6623
        test byte ptr [eax], 0x1
        jz L_4c6623
        call dword ptr [camera_control_update_4f1c20]
        jmp L_4c6623
    L_4c5983:
        cmp eax, 0x913
        jnz L_4c6623
        xor ebx, ebx
        cmp edi, ebx
        jz L_4c6623
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4c6623
        test dword ptr [edi + 0x18], 0x10000
        jz L_4c5bd0
        call dword ptr [send_11b_49adc0]
        cmp eax, ebx
        jz L_4c5bd0
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [eax + 0x8]
        cmp ecx, edx
        jnz L_4c5bd0
        mov edx, dword ptr [esp + 0x64]
        push 0x56dd80
        lea ebp, dword ptr [edx + 0x44]
        push ebp
        mov dword ptr [esp + 0x64], ebp
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4c5a23
        cmp dword ptr [esi + 0xd0], 0x3
        jnz L_4c5a23
        mov eax, dword ptr [esi]
        test ah, 0x1
        jnz L_4c5a23
        mov eax, dword ptr [edi + 0x1c]
        cmp eax, 0x74
        jz L_4c5a07
        cmp eax, 0x75
        jnz L_4c5a23
    L_4c5a07:
        mov ecx, dword ptr [esp + 0x58]
        mov eax, dword ptr [edi + 0x10]
        push 0x100
        push esi
        push ecx
        mov dword ptr [esi + 0x148], eax
        call dword ptr [fn_4c6c40]
        add esp, 0xc
    L_4c5a23:
        cmp dword ptr [edi + 0x1c], 0x8b
        jnz L_4c5a3b
        mov edx, dword ptr [esp + 0x58]
        push ebp
        push esi
        push edx
        call dword ptr [c2m4_camera_comment_4ca150]
        add esp, 0xc
    L_4c5a3b:
        xor edi, edi
        lea ebp, dword ptr [esi + 0x15c]
    L_4c5a43:
        test byte ptr [ebp], 0x1
        jz L_4c5a7f
        mov eax, dword ptr [edi*4 + 0x572478]
        mov ecx, dword ptr [esp + 0x5c]
        push eax
        push ecx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4c5a98
        mov edx, dword ptr [edi*4 + 0x572490]
        mov eax, dword ptr [esp + 0x5c]
        push edx
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4c5b8f
    L_4c5a7f:
        inc edi
        add ebp, 0xac
        cmp edi, 0x6
        jc L_4c5a43
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4c5a98:
        lea eax, dword ptr [edi*8]
        sub eax, edi
        lea ecx, dword ptr [eax + eax*2]
        lea edx, dword ptr [edi + ecx*2]
        test byte ptr [esi + edx*4 + 0x15c], 0x2
        jnz L_4c5bd0
        mov eax, dword ptr [esp + 0x58]
        push edi
        push 0x2
        push esi
        push eax
        call dword ptr [c2m4_farm_event_4c83f0]
        mov eax, dword ptr [esi + 0xd0]
        add esp, 0x10
        cmp eax, 0x7
        jnz L_4c5aeb
        mov eax, dword ptr [esi + 0x158]
        inc eax
        mov dword ptr [esi + 0x158], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4c5aeb:
        mov edx, dword ptr [esi + 0x154]
        inc edx
        mov eax, edx
        mov dword ptr [esi + 0x154], edx
        cmp eax, 0x6
        jnz L_4c5b2b
        push 0x1
        push ebx
        push 0x2f9
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0xc4], ebx
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4c5b2b:
        cmp dword ptr [esi + 0xd0], 0x6
        jnz L_4c5bd0
        cmp eax, 0x6
        ja L_4c5bd0
        push 0x309
        call dword ptr [locale_get_string]
        mov edi, dword ptr [esi + 0x154]
        add esp, 0x4
        mov ecx, 0x6
        sub ecx, edi
        push eax
        push ecx
        push 0x6
        push 0x2f9
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x18
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4c5b8f:
        lea eax, dword ptr [edi*8]
        sub eax, edi
        lea edx, dword ptr [eax + eax*2]
        lea eax, dword ptr [edi + edx*2]
        cmp dword ptr [esi + eax*4 + 0x174], 0x2
        jnz L_4c5bd0
        mov ecx, dword ptr [esp + 0x68]
        push 0x3
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push edi
        push esi
        call dword ptr [c2m4_farm_settler_done_4c8f90]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4c5bd0
        inc edi
        push edi
        push 0x572e80
        call dword ptr [bt_log]
        add esp, 0x8
    L_4c5bd0:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4c5bdd:
        push 0x572e68
        call dword ptr [bt_log]
        jmp L_4c6620
    L_4c5bec:
        add eax, 0xfffff6e8
        cmp eax, 0x4
        ja L_4c6623
        cmp eax, 0
        je L_4c5d17
        cmp eax, 1
        je L_4c5d55
        cmp eax, 2
        je L_4c5c01
        cmp eax, 3
        je L_4c6623
        cmp eax, 4
        je L_4c6623
        int 3  // Sprungtabelle 0x4c6658 (5 Einträge), eax vorher geprüft
    L_4c5c01:
        push ebp
        push 0x572e44
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x120]
        add esp, 0x8
        cmp ebp, eax
        jnz L_4c5c58
        push 0x572e2c
        call dword ptr [bt_log]
        push 0x306
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0xc
        push 0x0
    L_4c5c38:
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [c2m4_halt_mission_4ca720]
        add esp, 0x14
        jmp L_4c6623
    L_4c5c58:
        push ebp
        push esi
        push ebx
        call dword ptr [c2m4_comment_clear_4ca220]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_4c5c9d
        push 0x572e10
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x134]
        add esp, 0x4
        inc edx
        mov dword ptr [esi + 0x134], edx
        mov ecx, dword ptr [esi + 0x130]
        mov eax, edx
        cmp eax, ecx
        jnz L_4c6623
        push esi
        call dword ptr [c2m4_hide_camera_icons_4ca100]
        jmp L_4c6620
    L_4c5c9d:
        push ebp
        push esi
        call dword ptr [c2m4_settler_killed_4c91b0]
        add esp, 0x8
        test eax, eax
        jnz L_4c6623
        push ebp
        call dword ptr [send_11a_49ad60]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4c6623
        mov eax, dword ptr [eax + 0x1c]
        cmp eax, 0x74
        jz L_4c5cd3
        cmp eax, 0x75
        jnz L_4c6623
    L_4c5cd3:
        push 0x572df8
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x14c], ebp
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x2
        jnz L_4c6623
        call dword ptr [count_units_74_75_no_21c_4c9950]
        test eax, eax
        jnz L_4c6623
        push 0x307
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        push ebx
        jmp L_4c5c38
    L_4c5d17:
        push ebp
        push 0x572dd4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x150]
        add esp, 0x8
        cmp edi, eax
        jnz L_4c6623
        push 0x572db0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x10
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xc4], 0x0
        jmp L_4c6623
    L_4c5d55:
        push 0x572d94
        call dword ptr [bt_log]
        push esi
        call dword ptr [c2m4_halt_mission_4ca720]
        add esp, 0x8
        jmp L_4c6623
    L_4c5d6d:
        push ebp
        push 0x572d74
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x120]
        add esp, 0x8
        cmp ebp, eax
        jnz L_4c6623
        test byte ptr [esi], 0x80
        jnz L_4c6623
        push 0x80
        push esi
        push ebx
        call dword ptr [fn_4c6c40]
        add esp, 0xc
        jmp L_4c6623
    L_4c5da6:
        cmp eax, 0xc13
        ja L_4c61d0
        jz L_4c5ff8
        add eax, 0xfffff6d8
        cmp eax, 0x11
        ja L_4c6623
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4c6680]
        cmp ecx, 0
        je L_4c5f3f
        cmp ecx, 1
        je L_4c5dd4
        cmp ecx, 2
        je L_4c5f9f
        cmp ecx, 3
        je L_4c5fdf
        cmp ecx, 4
        je L_4c6623
        int 3  // Sprungtabelle 0x4c666c (5 Einträge), ecx vorher geprüft
    L_4c5dd4:
        fld dword ptr [ebp + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ebp + 0x8]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [ebp + 0x14]
        mov edx, dword ptr [ebp]
        push 0x572d58
        fstp dword ptr [esp + 0x28]
        fld dword ptr [ebp + 0x18]
        fstp dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x18], edx
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xd0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_4c5e9d
        mov edx, dword ptr [esi + 0x28]
        xor ebx, ebx
        cmp edx, ebx
        jz L_4c5e66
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
        mov dword ptr [esp + 0x4c], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x50], 0x11
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
    L_4c5e66:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [esi + 0x9c], eax
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0xa0], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esi + 0xa4], edx
        mov dword ptr [esi + 0xac], eax
        mov dword ptr [esi + 0xb0], ecx
        jmp L_4c6623
    L_4c5e9d:
        cmp eax, 0x2
        jnz L_4c6623
        push 0x5
        push esi
        call dword ptr [c2m4_set_camera_crew_ability_4c7af0]
        mov edx, dword ptr [esi + 0x62c]
        push edx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        mov eax, dword ptr [esi + 0x62c]
        push 0x5
        push eax
        call dword ptr [c2m4_set_retrieval_zone_ability_4c7980]
        push esi
        call dword ptr [c2m4_enable_camera_crew_4c7a60]
        push 0x1
        push esi
        call dword ptr [send_262_to_group_4ca450]
        mov edx, dword ptr [esi + 0x2c]
        xor ebx, ebx
        add esp, 0x20
        cmp edx, ebx
        jz L_4c6623
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esi, 0x120
        rep stosd
        mov ecx, dword ptr [esi + 0x10]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0x68]
        inc ecx
        mov dword ptr [esp + 0x38], ecx
        mov ecx, dword ptr [esp + 0x64]
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x48], edx
        mov edx, dword ptr [esp + 0x58]
        push ecx
        push eax
        push ebx
        push edx
        push 0xf4
        mov dword ptr [esp + 0x40], ebp
        mov dword ptr [esp + 0x48], esi
        mov dword ptr [esp + 0x50], 0x14
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4c6623
    L_4c5f3f:
        push 0x572d28
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x10000000
        mov eax, 0x56e3ac
        jnz L_4c5f5f
        mov eax, 0x56e3a4
    L_4c5f5f:
        push eax
        push 0x572d00
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x8000000
        mov eax, 0x56e3ac
        jnz L_4c5f80
        mov eax, 0x56e3a4
    L_4c5f80:
        push eax
        push 0x572cd4
        call dword ptr [bt_log]
        push 0x10000000
        push esi
        push ebx
        call dword ptr [fn_4c6c40]
        add esp, 0x14
        jmp L_4c6623
    L_4c5f9f:
        push 0x572cbc
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x62c]
        add esp, 0x4
        cmp ebp, eax
        jnz L_4c6623
        push 0x572c98
        call dword ptr [bt_log]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x62c]
        or edx, 0x20
        push eax
        mov dword ptr [esi], edx
        call dword ptr [table_clear_flag4_4f2e60]
        add esp, 0x8
        jmp L_4c6623
    L_4c5fdf:
        push 0x572c84
        call dword ptr [bt_log]
        push esi
        push ebx
        call dword ptr [send_21c_release_units_4ca660]
        add esp, 0xc
        jmp L_4c6623
    L_4c5ff8:
        push edi
        push ebp
        push 0x572c48
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0xc
        cmp edi, eax
        jnz L_4c602f
        test byte ptr [esi], 0x4
        jnz L_4c6623
        push 0x4
        push esi
        push ebx
        call dword ptr [fn_4c6c40]
        add esp, 0xc
        mov dword ptr [esi + 0x28], 0x0
        jmp L_4c6623
    L_4c602f:
        cmp edi, dword ptr [esi + 0x14]
        jnz L_4c6060
        push 0x572c28
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x62c]
        push ecx
        call dword ptr [table_entry_deactivate_4f2da0]
        mov edx, dword ptr [esi + 0x62c]
        push 0x1
        push edx
        call dword ptr [c2m4_set_retrieval_zone_ability_4c7980]
        add esp, 0x10
        jmp L_4c6623
    L_4c6060:
        cmp edi, dword ptr [esi + 0x18]
        jnz L_4c60e3
        mov ebx, dword ptr [esi]
        push 0x1
        or ebx, 0x10000
        push esi
        mov dword ptr [esi], ebx
        call dword ptr [obj_120_toggle_20000_4ca4e0]
        mov eax, dword ptr [esi + 0x118]
        add esp, 0x8
        xor ebx, ebx
        cmp eax, -0x1
        jnz L_4c60bf
        push 0x572c08
        call dword ptr [bt_log]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56fc4c
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0xc
        cmp eax, ebx
        jz L_4c60bf
        add eax, 0x10
        push eax
        push 0xf6
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [esi + 0x118], eax
    L_4c60bf:
        push 0x1
        push ebx
        push 0x2f9
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0xc4], ebx
        jmp L_4c6623
    L_4c60e3:
        cmp edi, dword ptr [esi + 0x1c]
        jnz L_4c6128
        test dword ptr [esi], 0x20000000
        jnz L_4c60ff
        push 0x20000000
        push esi
        push ebx
        call dword ptr [fn_4c6c40]
        add esp, 0xc
    L_4c60ff:
        push 0x1
        push 0x9
        push 0x2f9
        mov dword ptr [esi + 0xd0], 0x9
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4c6623
    L_4c6128:
        cmp edi, dword ptr [esi + 0x20]
        jnz L_4c613c
        push 0x572be0
        call dword ptr [bt_log]
        jmp L_4c6620
    L_4c613c:
        mov edx, dword ptr [esp + 0x68]
        xor ebx, ebx
        xor edi, edi
        lea eax, dword ptr [esi + 0x6c]
        lea ecx, dword ptr [esi + 0x15c]
    L_4c614d:
        test byte ptr [ecx], 0x1
        jz L_4c615b
        cmp edx, dword ptr [eax - 0x30]
        jz L_4c616f
        cmp edx, dword ptr [eax]
        jz L_4c61b3
    L_4c615b:
        inc edi
        add eax, 0x4
        add ecx, 0xac
        cmp edi, 0x6
        jc L_4c614d
        jmp L_4c6623
    L_4c616f:
        lea ecx, dword ptr [edi + 0x1]
        push ecx
        push 0x572bc0
        call dword ptr [bt_log]
        lea eax, dword ptr [edi*8]
        add esp, 0x8
        sub eax, edi
        lea edx, dword ptr [eax + eax*2]
        lea eax, dword ptr [edi + edx*2]
        test byte ptr [esi + eax*4 + 0x15c], 0x40
        jnz L_4c61aa
        mov ecx, dword ptr [esp + 0x58]
        push edi
        push 0x40
        push esi
        push ecx
        call dword ptr [c2m4_farm_event_4c83f0]
        add esp, 0x10
    L_4c61aa:
        mov dword ptr [esi + edi*4 + 0x54], ebx
        jmp L_4c6623
    L_4c61b3:
        lea edx, dword ptr [edi + 0x1]
        push edx
        push 0x572b9c
        call dword ptr [bt_log]
        add esp, 0x8
        mov dword ptr [esi + edi*4 + 0x84], ebx
        jmp L_4c6623
    L_4c61d0:
        cmp eax, 0xc1c
        jz L_4c6602
        cmp eax, 0x1413
        jz L_4c655c
        cmp eax, 0x1717
        jnz L_4c6623
        push ebp
        push edi
        push 0x572b58
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4c6623
        xor ebx, ebx
        cmp ebp, 0x572308
        jnz L_4c6265
        push 0x572b24
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x62c]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x8
        mov dword ptr [esi + 0xd0], 0x2
        push 0x1
        push 0x2
    L_4c623e:
        push 0x2f9
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x10c], ebx
        jmp L_4c6623
    L_4c6265:
        cmp ebp, 0x572320
        jnz L_4c62b6
        push 0x572aec
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0xe0]
        push ecx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov edx, dword ptr [esi + 0x104]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x104]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        push esi
        call dword ptr [c2m4_show_camera_icons_4ca0b0]
        add esp, 0x18
        mov dword ptr [esi + 0xd0], 0x3
        push 0x1
        push 0x3
        jmp L_4c623e
    L_4c62b6:
        cmp ebp, 0x572338
        jnz L_4c6304
        push 0x572ab0
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0xe4]
        push ecx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov edx, dword ptr [esi + 0x108]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x108]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x14
        mov dword ptr [esi + 0xd0], 0x4
        push 0x1
        push 0x4
        jmp L_4c652f
    L_4c6304:
        cmp ebp, 0x572350
        jnz L_4c632a
        push 0x572a60
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x10c], ebx
        jmp L_4c6623
    L_4c632a:
        cmp ebp, 0x572368
        jnz L_4c6377
        push 0x572a24
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x80
        jnz L_4c654b
        test ah, 0x40
        jz L_4c654b
        mov ecx, dword ptr [esp + 0x58]
        push 0x8000
        push esi
        push ecx
        call dword ptr [fn_4c6c40]
        mov eax, dword ptr [esi]
        add esp, 0xc
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x10c], ebx
        jmp L_4c6623
    L_4c6377:
        cmp ebp, 0x572380
        jnz L_4c639d
        push 0x5729d4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x10c], ebx
        jmp L_4c6623
    L_4c639d:
        cmp ebp, 0x572398
        jnz L_4c63df
        push 0x57299c
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x100]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x100]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x10
        mov dword ptr [esi + 0xd0], 0x5
        push 0x1
        push 0x5
        jmp L_4c652f
    L_4c63df:
        cmp ebp, 0x5723b0
        jnz L_4c64d9
        push 0x57295c
        call dword ptr [bt_log]
        call dword ptr [units_set_flag_800000_4f17d0]
        call dword ptr [camera_control_end_4f1bc0]
        mov ebp, dword ptr [esi + 0x2b4]
        mov ecx, dword ptr [esi + 0x2e8]
        push 0x2
        or ebp, 0x10
        push ebx
        push esi
        mov dword ptr [esi + 0x2b4], ebp
        mov dword ptr [esi + 0x2f0], ecx
        mov dword ptr [esi + 0x2f8], 0xffffffff
        call dword ptr [c2m4_settlers_for_farm_protection_4c7c50]
        lea edx, dword ptr [esi + 0xe8]
        add esp, 0x10
        xor edi, edi
        mov dword ptr [esp + 0x10], edx
        lea ebp, dword ptr [esi + 0x15c]
    L_4c6442:
        cmp edi, 0x2
        jz L_4c6475
        lea eax, dword ptr [edi + 0x1]
        push eax
        push 0x572944
        call dword ptr [bt_log]
        mov edx, dword ptr [ebp]
        mov ecx, dword ptr [esp + 0x18]
        or edx, 0x1
        mov dword ptr [ebp], edx
        mov edx, dword ptr [ecx]
        push edx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        push 0x1
        push edi
        call dword ptr [c2m4_farm_beacon_toggle_4c89a0]
        add esp, 0x14
    L_4c6475:
        mov edx, dword ptr [esp + 0x10]
        inc edi
        add edx, 0x4
        add ebp, 0xac
        cmp edi, 0x6
        mov dword ptr [esp + 0x10], edx
        jc L_4c6442
        push 0x309
        mov dword ptr [esi + 0xd0], 0x6
        call dword ptr [locale_get_string]
        mov edx, dword ptr [esi + 0x154]
        add esp, 0x4
        push eax
        mov eax, 0x6
        sub eax, edx
        push eax
        push 0x6
        push 0x2f9
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x18
        jmp L_4c6545
    L_4c64d9:
        cmp ebp, 0x5723d8
        jnz L_4c650c
        push 0x572900
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x8000000
        jnz L_4c6545
        mov ecx, dword ptr [esp + 0x58]
        push 0x8000000
        push esi
        push ecx
        call dword ptr [fn_4c6c40]
        add esp, 0xc
        jmp L_4c6545
    L_4c650c:
        cmp ebp, 0x5723f0
        jnz L_4c654b
        push 0x5728c0
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0xd0], 0x7
        push 0x1
        push 0x7
    L_4c652f:
        push 0x2f9
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4c6545:
        mov dword ptr [esi + 0xc4], ebx
    L_4c654b:
        mov eax, dword ptr [esi]
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x10c], ebx
        jmp L_4c6623
    L_4c655c:
        push edi
        push ebp
        push 0x572890
        call dword ptr [bt_log]
        add edi, 0xffffff1a
        add esp, 0xc
        cmp edi, 0xa4
        ja L_4c6623
        xor edx, edx
        mov dl, byte ptr [edi + re_sw_4c66ac]
        cmp edx, 0
        je L_4c65ea
        cmp edx, 1
        je L_4c658c
        cmp edx, 2
        je L_4c65d0
        cmp edx, 3
        je L_4c65dd
        cmp edx, 4
        je L_4c65f6
        cmp edx, 5
        je L_4c6623
        int 3  // Sprungtabelle 0x4c6694 (6 Einträge), edx vorher geprüft
    L_4c658c:
        push 0x572860
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x110], 0xffffffff
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0xc
        test eax, eax
        jz L_4c6623
        add eax, 0x10
        push eax
        push 0xf1
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [esi + 0x114], eax
        jmp L_4c6623
    L_4c65d0:
        push ebp
        push esi
        push ebx
        call dword ptr [c2m4_farm_dome_restart_sound_4c97b0]
        add esp, 0xc
        jmp L_4c6623
    L_4c65dd:
        push ebp
        push esi
        push ebx
        call dword ptr [clear_entry_by_4c_4c9810]
        add esp, 0xc
        jmp L_4c6623
    L_4c65ea:
        mov dword ptr [esi + 0x11c], 0xffffffff
        jmp L_4c6623
    L_4c65f6:
        push ebp
        push esi
        call dword ptr [group_remove_id_4c9430]
        add esp, 0x8
        jmp L_4c6623
    L_4c6602:
        push 0x572844
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xd0]
        add esp, 0x4
        cmp eax, 0x2
        jnz L_4c6623
        push esi
        call dword ptr [world_icon_at_object_4c9ce0]
    L_4c6620:
        add esp, 0x4
    L_4c6623:
        mov edx, dword ptr [esp + 0x60]
        mov eax, dword ptr [esp + 0x64]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x74]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x68]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x68]
        push ecx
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
RE_HOOK(0x4c52f0, entry_12_message_4c52f0, "83 ec 44 53 8b 5c 24 4c");

// Nachrichtenfunktion des Tabelleneintrags 0xf (eingetragen in text_4c.cpp, table_entry_set_0f_4caa40), nur als
// Direktwert erreichbar. Ruft u. a. input_dispatch, set_flags_and_1dc_4ce940, send_733_flag0_4adf00, global_5b7ec4_get;
// Texte "Salute", "Missions/c1m2/2d/c1m2.b2d"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode
// (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4caaa0
__declspec(naked) int __cdecl entry_f_message_4caaa0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                     void* /*a5*/) {
    __asm {
        sub esp, 0x84
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x98]
        mov ebp, dword ptr [esp + 0xa8]
        mov esi, dword ptr [esp + 0xa4]
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xa0]
        cmp eax, 0x928
        ja L_4cd414
        cmp eax, 0x928
        jz L_4cd3ef
        cmp eax, 0x913
        ja L_4cc9dd
        jz L_4cc286
        cmp eax, 0x8
        ja L_4cbf55
        jz L_4cb64b
        dec eax
        jz L_4caddd
        dec eax
        jz L_4cac95
        sub eax, 0x4
        jnz L_4cd97d
        mov ecx, dword ptr [ebx + 0x1c8]
        push 0x0
        push 0x0
        push 0x17
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        push ebx
        call dword ptr [set_flags_and_1dc_4ce940]
        mov eax, dword ptr [ebx + 0x124]
        mov ecx, dword ptr [ebx + 0x120]
        push 0x0
        push eax
        push ecx
        call dword ptr [send_733_flag0_4adf00]
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        mov eax, dword ptr [ebx + 0x1c8]
        add esp, 0x24
        test eax, eax
        jz L_4caba1
        push 0x574848
        call dword ptr [state_name_index_427880]
        push 0x574848
        mov esi, eax
        call dword ptr [anim_name_index_427990]
        add esp, 0x8
        test esi, esi
        jl L_4caba1
        test eax, eax
        jl L_4caba1
        mov edx, dword ptr [ebx + 0x1c8]
        push eax
        push esi
        push 0x27e
        mov eax, dword ptr [edx + 0xcc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4caba1:
        push 0x573f28
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push 0x1
        push 0x2d3
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56ddb8
        push ecx
        call dword ptr [foreach_result_488110]
        lea esi, dword ptr [eax + 0x10]
        or edi, 0xffffffff
        mov edx, esi
        add esp, 0x10
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [ebx + 0x130]
        mov ecx, dword ptr [edx + 0x4]
        cmp eax, edi
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x18], edx
        fld dword ptr [esp + 0x18]
        fadd dword ptr ds:[0x55c354]
        fstp dword ptr [esp + 0x18]
        jnz L_4cac2c
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x14
        mov dword ptr [ebx + 0x130], eax
    L_4cac2c:
        push 0x1
        push 0xffff0000
        push 0x400
        push 0xf
        push 0x0
        push esi
        call dword ptr [list_entry_add_4f9b40]
        push 0x1
        push 0xf
        mov dword ptr [ebx + 0x174], eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push ecx
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr [ebx + 0x140]
        add esp, 0x28
        cmp ecx, edi
        jnz L_4cac89
        add eax, 0x10
        push 0x1
        push eax
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x14
        mov dword ptr [ebx + 0x140], eax
    L_4cac89:
        mov dword ptr [ebx + 0x1c], 0x0
        jmp L_4cd97d
    L_4cac95:
        lea edx, dword ptr [ebx + 0x354]
        push 0x5
        push edx
        call dword ptr [free_array_4588f0]
        push 0x1000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0xc
        call dword ptr [sound_stream_close_all_4f5230]
        mov eax, dword ptr [ebx + 0x1c]
        xor ebp, ebp
        cmp eax, ebp
        jz L_4cacc7
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_4cacc7:
        lea esi, dword ptr [ebx + 0x39c]
        mov edi, 0x7
    L_4cacd2:
        push esi
        call dword ptr [heap_free_field8_4fa920]
        add esp, 0x4
        add esi, 0x18
        dec edi
        jnz L_4cacd2
        mov eax, dword ptr [ebx + 0x10c]
        push eax
        call dword ptr [node_release_492030]
        mov ecx, dword ptr [ebx]
        push ecx
        call dword ptr [view_node_release_535950]
        add esp, 0x8
        lea esi, dword ptr [ebx + 0x84]
        mov edi, 0x11
    L_4cad03:
        mov eax, dword ptr [esi]
        cmp eax, ebp
        jz L_4cad14
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [esi], ebp
    L_4cad14:
        add esi, 0x4
        dec edi
        jnz L_4cad03
        cmp dword ptr [ebx + 0x1dc], ebp
        jnz L_4cad3b
        mov eax, dword ptr [ebx + 0x1d0]
        cmp eax, ebp
        jz L_4cad3b
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [ebx + 0x1d0], ebp
    L_4cad3b:
        mov eax, dword ptr [ebx + 0x278]
        cmp eax, ebp
        jz L_4cad54
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [ebx + 0x278], ebp
    L_4cad54:
        mov eax, dword ptr [ebx + 0x27c]
        cmp eax, ebp
        jz L_4cad6d
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [ebx + 0x27c], ebp
    L_4cad6d:
        mov edx, dword ptr [ebx + 0x1c8]
        push 0x0
        push edx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        call dword ptr [send_122_49ab00]
        lea edi, dword ptr [ebx + 0x324]
        mov ebp, eax
        push edi
        call dword ptr [list_first]
        add esp, 0x14
        test eax, eax
        jz L_4cadbd
    L_4cada0:
        mov esi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push esi
        call dword ptr [spw_object_free_53f970]
        push edi
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_4cada0
    L_4cadbd:
        mov eax, dword ptr [ebx + 0x8]
        test eax, eax
        jz L_4cd97d
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], 0x0
        jmp L_4cd97d
    L_4caddd:
        mov ecx, 0x120
        xor eax, eax
        mov edi, ebx
        xor ebp, ebp
        rep stosd
        mov dword ptr [ebx + 0x1dc], ebp
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x84]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x8c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x88]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x90]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x2c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push ebp
        push ebp
        push ebp
        fstp dword ptr [esp + 0x3c]
        call dword ptr [sub_402450]
        push eax
        push ebp
        lea eax, dword ptr [esp + 0x40]
        push ebp
        lea ecx, dword ptr [esp + 0x9c]
        push eax
        push ecx
        push 0x41200000
        push 0x4
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0x10]
        add esp, 0x4
        push edx
        call dword ptr [view_node_create_535ce0]
        push 0x4
        push ebp
        mov dword ptr [ebx], eax
        call dword ptr [ref_block_new_537910]
        mov dword ptr [ebx + 0x2c], eax
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [eax], ebx
        mov ecx, dword ptr [ebx + 0x2c]
        mov edx, dword ptr [ebx]
        push ecx
        push ebp
        push 0x4cda70
        push edx
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x40
        mov dword ptr [ebx + 0x4], eax
        call dword ptr [sub_402450]
        push eax
        push 0x571398
        call dword ptr [call_53a030_zero_53a010]
        push 0x57138c
        push eax
        mov dword ptr [ebx + 0xc], eax
        call dword ptr [list_4_find_by_name_539ed0]
        mov dword ptr [ebx + 0x10], eax
        mov eax, dword ptr [esp + 0xa8]
        push 0x1
        push ebp
        push 0x1
        push eax
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx + 0x8], eax
        lea edi, dword ptr [ebx + 0xc8]
        mov ecx, 0x11
        xor eax, eax
        mov dword ptr [esp + 0x4c], edi
        rep stosd
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x1000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0xc3
        call dword ptr [sound_effect_load_4f42d0]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        push 0x574828
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x574804
        mov dword ptr [ebx + 0x84], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5747e4
        mov dword ptr [ebx + 0x88], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5747c4
        mov dword ptr [ebx + 0x9c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5747a4
        mov dword ptr [ebx + 0xa4], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x40
        mov dword ptr [ebx + 0xb0], eax
        push 0x574784
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x4
        lea ecx, dword ptr [esp + 0x20]
        mov dword ptr [ebx + 0xb4], eax
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x20]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x20]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        xor edx, edx
        add esp, 0x10
        mov dword ptr [ebx + 0x374], edx
        lea esi, dword ptr [ebx + 0x35c]
        mov dword ptr [ebx + 0x378], edx
        mov dword ptr [ebx + 0x37c], edx
        mov dword ptr [ebx + 0x380], edx
        mov dword ptr [ebx + 0x384], edx
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        mov edi, dword ptr [eax + 0x8]
        push 0x1
        push esi
        push 0x570dd0
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x4c]
        push 0x41800000
        lea edx, dword ptr [esp + 0x38]
        push ecx
        lea eax, dword ptr [esp + 0x5c]
        push edx
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push 0x669
        push edx
        mov dword ptr [esp + 0x60], 0x3b800000
        mov dword ptr [esp + 0x64], 0x3b800000
        mov dword ptr [esp + 0x70], 0x3f800000
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3e800000
        mov dword ptr [esp + 0x54], 0x3e800000
        mov dword ptr [esp + 0x68], 0x3e780000
        mov dword ptr [esp + 0x6c], 0x3e780000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x360], eax
        lea esi, dword ptr [ebx + 0x364]
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push esi
        push 0x565780
        mov edi, dword ptr [eax + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        lea ecx, dword ptr [esp + 0x4c]
        push 0x41800000
        lea edx, dword ptr [esp + 0x38]
        push ecx
        lea eax, dword ptr [esp + 0x5c]
        push edx
        mov edx, dword ptr [esi]
        lea ecx, dword ptr [esp + 0x50]
        push eax
        push ecx
        push 0x669
        push edx
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x64], ebp
        mov dword ptr [esp + 0x70], 0x3f800000
        mov dword ptr [esp + 0x74], 0x3f800000
        mov dword ptr [esp + 0x50], 0x3e800000
        mov dword ptr [esp + 0x54], 0x3e400000
        mov dword ptr [esp + 0x68], 0x3e800000
        mov dword ptr [esp + 0x6c], 0x3e400000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [ebx + 0x368], eax
        lea esi, dword ptr [ebx + 0x394]
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        push 0x1
        push esi
        push 0x574768
        mov edi, dword ptr [eax + 0x8]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x34], 0x3f000000
        mov ecx, dword ptr [esp + 0x34]
        mov dword ptr [esp + 0x44], ebp
        mov dword ptr [esp + 0x48], ebp
        mov dword ptr [esp + 0x54], 0x3f000000
        mov dword ptr [esp + 0x58], 0x3f000000
        mov dword ptr [esp + 0x38], 0x3f000000
        mov dword ptr [esp + 0x4c], ecx
        mov edx, dword ptr [esp + 0x38]
        lea eax, dword ptr [esp + 0x4c]
        mov dword ptr [esp + 0x50], edx
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x38]
        push eax
        lea edx, dword ptr [esp + 0x5c]
        push ecx
        mov ecx, dword ptr [esi]
        lea eax, dword ptr [esp + 0x50]
        push edx
        push eax
        push 0x666
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [ebx + 0x398], eax
        lea eax, dword ptr [ebx + 0x354]
        push 0x5
        push eax
        mov dword ptr [eax], ebp
        call dword ptr [pow_slots_alloc_458780]
        push 0x1
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x40
        cmp eax, ebp
        mov dword ptr [ebx + 0x80], eax
        jz L_4cb20e
        push ebp
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4cb20e:
        lea eax, dword ptr [ebx + 0x128]
        mov ecx, 0x11
        or edi, 0xffffffff
    L_4cb21c:
        mov dword ptr [eax - 0xf8], ebp
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_4cb21c
        mov esi, dword ptr [esp + 0x98]
        push 0x1
        push 0x1
        mov dword ptr [ebx + 0x18], ebp
        push ebp
        mov dword ptr [ebx + 0x24], ebp
        push esi
        mov dword ptr [ebx + 0x28], ebp
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        mov dword ptr [ebx + 0x10c], eax
        lea eax, dword ptr [ebx + 0x324]
        push eax
        call dword ptr [list_init]
        push ebx
        call dword ptr [spawn_three_units_4cdb80]
        push ebx
        call dword ptr [call_4cf720_for_0_to_8_4cf700]
        push ebx
        call dword ptr [ice_blocks_update_pos_4cdd00]
        push ebx
        call dword ptr [unit_spawn_named_npc_4ce8a0]
        push ebx
        call dword ptr [computer_register_units_352_4ce980]
        push ebx
        call dword ptr [collect_units_c7_4cea30]
        push ebx
        call dword ptr [c2m2_base_d_flag4_set_4cfa30]
        mov dword ptr [ebx + 0x110], ebp
        mov dword ptr [ebx + 0x74], esi
        mov dword ptr [ebx + 0x7c], edi
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        call dword ptr [frame_stats_warmup]
        push 0x574760
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x57475c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574758
        call dword ptr [node_flag31_set_by_name_4cf470]
        add esp, 0x40
        push 0x574750
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x57474c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574748
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574740
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x57473c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574738
        call dword ptr [node_flag31_set_by_name_4cf470]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x574734
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x20
        cmp eax, ebp
        jz L_4cb329
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x10], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], edx
    L_4cb329:
        lea eax, dword ptr [ebx + 0x284]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        push 0x56bd04
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x574730
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x18
        cmp eax, ebp
        jz L_4cb374
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4cb374:
        lea ecx, dword ptr [ebx + 0x28c]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x56bd04
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x574734
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x18
        cmp eax, ebp
        jz L_4cb3be
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4cb3be:
        lea esi, dword ptr [ebx + 0x288]
        lea ecx, dword ptr [esp + 0x10]
        push esi
        push ecx
        push 0x574720
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov edx, dword ptr [esi]
        mov edi, 0x4
        push 0x574730
        mov eax, dword ptr [edx + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        or ecx, edi
        mov dword ptr [eax + 0x20], ecx
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x18
        cmp eax, ebp
        jz L_4cb41a
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4cb41a:
        lea esi, dword ptr [ebx + 0x290]
        lea ecx, dword ptr [esp + 0x10]
        push esi
        push ecx
        push 0x574720
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_c8_54ab50]
        mov edx, dword ptr [esi]
        add esp, 0x10
        mov eax, dword ptr [edx + 0x8]
        mov edx, dword ptr [eax + 0x20]
        or edx, edi
        mov dword ptr [eax + 0x20], edx
        mov eax, 0x1
        mov dword ptr [ebx + 0x250], eax
        mov dword ptr [ebx + 0x254], 0x2
        mov dword ptr [ebx + 0x258], eax
        mov dword ptr [ebx + 0x25c], eax
        mov eax, dword ptr [ebx + 0x298]
        cmp eax, ebp
        jz L_4cb487
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x343
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cb487:
        mov eax, dword ptr [ebx + 0x29c]
        cmp eax, ebp
        jz L_4cb4a7
        mov ecx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x343
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cb4a7:
        mov eax, dword ptr [ebx + 0x2a0]
        cmp eax, ebp
        jz L_4cb4c7
        mov edx, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x343
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cb4c7:
        mov eax, dword ptr [ebx + 0x2a4]
        cmp eax, ebp
        jz L_4cb4e7
        mov eax, dword ptr [eax + 0xcc]
        push ebp
        push ebp
        push 0x343
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cb4e7:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x574718
        push ecx
        call dword ptr [foreach_result_488110]
        mov dword ptr [ebx + 0x2cc], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x574710
        push edx
        call dword ptr [foreach_result_488110]
        mov dword ptr [ebx + 0x2d0], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x574760
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x18
        cmp eax, ebp
        jz L_4cb543
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4cb543:
        lea ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x574700
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x2c]
        push 0x574750
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        or ecx, edi
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x18
        cmp eax, ebp
        jz L_4cb59b
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x10], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], edx
    L_4cb59b:
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        push 0x574700
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov edx, dword ptr [esp + 0x2c]
        push 0x574740
        mov eax, dword ptr [edx + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        or ecx, edi
        mov dword ptr [eax + 0x20], ecx
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x18
        cmp eax, ebp
        jz L_4cb5f2
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4cb5f2:
        lea ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x574700
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x2c]
        mov esi, dword ptr [esp + 0xa8]
        push esi
        push ebp
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        or ecx, edi
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr [ebx + 0x84]
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov edx, dword ptr [esp + 0x48]
        push ebp
        push ebp
        push 0x93a
        push esi
        mov dword ptr [edx], eax
        call dword ptr [input_dispatch]
        add esp, 0x2c
        jmp L_4cd97d
    L_4cb64b:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x18]
        fstp dword ptr [ebx + 0x18]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x20]
        lea ecx, dword ptr [ebx + 0x300]
        mov esi, 0x9
        xor edi, edi
        mov ebp, 0x1
        fstp dword ptr [ebx + 0x20]
    L_4cb673:
        cmp dword ptr [ecx + 0x2c], ebp
        jnz L_4cb69b
        mov edx, dword ptr [ecx]
        fld dword ptr [edx + 0x20]
        fcomp dword ptr ds:[0x55c310]
        fnstsw ax
        test ah, 0x41
        jnz L_4cb698
        fld dword ptr [edx + 0x20]
        fsub dword ptr ds:[0x55c308]
        fstp dword ptr [edx + 0x20]
        jmp L_4cb69b
    L_4cb698:
        mov dword ptr [ecx + 0x2c], edi
    L_4cb69b:
        add ecx, 0x4
        dec esi
        jnz L_4cb673
        mov eax, dword ptr [ebx + 0x110]
        sub eax, 0x3
        jz L_4cbaf9
        dec eax
        jz L_4cb9ad
        dec eax
        jnz L_4cbb8e
        mov eax, dword ptr [ebx + 0x26c]
        push eax
        call dword ptr [send_11a_dispatch_21c_49ad80]
        add esp, 0x4
        test eax, eax
        jnz L_4cb6e2
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x264]
        fstp dword ptr [ebx + 0x264]
    L_4cb6e2:
        mov ecx, dword ptr [ebx + 0x270]
        push ecx
        call dword ptr [send_11a_dispatch_21c_49ad80]
        add esp, 0x4
        test eax, eax
        jnz L_4cb706
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x260]
        fstp dword ptr [ebx + 0x260]
    L_4cb706:
        fld dword ptr [ebx + 0x260]
        fcomp dword ptr ds:[0x55c88c]
        or edi, 0xffffffff
        fnstsw ax
        test ah, 0x41
        jnz L_4cb73e
        cmp dword ptr [ebx + 0x258], edi
        jz L_4cb73e
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x574734
        push edx
        call dword ptr [node_foreach_others_set_flag31_4f15d0]
        add esp, 0x8
        mov dword ptr [ebx + 0x258], edi
    L_4cb73e:
        fld dword ptr [ebx + 0x264]
        fcomp dword ptr ds:[0x55c888]
        fnstsw ax
        test ah, 0x41
        jnz L_4cb772
        cmp dword ptr [ebx + 0x25c], edi
        jz L_4cb772
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x574730
        push eax
        call dword ptr [node_foreach_others_set_flag31_4f15d0]
        add esp, 0x8
        mov dword ptr [ebx + 0x25c], edi
    L_4cb772:
        fld dword ptr [ebx + 0x260]
        fcomp dword ptr ds:[0x55c63c]
        fnstsw ax
        test ah, 0x41
        jnz L_4cb7a6
        cmp dword ptr [ebx + 0x250], edi
        jz L_4cb7a6
        mov ecx, dword ptr [esp + 0x98]
        push 0x0
        push 0x0
        push 0x93e
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cb7a6:
        fld dword ptr [ebx + 0x264]
        fcomp dword ptr ds:[0x55c884]
        fnstsw ax
        test ah, 0x41
        jnz L_4cb7da
        cmp dword ptr [ebx + 0x254], edi
        jz L_4cb7da
        mov edx, dword ptr [esp + 0x98]
        push 0x0
        push 0x0
        push 0x93f
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cb7da:
        push ebx
        call dword ptr [unit_check_11b_count_4cf3f0]
        mov eax, dword ptr [ebx + 0x370]
        add esp, 0x4
        cmp eax, ebp
        jnz L_4cbb8e
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [ebx + 0x36c]
        fst dword ptr [ebx + 0x36c]
        fcomp dword ptr ds:[0x55c4e4]
        fnstsw ax
        test ah, 0x1
        jz L_4cb854
        mov eax, dword ptr [ebx + 0x374]
        test eax, eax
        jnz L_4cb854
        push 0x78
        push 0x0
        push ebx
        mov dword ptr [ebx + 0x374], ebp
        call dword ptr [effect_spawn_at_573be0_4ce0d0]
        push 0x0
        push ebx
        call dword ptr [effects_at_point_573c20_4ce440]
        push 0x4
        push ebx
        call dword ptr [effects_at_point_573c20_4ce440]
        push 0x5
        push ebx
        call dword ptr [effects_at_point_573c20_4ce440]
        push ebx
        call dword ptr [c2m2_base_flag4_toggle_4cfa90]
        push 0x573be0
        call dword ptr [grid_visit_radius150_4cfcd0]
        add esp, 0x2c
    L_4cb854:
        fld dword ptr [ebx + 0x36c]
        fcomp dword ptr ds:[0x55c880]
        fnstsw ax
        test ah, 0x1
        jz L_4cb890
        mov eax, dword ptr [ebx + 0x378]
        test eax, eax
        jnz L_4cb890
        push 0x78
        push ebp
        push ebx
        mov dword ptr [ebx + 0x378], ebp
        call dword ptr [effect_spawn_at_573be0_4ce0d0]
        push ebp
        push ebx
        call dword ptr [effects_at_point_573c20_4ce440]
        push ebx
        call dword ptr [c2m2_corridor18_flag4_toggle_4cfb20]
        add esp, 0x18
    L_4cb890:
        fld dword ptr [ebx + 0x36c]
        fcomp dword ptr ds:[0x55c728]
        fnstsw ax
        test ah, 0x1
        jz L_4cb8ce
        mov eax, dword ptr [ebx + 0x380]
        test eax, eax
        jnz L_4cb8ce
        push 0x78
        push 0x2
        push ebx
        mov dword ptr [ebx + 0x37c], ebp
        call dword ptr [effect_spawn_at_573be0_4ce0d0]
        push 0x2
        push ebx
        call dword ptr [effects_at_point_573c20_4ce440]
        push ebx
        call dword ptr [c2m2_corridor12_flag4_toggle_4cfbb0]
        add esp, 0x18
    L_4cb8ce:
        fld dword ptr [ebx + 0x36c]
        fcomp dword ptr ds:[0x55c404]
        fnstsw ax
        test ah, 0x1
        jz L_4cb90c
        mov eax, dword ptr [ebx + 0x380]
        test eax, eax
        jnz L_4cb90c
        push 0x78
        push 0x3
        push ebx
        mov dword ptr [ebx + 0x380], ebp
        call dword ptr [effect_spawn_at_573be0_4ce0d0]
        push 0x3
        push ebx
        call dword ptr [effects_at_point_573c20_4ce440]
        push ebx
        call dword ptr [c2m2_corridor01_flag4_toggle_4cfc40]
        add esp, 0x18
    L_4cb90c:
        fld dword ptr [ebx + 0x36c]
        fcomp dword ptr ds:[0x55c570]
        fnstsw ax
        test ah, 0x1
        jz L_4cb944
        mov eax, dword ptr [ebx + 0x384]
        test eax, eax
        jnz L_4cb944
        push 0x78
        push 0x4
        push ebx
        mov dword ptr [ebx + 0x384], ebp
        call dword ptr [effect_spawn_at_573be0_4ce0d0]
        push 0x4
        push ebx
        call dword ptr [effects_at_point_573c20_4ce440]
        add esp, 0x14
    L_4cb944:
        fld dword ptr [ebx + 0x36c]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x1
        jz L_4cb970
        mov eax, dword ptr [ebx + 0x388]
        test eax, eax
        jnz L_4cb970
        push ebx
        mov dword ptr [ebx + 0x388], ebp
        call dword ptr [c2m2_dust_effects_at_points_4cf8b0]
        add esp, 0x4
    L_4cb970:
        mov eax, dword ptr [ebx + 0x354]
        push 0x5
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        mov eax, dword ptr [ebx + 0x354]
        add esp, 0x8
        cmp dword ptr [eax + 0x5c], ebp
        jnz L_4cbb8e
        lea ecx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x2c], 0x42
        push ecx
        push 0x5
        push eax
        call dword ptr [flags_clear_all_458940]
        add esp, 0xc
        jmp L_4cbb8e
    L_4cb9ad:
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c3bc]
        fnstsw ax
        test ah, 0x41
        jnz L_4cb9f4
        cmp dword ptr [ebx + 0x54], edi
        jnz L_4cb9f4
        mov dword ptr [ebx + 0x54], ebp
        mov edx, dword ptr [ebx + 0x1e0]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, edi
        mov dword ptr [ebx + 0x1f0], eax
        jz L_4cb9f4
        mov eax, dword ptr [eax + 0xcc]
        push edi
        push ebp
        push 0x23b
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cb9f4:
        cmp dword ptr [ebx + 0x1d4], ebp
        jnz L_4cbb8e
        mov dword ptr [ebx + 0x110], 0x5
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4cba2e
        add eax, 0x10
        push eax
        call dword ptr [list_entry_add_flags_400_4f78f0]
        add esp, 0x4
    L_4cba2e:
        mov edx, dword ptr [ebx + 0x80]
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        push 0xffff0000
        push ebp
        push 0x0
        push 0x0
        push 0x42700000
        call dword ptr [set_view_params_4f9ce0]
        push ebp
        call dword ptr [send_b28_then_b1e_4f9eb0]
        add esp, 0x1c
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        mov edx, dword ptr ds:[0x573dc4]
        lea eax, dword ptr [esp + 0x2c]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        push edx
        mov dword ptr [esp + 0x1c], 0x3f800000
        mov dword ptr [esp + 0x20], 0x3f800000
        mov dword ptr [esp + 0x24], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name8_54ad00]
        add esp, 0x10
        test eax, eax
        jz L_4cbad7
        mov eax, dword ptr [esp + 0x2c]
        test eax, eax
        jz L_4cbad7
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x5c]
        mov dword ptr [esp + 0x10], edx
        mov ecx, dword ptr [eax + 0x8]
        mov edx, dword ptr [ecx + 0x60]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        lea edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax + 0x64]
        push edx
        push 0x31e
        mov dword ptr [esp + 0x20], ecx
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [ebx + 0x7c], eax
    L_4cbad7:
        push ebx
        mov dword ptr [ebx + 0x36c], 0x41700000
        call dword ptr [spawn_two_units_set_2c8_4cefe0]
        push 0x5746ec
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4cbb8e
    L_4cbaf9:
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4cbb8e
        mov eax, dword ptr [ebx + 0x44]
        test eax, eax
        jnz L_4cbb8e
        xor esi, esi
        mov dword ptr [ebx + 0x44], ebp
        mov dword ptr [ebx + 0x18], esi
        push ebp
        mov dword ptr [ebx + 0x110], 0x4
        push 0x2d8
        mov dword ptr [ebx + 0x54], ebp
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        push 0x573f58
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        cmp eax, -0x1
        jz L_4cbb69
        mov ecx, dword ptr [esp + 0x98]
        push ecx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
    L_4cbb69:
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        push 0xff289cff
        push ebp
        push esi
        push esi
        push 0x43340000
        call dword ptr [set_view_params_4f9ce0]
        add esp, 0x14
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        mov dword ptr [ebx + 0x1d4], esi
    L_4cbb8e:
        mov eax, dword ptr [ebx + 0x24]
        cmp eax, 0xd
        ja L_4cd97d
        cmp eax, 0
        je L_4cd97d
        cmp eax, 1
        je L_4cd97d
        cmp eax, 2
        je L_4cbba1
        cmp eax, 3
        je L_4cd97d
        cmp eax, 4
        je L_4cbbc1
        cmp eax, 5
        je L_4cbbf7
        cmp eax, 6
        je L_4cbc75
        cmp eax, 7
        je L_4cbdd4
        cmp eax, 8
        je L_4cbeb5
        cmp eax, 9
        je L_4cd97d
        cmp eax, 10
        je L_4cbed5
        cmp eax, 11
        je L_4cbefc
        cmp eax, 12
        je L_4cbf17
        cmp eax, 13
        je L_4cbf3a
        int 3  // Sprungtabelle 0x4cd9c4 (14 Einträge), eax vorher geprüft
    L_4cbba1:
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c43c]
        fnstsw ax
        test ah, 0x41
        jnz L_4cd97d
        mov dword ptr [ebx + 0x24], 0x3
        jmp L_4cd97d
    L_4cbbc1:
        cmp dword ptr [ebx + 0x2c8], ebp
        jnz L_4cd97d
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4cd97d
        mov dword ptr [ebx + 0x24], 0x3
        mov dword ptr [ebx + 0x2c8], 0x0
        jmp L_4cd97d
    L_4cbbf7:
        cmp dword ptr [ebx + 0x2c8], ebp
        jnz L_4cd97d
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c4e0]
        fnstsw ax
        test ah, 0x41
        jnz L_4cd97d
        mov dword ptr [ebx + 0x24], 0x3
        mov eax, dword ptr [ebx + 0x298]
        test eax, eax
        mov dword ptr [ebx + 0x2c8], 0x0
        jz L_4cbc4a
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbc4a:
        mov ebx, dword ptr [ebx + 0x29c]
        test ebx, ebx
        jz L_4cd97d
        mov eax, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4cd97d
    L_4cbc75:
        cmp dword ptr [ebx + 0x2c8], ebp
        jnz L_4cd97d
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c87c]
        fnstsw ax
        test ah, 0x41
        jnz L_4cd97d
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [ebx + 0x24], 0x3
        mov dword ptr [ebx + 0x2c8], 0x0
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push ecx
        mov esi, eax
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr [esi + 0x8]
        push 0x0
        push eax
        push 0x317
        push edx
        push 0x1a
        call dword ptr [send_127_49ad10]
        mov eax, dword ptr [ebx + 0x298]
        add esp, 0x2c
        test eax, eax
        jz L_4cbd08
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbd08:
        mov eax, dword ptr [ebx + 0x29c]
        test eax, eax
        jz L_4cbd2a
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbd2a:
        mov eax, dword ptr [ebx + 0x2a0]
        test eax, eax
        jz L_4cbd4c
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbd4c:
        mov eax, dword ptr [ebx + 0x2a4]
        test eax, eax
        jz L_4cbd6e
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbd6e:
        mov ebx, dword ptr [ebx + 0x2c0]
        test ebx, ebx
        jz L_4cd97d
        mov ecx, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x35e
        push ecx
        call dword ptr [input_dispatch]
        push eax
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x14
        test esi, esi
        jz L_4cd97d
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x574718
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push 0x0
        push eax
        mov eax, dword ptr [esi + 0xcc]
        push 0x266
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x18
        jmp L_4cd97d
    L_4cbdd4:
        cmp dword ptr [ebx + 0x2c8], ebp
        jnz L_4cd97d
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov dword ptr [ebx + 0x24], 0x3
        mov eax, dword ptr [ebx + 0x298]
        add esp, 0x10
        mov dword ptr [ebx + 0x2c8], 0x0
        test eax, eax
        jz L_4cbe2d
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbe2d:
        mov eax, dword ptr [ebx + 0x29c]
        test eax, eax
        jz L_4cbe4f
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbe4f:
        mov eax, dword ptr [ebx + 0x2a0]
        test eax, eax
        jz L_4cbe71
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbe71:
        mov ebx, dword ptr [ebx + 0x2a4]
        test ebx, ebx
        jz L_4cbe93
        mov ecx, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x343
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cbe93:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push eax
        call dword ptr [grid_visit_radius300_4cfe60]
        add esp, 0xc
        jmp L_4cd97d
    L_4cbeb5:
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4cd97d
        mov dword ptr [ebx + 0x18], 0x0
        jmp L_4cd97d
    L_4cbed5:
        fld dword ptr [ebx + 0x18]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4cd97d
        mov dword ptr [ebx + 0x18], 0x0
        mov dword ptr [ebx + 0x24], 0xb
        jmp L_4cd97d
    L_4cbefc:
        mov eax, dword ptr [esp + 0x98]
        push 0x0
        push 0x0
        push 0x2
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4cd97d
    L_4cbf17:
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [ebx + 0x24], 0x3
        jmp L_4cd97d
    L_4cbf3a:
        push 0x0
        push ebp
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4cd97d
    L_4cbf55:
        sub eax, 0x10
        jz L_4cc266
        sub eax, 0x22e
        jz L_4cbf9a
        sub eax, 0x41
        jnz L_4cd97d
        mov ebx, dword ptr [ebx + 0x1c8]
        mov eax, dword ptr [ebx + 0x10]
        test eax, eax
        jz L_4cd97d
        push 0x0
        push ebx
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4cd97d
    L_4cbf9a:
        push 0x0
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push ecx
        mov edi, eax
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr [edi + 0x8]
        push 0x0
        push eax
        push 0x317
        push edx
        push 0x1a
        call dword ptr [send_127_49ad10]
        mov eax, dword ptr [ebx + 0x110]
        add esp, 0x2c
        cmp eax, 0x1
        jnz L_4cc03c
        push 0x1
        push 0x2d7
        mov dword ptr [ebx + 0x110], 0x2
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr [ebx + 0x140]
        add esp, 0x10
        cmp ecx, -0x1
        jnz L_4cc03c
        add eax, 0x10
        push 0x1
        push eax
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x14
        mov dword ptr [ebx + 0x140], eax
    L_4cc03c:
        mov eax, dword ptr [ebx + 0x1e4]
        mov ebp, 0xffbfffff
        cmp esi, eax
        mov edi, 0xfffffffb
        jnz L_4cc0fa
        push 0x574760
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x57475c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574758
        call dword ptr [node_flag31_set_by_name_4cf470]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x574760
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x14
        test eax, eax
        jz L_4cc0a1
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x10], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], edx
    L_4cc0a1:
        lea eax, dword ptr [esp + 0x1c]
        lea ecx, dword ptr [esp + 0x10]
        push eax
        push ecx
        push 0x574700
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [edx + 0x8]
        mov edx, dword ptr [eax + 0x20]
        and edx, edi
        mov dword ptr [eax + 0x20], edx
        mov eax, dword ptr [ebx + 0x204]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x14
        test eax, eax
        jz L_4cc0fa
        mov edx, dword ptr [eax + 0x18]
        push eax
        and edx, ebp
        mov dword ptr [eax + 0x18], edx
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [eax + 0x25c]
        push ecx
        call dword ptr [chain_140_move_front_8_4a6c40]
        add esp, 0x8
    L_4cc0fa:
        cmp esi, dword ptr [ebx + 0x1e8]
        jnz L_4cc1ac
        push 0x574750
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x57474c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574748
        call dword ptr [node_flag31_set_by_name_4cf470]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x574750
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x14
        test eax, eax
        jz L_4cc153
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4cc153:
        lea ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x574700
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x2c]
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        and ecx, edi
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr [ebx + 0x208]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x14
        test eax, eax
        jz L_4cc1ac
        mov ecx, dword ptr [eax + 0x18]
        push eax
        and ecx, ebp
        mov dword ptr [eax + 0x18], ecx
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [chain_140_move_front_8_4a6c40]
        add esp, 0x8
    L_4cc1ac:
        cmp esi, dword ptr [ebx + 0x1ec]
        jnz L_4cd97d
        push 0x574740
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x57473c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574738
        call dword ptr [node_flag31_set_by_name_4cf470]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x574740
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x14
        test eax, eax
        jz L_4cc204
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x10], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x14], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x18], eax
    L_4cc204:
        lea ecx, dword ptr [esp + 0x1c]
        lea edx, dword ptr [esp + 0x10]
        push ecx
        push edx
        push 0x574700
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x2c]
        mov eax, dword ptr [eax + 0x8]
        mov ecx, dword ptr [eax + 0x20]
        and ecx, edi
        mov dword ptr [eax + 0x20], ecx
        mov ecx, dword ptr [ebx + 0x20c]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x14
        test eax, eax
        jz L_4cd97d
        mov esi, dword ptr [eax + 0x18]
        push eax
        and esi, ebp
        mov dword ptr [eax + 0x18], esi
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [chain_140_move_front_8_4a6c40]
        add esp, 0x8
        jmp L_4cd97d
    L_4cc266:
        cmp dword ptr [esi + 0x10], 0x3
        jnz L_4cd97d
        mov eax, dword ptr [ebx + 0x354]
        push 0x5
        push eax
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
        jmp L_4cd97d
    L_4cc286:
        test ebp, ebp
        jz L_4cd97d
        mov eax, dword ptr [ebp + 0x18]
        mov edi, 0x1
        test eax, 0x10000
        jz L_4cc9cd
        mov ebp, dword ptr [esp + 0xa4]
        push 0x5746e4
        lea esi, dword ptr [ebp + 0x44]
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc365
        mov eax, dword ptr [ebx + 0x40]
        test eax, eax
        jnz L_4cc333
        mov ecx, dword ptr [esp + 0xa8]
        mov dword ptr [ebx + 0x40], edi
        add ecx, 0x20
        mov word ptr [ebx + 0x1f4], 0x0
        lea edx, dword ptr [ebx + 0x1f8]
        mov eax, dword ptr [ecx]
        mov dword ptr [edx], eax
        mov eax, dword ptr [ecx + 0x4]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [edx + 0x8], ecx
    L_4cc2f4:
        push ebx
        call dword ptr [c2_computer_setup_4ceb50]
        push 0x5746d4
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x110]
        add esp, 0x8
        test eax, eax
        jnz L_4cc9cd
        mov dword ptr [ebx + 0x110], edi
        call dword ptr [has_unit_type_9e_9f_4cfec0]
        test eax, eax
        push edi
        jz L_4cc533
        push 0x2d5
        jmp L_4cc538
    L_4cc333:
        mov eax, dword ptr [ebx + 0x58]
        test eax, eax
        jnz L_4cc9cd
        cmp dword ptr [ebx + 0x110], 0x5
    L_4cc345:
        jnz L_4cc9cd
        mov dword ptr [ebx + 0x58], edi
        mov dword ptr [ebx + 0x24], 0x7
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cc365:
        push 0x574710
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc3b1
        mov eax, dword ptr [ebx + 0x40]
        test eax, eax
        jnz L_4cc9cd
        mov edx, dword ptr [esp + 0xa8]
        mov dword ptr [ebx + 0x40], edi
        add edx, 0x20
        mov word ptr [ebx + 0x1f4], di
        lea eax, dword ptr [ebx + 0x1f8]
        mov ecx, dword ptr [edx]
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [edx + 0x4]
        mov dword ptr [eax + 0x4], ecx
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [eax + 0x8], edx
        jmp L_4cc2f4
    L_4cc3b1:
        push 0x574718
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc3ff
        mov eax, dword ptr [ebx + 0x40]
        test eax, eax
        jnz L_4cc9cd
        mov eax, dword ptr [esp + 0xa8]
        mov dword ptr [ebx + 0x40], edi
        add eax, 0x20
        mov word ptr [ebx + 0x1f4], 0x2
        lea ecx, dword ptr [ebx + 0x1f8]
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        jmp L_4cc2f4
    L_4cc3ff:
        push 0x56ddb8
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc56c
        mov eax, dword ptr [ebx + 0x110]
        test eax, eax
        jz L_4cc42c
        cmp eax, edi
        jz L_4cc42c
        cmp eax, 0x2
        jnz L_4cc559
    L_4cc42c:
        mov ecx, dword ptr [ebx + 0x38]
        test ecx, ecx
        jnz L_4cc559
        push 0x573f40
        mov dword ptr [ebx + 0x38], edi
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr [ebx + 0x174]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov edx, dword ptr [ebx + 0x130]
        push edx
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        push edi
        push 0xffff0000
        push 0x400
        push 0xf
        add eax, 0x10
        push 0x0
        push eax
        call dword ptr [list_entry_add_4f9b40]
        push edi
        push 0xf
        mov dword ptr [ebx + 0x184], eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        mov eax, dword ptr [ebx + 0x110]
        add esp, 0x38
        cmp eax, 0x2
        jz L_4cc4ac
        mov dword ptr [ebx + 0x110], edi
    L_4cc4ac:
        call dword ptr [has_unit_type_9e_9f_4cfec0]
        test eax, eax
        jz L_4cc532
        push edi
        push 0x2d4
        mov dword ptr [esp + 0x18], 0x438e0000
        mov dword ptr [esp + 0x1c], 0x44580000
        mov dword ptr [esp + 0x20], 0x41cd999a
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        lea ecx, dword ptr [esp + 0x18]
        push edi
        push ecx
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        push edi
        push 0xffff0000
        push 0x400
        push 0xf
        lea edx, dword ptr [esp + 0x3c]
        push 0x0
        push edx
        mov dword ptr [ebx + 0x134], eax
        call dword ptr [list_entry_add_4f9b40]
        push edi
        push 0xf
        mov dword ptr [ebx + 0x178], eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x3c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cc532:
        push edi
    L_4cc533:
        push 0x2d6
    L_4cc538:
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cc559:
        cmp eax, 0x5
        jnz L_4cc9cd
        mov eax, dword ptr [ebx + 0x58]
        test eax, eax
        jmp L_4cc345
    L_4cc56c:
        push 0x56dd80
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc8ae
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [ebx + 0x1c8]
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr [ecx + 0x10]
        cmp eax, ecx
        jnz L_4cc823
        mov edx, dword ptr [ebx + 0x48]
        test edx, edx
        jnz L_4cc823
        cmp dword ptr [ebx + 0x110], 0x2
        jnz L_4cc823
        mov edx, dword ptr [ebx + 0x140]
        mov dword ptr [ebx + 0x48], edi
        push edx
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr [ebx + 0x130]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [ebx + 0x134]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [ebx + 0x174]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov eax, dword ptr [ebx + 0x178]
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        mov ecx, dword ptr [ebx + 0x184]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov eax, dword ptr [ebx + 0x1c8]
        and dword ptr [eax + 0x18], 0xef1fffff
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        mov edx, dword ptr [ebx + 0x1c8]
        push 0x0
        push 0x0
        push 0x17
        mov eax, dword ptr [edx + 0xc8]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x1c8]
        push 0x0
        push 0x4
        push 0x20
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x1e0]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x40
        mov dword ptr [ebx + 0x1f0], eax
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23b
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x1e4]
        push edx
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x14
        test esi, esi
        jz L_4cc6b9
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x243
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push ecx
        mov ebp, eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov edi, eax
        jmp L_4cc6bd
    L_4cc6b9:
        mov ebp, dword ptr [esp + 0x2c]
    L_4cc6bd:
        test ebp, ebp
        jnz L_4cc6f9
        test edi, edi
        jnz L_4cc6f9
        mov edx, dword ptr [ebx + 0x204]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cc6f9
        mov esi, dword ptr [eax + 0x18]
        push eax
        or esi, 0x400000
        mov dword ptr [eax + 0x18], esi
        call dword ptr [send_122_49ab00]
        mov eax, dword ptr [eax + 0x25c]
        push eax
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
    L_4cc6f9:
        mov ecx, dword ptr [ebx + 0x1e8]
        mov edi, 0x1
        push ecx
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4cc744
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x243
        push edx
        call dword ptr [input_dispatch]
        mov ebp, eax
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov edi, eax
    L_4cc744:
        test ebp, ebp
        jnz L_4cc780
        test edi, edi
        jnz L_4cc780
        mov ecx, dword ptr [ebx + 0x208]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cc780
        mov esi, dword ptr [eax + 0x18]
        push eax
        or esi, 0x400000
        mov dword ptr [eax + 0x18], esi
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
    L_4cc780:
        mov eax, dword ptr [ebx + 0x1ec]
        mov edi, 0x1
        push eax
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4cc7cb
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x243
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x21c
        push edx
        mov ebp, eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov edi, eax
    L_4cc7cb:
        test ebp, ebp
        jnz L_4cc9cd
        test edi, edi
        jnz L_4cc9cd
        mov eax, dword ptr [ebx + 0x20c]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cc9cd
        mov edi, dword ptr [eax + 0x18]
        push eax
        or edi, 0x400000
        mov dword ptr [eax + 0x18], edi
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [eax + 0x25c]
        push ecx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cc823:
        cmp dword ptr [ebx + 0x110], 0x4
        jnz L_4cc9cd
        mov edx, dword ptr [ebx + 0x50]
        test edx, edx
        jnz L_4cc9cd
        cmp eax, ecx
        jnz L_4cc9cd
        mov edx, dword ptr [ebx + 0x1e0]
        mov dword ptr [ebx + 0x50], edi
        push edx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [ebx + 0x1f0], eax
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23c
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x1c8]
        or dword ptr [eax + 0x18], 0x10e00000
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [prog0_setup_48ec20]
        mov ecx, dword ptr [ebx + 0x1c8]
        push 0x0
        push edi
        push 0x20
        mov edx, dword ptr [ecx + 0xc8]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x28
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cc8ae:
        push 0x5746cc
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc918
        mov eax, dword ptr [esp + 0xa8]
        mov ecx, dword ptr [ebx + 0x1c8]
        cmp eax, ecx
        jnz L_4cc918
        mov eax, dword ptr [ebx + 0x4c]
        test eax, eax
        jnz L_4cc9cd
        mov ecx, dword ptr [ebx + 0x1e0]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov dword ptr [ebx + 0x1f0], eax
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x23c
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x14
        mov dword ptr [ebx + 0x4c], edi
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cc918:
        push 0x5746c4
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc95a
        mov eax, dword ptr [ebx + 0x6c]
        test eax, eax
        jnz L_4cc9cd
        cmp dword ptr [ebx + 0x110], 0x5
        jnz L_4cc9cd
        mov eax, dword ptr [ebx + 0x270]
        mov dword ptr [ebx + 0x6c], edi
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cc9aa
        jmp L_4cc992
    L_4cc95a:
        push 0x5746bc
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4cc9cd
        mov eax, dword ptr [ebx + 0x70]
        test eax, eax
        jnz L_4cc9cd
        cmp dword ptr [ebx + 0x110], 0x5
        jnz L_4cc9cd
        mov eax, dword ptr [ebx + 0x26c]
        mov dword ptr [ebx + 0x70], edi
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cc9aa
    L_4cc992:
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x31b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cc9aa:
        mov dword ptr [ebx + 0x2cc], ebp
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push eax
        call dword ptr [grid_visit_radius300_4cfe60]
        add esp, 0xc
    L_4cc9cd:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cc9dd:
        add eax, 0xfffff6ec
        cmp eax, 0xe
        ja L_4cd97d
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4cda1c]
        cmp ecx, 0
        je L_4cc9cd
        cmp ecx, 1
        je L_4cc9fa
        cmp ecx, 2
        je L_4cce66
        cmp ecx, 3
        je L_4cce8a
        cmp ecx, 4
        je L_4cca0c
        cmp ecx, 5
        je L_4ccf7f
        cmp ecx, 6
        je L_4ccefb
        cmp ecx, 7
        je L_4cd97d
        int 3  // Sprungtabelle 0x4cd9fc (8 Einträge), ecx vorher geprüft
    L_4cc9fa:
        push 0x570cc4
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4cd97d
    L_4cca0c:
        push esi
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [eax + 0x1c]
        add esp, 0x4
        cmp ecx, 0x41
        jnz L_4ccb76
        mov eax, dword ptr [ebx + 0x204]
        or edi, 0xffffffff
        xor ebp, ebp
        cmp esi, eax
        jnz L_4cca93
        mov edx, dword ptr [ebx + 0x1e4]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [ebx + 0x1f0], eax
        jz L_4cca93
        lea ecx, dword ptr [esp + 0x4c]
        push ebp
        push ecx
        push eax
        mov dword ptr [esp + 0x58], 0xc61c4000
        mov dword ptr [esp + 0x5c], 0xc61c4000
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x88], edi
        call dword ptr [float_pair_step_4a5660]
        mov eax, dword ptr [ebx + 0x1f0]
        lea edx, dword ptr [esp + 0x58]
        push edx
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x219
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_4cca93:
        cmp esi, dword ptr [ebx + 0x208]
        jnz L_4ccafe
        mov eax, dword ptr [ebx + 0x1e8]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [ebx + 0x1f0], eax
        jz L_4ccafe
        lea ecx, dword ptr [esp + 0x4c]
        push ebp
        push ecx
        push eax
        mov dword ptr [esp + 0x58], 0xc61c4000
        mov dword ptr [esp + 0x5c], 0xc61c4000
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x88], edi
        call dword ptr [float_pair_step_4a5660]
        mov eax, dword ptr [ebx + 0x1f0]
        lea edx, dword ptr [esp + 0x58]
        push edx
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [eax + 0xcc]
        push ecx
        push 0x219
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_4ccafe:
        cmp esi, dword ptr [ebx + 0x20c]
        jnz L_4cd97d
        mov eax, dword ptr [ebx + 0x1ec]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        cmp eax, ebp
        mov dword ptr [ebx + 0x1f0], eax
        jz L_4cd97d
        lea ecx, dword ptr [esp + 0x4c]
        push ebp
        push ecx
        push eax
        mov dword ptr [esp + 0x58], 0xc61c4000
        mov dword ptr [esp + 0x5c], 0xc61c4000
        mov dword ptr [esp + 0x60], ebp
        mov dword ptr [esp + 0x88], edi
        call dword ptr [float_pair_step_4a5660]
        mov ebx, dword ptr [ebx + 0x1f0]
        lea edx, dword ptr [esp + 0x58]
        push edx
        mov eax, dword ptr [ebx + 0x10]
        mov ecx, dword ptr [ebx + 0xcc]
        push eax
        push 0x219
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x1c
        jmp L_4cd97d
    L_4ccb76:
        lea esi, dword ptr [eax + 0x20]
        push 0x573bb8
        push esi
        mov dword ptr [esp + 0x28], esi
        call dword ptr [vec3_distance_53c990]
        fcomp dword ptr ds:[0x55c344]
        add esp, 0x8
        mov edi, 0x1
        fnstsw ax
        test ah, 0x41
        jz L_4ccc3e
        mov ecx, dword ptr [ebx + 0x350]
        inc ecx
        mov eax, ecx
        mov dword ptr [ebx + 0x350], ecx
        cmp eax, 0x3
        jnz L_4ccbf5
        mov eax, dword ptr [ebx + 0x110]
        test eax, eax
        jnz L_4ccbcd
        push edi
        mov dword ptr [ebx + 0x110], edi
        push 0x2d5
        jmp L_4ccbe4
    L_4ccbcd:
        cmp eax, edi
        jnz L_4ccbd9
        push edi
        push 0x2d5
        jmp L_4ccbe4
    L_4ccbd9:
        cmp eax, 0x2
        jnz L_4ccbf5
        push edi
        push 0x2d7
    L_4ccbe4:
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4ccbf5:
        mov edx, dword ptr [ebx + 0x134]
        push edx
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr [ebx + 0x178]
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        mov ecx, dword ptr [ebx + 0x1e4]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        mov dword ptr [ebx + 0x1f0], eax
        test eax, eax
        jz L_4ccdb5
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x241
        push edx
        jmp L_4ccdad
    L_4ccc3e:
        push 0x573bc4
        push esi
        call dword ptr [vec3_distance_53c990]
        fcomp dword ptr ds:[0x55c344]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4cccfa
        mov ecx, dword ptr [ebx + 0x350]
        inc ecx
        mov eax, ecx
        mov dword ptr [ebx + 0x350], ecx
        cmp eax, 0x3
        jnz L_4cccb1
        mov eax, dword ptr [ebx + 0x110]
        test eax, eax
        jnz L_4ccc89
        push edi
        mov dword ptr [ebx + 0x110], edi
        push 0x2d5
        jmp L_4ccca0
    L_4ccc89:
        cmp eax, edi
        jnz L_4ccc95
        push edi
        push 0x2d5
        jmp L_4ccca0
    L_4ccc95:
        cmp eax, 0x2
        jnz L_4cccb1
        push edi
        push 0x2d7
    L_4ccca0:
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4cccb1:
        mov eax, dword ptr [ebx + 0x134]
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov ecx, dword ptr [ebx + 0x178]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov edx, dword ptr [ebx + 0x1e8]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        mov dword ptr [ebx + 0x1f0], eax
        test eax, eax
        jz L_4ccdb5
        mov eax, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x241
        push eax
        jmp L_4ccdad
    L_4cccfa:
        push 0x573bd0
        push esi
        call dword ptr [vec3_distance_53c990]
        fcomp dword ptr ds:[0x55c344]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4ccdb5
        mov ecx, dword ptr [ebx + 0x350]
        inc ecx
        mov eax, ecx
        mov dword ptr [ebx + 0x350], ecx
        cmp eax, 0x3
        jnz L_4ccd6d
        mov eax, dword ptr [ebx + 0x110]
        test eax, eax
        jnz L_4ccd45
        push edi
        mov dword ptr [ebx + 0x110], edi
        push 0x2d5
        jmp L_4ccd5c
    L_4ccd45:
        cmp eax, edi
        jnz L_4ccd51
        push edi
        push 0x2d5
        jmp L_4ccd5c
    L_4ccd51:
        cmp eax, 0x2
        jnz L_4ccd6d
        push edi
        push 0x2d7
    L_4ccd5c:
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4ccd6d:
        mov ecx, dword ptr [ebx + 0x134]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [ebx + 0x178]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov eax, dword ptr [ebx + 0x1ec]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        mov dword ptr [ebx + 0x1f0], eax
        test eax, eax
        jz L_4ccdb5
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push edi
        push 0x241
        push ecx
    L_4ccdad:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4ccdb5:
        mov eax, dword ptr [ebx + 0x2fc]
        xor edi, edi
        test eax, eax
        jbe L_4cce1d
        lea ebp, dword ptr [ebx + 0x2d4]
    L_4ccdc7:
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4cce0f
        mov ecx, dword ptr [esp + 0x20]
        lea eax, dword ptr [esi + 0x20]
        push eax
        push ecx
        call dword ptr [vec3_distance_53c990]
        fcomp dword ptr ds:[0x55c4e4]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4cce0f
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x1c1e
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cce0f:
        mov eax, dword ptr [ebx + 0x2fc]
        inc edi
        add ebp, 0x4
        cmp edi, eax
        jc L_4ccdc7
    L_4cce1d:
        lea esi, dword ptr [ebx + 0x300]
        mov ebx, dword ptr [esp + 0x20]
        mov edi, 0x9
        mov ebp, 0x1
    L_4cce31:
        mov eax, dword ptr [esi]
        add eax, 0x18
        push eax
        push ebx
        call dword ptr [vec3_distance_53c990]
        fcomp dword ptr ds:[0x55c4e4]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4cce5b
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [eax + 0xc], ecx
        mov dword ptr [esi + 0x2c], ebp
    L_4cce5b:
        add esi, 0x4
        dec edi
        jnz L_4cce31
        jmp L_4cd97d
    L_4cce66:
        mov ecx, dword ptr [ebx + 0x110]
        mov edx, dword ptr [ebx + 0x18]
        mov dword ptr [ebx + 0x114], ecx
        mov dword ptr [ebx + 0x11c], edx
        mov dword ptr [ebx + 0x110], 0x7
        jmp L_4cd97d
    L_4cce8a:
        mov eax, dword ptr [ebx + 0x1c8]
        test eax, eax
        jz L_4cd97d
        cmp dword ptr [eax + 0x10], esi
        jnz L_4cd97d
        mov eax, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [ebx + 0x110]
        push 0x0
        mov dword ptr [ebx + 0x110], 0x7
        push 0x3f
        mov dword ptr [ebx + 0x11c], eax
        mov dword ptr [ebx + 0x114], ecx
        mov dword ptr [ebx + 0x24], 0xc
        mov dword ptr [ebx + 0x1d8], 0x1
        call dword ptr [global_5b7f28_addr]
        mov edx, dword ptr [eax + 0x18]
        push edx
        call dword ptr [sound_say_channel_4f5350]
        push 0x319
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x14
        jmp L_4cd97d
    L_4ccefb:
        cmp esi, dword ptr [ebx + 0x1e4]
        jnz L_4ccf24
        push 0x574760
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x57475c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574758
        call dword ptr [node_flag31_set_by_name_4cf470]
        add esp, 0xc
    L_4ccf24:
        cmp esi, dword ptr [ebx + 0x1e8]
        jnz L_4ccf4d
        push 0x574750
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x57474c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574748
        call dword ptr [node_flag31_set_by_name_4cf470]
        add esp, 0xc
    L_4ccf4d:
        cmp esi, dword ptr [ebx + 0x1ec]
        jnz L_4cd97d
        push 0x574740
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x57473c
        call dword ptr [node_flag31_set_by_name_4cf470]
        push 0x574738
        call dword ptr [node_flag31_set_by_name_4cf470]
        add esp, 0xc
        jmp L_4cd97d
    L_4ccf7f:
        mov ecx, dword ptr [ebx + 0x1e0]
        mov eax, 0x4
        cmp esi, ecx
        jnz L_4ccff0
        test ebp, ebp
        jnz L_4ccfa4
        cmp dword ptr [ebx + 0x110], eax
        jnz L_4ccfa4
        mov dword ptr [ebx + 0x1d4], 0x1
    L_4ccfa4:
        cmp esi, dword ptr [ebx + 0x1e0]
        jnz L_4ccff0
        cmp ebp, 0x1
        jnz L_4ccff0
        cmp dword ptr [ebx + 0x110], eax
        jnz L_4ccff0
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4ccff0
        mov ecx, dword ptr [ebx + 0x1c8]
        add eax, 0x10
        push 0x0
        push eax
        mov edx, dword ptr [ecx + 0xcc]
        push 0x266
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4ccff0:
        mov eax, dword ptr [ebx + 0x1e0]
        mov ebp, 0x2
        cmp esi, eax
        jnz L_4cd091
        mov eax, dword ptr [esp + 0xa8]
        test eax, eax
        jnz L_4cd027
        cmp dword ptr [ebx + 0x110], ebp
        jnz L_4cd027
        mov dword ptr [ebx + 0x110], 0x3
        mov dword ptr [ebx + 0x18], 0x0
    L_4cd027:
        cmp esi, dword ptr [ebx + 0x1e0]
        jnz L_4cd091
        cmp dword ptr [esp + 0xa8], 0x1
        jnz L_4cd091
        cmp dword ptr [ebx + 0x110], ebp
        jnz L_4cd091
        mov ecx, dword ptr [ebx + 0x1c8]
        lea eax, dword ptr [esp + 0x10]
        mov dword ptr [esp + 0x10], 0x43468000
        mov dword ptr [esp + 0x14], 0x44880ccd
        mov dword ptr [esp + 0x18], 0x4194cccd
        mov edx, dword ptr [ecx + 0xcc]
        push 0x0
        push eax
        push 0x266
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cd091:
        mov eax, dword ptr [ebx + 0x1e4]
        or edi, 0xffffffff
        cmp esi, eax
        jnz L_4cd16a
        mov ecx, dword ptr [esp + 0xa8]
        mov eax, 0x1
        cmp ecx, eax
        jnz L_4cd16f
        cmp dword ptr [ebx + 0x110], eax
        jnz L_4cd10f
        push eax
        push 0x2d7
        mov dword ptr [ebx + 0x110], ebp
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr [ebx + 0x140]
        add esp, 0x10
        cmp ecx, edi
        jnz L_4cd10f
        add eax, 0x10
        push 0x1
        push eax
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x14
        mov dword ptr [ebx + 0x140], eax
    L_4cd10f:
        push 0x574760
        mov word ptr [ebx + 0x1f4], 0x0
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x57475c
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x574758
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        mov ecx, dword ptr [ebx + 0x204]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x10
        test eax, eax
        jz L_4cd16a
        mov ecx, dword ptr [eax + 0x18]
        push eax
        and ecx, 0xffbfffff
        mov dword ptr [eax + 0x18], ecx
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [chain_140_move_front_8_4a6c40]
        add esp, 0x8
    L_4cd16a:
        mov eax, 0x1
    L_4cd16f:
        cmp esi, dword ptr [ebx + 0x1e8]
        jnz L_4cd242
        cmp dword ptr [esp + 0xa8], eax
        jnz L_4cd242
        cmp dword ptr [ebx + 0x110], eax
        jnz L_4cd1e2
        push 0x1
        push 0x2d7
        mov dword ptr [ebx + 0x110], ebp
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr [ebx + 0x140]
        add esp, 0x10
        cmp ecx, edi
        jnz L_4cd1e2
        add eax, 0x10
        push 0x1
        push eax
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x14
        mov dword ptr [ebx + 0x140], eax
    L_4cd1e2:
        push 0x574750
        mov word ptr [ebx + 0x1f4], 0x1
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x57474c
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x574748
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        mov ecx, dword ptr [ebx + 0x208]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x10
        test eax, eax
        jz L_4cd23d
        mov ecx, dword ptr [eax + 0x18]
        push eax
        and ecx, 0xffbfffff
        mov dword ptr [eax + 0x18], ecx
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [chain_140_move_front_8_4a6c40]
        add esp, 0x8
    L_4cd23d:
        mov eax, 0x1
    L_4cd242:
        cmp esi, dword ptr [ebx + 0x1ec]
        jnz L_4cd30e
        cmp dword ptr [esp + 0xa8], eax
        jnz L_4cd30e
        cmp dword ptr [ebx + 0x110], eax
        jnz L_4cd2b5
        push 0x1
        push 0x2d7
        mov dword ptr [ebx + 0x110], ebp
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr [ebx + 0x140]
        add esp, 0x10
        cmp ecx, edi
        jnz L_4cd2b5
        add eax, 0x10
        push 0x1
        push eax
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [world_icon_add_4948e0]
        add esp, 0x14
        mov dword ptr [ebx + 0x140], eax
    L_4cd2b5:
        push 0x574740
        mov word ptr [ebx + 0x1f4], bp
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x57473c
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        push 0x574738
        call dword ptr [node_flag31_clear_by_name_4cf4c0]
        mov ecx, dword ptr [ebx + 0x20c]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x10
        test eax, eax
        jz L_4cd30e
        mov edi, dword ptr [eax + 0x18]
        push eax
        and edi, 0xffbfffff
        mov dword ptr [eax + 0x18], edi
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [chain_140_move_front_8_4a6c40]
        add esp, 0x8
    L_4cd30e:
        mov eax, dword ptr [ebx + 0x1e4]
        mov edi, 0x400000
        cmp esi, eax
        jnz L_4cd358
        mov eax, dword ptr [esp + 0xa8]
        test eax, eax
        jnz L_4cd358
        mov eax, dword ptr [ebx + 0x204]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cd358
        mov ecx, dword ptr [eax + 0x18]
        push eax
        or ecx, edi
        mov dword ptr [eax + 0x18], ecx
        call dword ptr [send_122_49ab00]
        mov ecx, dword ptr [eax + 0x25c]
        push ecx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
    L_4cd358:
        cmp esi, dword ptr [ebx + 0x1e8]
        jnz L_4cd39b
        mov eax, dword ptr [esp + 0xa8]
        test eax, eax
        jnz L_4cd39b
        mov edx, dword ptr [ebx + 0x208]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cd39b
        mov ebp, dword ptr [eax + 0x18]
        push eax
        or ebp, edi
        mov dword ptr [eax + 0x18], ebp
        call dword ptr [send_122_49ab00]
        mov eax, dword ptr [eax + 0x25c]
        push eax
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
    L_4cd39b:
        cmp esi, dword ptr [ebx + 0x1ec]
        jnz L_4cd97d
        mov eax, dword ptr [esp + 0xa8]
        test eax, eax
        jnz L_4cd97d
        mov ecx, dword ptr [ebx + 0x20c]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4cd97d
        mov esi, dword ptr [eax + 0x18]
        push eax
        or esi, edi
        mov dword ptr [eax + 0x18], esi
        call dword ptr [send_122_49ab00]
        mov edx, dword ptr [eax + 0x25c]
        push edx
        call dword ptr [grid_object_cells_update_4a6ca0]
        add esp, 0x8
        jmp L_4cd97d
    L_4cd3ef:
        mov eax, dword ptr [ebx + 0xb0]
        push 0x0
        push 0x0
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [ebx + 0xf4], eax
        add esp, 0xc
        mov dword ptr [ebx + 0x5c], 0x1
        jmp L_4cd97d
    L_4cd414:
        cmp eax, 0x93e
        ja L_4cd6d5
        jz L_4cd5ff
        add eax, 0xfffff6d7
        cmp eax, 0x14
        ja L_4cd97d
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4cda4c]
        cmp ecx, 0
        je L_4cd4a9
        cmp ecx, 1
        je L_4cd51e
        cmp ecx, 2
        je L_4cd468
        cmp ecx, 3
        je L_4cd442
        cmp ecx, 4
        je L_4cd59c
        cmp ecx, 5
        je L_4cd5b0
        cmp ecx, 6
        je L_4cd58b
        cmp ecx, 7
        je L_4cd97d
        int 3  // Sprungtabelle 0x4cda2c (8 Einträge), ecx vorher geprüft
    L_4cd442:
        mov edx, dword ptr [ebx + 0x1c8]
        mov ecx, dword ptr [ebx + 0x88]
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        push eax
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [ebx + 0xcc], eax
        jmp L_4cd97d
    L_4cd468:
        mov edx, dword ptr [ebx + 0x11c]
        mov eax, dword ptr [ebx + 0x114]
        mov dword ptr [ebx + 0x18], edx
        mov dword ptr [ebx + 0x110], eax
        mov eax, dword ptr [ebx + 0x1d8]
        test eax, eax
        jz L_4cd97d
        mov ecx, dword ptr [ebx + 0x1cc]
        push ecx
        call dword ptr [unit_send_263_clear_flags_4f3a40]
        add esp, 0x4
        mov dword ptr [ebx + 0x1d8], 0x0
        jmp L_4cd97d
    L_4cd4a9:
        push 0x574688
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x110]
        add esp, 0x4
        xor esi, esi
        cmp eax, 0x5
        jnz L_4cd4f2
        cmp dword ptr [ebx + 0x370], esi
        jnz L_4cd4f2
        mov dword ptr [ebx + 0x370], 0x1
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        mov edx, dword ptr [ebx + 0x7c]
        push edx
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4cd4e6:
        mov dword ptr [ebx + 0x7c], 0xffffffff
        jmp L_4cd97d
    L_4cd4f2:
        cmp eax, 0x4
        jnz L_4cd97d
        push 0x573f88
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        mov dword ptr [ebx + 0x18], esi
        mov dword ptr [ebx + 0x54], esi
        jmp L_4cd97d
    L_4cd51e:
        mov ebx, dword ptr [ebx + 0xcc]
        xor edx, edx
        cmp ebx, edx
        jz L_4cd97d
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x4c]
        rep stosd
        mov ecx, dword ptr [esp + 0x98]
        mov dword ptr [esp + 0x4c], esi
        mov esi, dword ptr [esp + 0x38]
        lea eax, dword ptr [esp + 0x4c]
        push esi
        push eax
        push edx
        push ecx
        push 0xf4
        mov dword ptr [esp + 0x64], ebx
        mov dword ptr [esp + 0x78], 0x3f800000
        mov dword ptr [esp + 0x6c], edx
        mov dword ptr [esp + 0x68], edx
        mov dword ptr [esp + 0x80], ecx
        mov dword ptr [esp + 0x70], 0x31
        mov dword ptr [esp + 0x7c], ebp
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4cd97d
    L_4cd58b:
        mov eax, dword ptr [ebx + 0x1e0]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cd59c:
        mov eax, dword ptr [ebx + 0x1c8]
        mov eax, dword ptr [eax + 0x10]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    L_4cd5b0:
        test ebp, ebp
        jnz L_4cd5c2
        mov ecx, dword ptr [esi + 0x10]
        mov dword ptr [ebx + 0x1e0], ecx
        jmp L_4cd97d
    L_4cd5c2:
        cmp ebp, 0x1
        jnz L_4cd5d5
        mov edx, dword ptr [esi + 0x10]
        mov dword ptr [ebx + 0x1e4], edx
        jmp L_4cd97d
    L_4cd5d5:
        cmp ebp, 0x2
        jnz L_4cd5e8
        mov eax, dword ptr [esi + 0x10]
        mov dword ptr [ebx + 0x1e8], eax
        jmp L_4cd97d
    L_4cd5e8:
        cmp ebp, 0x3
        jnz L_4cd97d
        mov ecx, dword ptr [esi + 0x10]
        mov dword ptr [ebx + 0x1ec], ecx
        jmp L_4cd97d
    L_4cd5ff:
        mov eax, dword ptr [ebx + 0x284]
        test eax, eax
        jz L_4cd610
        mov eax, dword ptr [eax + 0x8]
        or dword ptr [eax + 0x20], 0x4
    L_4cd610:
        mov edx, dword ptr [ebx + 0x280]
        mov eax, dword ptr [ebx + 0x278]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [ebx + 0x280]
        mov edx, dword ptr [ebx + 0x278]
        push 0x3f800000
        push 0x9
        push 0x0
        or edi, 0xffffffff
        push 0x53f5d0
        push edi
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x278]
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [ebx + 0x278]
        mov ebp, dword ptr [eax + 0xc]
        and ebp, 0xfffffdff
        mov dword ptr [eax + 0xc], ebp
        mov eax, dword ptr [ebx + 0x270]
        push eax
        call dword ptr [send_11a_49ad60]
        add esp, 0x2c
        test eax, eax
        jz L_4cd696
        mov ecx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x31b
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cd696:
        push 0x574734
        mov dword ptr [ebx + 0x250], edi
        call dword ptr [node_flag31_set_by_name_4cf470]
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x4426892e
        push edx
        push 0xb3
        mov dword ptr [esp + 0x20], 0x441ec042
        mov dword ptr [esp + 0x24], 0x4201115c
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0xc
        jmp L_4cd97d
    L_4cd6d5:
        cmp eax, 0xc13
        ja L_4cd861
        jz L_4cd807
        sub eax, 0x93f
        jz L_4cd731
        dec eax
        jz L_4cd714
        dec eax
        jnz L_4cd97d
        lea edi, dword ptr [ebx + 0x230]
        mov ecx, 0x8
        push 0x1
        push ebx
        rep movsd
        call dword ptr [melting_bridge_create_4cf5b0]
        add esp, 0x8
        jmp L_4cd97d
    L_4cd714:
        lea edi, dword ptr [ebx + 0x210]
        mov ecx, 0x8
        push 0x0
        push ebx
        rep movsd
        call dword ptr [melting_bridge_create_4cf5b0]
        add esp, 0x8
        jmp L_4cd97d
    L_4cd731:
        mov eax, dword ptr [ebx + 0x28c]
        test eax, eax
        jz L_4cd742
        mov eax, dword ptr [eax + 0x8]
        or dword ptr [eax + 0x20], 0x4
    L_4cd742:
        mov eax, dword ptr [ebx + 0x280]
        mov ecx, dword ptr [ebx + 0x27c]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x280]
        mov eax, dword ptr [ebx + 0x27c]
        push 0x3f800000
        push 0x9
        push 0x0
        or edi, 0xffffffff
        push 0x53f5d0
        push edi
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [ebx + 0x27c]
        mov ecx, dword ptr [eax + 0xc]
        and ecx, 0xffffffbf
        mov dword ptr [eax + 0xc], ecx
        mov eax, dword ptr [ebx + 0x27c]
        mov ebp, dword ptr [eax + 0xc]
        and ebp, 0xfffffdff
        mov dword ptr [eax + 0xc], ebp
        mov ecx, dword ptr [ebx + 0x26c]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x2c
        test eax, eax
        jz L_4cd7c8
        mov edx, dword ptr [eax + 0xcc]
        push 0x0
        push 0x0
        push 0x31b
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cd7c8:
        push 0x574730
        mov dword ptr [ebx + 0x254], edi
        call dword ptr [node_flag31_set_by_name_4cf470]
        lea eax, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x14], 0x43aa6678
        push eax
        push 0xb4
        mov dword ptr [esp + 0x20], 0x43bf8950
        mov dword ptr [esp + 0x24], 0x42131bdf
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0xc
        jmp L_4cd97d
    L_4cd807:
        mov eax, dword ptr [ebx + 0xb4]
        xor esi, esi
        cmp ebp, eax
        jnz L_4cd829
        push esi
        push 0x1
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cd829:
        cmp ebp, dword ptr [ebx + 0xb0]
        jnz L_4cd840
        mov ecx, dword ptr [ebx + 0x80]
        push ecx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x4
    L_4cd840:
        cmp ebp, dword ptr [ebx + 0x88]
        jnz L_4cd97d
        mov dword ptr [ebx + 0xcc], esi
        mov dword ptr [ebx + 0x24], 0x2
        mov dword ptr [ebx + 0x18], esi
        jmp L_4cd97d
    L_4cd861:
        cmp eax, 0xc1c
        jz L_4cd8d5
        cmp eax, 0x1413
        jz L_4cd4e6
        cmp eax, 0x1717
        jnz L_4cd97d
        push esi
        push ebp
        push 0x574644
        call dword ptr [bt_log]
        add esp, 0xc
        cmp esi, 0x573f28
        jnz L_4cd89a
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
    L_4cd89a:
        cmp esi, 0x573f58
        jnz L_4cd97d
        push 0x574634
        call dword ptr [bt_log]
        push ebx
        call dword ptr [props_reset_by_variant_4cec70]
        add esp, 0x8
        push 0x0
        push 0x0
        push 0x1617
        call dword ptr [global_5b7ef0_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4cd97d
    L_4cd8d5:
        push 0x57461c
        mov dword ptr [ebx + 0x120], esi
        mov dword ptr [ebx + 0x124], ebp
        call dword ptr [bt_log]
        mov edx, dword ptr [ebx + 0xcc]
        push 0x0
        push 0x0
        push 0x942
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x1c8]
        mov dword ptr [esp + 0x24], 0x4473e000
        mov dword ptr [esp + 0x28], 0x43050000
        mov dword ptr [esp + 0x2c], 0x41033333
        mov ebp, dword ptr [eax + 0x18]
        or ebp, 0x10c00000
        mov dword ptr [eax + 0x18], ebp
        mov eax, dword ptr [ebx + 0x1c8]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x18
        test eax, eax
        jz L_4cd961
        mov eax, dword ptr [ebx + 0x1c8]
        lea edx, dword ptr [esp + 0x10]
        push 0x0
        push edx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x266
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4cd961:
        push 0x1
        call dword ptr [send_126_244_4f0c30]
        push 0x0
        push 0x0
        push 0x1770
        push edi
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x14
        mov dword ptr [ebx + 0x1c], eax
    L_4cd97d:
        mov eax, dword ptr [esp + 0xa0]
        mov ecx, dword ptr [esp + 0xa4]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xb4]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0xa8]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0xa8]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x84
        ret
    }
}
RE_HOOK(0x4caaa0, entry_f_message_4caaa0, "81 ec 84 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0xe (eingetragen in text_4c.cpp, table_entry_set_0e_4cff50), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, c1m7_set_retrieval_zone_4d0f30, vec4_normalize_53cd80, sound_buffer_get;
// Texte "C1M7:_Create", "Export/SSE/c1m7/c1m7_init.SS"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4cffb0
__declspec(naked) int __cdecl entry_e_message_4cffb0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                     void* /*a5*/) {
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x18]
        mov ebx, dword ptr [esp + 0x28]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x28]
        cmp eax, 0x919
        ja L_4d0845
        cmp eax, 0x919
        jz L_4d082d
        cmp eax, 0x913
        ja L_4d0701
        jz L_4d049c
        dec eax
        cmp eax, 0xf
        ja L_4d037e
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4d0bac]
        cmp ecx, 0
        je L_4d000d
        cmp ecx, 1
        je L_4d025a
        cmp ecx, 2
        je L_4d03b8
        cmp ecx, 3
        je L_4d03ad
        cmp ecx, 4
        je L_4d037e
        int 3  // Sprungtabelle 0x4d0b98 (5 Einträge), ecx vorher geprüft
    L_4d000d:
        push 0x5752b8
        call dword ptr [bt_log]
        mov ecx, 0x54
        xor eax, eax
        mov edi, esi
        push esi
        rep stosd
        xor edi, edi
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x4], edi
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0x24], edi
        mov dword ptr [esi + 0x28], edi
        mov dword ptr [esi + 0x2c], edi
        mov dword ptr [esi + 0x30], edi
        mov dword ptr [esi + 0x34], edi
        mov dword ptr [esi + 0x38], edi
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x40], edi
        call dword ptr [c1m7_set_retrieval_zone_4d0f30]
        mov dword ptr [esi + 0x44], edi
        mov dword ptr [esi + 0x48], edi
        mov dword ptr [esi + 0x4c], edi
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x54], edi
        mov dword ptr [esi + 0x58], edi
        mov dword ptr [esi + 0x5c], edi
        mov dword ptr [esi + 0x60], edi
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi + 0x68], edi
        mov dword ptr [esi + 0x7c], edi
        mov dword ptr [esi + 0x80], 0xffffffff
        xor edx, edx
        mov dword ptr [esi + 0x84], edi
        mov dword ptr [esi + 0x88], edi
        mov dword ptr [esi + 0x8c], edi
        mov dword ptr [esi + 0x90], edx
        add esp, 0x8
        mov dword ptr [esi + 0x94], edx
        xor eax, eax
        mov dword ptr [esi + 0x98], edx
        mov ecx, 0x4
        mov dword ptr [esi + 0x9c], edx
        mov dword ptr [esi + 0xa0], edx
        mov dword ptr [esi + 0xa4], edi
        mov dword ptr [esi + 0xa8], eax
        mov dword ptr [esi + 0xac], eax
        mov dword ptr [esi + 0xb0], eax
        mov dword ptr [esi + 0xb4], eax
        mov dword ptr [esi + 0xb8], edi
        mov dword ptr [esi + 0xbc], edi
        mov dword ptr [esi + 0xc4], edi
        mov dword ptr [esi + 0xc0], edi
        lea eax, dword ptr [esi + 0xd8]
    L_4d00ed:
        mov dword ptr [eax - 0x10], edi
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x10], edi
        mov dword ptr [eax + 0x50], edi
        mov dword ptr [eax + 0x68], edi
        add eax, 0x4
        dec ecx
        jnz L_4d00ed
        mov ecx, 0x3f800000
        mov dword ptr [esi + 0xf8], edi
        mov dword ptr [esi + 0xfc], edi
        mov dword ptr [esi + 0x100], ecx
        mov dword ptr [esi + 0x104], ecx
        mov ebx, 0x574d10
        mov dword ptr [esi + 0x108], ecx
        mov dword ptr [esi + 0x10c], ecx
        mov dword ptr [esi + 0x110], ecx
        mov dword ptr [esi + 0x114], ecx
        mov dword ptr [esi + 0x118], edi
        mov dword ptr [esi + 0x11c], edi
        mov dword ptr [esi + 0x120], edi
        mov dword ptr [esi + 0x124], edi
    L_4d0153:
        push ebx
        call dword ptr [vec4_normalize_53cd80]
        add ebx, 0x10
        add esp, 0x4
        cmp ebx, 0x574d70
        jl L_4d0153
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x800
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0x1
        push edi
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        add esp, 0x18
        mov dword ptr [esi + 0x44], eax
        push 0x1
        push 0x1
        push edi
        push ebp
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        lea ebx, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x138], eax
        add esp, 0x14
        mov eax, ebx
        mov ecx, 0x3
    L_4d01b1:
        mov dword ptr [eax + 0xc], edi
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_4d01b1
        push 0x575298
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x575278
        mov dword ptr [ebx], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x575258
        mov dword ptr [esi + 0xc], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57523c
        mov dword ptr [esi + 0x10], eax
        call dword ptr [bt_log]
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c1m7_create_in_game_units_4d0bc0]
        push esi
        call dword ptr [send_12b_callback_4d0cd0]
        push esi
        call dword ptr [c1m7_init_event_icons_4d0e50]
        push esi
        call dword ptr [c1m7_init_list_entries_74_4d0ec0]
        push esi
        call dword ptr [c1m7_protect_sigma5_4d1d40]
        push esi
        call dword ptr [c1m7_protect_escorts_4d1dc0]
        push esi
        call dword ptr [load_rope_fx01_sprites_4d2c60]
        call dword ptr [bug_holes_collect_5b8374_4f1860]
        push edi
        call dword ptr [c1m7_wall_links_4d32d0]
        push edi
        call dword ptr [owner_flag28_bit7_4adea0]
        push edi
        call dword ptr [owner_flag28_bit8_4aded0]
        push edi
        call dword ptr [dispatch_737_d15_4ae0e0]
        push edi
        call dword ptr [dispatch_738_then_723_4ae120]
        add esp, 0x40
        push edi
        call dword ptr [dispatch_739_then_723_4ae140]
        push edi
        call dword ptr [dispatch_73b_then_723_4ae160]
        add esp, 0x8
        jmp L_4d037e
    L_4d025a:
        push 0x57522c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x80]
        add esp, 0x4
        cmp eax, -0x1
        jz L_4d027b
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4d027b:
        push 0x800
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea ebx, dword ptr [esi + 0x8]
        mov ebp, 0x3
        xor edi, edi
    L_4d0297:
        mov eax, dword ptr [ebx]
        cmp eax, edi
        jz L_4d02a8
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [ebx], edi
    L_4d02a8:
        add ebx, 0x4
        dec ebp
        jnz L_4d0297
        lea ebx, dword ptr [esi + 0x6c]
        mov ebp, 0x2
    L_4d02b6:
        mov eax, dword ptr [ebx]
        cmp eax, -0x1
        jz L_4d02c6
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4d02c6:
        add ebx, 0x4
        dec ebp
        jnz L_4d02b6
        lea ebx, dword ptr [esi + 0x74]
        mov ebp, 0x2
    L_4d02d4:
        mov eax, dword ptr [ebx]
        cmp eax, -0x1
        jz L_4d02e4
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4d02e4:
        add ebx, 0x4
        dec ebp
        jnz L_4d02d4
        lea ebx, dword ptr [esi + 0xe8]
        mov ebp, 0x4
    L_4d02f5:
        mov eax, dword ptr [ebx - 0x20]
        cmp eax, edi
        jz L_4d0305
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_4d0305:
        mov eax, dword ptr [ebx]
        cmp eax, edi
        jz L_4d0316
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [ebx], edi
    L_4d0316:
        add ebx, 0x4
        dec ebp
        jnz L_4d02f5
        mov eax, dword ptr [esi + 0xf8]
        cmp eax, edi
        jz L_4d0335
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0xf8], edi
    L_4d0335:
        mov eax, dword ptr [esi + 0x138]
        cmp eax, edi
        jz L_4d0348
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
    L_4d0348:
        test byte ptr [esi + 0x4], 0x1
        jnz L_4d0367
        mov eax, dword ptr [esi + 0xc0]
        cmp eax, edi
        jz L_4d0367
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0xc0], edi
    L_4d0367:
        mov eax, dword ptr [esi + 0x44]
        cmp eax, edi
        jz L_4d037a
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x44], edi
    L_4d037a:
        mov ebp, dword ptr [esp + 0x20]
    L_4d037e:
        mov eax, dword ptr [esp + 0x28]
        mov ecx, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x3c]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x30]
        push ecx
        push ebp
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d03ad:
        push esi
        call dword ptr [c1m7_nodes_aim_at_units_4d2af0]
        add esp, 0x4
        jmp L_4d037e
    L_4d03b8:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x48]
        xor edi, edi
        fstp dword ptr [esi + 0x48]
        test byte ptr [esi], 0x2
        jz L_4d03f8
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x7c]
        fst dword ptr [esi + 0x7c]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4d03f8
        push 0x575210
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi + 0x7c], edi
        mov dword ptr [esi], eax
    L_4d03f8:
        push esi
        push ebp
        call dword ptr [c1m7_update_4d0f80]
        push esi
        call dword ptr [icon_timers_tick_4_4d2950]
        push esi
        call dword ptr [spawn_effects_table_4d3070]
        mov eax, dword ptr [esi]
        add esp, 0x10
        test ah, 0x80
        jz L_4d047c
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x54]
        test dword ptr [esi], 0x20000
        fst dword ptr [esi + 0x54]
        jnz L_4d0449
        fcomp dword ptr ds:[0x55c570]
        fnstsw ax
        test ah, 0x41
        jnz L_4d044b
        push 0x20000
        push esi
        push ebp
        mov dword ptr [esi + 0x54], edi
        call dword ptr [fn_4d1470]
        add esp, 0xc
        jmp L_4d044b
    L_4d0449:
        fstp st
    L_4d044b:
        test dword ptr [esi], 0x40000
        jnz L_4d0472
        fld dword ptr [esi + 0x54]
        fcomp dword ptr ds:[0x55c3bc]
        fnstsw ax
        test ah, 0x41
        jnz L_4d0472
        push 0x40000
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
    L_4d0472:
        push esi
        push ebp
        call dword ptr [c1m7_units_fade_421_4d2570]
        add esp, 0x8
    L_4d047c:
        call dword ptr [global_5b859c_addr]
        cmp eax, edi
        jz L_4d037e
        test byte ptr [eax], 0x1
        jz L_4d037e
        call dword ptr [camera_control_update_4f1c20]
        jmp L_4d037e
    L_4d049c:
        xor edi, edi
        cmp ebx, edi
        jnz L_4d04af
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d04af:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4d037e
        mov edx, dword ptr [esp + 0x30]
        test dword ptr [edx + 0x18], 0x10000
        jz L_4d06f4
        call dword ptr [send_11b_49adc0]
        cmp eax, edi
        jz L_4d06f4
        mov ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [ecx + 0x14]
        mov ecx, dword ptr [eax + 0x8]
        cmp edx, ecx
        jnz L_4d06f4
        mov eax, dword ptr [esp + 0x2c]
        push 0x5690b8
        lea ebx, dword ptr [eax + 0x44]
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d0527
        test byte ptr [esi], 0x4
        jnz L_4d06f4
        push 0x4
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d0527:
        push 0x56ddb8
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d0564
        mov eax, dword ptr [esi]
        test al, 0x8
        jnz L_4d06f4
        test al, 0x4
        jz L_4d06f4
        push 0x8
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d0564:
        push 0x56dd80
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4d06f4
        push 0x56dd68
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4d06f4
        push 0x56fc4c
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d05d1
        mov eax, dword ptr [esi]
        test ah, 0x1
        jnz L_4d06f4
        test al, 0x20
        jz L_4d06f4
        push 0x100
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d05d1:
        push 0x570d4c
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d0613
        mov eax, dword ptr [esi]
        test ah, 0x2
        jnz L_4d06f4
        test ah, 0x1
        jz L_4d06f4
        push 0x200
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d0613:
        push 0x56dd50
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d0655
        mov eax, dword ptr [esi]
        test ah, 0x4
        jnz L_4d06f4
        test ah, 0x2
        jz L_4d06f4
        push 0x400
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d0655:
        push 0x56fc48
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d0693
        mov eax, dword ptr [esi]
        test ah, 0x10
        jnz L_4d06f4
        test ah, 0x8
        jz L_4d06f4
        push 0x1000
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4d0693:
        push 0x56ddcc
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d06f4
        cmp dword ptr [esi + 0x64], 0x6
        jnz L_4d06f4
        mov ebx, dword ptr [esp + 0x30]
        mov ecx, dword ptr [ebx + 0x10]
        push ecx
        push esi
        call dword ptr [in_table_a8_4d35f0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_4d06f4
        mov edx, dword ptr [ebx + 0x10]
        push edx
        push 0x5751ec
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xbc]
        add esp, 0x8
        inc eax
        push edi
        push ebx
        push 0x114
        mov dword ptr [esi + 0xbc], eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4d06f4:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0xc
        ret
    L_4d0701:
        sub eax, 0x915
        jz L_4d07ab
        sub eax, 0x2
        jz L_4d077f
        dec eax
        jnz L_4d037e
        call dword ptr [global_5b8374_addr]
        mov ebx, eax
        mov eax, dword ptr [esp + 0x2c]
        push eax
        push 0x5751c8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        xor edi, edi
        test al, 0x40
        jnz L_4d0756
        cmp dword ptr [ebx + 0x8], edi
        jnz L_4d0756
        push 0x5751a4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x40
        mov dword ptr [esi], eax
        jmp L_4d037e
    L_4d0756:
        test al, 0x80
        jnz L_4d037e
        cmp dword ptr [ebx + 0xc], edi
        jnz L_4d037e
        push 0x575180
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x80
        mov dword ptr [esi], eax
        jmp L_4d037e
    L_4d077f:
        test dword ptr [esi], 0x800000
        jnz L_4d0796
        push 0x800000
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
    L_4d0796:
        push esi
        call dword ptr [c1m7_enable_escorts_4d2180]
        add esp, 0x4
        mov dword ptr [esi + 0x64], 0x5
        jmp L_4d037e
    L_4d07ab:
        push 0x575168
        mov dword ptr [esp + 0x24], 0x3fe66666
        call dword ptr [bt_log]
        fld dword ptr [edi + 0x8]
        push ecx
        mov dword ptr [esp + 0x18], 0x0
        mov dword ptr [esp + 0x1c], 0x3f800000
        mov dword ptr [esp + 0x20], 0x0
        fstp qword ptr [esp]
        fld dword ptr [edi + 0x4]
        sub esp, 0x8
        fstp qword ptr [esp]
        fld dword ptr [edi]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x575148
        call dword ptr [bt_log]
        lea ecx, dword ptr [esp + 0x2c]
        push ecx
        push edi
        push 0x57513c
        call dword ptr [dispatch_133_497b60]
        lea edx, dword ptr [esp + 0x48]
        lea eax, dword ptr [esp + 0x38]
        push edx
        push eax
        push edi
        call dword ptr [send_733_flag0_4adf00]
        push 0x1
        call dword ptr [set_input_locked_52cfe0]
        add esp, 0x38
        mov dword ptr [esi + 0x64], 0x1
        jmp L_4d0b78
    L_4d082d:
        push 0x575120
        call dword ptr [bt_log]
        push esi
        call dword ptr [c1m7_halt_mission_4d36f0]
        add esp, 0x8
        jmp L_4d037e
    L_4d0845:
        cmp eax, 0x939
        ja L_4d0911
        jz L_4d08f8
        sub eax, 0x91a
        jz L_4d089d
        sub eax, 0x2
        jz L_4d0882
        sub eax, 0xb
        jnz L_4d037e
        mov ecx, dword ptr [esp + 0x2c]
        push ecx
        push 0x575100
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4d037e
    L_4d0882:
        cmp ebx, 0x18
        jnz L_4d037e
        push 0x5750e8
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4d037e
    L_4d089d:
        push edi
        push 0x5750c4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x88]
        add esp, 0x8
        cmp edi, eax
        jnz L_4d037e
        push 0x575090
        call dword ptr [bt_log]
        push 0x2d0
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
        push esi
        call dword ptr [c1m7_halt_mission_4d36f0]
        add esp, 0x14
        jmp L_4d037e
    L_4d08f8:
        push 0x57507c
        call dword ptr [bt_log]
        push esi
        push ebp
        call dword ptr [c1m7_resurrect_ensign_4d3680]
        add esp, 0xc
        jmp L_4d037e
    L_4d0911:
        cmp eax, 0xc13
        jz L_4d0b46
        cmp eax, 0x1413
        jz L_4d0b32
        cmp eax, 0x1717
        jnz L_4d037e
        mov edx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [esp + 0x30]
        push edx
        push eax
        push 0x575038
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4d037e
        mov eax, dword ptr [esp + 0x2c]
        xor edi, edi
        cmp eax, 0x5749c8
        jnz L_4d0981
        push 0x575000
        call dword ptr [bt_log]
        mov dword ptr [esi + 0x48], edi
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x7c], edi
        jmp L_4d037e
    L_4d0981:
        cmp eax, 0x5749e0
        jnz L_4d09c7
        push 0x574fcc
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0x64], 0x2
        push 0x1
        push 0x2
        push 0x2c7
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov dword ptr [esi + 0x48], edi
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x7c], edi
        jmp L_4d037e
    L_4d09c7:
        cmp eax, 0x5749f8
        jnz L_4d0a29
        push 0x574f90
        call dword ptr [bt_log]
        push 0x574f70
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x6c]
        push ecx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov edx, dword ptr [esi + 0x74]
        push edx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov eax, dword ptr [esi + 0x74]
        push 0x1
        push eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        push edi
        push edi
        push 0x570d4c
        push 0x31f
        push esi
        push ebp
        call dword ptr [sound_entry_find_play_4b48b0]
        mov dword ptr [esi + 0x80], eax
        mov eax, dword ptr [esi]
        add esp, 0x30
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x7c], edi
        jmp L_4d037e
    L_4d0a29:
        cmp eax, 0x574a10
        jnz L_4d0a4b
        push 0x574f38
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi + 0x7c], edi
        mov dword ptr [esi], eax
        jmp L_4d037e
    L_4d0a4b:
        cmp eax, 0x574a28
        jnz L_4d0a6d
        push 0x574f00
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi + 0x7c], edi
        mov dword ptr [esi], eax
        jmp L_4d037e
    L_4d0a6d:
        cmp eax, 0x574a40
        jnz L_4d0ace
        push 0x574eb4
        call dword ptr [bt_log]
        push 0x574e94
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x78]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [esi + 0x78]
        push 0x1
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x14
        mov dword ptr [esi + 0x64], 0x3
        push 0x1
        push 0x3
        push 0x2c7
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi + 0x7c], edi
        mov dword ptr [esi], eax
        jmp L_4d037e
    L_4d0ace:
        cmp eax, 0x574a58
        jnz L_4d0b24
        push 0x574e58
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x40000
        jnz L_4d0afa
        push 0x40000
        push esi
        push ebp
        call dword ptr [fn_4d1470]
        add esp, 0xc
    L_4d0afa:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, edi
        jz L_4d0b24
        add eax, 0x10
        push edi
        push eax
        push 0x917
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4d0b24:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x7c], edi
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_4d037e
    L_4d0b32:
        push ebx
        push edi
        push 0x574e28
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4d037e
    L_4d0b46:
        push ebx
        push edi
        push 0x574dec
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0xc
        cmp ebx, eax
        jz L_4d037e
        mov ecx, dword ptr [esp + 0x30]
        mov eax, dword ptr [esi + 0x10]
        cmp ecx, eax
        jnz L_4d037e
        push esi
        call dword ptr [release_npc_88_c0_4d3270]
        add esp, 0x4
    L_4d0b78:
        push 0x1
        push 0x1
        push 0x2c7
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4d037e
    }
}
RE_HOOK(0x4cffb0, entry_e_message_4cffb0, "83 ec 0c 53 55 8b 6c 24 18");

// Nachrichtenfunktion des Tabelleneintrags 0x16 (eingetragen in text_4d.cpp, table_entry_set_16_4d3720), nur als
// Direktwert erreichbar. Ruft u. a. scripted_sequence_load_51ad50, sub_402450, list_869d20_add_entry_539020,
// sound_buffer_get; Texte "Export/SSE/C3M1/Ss_Intro.sse", "Export/SSE/C3M1/ss_peatree.s"; 2 Sprungtabellen als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4d3790
__declspec(naked) int __cdecl entry_16_message_4d3790(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x24
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x30]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x40]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0x91a
        mov esi, dword ptr [eax + 0x8]
        ja L_4d3e80
        jz L_4d3d80
        cmp edi, 0x913
        ja L_4d3d43
        jz L_4d3c46
        lea eax, dword ptr [edi - 0x1]
        cmp eax, 0x7
        ja L_4d3af7
        cmp eax, 0
        je L_4d37dc
        cmp eax, 1
        je L_4d3b22
        cmp eax, 2
        je L_4d3af7
        cmp eax, 3
        je L_4d3af7
        cmp eax, 4
        je L_4d3af7
        cmp eax, 5
        je L_4d3bb6
        cmp eax, 6
        je L_4d3af7
        cmp eax, 7
        je L_4d3bca
        int 3  // Sprungtabelle 0x4d408c (8 Einträge), eax vorher geprüft
    L_4d37dc:
        mov ecx, 0xe0
        xor eax, eax
        mov edi, esi
        push 0x575d0c
        rep stosd
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x575cec
        mov dword ptr [esi], eax
        call dword ptr [scripted_sequence_load_51ad50]
        xor ecx, ecx
        mov dword ptr [esi + 0x8], eax
        mov dword ptr [esi + 0xc], ecx
        add esp, 0x8
        mov dword ptr [esi + 0x10], ecx
        mov dword ptr [esi + 0x14], ecx
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x38]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x574768
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x20], 0x3f000000
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], 0x3f000000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], ecx
        lea eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        push 0x41800000
        lea ecx, dword ptr [esp + 0x24]
        push eax
        lea edx, dword ptr [esp + 0x38]
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        lea eax, dword ptr [esp + 0x44]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x54], 0x0
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x4c], 0x3f000000
        mov dword ptr [esp + 0x50], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        add esp, 0x2c
        mov dword ptr [esi + 0x188], eax
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x38]
        push 0x1
        push eax
        mov edi, dword ptr [edx + 0x8]
        push 0x5722d8
        call dword ptr [sub_402450]
        push eax
        call dword ptr [edi + 0x7c]
        mov dword ptr [esp + 0x20], 0x3e800000
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], 0x3e800000
        mov edx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], ecx
        lea eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], edx
        push 0x41800000
        lea ecx, dword ptr [esp + 0x24]
        push eax
        lea edx, dword ptr [esp + 0x38]
        push ecx
        mov ecx, dword ptr [esp + 0x54]
        lea eax, dword ptr [esp + 0x44]
        push edx
        push eax
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x44], 0x3f800000
        mov dword ptr [esp + 0x48], 0x3f800000
        push 0x669
        push ecx
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0x18c], eax
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x80000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        xor ebx, ebx
        push 0x1
        push ebx
        push 0x1
        push ebp
        mov dword ptr [esi + 0x68], ebx
        mov dword ptr [esi + 0x24], ebx
        mov dword ptr [esi + 0x74], ebx
        mov dword ptr [esi + 0x6c], ebx
        mov dword ptr [esi + 0x28], 0x2
        mov dword ptr [esi + 0x2c], ebx
        mov dword ptr [esi + 0x30], 0xffffffff
        mov dword ptr [esi + 0x34], ebx
        mov dword ptr [esi + 0x38], ebx
        mov dword ptr [esi + 0x3c], ebx
        call dword ptr [timer_add_537610]
        add esp, 0x44
        mov dword ptr [esi + 0x20], eax
        mov dword ptr [esi + 0x194], ebx
        push 0x575ce4
        call dword ptr [foreach_node_cb_4d4c10_4d4bd0]
        add esp, 0x4
        lea edx, dword ptr [esp + 0x38]
        lea eax, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x28], 0x446a4000
        push edx
        push eax
        push 0x575cd4
        mov dword ptr [esp + 0x38], 0x42a20000
        mov dword ptr [esp + 0x3c], 0x41700000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov ecx, dword ptr [esp + 0x48]
        push ebx
        push ebx
        push 0x93a
        mov eax, dword ptr [ecx + 0x8]
        push ebp
        or dword ptr [eax + 0x20], 0x4
        call dword ptr [input_dispatch]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x575ccc
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push ebx
        push eax
        push ebx
        push ebx
        push 0x1
        call dword ptr [world_icon_add_4948e0]
        mov dword ptr [esi + 0x1a0], eax
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5753e0
        push eax
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        lea ecx, dword ptr [esi + 0x40]
        add esp, 0x44
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        push 0x56ddcc
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebx
        mov dword ptr [esi + 0x350], eax
        jz L_4d3a56
        push 0x1
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4d3a56:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5690b8
        push edx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        lea ecx, dword ptr [esi + 0x58]
        push 0x575cc4
        mov edx, dword ptr [eax]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [ecx + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        push edi
        push ebx
        push ebx
        push 0x2
        call dword ptr [world_icon_add_4948e0]
        push ebx
        push 0xffffff00
        push 0x400
        push 0x11
        push ebx
        push edi
        mov dword ptr [esi + 0x1a4], eax
        call dword ptr [list_entry_add_4f9b40]
        push esi
        mov dword ptr [esi + 0x1b0], eax
        call dword ptr [load_fx01_sprite_354_4d5080]
        add esp, 0x40
        mov dword ptr [esi + 0x198], ebx
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebx
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebx
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebx
        call dword ptr [dispatch_73b_then_723_4ae160]
        push ebx
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x18
    L_4d3af3:
        mov edi, dword ptr [esp + 0x40]
    L_4d3af7:
        mov ecx, dword ptr [esp + 0x44]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x54]
        mov eax, esp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x48]
        push eax
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x24
        ret
    L_4d3b22:
        mov eax, dword ptr [esi + 0x24]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4d3b37
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x24], ebx
    L_4d3b37:
        mov eax, dword ptr [esi + 0x20]
        cmp eax, ebx
        jz L_4d3b4a
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x20], ebx
    L_4d3b4a:
        mov eax, dword ptr [esi + 0x74]
        cmp eax, ebx
        jz L_4d3b5d
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x74], ebx
    L_4d3b5d:
        lea edi, dword ptr [esi + 0x378]
        mov ebp, 0x2
    L_4d3b68:
        mov eax, dword ptr [edi - 0x10]
        cmp eax, ebx
        jz L_4d3b78
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_4d3b78:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4d3b89
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4d3b89:
        add edi, 0x4
        dec ebp
        jnz L_4d3b68
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [free_entries_and_self_51b960]
        mov eax, dword ptr [esi + 0x8]
        push eax
        call dword ptr [free_entries_and_self_51b960]
        push 0x80000
        call dword ptr [sample_free_by_mask_4f4590]
        mov ebp, dword ptr [esp + 0x44]
        add esp, 0xc
        jmp L_4d3af3
    L_4d3bb6:
        mov ecx, dword ptr [esp + 0x44]
        push ecx
        push esi
        push ebp
        call dword ptr [mission_state_reset_4d4b70]
        add esp, 0xc
        jmp L_4d3af7
    L_4d3bca:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x78]
        push esi
        fstp dword ptr [esi + 0x78]
        call dword ptr [icon_timers_tick_2_4d4ff0]
        push esi
        call dword ptr [spawn_effects_table_4d5130]
        push esi
        push ebp
        call dword ptr [repeat_4d4170_while_1_4d4130]
        push esi
        push ebp
        call dword ptr [count_units_set_30_4d40d0]
        mov al, byte ptr [esi + 0x2c]
        add esp, 0x18
        test al, 0x10
        jz L_4d3c03
        push esi
        push ebp
        call dword ptr [markers_reached_by_units_4d4e70]
        add esp, 0x8
    L_4d3c03:
        mov eax, dword ptr [esi + 0x30]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_4d3c12
        cmp dword ptr [esi + 0x18], 0xc
        jnz L_4d3c1c
    L_4d3c12:
        cmp dword ptr [esi + 0x68], 0x1
        jnz L_4d3af7
    L_4d3c1c:
        cmp dword ptr [esi + 0x6c], ebx
        jnz L_4d3af7
        cmp dword ptr [esi + 0x74], ebx
        jnz L_4d3af7
        push ebx
        push ebx
        push 0x2710
        push ebp
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x10
        mov dword ptr [esi + 0x74], eax
        jmp L_4d3af7
    L_4d3c46:
        mov edx, dword ptr [esp + 0x48]
        test dword ptr [edx + 0x18], 0x10000
        jz L_4d3d36
        mov eax, dword ptr [esp + 0x44]
        mov ebp, 0x575cc4
        xor ebx, ebx
        lea ecx, dword ptr [eax + 0x44]
        mov edi, ecx
    L_4d3c67:
        mov dl, byte ptr [edi]
        mov al, dl
        cmp dl, byte ptr [ebp]
        jnz L_4d3c8c
        cmp al, bl
        jz L_4d3c88
        mov dl, byte ptr [edi + 0x1]
        mov al, dl
        cmp dl, byte ptr [ebp + 0x1]
        jnz L_4d3c8c
        add edi, 0x2
        add ebp, 0x2
        cmp al, bl
        jnz L_4d3c67
    L_4d3c88:
        xor eax, eax
        jmp L_4d3c91
    L_4d3c8c:
        sbb eax, eax
        sbb eax, -0x1
    L_4d3c91:
        cmp eax, ebx
        jnz L_4d3ca7
        mov eax, dword ptr [esi + 0x2c]
        or al, 0x10
        mov dword ptr [esi + 0x2c], eax
        mov eax, dword ptr [esp + 0x48]
        mov dword ptr [esi + 0x184], eax
    L_4d3ca7:
        mov ebp, 0x56dd80
        mov edi, ecx
    L_4d3cae:
        mov cl, byte ptr [edi]
        mov dl, byte ptr [ebp]
        mov al, cl
        cmp cl, dl
        jnz L_4d3cd7
        cmp al, bl
        jz L_4d3cd3
        mov dl, byte ptr [edi + 0x1]
        mov cl, byte ptr [ebp + 0x1]
        mov al, dl
        cmp dl, cl
        jnz L_4d3cd7
        add edi, 0x2
        add ebp, 0x2
        cmp al, bl
        jnz L_4d3cae
    L_4d3cd3:
        xor eax, eax
        jmp L_4d3cdc
    L_4d3cd7:
        sbb eax, eax
        sbb eax, -0x1
    L_4d3cdc:
        cmp eax, ebx
        jnz L_4d3d36
        mov eax, dword ptr [esi + 0x28]
        test ah, 0x2
        jnz L_4d3d36
        cmp dword ptr [esi + 0x18], 0x9
        jnz L_4d3d36
        test ah, 0x1
        jnz L_4d3d36
        push ebx
        push ebx
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        jz L_4d3d36
        mov ecx, dword ptr [esp + 0x48]
        mov edx, dword ptr [ecx + 0x14]
        mov ecx, dword ptr [eax + 0x8]
        cmp edx, ecx
        jnz L_4d3d36
        push 0x575c70
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x8
        or ah, 0x1
        mov dword ptr [esi + 0x28], eax
    L_4d3d36:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x24
        ret
    L_4d3d43:
        mov eax, edi
        sub eax, 0x914
        jz L_4d3d36
        dec eax
        jz L_4d3af7
        sub eax, 0x3
        jnz L_4d3af7
        xor ebx, ebx
        push ebx
        push ebx
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x10
        or al, 0x4
        mov dword ptr [esi + 0x2c], eax
        jmp L_4d3af7
    L_4d3d80:
        mov eax, dword ptr [esp + 0x44]
        push eax
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        xor ebx, ebx
        add esp, 0x4
        cmp edi, ebx
        jz L_4d3e35
        mov eax, dword ptr [edi + 0x1c]
        cmp eax, 0x87
        jz L_4d3db8
        cmp eax, 0x88
        jz L_4d3db8
        cmp eax, 0x89
        jz L_4d3db8
        cmp eax, 0x8a
        jnz L_4d3e35
    L_4d3db8:
        push 0x575cac
        call dword ptr [bt_log]
        lea ecx, dword ptr [edi + 0x20]
        push 0x1
        mov eax, dword ptr [ecx]
        mov dword ptr [esp + 0x30], eax
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x34], edx
        mov edx, dword ptr [esi + 0x34c]
        mov ecx, dword ptr [ecx + 0x8]
        add edx, 0x21
        shl edx, 0x4
        add edx, esi
        mov dword ptr [esp + 0x38], ecx
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x34]
        mov dword ptr [edx + 0x4], eax
        mov ecx, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0x8], ecx
        lea edx, dword ptr [esp + 0x30]
        fld dword ptr [esp + 0x38]
        fadd dword ptr ds:[0x55c358]
        push edx
        push ebx
        push ebx
        push 0x6
        fstp dword ptr [esp + 0x48]
        call dword ptr [world_icon_add_4948e0]
        mov ecx, dword ptr [esi + 0x34c]
        add esp, 0x18
        shl ecx, 0x4
        mov dword ptr [ecx + esi*1 + 0x20c], eax
        mov eax, dword ptr [esi + 0x34c]
        inc eax
        mov dword ptr [esi + 0x34c], eax
    L_4d3e35:
        mov edx, dword ptr [edi + 0x10]
        mov eax, dword ptr [esi + 0x180]
        cmp edx, eax
        jnz L_4d3af3
        mov edi, dword ptr [esi + 0x28]
        push 0x330
        or edi, 0x200
        mov dword ptr [esi + 0x28], edi
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        push ebx
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4d3af3
    L_4d3e80:
        cmp edi, 0x93b
        ja L_4d3fb9
        jz L_4d3fac
        lea eax, dword ptr [edi - 0x930]
        cmp eax, 0xa
        ja L_4d3af7
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4d40c0]
        cmp ecx, 0
        je L_4d3ee0
        cmp ecx, 1
        je L_4d3f85
        cmp ecx, 2
        je L_4d3ed1
        cmp ecx, 3
        je L_4d3eb0
        cmp ecx, 4
        je L_4d3af7
        int 3  // Sprungtabelle 0x4d40ac (5 Einträge), ecx vorher geprüft
    L_4d3eb0:
        mov eax, 0x1
        push esi
        push ebp
        mov dword ptr [esi + 0x64], 0x0
        mov dword ptr [esi + 0x1c], eax
        mov dword ptr [esi + 0x18], eax
        call dword ptr [repeat_4d4170_while_1_4d4130]
        add esp, 0x8
        jmp L_4d3af7
    L_4d3ed1:
        push esi
        push ebp
        call dword ptr [unit_clear_flag200_send_263_4d4fc0]
        add esp, 0x8
        jmp L_4d3af7
    L_4d3ee0:
        test byte ptr [esi + 0x2c], 0x2
        jnz L_4d3af7
        cmp dword ptr [esp + 0x44], 0xc4
        jnz L_4d3af7
        mov eax, dword ptr [esp + 0x48]
        lea edx, dword ptr [esi + 0x58]
        push edx
        push eax
        call dword ptr [vec3_distance_53c990]
        fcomp dword ptr ds:[0x55c3bc]
        add esp, 0x8
        fnstsw ax
        test ah, 0x1
        jz L_4d3f56
        test byte ptr [esi + 0x2c], 0x1
        jz L_4d3af7
        mov ecx, dword ptr [esi + 0x1a0]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
        push 0x1
        push 0x4
        push 0x32f
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi + 0x2c], eax
        jmp L_4d3af7
    L_4d3f56:
        push 0x33f
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4d3af7
    L_4d3f85:
        mov edx, dword ptr [esi + 0x350]
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        push 0x1
        push 0x0
        push esi
        call dword ptr [c3m1_create_flares_4d5290]
        push 0xb
        push esi
        push ebp
        call dword ptr [phase_enter_set_timer_4d4b00]
        add esp, 0x1c
        jmp L_4d3af7
    L_4d3fac:
        mov eax, dword ptr [esi + 0x2c]
        or al, 0x1
        mov dword ptr [esi + 0x2c], eax
        jmp L_4d3af7
    L_4d3fb9:
        mov eax, edi
        sub eax, 0x93d
        jz L_4d406d
        sub eax, 0x3
        jz L_4d403e
        sub eax, 0x2d3
        jnz L_4d3af7
        mov ebx, dword ptr [esp + 0x44]
        mov eax, dword ptr [esi + 0xc]
        cmp ebx, eax
        jnz L_4d3ff3
        mov eax, dword ptr [esi + 0x2c]
        or al, 0x1
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [owner_flag28_set_send_733_4ae210]
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
    L_4d3ff3:
        cmp ebx, dword ptr [esi + 0x14]
        jnz L_4d3af7
        mov eax, dword ptr [esi + 0x184]
        xor ebx, ebx
        push ebx
        push ebx
        mov ecx, dword ptr [eax + 0xcc]
        push 0x27b
        push ecx
        call dword ptr [input_dispatch]
        push ebx
        call dword ptr [global_5b4634_exchange]
        add esp, 0x14
        push esi
        push 0x4d4c90
        push 0x12b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4d3af7
    L_4d403e:
        xor ebx, ebx
        push ebx
        push ebx
        push 0x936
        call dword ptr [global_5b7ec8_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x575c58
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        jmp L_4d3af7
    L_4d406d:
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [esp + 0x44]
        or al, 0x20
        mov dword ptr [esi + 0x180], edx
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4d3af7
    }
}
RE_HOOK(0x4d3790, entry_16_message_4d3790, "83 ec 24 53 55 8b 6c 24 30");

// Nachrichtenfunktion des Tabelleneintrags 0x17 (eingetragen in text_4d.cpp, table_entry_set_17_4d55a0), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, sample_free_by_mask_4f4590, sound_stream_close_all_4f5230,
// heap_free_field4_500900; Texte "c3m2_destroy!", "c3m2_start!"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus
// dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4d5600
__declspec(naked) int __cdecl entry_17_message_4d5600(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        mov ecx, dword ptr [esp + 0x4]
        sub esp, 0x54
        mov eax, dword ptr [ecx + 0x2c]
        push ebx
        mov ebx, dword ptr [esp + 0x6c]
        push ebp
        push esi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x6c]
        push edi
        cmp eax, 0x918
        ja L_4d67c2
        cmp eax, 0x918
        jz L_4d56ef
        cmp eax, 0x8
        ja L_4d60a6
        jz L_4d5c81
        dec eax
        jz L_4d571e
        dec eax
        jz L_4d5665
        sub eax, 0x4
        jnz L_4d56ef
        mov eax, dword ptr [esi + 0x4]
        mov dword ptr [esi + 0x24], 0x0
        or al, 0x1
        mov dword ptr [esi + 0x4], eax
        jmp L_4d56ef
    L_4d5665:
        push 0x576164
        call dword ptr [bt_log]
        push 0x100000
        call dword ptr [sample_free_by_mask_4f4590]
        call dword ptr [sound_stream_close_all_4f5230]
        lea ecx, dword ptr [esi + 0x164]
        push ecx
        call dword ptr [heap_free_field4_500900]
        mov eax, dword ptr [esi + 0x16c]
        xor ebp, ebp
        add esp, 0xc
        cmp eax, ebp
        jz L_4d56a6
        push ebp
        push ebp
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4d56a6:
        lea edi, dword ptr [esi + 0x8]
        mov ebx, 0x3
    L_4d56ae:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4d56bf
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4d56bf:
        add edi, 0x4
        dec ebx
        jnz L_4d56ae
        mov eax, dword ptr [esi + 0x24]
        cmp eax, ebp
        jz L_4d56d8
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x24], ebp
    L_4d56d8:
        mov eax, dword ptr [esi + 0x20]
        cmp eax, ebp
        jz L_4d56eb
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x20], ebp
    L_4d56eb:
        mov ebx, dword ptr [esp + 0x78]
    L_4d56ef:
        mov edx, dword ptr [esp + 0x70]
        mov eax, dword ptr [esp + 0x74]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x74]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], ebx
        mov ecx, dword ptr [esp + 0x78]
        push ecx
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d571e:
        push 0x576154
        call dword ptr [bt_log]
        mov ecx, 0xcb
        xor eax, eax
        mov edi, esi
        rep stosd
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x100000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        mov edx, dword ptr [esp + 0x74]
        xor ebp, ebp
        push 0x1
        push ebp
        push 0x1
        push edx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0x20], eax
        xor eax, eax
        mov dword ptr [esi + 0x24], ebp
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0x18], eax
        lea edi, dword ptr [esi + 0xc4]
        mov ecx, 0xa
        mov dword ptr [esi + 0x1c], eax
        rep stosd
        or edi, 0xffffffff
        push 0x576130
        mov ecx, edi
        mov dword ptr [esi + 0x70], ecx
        mov dword ptr [esi + 0x74], ecx
        mov dword ptr [esi + 0x78], ecx
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x576110
        mov dword ptr [esi + 0x8], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5760f0
        mov dword ptr [esi + 0xc], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x28
        mov dword ptr [esi + 0x10], eax
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x2c], ebp
        push 0x3f800000
        mov dword ptr [esi + 0x30], ebp
        push edx
        mov dword ptr [esi + 0x34], ebp
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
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
        call dword ptr [sub_402450]
        mov edx, dword ptr [eax + 0x74]
        lea eax, dword ptr [esp + 0x10]
        push 0x1
        push eax
        mov ebx, dword ptr [edx + 0x8]
        push 0x5760d4
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        mov dword ptr [esp + 0x40], 0x3f000000
        mov dword ptr [esp + 0x44], ebp
        mov dword ptr [esp + 0x24], 0x3f000000
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esp + 0x28], 0x3f000000
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esp + 0x2c], ecx
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x30], edx
        push 0x3f800000
        lea ecx, dword ptr [esp + 0x28]
        push eax
        lea edx, dword ptr [esp + 0x3c]
        push ecx
        mov ecx, dword ptr [esp + 0x2c]
        lea eax, dword ptr [esp + 0x4c]
        push edx
        push eax
        push 0x666
        push ecx
        mov dword ptr [esp + 0x50], 0x3f800000
        mov dword ptr [esp + 0x54], 0x3f000000
        call dword ptr [list_869d20_add_entry_539020]
        mov dword ptr [esi + 0xc0], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5760d0
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x34
        cmp eax, ebp
        jz L_4d58ef
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [height_raise_z_4fc030]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0xec]
        add esp, 0x4
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
    L_4d58ef:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5760cc
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d5945
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x30]
        push eax
        mov dword ptr [esp + 0x3c], edx
        call dword ptr [height_raise_z_4fc030]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0xf8]
        add esp, 0x4
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
    L_4d5945:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5760c8
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d599a
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [height_raise_z_4fc030]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0x104]
        add esp, 0x4
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
    L_4d599a:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5760c4
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d59f0
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x30]
        push eax
        mov dword ptr [esp + 0x3c], edx
        call dword ptr [height_raise_z_4fc030]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0x110]
        add esp, 0x4
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
    L_4d59f0:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5760c0
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d5a45
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [height_raise_z_4fc030]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0x11c]
        add esp, 0x4
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
    L_4d5a45:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5760bc
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d5a9b
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x30]
        push eax
        mov dword ptr [esp + 0x3c], edx
        call dword ptr [height_raise_z_4fc030]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0x128]
        add esp, 0x4
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
    L_4d5a9b:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5760b8
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d5af0
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [height_raise_z_4fc030]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0x134]
        add esp, 0x4
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
    L_4d5af0:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5760b4
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d5b46
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x30]
        push eax
        mov dword ptr [esp + 0x3c], edx
        call dword ptr [height_raise_z_4fc030]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0x140]
        add esp, 0x4
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
    L_4d5b46:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5760b0
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d5b9b
        add eax, 0x10
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x38], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x3c], eax
        call dword ptr [height_raise_z_4fc030]
        mov eax, dword ptr [esp + 0x34]
        mov ecx, dword ptr [esp + 0x38]
        lea edx, dword ptr [esi + 0x14c]
        add esp, 0x4
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [edx + 0x4], ecx
        mov dword ptr [edx + 0x8], eax
    L_4d5b9b:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5760a8
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d5bf1
        add eax, 0x10
        mov edx, dword ptr [eax]
        mov dword ptr [esp + 0x30], edx
        mov ecx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x34], ecx
        mov edx, dword ptr [eax + 0x8]
        lea eax, dword ptr [esp + 0x30]
        push eax
        mov dword ptr [esp + 0x3c], edx
        call dword ptr [height_raise_z_4fc030]
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [esp + 0x38]
        lea ecx, dword ptr [esi + 0x158]
        add esp, 0x4
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x38]
        mov dword ptr [ecx + 0x4], eax
        mov dword ptr [ecx + 0x8], edx
    L_4d5bf1:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        mov dword ptr [esi + 0x38], eax
        jz L_4d5c17
        push ebp
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4d5c17:
        mov ecx, dword ptr [esp + 0x68]
        push ecx
        push esi
        call dword ptr [c3m2_enter_state0_4d6d10]
        lea edx, dword ptr [esi + 0x164]
        push edx
        call dword ptr [alloc_block_field4_500800]
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [collect_computer_units_4d6c20]
        push esi
        call dword ptr [notify_three_off_4d6ba0]
        add esp, 0x14
        mov dword ptr [esi + 0x8c], 0xbf800000
        mov dword ptr [esi + 0x84], edi
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esi + 0x318]
        jmp L_4d56eb
    L_4d5c81:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x28]
        fstp dword ptr [esi + 0x28]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x170]
        fstp dword ptr [esi + 0x170]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x314]
        mov eax, dword ptr [esi + 0x17c]
        xor ebp, ebp
        cmp eax, ebp
        fst dword ptr [esi + 0x314]
        jz L_4d5f3b
        fcomp dword ptr [esi + 0x318]
        fnstsw ax
        test ah, 0x41
        jnz L_4d5f3d
        mov dword ptr [esi + 0x314], ebp
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        mov eax, dword ptr [esi + 0x178]
        fild dword ptr [esp + 0x10]
        sub eax, ebp
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esi + 0x318]
        jz L_4d5e73
        dec eax
        jz L_4d5dc4
        dec eax
        jnz L_4d5f24
        cmp dword ptr [esi + 0x78], -0x1
        jz L_4d5f24
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_4d5d31
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_4d5d31:
        cmp eax, 0x3
        ja L_4d5d78
        cmp eax, 0
        je L_4d5d3d
        cmp eax, 1
        je L_4d5d4a
        cmp eax, 2
        je L_4d5d51
        cmp eax, 3
        je L_4d5d65
        int 3  // Sprungtabelle 0x4d6ac8 (4 Einträge), eax vorher geprüft
    L_4d5d3d:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x5760a0
        push eax
        jmp L_4d5d84
    L_4d5d4a:
        push 0x576098
        jmp L_4d5d7d
    L_4d5d51:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x576090
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
    L_4d5d65:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x576088
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
    L_4d5d78:
        push 0x5760a0
    L_4d5d7d:
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
    L_4d5d84:
        call dword ptr [foreach_result_488110]
        mov edx, dword ptr [esi + 0x310]
        add esp, 0x8
        mov ecx, dword ptr [esi + edx*4 + 0x17c]
        cmp ecx, 0x16
        jz L_4d5db5
        cmp ecx, 0xd
        jz L_4d5db5
        cmp ecx, 0x1b
        jz L_4d5db5
        push eax
        push ecx
        lea eax, dword ptr [esi + 0x140]
        jmp L_4d5f1a
    L_4d5db5:
        push eax
        lea ecx, dword ptr [esi + 0x140]
        push 0x11
        push ecx
        jmp L_4d5f1b
    L_4d5dc4:
        cmp dword ptr [esi + 0x74], -0x1
        jz L_4d5f24
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_4d5ddf
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_4d5ddf:
        cmp eax, 0x3
        ja L_4d5e28
        cmp eax, 0
        je L_4d5deb
        cmp eax, 1
        je L_4d5df9
        cmp eax, 2
        je L_4d5e00
        cmp eax, 3
        je L_4d5e14
        int 3  // Sprungtabelle 0x4d6ad8 (4 Einträge), eax vorher geprüft
    L_4d5deb:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x576080
        push edx
        jmp L_4d5e33
    L_4d5df9:
        push 0x576078
        jmp L_4d5e2d
    L_4d5e00:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x576070
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
    L_4d5e14:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x576068
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
    L_4d5e28:
        push 0x576080
    L_4d5e2d:
        mov eax, dword ptr ds:[0x5d20fc]
        push eax
    L_4d5e33:
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr [esi + 0x310]
        add esp, 0x8
        mov ecx, dword ptr [esi + ecx*4 + 0x17c]
        cmp ecx, 0x16
        jz L_4d5e65
        cmp ecx, 0xd
        jz L_4d5e65
        cmp ecx, 0x1b
        jz L_4d5e65
        push eax
        lea edx, dword ptr [esi + 0x11c]
        push ecx
        push edx
        jmp L_4d5f1b
    L_4d5e65:
        push eax
        push 0x11
        lea eax, dword ptr [esi + 0x11c]
        jmp L_4d5f1a
    L_4d5e73:
        cmp dword ptr [esi + 0x70], -0x1
        jz L_4d5f24
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000003
        jns L_4d5e8e
        dec eax
        or eax, 0xfffffffc
        inc eax
    L_4d5e8e:
        cmp eax, 0x3
        ja L_4d5ed6
        cmp eax, 0
        je L_4d5e9a
        cmp eax, 1
        je L_4d5ea8
        cmp eax, 2
        je L_4d5eaf
        cmp eax, 3
        je L_4d5ec2
        int 3  // Sprungtabelle 0x4d6ae8 (4 Einträge), eax vorher geprüft
    L_4d5e9a:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x576060
        push ecx
        jmp L_4d5ee2
    L_4d5ea8:
        push 0x576058
        jmp L_4d5edb
    L_4d5eaf:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x576050
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
    L_4d5ec2:
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x576048
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
    L_4d5ed6:
        push 0x576060
    L_4d5edb:
        mov edx, dword ptr ds:[0x5d20fc]
        push edx
    L_4d5ee2:
        call dword ptr [foreach_result_488110]
        mov ecx, dword ptr [esi + 0x310]
        add esp, 0x8
        mov ecx, dword ptr [esi + ecx*4 + 0x17c]
        cmp ecx, 0x16
        jz L_4d5f11
        cmp ecx, 0xd
        jz L_4d5f11
        cmp ecx, 0x1b
        jz L_4d5f11
        push eax
        lea edx, dword ptr [esi + 0xf8]
        push ecx
        push edx
        jmp L_4d5f1b
    L_4d5f11:
        push eax
        push 0x11
        lea eax, dword ptr [esi + 0xf8]
    L_4d5f1a:
        push eax
    L_4d5f1b:
        push esi
        call dword ptr [c3m2_generate_bug_4d7610]
        add esp, 0x10
    L_4d5f24:
        mov eax, dword ptr [esi + 0x310]
        dec eax
        mov dword ptr [esi + 0x310], eax
        jnz L_4d5f3d
        mov dword ptr [esi + 0x17c], ebp
        jmp L_4d5f3d
    L_4d5f3b:
        fstp st
    L_4d5f3d:
        fld dword ptr [esi + 0x170]
        fcomp dword ptr [esi + 0x174]
        fnstsw ax
        test ah, 0x41
        jnz L_4d5fbb
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x24], ecx
        mov ecx, 0x2
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov ecx, dword ptr [esp + 0x6c]
        mov dword ptr [esp + 0x2c], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x30], eax
        lea eax, dword ptr [esp + 0x28]
        push eax
        push ebp
        push ecx
        push 0xef
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x16c], eax
        mov dword ptr [esi + 0x170], ebp
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c4e4]
        fadd dword ptr ds:[0x55c344]
        fstp dword ptr [esi + 0x174]
    L_4d5fbb:
        mov eax, dword ptr [esi]
        sub eax, 0x3
        jz L_4d603c
        dec eax
        jz L_4d600c
        dec eax
        jnz L_4d6093
        fld dword ptr [esi + 0x28]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4d6093
        mov dword ptr [esi], 0x2
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5760a8
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4d6093
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        jmp L_4d606d
    L_4d600c:
        fld dword ptr [esi + 0x28]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4d6093
        mov dword ptr [esi], 0x2
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5760a8
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d6093
        jmp L_4d606a
    L_4d603c:
        fld dword ptr [esi + 0x28]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4d6093
        mov dword ptr [esi], 0x2
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5760a8
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4d6093
    L_4d606a:
        add eax, 0x10
    L_4d606d:
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x30], ecx
        lea ecx, dword ptr [esp + 0x30]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x38], edx
        push 0x152
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x40], eax
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
    L_4d6093:
        mov edx, dword ptr [esp + 0x68]
        push edx
        push esi
        call dword ptr [fn_4d6d70]
        add esp, 0x8
        jmp L_4d56ef
    L_4d60a6:
        sub eax, 0x913
        jz L_4d60cf
        dec eax
        jz L_4d6a31
        sub eax, 0x2
        jnz L_4d56ef
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4d56ef
    L_4d60cf:
        xor ebp, ebp
        cmp ebx, ebp
        jz L_4d56ef
        test dword ptr [ebx + 0x18], 0x10000
        jz L_4d67b5
        mov edi, dword ptr [esp + 0x74]
        push 0x576040
        lea ebx, dword ptr [edi + 0x44]
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d61db
        mov eax, dword ptr [esi + 0x4]
        test al, 0x4
        jnz L_4d67b5
        or al, 0x4
        push esi
        mov dword ptr [esi + 0x4], eax
        call dword ptr [notify_three_on_4d6b00]
        add edi, 0x10
        push edi
        push 0x14a
        call dword ptr [sound_play_plain_volume_4f4c10]
        push edi
        push 0x149
        call dword ptr [sound_play_plain_volume_4f4c10]
        push 0x575e38
        call dword ptr [spawn_4f_scatter_1c13_4d7080]
        push 0x575e44
        call dword ptr [spawn_4f_scatter_1c13_4d7080]
        add esp, 0x1c
        lea eax, dword ptr [esp + 0x68]
        mov dword ptr [esi], 0x3
        mov dword ptr [esi + 0xc8], 0x1
        push eax
        push edi
        push 0x56dde0
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov ecx, dword ptr [esp + 0x78]
        add ecx, 0xc
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x80], edx
        lea edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x88], eax
        push 0x148
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x90], ecx
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        lea eax, dword ptr [esp + 0x88]
        push ebp
        push eax
        push esi
        fstp dword ptr [esp + 0x9c]
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
        mov dword ptr [esi + 0x28], ebp
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d61db:
        push 0x576038
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d62c9
        mov eax, dword ptr [esi + 0x4]
        test al, 0x8
        jnz L_4d67b5
        or al, 0x8
        push esi
        mov dword ptr [esi + 0x4], eax
        call dword ptr [notify_three_on_4d6b00]
        add edi, 0x10
        push edi
        push 0x14b
        call dword ptr [sound_play_plain_volume_4f4c10]
        push edi
        push 0x149
        call dword ptr [sound_play_plain_volume_4f4c10]
        push 0x575e50
        call dword ptr [spawn_4f_scatter_1c13_4d7080]
        push 0x575e5c
        call dword ptr [spawn_4f_scatter_1c13_4d7080]
        add esp, 0x1c
        lea ecx, dword ptr [esp + 0x68]
        mov dword ptr [esi], 0x4
        mov dword ptr [esi + 0xd4], 0x1
        push ecx
        push edi
        push 0x56dde0
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov edx, dword ptr [esp + 0x78]
        add edx, 0xc
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x80], eax
        lea eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x88], ecx
        push 0x148
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x90], edx
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        lea ecx, dword ptr [esp + 0x88]
        push ebp
        push ecx
        push esi
        fstp dword ptr [esp + 0x9c]
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
        mov dword ptr [esi + 0x28], ebp
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d62c9:
        push 0x576030
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d63c1
        mov eax, dword ptr [esi + 0x4]
        test al, 0x10
        jnz L_4d67b5
        or al, 0x10
        push esi
        mov dword ptr [esi + 0x4], eax
        call dword ptr [notify_three_on_4d6b00]
        add edi, 0x10
        push edi
        push 0x14c
        call dword ptr [sound_play_plain_volume_4f4c10]
        push edi
        push 0x149
        call dword ptr [sound_play_plain_volume_4f4c10]
        push 0x575e68
        call dword ptr [spawn_4f_scatter_1c13_4d7080]
        push 0x575e74
        call dword ptr [spawn_4f_scatter_1c13_4d7080]
        mov eax, dword ptr [esi + 0xe0]
        add esp, 0x1c
        cmp eax, ebp
        mov dword ptr [esi], 0x5
        jnz L_4d63b1
        lea edx, dword ptr [esp + 0x68]
        mov dword ptr [esi + 0xe0], 0x1
        push edx
        push edi
        push 0x56dde0
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x78]
        add eax, 0xc
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x80], ecx
        lea ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x88], edx
        push 0x148
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x90], eax
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        lea edx, dword ptr [esp + 0x88]
        push ebp
        push edx
        push esi
        fstp dword ptr [esp + 0x9c]
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
    L_4d63b1:
        mov dword ptr [esi + 0x28], ebp
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d63c1:
        push 0x5760d0
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d6470
        cmp dword ptr [esi + 0xc4], ebp
        jnz L_4d67b5
        lea eax, dword ptr [esp + 0x68]
        add edi, 0x10
        push eax
        push edi
        push 0x56dde0
        mov dword ptr [esi + 0xc4], 0x1
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov ecx, dword ptr [esp + 0x78]
        add ecx, 0xc
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x80], edx
        lea edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x88], eax
        push 0x148
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x90], ecx
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        lea eax, dword ptr [esp + 0x88]
        push 0x1
        push eax
        push esi
        fstp dword ptr [esp + 0x9c]
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d6470:
        push 0x5760c8
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d651f
        cmp dword ptr [esi + 0xcc], ebp
        jnz L_4d67b5
        lea ecx, dword ptr [esp + 0x68]
        add edi, 0x10
        push ecx
        push edi
        push 0x56dde0
        mov dword ptr [esi + 0xcc], 0x1
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov edx, dword ptr [esp + 0x78]
        add edx, 0xc
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x80], eax
        lea eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x88], ecx
        push 0x148
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x90], edx
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        lea ecx, dword ptr [esp + 0x88]
        push 0x2
        push ecx
        push esi
        fstp dword ptr [esp + 0x9c]
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d651f:
        push 0x5760c4
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d65b5
        cmp dword ptr [esi + 0xd0], ebp
        jnz L_4d67b5
        lea edx, dword ptr [esp + 0x68]
        add edi, 0x10
        push edx
        push edi
        push 0x56dde0
        mov dword ptr [esi + 0xd0], 0x1
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x78]
        add eax, 0xc
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x80], ecx
        lea ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x88], edx
        push 0x148
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x90], eax
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        push 0x2
        fstp dword ptr [esp + 0x94]
        jmp L_4d67a4
    L_4d65b5:
        push 0x5760bc
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d6664
        cmp dword ptr [esi + 0xd8], ebp
        jnz L_4d67b5
        lea eax, dword ptr [esp + 0x68]
        add edi, 0x10
        push eax
        push edi
        push 0x56dde0
        mov dword ptr [esi + 0xd8], 0x1
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov ecx, dword ptr [esp + 0x78]
        add ecx, 0xc
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x80], edx
        lea edx, dword ptr [esp + 0x80]
        mov eax, dword ptr [ecx + 0x4]
        push edx
        mov dword ptr [esp + 0x88], eax
        push 0x148
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x90], ecx
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        lea eax, dword ptr [esp + 0x88]
        push 0x4
        push eax
        push esi
        fstp dword ptr [esp + 0x9c]
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d6664:
        push 0x5760b8
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d6713
        cmp dword ptr [esi + 0xdc], ebp
        jnz L_4d67b5
        lea ecx, dword ptr [esp + 0x68]
        add edi, 0x10
        push ecx
        push edi
        push 0x56dde0
        mov dword ptr [esi + 0xdc], 0x1
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov edx, dword ptr [esp + 0x78]
        add edx, 0xc
        mov eax, dword ptr [edx]
        mov dword ptr [esp + 0x80], eax
        lea eax, dword ptr [esp + 0x80]
        mov ecx, dword ptr [edx + 0x4]
        push eax
        mov dword ptr [esp + 0x88], ecx
        push 0x148
        mov edx, dword ptr [edx + 0x8]
        mov dword ptr [esp + 0x90], edx
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        lea ecx, dword ptr [esp + 0x88]
        push 0x4
        push ecx
        push esi
        fstp dword ptr [esp + 0x9c]
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d6713:
        push 0x5760b0
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d67b5
        cmp dword ptr [esi + 0xe4], ebp
        jnz L_4d67b5
        lea edx, dword ptr [esp + 0x68]
        add edi, 0x10
        push edx
        push edi
        push 0x56dde0
        mov dword ptr [esi + 0xe4], 0x1
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [obj_nearest_by_name1c_54aa40]
        mov eax, dword ptr [esp + 0x78]
        add eax, 0xc
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x80], ecx
        lea ecx, dword ptr [esp + 0x80]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        mov dword ptr [esp + 0x88], edx
        push 0x148
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x90], eax
        call dword ptr [sound_play_plain_volume_4f4c10]
        fld dword ptr [esp + 0x90]
        fadd qword ptr ds:[0x55c8b8]
        push 0x1
        fstp dword ptr [esp + 0x94]
    L_4d67a4:
        lea edx, dword ptr [esp + 0x8c]
        push edx
        push esi
        call dword ptr [marker_spawn_color_4d73c0]
        add esp, 0x24
    L_4d67b5:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4d67c2:
        cmp eax, 0x92c
        ja L_4d6a0a
        jz L_4d69ae
        sub eax, 0x91b
        jz L_4d696c
        dec eax
        jz L_4d680a
        sub eax, 0xc
        jnz L_4d56ef
        mov eax, dword ptr [esi + 0xc]
        xor ebp, ebp
        push ebp
        push ebp
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x18], eax
        mov eax, dword ptr [esi + 0x4]
        add esp, 0xc
        or al, 0x40
        mov dword ptr [esi + 0x4], eax
        jmp L_4d56ef
    L_4d680a:
        mov eax, dword ptr [esp + 0x74]
        mov ecx, dword ptr [esi + 0x70]
        or edi, 0xffffffff
        cmp eax, ecx
        jnz L_4d681b
        mov dword ptr [esi + 0x70], edi
    L_4d681b:
        cmp eax, dword ptr [esi + 0x74]
        jnz L_4d6823
        mov dword ptr [esi + 0x74], edi
    L_4d6823:
        cmp eax, dword ptr [esi + 0x78]
        jnz L_4d682b
        mov dword ptr [esi + 0x78], edi
    L_4d682b:
        mov ecx, dword ptr [esp + 0x74]
        xor ebp, ebp
        push 0x437a0000
        push ebp
        push 0x576040
        push ecx
        call dword ptr [target_in_range_4f16d0]
        add esp, 0x10
        mov edi, 0x1
        test eax, eax
        jz L_4d6895
        mov eax, dword ptr [esi + 0x310]
        mov dword ptr [esi + 0x178], ebp
        cmp eax, 0x63
        jnc L_4d6895
        mov dword ptr [esi + 0x17c], edi
        mov dword ptr [esi + eax*4 + 0x180], ebx
        mov ecx, dword ptr [esi + 0x310]
        mov dword ptr [esi + 0x314], ebp
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x310], ecx
        mov dword ptr [esi + eax*4 + 0x180], ebx
        mov eax, dword ptr [esi + 0x310]
        inc eax
        mov dword ptr [esi + 0x310], eax
    L_4d6895:
        mov edx, dword ptr [esp + 0x74]
        push 0x43960000
        push ebp
        push 0x576080
        push edx
        call dword ptr [target_in_range_4f16d0]
        add esp, 0x10
        test eax, eax
        jz L_4d68f8
        mov eax, dword ptr [esi + 0x310]
        mov dword ptr [esi + 0x178], edi
        cmp eax, 0x63
        jnc L_4d68f8
        mov dword ptr [esi + 0x17c], edi
        mov dword ptr [esi + eax*4 + 0x180], ebx
        mov ecx, dword ptr [esi + 0x310]
        mov dword ptr [esi + 0x314], ebp
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x310], ecx
        mov dword ptr [esi + eax*4 + 0x180], ebx
        mov eax, dword ptr [esi + 0x310]
        inc eax
        mov dword ptr [esi + 0x310], eax
    L_4d68f8:
        mov eax, dword ptr [esp + 0x74]
        push 0x43af0000
        push ebp
        push 0x576030
        push eax
        call dword ptr [target_in_range_4f16d0]
        add esp, 0x10
        test eax, eax
        jz L_4d56ef
        mov eax, dword ptr [esi + 0x310]
        mov dword ptr [esi + 0x178], 0x2
        cmp eax, 0x63
        jnc L_4d56ef
        mov dword ptr [esi + 0x17c], edi
        mov dword ptr [esi + eax*4 + 0x180], ebx
        mov ecx, dword ptr [esi + 0x310]
        mov dword ptr [esi + 0x314], ebp
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x310], ecx
        mov dword ptr [esi + eax*4 + 0x180], ebx
        mov eax, dword ptr [esi + 0x310]
        inc eax
        mov dword ptr [esi + 0x310], eax
        jmp L_4d56ef
    L_4d696c:
        mov ecx, dword ptr [esp + 0x74]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov ecx, dword ptr [eax + 0x1c]
        add esp, 0x4
        cmp ecx, 0x21
        jnz L_4d56ef
        mov edx, dword ptr [esi + 0x31c]
        push edx
        call dword ptr [send_11a_49ad60]
        mov eax, dword ptr [eax + 0xcc]
        xor ebp, ebp
        push ebp
        push ebp
        push 0x343
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_4d56ef
    L_4d69ae:
        mov esi, dword ptr [esi + 0x14]
        xor ebp, ebp
        cmp esi, ebp
        jz L_4d56ef
        mov edx, dword ptr [esp + 0x74]
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x3c]
        rep stosd
        mov ecx, dword ptr [esp + 0x74]
        lea eax, dword ptr [esp + 0x3c]
        push edx
        push eax
        mov eax, dword ptr [esp + 0x70]
        push ebp
        push eax
        push 0xf4
        mov dword ptr [esp + 0x50], ecx
        mov dword ptr [esp + 0x54], esi
        mov dword ptr [esp + 0x5c], ebp
        mov dword ptr [esp + 0x58], ebp
        mov dword ptr [esp + 0x60], 0x11
        mov dword ptr [esp + 0x6c], ebx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4d56ef
    L_4d6a0a:
        cmp eax, 0x93a
        jz L_4d6aba
        cmp eax, 0xc13
        jz L_4d6a3e
        cmp eax, 0x1c14
        jnz L_4d56ef
        mov dword ptr [esi + 0x16c], 0x0
    L_4d6a31:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x54
        ret
    L_4d6a3e:
        cmp ebx, dword ptr [esi + 0x8]
        jnz L_4d6a62
        xor ebp, ebp
        push ebp
        push ebp
        push 0x93a
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [sound_stream_close_all_4f5230]
        mov dword ptr [esi + 0x14], ebp
        jmp L_4d56ef
    L_4d6a62:
        mov eax, dword ptr [esi + 0xc]
        cmp ebx, eax
        jnz L_4d6aa3
        mov ecx, dword ptr [esi + 0x4]
        push 0x576024
        or ch, 0x2
        push eax
        mov dword ptr [esi + 0x4], ecx
        call dword ptr [table_entry_by_name_51bb70]
        add esp, 0x8
        test eax, eax
        jz L_4d56ef
        add eax, 0x44
        add esi, 0x2c
        mov ecx, dword ptr [eax]
        mov dword ptr [esi], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esi + 0x4], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x8], eax
        jmp L_4d56ef
    L_4d6aa3:
        cmp ebx, dword ptr [esi + 0x10]
        jnz L_4d56ef
        mov eax, dword ptr [esi + 0x4]
        or ah, 0x8
        mov dword ptr [esi + 0x4], eax
        jmp L_4d56ef
    L_4d6aba:
        mov eax, dword ptr [esi + 0x4]
        or al, 0x2
        mov dword ptr [esi + 0x4], eax
        jmp L_4d56ef
    }
}
RE_HOOK(0x4d5600, entry_17_message_4d5600, "8b 4c 24 04 83 ec 54");

// Nachrichtenfunktion des Tabelleneintrags 0x18 (eingetragen in text_4d.cpp, table_entry_set_18_4d77f0), nur als
// Direktwert erreichbar. Ruft u. a. frame_seconds_get, bt_log, c3m3_update_4d8e00, global_5b7e84_get; Texte
// "C3M3:_Dialog_timer_cleared", "C3M3:_Destroy"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode
// (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4d7850
__declspec(naked) int __cdecl entry_18_message_4d7850(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x44
        push ebx
        mov ebx, dword ptr [esp + 0x4c]
        push ebp
        mov ebp, dword ptr [esp + 0x5c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x68]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x60]
        cmp eax, 0x928
        ja L_4d855e
        cmp eax, 0x928
        jz L_4d84f8
        cmp eax, 0x918
        ja L_4d82d0
        jz L_4d82bd
        cmp eax, 0x10
        ja L_4d805a
        jz L_4d802b
        dec eax
        jz L_4d7be3
        dec eax
        jz L_4d7a1e
        sub eax, 0x6
        jnz L_4d8d75
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x9c]
        xor ebx, ebx
        fstp dword ptr [esi + 0x9c]
        test byte ptr [esi], 0x2
        jz L_4d7909
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xe0]
        fst dword ptr [esi + 0xe0]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4d7909
        push 0x577200
        call dword ptr [bt_log]
        mov dword ptr [esi + 0xe0], ebx
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi], eax
    L_4d7909:
        mov edi, dword ptr [esp + 0x58]
        push esi
        push edi
        call dword ptr [c3m3_update_4d8e00]
        add esp, 0x8
        call dword ptr [global_5b7e84_get]
        cmp eax, 0x1
        jnz L_4d79e2
        mov eax, dword ptr [esi]
        test ah, 0x20
        jz L_4d7961
        cmp dword ptr [esi + 0x11c], ebx
        jz L_4d7961
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xac]
        fst dword ptr [esi + 0xac]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4d7961
        push esi
        mov dword ptr [esi + 0xac], ebx
        call dword ptr [c3m3_enable_technician_4daa50]
        add esp, 0x4
    L_4d7961:
        test byte ptr [esi + 0x10], 0x4
        jz L_4d799c
        cmp dword ptr [esi + 0x144], ebx
        jz L_4d799c
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xb0]
        fst dword ptr [esi + 0xb0]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4d799c
        push esi
        mov dword ptr [esi + 0xb0], ebx
        call dword ptr [c3m3_send_student_to_truck_4dad00]
        add esp, 0x4
    L_4d799c:
        mov eax, dword ptr [esi]
        test al, 0x1
        jnz L_4d79e2
        test ah, 0x40
        jnz L_4d79c3
        test eax, 0x1000000
        jz L_4d79c3
        test byte ptr [esi + 0x4], 0x1
        jz L_4d79c3
        push 0x4000
        push esi
        push edi
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
    L_4d79c3:
        mov eax, dword ptr [esi]
        test ah, 0x80
        jnz L_4d79e2
        cmp dword ptr [esi + 0x118], 0x5
        jnz L_4d79e2
        push 0x8000
        push esi
        push edi
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
    L_4d79e2:
        test byte ptr [esi + 0x8], 0x40
        jnz L_4d79f1
        push esi
        call dword ptr [light_pulse_update_4da940]
        add esp, 0x4
    L_4d79f1:
        mov eax, dword ptr [esi + 0x17c]
        cmp eax, ebx
        jz L_4d7a06
        push 0x2
        push eax
        call dword ptr [pow_slots_call_458ff0_458830]
        add esp, 0x8
    L_4d7a06:
        test byte ptr [esi + 0x10], 0x1
        jz L_4d8d75
        push esi
        call dword ptr [fade_field_208_4dc700]
        add esp, 0x4
        jmp L_4d8d75
    L_4d7a1e:
        push 0x5771f0
        call dword ptr [bt_log]
        add esp, 0x4
        lea edi, dword ptr [esi + 0xe4]
        mov ebx, 0x3
    L_4d7a36:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4d7a46
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4d7a46:
        add edi, 0x4
        dec ebx
        jnz L_4d7a36
        push 0x200000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea edi, dword ptr [esi + 0x1c]
        mov ebp, 0xb
        xor ebx, ebx
    L_4d7a68:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4d7a79
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4d7a79:
        add edi, 0x4
        dec ebp
        jnz L_4d7a68
        lea edi, dword ptr [esi + 0xcc]
        mov ebp, 0x3
    L_4d7a8a:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4d7a9a
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4d7a9a:
        add edi, 0x4
        dec ebp
        jnz L_4d7a8a
        lea edi, dword ptr [esi + 0xd8]
        mov ebp, 0x2
    L_4d7aab:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4d7abb
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4d7abb:
        add edi, 0x4
        dec ebp
        jnz L_4d7aab
        mov eax, dword ptr [esi + 0x164]
        cmp eax, ebx
        jz L_4d7ada
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x164], ebx
    L_4d7ada:
        mov eax, dword ptr [esi + 0x168]
        cmp eax, ebx
        jz L_4d7af3
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x168], ebx
    L_4d7af3:
        mov eax, dword ptr [esi + 0x16c]
        cmp eax, ebx
        jz L_4d7b0c
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x16c], ebx
    L_4d7b0c:
        mov eax, dword ptr [esi + 0x170]
        cmp eax, ebx
        jz L_4d7b25
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x170], ebx
    L_4d7b25:
        mov eax, dword ptr [esi + 0x174]
        cmp eax, ebx
        jz L_4d7b3e
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x174], ebx
    L_4d7b3e:
        mov eax, dword ptr [esi + 0x1c4]
        cmp eax, ebx
        jz L_4d7b57
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [esi + 0x1c4], ebx
    L_4d7b57:
        test byte ptr [esi + 0x18], 0x1
        jnz L_4d7b76
        mov eax, dword ptr [esi + 0xfc]
        cmp eax, ebx
        jz L_4d7b76
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0xfc], ebx
    L_4d7b76:
        mov ecx, dword ptr [esi + 0x17c]
        lea eax, dword ptr [esi + 0x17c]
        cmp ecx, ebx
        jz L_4d7b91
        push 0x2
        push eax
        call dword ptr [free_array_4588f0]
        add esp, 0x8
    L_4d7b91:
        mov eax, dword ptr [esi + 0x20c]
        cmp eax, ebx
        jz L_4d7baa
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x20c], ebx
    L_4d7baa:
        push 0x69c1
        call dword ptr [object_remove_by_key_5391e0]
        push 0x69c2
        call dword ptr [object_remove_by_key_5391e0]
        mov eax, dword ptr [esi + 0x98]
        add esp, 0x8
        cmp eax, ebx
        jz L_4d8d75
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x98], ebx
        jmp L_4d8d75
    L_4d7be3:
        push 0x5771e0
        call dword ptr [bt_log]
        mov ecx, 0x84
        xor eax, eax
        mov edi, esi
        xor ebx, ebx
        rep stosd
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x8], ebx
        mov dword ptr [esi + 0xc], ebx
        mov dword ptr [esi + 0x10], ebx
        mov dword ptr [esi + 0x14], ebx
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x74], ebx
        mov dword ptr [esi + 0x78], ebx
        mov dword ptr [esi + 0x7c], ebx
        mov dword ptr [esi + 0x80], ebx
        mov dword ptr [esi + 0x84], ebx
        mov dword ptr [esi + 0x88], ebx
        mov dword ptr [esi + 0x8c], ebx
        mov dword ptr [esi + 0x90], ebx
        push esi
        mov dword ptr [esi + 0x94], ebx
        call dword ptr [c3m3_set_retrieval_zones_4da6d0]
        mov dword ptr [esi + 0x98], ebx
        mov dword ptr [esi + 0x9c], ebx
        mov dword ptr [esi + 0xa0], ebx
        mov dword ptr [esi + 0xa4], ebx
        mov dword ptr [esi + 0xa8], ebx
        mov dword ptr [esi + 0xac], ebx
        mov dword ptr [esi + 0xb0], ebx
        mov dword ptr [esi + 0xb4], ebx
        mov dword ptr [esi + 0xb8], ebx
        mov dword ptr [esi + 0xbc], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0xc4], ebx
        mov dword ptr [esi + 0xc8], ebx
        or ecx, 0xffffffff
        mov dword ptr [esi + 0xe0], ebx
        mov dword ptr [esi + 0xe4], ecx
        mov dword ptr [esi + 0xe8], ecx
        xor edx, edx
        mov dword ptr [esi + 0xec], ecx
        mov dword ptr [esi + 0xf0], ebx
        mov dword ptr [esi + 0xf4], ebx
        mov dword ptr [esi + 0xf8], ebx
        mov dword ptr [esi + 0xfc], ebx
        mov dword ptr [esi + 0x100], edx
        mov dword ptr [esi + 0x104], edx
        lea edi, dword ptr [esi + 0x120]
        mov dword ptr [esi + 0x108], edx
        mov ecx, 0x7
        mov dword ptr [esi + 0x10c], edx
        xor eax, eax
        mov dword ptr [esi + 0x110], edx
        mov dword ptr [esi + 0x114], ebx
        mov dword ptr [esi + 0x118], ebx
        mov dword ptr [esi + 0x11c], ebx
        rep stosd
        mov dword ptr [esi + 0x13c], ebx
        mov dword ptr [esi + 0x140], ebx
        mov dword ptr [esi + 0x144], ebx
        mov dword ptr [esi + 0x148], ebx
        mov dword ptr [esi + 0x14c], eax
        xor ecx, ecx
        mov dword ptr [esi + 0x150], eax
        mov dword ptr [esi + 0x154], eax
        mov dword ptr [esi + 0x158], ecx
        mov dword ptr [esi + 0x15c], ecx
        lea eax, dword ptr [esi + 0x17c]
        mov dword ptr [esi + 0x160], ecx
        mov dword ptr [esi + 0x164], ebx
        mov dword ptr [esi + 0x168], ebx
        mov dword ptr [esi + 0x16c], ebx
        mov dword ptr [esi + 0x170], ebx
        mov dword ptr [esi + 0x174], ebx
        mov dword ptr [esi + 0x1a0], ebx
        mov dword ptr [esi + 0x1c0], ebx
        mov dword ptr [esi + 0x1c4], ebx
        mov dword ptr [esi + 0x1d4], ebx
        push 0x2
        push eax
        mov dword ptr [eax], ebx
        call dword ptr [pow_slots_alloc_458780]
        add esp, 0x10
        mov edi, 0x576680
    L_4d7d8f:
        push edi
        call dword ptr [vec4_normalize_53cd80]
        add edi, 0x10
        add esp, 0x4
        cmp edi, 0x576700
        jl L_4d7d8f
        mov dword ptr [esi + 0x18c], 0x576708
        mov dword ptr [esi + 0x190], esi
        mov dword ptr [esi + 0x194], 0xa
        mov dword ptr [esi + 0x198], ebx
        mov dword ptr [esi + 0x19c], ebx
        mov dword ptr [esi + 0x1d8], ebx
        mov dword ptr [esi + 0x1dc], ebx
        mov dword ptr [esi + 0x204], ebx
        mov eax, dword ptr ds:[0x576410]
        lea edx, dword ptr [esi + 0x1e0]
        mov edi, dword ptr [esp + 0x58]
        push 0x1
        mov dword ptr [edx], eax
        mov ecx, dword ptr ds:[0x576414]
        push ebx
        push ebx
        mov dword ptr [edx + 0x4], ecx
        mov eax, dword ptr ds:[0x576418]
        lea ecx, dword ptr [esi + 0x1ec]
        push edi
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr ds:[0x576410]
        mov dword ptr [ecx], edx
        mov eax, dword ptr ds:[0x576414]
        mov dword ptr [ecx + 0x4], eax
        mov edx, dword ptr ds:[0x576418]
        lea eax, dword ptr [esi + 0x1f8]
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr ds:[0x576420]
        mov dword ptr [eax], ecx
        mov edx, dword ptr ds:[0x576424]
        mov dword ptr [eax + 0x4], edx
        mov ecx, dword ptr ds:[0x576428]
        mov dword ptr [eax + 0x8], ecx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        mov dword ptr [esi + 0x20c], eax
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x200000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0x1
        push ebx
        push 0x1
        push edi
        call dword ptr [timer_add_537610]
        lea edi, dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x98], eax
        add esp, 0x2c
        mov eax, edi
        mov ecx, 0xb
    L_4d7e85:
        mov dword ptr [eax + 0x2c], ebx
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        jnz L_4d7e85
        push 0x5771bc
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57719c
        mov dword ptr [edi], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x577180
        mov dword ptr [esi + 0x20], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57715c
        mov dword ptr [esi + 0x24], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x577134
        mov dword ptr [esi + 0x28], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x577110
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5770ec
        mov dword ptr [esi + 0x30], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5770cc
        mov dword ptr [esi + 0x34], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5770ac
        mov dword ptr [esi + 0x38], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x577084
        mov dword ptr [esi + 0x3c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57705c
        mov dword ptr [esi + 0x40], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x2c
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x44], eax
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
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
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x577040
        call dword ptr [bt_log]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c3m3_create_in_game_units_4da0b0]
        push esi
        call dword ptr [c3m3_find_special_units_4da400]
        push esi
        call dword ptr [c3m3_init_event_icons_4da540]
        push esi
        call dword ptr [c3m3_init_list_entries_d8_4da660]
        push esi
        call dword ptr [c3m3_load_truck_sprites_4dc1c0]
        push ebx
        push esi
        call dword ptr [units7_dispatch_262_4dabc0]
        call dword ptr [bug_holes_collect_5b8374_4f1860]
        push esi
        call dword ptr [c3m3_assign_bug_holes_4dc8b0]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push 0x1
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        add esp, 0x40
        jmp L_4d8d75
    L_4d802b:
        cmp dword ptr [ebp + 0x10], 0x3
        jnz L_4d8042
        mov edx, dword ptr [esi + 0x17c]
        push 0x2
        push edx
        call dword ptr [pow_slots_call_459260_458870]
        add esp, 0x8
    L_4d8042:
        test byte ptr [esi + 0x10], 0x1
        jz L_4d8d75
        push esi
        call dword ptr [draw_quad_at_object_4dc2f0]
        add esp, 0x4
        jmp L_4d8d75
    L_4d805a:
        sub eax, 0x913
        jz L_4d8083
        sub eax, 0x2
        jnz L_4d8d75
        mov eax, dword ptr [esi + 0xc4]
        push eax
        push 0x577018
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4d8d75
    L_4d8083:
        xor ebx, ebx
        cmp edi, ebx
        jnz L_4d8096
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d8096:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4d8d75
        test dword ptr [edi + 0x18], 0x10000
        jz L_4d82b0
        call dword ptr [send_11b_49adc0]
        cmp eax, ebx
        jz L_4d82b0
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [eax + 0x8]
        cmp ecx, edx
        jnz L_4d82b0
        mov edx, dword ptr [edi + 0x10]
        mov eax, dword ptr [esi + 0xf0]
        cmp edx, eax
        jnz L_4d823b
        mov eax, dword ptr [esp + 0x64]
        push 0x56ddb8
        lea edi, dword ptr [eax + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d811b
        test byte ptr [esi], 0x10
        jnz L_4d82b0
        mov ecx, dword ptr [esp + 0x58]
        push 0x10
        push esi
        push ecx
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d811b:
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d817c
        mov eax, dword ptr [esi]
        test al, 0x20
        jnz L_4d82b0
        cmp dword ptr [esi + 0x148], ebx
        jbe L_4d815c
        mov edx, dword ptr [esp + 0x58]
        push 0x20
        push esi
        push edx
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d815c:
        or al, 0x20
        mov dword ptr [esi], eax
        mov eax, dword ptr [esi + 0xd0]
        push eax
        call dword ptr [list_set_flag1_5b7edc_494a90]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d817c:
        push 0x56fc4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d81b7
        test byte ptr [esi], 0x80
        jnz L_4d82b0
        mov ecx, dword ptr [esp + 0x58]
        push 0x80
        push esi
        push ecx
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d81b7:
        push 0x570d4c
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d8201
        cmp dword ptr [esi + 0xc4], 0x3
        jnz L_4d82b0
        mov eax, dword ptr [esi]
        test ah, 0x1
        jnz L_4d82b0
        mov edx, dword ptr [esp + 0x58]
        push 0x100
        push esi
        push edx
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d8201:
        push 0x56fc48
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d82b0
        cmp dword ptr [esi + 0xc4], 0x4
        jnz L_4d82b0
        mov eax, dword ptr [esi]
        test ah, 0x8
        jnz L_4d82b0
        test ah, 0x4
        jz L_4d82b0
        push 0x800
        jmp L_4d82a2
    L_4d823b:
        mov ecx, dword ptr [esp + 0x64]
        push 0x5690b8
        lea ebx, dword ptr [ecx + 0x44]
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d8276
        test byte ptr [esi], 0x8
        jnz L_4d82b0
        mov edx, dword ptr [esp + 0x58]
        push 0x8
        push esi
        push edx
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d8276:
        push 0x5746e4
        push ebx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4d82b0
        mov eax, dword ptr [esi]
        test al, 0x1
        jnz L_4d82b0
        cmp dword ptr [edi + 0x1c], 0x6e
        jz L_4d82b0
        test ah, 0x20
        jnz L_4d82b0
        test al, 0x20
        jz L_4d82b0
        push 0x2000
    L_4d82a2:
        mov eax, dword ptr [esp + 0x5c]
        push esi
        push eax
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
    L_4d82b0:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4d82bd:
        push ebp
        push 0x576ff4
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4d8d75
    L_4d82d0:
        add eax, 0xfffff6e7
        cmp eax, 0xe
        ja L_4d8d75
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4d8dc0]
        cmp ecx, 0
        je L_4d84e0
        cmp ecx, 1
        je L_4d8315
        cmp ecx, 2
        je L_4d849e
        cmp ecx, 3
        je L_4d8464
        cmp ecx, 4
        je L_4d82ed
        cmp ecx, 5
        je L_4d8d75
        int 3  // Sprungtabelle 0x4d8da8 (6 Einträge), ecx vorher geprüft
    L_4d82ed:
        push ebp
        push 0x576fd4
        call dword ptr [bt_log]
        push ebp
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        test eax, eax
        jz L_4d8d75
        or dword ptr [eax + 0x18], 0xc00000
        jmp L_4d8d75
    L_4d8315:
        push ebp
        push 0x576fb0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xf0]
        add esp, 0x8
        cmp ebp, eax
        jnz L_4d8379
        push 0x576f94
        call dword ptr [bt_log]
        push 0x34f
    L_4d833c:
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0xc
    L_4d834a:
        push 0x576f60
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [c3m3_halt_mission_4dc070]
        add esp, 0x14
        jmp L_4d8d75
    L_4d8379:
        cmp ebp, dword ptr [esi + 0xf4]
        jnz L_4d83b8
        push 0x576f3c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x4
        test al, 0x40
        jnz L_4d83a3
        or al, 0x40
        push esi
        mov dword ptr [esi + 0x10], eax
        call dword ptr [c3m3_truck_unit_reset_4dc640]
        add esp, 0x4
    L_4d83a3:
        push 0x350
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        jmp L_4d834a
    L_4d83b8:
        push ebp
        push esi
        call dword ptr [in_table_120_4da850]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_4d840d
        push 0x576f24
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x13c]
        add esp, 0x4
        dec edx
        mov dword ptr [esi + 0x13c], edx
        mov ecx, dword ptr [esi + 0x140]
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x140], ecx
        cmp eax, 0x7
        jnz L_4d8d75
        push 0x576f08
        call dword ptr [bt_log]
        push 0x350
        jmp L_4d833c
    L_4d840d:
        push ebp
        push esi
        call dword ptr [in_table_100_4da820]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_4d8d75
        push 0x576eec
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x114]
        add esp, 0x4
        dec edx
        mov dword ptr [esi + 0x114], edx
        mov ecx, dword ptr [esi + 0x118]
        inc ecx
        mov eax, ecx
        mov dword ptr [esi + 0x118], ecx
        cmp eax, 0x5
        jnz L_4d8d75
        push 0x576ecc
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4d8d75
    L_4d8464:
        cmp edi, 0x16
        jnz L_4d8d75
        mov eax, dword ptr [esi + 0x148]
        xor ebx, ebx
        cmp eax, ebx
        jbe L_4d8d75
        dec eax
        cmp eax, ebx
        mov dword ptr [esi + 0x148], eax
        jnz L_4d8d75
        push 0x576eac
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4d8d75
    L_4d849e:
        push edi
        push 0x576e84
        call dword ptr [bt_log]
        add esp, 0x8
        cmp edi, 0x21
        jnz L_4d8d75
        mov eax, dword ptr [esi + 0xc4]
        cmp eax, 0x1
        jz L_4d84c9
        cmp eax, 0x2
        jnz L_4d8d75
    L_4d84c9:
        mov eax, dword ptr [esi + 0x4]
        or al, 0x4
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi + 0x9c], 0x0
        jmp L_4d8d75
    L_4d84e0:
        push 0x576e68
        call dword ptr [bt_log]
        push esi
        call dword ptr [c3m3_halt_mission_4dc070]
        add esp, 0x8
        jmp L_4d8d75
    L_4d84f8:
        push 0x576e38
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x10000000
        mov eax, 0x56e3ac
        jnz L_4d8518
        mov eax, 0x56e3a4
    L_4d8518:
        push eax
        push 0x576e10
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x8000000
        mov eax, 0x56e3ac
        jnz L_4d8539
        mov eax, 0x56e3a4
    L_4d8539:
        push eax
        push 0x576de4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x8
        or al, 0x10
        mov dword ptr [esi + 0x14], eax
        mov dword ptr [esi + 0xa0], 0x0
        jmp L_4d8d75
    L_4d855e:
        cmp eax, 0x938
        ja L_4d8856
        jz L_4d8805
        add eax, 0xfffff6d7
        cmp eax, 0xe
        ja L_4d8d75
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_4d8dec]
        cmp edx, 0
        je L_4d86e9
        cmp edx, 1
        je L_4d8654
        cmp edx, 2
        je L_4d87bb
        cmp edx, 3
        je L_4d858c
        cmp edx, 4
        je L_4d87f3
        cmp edx, 5
        je L_4d8764
        cmp edx, 6
        je L_4d8d75
        int 3  // Sprungtabelle 0x4d8dd0 (7 Einträge), edx vorher geprüft
    L_4d858c:
        fld dword ptr [ebp + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ebp + 0x8]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [ebp + 0x14]
        mov eax, dword ptr [ebp]
        push 0x576dc8
        fstp dword ptr [esp + 0x28]
        fld dword ptr [ebp + 0x18]
        fstp dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x18], eax
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xc4]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4d85d1
        cmp eax, 0x1
        jnz L_4d8d75
    L_4d85d1:
        mov edx, dword ptr [esi + 0x48]
        cmp edx, ebx
        jz L_4d8626
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        rep stosd
        mov ecx, dword ptr [esp + 0x68]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esp + 0x64]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        push eax
        mov eax, dword ptr [esp + 0x60]
        push ebx
        push eax
        push 0xf4
        mov dword ptr [esp + 0x40], ebp
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x4c], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x50], 0x11
        mov dword ptr [esp + 0x5c], ecx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
    L_4d8626:
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [esi + 0x74], ecx
        mov ecx, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x78], edx
        mov edx, dword ptr [esp + 0x28]
        mov dword ptr [esi + 0x7c], eax
        mov dword ptr [esi + 0x84], ecx
        mov dword ptr [esi + 0x88], edx
        jmp L_4d8d75
    L_4d8654:
        push ebp
        push edi
        push 0x576d90
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xf4]
        add esp, 0xc
        cmp ebp, eax
        jnz L_4d8d75
        push edi
        call dword ptr [send_11a_49ad60]
        xor ebx, ebx
        add esp, 0x4
        cmp eax, ebx
        jz L_4d8695
        push ebx
        push eax
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4d8695:
        mov eax, dword ptr [esi + 0x13c]
        dec eax
        mov dword ptr [esi + 0x13c], eax
        jnz L_4d8d75
        mov edi, dword ptr [esi + 0x10]
        push ebp
        or edi, 0x8
        mov dword ptr [esi + 0x10], edi
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        cmp esi, ebx
        jz L_4d8d75
        push 0x576d70
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xcc]
        push ebx
        push ebx
        push 0x1c17
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_4d8d75
    L_4d86e9:
        push 0x576d3c
        call dword ptr [bt_log]
        add esp, 0x4
        call dword ptr [global_5b7e90_field_77c_4f2580]
        test eax, eax
        jz L_4d8707
        test dword ptr [esi], 0x40000000
        jz L_4d8725
    L_4d8707:
        test byte ptr [esi + 0xc], 0x40
        jnz L_4d8719
        push 0x40
        push esi
        push ebx
        call dword ptr [c3m3_trigger_4d9d30]
        add esp, 0xc
    L_4d8719:
        test dword ptr [esi], 0x40000000
        jnz L_4d8d75
    L_4d8725:
        push 0x576d14
        call dword ptr [bt_log]
        push 0x351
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
        push esi
        call dword ptr [c3m3_halt_mission_4dc070]
        add esp, 0x14
        jmp L_4d8d75
    L_4d8764:
        push 0x576cfc
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x1cc]
        add esp, 0x4
        cmp ebp, eax
        jnz L_4d8795
        push 0x576cd4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi + 0x14], eax
        jmp L_4d8d75
    L_4d8795:
        cmp ebp, dword ptr [esi + 0x1d0]
        jnz L_4d8d75
        push 0x576ca8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x4
        or al, 0x8
        mov dword ptr [esi + 0x14], eax
        jmp L_4d8d75
    L_4d87bb:
        xor ebx, ebx
        mov eax, 0x576ca4
        cmp ebp, ebx
        jnz L_4d87cb
        mov eax, 0x576c9c
    L_4d87cb:
        push eax
        push 0x576c84
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x70]
        add esp, 0x8
        cmp eax, ebx
        jz L_4d8d75
        push ebp
        push esi
        call dword ptr [set_flag_204_4dc610]
        add esp, 0x8
        jmp L_4d8d75
    L_4d87f3:
        push 0x576c6c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4d8d75
    L_4d8805:
        push ebp
        push 0x576c48
        call dword ptr [bt_log]
        push ebp
        push esi
        call dword ptr [in_table_100_4da820]
        add esp, 0x10
        cmp eax, 0x1
        jnz L_4d8d75
        push 0x576c2c
        call dword ptr [bt_log]
        mov edi, dword ptr [esi + 0x4]
        or edi, 0x1
        mov dword ptr [esi + 0x4], edi
        mov edx, dword ptr [esi + 0x114]
        dec edx
        mov dword ptr [esi + 0x114], edx
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_default_ac_4b1650]
        add esp, 0x8
        jmp L_4d8d75
    L_4d8856:
        cmp eax, 0xc1c
        ja L_4d8a60
        jz L_4d8a48
        cmp eax, 0x939
        jz L_4d8a32
        cmp eax, 0xc13
        jnz L_4d8d75
        push edi
        push ebp
        push 0x576bf0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0xc
        cmp edi, eax
        jnz L_4d88b4
        test byte ptr [esi], 0x4
        jnz L_4d8d75
        push 0x4
        push esi
        push ebx
        call dword ptr [c3m3_mission_event_4d9560]
        add esp, 0xc
        mov dword ptr [esi + 0x48], 0x0
        jmp L_4d8d75
    L_4d88b4:
        cmp edi, dword ptr [esi + 0x28]
        jnz L_4d88d6
        test dword ptr [esi], 0x400000
        jnz L_4d8d75
        push 0x400000
        push esi
        push ebx
        call dword ptr [c3m3_mission_event_4d9560]
        jmp L_4d8d72
    L_4d88d6:
        cmp edi, dword ptr [esi + 0x2c]
        jnz L_4d8911
        push 0x576bc4
        call dword ptr [bt_log]
        mov ebp, dword ptr [esi]
        mov ecx, dword ptr [esi + 0x1d0]
        or ebp, 0x1000000
        push ecx
        mov dword ptr [esi], ebp
        call dword ptr [table_entry_deactivate_4f2da0]
        mov edx, dword ptr [esi + 0x1d0]
        push 0x1
        push edx
        call dword ptr [c3m3_set_retrieval_zone_ability_4da7e0]
        add esp, 0x10
        jmp L_4d8d75
    L_4d8911:
        cmp edi, dword ptr [esi + 0x30]
        jnz L_4d8933
        test dword ptr [esi], 0x20000
        jnz L_4d8d75
        push 0x20000
        push esi
        push ebx
        call dword ptr [c3m3_mission_event_4d9560]
        jmp L_4d8d72
    L_4d8933:
        cmp edi, dword ptr [esi + 0x34]
        jnz L_4d899a
        mov ebp, dword ptr [esi]
        push 0x576b9c
        or ebp, 0x100000
        mov dword ptr [esi], ebp
        mov dword ptr [esi + 0xa0], 0x0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x1cc]
        push eax
        call dword ptr [table_entry_deactivate_4f2da0]
        mov ecx, dword ptr [esi + 0x1cc]
        push 0x1
        push ecx
        call dword ptr [c3m3_set_retrieval_zone_ability_4da7e0]
        add esp, 0x10
        mov dword ptr [esi + 0xc4], 0x7
        push 0x1
        push 0x34e
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4d8d75
    L_4d899a:
        cmp edi, dword ptr [esi + 0x38]
        jnz L_4d89bc
        test dword ptr [esi], 0x20000000
        jnz L_4d8d75
        push 0x20000000
        push esi
        push ebx
        call dword ptr [c3m3_mission_event_4d9560]
        jmp L_4d8d72
    L_4d89bc:
        cmp edi, dword ptr [esi + 0x3c]
        jnz L_4d89d3
        push 0x576b74
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4d8d75
    L_4d89d3:
        cmp edi, dword ptr [esi + 0x40]
        jnz L_4d8a04
        push 0x576b50
        call dword ptr [bt_log]
        mov al, byte ptr [esi + 0x10]
        add esp, 0x4
        test al, 0x4
        jnz L_4d89f8
        push 0x4
        push esi
        push ebx
        call dword ptr [c3m3_truck_event_4d9fd0]
        add esp, 0xc
    L_4d89f8:
        mov dword ptr [esi + 0x6c], 0x0
        jmp L_4d8d75
    L_4d8a04:
        cmp edi, dword ptr [esi + 0x44]
        jnz L_4d8d75
        push 0x576b28
        call dword ptr [bt_log]
        push esi
        call dword ptr [c3m3_truck_release_4dc160]
        push esi
        call dword ptr [c3m3_student_truck_retrieved_4dac10]
        add esp, 0xc
        mov dword ptr [esi + 0x70], 0x0
        jmp L_4d8d75
    L_4d8a32:
        push 0x576b14
        call dword ptr [bt_log]
        push esi
        push ebx
        call dword ptr [c3m3_restore_state_4dbf30]
        jmp L_4d8d72
    L_4d8a48:
        push 0x576af8
        call dword ptr [bt_log]
        push esi
        call dword ptr [c3m3_cheng_activates_psi_4db0e0]
        add esp, 0x8
        jmp L_4d8d75
    L_4d8a60:
        cmp eax, 0x1413
        jz L_4d8d66
        cmp eax, 0x1717
        jnz L_4d8d75
        push ebp
        push edi
        push 0x576ab4
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4d8d75
        xor ebx, ebx
        cmp ebp, 0x5761c8
        jnz L_4d8ae4
        push 0x576a7c
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0xc4], 0x2
        push 0x1
        push 0x2
    L_4d8ab7:
        push 0x343
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
    L_4d8ac4:
        push eax
        call dword ptr [send_72b_4add70]
        mov dword ptr [esi + 0x9c], ebx
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4d8d75
    L_4d8ae4:
        cmp ebp, 0x5761e0
        jnz L_4d8b34
        push 0x576a54
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0xf0]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x8
        cmp eax, ebx
        jz L_4d8d58
        mov eax, dword ptr [eax + 0xcc]
        push ebx
        push ebx
        push 0x25a
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4d8d75
    L_4d8b34:
        cmp ebp, 0x5761f8
        jnz L_4d8b66
        push 0x576a2c
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0xd0]
        push ecx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4d8d75
    L_4d8b66:
        cmp ebp, 0x576210
        jnz L_4d8b8e
        push 0x576a04
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0xc4], 0x3
        push 0x1
        push 0x3
        jmp L_4d8ab7
    L_4d8b8e:
        cmp ebp, 0x576228
        jnz L_4d8ba0
        push 0x5769dc
        jmp L_4d8d50
    L_4d8ba0:
        cmp ebp, 0x576240
        jnz L_4d8be4
        push 0x5769b4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x2
        jnz L_4d8d58
        mov edx, dword ptr [esp + 0x58]
        push 0x200
        push esi
        push edx
        call dword ptr [c3m3_mission_event_4d9560]
        mov eax, dword ptr [esi]
        add esp, 0xc
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4d8d75
    L_4d8be4:
        cmp ebp, 0x576258
        jnz L_4d8c40
        push 0x57698c
        call dword ptr [bt_log]
        push esi
        call dword ptr [c3m3_enable_students_4dab40]
        push 0x1
        push esi
        call dword ptr [units7_dispatch_262_4dabc0]
        mov eax, dword ptr [esi + 0xd4]
        push eax
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov ecx, dword ptr [esi + 0xd8]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [esi + 0xd8]
        push 0x1
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x20
        mov dword ptr [esi + 0xc4], 0x4
        push 0x1
        push 0x4
        jmp L_4d8ab7
    L_4d8c40:
        cmp ebp, 0x576280
        jnz L_4d8c73
        push 0x576964
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0xc4], 0x5
        push 0x1
        push 0x34e
        call dword ptr [locale_get_string]
        add esp, 0x4
        jmp L_4d8ac4
    L_4d8c73:
        cmp ebp, 0x5762b0
        jnz L_4d8ce6
        push 0x57693c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x14]
        or al, 0x1
        mov dword ptr [esi + 0x14], eax
        mov eax, dword ptr [esi + 0x1cc]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov ecx, dword ptr [esi + 0xdc]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [esi + 0xdc]
        push 0x1
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        mov eax, dword ptr [esi + 0xc4]
        add esp, 0x14
        push 0x1
        push eax
        push 0x343
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4d8d75
    L_4d8ce6:
        cmp ebp, 0x5762c8
        jnz L_4d8d25
        push 0x5768e4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x8000000
        jnz L_4d8d58
        mov ecx, dword ptr [esp + 0x58]
        push 0x8000000
        push esi
        push ecx
        call dword ptr [c3m3_mission_event_4d9560]
        mov eax, dword ptr [esi]
        add esp, 0xc
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4d8d75
    L_4d8d25:
        cmp ebp, 0x5762e0
        jnz L_4d8d34
        push 0x5768bc
        jmp L_4d8d50
    L_4d8d34:
        cmp ebp, 0x5762f8
        jnz L_4d8d43
        push 0x576894
        jmp L_4d8d50
    L_4d8d43:
        cmp ebp, 0x576310
        jnz L_4d8d58
        push 0x57686c
    L_4d8d50:
        call dword ptr [bt_log]
        add esp, 0x4
    L_4d8d58:
        mov eax, dword ptr [esi]
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0xe0], ebx
        jmp L_4d8d75
    L_4d8d66:
        push edi
        push ebp
        push 0x57683c
        call dword ptr [bt_log]
    L_4d8d72:
        add esp, 0xc
    L_4d8d75:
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
RE_HOOK(0x4d7850, entry_18_message_4d7850, "83 ec 44 53 8b 5c 24 4c");

// Nachrichtenfunktion des Tabelleneintrags 0x19 (eingetragen in text_4d.cpp, table_entry_set_19_4dcc90), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, sample_stop_4f4c70, sample_free_by_mask_4f4590,
// sound_stream_close_all_4f5230; Texte "C3M4:_Destroy", "C3M4:_Create"; 2 Sprungtabellen als cmp/je-Kette. naked asm
// 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4dccf0
__declspec(naked) int __cdecl entry_19_message_4dccf0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x44
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x58]
        mov ebx, dword ptr [esp + 0x68]
        mov ebp, dword ptr [esp + 0x64]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x60]
        cmp eax, 0x928
        ja L_4dd71f
        cmp eax, 0x928
        jz L_4dd6cb
        cmp eax, 0x918
        ja L_4dd4c4
        jz L_4dd4b1
        cmp eax, 0x8
        ja L_4dd366
        jz L_4dd19d
        dec eax
        jz L_4dced0
        dec eax
        jnz L_4dcea1
        push 0x578760
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x13c]
        add esp, 0x4
        cmp eax, -0x1
        jz L_4dcd72
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4dcd72:
        push 0x400000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea edi, dword ptr [esi + 0x8]
        mov ebp, 0x4
        xor ebx, ebx
    L_4dcd8e:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4dcd9f
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4dcd9f:
        add edi, 0x4
        dec ebp
        jnz L_4dcd8e
        lea edi, dword ptr [esi + 0x8c]
        mov ebp, 0x3
    L_4dcdb0:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4dcdc0
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4dcdc0:
        add edi, 0x4
        dec ebp
        jnz L_4dcdb0
        lea edi, dword ptr [esi + 0x98]
        mov ebp, 0x8
    L_4dcdd1:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4dcde1
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4dcde1:
        add edi, 0x4
        dec ebp
        jnz L_4dcdd1
        lea edi, dword ptr [esi + 0xc4]
        mov ebp, 0x8
    L_4dcdf2:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4dce02
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4dce02:
        add edi, 0x4
        dec ebp
        jnz L_4dcdf2
        lea edi, dword ptr [esi + 0xe8]
        mov ebp, 0xa
    L_4dce13:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4dce23
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4dce23:
        add edi, 0x4
        dec ebp
        jnz L_4dce13
        lea edi, dword ptr [esi + 0x114]
        mov ebp, 0x8
    L_4dce34:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4dce44
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4dce44:
        add edi, 0x4
        dec ebp
        jnz L_4dce34
        lea edi, dword ptr [esi + 0xb8]
        mov ebp, 0x2
    L_4dce55:
        mov eax, dword ptr [edi]
        cmp eax, -0x1
        jz L_4dce65
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4dce65:
        add edi, 0x4
        dec ebp
        jnz L_4dce55
        test byte ptr [esi + 0x4], 0x1
        jnz L_4dce8a
        mov eax, dword ptr [esi + 0x168]
        cmp eax, ebx
        jz L_4dce8a
        push eax
        call dword ptr [heap_free_4aee60]
        add esp, 0x4
        mov dword ptr [esi + 0x168], ebx
    L_4dce8a:
        mov eax, dword ptr [esi + 0x5c]
        cmp eax, ebx
        jz L_4dce9d
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x5c], ebx
    L_4dce9d:
        mov ebp, dword ptr [esp + 0x64]
    L_4dcea1:
        mov ecx, dword ptr [esp + 0x60]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x74]
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [eax + 0x4], ebp
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x68]
        push eax
        push ecx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4dced0:
        push 0x578750
        call dword ptr [bt_log]
        mov ecx, 0x116
        xor eax, eax
        mov edi, esi
        xor ebx, ebx
        rep stosd
        mov dword ptr [esi], 0x8000
        mov dword ptr [esi + 0x4], ebx
        mov dword ptr [esi + 0x38], ebx
        mov dword ptr [esi + 0x3c], ebx
        mov dword ptr [esi + 0x40], ebx
        mov dword ptr [esi + 0x44], ebx
        mov dword ptr [esi + 0x48], ebx
        mov dword ptr [esi + 0x4c], ebx
        mov dword ptr [esi + 0x50], ebx
        mov dword ptr [esi + 0x54], ebx
        push esi
        mov dword ptr [esi + 0x58], ebx
        call dword ptr [c3m4_set_retrieval_zone_4de610]
        mov dword ptr [esi + 0x5c], ebx
        mov dword ptr [esi + 0x60], ebx
        mov dword ptr [esi + 0x64], ebx
        mov dword ptr [esi + 0x68], ebx
        mov dword ptr [esi + 0x6c], ebx
        mov dword ptr [esi + 0x70], ebx
        mov dword ptr [esi + 0x74], ebx
        mov dword ptr [esi + 0x78], ebx
        mov dword ptr [esi + 0x7c], ebx
        mov dword ptr [esi + 0x80], ebx
        mov dword ptr [esi + 0x84], ebx
        mov dword ptr [esi + 0x88], ebx
        mov dword ptr [esi + 0xc0], ebx
        mov dword ptr [esi + 0x138], ebx
        mov dword ptr [esi + 0x13c], 0xffffffff
        add esp, 0x8
        mov dword ptr [esi + 0x140], ebx
        mov dword ptr [esi + 0x168], ebx
        lea eax, dword ptr [esi + 0x144]
        mov ecx, 0x8
    L_4dcf6e:
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        mov dword ptr [esi + 0x164], ebx
        jnz L_4dcf6e
        lea edi, dword ptr [esi + 0x16c]
        mov ecx, 0x9
        xor eax, eax
        xor edx, edx
        rep stosd
        lea edi, dword ptr [esi + 0x194]
        mov ecx, 0x7
        mov dword ptr [esi + 0x190], ebx
        push esi
        rep stosd
        xor ecx, ecx
        mov dword ptr [esi + 0x1b0], ebx
        mov dword ptr [esi + 0x1b4], ebx
        mov dword ptr [esi + 0x1b8], ebx
        mov dword ptr [esi + 0x1bc], ebx
        mov dword ptr [esi + 0x1c0], ebx
        mov dword ptr [esi + 0x1c4], ebx
        mov dword ptr [esi + 0x1c8], ecx
        mov dword ptr [esi + 0x1cc], ecx
        mov dword ptr [esi + 0x1d0], ecx
        mov dword ptr [esi + 0x1d4], ecx
        mov dword ptr [esi + 0x1d8], edx
        mov dword ptr [esi + 0x1dc], edx
        mov dword ptr [esi + 0x1e0], edx
        mov dword ptr [esi + 0x1e4], ebx
        mov dword ptr [esi + 0x1e8], ebx
        mov dword ptr [esi + 0x1ec], ebx
        mov dword ptr [esi + 0x1f0], ebx
        mov dword ptr [esi + 0x1f4], 0x3f800000
        mov dword ptr [esi + 0x1f8], ebx
        mov dword ptr [esi + 0x1fc], ebx
        mov dword ptr [esi + 0x200], ebx
        mov dword ptr [esi + 0x204], ebx
        call dword ptr [clear_state_arrays_4df4c0]
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x400000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        mov eax, dword ptr [esp + 0x64]
        push 0x1
        push ebx
        push 0x1
        push eax
        call dword ptr [timer_add_537610]
        lea edi, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x5c], eax
        add esp, 0x1c
        mov eax, edi
        mov ecx, 0x4
    L_4dd064:
        mov dword ptr [eax + 0x10], ebx
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        jnz L_4dd064
        lea eax, dword ptr [esi + 0x30]
        mov ecx, 0x2
    L_4dd077:
        mov dword ptr [eax - 0x8], ebx
        mov dword ptr [eax], ebx
        add eax, 0x4
        dec ecx
        jnz L_4dd077
        push 0x57872c
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x578708
        mov dword ptr [edi], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5786e8
        mov dword ptr [esi + 0xc], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x5786c8
        mov dword ptr [esi + 0x10], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x14], eax
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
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
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x5786ac
        call dword ptr [bt_log]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c3m4_create_in_game_units_4de200]
        push esi
        call dword ptr [c3m4_find_special_units_4de220]
        push esi
        call dword ptr [c3m4_find_user_nodes_4de7d0]
        push esi
        call dword ptr [c3m4_init_event_icons_4de4d0]
        push esi
        call dword ptr [c3m4_init_list_entries_b8_4de5a0]
        push ebx
        push esi
        call dword ptr [send_262_to_group_4e04c0]
        call dword ptr [bug_holes_collect_5b8374_4f1860]
        push esi
        call dword ptr [c3m4_consort_bug_holes_4dfc30]
        push ebx
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebx
        call dword ptr [owner_flag28_bit8_4aded0]
        push 0x1
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        add esp, 0x40
        push ebx
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebx
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebx
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0xc
        jmp L_4dcea1
    L_4dd19d:
        call dword ptr [frame_seconds_get]
        fst dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x60]
        xor ebx, ebx
        fstp dword ptr [esi + 0x60]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x64]
        fstp dword ptr [esi + 0x64]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x68]
        fstp dword ptr [esi + 0x68]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x6c]
        fstp dword ptr [esi + 0x6c]
        test byte ptr [esi], 0x2
        jz L_4dd208
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x138]
        fst dword ptr [esi + 0x138]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4dd208
        push 0x578690
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi + 0x138], ebx
        mov dword ptr [esi], eax
    L_4dd208:
        push esi
        push edi
        call dword ptr [c3m4_update_4ddc50]
        fld dword ptr [esi + 0x64]
        fcomp dword ptr ds:[0x55c3ec]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jnz L_4dd22e
        push esi
        mov dword ptr [esi + 0x64], ebx
        call dword ptr [c3m4_free_random_patrol_node_4df7e0]
        add esp, 0x4
    L_4dd22e:
        fld dword ptr [esi + 0x68]
        fcomp dword ptr ds:[0x55c4e4]
        fnstsw ax
        test ah, 0x41
        jnz L_4dd24a
        push esi
        mov dword ptr [esi + 0x68], ebx
        call dword ptr [c3m4_change_repair_node_4df860]
        add esp, 0x4
    L_4dd24a:
        fld dword ptr [esi + 0x6c]
        fcomp dword ptr ds:[0x55c43c]
        fnstsw ax
        test ah, 0x41
        jnz L_4dd266
        push esi
        mov dword ptr [esi + 0x6c], ebx
        call dword ptr [c3m4_free_random_bounce_node_4df8f0]
        add esp, 0x4
    L_4dd266:
        call dword ptr [global_5b7e84_get]
        cmp eax, 0x1
        jnz L_4dcea1
        mov eax, dword ptr [esi]
        test ah, 0x10
        jz L_4dd2c7
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x70]
        fstp dword ptr [esi + 0x70]
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x74]
        fstp dword ptr [esi + 0x74]
        fld dword ptr [esi + 0x70]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4dd2ab
        push esi
        mov dword ptr [esi + 0x70], ebx
        call dword ptr [c3m4_update_battle_nodes_4ded30]
        add esp, 0x4
    L_4dd2ab:
        fld dword ptr [esi + 0x70]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4dd2c7
        push esi
        mov dword ptr [esi + 0x74], ebx
        call dword ptr [send_332_by_distance_4dedd0]
        add esp, 0x4
    L_4dd2c7:
        mov eax, dword ptr [esi]
        test ah, 0x80
        jz L_4dd30f
        cmp dword ptr [esi + 0x1b8], 0x9
        jnc L_4dd2fa
        fld dword ptr [esp + 0x10]
        fadd dword ptr [esi + 0x78]
        fst dword ptr [esi + 0x78]
        fcomp dword ptr ds:[0x55c310]
        fnstsw ax
        test ah, 0x41
        jnz L_4dd2fa
        push esi
        mov dword ptr [esi + 0x78], ebx
        call dword ptr [c3m4_send_341_random_consort_4dfcd0]
        add esp, 0x4
    L_4dd2fa:
        mov eax, dword ptr [esi]
        test ah, 0x4
        jz L_4dd30f
        cmp dword ptr [esi + 0x1b8], 0x6
        jc L_4dd30f
        and ah, 0x7f
        mov dword ptr [esi], eax
    L_4dd30f:
        test dword ptr [esi], 0x40000
        jz L_4dcea1
        call dword ptr [global_5b7e84_get]
        cmp eax, 0x1
        jnz L_4dcea1
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x80]
        fst dword ptr [esi + 0x80]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4dcea1
        push esi
        mov dword ptr [esi + 0x80], ebx
        call dword ptr [c3m4_resend_consort_to_ramp_4df050]
        push ebx
        push esi
        call dword ptr [c3m4_consort_respawn_state_4dff80]
        add esp, 0xc
        jmp L_4dcea1
    L_4dd366:
        cmp eax, 0x913
        jnz L_4dcea1
        mov eax, dword ptr [esp + 0x68]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_4dd388
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4dd388:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4dcea1
        mov edi, dword ptr [esp + 0x68]
        test dword ptr [edi + 0x18], 0x10000
        jz L_4dd4a4
        push ebx
        push ebx
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, ebx
        jz L_4dd4a4
        mov edx, dword ptr [edi + 0x14]
        mov ecx, dword ptr [eax + 0x8]
        cmp edx, ecx
        jnz L_4dd4a4
        mov ebx, dword ptr [esp + 0x64]
        push 0x56fc4c
        lea edi, dword ptr [ebx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4dd4a4
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4dd449
        cmp dword ptr [esi + 0x84], 0x3
        jnz L_4dd4a4
        mov eax, dword ptr [esp + 0x68]
        mov ecx, dword ptr [eax + 0x10]
        mov eax, dword ptr [esi + 0x140]
        cmp ecx, eax
        jnz L_4dd4a4
        mov eax, dword ptr [esi]
        test ah, 0x4
        jnz L_4dd4a4
        mov edx, dword ptr [esp + 0x58]
        push 0x400
        push esi
        push edx
        call dword ptr [fn_4dde50]
        add esp, 0xc
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x44
        ret
    L_4dd449:
        push 0x578688
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4dd4a4
        mov ebp, dword ptr [esp + 0x68]
        mov eax, dword ptr [ebp + 0x1c]
        cmp eax, 0x74
        jz L_4dd46c
        cmp eax, 0x75
        jnz L_4dd4a4
    L_4dd46c:
        mov eax, dword ptr [ebp + 0x10]
        push eax
        push ebx
        push esi
        call dword ptr [find_pair_index_4dfbe0]
        mov edi, eax
        add esp, 0xc
        cmp edi, -0x1
        jz L_4dd4a4
        push ebx
        push edi
        push 0x578660
        call dword ptr [bt_log]
        mov eax, dword ptr [ebp + 0x10]
        lea ecx, dword ptr [edi + edi*2]
        lea edx, dword ptr [esi + ecx*4 + 0x3f4]
        push edx
        push eax
        call dword ptr [send_272_clear_flags_4df970]
        add esp, 0x14
    L_4dd4a4:
        pop edi
        pop esi
        pop ebp
        mov eax, 0x1
        pop ebx
        add esp, 0x44
        ret
    L_4dd4b1:
        push ebp
        push 0x57863c
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4dcea1
    L_4dd4c4:
        add eax, 0xfffff6e7
        cmp eax, 0xe
        ja L_4dcea1
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4ddc10]
        cmp ecx, 0
        je L_4dd6b3
        cmp ecx, 1
        je L_4dd52f
        cmp ecx, 2
        je L_4dd56f
        cmp ecx, 3
        je L_4dd4e1
        cmp ecx, 4
        je L_4dcea1
        int 3  // Sprungtabelle 0x4ddbfc (5 Einträge), ecx vorher geprüft
    L_4dd4e1:
        push ebp
        push 0x57861c
        call dword ptr [bt_log]
        push ebp
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        test eax, eax
        jz L_4dd500
        or dword ptr [eax + 0x18], 0xc00000
    L_4dd500:
        cmp ebp, dword ptr [esi + 0x140]
        jnz L_4dcea1
        mov eax, dword ptr [esi]
        test ah, 0x2
        jnz L_4dcea1
        mov edx, dword ptr [esp + 0x58]
        push 0x200
        push esi
        push edx
        call dword ptr [fn_4dde50]
        add esp, 0xc
        jmp L_4dcea1
    L_4dd52f:
        push ebp
        push 0x5785f8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x140]
        add esp, 0x8
        cmp ebp, eax
        jnz L_4dcea1
        push 0x5785e4
        call dword ptr [bt_log]
        push 0x35e
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0xc
        push 0x0
        jmp L_4dd693
    L_4dd56f:
        mov eax, dword ptr [esp + 0x68]
        cmp eax, 0x15
        jnz L_4dd61c
        mov eax, dword ptr [esi + 0x1b4]
        dec eax
        push eax
        push 0x5785c0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x1b4]
        add esp, 0x8
        dec eax
        mov dword ptr [esi + 0x1b4], eax
        jnz L_4dd5d8
        push 0x5785a0
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi + 0x84]
        add esp, 0x4
        push 0x1
        push ecx
        push 0x352
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0x60], 0x0
        jmp L_4dcea1
    L_4dd5d8:
        push 0x35b
        call dword ptr [locale_get_string]
        mov edx, dword ptr [esi + 0x1b4]
        add esp, 0x4
        push eax
        mov eax, dword ptr [esi + 0x84]
        push edx
        push eax
        push 0x352
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x18
        jmp L_4dcea1
    L_4dd61c:
        cmp eax, 0x12
        jnz L_4dcea1
        push 0x578588
        call dword ptr [bt_log]
        mov edi, dword ptr [esi + 0x1b8]
        push esi
        dec edi
        mov dword ptr [esi + 0x1b8], edi
        call dword ptr [c3m4_check_computer_units_4dfe70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test ah, 0x40
        jnz L_4dd65b
        push ebp
        push esi
        call dword ptr [c3m4_consort_killed_4dea70]
        add esp, 0x8
        jmp L_4dcea1
    L_4dd65b:
        mov eax, dword ptr [esi + 0x1b8]
        xor ebx, ebx
        cmp eax, ebx
        jnz L_4dcea1
        push 0x578564
        call dword ptr [bt_log]
        mov edi, dword ptr [esi]
        push 0x35f
        or edi, 0x80000
        mov dword ptr [esi], edi
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0xc
        push ebx
    L_4dd693:
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [c3m4_halt_mission_4e0380]
        add esp, 0x14
        jmp L_4dcea1
    L_4dd6b3:
        push 0x578548
        call dword ptr [bt_log]
        push esi
        call dword ptr [c3m4_halt_mission_4e0380]
        add esp, 0x8
        jmp L_4dcea1
    L_4dd6cb:
        push 0x578518
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x400000
        mov eax, 0x56e3ac
        jnz L_4dd6eb
        mov eax, 0x56e3a4
    L_4dd6eb:
        push eax
        push 0x5784f0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x200000
        mov eax, 0x56e3ac
        jnz L_4dd70c
        mov eax, 0x56e3a4
    L_4dd70c:
        push eax
        push 0x5784c4
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4dcea1
    L_4dd71f:
        cmp eax, 0xc13
        ja L_4dd9bb
        jz L_4dd94b
        add eax, 0xfffff6d4
        cmp eax, 0xe
        ja L_4dcea1
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4ddc34]
        cmp ecx, 0
        je L_4dd74d
        cmp ecx, 1
        je L_4dd8eb
        cmp ecx, 2
        je L_4dd92e
        cmp ecx, 3
        je L_4dd8c8
        cmp ecx, 4
        je L_4dcea1
        int 3  // Sprungtabelle 0x4ddc20 (5 Einträge), ecx vorher geprüft
    L_4dd74d:
        fld dword ptr [ebp + 0x4]
        fstp dword ptr [esp + 0x18]
        fld dword ptr [ebp + 0x8]
        fstp dword ptr [esp + 0x1c]
        fld dword ptr [ebp + 0x14]
        mov edx, dword ptr [ebp]
        push 0x5784a8
        fstp dword ptr [esp + 0x28]
        fld dword ptr [ebp + 0x18]
        fstp dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x18], edx
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x84]
        add esp, 0x4
        cmp eax, 0x2
        jnz L_4dd82f
        push 0x578484
        call dword ptr [bt_log]
        push 0x5
        push esi
        call dword ptr [c3m4_set_camera_crew_ability_4dfdb0]
        mov eax, dword ptr [esi + 0x454]
        push eax
        call dword ptr [missioncont_unlock_rzone_4f3180]
        mov ecx, dword ptr [esi + 0x454]
        push 0x5
        push ecx
        call dword ptr [c3m4_set_retrieval_zone_ability_4de650]
        push esi
        call dword ptr [c3m4_enable_dropship_4df3e0]
        push 0x1
        push esi
        call dword ptr [send_262_to_group_4e04c0]
        mov edx, dword ptr [esi + 0x1c]
        xor ebx, ebx
        add esp, 0x24
        cmp edx, ebx
        jz L_4dcea1
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x2c]
        add esi, 0x140
        rep stosd
        mov eax, dword ptr [esp + 0x68]
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x30], edx
        mov edx, dword ptr [esi + 0x24]
        inc edx
        mov dword ptr [esp + 0x48], eax
        lea eax, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x38], edx
        mov edx, dword ptr [esp + 0x58]
        push ecx
        push eax
        push ebx
        push edx
        push 0xf4
        mov dword ptr [esp + 0x40], ebp
        mov dword ptr [esp + 0x48], esi
        mov dword ptr [esp + 0x50], 0x14
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4dcea1
    L_4dd82f:
        xor ebx, ebx
        cmp eax, ebx
        jz L_4dd83e
        cmp eax, 0x1
        jnz L_4dcea1
    L_4dd83e:
        push 0x578484
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x18]
        add esp, 0x4
        cmp edx, ebx
        jz L_4dd8a0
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
        mov dword ptr [esp + 0x60], ebx
        mov dword ptr [esp + 0x40], ebp
        mov dword ptr [esp + 0x4c], ebx
        mov dword ptr [esp + 0x48], ebx
        mov dword ptr [esp + 0x50], 0x11
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
    L_4dd8a0:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esp + 0x24]
        mov dword ptr [esi + 0x3c], ecx
        mov ecx, dword ptr [esp + 0x28]
        mov dword ptr [esi + 0x40], edx
        mov dword ptr [esi + 0x48], eax
        mov dword ptr [esi + 0x4c], ecx
        jmp L_4dcea1
    L_4dd8c8:
        mov eax, dword ptr [esi]
        test ah, 0x40
        jnz L_4dcea1
        mov edx, dword ptr [esp + 0x58]
        push 0x4000
        push esi
        push edx
        call dword ptr [fn_4dde50]
        add esp, 0xc
        jmp L_4dcea1
    L_4dd8eb:
        push 0x57846c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x454]
        add esp, 0x4
        cmp ebp, eax
        jnz L_4dcea1
        push 0x578448
        call dword ptr [bt_log]
        mov edx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x454]
        or edx, 0x100000
        push eax
        mov dword ptr [esi], edx
        call dword ptr [table_clear_flag4_4f2e60]
        add esp, 0x8
        jmp L_4dcea1
    L_4dd92e:
        push 0x578434
        call dword ptr [bt_log]
        mov ecx, dword ptr [esp + 0x5c]
        push esi
        push ecx
        call dword ptr [c3m4_respawn_step_4e0060]
        add esp, 0xc
        jmp L_4dcea1
    L_4dd94b:
        push ebx
        push ebp
        push 0x5783f8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0xc
        cmp ebx, eax
        jnz L_4dd986
        test byte ptr [esi], 0x4
        jnz L_4dcea1
        mov edx, dword ptr [esp + 0x58]
        push 0x4
        push esi
        push edx
        call dword ptr [fn_4dde50]
        add esp, 0xc
        mov dword ptr [esi + 0x18], 0x0
        jmp L_4dcea1
    L_4dd986:
        cmp ebx, dword ptr [esi + 0xc]
        jnz L_4dcea1
        push 0x5783d8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x454]
        push eax
        call dword ptr [table_entry_deactivate_4f2da0]
        mov ecx, dword ptr [esi + 0x454]
        push 0x1
        push ecx
        call dword ptr [c3m4_set_retrieval_zone_ability_4de650]
        add esp, 0x10
        jmp L_4dcea1
    L_4dd9bb:
        cmp eax, 0xc1c
        jz L_4ddbc1
        cmp eax, 0x1413
        jz L_4ddbad
        cmp eax, 0x1717
        jnz L_4dcea1
        mov edx, dword ptr [esp + 0x68]
        push ebp
        push edx
        push 0x578394
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4dcea1
        xor ebx, ebx
        cmp ebp, 0x578130
        jnz L_4dda6d
        push 0x578354
        call dword ptr [bt_log]
        push 0x35b
        mov dword ptr [esi + 0x84], 0x1
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esi + 0x84]
        add esp, 0x8
        push eax
        mov eax, dword ptr [esi + 0x1b4]
        push eax
        push ecx
        push 0x352
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        push 0x56e440
        call dword ptr [va_format]
        push 0x1
        push eax
        call dword ptr [send_72b_4add70]
        mov dword ptr [esi + 0x60], ebx
        mov eax, dword ptr [esi]
        add esp, 0x18
        or al, 0x2
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x138], ebx
        jmp L_4dcea1
    L_4dda6d:
        cmp ebp, 0x578148
        jnz L_4ddac7
        push 0x578314
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x90]
        push edx
        call dword ptr [list_set_flag1_5b7edc_494a90]
        mov eax, dword ptr [esi + 0xb8]
        push eax
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov ecx, dword ptr [esi + 0xb8]
        push 0x1
        push ecx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        mov edx, dword ptr [esi + 0x454]
        push edx
        call dword ptr [table_entry_flag4_set_4f2d00]
        add esp, 0x18
        mov dword ptr [esi + 0x84], 0x2
        push 0x1
        push 0x2
        jmp L_4ddb83
    L_4ddac7:
        cmp ebp, 0x578160
        jnz L_4ddaf0
        push 0x5782ec
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x1
        push 0x35d
        call dword ptr [locale_get_string]
        add esp, 0x4
        jmp L_4ddb90
    L_4ddaf0:
        cmp ebp, 0x578178
        jnz L_4ddb5a
        push 0x5782c4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x20000
        jnz L_4ddb21
        mov eax, dword ptr [esp + 0x58]
        push 0x20000
        push esi
        push eax
        call dword ptr [fn_4dde50]
        add esp, 0xc
    L_4ddb21:
        mov ecx, dword ptr [esi + 0x94]
        push ecx
        call dword ptr [list_clear_flag1_5b7edc_494ad0]
        mov edx, dword ptr [esi + 0xbc]
        push edx
        call dword ptr [list_entry_clear_flag20_4f9c90]
        mov dword ptr [esi + 0x84], 0x5
        mov dword ptr [esi + 0x60], ebx
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi + 0x138], ebx
        mov dword ptr [esi], eax
        jmp L_4dcea1
    L_4ddb5a:
        cmp ebp, 0x578190
        jnz L_4ddb9c
        push 0x57829c
        call dword ptr [bt_log]
        push esi
        call dword ptr [list_set_flag1_slots_98_4de770]
        add esp, 0x8
        mov dword ptr [esi + 0x84], 0x3
        push 0x1
        push 0x3
    L_4ddb83:
        push 0x352
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
    L_4ddb90:
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0x60], ebx
    L_4ddb9c:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x138], ebx
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_4dcea1
    L_4ddbad:
        push ebx
        push ebp
        push 0x57826c
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4dcea1
    L_4ddbc1:
        push 0x578250
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x84]
        add esp, 0x4
        cmp eax, 0x2
        jnz L_4dcea1
        push 0x578230
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x40
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x60], 0x0
        jmp L_4dcea1
    }
}
RE_HOOK(0x4dccf0, entry_19_message_4dccf0, "83 ec 44 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x1a (eingetragen in text_4e.cpp, table_entry_init_id1a_4e05e0), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, sample_stop_4f4c70, sample_free_by_mask_4f4590,
// sound_stream_close_all_4f5230; Texte "C3M5:_Destroy", "C3M5:_Create"; 2 Sprungtabellen als cmp/je-Kette. naked asm
// 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4e0640
__declspec(naked) int __cdecl entry_1a_message_4e0640(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        push ecx
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x10]
        mov ebx, dword ptr [esp + 0x20]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x24]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x20]
        cmp eax, 0x927
        ja L_4e0bfb
        cmp eax, 0x927
        jz L_4e0bd3
        cmp eax, 0x915
        ja L_4e0a8d
        jz L_4e0a47
        cmp eax, 0x8
        ja L_4e09a2
        jz L_4e0904
        dec eax
        jz L_4e072e
        dec eax
        jnz L_4e0f80
        push 0x579898
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x68]
        add esp, 0x4
        cmp eax, -0x1
        jz L_4e06bd
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4e06bd:
        push 0x800000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea ebx, dword ptr [esi + 0x8]
        mov ebp, 0x3
        xor edi, edi
    L_4e06d9:
        mov eax, dword ptr [ebx]
        cmp eax, edi
        jz L_4e06ea
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [ebx], edi
    L_4e06ea:
        add ebx, 0x4
        dec ebp
        jnz L_4e06d9
        mov eax, dword ptr [esi + 0x5c]
        cmp eax, -0x1
        jz L_4e0701
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4e0701:
        mov eax, dword ptr [esi + 0x60]
        cmp eax, -0x1
        jz L_4e0712
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4e0712:
        mov eax, dword ptr [esi + 0x44]
        cmp eax, edi
        jz L_4e0f80
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x44], edi
        jmp L_4e0f80
    L_4e072e:
        push 0x579888
        call dword ptr [bt_log]
        mov ecx, 0x2b
        xor eax, eax
        mov edi, esi
        push esi
        rep stosd
        xor edi, edi
        mov dword ptr [esi], edi
        mov dword ptr [esi + 0x4], edi
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0x24], edi
        mov dword ptr [esi + 0x28], edi
        mov dword ptr [esi + 0x2c], edi
        mov dword ptr [esi + 0x30], edi
        mov dword ptr [esi + 0x34], edi
        mov dword ptr [esi + 0x38], edi
        mov dword ptr [esi + 0x3c], edi
        mov dword ptr [esi + 0x40], edi
        call dword ptr [c3m5_set_retrieval_zone_4e1850]
        mov dword ptr [esi + 0x44], edi
        mov dword ptr [esi + 0x48], edi
        mov dword ptr [esi + 0x4c], edi
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x54], edi
        mov dword ptr [esi + 0x58], edi
        mov dword ptr [esi + 0x64], edi
        mov ebp, 0x3f800000
        mov dword ptr [esi + 0x68], 0xffffffff
        mov dword ptr [esi + 0x6c], edi
        mov dword ptr [esi + 0x70], edi
        mov dword ptr [esi + 0x74], edi
        mov dword ptr [esi + 0x78], edi
        mov dword ptr [esi + 0x7c], edi
        mov dword ptr [esi + 0x80], ebp
        mov dword ptr [esi + 0x84], ebp
        mov dword ptr [esi + 0x88], edi
        mov dword ptr [esi + 0x8c], edi
        mov dword ptr [esi + 0x90], edi
        mov dword ptr [esi + 0x94], ebp
        mov dword ptr [esi + 0x98], edi
        mov dword ptr [esi + 0x9c], edi
        mov dword ptr [esi + 0xa0], edi
        mov dword ptr [esi + 0xa4], edi
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x800000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        mov ecx, dword ptr [esp + 0x28]
        push 0x1
        push edi
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        lea ebx, dword ptr [esi + 0x8]
        mov dword ptr [esi + 0x44], eax
        add esp, 0x20
        mov eax, ebx
        mov ecx, 0x3
    L_4e080b:
        mov dword ptr [eax + 0xc], edi
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_4e080b
        push 0x579868
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x579848
        mov dword ptr [ebx], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x579828
        mov dword ptr [esi + 0xc], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0xc
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x10], eax
        push ebp
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push ebp
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de10
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x10]
        push ebp
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56ddf4
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push ebp
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push 0x57980c
        call dword ptr [bt_log]
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [c3m5_create_in_game_units_4e16c0]
        push esi
        call dword ptr [c3m5_find_special_units_4e16e0]
        push esi
        call dword ptr [c3m5_init_event_icons]
        push esi
        call dword ptr [rdoor_entry_add_4e1810]
        call dword ptr [bug_holes_collect_5b8374_4f1860]
        push esi
        call dword ptr [c3m5_set_create_callbacks_4e1f60]
        push edi
        call dword ptr [owner_flag28_bit7_4adea0]
        push edi
        call dword ptr [owner_flag28_bit8_4aded0]
        push edi
        call dword ptr [dispatch_737_d15_4ae0e0]
        push 0x1
        call dword ptr [dispatch_73b_then_723_4ae160]
        push edi
        call dword ptr [dispatch_738_then_723_4ae120]
        push edi
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x40
        jmp L_4e0f80
    L_4e0904:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x48]
        mov al, byte ptr [esi]
        xor edi, edi
        test al, 0x2
        fstp dword ptr [esi + 0x48]
        jz L_4e0945
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x64]
        fst dword ptr [esi + 0x64]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4e0945
        push 0x5797f0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and al, 0xfc
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi], eax
    L_4e0945:
        mov eax, dword ptr [esp + 0x18]
        push esi
        push eax
        call dword ptr [c3m5_update_4e0ff0]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x20000
        jz L_4e0f80
        call dword ptr [global_5b7e84_get]
        cmp eax, 0x1
        jnz L_4e0f80
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x4c]
        fst dword ptr [esi + 0x4c]
        fcomp dword ptr ds:[0x55c3ec]
        fnstsw ax
        test ah, 0x41
        jnz L_4e0f80
        push esi
        mov dword ptr [esi + 0x4c], edi
        call dword ptr [c3m5_restart_consort_moving_4e1a60]
        push edi
        push esi
        call dword ptr [c3m5_consort_respawn_state_4e2300]
        add esp, 0xc
        jmp L_4e0f80
    L_4e09a2:
        cmp eax, 0x913
        jnz L_4e0f80
        mov eax, dword ptr [esp + 0x28]
        xor edi, edi
        cmp eax, edi
        jnz L_4e09c2
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4e09c2:
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4e0f80
        mov ebx, dword ptr [esp + 0x28]
        test dword ptr [ebx + 0x18], 0x10000
        jz L_4e0a3c
        push edi
        push edi
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, edi
        jz L_4e0a3c
        mov ecx, dword ptr [ebx + 0x14]
        mov edx, dword ptr [eax + 0x8]
        cmp ecx, edx
        jnz L_4e0a3c
        mov edx, dword ptr [esp + 0x24]
        push 0x56fc4c
        add edx, 0x44
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e0a3c
        mov eax, dword ptr [ebx + 0x10]
        mov ecx, dword ptr [esi + 0x6c]
        cmp eax, ecx
        jnz L_4e0a3c
        mov eax, dword ptr [esi]
        test ah, 0x10
        jnz L_4e0a3c
        mov ecx, dword ptr [esp + 0x18]
        push 0x1000
        push esi
        push ecx
        call dword ptr [fn_4e1280]
        add esp, 0xc
    L_4e0a3c:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4e0a47:
        push 0x5797d8
        mov dword ptr [esp + 0x14], 0x3fc00000
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x54]
        add esp, 0x4
        test eax, eax
        jnz L_4e0f80
        push esi
        call dword ptr [c3m5_cheng_send_225_4e2250]
        push ebx
        push edi
        push 0x57513c
        call dword ptr [dispatch_133_497b60]
        lea edx, dword ptr [esp + 0x20]
        push edx
        push ebx
        push edi
        call dword ptr [send_733_flag0_4adf00]
        add esp, 0x1c
        jmp L_4e0f80
    L_4e0a8d:
        add eax, 0xfffff6e8
        cmp eax, 0x4
        ja L_4e0f80
        cmp eax, 0
        je L_4e0ba8
        cmp eax, 1
        je L_4e0bbb
        cmp eax, 2
        je L_4e0aa2
        cmp eax, 3
        je L_4e0f80
        cmp eax, 4
        je L_4e0afa
        int 3  // Sprungtabelle 0x4e0fb4 (5 Einträge), eax vorher geprüft
    L_4e0aa2:
        push edi
        push 0x5797b4
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x6c]
        add esp, 0x8
        cmp edi, eax
        jnz L_4e0f80
        push 0x5797a0
        call dword ptr [bt_log]
        push 0x367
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
        push esi
        call dword ptr [c3m5_halt_mission_4e2690]
        add esp, 0x14
        jmp L_4e0f80
    L_4e0afa:
        cmp edi, dword ptr [esi + 0x70]
        jnz L_4e0b58
        push 0x579788
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x40
        jz L_4e0b21
        or ah, 0x80
        mov dword ptr [esi + 0x48], 0x0
        mov dword ptr [esi], eax
        jmp L_4e0b58
    L_4e0b21:
        or eax, 0x10000
        push 0x368
        mov dword ptr [esi], eax
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        push 0x0
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [c3m5_halt_mission_4e2690]
        add esp, 0x14
    L_4e0b58:
        cmp ebx, 0x15
        jnz L_4e0f80
        mov eax, dword ptr [esi + 0x7c]
        dec eax
        push eax
        push edi
        push 0x57975c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x7c]
        add esp, 0xc
        dec eax
        mov dword ptr [esi + 0x7c], eax
        jnz L_4e0f80
        push 0x57973c
        call dword ptr [bt_log]
        push 0x1
        call dword ptr [dispatch_737_d15_4ae0e0]
        push 0x1
        call dword ptr [dispatch_738_then_723_4ae120]
        push 0x1
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x10
        jmp L_4e0f80
    L_4e0ba8:
        push edi
        push 0x579718
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4e0f80
    L_4e0bbb:
        push 0x5796fc
        call dword ptr [bt_log]
        push esi
        call dword ptr [c3m5_halt_mission_4e2690]
        add esp, 0x8
        jmp L_4e0f80
    L_4e0bd3:
        push edi
        push 0x5796dc
        call dword ptr [bt_log]
        push edi
        call dword ptr [send_11a_49ad60]
        add esp, 0xc
        test eax, eax
        jz L_4e0f80
        or dword ptr [eax + 0x18], 0xc00000
        jmp L_4e0f80
    L_4e0bfb:
        cmp eax, 0x93b
        ja L_4e0d2c
        jz L_4e0d0d
        add eax, 0xfffff6d8
        cmp eax, 0x11
        ja L_4e0f80
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4e0fdc]
        cmp ecx, 0
        je L_4e0c33
        cmp ecx, 1
        je L_4e0c29
        cmp ecx, 2
        je L_4e0cb3
        cmp ecx, 3
        je L_4e0c9a
        cmp ecx, 4
        je L_4e0f80
        int 3  // Sprungtabelle 0x4e0fc8 (5 Einträge), ecx vorher geprüft
    L_4e0c29:
        push 0x5796c0
        jmp L_4e0f78
    L_4e0c33:
        push 0x579690
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x200000
        mov eax, 0x56e3ac
        jnz L_4e0c53
        mov eax, 0x56e3a4
    L_4e0c53:
        push eax
        push 0x579668
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test eax, 0x100000
        mov eax, 0x56e3ac
        jnz L_4e0c74
        mov eax, 0x56e3a4
    L_4e0c74:
        push eax
        push 0x57963c
        call dword ptr [bt_log]
        push 0x200000
        push esi
        push ebp
        call dword ptr [fn_4e1280]
        add esp, 0x14
        mov dword ptr [esi + 0x54], 0x3
        jmp L_4e0f80
    L_4e0c9a:
        push 0x579628
        call dword ptr [bt_log]
        push esi
        push ebp
        call dword ptr [c3m5_resurrect_cheng_4e2490]
        add esp, 0xc
        jmp L_4e0f80
    L_4e0cb3:
        push 0x579610
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test al, 0x1
        jnz L_4e0f80
        test eax, 0x100000
        jnz L_4e0ce0
        push 0x100000
        push esi
        push ebp
        call dword ptr [fn_4e1280]
        add esp, 0xc
    L_4e0ce0:
        push 0x1
        push 0x2
        push 0x360
        mov dword ptr [esi + 0x54], 0x2
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        mov dword ptr [esi + 0x48], 0x0
        jmp L_4e0f80
    L_4e0d0d:
        mov eax, dword ptr [esi]
        test ah, 0x20
        jnz L_4e0f80
        push 0x2000
        push esi
        push ebp
        call dword ptr [fn_4e1280]
        add esp, 0xc
        jmp L_4e0f80
    L_4e0d2c:
        cmp eax, 0xc13
        jz L_4e0f0c
        cmp eax, 0x1413
        jz L_4e0efb
        cmp eax, 0x1717
        jnz L_4e0f80
        push edi
        push ebx
        push 0x5795cc
        call dword ptr [bt_log]
        add esp, 0xc
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4e0f80
        mov eax, dword ptr [esp + 0x24]
        xor edi, edi
        cmp eax, 0x579238
        jnz L_4e0dcb
        push 0x579598
        call dword ptr [bt_log]
        mov al, byte ptr [esi]
        add esp, 0x4
        test al, 0x10
        jnz L_4e0d99
        mov edx, dword ptr [esp + 0x18]
        push 0x10
        push esi
        push edx
        call dword ptr [fn_4e1280]
        add esp, 0xc
    L_4e0d99:
        push 0x1
        push 0x1
        push 0x360
        mov dword ptr [esi + 0x54], 0x1
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or al, 0x2
        mov dword ptr [esi + 0x48], edi
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x64], edi
        jmp L_4e0f80
    L_4e0dcb:
        cmp eax, 0x579250
        jnz L_4e0e0e
        push 0x579554
        call dword ptr [bt_log]
        mov edx, dword ptr [esi]
        add esp, 0x4
        xor eax, eax
        cmp edx, edi
        setz al
        test al, 0x40
        jz L_4e0eed
        mov ecx, dword ptr [esp + 0x18]
        push 0x40
        push esi
        push ecx
        call dword ptr [fn_4e1280]
        mov eax, dword ptr [esi]
        add esp, 0xc
        or al, 0x2
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi], eax
        jmp L_4e0f80
    L_4e0e0e:
        cmp eax, 0x579268
        jnz L_4e0e33
        push 0x579514
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi + 0x48], edi
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x64], edi
        jmp L_4e0f80
    L_4e0e33:
        cmp eax, 0x579290
        jnz L_4e0e55
        push 0x5794d8
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi], eax
        jmp L_4e0f80
    L_4e0e55:
        cmp eax, 0x5792a8
        jnz L_4e0e77
        push 0x579490
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x2
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi], eax
        jmp L_4e0f80
    L_4e0e77:
        cmp eax, 0x5792c0
        jnz L_4e0e9c
        push 0x57944c
        call dword ptr [bt_log]
        add esp, 0x4
        push 0x1
        push 0x363
        call dword ptr [locale_get_string]
        add esp, 0x4
        jmp L_4e0ee4
    L_4e0e9c:
        cmp eax, 0x5792d8
        jnz L_4e0eed
        push 0x579404
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test eax, 0x100000
        jnz L_4e0ecc
        mov edx, dword ptr [esp + 0x18]
        push 0x100000
        push esi
        push edx
        call dword ptr [fn_4e1280]
        add esp, 0xc
    L_4e0ecc:
        push 0x1
        push 0x2
        push 0x360
        mov dword ptr [esi + 0x54], 0x2
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
    L_4e0ee4:
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4e0eed:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x64], edi
        or al, 0x2
        mov dword ptr [esi], eax
        jmp L_4e0f80
    L_4e0efb:
        push ebx
        push edi
        push 0x5793d4
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4e0f80
    L_4e0f0c:
        push ebx
        push edi
        push 0x579398
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0xc
        cmp ebx, eax
        jnz L_4e0f50
        push 0x579374
        call dword ptr [bt_log]
        xor edi, edi
        push edi
        push edi
        call dword ptr [dispatch_629_set_vec3_4e2440]
        mov al, byte ptr [esi]
        add esp, 0xc
        test al, 0x8
        jnz L_4e0f80
        mov eax, dword ptr [esp + 0x18]
        push 0x8
        push esi
        push eax
        call dword ptr [fn_4e1280]
        add esp, 0xc
        jmp L_4e0f80
    L_4e0f50:
        cmp ebx, dword ptr [esi + 0xc]
        jnz L_4e0f6e
        test dword ptr [esi], 0x400000
        jnz L_4e0f80
        push 0x400000
        push esi
        push ebp
        call dword ptr [fn_4e1280]
        add esp, 0xc
        jmp L_4e0f80
    L_4e0f6e:
        cmp ebx, dword ptr [esi + 0x10]
        jnz L_4e0f80
        push 0x57934c
    L_4e0f78:
        call dword ptr [bt_log]
        add esp, 0x4
    L_4e0f80:
        mov edx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esp + 0x24]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x34]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x28]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x28]
        push ecx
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
RE_HOOK(0x4e0640, entry_1a_message_4e0640, "51 53 55 8b 6c 24 10");

// Nachrichtenfunktion des Tabelleneintrags 0xd (eingetragen in text_4e.cpp, table_entry_init_id0d_4e27a0), nur als
// Direktwert erreichbar. Ruft u. a. sample_free_by_mask_4f4590, free_entries_and_self_51b960, timer_delete,
// sound_buffer_get; Texte "Export/SSE/c1m6/c1m6initiali", "Export/SSE/c1m6/c1m6sDROP.SS"; 2 Sprungtabellen als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4e27f0
__declspec(naked) int __cdecl entry_d_message_4e27f0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                     void* /*a5*/) {
    __asm {
        sub esp, 0x54
        mov edx, dword ptr [esp + 0x64]
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x60]
        mov ebx, dword ptr [esp + 0x70]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x70]
        cmp eax, 0x935
        ja L_4e2f6c
        cmp eax, 0x935
        jz L_4e2f4f
        cmp eax, 0x915
        ja L_4e2d6e
        jz L_4e2d64
        cmp eax, 0x8
        ja L_4e2bc8
        jz L_4e2b3c
        dec eax
        jz L_4e28c4
        dec eax
        jz L_4e2867
        sub eax, 0x4
        jnz L_4e339c
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x4c], 0x0
        or ah, 0x80
        mov dword ptr [esi + 0xc], eax
        jmp L_4e339c
    L_4e2867:
        push 0x400
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        lea edi, dword ptr [esi + 0x10]
        mov ebx, 0x7
        xor ebp, ebp
    L_4e287e:
        mov eax, dword ptr [edi]
        cmp eax, ebp
        jz L_4e288f
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebp
    L_4e288f:
        add edi, 0x4
        dec ebx
        jnz L_4e287e
        mov eax, dword ptr [esi + 0x4c]
        cmp eax, ebp
        jz L_4e28a8
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x4c], ebp
    L_4e28a8:
        mov eax, dword ptr [esi + 0x48]
        cmp eax, ebp
        jz L_4e339c
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x48], ebp
        jmp L_4e339c
    L_4e28c4:
        mov ecx, 0x50
        xor eax, eax
        mov edi, esi
        rep stosd
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x400
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        mov ecx, dword ptr [esp + 0x70]
        xor ebp, ebp
        push 0x1
        push ebp
        push 0x1
        push ecx
        call dword ptr [timer_add_537610]
        lea ebx, dword ptr [esi + 0x2c]
        mov dword ptr [esi + 0x48], eax
        mov ecx, 0x7
        xor eax, eax
        mov edi, ebx
        mov dword ptr [esi + 0x4c], ebp
        rep stosd
        push 0x57a01c
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x579ffc
        mov dword ptr [esi + 0x10], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x579fe0
        mov dword ptr [esi + 0x14], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x579fc4
        mov dword ptr [esi + 0x1c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x579fa4
        mov dword ptr [esi + 0x20], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x579f84
        mov dword ptr [esi + 0x24], eax
        call dword ptr [scripted_sequence_load_51ad50]
        mov edi, dword ptr [esp + 0x98]
        mov edx, dword ptr [esi + 0x10]
        push edi
        push ebp
        push edx
        mov dword ptr [esi + 0x28], eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x3c
        mov dword ptr [ebx], eax
        lea eax, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0xf4], ebp
        push 0x3f800000
        push eax
        mov dword ptr [esi + 0xfc], ebp
        mov dword ptr [esi + 0x100], ebp
        mov dword ptr [esi + 0x104], ebp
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
        push 0x56574c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x10]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x565714
        call dword ptr [file_load_dispatch_wrapper_545d20]
        push edi
        push esi
        call dword ptr [c1m6_change_state_1_4e3560]
        call dword ptr [frame_stats_warmup]
        push esi
        call dword ptr [collect_type_22_by_34e_4e3430]
        add esp, 0x1c
        or edx, 0xffffffff
        mov dword ptr [esi + 0x118], edx
        lea eax, dword ptr [esi + 0x11c]
        mov ecx, 0x3
    L_4e2a5f:
        mov dword ptr [eax + 0xc], edx
        mov dword ptr [eax], edx
        add eax, 0x4
        dec ecx
        jnz L_4e2a5f
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56dd80
        push eax
        call dword ptr [foreach_result_488110]
        lea edi, dword ptr [eax + 0x10]
        push 0x1
        push edi
        push ebp
        push ebp
        push ebp
        call dword ptr [world_icon_add_4948e0]
        push ebp
        push 0xffffff00
        push 0x400
        push 0xf
        push ebp
        push edi
        mov dword ptr [esi + 0x120], eax
        call dword ptr [list_entry_add_4f9b40]
        push 0x1
        push 0xffffff00
        push 0x400
        push 0xf
        lea ecx, dword ptr [esp + 0x5c]
        push ebp
        push ecx
        mov dword ptr [esi + 0x12c], eax
        mov dword ptr [esp + 0x64], 0x43260000
        mov dword ptr [esp + 0x68], 0x43e68000
        mov dword ptr [esp + 0x6c], 0x0
        call dword ptr [list_entry_add_4f9b40]
        add esp, 0x4c
        mov dword ptr [esi + 0x130], eax
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        mov dword ptr [esi + 0x13c], eax
        jz L_4e2b0c
        push ebp
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4e2b0c:
        push 0x1
        push 0x2b3
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x1
        call dword ptr [dispatch_73a_then_723_4ae1c0]
        push ebp
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebp
        call dword ptr [owner_flag28_bit7_4adea0]
        add esp, 0x14
        jmp L_4e339c
    L_4e2b3c:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xf8]
        push ebp
        push esi
        fstp dword ptr [esi + 0xf8]
        call dword ptr [fn_4e35f0]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x8
        test eax, 0x80000
        jz L_4e339c
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x134]
        fst dword ptr [esi + 0x134]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4e339c
        mov edx, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x134], 0x0
        and edx, 0xfff3ffff
        mov eax, edx
        mov dword ptr [esi + 0xc], edx
        test eax, 0x100000
        jz L_4e339c
        and eax, 0xffefffff
        mov dword ptr [esi + 0xc], eax
        mov eax, dword ptr [esi + 0x138]
        push eax
        push esi
        push ebp
        call dword ptr [flag_40000_set_138_4e3e10]
        add esp, 0xc
        jmp L_4e339c
    L_4e2bc8:
        sub eax, 0x913
        jz L_4e2be3
        dec eax
        jnz L_4e339c
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e2be3:
        test ebx, ebx
        jz L_4e339c
        test dword ptr [ebx + 0x18], 0x10000
        jz L_4e2d57
        mov ecx, dword ptr [esp + 0x74]
        push 0x5690b8
        lea edi, dword ptr [ecx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e2c26
        mov eax, dword ptr [esi + 0xc]
        or al, 0x2
        mov dword ptr [esi + 0xc], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e2c26:
        push 0x56ddb8
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e2c5d
        mov edx, dword ptr [esi + 0xc]
        or edx, 0x8
        mov dword ptr [esi + 0xc], edx
        mov edx, dword ptr [esi + 0x130]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e2c5d:
        push 0x579f80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e2c94
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [esi + 0x130]
        or edx, 0x10
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e2c94:
        push 0x56dd80
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e2d34
        mov eax, dword ptr [esi + 0xc]
        test al, 0x20
        jnz L_4e2d10
        mov ecx, dword ptr [esi + 0x120]
        push ecx
        call dword ptr [list_remove_by_key_494b10]
        mov edx, dword ptr [esi + 0x12c]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        mov edx, dword ptr [esi + 0xc]
        add esp, 0x8
        or edx, 0x20
        mov dword ptr [esi + 0x108], ebx
        mov eax, edx
        mov dword ptr [esi + 0xc], edx
        test al, 0x80
        jz L_4e2cf4
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [esi + 0xf0]
        cmp ecx, edx
        jnz L_4e2cf4
        or ah, 0x2
        mov dword ptr [esi + 0xc], eax
    L_4e2cf4:
        mov edx, dword ptr [esi + 0x130]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e2d10:
        test al, 0x80
        jz L_4e2d57
        mov ecx, dword ptr [ebx + 0x10]
        mov edx, dword ptr [esi + 0xf0]
        cmp ecx, edx
        jnz L_4e2d57
        or ah, 0x2
        mov dword ptr [esi + 0xc], eax
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e2d34:
        push 0x56dd68
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e2d57
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x10c], ebx
        or eax, 0x480
        mov dword ptr [esi + 0xc], eax
    L_4e2d57:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e2d64:
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        jmp L_4e339c
    L_4e2d6e:
        add eax, 0xfffff6ea
        cmp eax, 0x16
        ja L_4e339c
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4e33ec]
        cmp ecx, 0
        je L_4e2ddf
        cmp ecx, 1
        je L_4e2df1
        cmp ecx, 2
        je L_4e2f14
        cmp ecx, 3
        je L_4e339c
        cmp ecx, 4
        je L_4e2d8b
        cmp ecx, 5
        je L_4e339c
        int 3  // Sprungtabelle 0x4e33d4 (6 Einträge), ecx vorher geprüft
    L_4e2d8b:
        mov esi, dword ptr [esi + 0x30]
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x24]
        rep stosd
        xor ecx, ecx
        cmp esi, ecx
        jz L_4e339c
        mov dword ptr [esp + 0x24], edx
        mov edx, dword ptr [esp + 0x74]
        lea eax, dword ptr [esp + 0x24]
        push edx
        push eax
        push ecx
        push ebp
        push 0xf4
        mov dword ptr [esp + 0x3c], esi
        mov dword ptr [esp + 0x44], ecx
        mov dword ptr [esp + 0x40], ecx
        mov dword ptr [esp + 0x48], 0x11
        mov dword ptr [esp + 0x54], ebx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4e339c
    L_4e2ddf:
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e339c
    L_4e2df1:
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4e2e12
        mov eax, dword ptr [eax + 0x10]
        mov ecx, dword ptr [esi + 0xf0]
        cmp eax, ecx
        jnz L_4e2e12
        or dword ptr [esi + 0xc], 0x10000
    L_4e2e12:
        mov eax, dword ptr [esi + 0xc]
        test al, 0x4
        jnz L_4e339c
        test eax, 0x400000
        jnz L_4e339c
        xor ebx, ebx
        mov ebp, 0x1f4
    L_4e2e2f:
        test ebx, ebx
        jnz L_4e339c
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edi, dword ptr [eax + ebp*1]
        test edi, edi
        jz L_4e2ea2
        mov ecx, dword ptr [edi + 0x40]
        push ecx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4e2ea2
        mov edx, dword ptr [esp + 0x74]
        mov ecx, dword ptr [eax + 0x10]
        cmp edx, ecx
        jz L_4e2ea2
        mov eax, dword ptr [eax + 0xcc]
        push ebx
        push ebx
        push 0x21c
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4e2ea2
        xor edx, edx
        lea ecx, dword ptr [edi + 0x88]
    L_4e2e80:
        test ebx, ebx
        jnz L_4e2ea2
        mov eax, dword ptr [ecx]
        cmp eax, 0xba
        jl L_4e2e99
        cmp eax, 0xbb
        jg L_4e2e99
        mov ebx, 0x1
    L_4e2e99:
        inc edx
        add ecx, 0x4
        cmp edx, 0x1
        jbe L_4e2e80
    L_4e2ea2:
        add ebp, 0x4
        cmp ebp, 0x20c
        jc L_4e2e2f
        test ebx, ebx
        jnz L_4e339c
        mov ebx, dword ptr [esi + 0xc]
        mov edi, dword ptr [esp + 0x68]
        push 0x579f68
        or ebx, 0x400000
        push esi
        push edi
        mov dword ptr [esi + 0xc], ebx
        call dword ptr [flag_40000_set_138_4e3e10]
        mov ecx, dword ptr [esi + 0x12c]
        push ecx
        call dword ptr [list_entry_set_flag20_4f9c70]
        mov edx, dword ptr [esi + 0x12c]
        push 0x1
        push edx
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x18
        push 0x1
        push 0x2b9
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push edi
        push 0x8
        push esi
        call dword ptr [c1m6_change_state_4e3580]
        add esp, 0x14
        jmp L_4e339c
    L_4e2f14:
        cmp ebx, 0x10
        jnz L_4e339c
        test byte ptr [esi + 0xc], 0x4
        jnz L_4e339c
        call dword ptr [global_5b7e90_field_94_4f0290]
        push eax
        call dword ptr [slot_default_b0_4b1680]
        mov edx, dword ptr [esi + 0xc]
        mov eax, dword ptr [esi + 0x130]
        or edx, 0x4
        push eax
        mov dword ptr [esi + 0xc], edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x8
        jmp L_4e339c
    L_4e2f4f:
        mov ecx, dword ptr [esi + 0x13c]
        push ecx
        call dword ptr [table_entry_flag4_set_4f2d00]
        push ebp
        push 0x11
        push esi
        call dword ptr [c1m6_change_state_4e3580]
        add esp, 0x10
        jmp L_4e339c
    L_4e2f6c:
        cmp eax, 0xc13
        ja L_4e336c
        jz L_4e32f1
        add eax, 0xfffff6c7
        cmp eax, 0x7
        ja L_4e339c
        cmp eax, 0
        je L_4e2f92
        cmp eax, 1
        je L_4e2fa1
        cmp eax, 2
        je L_4e3005
        cmp eax, 3
        je L_4e3124
        cmp eax, 4
        je L_4e3281
        cmp eax, 5
        je L_4e32d8
        cmp eax, 6
        je L_4e32bd
        cmp eax, 7
        je L_4e32cb
        int 3  // Sprungtabelle 0x4e3404 (8 Einträge), eax vorher geprüft
    L_4e2f92:
        push esi
        push ebp
        call dword ptr [clear_flag200000_4e3e60]
        add esp, 0x8
        jmp L_4e339c
    L_4e2fa1:
        mov eax, dword ptr [esi + 0xdc]
        xor ebp, ebp
        test eax, eax
        jbe L_4e339c
        lea ebx, dword ptr [esi + 0x50]
    L_4e2fb4:
        mov edx, dword ptr [ebx]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4e2ff2
        mov eax, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x344
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x342
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4e2ff2:
        mov eax, dword ptr [esi + 0xdc]
        inc ebp
        add ebx, 0x4
        cmp ebp, eax
        jc L_4e2fb4
        jmp L_4e339c
    L_4e3005:
        mov eax, dword ptr [esi + 0xe0]
        xor ebp, ebp
        test eax, eax
        jbe L_4e3060
        lea ebx, dword ptr [esi + 0x64]
    L_4e3014:
        mov edx, dword ptr [ebx]
        push edx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_4e3052
        mov eax, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x344
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [edi + 0xcc]
        push 0x0
        push 0x0
        push 0x342
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4e3052:
        mov eax, dword ptr [esi + 0xe0]
        inc ebp
        add ebx, 0x4
        cmp ebp, eax
        jc L_4e3014
    L_4e3060:
        push 0x0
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
        test esi, esi
        jz L_4e339c
        mov ebx, 0x22
    L_4e3092:
        mov eax, dword ptr [esi + 0x1c]
        cmp eax, 0x13
        jz L_4e309f
        cmp eax, 0x10
        jnz L_4e30b5
    L_4e309f:
        push 0x0
        push esi
        push 0x114
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_4e30b5:
        cmp dword ptr [esi + 0x1c], ebx
        jnz L_4e310b
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x34e
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        cmp eax, 0x1
        jz L_4e30f3
        mov eax, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x34e
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4e310b
    L_4e30f3:
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x35c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4e310b:
        push esi
        push edi
        call dword ptr [list_next]
        mov esi, eax
        add esp, 0x8
        test esi, esi
        jnz L_4e3092
        jmp L_4e339c
    L_4e3124:
        xor ebp, ebp
        push ebp
        push 0x56107c
        push 0x124
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ebx, eax
        mov eax, dword ptr [esi + 0xe4]
        add esp, 0x10
        cmp eax, ebp
        mov dword ptr [esp + 0x14], ebp
        jbe L_4e339c
        lea edx, dword ptr [esi + 0xa0]
        mov dword ptr [esp + 0x10], edx
    L_4e315d:
        mov eax, dword ptr [esp + 0x10]
        mov ecx, dword ptr [eax]
        push ecx
        call dword ptr [send_11a_49ad60]
        mov edi, eax
        add esp, 0x4
        cmp edi, ebp
        jz L_4e325a
        mov edx, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x344
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x342
        push eax
        call dword ptr [input_dispatch]
        lea eax, dword ptr [edi + 0x20]
        mov ecx, eax
        fld dword ptr [esi + 0xfc]
        mov edx, dword ptr [ecx]
        mov dword ptr [esp + 0x4c], edx
        mov edx, dword ptr [ecx + 0x4]
        mov dword ptr [esp + 0x50], edx
        mov ecx, dword ptr [ecx + 0x8]
        mov dword ptr [esp + 0x58], 0x0
        mov dword ptr [esp + 0x54], ecx
        mov ecx, 0x1
        mov dword ptr [esp + 0x5c], 0x0
        mov dword ptr [esp + 0x60], 0x0
        mov dword ptr [esp + 0x7c], ecx
        mov dword ptr [esp + 0x80], ebp
        mov edx, dword ptr [ebx + 0x8]
        mov dword ptr [esp + 0x6c], ecx
        mov dword ptr [esp + 0x48], edx
        mov dword ptr [esp + 0x44], 0x19
        mov dword ptr [esp + 0x64], ebp
        fsub dword ptr [eax]
        lea eax, dword ptr [esp + 0x38]
        push eax
        fstp dword ptr [esp + 0x3c]
        fld dword ptr [esi + 0x100]
        fsub dword ptr [edi + 0x24]
        fstp dword ptr [esp + 0x40]
        fld dword ptr [esi + 0x104]
        fsub dword ptr [edi + 0x28]
        fstp dword ptr [esp + 0x44]
        call dword ptr [vec3_normalize_53ca50]
        mov ecx, dword ptr [esp + 0x3c]
        mov edx, dword ptr [esp + 0x40]
        mov eax, dword ptr [esp + 0x44]
        add esp, 0x24
        mov dword ptr [esp + 0x50], ecx
        lea ecx, dword ptr [esp + 0x24]
        push ebp
        push ecx
        push 0x113
        mov dword ptr [esp + 0x60], edx
        fstp st
        mov dword ptr [esp + 0x64], eax
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4e325a:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esi + 0xe4]
        inc eax
        add edx, 0x4
        cmp eax, ecx
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], edx
        jc L_4e315d
        jmp L_4e339c
    L_4e3281:
        test ebx, ebx
        jnz L_4e3293
        mov edx, dword ptr [edx + 0x10]
        mov dword ptr [esi + 0xe8], edx
        jmp L_4e339c
    L_4e3293:
        cmp ebx, 0x1
        jnz L_4e32a6
        mov eax, dword ptr [edx + 0x10]
        mov dword ptr [esi + 0xec], eax
        jmp L_4e339c
    L_4e32a6:
        cmp ebx, 0x2
        jnz L_4e339c
        mov ecx, dword ptr [edx + 0x10]
        mov dword ptr [esi + 0xf0], ecx
        jmp L_4e339c
    L_4e32bd:
        mov eax, dword ptr [esi + 0xe8]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x54
        ret
    L_4e32cb:
        mov eax, dword ptr [esi + 0xc]
        or al, 0x1
        mov dword ptr [esi + 0xc], eax
        jmp L_4e339c
    L_4e32d8:
        push 0x579ef0
        push esi
        push ebp
        call dword ptr [flag_40000_set_138_4e3e10]
        add esp, 0xc
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4e339c
    L_4e32f1:
        cmp ebx, dword ptr [esi + 0x14]
        jnz L_4e3314
        push 0x0
        push 0x0
        push 0x940
        push ebp
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x30], 0x0
        jmp L_4e339c
    L_4e3314:
        cmp ebx, dword ptr [esi + 0x1c]
        jnz L_4e3328
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        mov eax, dword ptr [esi + 0xc]
        or al, 0x40
        mov dword ptr [esi + 0xc], eax
        jmp L_4e339c
    L_4e3328:
        cmp ebx, dword ptr [esi + 0x20]
        jnz L_4e333d
        mov eax, dword ptr [esi + 0xc]
        or ah, 0x1
        mov dword ptr [esi + 0xc], eax
        call dword ptr [dispatch_723_if_marked_4a7270]
        jmp L_4e339c
    L_4e333d:
        cmp ebx, dword ptr [esi + 0x24]
        jnz L_4e335c
        mov edx, dword ptr [esi + 0x13c]
        push edx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x4
        or ah, 0x10
        mov dword ptr [esi + 0xc], eax
        jmp L_4e339c
    L_4e335c:
        cmp ebx, dword ptr [esi + 0x28]
        jnz L_4e339c
        mov eax, dword ptr [esi + 0xc]
        or ah, 0x40
        mov dword ptr [esi + 0xc], eax
        jmp L_4e339c
    L_4e336c:
        cmp eax, 0x1413
        jz L_4e339c
        cmp eax, 0x1717
        jnz L_4e339c
        cmp edx, 0x579ed8
        jnz L_4e3387
        call dword ptr [camera_control_end_4f1bc0]
    L_4e3387:
        mov eax, dword ptr [esi + 0xc]
        mov dword ptr [esi + 0x134], 0x0
        or eax, 0x80000
        mov dword ptr [esi + 0xc], eax
    L_4e339c:
        mov ecx, dword ptr [esp + 0x70]
        mov edx, dword ptr [esp + 0x74]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x84]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x78]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x78]
        push eax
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
RE_HOOK(0x4e27f0, entry_d_message_4e27f0, "83 ec 54 8b 54 24 64");

// Nachrichtenfunktion des Tabelleneintrags 0x1b (eingetragen in text_4e.cpp, table_entry_init_id1b_4e3e80), nur als
// Direktwert erreichbar. Ruft u. a. timer_add_537610, scripted_sequence_load_51ad50, sub_402450,
// file_load_dispatch_wrapper_545d20; Texte "Export/SSE/c3m6/c3m6_Drop.SS", "Export/SSE/c3m6/c3m6_ss1.SSE"; 3
// Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen
// die Exe verglichen).
// FUNCTION: STTA 0x4e3ee0
__declspec(naked) int __cdecl entry_1b_message_4e3ee0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x50
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x5c]
        mov ebx, dword ptr [esp + 0x68]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov edi, dword ptr [esp + 0x74]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x6c]
        cmp eax, 0x919
        ja L_4e496e
        cmp eax, 0x919
        jz L_4e4960
        cmp eax, 0x913
        ja L_4e48e8
        jz L_4e478e
        dec eax
        cmp eax, 0x7
        ja L_4e4e32
        cmp eax, 0
        je L_4e3f35
        cmp eax, 1
        je L_4e4230
        cmp eax, 2
        je L_4e4e32
        cmp eax, 3
        je L_4e4e32
        cmp eax, 4
        je L_4e4e32
        cmp eax, 5
        je L_4e4749
        cmp eax, 6
        je L_4e4e32
        cmp eax, 7
        je L_4e42ac
        int 3  // Sprungtabelle 0x4e4e68 (8 Einträge), eax vorher geprüft
    L_4e3f35:
        mov ecx, 0xaa
        xor eax, eax
        mov edi, esi
        mov ebp, 0x1
        rep stosd
        mov ecx, dword ptr [esp + 0x64]
        xor ebx, ebx
        push ebp
        push ebx
        push ebp
        push ecx
        call dword ptr [timer_add_537610]
        push 0x57a41c
        mov dword ptr [esi + 0x8], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57a3fc
        mov dword ptr [esi + 0x130], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57a3dc
        mov dword ptr [esi + 0x134], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57a3bc
        mov dword ptr [esi + 0x138], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57a39c
        mov dword ptr [esi + 0x13c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        add esp, 0x24
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x140], eax
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x10]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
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
        mov dword ptr [esi + 0x1a0], ebp
        push ebx
        push 0x15
        push 0x135
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x1bc], eax
        mov dword ptr [esi + 0x1c0], eax
        push ebx
        push 0xd
        push 0x135
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x1c4], eax
        push ebx
        push 0x19
        push 0x135
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x1c8], eax
        mov dword ptr [esi + 0x1a8], ebp
        mov dword ptr [esi + 0x1ac], ebx
        push ebx
        push ebx
        mov dword ptr [esi + 0x188], ebx
        push 0x134
        mov dword ptr [esi + 0x1c], ebx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x18c], eax
        mov dword ptr [esi + 0x234], ebx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c3ec]
        fstp dword ptr [esi + 0x230]
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        or edi, 0xffffffff
        fild dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x2a4], ebx
        mov dword ptr [esi + 0x29c], ebx
        mov dword ptr [esi + 0x24c], 0xbf800000
        mov dword ptr [esi + 0x244], edi
        fmul dword ptr ds:[0x55c4ac]
        mov dword ptr [esi + 0x180], edi
        lea eax, dword ptr [esi + 0x1d0]
        mov ecx, 0x5
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esi + 0x2a0]
    L_4e414b:
        mov dword ptr [eax - 0x78], ebx
        mov dword ptr [eax], edi
        add eax, 0x4
        dec ecx
        jnz L_4e414b
        xor ecx, ecx
        mov dword ptr [esi + 0x16c], ecx
        mov dword ptr [esi + 0x170], ecx
        mov dword ptr [esi + 0x174], ecx
        mov dword ptr [esi + 0x178], ecx
        mov dword ptr [esi + 0x17c], ecx
        mov dword ptr [esi + 0x18], ebx
        mov dword ptr [esi + 0x20], ebx
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x1000000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0xd1
        call dword ptr [sound_effect_load_4f42d0]
        push 0xd0
        call dword ptr [sound_effect_load_4f42d0]
        push ebx
        call dword ptr [sound_stream_play_4f5260]
        mov edx, dword ptr [esi + 0x130]
        push ebx
        push ebx
        push edx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x144], eax
        call dword ptr [frame_stats_warmup]
        call dword ptr [renderer_table]
        push 0xffafafaf
        call dword ptr [eax + 0xd0]
        push 0x57a394
        mov byte ptr [esi + 0x294], 0xaf
        call dword ptr [foreach_others_cb4d4c10_4e5290]
        push ebx
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebx
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebx
        call dword ptr [dispatch_739_then_723_4ae140]
        call dword ptr [computer_units_15_dispatch_360_4e5310]
        push esi
        call dword ptr [spawn_12_objects_4e4ed0]
        push esi
        call dword ptr [spawn_type_19_pair_4e5190]
        lea eax, dword ptr [esi + 0x268]
        push eax
        call dword ptr [lighting_sprites_load_4fbaf0]
        add esp, 0x40
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        push esi
        mov dword ptr [esi + 0x1e4], ebx
        call dword ptr [c3m6_create_dome_4e5370]
        add esp, 0x4
        jmp L_4e4e32
    L_4e4230:
        push 0x1000000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        mov eax, dword ptr [esi + 0x1b0]
        xor ebx, ebx
        cmp eax, ebx
        jz L_4e4257
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_4e4257:
        lea ecx, dword ptr [esi + 0x268]
        push ecx
        call dword ptr [strike_stop_4fbf20]
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [view_node_release_535950]
        add esp, 0x8
        lea edi, dword ptr [esi + 0x130]
        mov ebp, 0x5
    L_4e4279:
        mov eax, dword ptr [edi]
        cmp eax, ebx
        jz L_4e428a
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], ebx
    L_4e428a:
        add edi, 0x4
        dec ebp
        jnz L_4e4279
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebx
        jz L_4e4e32
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebx
        jmp L_4e4e32
    L_4e42ac:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x18]
        fstp dword ptr [esi + 0x18]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x1c]
        mov eax, dword ptr [esi + 0x218]
        xor ebx, ebx
        cmp eax, ebx
        fstp dword ptr [esi + 0x1c]
        jz L_4e42d7
        push esi
        call dword ptr [pulse_field134_by_cos_4e5470]
        add esp, 0x4
    L_4e42d7:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x29c]
        fstp dword ptr [esi + 0x29c]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x2a4]
        fstp dword ptr [esi + 0x2a4]
        fld dword ptr [esi + 0x29c]
        fcomp dword ptr ds:[0x55c3f4]
        fnstsw ax
        test ah, 0x41
        jnz L_4e4321
        lea eax, dword ptr [esi + 0x268]
        push eax
        call dword ptr [strike_stop_4fbf20]
        add esp, 0x4
        mov dword ptr [esi + 0x29c], ebx
    L_4e4321:
        fld dword ptr [esi + 0x2a4]
        fcomp dword ptr [esi + 0x2a0]
        fnstsw ax
        test ah, 0x41
        jnz L_4e436e
        lea ecx, dword ptr [esi + 0x268]
        push ecx
        call dword ptr [effect_spawn_near_camera_4fbcc0]
        add esp, 0x4
        mov dword ptr [esi + 0x2a4], ebx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c30c]
        fstp dword ptr [esi + 0x2a0]
    L_4e436e:
        lea edx, dword ptr [esi + 0x268]
        push edx
        call dword ptr [pulse_color_4fbfb0]
        add esp, 0x4
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x33
        idiv ecx
        test edx, edx
        jnz L_4e439d
        lea edx, dword ptr [esi + 0x23c]
        push edx
        call dword ptr [sound_random_near_player_4fea60]
        add esp, 0x4
    L_4e439d:
        mov eax, dword ptr [esi + 0x20]
        dec eax
        cmp eax, 0x4
        ja L_4e4e32
        cmp eax, 0
        je L_4e43b1
        cmp eax, 1
        je L_4e43cc
        cmp eax, 2
        je L_4e46ff
        cmp eax, 3
        je L_4e4715
        cmp eax, 4
        je L_4e4744
        int 3  // Sprungtabelle 0x4e4e88 (5 Einträge), eax vorher geprüft
    L_4e43b1:
        mov dword ptr [esi + 0x20], 0x2
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x1c
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0x4
        jmp L_4e4e32
    L_4e43cc:
        cmp dword ptr [esi + 0x1ac], ebx
        jnz L_4e4e32
        cmp dword ptr [esi + 0x1bc], ebx
        jbe L_4e43f1
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x234]
        fstp dword ptr [esi + 0x234]
    L_4e43f1:
        fld dword ptr [esi + 0x234]
        fcomp dword ptr [esi + 0x230]
        fnstsw ax
        test ah, 0x41
        jnz L_4e45ce
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        mov ecx, dword ptr [eax]
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x34], eax
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c47c]
        fstp dword ptr [esp + 0x10]
        mov edi, dword ptr [esp + 0x10]
        push edi
        call dword ptr [fpu_cos]
        fstp dword ptr [esp + 0x18]
        push edi
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x20]
        add esp, 0x8
        mov dword ptr [esp + 0x1c], 0x0
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x64
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr ds:[0x55c52c]
        fmul dword ptr [esp + 0x14]
        fstp dword ptr [esp + 0x14]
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
        fld dword ptr [esp + 0x2c]
        fadd dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x1c], 0x42f00000
        fstp dword ptr [esp + 0x14]
        fld dword ptr [esp + 0x30]
        fadd dword ptr [esp + 0x18]
        fstp dword ptr [esp + 0x18]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4e44e0
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4e44e0:
        jz L_4e44fd
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x14]
        jmp L_4e4516
    L_4e44fd:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x14]
    L_4e4516:
        fadd dword ptr ds:[0x55c4c4]
        fstp dword ptr [esp + 0x20]
        call dword ptr [crt_rand_54e0bf]
        and eax, 0x80000001
        jns L_4e4531
        dec eax
        or eax, 0xfffffffe
        inc eax
    L_4e4531:
        jz L_4e454e
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fadd dword ptr [esp + 0x18]
        jmp L_4e4567
    L_4e454e:
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xa
        idiv ecx
        mov dword ptr [esp + 0x10], edx
        fild dword ptr [esp + 0x10]
        fsubr dword ptr [esp + 0x18]
    L_4e4567:
        fadd dword ptr ds:[0x55c4c4]
        lea edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x28], 0x0
        push edx
        fstp dword ptr [esp + 0x28]
        call dword ptr [height_raise_z_4fc030]
        lea ecx, dword ptr [esp + 0x24]
        lea eax, dword ptr [esp + 0x18]
        push ecx
        push eax
        mov eax, dword ptr [esp + 0x70]
        push ebx
        push eax
        push 0x7b
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x18
        mov dword ptr [esi + 0x238], eax
        mov dword ptr [esi + 0x234], ebx
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x10], eax
        fild dword ptr [esp + 0x10]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3ec]
        fadd dword ptr ds:[0x55c310]
        fstp dword ptr [esi + 0x230]
    L_4e45ce:
        cmp dword ptr [esi + 0x1a8], ebx
        jnz L_4e4675
        push 0x57a394
        call dword ptr [foreach_others_cb4d4c70_4e52d0]
        mov eax, dword ptr [esi + 0x224]
        add esp, 0x4
        or edi, 0xffffffff
        cmp eax, ebx
        jl L_4e4603
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x224], edi
    L_4e4603:
        mov ecx, dword ptr [esi + 0x218]
        mov ebp, 0x1
        add ecx, 0x18
        mov dword ptr [esi + 0x21c], ebp
        push ecx
        push 0xd1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        cmp eax, edi
        jz L_4e4637
        mov edx, dword ptr [esp + 0x64]
        push edx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
    L_4e4637:
        mov eax, dword ptr [esi + 0x1bc]
        push ebx
        cmp eax, ebx
        push ebx
        jbe L_4e465a
        mov eax, dword ptr [esi + 0x138]
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x14c], eax
        jmp L_4e466f
    L_4e465a:
        mov ecx, dword ptr [esi + 0x13c]
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0xc
        mov dword ptr [esi + 0x150], eax
    L_4e466f:
        mov dword ptr [esi + 0x1ac], ebp
    L_4e4675:
        fld dword ptr [esi + 0x18]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4e4e32
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xc
        idiv ecx
        lea edx, dword ptr [edx + edx*2]
        lea eax, dword ptr [edx*4 + 0x57a070]
        mov ecx, dword ptr [edx*4 + 0x57a070]
        mov dword ptr [esp + 0x2c], ecx
        mov edx, dword ptr [eax + 0x4]
        mov dword ptr [esp + 0x30], edx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x34], eax
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0xc
        idiv ecx
        mov edi, dword ptr [esi + edx*4 + 0x1e8]
        mov edx, dword ptr [edi + 0x10]
        push edx
        call dword ptr [send_11a_dispatch_21c_49ad80]
        add esp, 0x4
        test eax, eax
        jnz L_4e46f7
        mov ecx, dword ptr [edi + 0xcc]
        lea eax, dword ptr [esp + 0x2c]
        push ebx
        push eax
        push 0x266
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4e46f7:
        mov dword ptr [esi + 0x18], ebx
        jmp L_4e4e32
    L_4e46ff:
        mov edx, dword ptr [esp + 0x64]
        push ebx
        push ebx
        push 0x2
        push edx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_4e4e32
    L_4e4715:
        push ebx
        push 0x2
    L_4e4718:
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [global_5b7e90_field_77c_4f2580]
        test eax, eax
        jle L_4e4e32
        mov dword ptr [esi + 0x20], 0x2
        jmp L_4e4e32
    L_4e4744:
        push ebx
        push 0x1
        jmp L_4e4718
    L_4e4749:
        push 0x57a1f0
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr [esi + 0x134]
        xor ebx, ebx
        push ebx
        mov ebp, 0x1
        push ebx
        push eax
        mov dword ptr [esi + 0x16c], ebp
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x14
        mov dword ptr [esi + 0x148], eax
        mov dword ptr [esi + 0x15c], ebp
        mov dword ptr [esi + 0x1b0], ebx
        jmp L_4e4e32
    L_4e478e:
        xor ebx, ebx
        cmp edi, ebx
        jz L_4e4e32
        mov ecx, dword ptr [esp + 0x74]
        mov ebp, 0x1
        test dword ptr [ecx + 0x18], 0x10000
        jz L_4e48de
        mov edx, dword ptr [esp + 0x70]
        push 0x574734
        lea edi, dword ptr [edx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4e47ef
        push 0x574730
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4e47ef
        push 0x57a390
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e48de
    L_4e47ef:
        cmp dword ptr [esi + 0x1a0], 0x2
        jnz L_4e48de
        cmp dword ptr [esi + 0x168], ebx
        jnz L_4e48de
        mov eax, dword ptr [esi + 0x1e0]
        mov dword ptr [esi + 0x168], ebp
        push eax
        call dword ptr [list_remove_by_key_494b10]
        mov eax, dword ptr [esp + 0x68]
        lea ecx, dword ptr [esp + 0x30]
        lea edx, dword ptr [esp + 0x70]
        push ecx
        push edx
        push 0x57513c
        push eax
        push esi
        mov dword ptr [esp + 0x44], 0xbf800000
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x84], 0x44844666
        mov dword ptr [esp + 0x88], 0x42db6666
        mov dword ptr [esp + 0x8c], 0x4268cccd
        call dword ptr [units_follow_path_points_4e4fe0]
        mov edx, dword ptr [esi + 0x1e8]
        lea ecx, dword ptr [esp + 0x84]
        mov dword ptr [esp + 0x84], 0x4487f99a
        mov dword ptr [esp + 0x88], 0x42d9999a
        mov dword ptr [esp + 0x8c], 0x4268cccd
        mov eax, dword ptr [edx + 0xcc]
        push ebx
        push ecx
        push 0x266
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x1e8]
        mov eax, dword ptr [esi + 0x140]
        push ebx
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push eax
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x34
        mov dword ptr [esi + 0x154], eax
        mov dword ptr [esi + 0x184], 0x41d00000
        mov dword ptr [esi + 0x1ac], ebp
    L_4e48de:
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4e48e8:
        sub eax, 0x914
        jz L_4e491e
        dec eax
        jz L_4e490b
        dec eax
        jnz L_4e4e32
        push 0x56dd54
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e4e32
    L_4e490b:
        mov dword ptr [esi + 0x20], 0x1
        mov dword ptr [esi + 0x18], 0x0
        jmp L_4e4e32
    L_4e491e:
        mov ecx, dword ptr [esp + 0x74]
        test dword ptr [ecx + 0x18], 0x10000
        jz L_4e4953
        mov edx, dword ptr [esp + 0x70]
        push 0x574730
        add edx, 0x44
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e4953
        cmp dword ptr [esi + 0x1a0], 0x2
        jnz L_4e4953
        dec dword ptr [esi + 0x1cc]
    L_4e4953:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x50
        ret
    L_4e4960:
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x1b8], eax
        jmp L_4e4e32
    L_4e496e:
        cmp eax, 0x93b
        ja L_4e4d00
        jz L_4e4ceb
        add eax, 0xfffff6e4
        cmp eax, 0x1d
        ja L_4e4e32
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4e4eb0]
        cmp ecx, 0
        je L_4e4b27
        cmp ecx, 1
        je L_4e499c
        cmp ecx, 2
        je L_4e4ac4
        cmp ecx, 3
        je L_4e4a55
        cmp ecx, 4
        je L_4e4e32
        int 3  // Sprungtabelle 0x4e4e9c (5 Einträge), ecx vorher geprüft
    L_4e499c:
        push 0x57a35c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x1bc]
        xor ebx, ebx
        add esp, 0x4
        mov ebp, 0x1
        cmp eax, ebx
        mov dword ptr [esi + 0x1b4], ebp
        ja L_4e49d0
        cmp dword ptr [esi + 0x1c4], ebx
        ja L_4e49d0
        cmp dword ptr [esi + 0x1c8], ebx
        jbe L_4e4a4b
    L_4e49d0:
        call dword ptr [global_5b7e90_field_77c_4f2580]
        test eax, eax
        jnz L_4e49e9
        mov dword ptr [esi + 0x1a8], ebx
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        jmp L_4e4e32
    L_4e49e9:
        cmp dword ptr [esi + 0x1bc], ebx
        jbe L_4e4a18
        mov edx, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x20], 0x4
        mov dword ptr [esi + 0x1b8], edx
        call dword ptr [global_5b7e90_field_77c_4f2580]
        cmp eax, ebp
        jl L_4e4a11
        push 0x372
        jmp L_4e4a3d
    L_4e4a11:
        push 0x371
        jmp L_4e4a3d
    L_4e4a18:
        mov eax, dword ptr [esi + 0x18]
        mov dword ptr [esi + 0x20], 0x4
        mov dword ptr [esi + 0x1b8], eax
        call dword ptr [global_5b7e90_field_77c_4f2580]
        cmp eax, ebp
        jl L_4e4a38
        push 0x372
        jmp L_4e4a3d
    L_4e4a38:
        push 0x373
    L_4e4a3d:
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
    L_4e4a4b:
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        jmp L_4e4e32
    L_4e4a55:
        mov eax, dword ptr [esi + 0x1b4]
        mov ecx, dword ptr [esi + 0x1b8]
        mov ebp, 0x1
        mov dword ptr [esi + 0x18], ecx
        cmp eax, ebp
        jnz L_4e4e32
        xor ebx, ebx
        mov dword ptr [esi + 0x1b4], ebx
        call dword ptr [global_5b7e90_field_77c_4f2580]
        test eax, eax
        jnz L_4e4a8e
        mov dword ptr [esi + 0x1a4], 0x42700000
        jmp L_4e4a98
    L_4e4a8e:
        mov dword ptr [esi + 0x1a4], 0x42f00000
    L_4e4a98:
        mov edx, dword ptr [esi + 0x1a4]
        push 0xffff0000
        push ebp
        push ebx
        push ebx
        push edx
        call dword ptr [set_view_params_4f9ce0]
        push ebp
        call dword ptr [send_b28_then_b1e_4f9eb0]
        add esp, 0x18
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        jmp L_4e4e32
    L_4e4ac4:
        mov esi, dword ptr [esi + 0x144]
        xor ebx, ebx
        cmp esi, ebx
        jz L_4e4e32
        mov edx, dword ptr [esp + 0x70]
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x38]
        rep stosd
        mov eax, dword ptr [esp + 0x70]
        mov ecx, dword ptr [esp + 0x74]
        mov dword ptr [esp + 0x38], eax
        lea eax, dword ptr [esp + 0x38]
        push edx
        push eax
        mov eax, dword ptr [esp + 0x6c]
        push ebx
        push eax
        push 0xf4
        mov dword ptr [esp + 0x50], esi
        mov dword ptr [esp + 0x58], ebx
        mov dword ptr [esp + 0x54], ebx
        mov dword ptr [esp + 0x5c], 0x11
        mov dword ptr [esp + 0x68], ecx
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4e4e32
    L_4e4b27:
        mov eax, dword ptr [esp + 0x74]
        xor ebx, ebx
        cmp eax, 0x19
        mov ebp, 0x1
        jnz L_4e4b42
        dec dword ptr [esi + 0x1c8]
        jmp L_4e4bf6
    L_4e4b42:
        cmp eax, 0x15
        jnz L_4e4ba6
        mov eax, dword ptr [esi + 0x1bc]
        cmp eax, ebx
        jbe L_4e4b58
        dec eax
        mov dword ptr [esi + 0x1bc], eax
    L_4e4b58:
        mov eax, dword ptr [esi + 0x1bc]
        cmp eax, ebx
        jnz L_4e4b87
        lea ecx, dword ptr [esi + 0x2c]
        push 0x57a340
        push ecx
        call dword ptr [crt_sprintf]
        push ebp
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebp
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebp
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x14
        jmp L_4e4bf6
    L_4e4b87:
        cmp eax, ebp
        jnz L_4e4b9e
        lea edx, dword ptr [esi + 0x2c]
        push 0x57a324
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0x8
        jmp L_4e4bf6
    L_4e4b9e:
        push eax
        push 0x57a304
        jmp L_4e4bea
    L_4e4ba6:
        cmp eax, 0xd
        jnz L_4e4bf6
        mov eax, dword ptr [esi + 0x1c4]
        dec eax
        mov dword ptr [esi + 0x1c4], eax
        jnz L_4e4bcd
        lea ecx, dword ptr [esi + 0x2c]
        push 0x57a2e8
        push ecx
        call dword ptr [crt_sprintf]
        add esp, 0x8
        jmp L_4e4bf6
    L_4e4bcd:
        cmp eax, ebp
        jnz L_4e4be4
        lea edx, dword ptr [esi + 0x2c]
        push 0x57a2cc
        push edx
        call dword ptr [crt_sprintf]
        add esp, 0x8
        jmp L_4e4bf6
    L_4e4be4:
        push eax
        push 0x57a2ac
    L_4e4bea:
        lea eax, dword ptr [esi + 0x2c]
        push eax
        call dword ptr [crt_sprintf]
        add esp, 0xc
    L_4e4bf6:
        cmp dword ptr [esi + 0x1a0], ebp
        jnz L_4e4e32
        cmp dword ptr [esi + 0x1bc], ebx
        jnz L_4e4e32
        cmp dword ptr [esi + 0x1c4], ebx
        jnz L_4e4e32
        call dword ptr [send_b1e_via_5b7efc_4f9db0]
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        push ebp
        push 0x36c
        mov dword ptr [esi + 0x1a0], 0x2
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x1c
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0xc
        push 0x57a208
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x574730
        push ecx
        call dword ptr [foreach_result_488110]
        add eax, 0x10
        push ebp
        push eax
        push ebx
        push ebx
        push ebx
        call dword ptr [world_icon_add_4948e0]
        push 0x57a394
        mov dword ptr [esi + 0x1e0], eax
        call dword ptr [foreach_others_cb4d4c70_4e52d0]
        mov eax, dword ptr [esi + 0x224]
        add esp, 0x28
        or edi, 0xffffffff
        cmp eax, ebx
        jl L_4e4cae
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x224], edi
    L_4e4cae:
        mov edx, dword ptr [esi + 0x218]
        mov dword ptr [esi + 0x21c], ebp
        add edx, 0x18
        push edx
        push 0xd1
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        cmp eax, edi
        jz L_4e4cdd
        mov ecx, dword ptr [esp + 0x64]
        push ecx
        push eax
        call dword ptr [sound_set_entry_value_4f5410]
        add esp, 0x8
    L_4e4cdd:
        push esi
        call dword ptr [clear_and_flag40_4e5580]
        add esp, 0x4
        jmp L_4e4e32
    L_4e4ceb:
        push 0x57a220
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        jmp L_4e4d21
    L_4e4d00:
        cmp eax, 0xc13
        jz L_4e4d7b
        cmp eax, 0x1413
        jz L_4e4d52
        cmp eax, 0x1717
        jnz L_4e4e32
        mov ebx, dword ptr [esp + 0x70]
        mov edi, dword ptr [esp + 0x74]
    L_4e4d21:
        push ebx
        push edi
        push 0x57a268
        call dword ptr [bt_log]
        add esp, 0xc
        cmp ebx, 0x57a220
        jnz L_4e4e32
        mov dword ptr [esi + 0x20], 0x5
        mov dword ptr [esi + 0x1a0], 0x3
        jmp L_4e4e32
    L_4e4d52:
        push edi
        push ebx
        push 0x57a238
        call dword ptr [bt_log]
        add esp, 0xc
        cmp edi, 0xd1
        jnz L_4e4e32
        push esi
        call dword ptr [clear_and_flag40_4e5580]
        add esp, 0x4
        jmp L_4e4e32
    L_4e4d7b:
        cmp edi, dword ptr [esi + 0x130]
        jnz L_4e4db8
        push 0x1
        push 0x36b
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x1388
        push ebp
        mov dword ptr [esi + 0x144], ebx
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x18
        mov dword ptr [esi + 0x1b0], eax
        jmp L_4e4e32
    L_4e4db8:
        cmp edi, dword ptr [esi + 0x134]
        jnz L_4e4dfa
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x7
        call dword ptr [sound_stream_play_4f5260]
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        mov ebp, 0x1
        push 0xffff0000
        xor ebx, ebx
        push ebp
        push ebx
        push ebx
        push 0x44160000
        call dword ptr [set_view_params_4f9ce0]
        push ebp
        call dword ptr [send_b28_then_b1e_4f9eb0]
        add esp, 0x1c
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        jmp L_4e4e32
    L_4e4dfa:
        cmp edi, dword ptr [esi + 0x138]
        jnz L_4e4e10
        mov dword ptr [esi + 0x20], 0x4
        push 0x371
        jmp L_4e4e24
    L_4e4e10:
        cmp edi, dword ptr [esi + 0x13c]
        jnz L_4e4e32
        mov dword ptr [esi + 0x20], 0x4
        push 0x373
    L_4e4e24:
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
    L_4e4e32:
        mov eax, dword ptr [esp + 0x6c]
        mov ecx, dword ptr [esp + 0x70]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x80]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x74]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0x74]
        push edx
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
RE_HOOK(0x4e3ee0, entry_1b_message_4e3ee0, "83 ec 50 53 55 8b 6c 24 5c");

// Nachrichtenfunktion des Tabelleneintrags 0x1c (eingetragen in text_4e.cpp, table_entry_init_id1c_4e55a0), nur als
// Direktwert erreichbar. Ruft u. a. sample_free_by_mask_4f4590, sound_stream_close_all_4f5230,
// free_entries_and_self_51b960, node_move_children_and_requeue_53f1f0; Texte "Export/SSE/C3M7/C3m7_init.SS",
// "Export/SSE/C3M7/C3m7_Intro.S"; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4e5600
__declspec(naked) int __cdecl entry_1c_message_4e5600(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0xc
        push ebx
        push ebp
        push esi
        mov esi, dword ptr [esp + 0x1c]
        mov ebp, dword ptr [esp + 0x28]
        push edi
        mov eax, dword ptr [esi + 0x2c]
        mov edi, dword ptr [esp + 0x30]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x28]
        cmp eax, 0x91c
        ja L_4e5e8b
        cmp eax, 0x91c
        jz L_4e5e61
        cmp eax, 0x913
        ja L_4e5d8a
        jz L_4e5b1b
        cmp eax, 0x8
        ja L_4e5af9
        jz L_4e58a4
        dec eax
        jz L_4e570e
        dec eax
        jnz L_4e62cb
        push 0x2000000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea esi, dword ptr [ebx + 0x15c]
        mov edi, 0x6
    L_4e567e:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4e5693
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_4e5693:
        add esi, 0x4
        dec edi
        jnz L_4e567e
        lea esi, dword ptr [ebx + 0x2b0]
        mov edi, 0x3
    L_4e56a4:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_4e56b3
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_4e56b3:
        add esi, 0x4
        dec edi
        jnz L_4e56a4
        call dword ptr [send_122_49ab00]
        lea edi, dword ptr [ebx + 0x1f0]
        mov ebp, eax
        push edi
        call dword ptr [list_first]
        add esp, 0x4
        test eax, eax
        jz L_4e56f0
    L_4e56d3:
        mov esi, dword ptr [eax + 0x8]
        push eax
        push ebp
        call dword ptr [list_move_back_14_497300]
        push esi
        call dword ptr [spw_object_free_53f970]
        push edi
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jnz L_4e56d3
    L_4e56f0:
        mov eax, dword ptr [ebx]
        test eax, eax
        jz L_4e62cb
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx], 0x0
        jmp L_4e62cb
    L_4e570e:
        xor ebp, ebp
        push 0x1
        mov ecx, 0xb5
        xor eax, eax
        mov edi, ebx
        push ebp
        push 0x1
        push esi
        rep stosd
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx], eax
        lea edi, dword ptr [ebx + 0x174]
        mov ecx, 0x6
        xor eax, eax
        rep stosd
        push 0x57a6b0
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57a690
        mov dword ptr [ebx + 0x15c], eax
        call dword ptr [scripted_sequence_load_51ad50]
        push 0x57a670
        mov dword ptr [ebx + 0x160], eax
        call dword ptr [scripted_sequence_load_51ad50]
        mov dword ptr [ebx + 0x168], eax
        lea edi, dword ptr [ebx + 0x34]
        mov ecx, 0x6
        xor eax, eax
        mov dword ptr [ebx + 0x18c], ebp
        add esp, 0x1c
        rep stosd
        lea eax, dword ptr [ebx + 0x190]
        mov ecx, 0x6
        or edx, 0xffffffff
    L_4e578a:
        mov dword ptr [eax + 0x38], edx
        mov dword ptr [eax], edx
        add eax, 0x4
        dec ecx
        jnz L_4e578a
        xor ecx, ecx
        mov dword ptr [ebx + 0x2b0], ecx
        mov dword ptr [ebx + 0x2b4], ecx
        mov dword ptr [ebx + 0x2b8], ecx
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x2100000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0x2b5
        call dword ptr [sound_effect_load_4f42d0]
        lea edx, dword ptr [ebx + 0x1f0]
        push edx
        call dword ptr [list_init]
        mov dword ptr [ebx + 0x2a4], 0x6
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x28], eax
        push ebx
        fild dword ptr [esp + 0x2c]
        mov dword ptr [ebx + 0x200], ebp
        mov dword ptr [ebx + 0x2a0], 0x42340000
        fmul dword ptr ds:[0x55c4ac]
        fadd st, st
        fadd dword ptr ds:[0x55c340]
        fstp dword ptr [ebx + 0x1fc]
        call dword ptr [computer_collect_types_22_0d_4e63c0]
        push ebx
        call dword ptr [create_teleporter_effect_4e64d0]
        push ebx
        call dword ptr [count_type_c4_to_2a8_4e6910]
        call dword ptr [send_b24_then_b1f_0_4f9e40]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x24
        cmp eax, ebp
        mov dword ptr [ebx + 0x158], eax
        jz L_4e5850
        push 0x1
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4e5850:
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        call dword ptr [frame_stats_warmup]
        push ebp
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebp
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebp
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebp
        call dword ptr [dispatch_73b_then_723_4ae160]
        push ebp
        call dword ptr [dispatch_738_then_723_4ae120]
        push ebp
        call dword ptr [dispatch_739_then_723_4ae140]
        mov ecx, dword ptr [ebx + 0x160]
        push ebp
        push ebp
        push ecx
        mov dword ptr [ebx + 0x18c], 0x1
        call dword ptr [table_instance_new_1f_51ba50]
        add esp, 0x24
        mov dword ptr [ebx + 0x178], eax
        jmp L_4e62cb
    L_4e58a4:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x24]
        fstp dword ptr [ebx + 0x24]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x200]
        fstp dword ptr [ebx + 0x200]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x2a0]
        fstp dword ptr [ebx + 0x2a0]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x28]
        mov eax, dword ptr [ebx + 0x2b0]
        test eax, eax
        fstp dword ptr [ebx + 0x28]
        jz L_4e58ef
        push ebx
        call dword ptr [timers_pulse_4e6980]
        add esp, 0x4
    L_4e58ef:
        mov eax, dword ptr [ebx + 0x1a8]
        mov esi, 0x2
        sub eax, esi
        jnz L_4e5907
        push ebx
        call dword ptr [check_units_set_state5_4e6360]
        add esp, 0x4
    L_4e5907:
        mov eax, dword ptr [ebx + 0x2c]
        dec eax
        cmp eax, 0x4
        ja L_4e62cb
        cmp eax, 0
        je L_4e591b
        cmp eax, 1
        je L_4e594a
        cmp eax, 2
        je L_4e62cb
        cmp eax, 3
        je L_4e5abf
        cmp eax, 4
        je L_4e5add
        int 3  // Sprungtabelle 0x4e6300 (5 Einträge), eax vorher geprüft
    L_4e591b:
        fld dword ptr [ebx + 0x24]
        fcomp dword ptr ds:[0x55c344]
        fnstsw ax
        test ah, 0x41
        jnz L_4e62cb
        push 0x57a568
        mov dword ptr [ebx + 0x2c], esi
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        jmp L_4e62cb
    L_4e594a:
        lea edi, dword ptr [ebx + 0x258]
        lea esi, dword ptr [ebx + 0x240]
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x10], esi
        mov dword ptr [esp + 0x18], 0x6
    L_4e5966:
        mov edx, dword ptr [esi]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4e5a0b
        push 0x0
        push 0x10240c8
        push 0x10000
        add eax, 0x20
        push 0x42c80000
        push eax
        call dword ptr [grid_visit_collect_4f1610]
        add esp, 0x14
        cmp eax, 0x1
        jnz L_4e5a0b
        fld dword ptr [ebx + 0x2a0]
        fcomp dword ptr ds:[0x55c564]
        fnstsw ax
        test ah, 0x41
        jnz L_4e5a0b
        mov dword ptr [esi], 0xffffffff
        mov dword ptr [ebx + 0x2a0], 0x0
        mov ebp, 0x3
    L_4e59c3:
        mov eax, dword ptr [edi]
        push eax
        call dword ptr [send_11a_49ad60]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_4e5a01
        mov ecx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x344
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0xcc]
        push 0x0
        push 0x0
        push 0x342
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
    L_4e5a01:
        add edi, 0x4
        dec ebp
        jnz L_4e59c3
        mov esi, dword ptr [esp + 0x10]
    L_4e5a0b:
        mov edi, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x18]
        add esi, 0x4
        add edi, 0xc
        dec eax
        mov dword ptr [esp + 0x10], esi
        mov dword ptr [esp + 0x14], edi
        mov dword ptr [esp + 0x18], eax
        jnz L_4e5966
        fld dword ptr [ebx + 0x200]
        fcomp dword ptr [ebx + 0x1fc]
        fnstsw ax
        test ah, 0x41
        jnz L_4e62cb
        call dword ptr [crt_rand_54e0bf]
        cdq
        mov ecx, 0x3
        idiv ecx
        sub edx, 0x0
        jz L_4e5a77
        dec edx
        jz L_4e5a69
        dec edx
        jnz L_4e5a8b
        lea edx, dword ptr [ebx + 0x204]
        push edx
        push 0x2b4
        jmp L_4e5a83
    L_4e5a69:
        lea eax, dword ptr [ebx + 0x204]
        push eax
        push 0x2b3
        jmp L_4e5a83
    L_4e5a77:
        lea ecx, dword ptr [ebx + 0x204]
        push ecx
        push 0x2b2
    L_4e5a83:
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
    L_4e5a8b:
        call dword ptr [crt_rand_54e0bf]
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [ebx + 0x200], 0x0
        fild dword ptr [esp + 0x18]
        fmul dword ptr ds:[0x55c4ac]
        fmul dword ptr ds:[0x55c3b0]
        fadd dword ptr ds:[0x55c340]
        fstp dword ptr [ebx + 0x1fc]
        jmp L_4e62cb
    L_4e5abf:
        push 0x0
        push esi
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [ebx + 0x2c], esi
        jmp L_4e62cb
    L_4e5add:
        push 0x0
        push 0x1
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_4e62cb
    L_4e5af9:
        cmp eax, 0x73c
        jnz L_4e62cb
        cmp edi, 0xc4
        jnz L_4e62cb
        mov dword ptr [ebx + 0x2ac], ebp
        jmp L_4e62cb
    L_4e5b1b:
        test edi, edi
        jz L_4e62cb
        mov eax, dword ptr [edi + 0x18]
        mov ebp, 0x1
        test eax, 0x10000
        jz L_4e5d80
        mov edx, dword ptr [esp + 0x2c]
        push 0x56ddb8
        lea esi, dword ptr [edx + 0x44]
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e5bd7
        mov eax, dword ptr [ebx + 0x3c]
        test eax, eax
        jnz L_4e5d80
        push 0x57a580
        mov dword ptr [ebx + 0x3c], ebp
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x57a668
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x10
        test eax, eax
        jz L_4e5d80
        add eax, 0x10
        push ebp
        push 0xffff0000
        push 0x400
        mov ecx, dword ptr [eax]
        push 0x9
        mov dword ptr [esp + 0x38], ecx
        lea ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [eax + 0x4]
        push 0x0
        mov dword ptr [esp + 0x40], edx
        push ecx
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esp + 0x48], eax
        call dword ptr [list_entry_add_4f9b40]
        push ebp
        push 0x9
        mov dword ptr [ebx + 0x1e0], eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x20
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4e5bd7:
        push 0x56dd80
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e5ccc
        mov eax, dword ptr [ebx + 0x40]
        test eax, eax
        jnz L_4e5d80
        mov eax, dword ptr [ebx + 0x18c]
        test eax, eax
        jnz L_4e5d80
        push 0x56dd6c
        call dword ptr [bt_log]
        mov edx, dword ptr [ebx + 0x168]
        push 0x0
        push 0x0
        push edx
        mov dword ptr [ebx + 0x40], ebp
        mov dword ptr [ebx + 0x18c], ebp
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [ebx + 0x180], eax
        call dword ptr [global_5b7f18_get]
        add eax, 0x18
        push eax
        push 0x2b4
        call dword ptr [sound_play_slot_plain_4f4870]
        mov eax, dword ptr [ebx + 0x238]
        mov ecx, dword ptr [ebx + 0x230]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [ebx + 0x238]
        mov eax, dword ptr [ebx + 0x230]
        push 0x3f800000
        push ebp
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        add esp, 0x40
        mov dword ptr [ebx + 0x1a8], ebp
        push ebp
        push 0x376
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x57a660
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x10
        test eax, eax
        jz L_4e5d80
        push 0x0
        push eax
        push 0x317
        call dword ptr [send_126_computer_49ac80]
        add esp, 0xc
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4e5ccc:
        push 0x57a668
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e5d0f
        mov eax, dword ptr [ebx + 0x48]
        test eax, eax
        jnz L_4e5d80
        push 0x57a64c
        call dword ptr [bt_log]
        mov edx, dword ptr [ebx + 0x1e0]
        mov dword ptr [ebx + 0x48], ebp
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x8
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4e5d0f:
        push 0x56ddcc
        push esi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e5d80
        cmp dword ptr [ebx + 0x1a8], 0x2
        jnz L_4e5d80
        push 0x0
        push 0x0
        push 0x11b
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_4e5d80
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [eax + 0x8]
        cmp ecx, edx
        jnz L_4e5d80
        lea edx, dword ptr [edi + 0x20]
        mov dword ptr [ebx + 0x1e4], edi
        push edx
        push 0x146
        call dword ptr [sound_play_slot_plain_4f4870]
        push ebx
        call dword ptr [spw_reset_obj1e8_4e66e0]
        mov eax, dword ptr [edi + 0xcc]
        push 0x0
        push ebp
        push 0x243
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x1c
    L_4e5d80:
        mov eax, ebp
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4e5d8a:
        add eax, 0xfffff6ec
        cmp eax, 0x6
        ja L_4e62cb
        cmp eax, 0
        je L_4e6251
        cmp eax, 1
        je L_4e62cb
        cmp eax, 2
        je L_4e5d9f
        cmp eax, 3
        je L_4e62cb
        cmp eax, 4
        je L_4e62cb
        cmp eax, 5
        je L_4e5dae
        cmp eax, 6
        je L_4e5dbf
        int 3  // Sprungtabelle 0x4e6314 (7 Einträge), eax vorher geprüft
    L_4e5d9f:
        push 0x56dd54
        call dword ptr [bt_log]
        jmp L_4e62c8
    L_4e5dae:
        mov ecx, dword ptr [ebx + 0x1a8]
        mov dword ptr [ebx + 0x1ac], ecx
        jmp L_4e62cb
    L_4e5dbf:
        push ebp
        push 0x57a628
        call dword ptr [bt_log]
        push ebp
        call dword ptr [send_11a_49ad60]
        lea edi, dword ptr [eax + 0xe8]
        push edi
        call dword ptr [list_first]
        add esp, 0x10
        test eax, eax
        jz L_4e5e01
        mov esi, 0xc4
    L_4e5de8:
        cmp dword ptr [eax + 0x1c], esi
        jnz L_4e5df3
        dec dword ptr [ebx + 0x2a8]
    L_4e5df3:
        push eax
        push edi
        call dword ptr [list_next]
        add esp, 0x8
        test eax, eax
        jnz L_4e5de8
    L_4e5e01:
        mov edx, dword ptr [ebx + 0x2a8]
        push edx
        push 0x57a614
        call dword ptr [bt_log]
        mov edi, dword ptr [ebx + 0x2a4]
        mov eax, 0x6
        sub eax, edi
        push eax
        push 0x57a600
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x2a8]
        add esp, 0x10
        cmp eax, 0x6
        jnc L_4e62cb
        mov dword ptr [ebx + 0x2c], 0x4
        mov dword ptr [ebx + 0x2ac], ebp
    L_4e5e49:
        push 0x37b
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        jmp L_4e62cb
    L_4e5e61:
        xor eax, eax
        lea ecx, dword ptr [ebx + 0x240]
    L_4e5e69:
        cmp ebp, dword ptr [ecx]
        jz L_4e5e7b
        inc eax
        add ecx, 0x4
        cmp eax, 0x6
        jl L_4e5e69
        jmp L_4e62cb
    L_4e5e7b:
        mov dword ptr [ebx + eax*4 + 0x240], 0xffffffff
        jmp L_4e62cb
    L_4e5e8b:
        cmp eax, 0x93b
        ja L_4e623c
        jz L_4e61ab
        add eax, 0xfffff6d7
        cmp eax, 0x11
        ja L_4e62cb
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_4e6344]
        cmp ecx, 0
        je L_4e5eb9
        cmp ecx, 1
        je L_4e5f7c
        cmp ecx, 2
        je L_4e5efb
        cmp ecx, 3
        je L_4e6135
        cmp ecx, 4
        je L_4e62cb
        int 3  // Sprungtabelle 0x4e6330 (5 Einträge), ecx vorher geprüft
    L_4e5eb9:
        push 0x57a5cc
        call dword ptr [bt_log]
        mov edx, dword ptr [ebx + 0x1a8]
        push ebx
        mov dword ptr [ebx + 0x4c], 0x1
        mov dword ptr [ebx + 0x1ac], edx
        call dword ptr [dispatch_637_161d_at_5b7f18_4e6a10]
        push 0x37c
        mov dword ptr [ebx + 0x2c], 0x4
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x10
        jmp L_4e62cb
    L_4e5efb:
        mov eax, dword ptr [ebx + 0x1ac]
        mov edx, dword ptr [ebx + 0x2a8]
        mov ecx, dword ptr [ebx + 0x1b4]
        mov dword ptr [ebx + 0x1a8], eax
        mov eax, dword ptr [ebx + 0x2a4]
        mov dword ptr [ebx + 0x24], ecx
        cmp edx, eax
        jnc L_4e5f3a
        mov eax, dword ptr [ebx + 0x2ac]
        push eax
        call dword ptr [unit_send_263_clear_flags_4f3a40]
        push ebx
        call dword ptr [count_type_c4_to_2a8_4e6910]
        add esp, 0x8
        jmp L_4e62cb
    L_4e5f3a:
        cmp dword ptr [ebx + 0x4c], 0x1
        jnz L_4e62cb
        push 0xff289cff
        push 0x1
        push 0x0
        push 0x0
        push 0x44340000
        mov dword ptr [ebx + 0x4c], 0x0
        mov dword ptr [ebx + 0x1b0], 0x44340000
        call dword ptr [set_view_params_4f9ce0]
        add esp, 0x14
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        jmp L_4e62cb
    L_4e5f7c:
        mov eax, dword ptr [esp + 0x2c]
        xor ebp, ebp
        cmp eax, 0xc4
        jnz L_4e6046
        mov eax, dword ptr [esp + 0x30]
        test eax, eax
        jz L_4e6046
        mov ecx, eax
        push ecx
        push 0x2f4
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        mov esi, 0x57a4d8
        lea edi, dword ptr [ebx + 0x190]
    L_4e5fb4:
        mov edx, dword ptr [esp + 0x30]
        push edx
        push esi
        call dword ptr [vec3_dist_sq_53c960]
        fcomp dword ptr ds:[0x55c52c]
        add esp, 0x8
        fnstsw ax
        test ah, 0x41
        jz L_4e6030
        mov ebp, dword ptr [ebx + 0x2a4]
        mov edx, dword ptr [ebx + 0x2a8]
        dec ebp
        dec edx
        mov dword ptr [ebx + 0x2a4], ebp
        mov dword ptr [ebx + 0x2a8], edx
        mov eax, dword ptr [edi]
        mov ebp, 0x1
        push eax
        call dword ptr [list_remove_by_key_494b10]
        xor ecx, ecx
        add esp, 0x4
        mov dword ptr [esi], ecx
        mov dword ptr [esi + 0x4], ecx
        mov dword ptr [esi + 0x8], ecx
        mov eax, dword ptr [ebx + 0x2a4]
        cmp eax, ecx
        jz L_4e6098
        cmp eax, ebp
        jnz L_4e60f4
        push ebp
        push 0x37a
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4e6030:
        add esi, 0xc
        add edi, 0x4
        cmp esi, 0x57a520
        jc L_4e5fb4
        test ebp, ebp
        jnz L_4e604c
    L_4e6046:
        dec dword ptr [ebx + 0x2a8]
    L_4e604c:
        mov ecx, dword ptr [ebx + 0x2a8]
        push ecx
        push 0x57a614
        call dword ptr [bt_log]
        mov ebp, dword ptr [ebx + 0x2a4]
        mov edx, 0x6
        sub edx, ebp
        push edx
        push 0x57a600
        call dword ptr [bt_log]
        mov eax, dword ptr [ebx + 0x2a8]
        mov ecx, dword ptr [ebx + 0x2a4]
        add esp, 0x10
        cmp eax, ecx
        jnc L_4e62cb
        mov dword ptr [ebx + 0x2c], 0x4
        jmp L_4e5e49
    L_4e6098:
        mov ecx, dword ptr [ebx + 0x158]
        mov dword ptr [ebx + 0x1a8], 0x2
        push ecx
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov edx, dword ptr [ebx + 0x1e0]
        push edx
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x8
        mov dword ptr [ebx + 0x44], 0x1
        push 0x57a598
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push 0x1
        push 0x377
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4e604c
    L_4e60f4:
        push 0x379
        lea esi, dword ptr [ebx + 0x58]
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        mov eax, dword ptr [ebx + 0x2a4]
        push eax
        push 0x378
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x56dd30
        push esi
        call dword ptr [crt_sprintf]
        push 0x1
        push esi
        call dword ptr [send_72b_4add70]
        add esp, 0x1c
        jmp L_4e604c
    L_4e6135:
        xor edi, edi
        push edi
        push edi
        push 0x260
        call dword ptr [send_126_49ac20]
        add esp, 0xc
        mov dword ptr [ebx + 0x1a8], edi
        push 0x1
        push 0x375
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x1
        mov dword ptr [ebx + 0x24], edi
        mov dword ptr [ebx + 0x2c], 0x1
        call dword ptr [set_input_locked_52cfe0]
        mov ecx, dword ptr [ebx + 0x15c]
        push esi
        push edi
        push ecx
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [ebx + 0x174], eax
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        push 0xff289cff
        push 0x1
        push edi
        push edi
        push 0x45610000
        call dword ptr [set_view_params_4f9ce0]
        add esp, 0x2c
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        jmp L_4e62cb
    L_4e61ab:
        mov eax, dword ptr [ebx + 0x2a4]
        dec eax
        mov dword ptr [ebx + 0x2a4], eax
        jnz L_4e61fb
        push 0x57a598
        mov dword ptr [ebx + 0x1a8], 0x2
        mov dword ptr [ebx + 0x44], 0x1
        call dword ptr [global_5b82c8_get]
        push eax
        call dword ptr [send_1713_530c70]
        add esp, 0x8
        push 0x1
        push 0x377
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4e62cb
    L_4e61fb:
        push 0x379
        lea esi, dword ptr [ebx + 0x58]
        call dword ptr [locale_get_string]
        mov edx, dword ptr [ebx + 0x2a4]
        add esp, 0x4
        push eax
        push edx
        push 0x378
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x56dd30
        push esi
        call dword ptr [crt_sprintf]
        push 0x1
        push esi
        call dword ptr [send_72b_4add70]
        add esp, 0x1c
        jmp L_4e62cb
    L_4e623c:
        cmp eax, 0x93c
        jz L_4e62b3
        cmp eax, 0xc13
        jz L_4e625e
        cmp eax, 0x1c13
        jnz L_4e62cb
    L_4e6251:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0xc
        ret
    L_4e625e:
        mov eax, dword ptr [ebx + 0x168]
        mov dword ptr [ebx + 0x18c], 0x0
        cmp edi, eax
        jnz L_4e62cb
        mov esi, 0x57a4d8
        lea edi, dword ptr [ebx + 0x1c8]
    L_4e627d:
        push 0x1
        push esi
        push 0x0
        push 0x0
        push 0x1
        call dword ptr [world_icon_add_4948e0]
        push 0x1
        push 0x0
        push 0x0
        push 0xe
        push 0x0
        push esi
        mov dword ptr [edi - 0x38], eax
        call dword ptr [list_entry_add_4f9b40]
        mov dword ptr [edi], eax
        add esi, 0xc
        add esp, 0x2c
        add edi, 0x4
        cmp esi, 0x57a520
        jc L_4e627d
        jmp L_4e62cb
    L_4e62b3:
        lea edi, dword ptr [ebx + 0x210]
        mov ecx, 0x8
        mov esi, ebp
        push ebx
        rep movsd
        call dword ptr [c3m7_create_queen_4e6790]
    L_4e62c8:
        add esp, 0x4
    L_4e62cb:
        mov ecx, dword ptr [esp + 0x28]
        mov edx, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0x3c]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0x30]
        push edx
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x30]
        push eax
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
RE_HOOK(0x4e5600, entry_1c_message_4e5600, "83 ec 0c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x6 (eingetragen in text_4e.cpp, table_entry_init_id06_4e8d90), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, foreach_result_488110, sound_buffer_get, sound_init_block_4f4f40; Texte
// "C1M1B:_Create", "RZone"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4e8df0
__declspec(naked) int __cdecl entry_6_message_4e8df0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                     void* /*a5*/) {
    __asm {
        push ecx
        push ebx
        mov ebx, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x1c]
        mov ecx, dword ptr [esp + 0x18]
        mov eax, dword ptr [ebx + 0x2c]
        push ebp
        push esi
        push edi
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x20]
        cmp eax, 0x927
        ja L_4e934b
        cmp eax, 0x927
        jz L_4e9338
        cmp eax, 0x23d
        ja L_4e9141
        jz L_4e96dd
        dec eax
        cmp eax, 0x7
        ja L_4e96dd
        cmp eax, 0
        je L_4e8e43
        cmp eax, 1
        je L_4e900a
        cmp eax, 2
        je L_4e96dd
        cmp eax, 3
        je L_4e96dd
        cmp eax, 4
        je L_4e96dd
        cmp eax, 5
        je L_4e910f
        cmp eax, 6
        je L_4e96dd
        cmp eax, 7
        je L_4e90c0
        int 3  // Sprungtabelle 0x4e9710 (8 Einträge), eax vorher geprüft
    L_4e8e43:
        push 0x57b954
        call dword ptr [bt_log]
        mov ecx, 0x89
        xor eax, eax
        mov edi, esi
        push 0x5753e0
        rep stosd
        mov ecx, dword ptr ds:[0x5d20fc]
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0xc
        test eax, eax
        jz L_4e8e8b
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x94]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x98]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0x9c]
    L_4e8e8b:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        test eax, eax
        jz L_4e8ebe
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0xac]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0xb0]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0xb4]
    L_4e8ebe:
        mov dword ptr [esi + 0xc4], 0x0
        mov dword ptr [esi + 0xd4], 0xffffffff
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x8000000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0xb8], eax
        add esp, 0x18
        lea eax, dword ptr [esi + 0x4]
        mov ecx, 0xc
    L_4e8f04:
        mov dword ptr [eax + 0x30], 0x0
        mov dword ptr [eax], 0x0
        mov dword ptr [eax + 0x60], 0x0
        add eax, 0x4
        dec ecx
        jnz L_4e8f04
        lea edi, dword ptr [esi + 0xdc]
        mov ecx, 0x14
        or eax, 0xffffffff
        push esi
        rep stosd
        mov dword ptr [esi + 0x21c], 0xffffffff
        call dword ptr [computer_types_2a_2c_collect_4e99a0]
        push 0x57b940
        call dword ptr [bt_log]
        add esp, 0x8
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        call dword ptr [frame_stats_warmup]
        push 0x0
        push 0x2a
        push 0x135
        mov dword ptr [esi + 0xd8], 0x0
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0xd8]
        add esp, 0x10
        add ecx, eax
        push 0x0
        push 0x2b
        push 0x135
        mov dword ptr [esi + 0xd8], ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0xd8]
        add esp, 0x10
        add ecx, eax
        push 0x0
        push 0x2c
        push 0x135
        mov dword ptr [esi + 0xd8], ecx
        call dword ptr [global_5b7ec4_get]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0xd8]
        add ecx, eax
        mov dword ptr [esi + 0xd8], ecx
        mov esi, ecx
        push esi
        push 0x57b914
        call dword ptr [bt_log]
        push 0x1
        call dword ptr [owner_flag80000_set_4ae340]
        push 0x0
        call dword ptr [owner_flag28_bit7_4adea0]
        push 0x0
        call dword ptr [owner_flag28_bit8_4aded0]
        push 0x0
        call dword ptr [dispatch_737_d15_4ae0e0]
        push 0x0
        call dword ptr [dispatch_738_then_723_4ae120]
        push 0x0
        call dword ptr [dispatch_739_then_723_4ae140]
        add esp, 0x30
        jmp L_4e96dd
    L_4e900a:
        push 0x57b904
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0xd4]
        add esp, 0x4
        cmp eax, -0x1
        jz L_4e902b
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4e902b:
        mov eax, dword ptr [esi + 0xc0]
        test eax, eax
        jz L_4e903e
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
    L_4e903e:
        push 0x8000000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea edi, dword ptr [esi + 0x4]
        mov ebx, 0xc
    L_4e9058:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_4e906d
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], 0x0
    L_4e906d:
        add edi, 0x4
        dec ebx
        jnz L_4e9058
        mov eax, dword ptr [esi + 0xc8]
        cmp eax, -0x1
        jz L_4e9087
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4e9087:
        mov eax, dword ptr [esi + 0xcc]
        test eax, eax
        jz L_4e909a
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4e909a:
        mov eax, dword ptr [esi + 0xb8]
        test eax, eax
        jz L_4e96dd
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xb8], 0x0
        jmp L_4e96dd
    L_4e90c0:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0xbc]
        mov eax, dword ptr [esi]
        test ah, 0x1
        fstp dword ptr [esi + 0xbc]
        jz L_4e9100
        push 0x40000000
        push 0x3f800000
        push 0x0
        push 0x0
        push ebx
        call dword ptr [input_dispatch_1014_p4_404210]
        mov edi, dword ptr [esi]
        push esi
        and edi, 0xfffffeff
        push ebx
        mov dword ptr [esi], edi
        call dword ptr [c1m1b_launch_v_start_4e9760]
        add esp, 0x1c
    L_4e9100:
        push esi
        push ebx
        call dword ptr [c1m1b_state_step_4e9810]
        add esp, 0x8
        jmp L_4e96dd
    L_4e910f:
        push 0x1
        push 0x270
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x57b4b8
        push esi
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x10
        mov dword ptr [esi + 0xc0], 0x0
        jmp L_4e96dd
    L_4e9141:
        sub eax, 0x23e
        jz L_4e9261
        sub eax, 0x6d5
        jz L_4e916f
        sub eax, 0x7
        jnz L_4e96dd
        push ecx
        push 0x57b8dc
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4e96dd
    L_4e916f:
        mov edi, dword ptr [esp + 0x28]
        test edi, edi
        jnz L_4e9182
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4e9182:
        test dword ptr [edi + 0x18], 0x10000
        jz L_4e9256
        call dword ptr [send_11b_49adc0]
        test eax, eax
        jz L_4e9256
        mov ecx, dword ptr [edi + 0x14]
        mov edx, dword ptr [eax + 0x8]
        cmp ecx, edx
        jnz L_4e9256
        mov edx, dword ptr [esp + 0x24]
        push 0x56ddb8
        lea edi, dword ptr [edx + 0x44]
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_4e9256
        push 0x574718
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e9200
        mov eax, dword ptr [esi + 0x7c]
        test eax, eax
        jnz L_4e9256
        push 0x57b5c0
        push esi
        mov dword ptr [esi + 0x7c], 0x1
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4e9200:
        push 0x5753e0
        push edi
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4e9256
        cmp dword ptr [esi + 0xc4], 0x2
        jnz L_4e9248
        mov eax, dword ptr [esi + 0x8c]
        test eax, eax
        jnz L_4e9256
        push 0x57b518
        push esi
        mov dword ptr [esi + 0x8c], 0x1
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x8
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4e9248:
        mov eax, dword ptr [esi + 0x68]
        test eax, eax
        jnz L_4e9256
        mov dword ptr [esi + 0x68], 0x1
    L_4e9256:
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        pop ecx
        ret
    L_4e9261:
        mov eax, dword ptr [esp + 0x24]
        push eax
        call dword ptr [send_11a_49ad60]
        mov dword ptr [esp + 0x14], eax
        mov eax, dword ptr [esi + 0xd8]
        mov ecx, dword ptr [esp + 0x14]
        add esp, 0x4
        dec eax
        lea ebx, dword ptr [esi + 0xdc]
        mov dword ptr [esi + 0xd8], eax
        lea edi, dword ptr [esi + 0x130]
        mov ebp, 0x14
    L_4e9294:
        fld dword ptr [edi - 0x4]
        fcomp dword ptr [ecx + 0x20]
        fnstsw ax
        test ah, 0x40
        jz L_4e92bc
        fld dword ptr [edi]
        fcomp dword ptr [ecx + 0x24]
        fnstsw ax
        test ah, 0x40
        jz L_4e92bc
        mov ecx, dword ptr [ebx]
        push ecx
        call dword ptr [list_delete_by_key_4f9c20]
        mov ecx, dword ptr [esp + 0x14]
        add esp, 0x4
    L_4e92bc:
        add ebx, 0x4
        add edi, 0xc
        dec ebp
        jnz L_4e9294
        mov eax, dword ptr [esi + 0xd8]
        test eax, eax
        ja L_4e96dd
        mov ecx, dword ptr [esi + 0xc4]
        mov eax, 0x2
        cmp ecx, eax
        jz L_4e96dd
        push 0x57b5a8
        push esi
        mov dword ptr [esi + 0xc4], eax
        call dword ptr [set_flag1_send_1713_4e9980]
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5753e0
        push edx
    L_4e9303:
        call dword ptr [foreach_result_488110]
        push 0x1
        push 0xffff0000
        push 0x400
        push 0xf
        add eax, 0x10
        push 0x0
        push eax
        call dword ptr [list_entry_add_4f9b40]
        push 0x1
        push 0xf
        mov dword ptr [esi + 0x21c], eax
        call dword ptr [list_entry_set_flag200_4f9cb0]
        add esp, 0x30
        jmp L_4e96dd
    L_4e9338:
        push ecx
        push 0x57b8bc
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4e96dd
    L_4e934b:
        cmp eax, 0xc13
        ja L_4e954c
        jz L_4e9538
        lea edi, dword ptr [eax - 0x929]
        cmp edi, 0x12
        ja L_4e96dd
        xor eax, eax
        mov al, byte ptr [edi + re_sw_4e9744]
        cmp eax, 0
        je L_4e93b3
        cmp eax, 1
        je L_4e9468
        cmp eax, 2
        je L_4e940e
        cmp eax, 3
        je L_4e937a
        cmp eax, 4
        je L_4e96dd
        int 3  // Sprungtabelle 0x4e9730 (5 Einträge), eax vorher geprüft
    L_4e937a:
        push 0x57b4a0
        push esi
        call dword ptr [set_flag1_send_1713_4e9980]
        push 0xffff0000
        push 0x1
        push 0x0
        push 0x0
        push 0x44160000
        call dword ptr [set_view_params_4f9ce0]
        push 0x1
        call dword ptr [send_b28_then_b1e_4f9eb0]
        add esp, 0x20
        call dword ptr [send_b1d_via_5b7efc_4f9d90]
        call dword ptr [send_b23_then_b1f_1_4f9e00]
        jmp L_4e96dd
    L_4e93b3:
        push 0x57b884
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x220]
        add esp, 0x4
        sub eax, 0x0
        jz L_4e93fb
        dec eax
        jz L_4e93e8
        dec eax
        jnz L_4e96dd
        push 0x57b560
        push esi
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x8
        jmp L_4e96dd
    L_4e93e8:
        push 0x57b548
        push esi
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x8
        jmp L_4e96dd
    L_4e93fb:
        push 0x57b530
        push esi
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x8
        jmp L_4e96dd
    L_4e940e:
        mov ebp, dword ptr [esi + 0x220]
        push esi
        inc ebp
        push ebx
        mov dword ptr [esi + 0x220], ebp
        call dword ptr [c1m1b_launch_v_start_4e9760]
        mov eax, dword ptr [esi + 0xd8]
        add esp, 0x8
        test eax, eax
        ja L_4e96dd
        mov ecx, dword ptr [esi + 0xc4]
        mov eax, 0x2
        cmp ecx, eax
        jz L_4e96dd
        push 0x57b5a8
        push esi
        mov dword ptr [esi + 0xc4], eax
        call dword ptr [set_flag1_send_1713_4e9980]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x5753e0
        push ecx
        jmp L_4e9303
    L_4e9468:
        cmp ecx, 0xa7
        jz L_4e951e
        cmp ecx, 0xa8
        jz L_4e951e
        cmp ecx, 0xbe
        jz L_4e94de
        cmp ecx, 0xbf
        jz L_4e94de
        cmp ecx, 0x53
        jz L_4e949e
        cmp ecx, 0x54
        jnz L_4e96dd
    L_4e949e:
        mov eax, dword ptr [esi + 0x88]
        test eax, eax
        jnz L_4e96dd
        push 0x1
        push 0x272
        mov dword ptr [esi + 0x88], 0x1
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x57b590
        push esi
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x10
        jmp L_4e96dd
    L_4e94de:
        mov eax, dword ptr [esi + 0x84]
        test eax, eax
        jnz L_4e96dd
        mov dword ptr [esi + 0x84], 0x1
    L_4e94f6:
        push 0x1
        push 0x271
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x57b578
        push esi
        call dword ptr [set_flag1_send_1713_4e9980]
        add esp, 0x10
        jmp L_4e96dd
    L_4e951e:
        mov eax, dword ptr [esi + 0x80]
        test eax, eax
        jnz L_4e96dd
        mov dword ptr [esi + 0x80], 0x1
        jmp L_4e94f6
    L_4e9538:
        push edx
        push ecx
        push 0x57b844
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4e96dd
    L_4e954c:
        cmp eax, 0x1016
        jz L_4e96ce
        cmp eax, 0x1413
        jz L_4e96bd
        cmp eax, 0x1717
        jnz L_4e96dd
        cmp ecx, 0x57b4a0
        jnz L_4e959c
        push 0x57b818
        call dword ptr [bt_log]
        push 0x0
        push 0x0
        push 0x1770
        push ebx
        call dword ptr [timer_ms_add_e0_537530]
        add esp, 0x14
        mov dword ptr [esi + 0xc0], eax
        jmp L_4e96dd
    L_4e959c:
        cmp ecx, 0x57b4b8
        jnz L_4e95b6
        push 0x57b7ec
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e95b6:
        cmp ecx, 0x57b4d0
        jnz L_4e95d0
        push 0x57b7c0
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e95d0:
        cmp ecx, 0x57b4e8
        jnz L_4e95ea
        push 0x57b794
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e95ea:
        cmp ecx, 0x57b500
        jnz L_4e9604
        push 0x57b768
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e9604:
        cmp ecx, 0x57b518
        jnz L_4e9622
        push 0x57b73c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        or al, 0x80
        jmp L_4e96db
    L_4e9622:
        cmp ecx, 0x57b530
        jnz L_4e9631
        push 0x57b710
        jmp L_4e964d
    L_4e9631:
        cmp ecx, 0x57b548
        jnz L_4e9640
        push 0x57b6e4
        jmp L_4e964d
    L_4e9640:
        cmp ecx, 0x57b560
        jnz L_4e9661
        push 0x57b6b8
    L_4e964d:
        call dword ptr [bt_log]
        add esp, 0x4
        mov dword ptr [esi + 0xc4], 0x4
        jmp L_4e96dd
    L_4e9661:
        cmp ecx, 0x57b578
        jnz L_4e9678
        push 0x57b68c
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e9678:
        cmp ecx, 0x57b590
        jnz L_4e968f
        push 0x57b660
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e968f:
        cmp ecx, 0x57b5a8
        jnz L_4e96a6
        push 0x57b634
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e96a6:
        cmp ecx, 0x57b5c0
        jnz L_4e96dd
        push 0x57b608
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_4e96dd
    L_4e96bd:
        push edx
        push ecx
        push 0x57b5d8
        call dword ptr [bt_log]
        add esp, 0xc
        jmp L_4e96dd
    L_4e96ce:
        mov eax, dword ptr [esi]
        test ah, 0x2
        jz L_4e96dd
        and ah, 0xfd
        or ah, 0x1
    L_4e96db:
        mov dword ptr [esi], eax
    L_4e96dd:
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
RE_HOOK(0x4e8df0, entry_6_message_4e8df0, "51 53 8b 5c 24 0c");

// Nachrichtenfunktion des Tabelleneintrags 0x7 (eingetragen in text_4e.cpp, table_entry_init_id07_4e9ab0), nur als
// Direktwert erreichbar. Ruft u. a. bt_log, sample_stop_4f4c70, sample_free_by_mask_4f4590,
// sound_stream_close_all_4f5230; Texte "C1M1C:_Destroy", "C1M1C:_Create". naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4e9b10
__declspec(naked) int __cdecl entry_7_message_4e9b10(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                     void* /*a5*/) {
    __asm {
        sub esp, 0x2c
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x40]
        mov ebp, dword ptr [esp + 0x50]
        mov ebx, dword ptr [esp + 0x4c]
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x48]
        cmp eax, 0x91f
        ja L_4ea2f6
        cmp eax, 0x91f
        jz L_4ea2a5
        cmp eax, 0x918
        ja L_4ea155
        jz L_4ea14a
        cmp eax, 0x8
        ja L_4ea0af
        jz L_4e9e72
        dec eax
        jz L_4e9c14
        dec eax
        jnz L_4ea59b
        push 0x57be48
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x138]
        add esp, 0x4
        cmp eax, -0x1
        jz L_4e9b92
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4e9b92:
        push 0x10000000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        lea edi, dword ptr [esi + 0x4]
        mov ebx, 0x2
    L_4e9bac:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_4e9bc1
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [edi], 0x0
    L_4e9bc1:
        add edi, 0x4
        dec ebx
        jnz L_4e9bac
        mov eax, dword ptr [esi + 0x12c]
        cmp eax, -0x1
        jz L_4e9bdb
        push eax
        call dword ptr [list_remove_by_key_494b10]
        add esp, 0x4
    L_4e9bdb:
        mov eax, dword ptr [esi + 0x130]
        test eax, eax
        jz L_4e9bee
        push eax
        call dword ptr [list_delete_by_key_4f9c20]
        add esp, 0x4
    L_4e9bee:
        mov eax, dword ptr [esi + 0x120]
        test eax, eax
        jz L_4ea59b
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x120], 0x0
        jmp L_4ea59b
    L_4e9c14:
        push 0x57be38
        call dword ptr [bt_log]
        mov ecx, 0xda
        xor eax, eax
        mov edi, esi
        xor ebp, ebp
        rep stosd
        mov dword ptr [esi], ebp
        mov dword ptr [esi + 0x20], ebp
        mov dword ptr [esi + 0x24], ebp
        mov dword ptr [esi + 0x28], 0x3f800000
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x57be30
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0xc
        cmp eax, ebp
        jz L_4e9c64
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x38]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x3c]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0x40]
    L_4e9c64:
        mov edx, dword ptr ds:[0x5d20fc]
        push 0x5753e0
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4e9c8e
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x14]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x18]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0x1c]
    L_4e9c8e:
        mov eax, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push eax
        call dword ptr [foreach_result_488110]
        add esp, 0x8
        cmp eax, ebp
        jz L_4e9cb7
        fld dword ptr [eax + 0x10]
        fstp dword ptr [esi + 0x2c]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [esi + 0x30]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [esi + 0x34]
    L_4e9cb7:
        mov dword ptr [esp + 0x10], 0x7
        xor ebx, ebx
        lea edi, dword ptr [esi + 0x48]
    L_4e9cc4:
        cmp ebx, 0x9
        jge L_4e9d03
        lea ecx, dword ptr [ebx + 0x1]
        push ecx
        push 0x57be28
        push 0x57be20
        call dword ptr [va_format]
        mov edx, dword ptr ds:[0x5d20fc]
        push eax
        push edx
        call dword ptr [foreach_result_488110]
        add esp, 0x14
        cmp eax, ebp
        jz L_4e9d27
        fld dword ptr [eax + 0x10]
        fstp dword ptr [edi - 0x4]
        fld dword ptr [eax + 0x14]
        fstp dword ptr [edi]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [edi + 0x4]
        jmp L_4e9d27
    L_4e9d03:
        cmp eax, ebp
        jz L_4e9d27
        fld dword ptr [eax + 0x10]
        fstp dword ptr [edi - 0x4]
        fild dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x10]
        add ecx, 0x7
        fadd dword ptr [eax + 0x14]
        mov dword ptr [esp + 0x10], ecx
        fstp dword ptr [edi]
        fld dword ptr [eax + 0x18]
        fstp dword ptr [edi + 0x4]
    L_4e9d27:
        inc ebx
        add edi, 0xc
        cmp ebx, 0x12
        jl L_4e9cc4
        push 0x1
        push 0x279
        mov dword ptr [esi + 0x11c], ebp
        mov dword ptr [esi + 0x120], ebp
        mov dword ptr [esi + 0x124], ebp
        mov dword ptr [esi + 0x128], ebp
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov dword ptr [esi + 0x134], ebp
        mov dword ptr [esi + 0x138], 0xffffffff
        mov dword ptr [esi + 0x13c], ebp
        call dword ptr [sound_buffer_get]
        push eax
        call dword ptr [sound_init_block_4f4f40]
        push 0x10000000
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        mov eax, dword ptr [esp + 0x50]
        push 0x1
        push ebp
        push 0x1
        push eax
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0x120], eax
        add esp, 0x20
        lea eax, dword ptr [esi + 0x4]
        mov ecx, 0x2
    L_4e9da8:
        mov dword ptr [eax + 0x8], ebp
        mov dword ptr [eax], ebp
        add eax, 0x4
        dec ecx
        jnz L_4e9da8
        lea eax, dword ptr [esi + 0x164]
        mov ecx, 0x12
    L_4e9dbe:
        mov dword ptr [eax], ebp
        add eax, 0x1c
        dec ecx
        jnz L_4e9dbe
        push 0x57be00
        call dword ptr [scripted_sequence_load_51ad50]
        mov dword ptr [esi + 0x8], eax
        call dword ptr [frame_stats_warmup]
        push esi
        mov dword ptr [esi + 0x140], 0x6
        call dword ptr [c1m1c_create_in_game_units_4ea7d0]
        push esi
        call dword ptr [c1m1c_find_special_units_4ea7f0]
        push esi
        call dword ptr [c1m1c_init_event_icons_4ea8b0]
        push esi
        call dword ptr [field130_reset_4ea8d0]
        mov ecx, dword ptr ds:[0x5d20fc]
        push 0x56ddcc
        push ecx
        call dword ptr [foreach_result_488110]
        add esp, 0x1c
        cmp eax, ebp
        mov dword ptr [esi + 0x364], eax
        jz L_4e9e24
        push ebp
        push 0x1
        push eax
        call dword ptr [table_add_entry_4f2a80]
        add esp, 0xc
    L_4e9e24:
        push ebp
        call dword ptr [owner_flag28_bit7_4adea0]
        push ebp
        call dword ptr [owner_flag28_bit8_4aded0]
        push ebp
        call dword ptr [dispatch_737_d15_4ae0e0]
        push ebp
        call dword ptr [dispatch_738_then_723_4ae120]
        push 0x1
        call dword ptr [dispatch_739_then_723_4ae140]
        call dword ptr [owner_flag3054_set4_4ae560]
        push 0x3f000000
        push 0x1
        call dword ptr [send_1213_to_5b7ffc_52cf50]
        push esi
        mov dword ptr [esi + 0x148], ebp
        call dword ptr [computer_units_1c_scale_4eae80]
        add esp, 0x20
        call dword ptr [dispatch_723_if_marked_4a7270]
        call dword ptr [sound_stream_close_then_play_field_74_4f2330]
        jmp L_4ea59b
    L_4e9e72:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x124]
        test byte ptr [esi], 0x1
        fstp dword ptr [esi + 0x124]
        jnz L_4e9f48
        call dword ptr [global_5b7e84_get]
        test eax, eax
        jz L_4e9f48
        xor ebx, ebx
        mov ebp, 0x1f4
        jmp L_4e9ea6
    L_4e9ea2:
        mov edi, dword ptr [esp + 0x40]
    L_4e9ea6:
        test ebx, ebx
        jnz L_4e9f48
        call dword ptr [global_5b7e90_field_94_4f0290]
        mov edi, dword ptr [eax + ebp*1]
        test edi, edi
        jz L_4e9f0c
        mov edx, dword ptr [edi + 0x40]
        push edx
        call dword ptr [send_11a_49ad60]
        add esp, 0x4
        test eax, eax
        jz L_4e9f0c
        mov edx, dword ptr [eax + 0x10]
        xor ecx, ecx
        lea eax, dword ptr [esi + 0x15c]
    L_4e9ed5:
        cmp dword ptr [eax], edx
        jz L_4e9f0c
        inc ecx
        add eax, 0x1c
        cmp ecx, 0x12
        jl L_4e9ed5
        xor edx, edx
        lea ecx, dword ptr [edi + 0x88]
    L_4e9eea:
        test ebx, ebx
        jnz L_4e9f0c
        mov eax, dword ptr [ecx]
        cmp eax, 0xba
        jl L_4e9f03
        cmp eax, 0xbb
        jg L_4e9f03
        mov ebx, 0x1
    L_4e9f03:
        inc edx
        add ecx, 0x4
        cmp edx, 0x1
        jle L_4e9eea
    L_4e9f0c:
        add ebp, 0x4
        cmp ebp, 0x20c
        jl L_4e9ea2
        test ebx, ebx
        jnz L_4e9f44
        push 0x2b0
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0x8
        push ebx
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4e9f44:
        mov edi, dword ptr [esp + 0x40]
    L_4e9f48:
        mov eax, dword ptr [esi]
        test al, 0x1
        jz L_4e9fea
        test eax, 0x800000
        jz L_4e9fea
        test eax, 0x1000000
        jz L_4e9fea
        mov ecx, dword ptr [esi + 0x128]
        cmp ecx, 0x4
        jz L_4e9fea
        cmp ecx, 0x5
        jz L_4e9fea
        test ah, 0x4
        jnz L_4e9f91
        push 0x57ba78
        or ah, 0x4
        push esi
        push edi
        mov dword ptr [esi], eax
        call dword ptr [set_flag1000_4ea8e0]
        add esp, 0xc
    L_4e9f91:
        push 0x1
        call dword ptr [owner_flag28_bit7_4adea0]
        call dword ptr [rzone_foreach_others_4d4c70_4f0510]
        call dword ptr [global_5b861c_init_4f0570]
        lea eax, dword ptr [esi + 0x2c]
        push eax
        call dword ptr [list_entry_add_flags_400_4f78f0]
        mov ecx, dword ptr [esi + 0x364]
        push ecx
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov edx, dword ptr [esi + 0x364]
        push edx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x10
        mov dword ptr [esi + 0x128], 0x4
        push 0x1
        push 0x4
        push 0x277
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
    L_4e9fea:
        mov ecx, dword ptr [esi]
        test ecx, 0x400000
        jz L_4ea026
        fld dword ptr [esi + 0x124]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4ea026
        test ch, 0x10
        jnz L_4ea026
        and ecx, 0xffbfffff
        push 0x57ba48
        or ch, 0x1
        push esi
        push edi
        mov dword ptr [esi], ecx
        call dword ptr [set_flag1000_4ea8e0]
        add esp, 0xc
    L_4ea026:
        test dword ptr [esi], 0x800000
        jnz L_4ea038
        push esi
        push edi
        call dword ptr [c1m1c_units_touched_4ea910]
        add esp, 0x8
    L_4ea038:
        mov eax, dword ptr [esi]
        test ah, 0x20
        jz L_4ea07b
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x134]
        fst dword ptr [esi + 0x134]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_4ea07b
        push 0x57bde0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        and ah, 0xcf
        mov dword ptr [esi + 0x134], 0x0
        mov dword ptr [esi], eax
    L_4ea07b:
        call dword ptr [global_5b859c_addr]
        test eax, eax
        jz L_4ea0a0
        test byte ptr [eax], 0x1
        jz L_4ea0a0
        fld dword ptr [eax + 0x60]
        fcomp dword ptr [eax + 0x64]
        fnstsw ax
        test ah, 0x1
        jnz L_4ea09b
        call dword ptr [camera_control_end_4f1bc0]
    L_4ea09b:
        call dword ptr [camera_control_update_4f1c20]
    L_4ea0a0:
        push esi
        push edi
        call dword ptr [mission_update_4ea5d0]
        add esp, 0x8
        jmp L_4ea59b
    L_4ea0af:
        cmp eax, 0x913
        jnz L_4ea59b
        push 0x0
        push 0x0
        push 0x71d
        call dword ptr [global_5b7f08_thunk_4a71c0]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov edi, eax
        test ebp, ebp
        jnz L_4ea0e4
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x2c
        ret
    L_4ea0e4:
        test dword ptr [ebp + 0x18], 0x10000
        jz L_4ea59b
        call dword ptr [send_11b_49adc0]
        test eax, eax
        jz L_4ea13b
        mov ecx, dword ptr [ebp + 0x14]
        mov edx, dword ptr [eax + 0x8]
        cmp ecx, edx
        jnz L_4ea13b
        mov edx, dword ptr [ebp + 0x10]
        mov eax, dword ptr [esi + 0x13c]
        cmp edx, eax
        jz L_4ea13b
        lea eax, dword ptr [ebx + 0x44]
        push 0x5605a4
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_4ea13b
        cmp dword ptr [ebp + 0x10], edi
        jnz L_4ea13b
        mov eax, dword ptr [esi]
        test eax, 0x100000
        jz L_4ea13b
        or eax, 0x200000
        mov dword ptr [esi], eax
    L_4ea13b:
        push ebx
        push ebp
        call dword ptr [zone_wall_mark_by_5b861c_4f0410]
        add esp, 0x8
        jmp L_4ea59b
    L_4ea14a:
        or dword ptr [esi], 0x800000
        jmp L_4ea59b
    L_4ea155:
        sub eax, 0x91a
        jz L_4ea284
        sub eax, 0x2
        jz L_4ea1b4
        dec eax
        jnz L_4ea59b
        push ebx
        push 0x57bdbc
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test al, 0x9
        jnz L_4ea59b
        push 0x57b9d0
        or al, 0x8
        push esi
        push edi
        mov dword ptr [esi], eax
        call dword ptr [set_flag1000_4ea8e0]
        add esp, 0xc
        push 0x1
        push 0x27a
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        add esp, 0x8
        jmp L_4ea59b
    L_4ea1b4:
        mov ecx, dword ptr [esp + 0x4c]
        xor ebp, ebp
        push ecx
        push 0x57bd98
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test al, 0x5
        jnz L_4ea1e5
        mov edx, dword ptr [esp + 0x40]
        push 0x57b9b8
        or al, 0x4
        push esi
        push edx
        mov dword ptr [esi], eax
        call dword ptr [set_flag1000_4ea8e0]
        add esp, 0xc
    L_4ea1e5:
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
        jz L_4ea25e
    L_4ea20e:
        test ebp, ebp
        jnz L_4ea59b
        cmp dword ptr [edi + 0x1c], 0x1c
        jnz L_4ea246
        mov eax, dword ptr [esp + 0x4c]
        mov ecx, dword ptr [edi + 0x10]
        cmp ecx, eax
        jz L_4ea246
        mov ecx, dword ptr [edi + 0xcc]
        push ebp
        push ebp
        push 0x21c
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jnz L_4ea246
        mov ebp, 0x1
    L_4ea246:
        push edi
        push ebx
        call dword ptr [list_next]
        mov edi, eax
        add esp, 0x8
        test edi, edi
        jnz L_4ea20e
        test ebp, ebp
        jnz L_4ea59b
    L_4ea25e:
        push 0x1
        push 0x27c
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        mov eax, dword ptr [esi]
        add esp, 0x8
        or eax, 0x1000000
        mov dword ptr [esi], eax
        jmp L_4ea59b
    L_4ea284:
        lea eax, dword ptr [esi + 0x164]
        mov ecx, 0x12
    L_4ea28f:
        cmp dword ptr [eax - 0x8], ebx
        jnz L_4ea29a
        mov dword ptr [eax], 0x1
    L_4ea29a:
        add eax, 0x1c
        dec ecx
        jnz L_4ea28f
        jmp L_4ea59b
    L_4ea2a5:
        push ebx
        push 0x57bd74
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x8
        test al, 0x1
        jnz L_4ea59b
        test ah, 0x2
        jnz L_4ea59b
        or eax, 0x201
        push 0x1
        push 0x27b
        mov dword ptr [esi], eax
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [send_72b_4add70]
        push 0x57ba60
        push esi
        push edi
        call dword ptr [set_flag1000_4ea8e0]
        add esp, 0x14
        jmp L_4ea59b
    L_4ea2f6:
        cmp eax, 0x939
        ja L_4ea3cf
        jz L_4ea3c0
        sub eax, 0x927
        jz L_4ea3ad
        sub eax, 0x5
        jz L_4ea364
        sub eax, 0x9
        jnz L_4ea59b
        push 0x1
        call dword ptr [owner_flag28_bit7_4adea0]
        call dword ptr [rzone_foreach_others_4d4c70_4f0510]
        call dword ptr [global_5b861c_init_4f0570]
        lea edx, dword ptr [esi + 0x2c]
        push edx
        call dword ptr [list_entry_add_flags_400_4f78f0]
        mov eax, dword ptr [esi + 0x364]
        push eax
        call dword ptr [table_entry_flag4_set_4f2d00]
        mov ecx, dword ptr [esi + 0x364]
        push ecx
        call dword ptr [missioncont_unlock_rzone_4f3180]
        add esp, 0x10
        mov dword ptr [esi + 0x128], 0x4
        jmp L_4ea59b
    L_4ea364:
        mov edx, dword ptr [esp + 0x4c]
        mov ecx, 0xa
        xor eax, eax
        lea edi, dword ptr [esp + 0x14]
        rep stosd
        lea eax, dword ptr [esp + 0x14]
        push edx
        xor ecx, ecx
        push eax
        mov eax, dword ptr [esp + 0x48]
        push ecx
        push eax
        push 0xf4
        mov dword ptr [esp + 0x28], ebx
        mov dword ptr [esp + 0x34], ecx
        mov dword ptr [esp + 0x30], ecx
        mov dword ptr [esp + 0x38], 0x11
        mov dword ptr [esp + 0x44], ebp
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        jmp L_4ea59b
    L_4ea3ad:
        push ebx
        push 0x57bd54
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_4ea59b
    L_4ea3c0:
        push esi
        push edi
        call dword ptr [deploy_units_from_slots_4eafd0]
        add esp, 0x8
        jmp L_4ea59b
    L_4ea3cf:
        cmp eax, 0xc13
        jz L_4ea58c
        cmp eax, 0x1413
        jz L_4ea583
        cmp eax, 0x1717
        jnz L_4ea59b
        push ebx
        push ebp
        push 0x57bd10
        call dword ptr [bt_log]
        add esp, 0xc
        xor edi, edi
        cmp ebx, 0x57b9a0
        jnz L_4ea43e
        push 0x57bce4
        call dword ptr [bt_log]
        push 0x3f000000
        push edi
        call dword ptr [send_1213_to_5b7ffc_52cf50]
        push esi
        call dword ptr [spw_entries_reset_5_4eae20]
        add esp, 0x10
        call dword ptr [camera_control_end_4f1bc0]
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x134], edi
        or ah, 0x20
        mov dword ptr [esi], eax
        jmp L_4ea59b
    L_4ea43e:
        cmp ebx, 0x57b9b8
        jnz L_4ea450
        push 0x57bcb8
        jmp L_4ea56c
    L_4ea450:
        cmp ebx, 0x57b9d0
        jnz L_4ea462
        push 0x57bc8c
        jmp L_4ea56c
    L_4ea462:
        cmp ebx, 0x57b9e8
        jnz L_4ea49f
        push 0x57bc60
    L_4ea46f:
        call dword ptr [bt_log]
        mov eax, dword ptr [esi]
        add esp, 0x4
        test ah, 0x1
        jnz L_4ea574
        or eax, 0x400000
        mov dword ptr [esi + 0x124], edi
        mov dword ptr [esi], eax
        or ah, 0x20
        mov dword ptr [esi], eax
        mov dword ptr [esi + 0x134], edi
        jmp L_4ea59b
    L_4ea49f:
        cmp ebx, 0x57ba00
        jnz L_4ea4ae
        push 0x57bc34
        jmp L_4ea46f
    L_4ea4ae:
        cmp ebx, 0x57ba18
        jnz L_4ea4bd
        push 0x57bc08
        jmp L_4ea46f
    L_4ea4bd:
        cmp ebx, 0x57ba30
        jnz L_4ea532
        mov eax, dword ptr [esi]
        test eax, 0x2000000
        jnz L_4ea51e
        or eax, 0x2000000
        push 0x57bbdc
        mov dword ptr [esi], eax
        call dword ptr [bt_log]
        push 0x282
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [set_string_copy_4f25b0]
        add esp, 0xc
        push edi
        push 0x2
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi]
        add esp, 0x10
        or eax, 0x300000
        mov dword ptr [esi + 0x134], edi
        mov dword ptr [esi], eax
        or ah, 0x20
        mov dword ptr [esi], eax
        jmp L_4ea59b
    L_4ea51e:
        and eax, 0xfdffffff
        mov dword ptr [esi + 0x134], edi
        mov dword ptr [esi], eax
        or ah, 0x20
        mov dword ptr [esi], eax
        jmp L_4ea59b
    L_4ea532:
        cmp ebx, 0x57ba48
        jnz L_4ea541
        push 0x57bbb0
        jmp L_4ea56c
    L_4ea541:
        cmp ebx, 0x57ba60
        jnz L_4ea550
        push 0x57bb84
        jmp L_4ea56c
    L_4ea550:
        cmp ebx, 0x57ba78
        jnz L_4ea55f
        push 0x57bb58
        jmp L_4ea56c
    L_4ea55f:
        cmp ebx, 0x57ba90
        jnz L_4ea574
        push 0x57bb2c
    L_4ea56c:
        call dword ptr [bt_log]
        add esp, 0x4
    L_4ea574:
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x134], edi
        or ah, 0x20
        mov dword ptr [esi], eax
        jmp L_4ea59b
    L_4ea583:
        push ebp
        push ebx
        push 0x57bafc
        jmp L_4ea593
    L_4ea58c:
        push ebp
        push ebx
        push 0x57babc
    L_4ea593:
        call dword ptr [bt_log]
        add esp, 0xc
    L_4ea59b:
        mov edx, dword ptr [esp + 0x48]
        mov eax, dword ptr [esp + 0x4c]
        sub esp, 0xc
        mov ecx, esp
        mov dword ptr [ecx], edx
        mov edx, dword ptr [esp + 0x5c]
        mov dword ptr [ecx + 0x4], eax
        mov eax, dword ptr [esp + 0x50]
        push eax
        mov dword ptr [ecx + 0x8], edx
        mov ecx, dword ptr [esp + 0x50]
        push ecx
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
RE_HOOK(0x4e9b10, entry_7_message_4e9b10, "83 ec 2c 53 55 56");

// Nachrichtenfunktion des Tabelleneintrags 0x1d (eingetragen in text_4e.cpp, table_entry_init_id1d_4ecbf0), nur als
// Direktwert erreichbar. Ruft u. a. send_714_4a71d0, send_b2c_then_b21_4f9f30, dispatch_d14_0_496ed0,
// swap_5b1cd0_47a520; Texte "Export/Pows/TacfighterEndSeq", "Export/Pows/Tacfighter.pow". naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x4ecc50
__declspec(naked) int __cdecl entry_1d_message_4ecc50(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0xc
        push ebx
        mov ebx, dword ptr [esp + 0x14]
        push ebp
        mov ebp, dword ptr [esp + 0x20]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x10
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_4ed0b1
        jz L_4ed094
        mov eax, ebp
        dec eax
        jz L_4ecf39
        dec eax
        jz L_4eced5
        sub eax, 0x6
        jnz L_4ed20d
        push 0x1
        call dword ptr [send_714_4a71d0]
        push 0x1
        call dword ptr [send_b2c_then_b21_4f9f30]
        call dword ptr [dispatch_d14_0_496ed0]
        xor edi, edi
        push edi
        call dword ptr [swap_5b1cd0_47a520]
        add esp, 0xc
        call dword ptr [send_72a_4a7230]
        mov eax, dword ptr [esi + 0x8]
        test al, 0x3
        jnz L_4ed20d
        mov ecx, dword ptr [esi + 0xc]
        sub ecx, 0x4
        jz L_4ecd75
        dec ecx
        jnz L_4ed20d
        test al, 0x4
        jz L_4eccfb
        push 0x3f800000
        and al, 0xfb
        push 0x3f800000
        push edi
        or al, 0x1
        push edi
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x14
        or al, 0x40
        mov dword ptr [esi + 0x8], eax
        jmp L_4ed20d
    L_4eccfb:
        call dword ptr [frame_seconds_avg]
        fsubr dword ptr [esi + 0x10]
        fst dword ptr [esi + 0x10]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_4ecd4d
        mov eax, dword ptr [esi + 0x8]
        push 0x3f800000
        push edi
        push edi
        or al, 0x2
        push edi
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        push edi
        push 0x1
        push 0x924
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x10
        and al, 0xbf
        mov dword ptr [esi + 0x10], edi
        mov dword ptr [esi + 0x8], eax
    L_4ecd4d:
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x24]
        fst dword ptr [esi + 0x24]
        fcomp dword ptr ds:[0x55c30c]
        fnstsw ax
        test ah, 0x41
        jnz L_4ed20d
        mov dword ptr [esi + 0x24], 0x3f800000
        jmp L_4ed20d
    L_4ecd75:
        push esi
        call dword ptr [orbit_camera_update_4ed6e0]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x4
        test al, 0x4
        jz L_4ecdb7
        push 0x40400000
        and al, 0xfb
        push 0x3f800000
        push edi
        or al, 0x1
        push edi
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        mov ecx, dword ptr [esi + 0x8]
        add esp, 0x14
        or cl, 0x90
        mov dword ptr [esi + 0x8], ecx
        call dword ptr [set_flags_clear_unit_bits_4ed860]
        inc dword ptr [esi + 0x20]
        jmp L_4ed20d
    L_4ecdb7:
        fld dword ptr [esi + 0x44]
        fcomp dword ptr ds:[0x55c340]
        fnstsw ax
        test ah, 0x1
        jz L_4ece07
        mov eax, dword ptr [esi + 0x20]
        cmp eax, edi
        jl L_4ece07
        cmp eax, 0x50
        jge L_4ece07
        lea ecx, dword ptr [eax + eax*2]
        shl ecx, 0x5
        add ecx, eax
        cmp dword ptr [ecx*4 + 0x57cc38], 0x3b9
        jbe L_4ece07
        call dword ptr [frame_seconds_avg]
        fadd dword ptr [esi + 0x44]
        fst dword ptr [esi + 0x44]
        fcomp dword ptr ds:[0x55c340]
        fnstsw ax
        test ah, 0x1
        jnz L_4ece07
        mov dword ptr [esi + 0x44], 0x40400000
    L_4ece07:
        call dword ptr [frame_seconds_avg]
        fmul dword ptr [esi + 0x44]
        fmul dword ptr ds:[0x55c75c]
        fsubr dword ptr [esi + 0x40]
        fst dword ptr [esi + 0x40]
        fcomp dword ptr ds:[0x55c910]
        fnstsw ax
        test ah, 0x1
        jz L_4ed20d
        or edx, 0xffffffff
    L_4ece2f:
        fld dword ptr [esi + 0x40]
        fadd dword ptr ds:[0x55c75c]
        mov ecx, dword ptr [esi + 0x28]
        inc ecx
        cmp ecx, edi
        mov dword ptr [esi + 0x28], ecx
        fst dword ptr [esi + 0x40]
        jle L_4ece75
        mov eax, dword ptr [esi + 0x20]
        lea ebp, dword ptr [eax + eax*2]
        shl ebp, 0x5
        add ecx, ebp
        mov ebp, eax
        add ebp, ecx
        cmp dword ptr [ebp*4 + 0x57cc3c], edi
        jge L_4ece80
        fadd dword ptr ds:[0x55c90c]
        inc eax
        mov dword ptr [esi + 0x28], edx
        cmp eax, 0x50
        mov dword ptr [esi + 0x20], eax
        fstp dword ptr [esi + 0x40]
        jge L_4ece9b
        jmp L_4ece82
    L_4ece75:
        fadd dword ptr ds:[0x55c568]
        fstp dword ptr [esi + 0x40]
        jmp L_4ece86
    L_4ece80:
        fstp st
    L_4ece82:
        mov ebp, dword ptr [esp + 0x28]
    L_4ece86:
        fld dword ptr [esi + 0x40]
        fcomp dword ptr ds:[0x55c910]
        fnstsw ax
        test ah, 0x1
        jnz L_4ece2f
        jmp L_4ed20d
    L_4ece9b:
        mov edx, dword ptr [esi + 0x8]
        push 0x3f800000
        and edx, 0xffffffcf
        push edi
        push edi
        or edx, 0x6
        push edi
        push ebx
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0xc], 0x5
        mov dword ptr [esi + 0x8], edx
        mov dword ptr [esi + 0x10], 0x40a00000
        mov dword ptr [esi + 0x24], edi
        call dword ptr [input_dispatch_1014_p4_404210]
        mov ebp, dword ptr [esp + 0x3c]
        add esp, 0x14
        jmp L_4ed20d
    L_4eced5:
        mov eax, dword ptr [esi + 0x14]
        xor edi, edi
        cmp eax, edi
        jz L_4eceea
        push eax
        call dword ptr [free_entries_and_self_51b960]
        add esp, 0x4
        mov dword ptr [esi + 0x14], edi
    L_4eceea:
        mov eax, dword ptr [esi + 0x30]
        cmp eax, edi
        jl L_4ecefa
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
    L_4ecefa:
        push 0x3f80000
        call dword ptr [sample_free_by_mask_4f4590]
        add esp, 0x4
        call dword ptr [sound_stream_close_all_4f5230]
        mov eax, dword ptr [esi]
        cmp eax, edi
        jz L_4ecf1d
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], edi
    L_4ecf1d:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, edi
        jz L_4ed20d
        push eax
        call dword ptr [node_release_492030]
        add esp, 0x4
        mov dword ptr [esi + 0x4], edi
        jmp L_4ed20d
    L_4ecf39:
        mov ecx, 0x12
        xor eax, eax
        mov edi, esi
        push 0x3f800000
        rep stosd
        lea eax, dword ptr [esp + 0x24]
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x584bb0
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56fd38
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x20]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x584b94
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea eax, dword ptr [esp + 0x20]
        push 0x3f800000
        push eax
        call dword ptr [sub_402450]
        push eax
        push 0x584b74
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea ecx, dword ptr [esp + 0x20]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de2c
        call dword ptr [file_load_dispatch_wrapper_545d20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x20]
        push 0x3f800000
        push edx
        call dword ptr [sub_402450]
        push eax
        push 0x5657dc
        call dword ptr [file_load_dispatch_wrapper_545d20]
        xor edi, edi
        push 0x1
        push edi
        push 0x1
        push ebx
        call dword ptr [timer_add_537610]
        add esp, 0x20
        mov dword ptr [esi], eax
        push 0x1
        push 0x1
        push edi
        push ebx
        call dword ptr [global_5b7f1c_get]
        push eax
        call dword ptr [node_acquire_491fa0]
        push 0x3f80000
        mov dword ptr [esi + 0x4], eax
        mov dword ptr [esi + 0x8], edi
        mov dword ptr [esi + 0x10], edi
        mov dword ptr [esi + 0xc], edi
        call dword ptr [sound_table_597c80_by_mask_4f4550]
        push 0x584b54
        call dword ptr [scripted_sequence_load_51ad50]
        push edi
        push edi
        push eax
        mov dword ptr [esi + 0x14], eax
        call dword ptr [table_instance_new_1f_51ba50]
        mov dword ptr [esi + 0x18], eax
        call dword ptr [global_5b7e90_set_field_410_4f22f0]
        push edi
        call dword ptr [input_dispatch_1018_1017_404250]
        push 0x1
        call dword ptr [send_714_4a71d0]
        or edx, 0xffffffff
        add esp, 0x30
        mov dword ptr [esi + 0x1c], edi
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0x24], edi
        mov dword ptr [esi + 0x28], edx
        mov dword ptr [esi + 0x2c], 0x1b
        mov dword ptr [esi + 0x44], 0x3f800000
        mov dword ptr [esi + 0x30], edx
        xor esi, esi
    L_4ed077:
        push esi
        call dword ptr [dispatch_effect_1c13_4ed5b0]
        add esp, 0x4
        inc esi
        cmp esi, 0x5
        jc L_4ed077
        push edi
        call dword ptr [set_input_locked_52cfe0]
        add esp, 0x4
        jmp L_4ed20d
    L_4ed094:
        mov ecx, dword ptr [esp + 0x2c]
        mov eax, dword ptr [ecx + 0x10]
        dec eax
        jnz L_4ed20d
        push esi
        push ecx
        call dword ptr [name_list_draw_4ed240]
        add esp, 0x8
        jmp L_4ed20d
    L_4ed0b1:
        cmp ebp, 0x934
        jz L_4ed1b9
        cmp ebp, 0xc13
        jz L_4ed0fb
        cmp ebp, 0x1016
        jnz L_4ed20d
        mov ecx, dword ptr [esi + 0x8]
        and ecx, 0xfffffffc
        mov al, cl
        mov dword ptr [esi + 0x8], ecx
        test al, 0x80
        jz L_4ed20d
        push 0x1
        call dword ptr [input_dispatch_1018_1017_404250]
        mov eax, dword ptr [esi + 0x8]
        add esp, 0x4
        and al, 0x7f
        mov dword ptr [esi + 0x8], eax
        jmp L_4ed20d
    L_4ed0fb:
        mov eax, dword ptr [esp + 0x30]
        mov ecx, dword ptr [esi + 0x14]
        cmp eax, ecx
        jnz L_4ed20d
        mov edx, dword ptr [esi + 0x8]
        xor edi, edi
        push 0x40400000
        push edi
        push edi
        or edx, 0x6
        push edi
        push ebx
        mov dword ptr [esi + 0xc], 0x4
        mov dword ptr [esi + 0x8], edx
        call dword ptr [input_dispatch_1014_p4_404210]
        or edx, 0xffffffff
        add esp, 0x14
        mov dword ptr [esi + 0x1c], edi
        mov dword ptr [esi + 0x20], edx
        mov dword ptr [esi + 0x24], edi
        mov dword ptr [esi + 0x28], edx
        mov dword ptr [esi + 0x10], 0x40200000
        call dword ptr [sub_402450]
        mov ecx, dword ptr [eax + 0x14]
        push edi
        push 0x1
        push 0x636
        mov dword ptr [esi + 0x40], ecx
        mov dword ptr [esi + 0x44], 0x3f800000
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        push esi
        call dword ptr [orbit_camera_update_4ed6e0]
        add esp, 0x14
        push edi
        push edi
        push 0x62c
        call dword ptr [global_5b7ecc_get]
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr ds:[0x57ca80]
        mov eax, dword ptr ds:[0x57ca84]
        mov ecx, dword ptr ds:[0x57ca88]
        mov dword ptr [esp + 0x20], edx
        lea edx, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], eax
        push edx
        push 0x87
        mov dword ptr [esp + 0x30], ecx
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x18
        call dword ptr [ships_set_flag4_4ed6b0]
        jmp L_4ed20d
    L_4ed1b9:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, 0x4
        jc L_4ed20d
        cmp eax, 0x6
        jnc L_4ed20d
        mov eax, dword ptr [esi + 0x8]
        xor edi, edi
        push 0x3f800000
        push edi
        push edi
        or al, 0x2
        push edi
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        mov dword ptr [esi + 0x20], edi
        mov dword ptr [esi + 0x28], edi
        mov dword ptr [esi + 0x8], edi
        push edi
        push 0x1
        push 0x924
        mov dword ptr [esi + 0xc], 0x6
        mov dword ptr [esi + 0x10], edi
        mov dword ptr [esi + 0x24], edi
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_4ed20d:
        mov ecx, dword ptr [esp + 0x2c]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x3c]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x30]
        push eax
        push ebx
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
RE_HOOK(0x4ecc50, entry_1d_message_4ecc50, "83 ec 0c 53 8b 5c 24 14");
