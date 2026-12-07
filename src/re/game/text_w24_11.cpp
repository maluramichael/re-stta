// Nachbauten aus Welle 24, Paket 11 (0x518d70 bis 0x529c00): Rückrufe, die nur als Direktwert vorkommen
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
auto* const font_get_402d70 = re::orig<int* __cdecl(int)>(0x402d70);
auto* const global_5b1910_get = re::orig<int __cdecl()>(0x402da0);
auto* const options_get = re::orig<uint8_t* __cdecl()>(0x402fd0);
auto* const sub_402fe0 = re::orig<void __cdecl(void*)>(0x402fe0);
auto* const table_560990_entry = re::orig<void* __cdecl(int)>(0x403600);
auto* const table_resolve_4037b0 = re::orig<int __cdecl(void* base, void* src, int count)>(0x4037b0);
auto* const file_exists = re::orig<int __cdecl(const char*)>(0x4037f0);
auto* const input_dispatch_1014_p4_404210 = re::orig<int __cdecl(int, int, int, int, int)>(0x404210);
auto* const global_5d2224_get = re::orig<int __cdecl()>(0x4042f0);
auto* const message_deliver_814_404300 = re::orig<int __cdecl(int flag)>(0x404300);
auto* const message_813_if_changed_404360 = re::orig<int __cdecl(int p)>(0x404360);
auto* const list_remove_by_8_405470 = re::orig<int __cdecl(void* list, int v)>(0x405470);
auto* const input_dispatch_833_all_4054b0 = re::orig<int __cdecl(void*, void*, void*)>(0x4054b0);
auto* const list_find_obj_by_10_405530 = re::orig<void* __cdecl(void*, int)>(0x405530);
auto* const chain_405570 = re::orig<int __cdecl(int)>(0x405570);
auto* const input_dispatch_82f_all_4055b0 = re::orig<int __cdecl(void*, int)>(0x4055b0);
auto* const rect_update_all_405600 = re::orig<int __cdecl(void*, float, float)>(0x405600);
auto* const list_set_obj_48_405670 = re::orig<int __cdecl(void*, int)>(0x405670);
auto* const obj_set_flag4_list_4056a0 = re::orig<int __cdecl(void*, int)>(0x4056a0);
auto* const obj_set_flag4_4056e0 = re::orig<uint32_t __cdecl(void*, int)>(0x4056e0);
auto* const node_reparent_list_405710 = re::orig<int __cdecl(void*, int)>(0x405710);
auto* const input_dispatch_843_4069c0 =
    re::orig<int __cdecl(void*, const char*, int, uint32_t, int, int, int)>(0x4069c0);
auto* const cast_vector_from_quat_4704a0 = re::orig<void __cdecl(int, int)>(0x4704a0);
auto* const send_15_479fc0 = re::orig<int __cdecl(int)>(0x479fc0);
auto* const input_dispatch_14_479fe0 = re::orig<int __cdecl(uint32_t)>(0x479fe0);
auto* const input_dispatch_16_47a150 = re::orig<int __cdecl(int a, int b)>(0x47a150);
auto* const input_dispatch_17_47a170 = re::orig<int __cdecl(int a)>(0x47a170);
auto* const child_node_add_47a1d0 =
    re::orig<void* __cdecl(void* list, int a2, int a3, int a4, int f20, int f24, int f28, int f2c)>(0x47a1d0);
auto* const call_47a170_47a510 = re::orig<int __cdecl(int a)>(0x47a510);
auto* const swap_5b1cd0_47a520 = re::orig<int __cdecl(int)>(0x47a520);
auto* const swap_5b1cd4_47a540 = re::orig<int __cdecl(int)>(0x47a540);
auto* const icon_tables_load_4ae7e0 = re::orig<void* __cdecl()>(0x4ae7e0);
auto* const locale_text_1a7 = re::orig<const char* __cdecl(int)>(0x4aed10);
auto* const heap_free_4aee60 = re::orig<int __cdecl(int)>(0x4aee60);
auto* const obj_free_with_slots_4aee70 = re::orig<int __cdecl(int)>(0x4aee70);
auto* const unit_slot_assign_4aeec0 = re::orig<int __cdecl(int, int, int)>(0x4aeec0);
auto* const ini_uuid_check_4af3b0 = re::orig<int __cdecl(int)>(0x4af3b0);
auto* const fn_4af440 = re::orig<uint8_t* __cdecl(const char*)>(0x4af440);
auto* const fn_4afa00 = re::orig<int __cdecl(int, void*)>(0x4afa00);
auto* const best_slot_le6_4affd0 = re::orig<int __cdecl(void*)>(0x4affd0);
auto* const find_slot_table164_4b0010 = re::orig<int __cdecl(void*, int)>(0x4b0010);
auto* const table_592488_entry = re::orig<int __cdecl(int)>(0x4b0040);
auto* const slot_by_field40_164_4b03a0 = re::orig<int __cdecl(void*, int)>(0x4b03a0);
auto* const unit_apply_type_rows_4b0420 = re::orig<int __cdecl(void*)>(0x4b0420);
auto* const unit_type_set_fields90_94_4b0490 = re::orig<int __cdecl(void*)>(0x4b0490);
auto* const count_used_table1f4_4b0590 = re::orig<int __cdecl(void*)>(0x4b0590);
auto* const count_used_table23c_4b05b0 = re::orig<int __cdecl(void*)>(0x4b05b0);
auto* const slots_swap_best_count6_all_4b0850 = re::orig<int __cdecl(int)>(0x4b0850);
auto* const global_5b7b3c_get = re::orig<int __cdecl()>(0x4b08d0);
auto* const row_slot_set_4b1180 = re::orig<int __cdecl(int, int, int)>(0x4b1180);
auto* const find_slot_table88_4b1330 = re::orig<int __cdecl(void*, const int*)>(0x4b1330);
auto* const unit_reset_field50_notify_4b1360 = re::orig<int __cdecl(int a, void* b)>(0x4b1360);
auto* const slots88_revalidate_4b1560 = re::orig<int __cdecl(void*, void*)>(0x4b1560);
auto* const value_248_by_entry_4b1750 = re::orig<int __cdecl(void*, int)>(0x4b1750);
auto* const global_56d318_addr = re::orig<const int* __cdecl()>(0x4b1790);
auto* const entry_56d318_take_4b1880 = re::orig<int __cdecl(void* obj, int key)>(0x4b1880);
auto* const global_5b7ee4_get = re::orig<int __cdecl()>(0x4eff80);
auto* const global_5b7e88_get = re::orig<void* __cdecl()>(0x4effd0);
auto* const global_5b7f14_get = re::orig<int __cdecl()>(0x4f0080);
auto* const table_596478_entry_by_name_4f03e0 = re::orig<void* __cdecl(const char*)>(0x4f03e0);
auto* const sound_effect_load_4f42d0 = re::orig<int __cdecl(int)>(0x4f42d0);
auto* const sample_free_5ba074_4f4520 = re::orig<int __cdecl(int i)>(0x4f4520);
auto* const sound_play_slot_plain_4f4870 = re::orig<int __cdecl(int, const void*)>(0x4f4870);
auto* const sound_play_plain_volume_4f4c10 = re::orig<int __cdecl(int, const void*)>(0x4f4c10);
auto* const sound_play_dialogue_4f4c30 = re::orig<int __cdecl(int)>(0x4f4c30);
auto* const sample_stop_4f4c70 = re::orig<int __cdecl(int)>(0x4f4c70);
auto* const sound_stream_close_all_4f5230 = re::orig<void __cdecl()>(0x4f5230);
auto* const sound_stream_play_4f5260 = re::orig<int __cdecl(int)>(0x4f5260);
auto* const sound_channel_id_4f5320 = re::orig<int __cdecl(int index)>(0x4f5320);
auto* const sound_set_entry_vec3_4f55d0 = re::orig<int* __cdecl(int, const void*)>(0x4f55d0);
auto* const sound_volumes_reapply_4f5810 = re::orig<void __cdecl()>(0x4f5810);
auto* const sound_apply_volumes_4f5860 = re::orig<void __cdecl()>(0x4f5860);
auto* const table_5bb148_int = re::orig<int __cdecl(int)>(0x4febf0);
auto* const entry_find_or_create_511c10 = re::orig<int __cdecl(int, int*, int)>(0x511c10);
auto* const node_recycle_by_key_511d90 = re::orig<int __cdecl(int)>(0x511d90);
auto* const thrust_flames_draw_5195e0 = re::orig<int __cdecl(void* /*scene*/, void* /*obj*/, int /*mode*/)>(0x5195e0);
auto* const node_slot_acquire_2c_51a5d0 = re::orig<int __cdecl(int a1, uint8_t* p, int idx)>(0x51a5d0);
auto* const node_slot_release_2c_clear_64_51a640 = re::orig<int __cdecl(uint8_t* p, int idx)>(0x51a640);
auto* const dispatch_1c13_store_84_51a680 = re::orig<int __cdecl(uint8_t* p1, const int* pos)>(0x51a680);
auto* const entries_resolve_type8_pairs_51ca70 = re::orig<int __cdecl(int, uint32_t, int)>(0x51ca70);
auto* const entries_clear_bit1_by_key_51cba0 = re::orig<int __cdecl(int, int)>(0x51cba0);
auto* const send_35fff_table560990_7_51d490 = re::orig<int __cdecl(int, int, int)>(0x51d490);
auto* const tacmap_load_51d660 = re::orig<int __cdecl(void* out, uint8_t* p)>(0x51d660);
auto* const set_mode_b30_51e0c0 = re::orig<int __cdecl(uint8_t* p, int mode)>(0x51e0c0);
auto* const mission_text_load_51e130 = re::orig<char** __cdecl(const char* mission)>(0x51e130);
auto* const free_block_with_5_fields_51e4b0 = re::orig<int __cdecl(void* p)>(0x51e4b0);
auto* const obj_mode_update_51f6e0 = re::orig<int __cdecl(uint8_t* p)>(0x51f6e0);
auto* const advance_item_slot_51f8c0 = re::orig<int __cdecl(void* p)>(0x51f8c0);
auto* const debriefing_score_platoon_51f9b0 = re::orig<int __cdecl(void* p)>(0x51f9b0);
auto* const replace_field18_by_field304_51fce0 = re::orig<void* __cdecl(void* p)>(0x51fce0);
auto* const obj_mode_init_51fd40 = re::orig<uint32_t __cdecl(uint8_t* p)>(0x51fd40);
auto* const copy_entry_states_5208e0 = re::orig<void __cdecl(int, uint8_t* p2, int* p3)>(0x5208e0);
auto* const entries_apply_5215c0 = re::orig<void __cdecl(int /*a1*/, uint8_t* a2, uint8_t* a3)>(0x5215c0);
auto* const entry_apply_side_up_521920 = re::orig<int __cdecl(void* a, uint8_t* e)>(0x521920);
auto* const entry_apply_side_down_521970 = re::orig<int __cdecl(void* a, uint8_t* e)>(0x521970);
auto* const autoselect_squad_521ae0 = re::orig<int __cdecl(int* p)>(0x521ae0);
auto* const count_matching_88_all_5220a0 = re::orig<int __cdecl(uint8_t* p, int v)>(0x5220a0);
auto* const unit_hires_view_setup_523f00 = re::orig<int __cdecl(void* pv)>(0x523f00);
auto* const clear_28_524730 = re::orig<int __cdecl(void* p)>(0x524730);
auto* const copy7_28_to_44_524750 = re::orig<void* __cdecl(void* p)>(0x524750);
auto* const copy_fields_44_to_28_call_523f00_524770 = re::orig<int __cdecl(void* p)>(0x524770);
auto* const list_slots_update_by_17_525a10 = re::orig<int __cdecl(int* p)>(0x525a10);
auto* const platoon_files_list_5264f0 = re::orig<int __cdecl(uint8_t* p)>(0x5264f0);
auto* const cycle_text_send_8a5_527010 = re::orig<int __cdecl(uint8_t* p)>(0x527010);
auto* const options_video_menu_init_527f60 = re::orig<void __cdecl(uint8_t* p)>(0x527f60);
auto* const quality_text_528630 = re::orig<const char* __cdecl(int q)>(0x528630);
auto* const format_scaled_int_528680 = re::orig<const char* __cdecl(float)>(0x528680);
auto* const options_apply_reinit_5286b0 = re::orig<void __cdecl(uint8_t* p)>(0x5286b0);
auto* const entry_limits_ok_529300 = re::orig<int __cdecl(void* p)>(0x529300);
auto* const unit_slots_apply_types_529aa0 = re::orig<int __cdecl(void* a, uint8_t* p)>(0x529aa0);
auto* const next_known_key_index_52a3a0 = re::orig<int __cdecl(int i)>(0x52a3a0);
auto* const call_4f4870_37_52b500 = re::orig<int __cdecl()>(0x52b500);
auto* const call_4f4870_38_52b510 = re::orig<int __cdecl()>(0x52b510);
auto* const entry1c_next_state1_52b520 = re::orig<int __cdecl(uint8_t* base, int i)>(0x52b520);
auto* const entry1c_prev_state1_52b550 = re::orig<int __cdecl(uint8_t* base, int i)>(0x52b550);
auto* const entry1c_if_state1_52b580 = re::orig<void* __cdecl(uint8_t* base, int i)>(0x52b580);
auto* const mission_interface_file_read_52b5d0 = re::orig<int __cdecl(void* a, void* p)>(0x52b5d0);
auto* const global_5bb1a4_get = re::orig<int __cdecl()>(0x52b8f0);
auto* const global_5bb1a4_exchange = re::orig<int __cdecl(int v)>(0x52b900);
auto* const global_5bb1a8_set = re::orig<char* __cdecl(const char* s)>(0x52b910);
auto* const global_5bb1a8_addr = re::orig<void* __cdecl()>(0x52b930);
auto* const table_58cd38_entry = re::orig<void* __cdecl(int)>(0x52b940);
auto* const bt_log = re::orig<void __cdecl(const char*, ...)>(0x531e00);
auto* const bt_fatal = re::orig<void __cdecl(const char*, ...)>(0x531f30);
auto* const spw_types_recreate_532c90 = re::orig<void* __cdecl()>(0x532c90);
auto* const table_284_not_280_5334a0 = re::orig<int __cdecl(void*, uint32_t)>(0x5334a0);
auto* const frame_seconds_get = re::orig<float __cdecl()>(0x533f00);
auto* const frame_stats_warmup = re::orig<void __cdecl()>(0x533f50);
auto* const va_format = re::orig<const char* __cdecl(const char*, ...)>(0x533ff0);
auto* const atan_ratio_tan_tan_535640 = re::orig<float __cdecl(int, float)>(0x535640);
auto* const view_create_535680 = re::orig<void* __cdecl(
    uint8_t* a, int p2, int p3, uint8_t* p4, int p5, const int* p6, const int* p7, int p8, int p9, int p10, int* p11,
    float p12, float p13, int p14, int p15, int p16, float p17, float p18, int p19)>(0x535680);
auto* const sorted_entry_add_38_535c60 = re::orig<void* __cdecl(void*, int, int, void*)>(0x535c60);
auto* const node_delete_535cc0 = re::orig<int __cdecl(void*)>(0x535cc0);
auto* const view_node_create_535ce0 =
    re::orig<void* __cdecl(int, int, const int*, const int*, int, int*, uint8_t*, uint8_t*, int, int*)>(0x535ce0);
auto* const view_node_destroy_535f00 = re::orig<int __cdecl(void*)>(0x535f00);
auto* const field58_exchange_5365d0 = re::orig<int __cdecl(void* p, int v)>(0x5365d0);
auto* const timer_delete = re::orig<void __cdecl(void* timer)>(0x537560);
auto* const timer_add_537610 = re::orig<int __cdecl(void*, int, int, int)>(0x537610);
auto* const table_instance_new_5379f0 = re::orig<void* __cdecl(int, void*, int, int, int)>(0x5379f0);
auto* const node_reparent_537f10 = re::orig<int __cdecl(int, int)>(0x537f10);
auto* const message_on_2_release_notify_538140 = re::orig<int __cdecl(void*, int, int, int, int)>(0x538140);
auto* const input_dispatch = re::orig<void __cdecl(int target, int kind, void* listener, void* device)>(0x5381c0);
auto* const message_queue_add_norc_5381f0 = re::orig<int __cdecl(int, int, int, int)>(0x5381f0);
auto* const message_send_to_list_nodata_538220 = re::orig<int __cdecl(void* obj, int a, int b, int c)>(0x538220);
auto* const string_draw_minus_scaled_width_shadow_5387f0 =
    re::orig<int __cdecl(void*, int*, const char*, float, float, float, uint32_t)>(0x5387f0);
auto* const repeat_538a30_until_done_538d30 = re::orig<int __cdecl(int* font, int cur, int a3)>(0x538d30);
auto* const text_lines_while_below_538d70 = re::orig<int __cdecl(int* font, int cur, int a3, float limit)>(0x538d70);
auto* const list_4_find_by_name_539ed0 = re::orig<void* __cdecl(void*, const char*)>(0x539ed0);
auto* const list_58_find_next_by_key_539f20 = re::orig<int __cdecl(int, int, int)>(0x539f20);
auto* const call_53a030_zero_53a010 = re::orig<void* __cdecl(int, int)>(0x53a010);
auto* const list58_call_53a780_53b030 = re::orig<int __cdecl(void*, uint8_t*, float, float, uint32_t)>(0x53b030);
auto* const fpu_cos = re::orig<float __cdecl(float)>(0x53c9d0);
auto* const fpu_sin = re::orig<float __cdecl(float)>(0x53c9e0);
auto* const object_create_53ea20 = re::orig<uint8_t* __cdecl(int a, int b, int c, int d)>(0x53ea20);
auto* const object_destroy_53ec50 = re::orig<int __cdecl(uint8_t* p)>(0x53ec50);
auto* const node_move_children_and_requeue_53f1f0 = re::orig<int __cdecl(void*)>(0x53f1f0);
auto* const engine_noop = re::orig<void __cdecl()>(0x53f5c0);
auto* const spw_object_free_53f970 = re::orig<int __cdecl(void*)>(0x53f970);
auto* const dynamic_object_create_5400b0 = re::orig<int __cdecl(int, int, int, int, int, int)>(0x5400b0);
auto* const spw_find_trace_by_name_5401a0 = re::orig<int __cdecl(void*, const char*)>(0x5401a0);
auto* const spw_field_set_float_scaled_5402d0 = re::orig<int __cdecl(void*, uint32_t, float)>(0x5402d0);
auto* const spw_entries_set_fields_flags_5405b0 =
    re::orig<int __cdecl(void*, int, uint32_t, uint32_t, int, uint32_t, uint32_t)>(0x5405b0);
auto* const spw_find_named_child_then_541430_541a60 = re::orig<int __cdecl(int, const char*, void*, int*)>(0x541a60);
auto* const set_name_field_148_542720 = re::orig<char* __cdecl(int, const char*)>(0x542720);
auto* const list_28_find_by_name_542750 = re::orig<void* __cdecl(uint8_t*, const char*)>(0x542750);
auto* const grid_tri_height_544540 = re::orig<int __cdecl(int, float*)>(0x544540);
auto* const file_load_dispatch_wrapper_545d20 =
    re::orig<int __cdecl(const char* path, void* display, int* out, int a)>(0x545d20);
auto* const spw_types_release_all_546fc0 = re::orig<int __cdecl()>(0x546fc0);
auto* const strncpy_crt = re::orig<char* __cdecl(char*, const char*, size_t)>(0x54d500);
auto* const crt_sprintf = re::orig<int __cdecl(char*, const char*, ...)>(0x54d687);
auto* const crt_sscanf_54d6d9 = re::orig<int __cdecl(const char*, const char*, ...)>(0x54d6d9);
auto* const strcmpi_crt = re::orig<int __cdecl(const char*, const char*)>(0x54e130);
}  // namespace

// Nachrichtenfunktion des Tabelleneintrags 0x72 (eingetragen in text_51.cpp, table_register_72_518cf0), nur als
// Direktwert erreichbar. Ruft u. a. cast_vector_from_quat_4704a0, spw_find_named_child_then_541430_541a60,
// global_5b7ee4_get, input_dispatch; Texte "ThrustMain1", "thrustbrake2"; 1 Sprungtabelle als cmp/je-Kette. naked asm
// 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x518d70
__declspec(naked) int __cdecl entry_72_message_518d70(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x15c
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x168]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x178]
        cmp eax, 0x10
        ja L_519063
        jz L_519001
        dec eax
        jz L_518f62
        dec eax
        jz L_518ef5
        sub eax, 0x6
        jnz L_519566
        mov ecx, dword ptr [esi + 0x80]
        mov edx, dword ptr [esi + 0x14]
        push ecx
        push edx
        call dword ptr [cast_vector_from_quat_4704a0]
        mov eax, dword ptr [esi + 0x7c]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_518e2b
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_518e2b
        lea ecx, dword ptr [esp + 0x10]
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        mov ecx, dword ptr ds:[0x58a7f4]
        push edx
        push ecx
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_518e2b
        mov edx, dword ptr [esp + 0x5c]
        mov eax, dword ptr [esp + 0x60]
        mov ecx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x14], edx
        mov dword ptr [esp + 0x18], eax
        mov eax, dword ptr [esi + 0x84]
        lea edx, dword ptr [esp + 0x14]
        mov dword ptr [esp + 0x1c], ecx
        push edx
        push eax
        push 0x1c16
        call dword ptr [global_5b7ee4_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_518e2b:
        mov eax, dword ptr [esi + 0x68]
        test eax, eax
        jl L_518e42
        mov ecx, dword ptr [esi + 0x10]
        add ecx, 0x44
        push ecx
        push eax
        call dword ptr [sound_set_entry_vec3_4f55d0]
        add esp, 0x8
    L_518e42:
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_519566
        lea edx, dword ptr [esp + 0x10]
        lea ecx, dword ptr [esp + 0x2c]
        push edx
        mov edx, dword ptr ds:[0x58a7ec]
        push ecx
        push edx
        push eax
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_518e77
        mov dword ptr [esi + 0x60], 0x3f800000
        jmp L_519566
    L_518e77:
        mov eax, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        push eax
        mov dword ptr [esp + 0x1c], ecx
        mov dword ptr [esp + 0x20], edx
        mov dword ptr [esp + 0x28], ecx
        mov dword ptr [esp + 0x2c], edx
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [grid_tri_height_544540]
        add esp, 0x8
        test eax, eax
        jnz L_518eb9
        mov dword ptr [esi + 0x60], 0x3f800000
    L_518eb9:
        fld dword ptr [esp + 0x1c]
        fsub dword ptr [esp + 0x28]
        fcom dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_518ed0
        fchs
    L_518ed0:
        fcom dword ptr ds:[0x55c3b0]
        fnstsw ax
        test ah, 0x1
        jz L_519564
        fsub dword ptr ds:[0x55c30c]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [esi + 0x60]
        jmp L_519566
    L_518ef5:
        lea edi, dword ptr [esi + 0x6c]
        mov ebx, 0x2
    L_518efd:
        mov eax, dword ptr [edi]
        test eax, eax
        jz L_518f0c
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_518f0c:
        add edi, 0x4
        dec ebx
        jnz L_518efd
        mov eax, dword ptr [esi + 0x68]
        test eax, eax
        jl L_518f29
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x68], 0xffffffff
    L_518f29:
        xor edi, edi
    L_518f2b:
        push edi
        push esi
        call dword ptr [node_slot_release_2c_clear_64_51a640]
        add esp, 0x8
        inc edi
        cmp edi, 0x2
        jc L_518f2b
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_518f50
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi], 0x0
    L_518f50:
        push 0x58a8cc
        call dword ptr [bt_log]
        add esp, 0x4
        jmp L_519566
    L_518f62:
        mov eax, dword ptr [esp + 0x17c]
        mov ecx, dword ptr [esp + 0x180]
        mov dword ptr [esi + 0xc], eax
        push 0xe
        mov edx, dword ptr [ecx]
        push 0x58a810
        push eax
        mov dword ptr [esi + 0x10], edx
        call dword ptr [entries_resolve_type8_pairs_51ca70]
        xor edi, edi
        push 0x13
        mov dword ptr [esi + 0x14], edi
        mov dword ptr [esi + 0x64], edi
        mov dword ptr [esi + 0x7c], edi
        call dword ptr [table_5bb148_int]
        add esp, 0x10
        cmp eax, edi
        jz L_518fa6
        mov eax, dword ptr [eax + 0x8]
        mov dword ptr [esi + 0x58], eax
        jmp L_518fa9
    L_518fa6:
        mov dword ptr [esi + 0x58], edi
    L_518fa9:
        xor ecx, ecx
        xor edx, edx
        mov dword ptr [esi + 0x2c], ecx
        mov dword ptr [esi + 0x30], ecx
        mov dword ptr [esi + 0x50], edi
        mov dword ptr [esi + 0x54], edi
        mov dword ptr [esi + 0x60], 0x3f800000
        mov dword ptr [esi + 0x68], 0xffffffff
        mov dword ptr [esi + 0x6c], edx
        mov dword ptr [esi + 0x70], edx
        call dword ptr [sub_402450]
        mov eax, dword ptr [eax + 0x74]
        lea ecx, dword ptr [esi + 0x34]
        push 0x1
        push ecx
        mov ebx, dword ptr [eax + 0x8]
        push 0x561218
        call dword ptr [sub_402450]
        push eax
        call dword ptr [ebx + 0x7c]
        push 0x1
        push edi
        push 0x1
        push ebp
        call dword ptr [timer_add_537610]
        add esp, 0x20
        mov dword ptr [esi], eax
        jmp L_519566
    L_519001:
        mov eax, dword ptr [esi + 0x14]
        test eax, eax
        jz L_519566
        mov edx, dword ptr [esp + 0x17c]
        mov eax, dword ptr [edx + 0x10]
        sub eax, 0x0
        jz L_519040
        dec eax
        jnz L_519566
        mov eax, dword ptr [esi + 0x30]
        test eax, eax
        jz L_519566
        push 0x1
        mov eax, edx
        push esi
        push eax
        call dword ptr [thrust_flames_draw_5195e0]
        add esp, 0xc
        jmp L_519566
    L_519040:
        mov eax, dword ptr [esi + 0x2c]
        test eax, eax
        jz L_519566
        mov ecx, dword ptr [esp + 0x17c]
        push 0x0
        push esi
        push ecx
        call dword ptr [thrust_flames_draw_5195e0]
        add esp, 0xc
        jmp L_519566
    L_519063:
        sub eax, 0xc13
        jz L_519553
        dec eax
        jnz L_519566
        mov ebx, dword ptr [esp + 0x180]
        mov eax, dword ptr [ebx + 0xc]
        cmp eax, 0xd
        ja L_519540
        cmp eax, 0
        je L_51908f
        cmp eax, 1
        je L_5190a0
        cmp eax, 2
        je L_5190ad
        cmp eax, 3
        je L_5190be
        cmp eax, 4
        je L_519140
        cmp eax, 5
        je L_5190f1
        cmp eax, 6
        je L_51918f
        cmp eax, 7
        je L_5191f9
        cmp eax, 8
        je L_519267
        cmp eax, 9
        je L_5192a2
        cmp eax, 10
        je L_51931b
        cmp eax, 11
        je L_519336
        cmp eax, 12
        je L_519496
        cmp eax, 13
        je L_5194f2
        int 3  // Sprungtabelle 0x5195a4 (14 Einträge), eax vorher geprüft
    L_51908f:
        push 0x1
        push esi
        push ebp
        call dword ptr [node_slot_acquire_2c_51a5d0]
        add esp, 0xc
        jmp L_519540
    L_5190a0:
        push 0x1
        push esi
        call dword ptr [node_slot_release_2c_clear_64_51a640]
        jmp L_51953d
    L_5190ad:
        push 0x0
        push esi
        push ebp
        call dword ptr [node_slot_acquire_2c_51a5d0]
        add esp, 0xc
        jmp L_519540
    L_5190be:
        push 0x0
        push esi
        call dword ptr [node_slot_release_2c_clear_64_51a640]
        add esp, 0x8
        add esi, 0x6c
        mov edi, 0x2
    L_5190d1:
        mov eax, dword ptr [esi]
        test eax, eax
        jz L_5190e0
        push eax
        call dword ptr [node_move_children_and_requeue_53f1f0]
        add esp, 0x4
    L_5190e0:
        mov dword ptr [esi], 0x0
        add esi, 0x4
        dec edi
        jnz L_5190d1
        jmp L_519540
    L_5190f1:
        mov edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [esi + 0x14]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x14]
        add eax, 0x18
        push eax
        push 0x2ff
        call dword ptr [sound_play_slot_plain_4f4870]
        push 0x5888d4
        call dword ptr [bt_log]
        add esp, 0x34
        jmp L_519540
    L_519140:
        mov ecx, dword ptr [esi + 0x18]
        mov edx, dword ptr [esi + 0x14]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x18]
        mov ecx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov edx, dword ptr [esi + 0x14]
        add edx, 0x18
        push edx
        push 0x300
        call dword ptr [sound_play_slot_plain_4f4870]
        push 0x5888b0
        call dword ptr [bt_log]
        add esp, 0x34
        jmp L_519540
    L_51918f:
        mov eax, dword ptr [esi + 0x20]
        mov ecx, dword ptr [esi + 0x14]
        push 0x0
        push eax
        push ecx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov edx, dword ptr [esi + 0x20]
        mov eax, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push edx
        push eax
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov ecx, dword ptr [esi + 0x14]
        add ecx, 0x18
        push ecx
        push 0x303
        call dword ptr [sound_play_slot_plain_4f4870]
        push 0x58888c
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x68]
        add esp, 0x34
        test eax, eax
        jl L_519540
        push eax
        call dword ptr [sample_stop_4f4c70]
        add esp, 0x4
        mov dword ptr [esi + 0x68], 0xffffffff
        jmp L_519540
    L_5191f9:
        mov edx, dword ptr [esi + 0x24]
        mov eax, dword ptr [esi + 0x14]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x24]
        mov edx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x9
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x14]
        add eax, 0x18
        push eax
        push 0x304
        call dword ptr [sound_play_slot_plain_4f4870]
        mov esi, dword ptr [esi + 0x14]
        add esp, 0x28
        sub esp, 0x8
        fld dword ptr [esi + 0x20]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [esi + 0x1c]
        fstp qword ptr [esp]
        fld dword ptr [esi + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x58885c
        call dword ptr [bt_log]
        add esp, 0x1c
        jmp L_519540
    L_519267:
        mov ecx, dword ptr [esi + 0x28]
        mov edx, dword ptr [esi + 0x14]
        push 0x0
        push ecx
        push edx
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov eax, dword ptr [esi + 0x28]
        mov ecx, dword ptr [esi + 0x14]
        push 0x0
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push eax
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        push 0x58883c
        call dword ptr [bt_log]
        add esp, 0x2c
        jmp L_519540
    L_5192a2:
        mov edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [esi + 0x14]
        push 0x0
        push edx
        push eax
        call dword ptr [spw_field_set_float_scaled_5402d0]
        mov ecx, dword ptr [esi + 0x1c]
        mov edx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x0
        push 0x0
        push 0x53f5d0
        push -0x1
        push ecx
        push edx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x20
        sub esp, 0x8
        fld dword ptr [eax + 0x20]
        fstp qword ptr [esp + 0x8]
        fld dword ptr [eax + 0x1c]
        fstp qword ptr [esp]
        fld dword ptr [eax + 0x18]
        sub esp, 0x8
        fstp qword ptr [esp]
        push 0x588810
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x1c
        add eax, 0x18
        push 0x0
        push eax
        push 0x917
        call dword ptr [global_5b7e88_get]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_519540
    L_51931b:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        mov dword ptr [esi + 0x14], 0x0
        jmp L_519540
    L_519336:
        mov edx, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [esp + 0x6c]
        push ecx
        push 0x56477c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x6c]
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_28_find_by_name_542750]
        add esp, 0x8
        mov dword ptr [esi + 0x14], eax
        test eax, eax
        jnz L_51944e
        lea ecx, dword ptr [esp + 0x10]
        push 0x3f800000
        push ecx
        call dword ptr [sub_402450]
        push eax
        push 0x56de48
        call dword ptr [file_load_dispatch_wrapper_545d20]
        mov eax, dword ptr [esp + 0x20]
        add esp, 0x10
        lea edx, dword ptr [esp + 0x2c]
        mov dword ptr [esp + 0x40], 0x0
        push 0x0
        push edx
        push 0x0
        push 0x0
        push eax
        mov dword ptr [esp + 0x50], 0x0
        mov dword ptr [esp + 0x4c], 0x0
        mov dword ptr [esp + 0x58], 0x3f800000
        mov dword ptr [esp + 0x40], 0x0
        mov dword ptr [esp + 0x44], 0x0
        mov dword ptr [esp + 0x48], 0x0
        mov dword ptr [esp + 0x5c], 0x3f800000
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [dynamic_object_create_5400b0]
        add esp, 0x18
        mov dword ptr [esi + 0x14], eax
        test eax, eax
        jz L_5193f3
        or dword ptr [eax + 0xc], 0x8000000
    L_5193f3:
        mov ecx, dword ptr [esi + 0x14]
        push 0x3f800000
        push 0x1
        push 0x0
        push 0x53f5d0
        push -0x1
        push 0x0
        push ecx
        call dword ptr [spw_entries_set_fields_flags_5405b0]
        mov eax, dword ptr [esi + 0x14]
        lea edx, dword ptr [esp + 0x88]
        push edx
        push eax
        call dword ptr [set_name_field_148_542720]
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        push 0x5887f0
        call dword ptr [bt_log]
        mov eax, dword ptr [esi + 0x68]
        add esp, 0x2c
        test eax, eax
        jge L_51944e
        mov edx, dword ptr [esi + 0x10]
        add edx, 0x44
        push edx
        push 0x301
        call dword ptr [sound_play_plain_volume_4f4c10]
        add esp, 0x8
        mov dword ptr [esi + 0x68], eax
    L_51944e:
        mov edi, 0x58a7d8
        lea ebx, dword ptr [esi + 0x18]
    L_519456:
        mov eax, dword ptr [edi]
        mov ecx, dword ptr [esi + 0x14]
        push eax
        push ecx
        call dword ptr [spw_find_trace_by_name_5401a0]
        mov dword ptr [ebx], eax
        add edi, 0x4
        add esp, 0x8
        add ebx, 0x4
        cmp edi, 0x58a7ec
        jc L_519456
        mov eax, dword ptr [esi + 0x14]
        lea edx, dword ptr [esi + 0x80]
        push 0x2
        push edx
        push eax
        call dword ptr [entry_find_or_create_511c10]
        mov ebx, dword ptr [esp + 0x18c]
        add esp, 0xc
        jmp L_519540
    L_519496:
        mov edx, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [esp + 0x6c]
        push ecx
        push 0x56477c
        push edx
        call dword ptr [crt_sscanf_54d6d9]
        add esp, 0xc
        lea eax, dword ptr [esp + 0x6c]
        push eax
        call dword ptr [global_5b7f14_get]
        push eax
        call dword ptr [list_28_find_by_name_542750]
        mov edi, eax
        xor ebx, ebx
        add esp, 0x8
        cmp edi, ebx
        jz L_5194e0
        mov ecx, dword ptr [ebp + 0x14]
        push edi
        push ecx
        call dword ptr [entries_clear_bit1_by_key_51cba0]
        push edi
        call dword ptr [node_recycle_by_key_511d90]
        push edi
        call dword ptr [spw_object_free_53f970]
        add esp, 0x10
    L_5194e0:
        mov dword ptr [esi + 0x14], ebx
        mov dword ptr [esi + 0x80], ebx
        mov ebx, dword ptr [esp + 0x180]
        jmp L_519540
    L_5194f2:
        lea edx, dword ptr [esp + 0x10]
        mov dword ptr [esi + 0x7c], 0x1
        mov ecx, dword ptr ds:[0x58a7f4]
        lea eax, dword ptr [esp + 0x2c]
        push edx
        mov edx, dword ptr [esi + 0x14]
        push eax
        push ecx
        push edx
        call dword ptr [spw_find_named_child_then_541430_541a60]
        add esp, 0x10
        test eax, eax
        jz L_519540
        mov eax, dword ptr [esp + 0x5c]
        mov ecx, dword ptr [esp + 0x60]
        mov edx, dword ptr [esp + 0x64]
        mov dword ptr [esp + 0x20], eax
        lea eax, dword ptr [esp + 0x20]
        mov dword ptr [esp + 0x24], ecx
        push eax
        push esi
        mov dword ptr [esp + 0x30], edx
        call dword ptr [dispatch_1c13_store_84_51a680]
    L_51953d:
        add esp, 0x8
    L_519540:
        mov ecx, dword ptr [ebx + 0x18]
        push ecx
        push 0x5872a0
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_519566
    L_519553:
        push 0x0
        push 0x0
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_519566
    L_519564:
        fstp st
    L_519566:
        mov eax, dword ptr [esp + 0x178]
        mov ecx, dword ptr [esp + 0x17c]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0x18c]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0x180]
        push ecx
        push ebp
        mov dword ptr [edx + 0x8], eax
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x15c
        ret
    }
}
RE_HOOK(0x518d70, entry_72_message_518d70, "81 ec 5c 01 00 00");

// Rückruf, nur als Direktwert erreichbar (Fundstelle text_51.cpp, node_slot_acquire_30_511a70).
// Ruft u. a. sub_402450, table_560990_entry, view_node_create_535ce0, sorted_entry_add_38_535c60; 3 Sprungtabellen als
// cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x51cc70
__declspec(naked) int __cdecl fn_51cc70() {
    __asm {
        sub esp, 0x84
        push ebx
        mov ebx, dword ptr [esp + 0x8c]
        push ebp
        mov ebp, dword ptr [esp + 0x98]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x81f
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_51d176
        jz L_51d16c
        lea eax, dword ptr [ebp - 0x1]
        cmp eax, 0x13
        ja L_51d2a3
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_51d2f4]
        cmp ecx, 0
        je L_51ccbb
        cmp ecx, 1
        je L_51cf78
        cmp ecx, 2
        je L_51d0ea
        cmp ecx, 3
        je L_51d04d
        cmp ecx, 4
        je L_51d151
        cmp ecx, 5
        je L_51d2a3
        int 3  // Sprungtabelle 0x51d2dc (6 Einträge), ecx vorher geprüft
    L_51ccbb:
        mov edx, dword ptr [esp + 0xa4]
        mov dword ptr [esi], edx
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
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea eax, dword ptr [esp + 0x24]
        push 0x0
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0x10]
        add esp, 0x4
        push edx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov ecx, dword ptr [ebx + 0x2c]
        push ecx
        push 0x0
        push 0x51d370
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0xc], eax
        add esp, 0x48
        mov edi, dword ptr [edx + 0x10]
        push 0x1
        mov eax, dword ptr [edi + 0x10]
        mov eax, dword ptr [eax + 0x4c]
        push eax
        mov dword ptr [esi + 0x28], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov ecx, dword ptr [esi + 0x28]
        push 0x1
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [esi + 0x28]
        push ebx
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [edi + 0xc]
        mov ecx, dword ptr [edi + 0x10]
        push 0x1
        mov ebp, dword ptr [eax + 0x20]
        mov eax, dword ptr [ecx + 0x20]
        push eax
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov edx, dword ptr [esi + 0x2c]
        push 0x1
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x2c]
        push ebx
        push eax
        call dword ptr [node_reparent_list_405710]
        fild dword ptr [ebp + 0x4c]
        add esp, 0x30
        fsubr dword ptr ds:[0x55c960]
        push 0x0
        push ecx
        mov ecx, dword ptr [esi + 0x2c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [rect_update_all_405600]
        mov eax, dword ptr [edi + 0x10]
        mov edx, dword ptr [edi + 0xc]
        push 0x1
        mov eax, dword ptr [eax + 0x24]
        mov ebp, dword ptr [edx + 0x24]
        push eax
        mov dword ptr [esi + 0x30], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov ecx, dword ptr [esi + 0x30]
        push 0x1
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [esi + 0x30]
        push ebx
        push edx
        call dword ptr [node_reparent_list_405710]
        fild dword ptr [ebp + 0x4c]
        mov eax, dword ptr [esi + 0x30]
        add esp, 0x24
        fsubr dword ptr ds:[0x55c960]
        push 0x0
        push ecx
        fstp dword ptr [esp]
        push eax
        call dword ptr [rect_update_all_405600]
        mov ecx, dword ptr [edi + 0xc]
        push 0x1
        push 0x0
        mov edx, dword ptr [ecx + 0x4c]
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [esi + 0x34], eax
        mov eax, dword ptr [edi + 0xc]
        push 0x2
        push 0x0
        mov ecx, dword ptr [eax + 0x4c]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [edx + 0x18]
        add eax, 0xd8
        push eax
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov dword ptr [esi + 0x14], eax
        mov ecx, dword ptr [eax + 0x4]
        push ecx
        call dword ptr [mission_text_load_51e130]
        add esp, 0x2c
        mov dword ptr [esi + 0x3c], eax
        test eax, eax
        mov dword ptr [esi + 0x18], 0x0
        jz L_51cef4
        mov ecx, dword ptr [esi + 0x38]
        mov edx, dword ptr [eax + 0x4]
        push ecx
        fild dword ptr [ecx + 0x18]
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0x14]
        push ecx
        fstp dword ptr [esp]
        push edx
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [text_lines_while_below_538d70]
        mov ecx, dword ptr [esi + 0x3c]
        mov edi, eax
        mov eax, dword ptr [esi + 0x38]
        add esp, 0xc
        mov edx, dword ptr [ecx + 0x4]
        fild dword ptr [eax + 0x14]
        fstp dword ptr [esp]
        push edx
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [repeat_538a30_until_done_538d30]
        add esp, 0xc
        cmp eax, edi
        mov dword ptr [esi + 0x20], eax
        jle L_51cef4
        sub eax, edi
        mov dword ptr [esi + 0x20], eax
    L_51cef4:
        lea eax, dword ptr [esi + 0x44]
        push esi
        push eax
        call dword ptr [tacmap_load_51d660]
        mov ecx, dword ptr [esi]
        push 0x1
        push 0x0
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0xc]
        mov ecx, dword ptr [eax + 0x20]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0x40], eax
        or eax, 0xffffffff
        add edx, 0xa8
        push eax
        push edx
        mov dword ptr [esi + 0xb44], 0x1
        mov dword ptr [esi + 0xb3c], eax
        mov dword ptr [esi + 0xb40], eax
        call dword ptr [entry1c_next_state1_52b520]
        push 0x0
        push esi
        mov dword ptr [esi + 0xb3c], eax
        call dword ptr [set_mode_b30_51e0c0]
        push 0x0
        push 0x0
        push 0x14
        push ebx
        call dword ptr [input_dispatch]
        push ebx
        call dword ptr [send_15_479fc0]
        add esp, 0x38
        mov dword ptr [esi + 0xb48], eax
        call dword ptr [frame_stats_warmup]
        mov ebp, dword ptr [esp + 0xa0]
        jmp L_51d2a3
    L_51cf78:
        mov eax, dword ptr [esi + 0xb48]
        push eax
        call dword ptr [send_15_479fc0]
        call dword ptr [sound_apply_volumes_4f5860]
        mov ecx, dword ptr [esi + 0x14]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [sample_free_5ba074_4f4520]
        mov eax, dword ptr [esi + 0x3c]
        xor edi, edi
        add esp, 0x8
        cmp eax, edi
        jz L_51cfad
        push eax
        call dword ptr [free_block_with_5_fields_51e4b0]
        add esp, 0x4
        mov dword ptr [esi + 0x3c], edi
    L_51cfad:
        mov eax, dword ptr [esi]
        push 0x1
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x44]
        push eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x28]
        mov edx, dword ptr [ecx]
        push edx
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x2c]
        mov edx, dword ptr [ecx]
        push edx
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x30]
        mov edx, dword ptr [ecx]
        push edx
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esi + 0x28]
        push edi
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [esi + 0x2c]
        push edi
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x30]
        push edi
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x38
        cmp eax, edi
        jz L_51d01e
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], edi
    L_51d01e:
        mov eax, dword ptr [esi + 0x8]
        cmp eax, edi
        jz L_51d031
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], edi
    L_51d031:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, edi
        jz L_51d2a3
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], edi
        jmp L_51d2a3
    L_51d04d:
        mov eax, dword ptr [esi + 0xb44]
        mov edi, 0x1
        cmp eax, edi
        jnz L_51d086
        mov ecx, dword ptr [esi + 0x14]
        mov dword ptr [esi + 0xb44], 0x0
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [sound_effect_load_4f42d0]
        mov eax, dword ptr [esi + 0x14]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [sound_play_dialogue_4f4c30]
        add esp, 0x8
        call dword ptr [sound_volumes_reapply_4f5810]
    L_51d086:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10]
        cmp dword ptr [esi + 0xb30], edi
        fstp dword ptr [esi + 0x10]
        jnz L_51d2a3
        call dword ptr [frame_seconds_get]
        fmul dword ptr [esi + 0xb38]
        fadd dword ptr [esi + 0xb34]
        fst dword ptr [esi + 0xb34]
        fcomp dword ptr ds:[0x55c324]
        fnstsw ax
        test ah, 0x1
        jz L_51d2a3
        mov edx, dword ptr [esi + 0xb40]
        mov dword ptr [esi + 0xb34], 0x3f800000
        mov dword ptr [esi + 0xb38], 0x0
        mov dword ptr [esi + 0xb3c], edx
        jmp L_51d2a3
    L_51d0ea:
        mov esi, dword ptr [esp + 0xa8]
        mov eax, dword ptr [esi]
        dec eax
        jnz L_51d2a3
        mov eax, dword ptr [esi + 0x29c]
        test eax, eax
        jle L_51d129
        lea eax, dword ptr [esp + 0x28]
        push 0x0
        push eax
        push 0x823
        push ebx
        mov dword ptr [esp + 0x48], 0x1d
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x29c]
        add esp, 0x10
        test eax, eax
    L_51d129:
        jge L_51d2a3
        lea ecx, dword ptr [esp + 0x28]
        push 0x0
        push ecx
        push 0x823
        push ebx
        mov dword ptr [esp + 0x48], 0x1e
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_51d2a3
    L_51d151:
        mov edx, dword ptr [esi]
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x44]
        push edx
        call dword ptr [obj_set_flag4_list_4056a0]
        add esp, 0x8
        jmp L_51d2a3
    L_51d16c:
        call dword ptr [call_4f4870_38_52b510]
        jmp L_51d2a3
    L_51d176:
        lea eax, dword ptr [ebp - 0x821]
        cmp eax, 0xd
        ja L_51d2a3
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_51d31c]
        cmp ecx, 0
        je L_51d2a3
        cmp ecx, 1
        je L_51d29e
        cmp ecx, 2
        je L_51d194
        cmp ecx, 3
        je L_51d27e
        cmp ecx, 4
        je L_51d2a3
        int 3  // Sprungtabelle 0x51d308 (5 Einträge), ecx vorher geprüft
    L_51d194:
        mov edx, dword ptr [esp + 0xa4]
        mov eax, dword ptr [edx + 0x10]
        add eax, -0xb
        cmp eax, 0x13
        ja L_51d2a3
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_51d350]
        cmp ecx, 0
        je L_51d1ee
        cmp ecx, 1
        je L_51d1fe
        cmp ecx, 2
        je L_51d239
        cmp ecx, 3
        je L_51d267
        cmp ecx, 4
        je L_51d20e
        cmp ecx, 5
        je L_51d227
        cmp ecx, 6
        je L_51d1b9
        cmp ecx, 7
        je L_51d1d2
        cmp ecx, 8
        je L_51d2a3
        int 3  // Sprungtabelle 0x51d32c (9 Einträge), ecx vorher geprüft
    L_51d1b9:
        mov eax, dword ptr [esi + 0x18]
        dec eax
        mov dword ptr [esi + 0x18], eax
        jns L_51d2a3
        mov dword ptr [esi + 0x18], 0x0
        jmp L_51d2a3
    L_51d1d2:
        mov edi, dword ptr [esi + 0x18]
        mov eax, dword ptr [esi + 0x20]
        inc edi
        mov ecx, edi
        mov dword ptr [esi + 0x18], edi
        cmp ecx, eax
        jle L_51d2a3
        mov dword ptr [esi + 0x18], eax
        jmp L_51d2a3
    L_51d1ee:
        push 0x0
        push esi
        call dword ptr [set_mode_b30_51e0c0]
        add esp, 0x8
        jmp L_51d2a3
    L_51d1fe:
        push 0x1
        push esi
        call dword ptr [set_mode_b30_51e0c0]
        add esp, 0x8
        jmp L_51d2a3
    L_51d20e:
        mov edi, dword ptr [esi + 0x1c]
        mov eax, dword ptr [esi + 0x24]
        inc edi
        mov ecx, edi
        mov dword ptr [esi + 0x1c], edi
        cmp ecx, eax
        jle L_51d2a3
        mov dword ptr [esi + 0x1c], eax
        jmp L_51d2a3
    L_51d227:
        mov eax, dword ptr [esi + 0x1c]
        dec eax
        mov dword ptr [esi + 0x1c], eax
        jns L_51d2a3
        mov dword ptr [esi + 0x1c], 0x0
        jmp L_51d2a3
    L_51d239:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 0xb3c]
        add eax, 0xa8
        push edx
        push eax
        call dword ptr [entry1c_prev_state1_52b550]
    L_51d24d:
        add esp, 0x8
        cmp eax, -0x1
        jz L_51d2a3
        mov dword ptr [esi + 0xb40], eax
        mov dword ptr [esi + 0xb38], 0xc0400000
        jmp L_51d2a3
    L_51d267:
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [esi + 0xb3c]
        add edx, 0xa8
        push ecx
        push edx
        call dword ptr [entry1c_next_state1_52b520]
        jmp L_51d24d
    L_51d27e:
        mov eax, dword ptr [esp + 0xa4]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_51d2a3
    L_51d29e:
        call dword ptr [call_4f4870_37_52b500]
    L_51d2a3:
        mov eax, dword ptr [esp + 0xa4]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0xb4]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0xa8]
        push edx
        push ebx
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
RE_HOOK(0x51cc70, fn_51cc70, "81 ec 84 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x2a (eingetragen in text_51.cpp, table_register_2a_51e4f0), nur als
// Direktwert erreichbar. Ruft u. a. sub_402450, table_560990_entry, view_node_create_535ce0,
// sorted_entry_add_38_535c60; 3 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x51e550
__declspec(naked) int __cdecl entry_2a_message_51e550(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x84
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x90]
        push esi
        push edi
        mov eax, dword ptr [ebp + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0xa0]
        cmp eax, 0x81f
        ja L_51eb2a
        jz L_51eb20
        dec eax
        cmp eax, 0x13
        ja L_51ec11
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_51ec68]
        cmp ecx, 0
        je L_51e598
        cmp ecx, 1
        je L_51e7fd
        cmp ecx, 2
        je L_51ea3b
        cmp ecx, 3
        je L_51e8b4
        cmp ecx, 4
        je L_51eb04
        cmp ecx, 5
        je L_51ec11
        int 3  // Sprungtabelle 0x51ec50 (6 Einträge), ecx vorher geprüft
    L_51e598:
        mov edx, dword ptr [esp + 0xa4]
        mov esi, dword ptr [esp + 0xa8]
        lea edi, dword ptr [ebx + 0x30]
        mov ecx, 0xa9
        mov dword ptr [ebx], ebp
        mov dword ptr [ebx + 0x4], edx
        rep movsd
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
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea eax, dword ptr [esp + 0x24]
        push 0x0
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0x10]
        add esp, 0x4
        push edx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x8], eax
        mov ecx, dword ptr [ebp + 0x2c]
        push ecx
        push 0x0
        push 0x51ecc0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        mov dword ptr [ebx + 0xc], eax
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [ebx + 0x4]
        mov dword ptr [ebx + 0x10], eax
        add esp, 0x48
        mov esi, dword ptr [edx + 0x10]
        push 0x1
        mov eax, dword ptr [esi + 0x10]
        mov eax, dword ptr [eax + 0x50]
        push eax
        mov dword ptr [ebx + 0x20], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        mov ecx, dword ptr [ebx + 0x20]
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [ebx + 0x20]
        push ebp
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [esi + 0x10]
        push 0x0
        mov ecx, dword ptr [eax + 0x44]
        push ecx
        call dword ptr [obj_set_flag4_list_4056a0]
        mov edx, dword ptr [esi + 0x10]
        add esp, 0x20
        mov eax, dword ptr [edx + 0x34]
        push 0x0
        push 0x11
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        mov ecx, dword ptr [esi + 0x10]
        push 0x0
        mov eax, dword ptr [ecx + 0x7c]
        push eax
        mov dword ptr [ebx + 0x24], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov edx, dword ptr [ebx + 0x24]
        push 0x1
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0x24]
        push ebp
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esi + 0xc]
        mov eax, dword ptr [ebx + 0x24]
        add esp, 0x20
        mov edx, dword ptr [ecx + 0x7c]
        push 0x0
        push ecx
        fild dword ptr [edx + 0x4c]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp]
        push eax
        call dword ptr [rect_update_all_405600]
        mov ecx, dword ptr [ebx + 0x4]
        push 0x3d
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0x58af28
        call dword ptr [table_resolve_4037b0]
        mov eax, dword ptr [ebx + 0x4]
        mov ecx, dword ptr [eax + 0x18]
        add ecx, 0xd8
        push ecx
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov dword ptr [ebx + 0x14], eax
        mov edx, dword ptr [eax + 0x4]
        push edx
        call dword ptr [mission_text_load_51e130]
        add esp, 0x20
        mov dword ptr [ebx + 0x28], eax
        test eax, eax
        mov dword ptr [ebx + 0x18], 0x0
        jz L_51e7b9
        mov ecx, dword ptr ds:[0x58af34]
        mov eax, dword ptr [eax + 0x8]
        push ecx
        fild dword ptr [ecx + 0x18]
        lea esi, dword ptr [ecx + 0x14]
        fstp dword ptr [esp]
        fild dword ptr [esi]
        push ecx
        fstp dword ptr [esp]
        push eax
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [text_lines_while_below_538d70]
        fild dword ptr [esi]
        mov ecx, dword ptr [ebx + 0x28]
        add esp, 0xc
        mov edi, eax
        mov edx, dword ptr [ecx + 0x8]
        fstp dword ptr [esp]
        push edx
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [repeat_538a30_until_done_538d30]
        add esp, 0xc
        cmp eax, edi
        mov dword ptr [ebx + 0x1c], eax
        jle L_51e7b9
        sub eax, edi
        mov dword ptr [ebx + 0x1c], eax
    L_51e7b9:
        push 0x6
        mov dword ptr [ebx + 0x30c], 0x1
        call dword ptr [sound_stream_play_4f5260]
        push ebx
        call dword ptr [debriefing_score_platoon_51f9b0]
        push ebp
        mov dword ptr [ebx + 0x2f4], 0xffffffff
        mov dword ptr [ebx + 0x2d8], 0x0
        call dword ptr [send_15_479fc0]
        add esp, 0xc
        mov dword ptr [ebx + 0x308], eax
        call dword ptr [frame_stats_warmup]
        jmp L_51ec11
    L_51e7fd:
        mov eax, dword ptr [ebx + 0x308]
        push eax
        call dword ptr [send_15_479fc0]
        push ebx
        call dword ptr [replace_field18_by_field304_51fce0]
        call dword ptr [sound_stream_close_all_4f5230]
        mov ecx, dword ptr [ebx + 0x14]
        mov edx, dword ptr [ecx + 0x20]
        push edx
        call dword ptr [sample_free_5ba074_4f4520]
        add esp, 0xc
        call dword ptr [sound_apply_volumes_4f5860]
        mov eax, dword ptr [ebx + 0x28]
        xor esi, esi
        cmp eax, esi
        jz L_51e83d
        push eax
        call dword ptr [free_block_with_5_fields_51e4b0]
        add esp, 0x4
        mov dword ptr [ebx + 0x28], esi
    L_51e83d:
        mov eax, dword ptr [ebx + 0x4]
        mov edx, dword ptr [ebx + 0x20]
        mov ecx, dword ptr [eax]
        push ecx
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [ebx + 0x4]
        mov edx, dword ptr [ebx + 0x24]
        mov ecx, dword ptr [eax]
        push ecx
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [ebx + 0x20]
        push esi
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [ebx + 0x24]
        push esi
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0x10]
        add esp, 0x20
        cmp eax, esi
        jz L_51e885
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x10], esi
    L_51e885:
        mov eax, dword ptr [ebx + 0xc]
        cmp eax, esi
        jz L_51e898
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], esi
    L_51e898:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, esi
        jz L_51ec11
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], esi
        jmp L_51ec11
    L_51e8b4:
        mov eax, dword ptr [ebx + 0x30c]
        mov edi, 0x1
        cmp eax, edi
        jnz L_51e8ed
        mov edx, dword ptr [ebx + 0x14]
        xor esi, esi
        mov dword ptr [ebx + 0x30c], esi
        mov eax, dword ptr [edx + 0x20]
        push eax
        call dword ptr [sound_effect_load_4f42d0]
        mov ecx, dword ptr [ebx + 0x14]
        mov edx, dword ptr [ecx + 0x20]
        push edx
        call dword ptr [sound_play_dialogue_4f4c30]
        add esp, 0x8
        call dword ptr [sound_volumes_reapply_4f5810]
        jmp L_51e8ef
    L_51e8ed:
        xor esi, esi
    L_51e8ef:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x2e8]
        fstp dword ptr [ebx + 0x2e8]
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x2ec]
        mov eax, dword ptr [ebx + 0x2d8]
        sub eax, esi
        fstp dword ptr [ebx + 0x2ec]
        jz L_51e9f1
        dec eax
        jz L_51e9e3
        dec eax
        jnz L_51ec11
        mov eax, dword ptr [ebx + 0x304]
        fild dword ptr [eax + 0x158]
        fcom dword ptr [ebx + 0x2fc]
        fnstsw ax
        test ah, 0x1
        jz L_51e98d
        fstp st
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c52c]
        mov ecx, dword ptr [ebx + 0x304]
        fsubr dword ptr [ebx + 0x2fc]
        fst dword ptr [ebx + 0x2fc]
        fild dword ptr [ecx + 0x158]
        fstp dword ptr [esp + 0x10]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x1
        jz L_51ec11
        mov edx, dword ptr [esp + 0x10]
        mov dword ptr [ebx + 0x2fc], edx
        jmp L_51ec11
    L_51e98d:
        fcomp dword ptr [ebx + 0x2fc]
        fnstsw ax
        test ah, 0x41
        jnz L_51ec11
        call dword ptr [frame_seconds_get]
        fmul dword ptr ds:[0x55c52c]
        mov eax, dword ptr [ebx + 0x304]
        fadd dword ptr [ebx + 0x2fc]
        fst dword ptr [ebx + 0x2fc]
        fild dword ptr [eax + 0x158]
        fstp dword ptr [esp + 0x10]
        fcomp dword ptr [esp + 0x10]
        fnstsw ax
        test ah, 0x41
        jnz L_51ec11
        mov ecx, dword ptr [esp + 0x10]
        mov dword ptr [ebx + 0x2fc], ecx
        jmp L_51ec11
    L_51e9e3:
        push ebx
        call dword ptr [obj_mode_update_51f6e0]
        add esp, 0x4
        jmp L_51ec11
    L_51e9f1:
        fld dword ptr [ebx + 0x2e8]
        fcomp dword ptr ds:[0x55c358]
        fnstsw ax
        test ah, 0x41
        jnz L_51ec11
        push edi
        push ebx
        mov dword ptr [ebx + 0x2e8], esi
        mov dword ptr [ebx + 0x2ec], esi
        mov dword ptr [ebx + 0x2d8], edi
        call dword ptr [advance_item_slot_51f8c0]
        add esp, 0x8
        cmp eax, -0x1
        jnz L_51ec11
        push ebx
        call dword ptr [obj_mode_init_51fd40]
        add esp, 0x4
        jmp L_51ec11
    L_51ea3b:
        mov esi, dword ptr [esp + 0xa8]
        mov eax, dword ptr [esi]
        dec eax
        jz L_51eaad
        dec eax
        jnz L_51ec11
        push 0x1
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jz L_51ea72
        push 0x39
        push esi
        call dword ptr [table_284_not_280_5334a0]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_51ec11
    L_51ea72:
        cmp dword ptr [ebx + 0x2d8], 0x2
        jz L_51ec11
        push 0x0
        push ebx
        call dword ptr [advance_item_slot_51f8c0]
        add esp, 0x8
        cmp eax, -0x1
        jz L_51ea9f
    L_51ea8f:
        push 0x0
        push ebx
        call dword ptr [advance_item_slot_51f8c0]
        add esp, 0x8
        cmp eax, -0x1
        jnz L_51ea8f
    L_51ea9f:
        push ebx
        call dword ptr [obj_mode_init_51fd40]
        add esp, 0x4
        jmp L_51ec11
    L_51eaad:
        mov eax, dword ptr [esi + 0x29c]
        test eax, eax
        jle L_51eadc
        lea edx, dword ptr [esp + 0x28]
        push 0x0
        push edx
        push 0x823
        push ebp
        mov dword ptr [esp + 0x48], 0x1f
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x29c]
        add esp, 0x10
        test eax, eax
    L_51eadc:
        jge L_51ec11
        lea eax, dword ptr [esp + 0x28]
        push 0x0
        push eax
        push 0x823
        push ebp
        mov dword ptr [esp + 0x48], 0x20
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_51ec11
    L_51eb04:
        mov ecx, dword ptr [ebx + 0x4]
        push 0x0
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x44]
        push ecx
        call dword ptr [obj_set_flag4_list_4056a0]
        add esp, 0x8
        jmp L_51ec11
    L_51eb20:
        call dword ptr [call_4f4870_38_52b510]
        jmp L_51ec11
    L_51eb2a:
        add eax, 0xfffff7df
        cmp eax, 0xd
        ja L_51ec11
        xor edx, edx
        mov dl, byte ptr [eax + re_sw_51ec90]
        cmp edx, 0
        je L_51ec0c
        cmp edx, 1
        je L_51ec11
        cmp edx, 2
        je L_51eb47
        cmp edx, 3
        je L_51ebec
        cmp edx, 4
        je L_51ec11
        int 3  // Sprungtabelle 0x51ec7c (5 Einträge), edx vorher geprüft
    L_51eb47:
        mov eax, dword ptr [esp + 0xa4]
        mov esi, dword ptr [eax + 0x10]
        lea eax, dword ptr [esi - 0x1f]
        cmp eax, 0xf
        ja L_51ec11
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_51ecac]
        cmp ecx, 0
        je L_51eb6c
        cmp ecx, 1
        je L_51eb85
        cmp ecx, 2
        je L_51eb9a
        int 3  // Sprungtabelle 0x51eca0 (3 Einträge), ecx vorher geprüft
    L_51eb6c:
        mov eax, dword ptr [ebx + 0x18]
        dec eax
        mov dword ptr [ebx + 0x18], eax
        jns L_51ec11
        mov dword ptr [ebx + 0x18], 0x0
        jmp L_51ec11
    L_51eb85:
        mov esi, dword ptr [ebx + 0x18]
        mov eax, dword ptr [ebx + 0x1c]
        inc esi
        mov ecx, esi
        mov dword ptr [ebx + 0x18], esi
        cmp ecx, eax
        jle L_51ec11
        mov dword ptr [ebx + 0x18], eax
        jmp L_51ec11
    L_51eb9a:
        mov ebx, dword ptr [ebx + 0x304]
        call dword ptr [global_56d318_addr]
        lea edx, dword ptr [esi + esi*2 - 0x63]
        lea esi, dword ptr [eax + edx*4]
        mov eax, dword ptr [eax + edx*4]
        push eax
        push ebx
        call dword ptr [value_248_by_entry_4b1750]
        add esp, 0x8
        cmp eax, 0x1
        jnz L_51ebde
        mov ecx, dword ptr [esi + 0x8]
        mov eax, dword ptr [ebx + 0x158]
        add eax, ecx
        mov dword ptr [ebx + 0x158], eax
        mov edx, dword ptr [esi]
        mov dword ptr [ebx + edx*4 + 0x248], 0x0
        jmp L_51ec11
    L_51ebde:
        mov eax, dword ptr [esi]
        push eax
        push ebx
        call dword ptr [entry_56d318_take_4b1880]
        add esp, 0x8
        jmp L_51ec11
    L_51ebec:
        mov ecx, dword ptr [esp + 0xa4]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_51ec11
    L_51ec0c:
        call dword ptr [call_4f4870_37_52b500]
    L_51ec11:
        mov ecx, dword ptr [esp + 0xa0]
        mov edx, dword ptr [esp + 0xa4]
        sub esp, 0xc
        mov eax, esp
        mov dword ptr [eax], ecx
        mov ecx, dword ptr [esp + 0xb4]
        mov dword ptr [eax + 0x4], edx
        mov edx, dword ptr [esp + 0xa8]
        push edx
        push ebp
        mov dword ptr [eax + 0x8], ecx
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
RE_HOOK(0x51e550, entry_2a_message_51e550, "81 ec 84 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x2c (eingetragen in text_52.cpp, register_entry_2c_520170), nur als
// Direktwert erreichbar. Ruft u. a. chain_405570, node_reparent_list_405710, input_dispatch_82f_all_4055b0,
// timer_delete; Texte "%s_%s"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x5201d0
__declspec(naked) int __cdecl entry_2c_message_5201d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x120
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x134]
        push esi
        mov esi, dword ptr [esp + 0x130]
        cmp ebp, 0x821
        push edi
        mov eax, dword ptr [esi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_520557
        jz L_52054d
        cmp ebp, 0x8
        ja L_52051a
        jz L_52050a
        mov eax, ebp
        dec eax
        jz L_52030d
        dec eax
        jnz L_5202d6
        lea ebp, dword ptr [ebx + 0x1c]
        mov dword ptr [esp + 0x10], 0x24
    L_52022a:
        mov ecx, dword ptr [ebp]
        push ecx
        call dword ptr [chain_405570]
        mov edx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        add esp, 0x4
        mov edx, dword ptr [edx + 0x64]
        add ebp, 0x4
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea edi, dword ptr [eax + 0x94]
        mov eax, dword ptr [esp + 0x10]
        lea esi, dword ptr [edx + 0x68]
        mov ecx, 0xd
        dec eax
        rep movsd
        mov dword ptr [esp + 0x10], eax
        jnz L_52022a
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [eax]
        push ecx
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [ebx + 0x18]
        xor esi, esi
        push esi
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x10
        cmp eax, esi
        jz L_5202a2
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], esi
    L_5202a2:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, esi
        jz L_5202b5
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], esi
    L_5202b5:
        mov eax, dword ptr [ebx + 0x4]
        cmp eax, esi
        jz L_5202c8
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x4], esi
    L_5202c8:
        mov esi, dword ptr [esp + 0x134]
    L_5202cf:
        mov ebp, dword ptr [esp + 0x13c]
    L_5202d6:
        mov edx, dword ptr [esp + 0x140]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x150]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x144]
        push ecx
        push esi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x120
        ret
    L_52030d:
        mov ecx, dword ptr [esp + 0x140]
        mov dword ptr [ebx + 0x10], esi
        mov dword ptr [ebx], ecx
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x28]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x2c]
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
        lea eax, dword ptr [esp + 0x38]
        push edx
        push eax
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x4], eax
        mov edx, dword ptr [esi + 0x2c]
        push edx
        push 0x0
        push 0x5207d0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push esi
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx + 0xc], eax
        mov eax, dword ptr [ebx]
        add esp, 0x48
        mov eax, dword ptr [eax + 0x10]
        push 0x1
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax + 0xc]
        mov eax, dword ptr [edx + 0x48]
        mov edi, dword ptr [ecx + 0x48]
        push eax
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov eax, dword ptr [ebx + 0x18]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        fild dword ptr [edi + 0x4c]
        add esp, 0x10
        fsubr dword ptr ds:[0x55c960]
        push 0x0
        push ecx
        mov ecx, dword ptr [ebx + 0x18]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [rect_update_all_405600]
        mov edx, dword ptr [ebx + 0x18]
        push 0x3fc00000
        push edx
        call dword ptr [list_set_obj_48_405670]
        mov eax, dword ptr [ebx + 0x18]
        push esi
        push eax
        call dword ptr [node_reparent_list_405710]
        add esp, 0x1c
        xor esi, esi
        lea edi, dword ptr [ebx + 0x1c]
        mov dword ptr [esp + 0x14], esi
        lea ebp, dword ptr [ebx + 0xac]
        mov dword ptr [esp + 0x10], edi
        jmp L_52045e
    L_520456:
        mov esi, dword ptr [esp + 0x14]
        mov edi, dword ptr [esp + 0x10]
    L_52045e:
        mov edx, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [esi + 0x55]
        push ecx
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov dword ptr [edi], eax
        mov dword ptr [eax + 0x64], ebp
        mov eax, dword ptr [edi]
        push eax
        call dword ptr [chain_405570]
        mov dword ptr [ebp + 0x9c], esi
        lea esi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        mov edi, ebp
        rep movsd
        lea esi, dword ptr [eax + 0x60]
        lea edi, dword ptr [ebp + 0x34]
        mov ecx, 0xd
        add esp, 0xc
        rep movsd
        lea esi, dword ptr [eax + 0x94]
        lea edi, dword ptr [ebp + 0x68]
        mov ecx, 0xd
        add ebp, 0xa0
        rep movsd
        mov ecx, dword ptr [eax + 0x8]
        mov esi, dword ptr [esp + 0x10]
        and ch, 0xfe
        mov dword ptr [eax + 0x24], 0xffc8c8c8
        or ch, 0x2
        mov dword ptr [eax + 0x20], 0xffc8c8ff
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x14]
        inc eax
        add esi, 0x4
        cmp eax, 0x24
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], esi
        jl L_520456
        mov edx, dword ptr [esp + 0x134]
        push 0x0
        push 0x0
        push 0x14
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [frame_stats_warmup]
        jmp L_5202c8
    L_52050a:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x14]
        fstp dword ptr [ebx + 0x14]
        jmp L_5202d6
    L_52051a:
        cmp ebp, 0x14
        jz L_520535
        cmp ebp, 0x81f
        jnz L_5202d6
        call dword ptr [call_4f4870_38_52b510]
        jmp L_5202d6
    L_520535:
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr [ebx + 0x18]
        push ebx
        mov edx, dword ptr [ecx + 0x18]
        push edx
        push eax
        call dword ptr [copy_entry_states_5208e0]
        add esp, 0xc
        jmp L_5202d6
    L_52054d:
        call dword ptr [call_4f4870_37_52b500]
        jmp L_5202d6
    L_520557:
        lea eax, dword ptr [ebp - 0x822]
        cmp eax, 0xc
        ja L_5202d6
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_5207b8]
        cmp ecx, 0
        je L_5202d6
        cmp ecx, 1
        je L_52066f
        cmp ecx, 2
        je L_5206c6
        cmp ecx, 3
        je L_5206e3
        cmp ecx, 4
        je L_520575
        cmp ecx, 5
        je L_5202d6
        int 3  // Sprungtabelle 0x5207a0 (6 Einträge), ecx vorher geprüft
    L_520575:
        mov edx, dword ptr [esp + 0x140]
        mov eax, dword ptr [edx + 0x10]
        cmp eax, 0x55
        jl L_520656
        cmp eax, 0x79
        jg L_520656
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [ecx + 0x18]
        mov edi, dword ptr [edx + eax*4 + 0x10]
        test edi, edi
        jz L_52063e
        mov eax, dword ptr [edi + 0x54]
        push edi
        push eax
        call dword ptr [locale_text_1a7]
        add esp, 0x4
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push 0x56c64c
        push ecx
        call dword ptr [crt_sprintf]
        mov edi, dword ptr [edi + 0x88]
        add esp, 0x10
        cmp edi, -0x1
        jz L_52062c
        push edi
        push 0x0
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        test eax, eax
        jz L_52062c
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
        lea edx, dword ptr [esp + 0x30]
        mov esi, edi
        mov ebx, ecx
        mov edi, edx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, ebx
        dec edi
        shr ecx, 0x2
        rep movsd
        mov ebp, dword ptr [esp + 0x13c]
        mov ecx, ebx
        and ecx, 0x3
        rep movsb
        mov esi, dword ptr [esp + 0x134]
    L_52062c:
        lea eax, dword ptr [esp + 0x30]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x4
        jmp L_5202d6
    L_52063e:
        push 0x405
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x8
        jmp L_5202d6
    L_520656:
        push eax
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_5202d6
    L_52066f:
        mov ecx, dword ptr [esp + 0x144]
        mov eax, dword ptr [esp + 0x140]
        push ecx
        push eax
        mov edi, dword ptr [eax + 0x64]
        call dword ptr [input_dispatch_16_47a150]
        mov edx, dword ptr [ebx]
        push 0x0
        mov dword ptr [edx + 0x1810], 0x1
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr [edi + 0x9c]
        mov edx, dword ptr [ecx + 0x18]
        mov eax, dword ptr [edx + eax*4 + 0x164]
        mov edx, dword ptr [esi + 0x14]
        mov ecx, dword ptr [eax + 0x40]
        push ecx
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x18
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x120
        ret
    L_5206c6:
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_16_47a150]
        mov eax, dword ptr [ebx]
        add esp, 0x8
        mov dword ptr [eax + 0x1810], 0x0
        jmp L_5202d6
    L_5206e3:
        mov edi, dword ptr [esp + 0x140]
        push edi
        call dword ptr [chain_405570]
        mov ecx, dword ptr [esp + 0x148]
        push ecx
        call dword ptr [chain_405570]
        mov edx, dword ptr [esp + 0x14c]
        mov ebp, dword ptr [edi + 0x64]
        mov eax, dword ptr [ebx]
        mov edi, dword ptr [edi + 0x10]
        mov ecx, dword ptr [edx + 0x64]
        mov edx, dword ptr [ebp + 0x9c]
        mov eax, dword ptr [eax + 0x18]
        add esp, 0x8
        cmp edi, 0x4c
        mov dword ptr [esp + 0x14], ecx
        mov edx, dword ptr [eax + edx*4 + 0x164]
        mov dword ptr [esp + 0x10], edx
        mov edx, dword ptr [ecx + 0x9c]
        mov edx, dword ptr [eax + edx*4 + 0x164]
        mov dword ptr [esp + 0x18], edx
        jz L_52074a
        cmp edi, 0x4d
        jz L_52074a
        cmp edi, 0x4e
        jnz L_52075c
    L_52074a:
        mov ecx, dword ptr [esp + 0x10]
        push ecx
        push eax
        call dword ptr [unit_reset_field50_notify_4b1360]
        mov ecx, dword ptr [esp + 0x1c]
        add esp, 0x8
    L_52075c:
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [ebp + 0x9c]
        mov edi, dword ptr [esp + 0x18]
        push 0x0
        mov eax, dword ptr [eax + 0x18]
        push 0x0
        push 0x14
        mov dword ptr [eax + edx*4 + 0x164], edi
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [ecx + 0x9c]
        mov eax, dword ptr [edx + 0x18]
        mov edx, dword ptr [esp + 0x1c]
        mov dword ptr [eax + ecx*4 + 0x164], edx
        mov eax, dword ptr [esi + 0x14]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_5202cf
    }
}
RE_HOOK(0x5201d0, entry_2c_message_5201d0, "81 ec 20 01 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x2b (eingetragen in text_52.cpp, register_entry_2b_520b00), nur als
// Direktwert erreichbar. Ruft u. a. chain_405570, node_reparent_list_405710, input_dispatch_82f_all_4055b0,
// timer_delete; Texte "%s_%s"; 2 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x520b60
__declspec(naked) int __cdecl entry_2b_message_520b60(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x120
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x134]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x134]
        cmp ebp, 0x821
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        ja L_520ece
        jz L_520ec4
        cmp ebp, 0x8
        ja L_520e91
        jz L_520e81
        mov eax, ebp
        dec eax
        jz L_520c61
        dec eax
        jnz L_52130b
        lea ebp, dword ptr [ebx + 0x1c]
        mov dword ptr [esp + 0x14], 0x15
    L_520bba:
        mov ecx, dword ptr [ebp]
        push ecx
        call dword ptr [chain_405570]
        mov edx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        add esp, 0x4
        mov edx, dword ptr [edx + 0x64]
        add ebp, 0x4
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea edi, dword ptr [eax + 0x94]
        mov eax, dword ptr [esp + 0x14]
        lea esi, dword ptr [edx + 0x68]
        mov ecx, 0xd
        dec eax
        rep movsd
        mov dword ptr [esp + 0x14], eax
        jnz L_520bba
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [ebx + 0x18]
        mov ecx, dword ptr [eax]
        push ecx
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [ebx + 0x18]
        xor esi, esi
        push esi
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x10
        cmp eax, esi
        jz L_520c32
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], esi
    L_520c32:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, esi
        jz L_520c45
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], esi
    L_520c45:
        mov eax, dword ptr [ebx + 0x4]
        cmp eax, esi
        jz L_5212fd
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x4], esi
        jmp L_5212fd
    L_520c61:
        mov ecx, dword ptr [esp + 0x140]
        mov dword ptr [ebx + 0x10], edi
        mov dword ptr [ebx], ecx
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x28]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x2c]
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
        lea eax, dword ptr [esp + 0x38]
        push edx
        push eax
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x4], eax
        mov edx, dword ptr [edi + 0x2c]
        push edx
        push 0x0
        push 0x5213a0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push edi
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx + 0xc], eax
        mov eax, dword ptr [ebx]
        add esp, 0x48
        mov eax, dword ptr [eax + 0x10]
        push 0x1
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax + 0xc]
        mov eax, dword ptr [edx + 0x44]
        mov esi, dword ptr [ecx + 0x44]
        push eax
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov eax, dword ptr [ebx + 0x18]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        fild dword ptr [esi + 0x50]
        add esp, 0xc
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        fild dword ptr [esi + 0x4c]
        push ecx
        mov ecx, dword ptr [ebx + 0x18]
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [rect_update_all_405600]
        mov edx, dword ptr [ebx + 0x18]
        push 0x3fc00000
        push edx
        call dword ptr [list_set_obj_48_405670]
        mov eax, dword ptr [ebx + 0x18]
        push edi
        push eax
        call dword ptr [node_reparent_list_405710]
        mov edi, 0x24
        lea esi, dword ptr [ebx + 0x1c]
        add esp, 0x1c
        mov dword ptr [esp + 0x14], edi
        lea ebp, dword ptr [ebx + 0x70]
        mov dword ptr [esp + 0x10], esi
        jmp L_520dbc
    L_520db4:
        mov esi, dword ptr [esp + 0x10]
        mov edi, dword ptr [esp + 0x14]
    L_520dbc:
        mov edx, dword ptr [ebx + 0x18]
        lea ecx, dword ptr [edi + 0x16]
        push ecx
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov dword ptr [esi], eax
        mov dword ptr [eax + 0x64], ebp
        mov eax, dword ptr [esi]
        push eax
        call dword ptr [chain_405570]
        mov dword ptr [ebp + 0x9c], edi
        lea esi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        mov edi, ebp
        rep movsd
        lea esi, dword ptr [eax + 0x60]
        lea edi, dword ptr [ebp + 0x34]
        mov ecx, 0xd
        add esp, 0xc
        rep movsd
        lea esi, dword ptr [eax + 0x94]
        lea edi, dword ptr [ebp + 0x68]
        mov ecx, 0xd
        add ebp, 0xa0
        rep movsd
        mov ecx, dword ptr [eax + 0x8]
        mov edi, dword ptr [esp + 0x10]
        and ch, 0xfe
        mov dword ptr [eax + 0x24], 0xffc8c8c8
        or ch, 0x2
        mov dword ptr [eax + 0x20], 0xffc8c8ff
        mov dword ptr [eax + 0x8], ecx
        mov eax, dword ptr [esp + 0x14]
        add edi, 0x4
        inc eax
        mov dword ptr [esp + 0x14], eax
        add eax, -0x24
        cmp eax, 0x15
        mov dword ptr [esp + 0x10], edi
        jl L_520db4
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [edx + 0x18]
        add eax, 0xd8
        push eax
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov ecx, dword ptr [esp + 0x138]
        mov dword ptr [ebx + 0xd90], eax
        push 0x0
        push 0x1
        mov edx, dword ptr [ecx + 0x14]
        push 0x14
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x14
        call dword ptr [frame_stats_warmup]
        jmp L_5212fd
    L_520e81:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x14]
        fstp dword ptr [ebx + 0x14]
        jmp L_52130b
    L_520e91:
        cmp ebp, 0x14
        jz L_520eac
        cmp ebp, 0x81f
        jnz L_52130b
        call dword ptr [call_4f4870_38_52b510]
        jmp L_52130b
    L_520eac:
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [ebx + 0x18]
        push ebx
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        push edx
        call dword ptr [entries_apply_5215c0]
        add esp, 0xc
        jmp L_52130b
    L_520ec4:
        call dword ptr [call_4f4870_37_52b500]
        jmp L_52130b
    L_520ece:
        lea eax, dword ptr [ebp - 0x822]
        cmp eax, 0xc
        ja L_52130b
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_521360]
        cmp ecx, 0
        je L_52130b
        cmp ecx, 1
        je L_520eec
        cmp ecx, 2
        je L_5210dd
        cmp ecx, 3
        je L_521134
        cmp ecx, 4
        je L_521151
        cmp ecx, 5
        je L_520fe0
        cmp ecx, 6
        je L_52130b
        int 3  // Sprungtabelle 0x521344 (7 Einträge), ecx vorher geprüft
    L_520eec:
        mov edx, dword ptr [esp + 0x140]
        mov eax, dword ptr [edx + 0x10]
        lea esi, dword ptr [eax - 0x2f]
        cmp esi, 0xb
        ja L_52130b
        xor ecx, ecx
        mov cl, byte ptr [esi + re_sw_521388]
        cmp ecx, 0
        je L_520f11
        cmp ecx, 1
        je L_520f4c
        cmp ecx, 2
        je L_520f69
        cmp ecx, 3
        je L_520f7e
        cmp ecx, 4
        je L_520fad
        cmp ecx, 5
        je L_52130b
        int 3  // Sprungtabelle 0x521370 (6 Einträge), ecx vorher geprüft
    L_520f11:
        mov eax, dword ptr [ebx]
        mov ecx, dword ptr [eax + 0x1814]
        inc ecx
        mov dword ptr [eax + 0x1814], ecx
        mov ebx, dword ptr [ebx]
        cmp dword ptr [ebx + 0x1814], 0x5
        jnz L_520f35
        mov dword ptr [ebx + 0x1814], 0x0
    L_520f35:
        mov edx, dword ptr [edi + 0x14]
        push 0x0
        push 0x0
        push 0x14
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_52130b
    L_520f4c:
        push ebx
        call dword ptr [autoselect_squad_521ae0]
        mov eax, dword ptr [edi + 0x14]
        push 0x0
        push 0x0
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x14
        jmp L_52130b
    L_520f69:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [ecx + 0x18]
        mov eax, dword ptr [edx + eax*4 + 0x16c]
        push eax
        push ebx
        call dword ptr [entry_apply_side_down_521970]
        jmp L_520f91
    L_520f7e:
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [ecx + 0x18]
        mov eax, dword ptr [edx + eax*4 + 0x160]
        push eax
        push ebx
        call dword ptr [entry_apply_side_up_521920]
    L_520f91:
        add esp, 0x8
        cmp eax, -0x1
        jnz L_520f35
        mov ecx, dword ptr [esp + 0x140]
        push 0x0
        push ecx
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        jmp L_520f35
    L_520fad:
        mov eax, dword ptr [ebx]
        push 0x0
        mov ecx, dword ptr [eax + 0x18]
        mov edx, dword ptr [ecx + 0x1f4]
        mov ecx, dword ptr [edi + 0x14]
        mov eax, dword ptr [edx + 0x40]
        push eax
        push 0x15
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0x14]
        push 0x0
        push 0x0
        push 0x14
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_52130b
    L_520fe0:
        mov eax, dword ptr [esp + 0x140]
        mov eax, dword ptr [eax + 0x10]
        cmp eax, 0x3a
        jl L_5210c4
        cmp eax, 0x4e
        jg L_5210c4
        mov ecx, dword ptr [ebx]
        mov edx, dword ptr [ecx + 0x18]
        mov esi, dword ptr [edx + eax*4 + 0x10c]
        test esi, esi
        jz L_5210ac
        mov eax, dword ptr [esi + 0x54]
        push esi
        push eax
        call dword ptr [locale_text_1a7]
        add esp, 0x4
        lea ecx, dword ptr [esp + 0x34]
        push eax
        push 0x56c64c
        push ecx
        call dword ptr [crt_sprintf]
        mov esi, dword ptr [esi + 0x88]
        add esp, 0x10
        cmp esi, -0x1
        jz L_52109a
        push esi
        push 0x0
        call dword ptr [locale_get_string_offset]
        add esp, 0x8
        test eax, eax
        jz L_52109a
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
        lea edx, dword ptr [esp + 0x30]
        mov esi, edi
        mov ebx, ecx
        mov edi, edx
        or ecx, 0xffffffff
        repne scasb
        mov ecx, ebx
        dec edi
        shr ecx, 0x2
        rep movsd
        mov ebp, dword ptr [esp + 0x13c]
        mov ecx, ebx
        and ecx, 0x3
        rep movsb
        mov edi, dword ptr [esp + 0x134]
    L_52109a:
        lea eax, dword ptr [esp + 0x30]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x4
        jmp L_52130b
    L_5210ac:
        push 0x405
        call dword ptr [locale_get_string]
        push eax
        call dword ptr [input_dispatch_17_47a170]
        add esp, 0x8
        jmp L_52130b
    L_5210c4:
        push eax
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_52130b
    L_5210dd:
        mov ecx, dword ptr [esp + 0x144]
        mov eax, dword ptr [esp + 0x140]
        push ecx
        push eax
        mov esi, dword ptr [eax + 0x64]
        call dword ptr [input_dispatch_16_47a150]
        mov edx, dword ptr [ebx]
        push 0x0
        mov dword ptr [edx + 0x1810], 0x1
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x9c]
        mov edx, dword ptr [ecx + 0x18]
        mov eax, dword ptr [edx + eax*4 + 0x164]
        mov edx, dword ptr [edi + 0x14]
        mov ecx, dword ptr [eax + 0x40]
        push ecx
        push 0x15
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x18
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x120
        ret
    L_521134:
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_16_47a150]
        mov eax, dword ptr [ebx]
        add esp, 0x8
        mov dword ptr [eax + 0x1810], 0x0
        jmp L_52130b
    L_521151:
        mov edi, dword ptr [esp + 0x140]
        push edi
        call dword ptr [chain_405570]
        mov esi, dword ptr [esp + 0x148]
        push esi
        call dword ptr [chain_405570]
        mov eax, dword ptr [edi + 0x64]
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [esi + 0x64]
        mov dword ptr [esp + 0x1c], eax
        mov esi, dword ptr [edx + 0x18]
        mov eax, dword ptr [eax + 0x9c]
        mov dword ptr [esp + 0x20], ecx
        add esp, 0x8
        mov edx, dword ptr [esi + eax*4 + 0x164]
        mov eax, dword ptr [ecx + 0x9c]
        xor ecx, ecx
        mov dword ptr [esp + 0x10], edx
        mov ebp, dword ptr [esi + eax*4 + 0x164]
        mov eax, dword ptr [edi + 0x10]
        cmp eax, 0x55
        setge cl
        cmp eax, 0x4c
        jz L_5211bd
        cmp eax, 0x4d
        jz L_5211bd
        cmp eax, 0x4e
        jz L_5211bd
        xor edx, edx
        jmp L_5211c2
    L_5211bd:
        mov edx, 0x1
    L_5211c2:
        mov eax, dword ptr [esp + 0x144]
        mov eax, dword ptr [eax + 0x10]
        cmp eax, 0x4c
        jz L_5211df
        cmp eax, 0x4d
        jz L_5211df
        cmp eax, 0x4e
        jz L_5211df
        xor eax, eax
        jmp L_5211e4
    L_5211df:
        mov eax, 0x1
    L_5211e4:
        cmp edx, 0x1
        jnz L_521239
        test eax, eax
        jnz L_5212b4
        test ebp, ebp
        jz L_521209
        mov ecx, dword ptr [esp + 0x10]
        mov edx, dword ptr [ecx + 0x50]
        push edx
        push ebp
        push esi
        call dword ptr [unit_slot_assign_4aeec0]
        add esp, 0xc
        jmp L_521224
    L_521209:
        push esi
        call dword ptr [count_used_table1f4_4b0590]
        mov ecx, dword ptr [ebx + 0xd90]
        add esp, 0x4
        cmp eax, dword ptr [ecx + 0x90]
        jge L_5212fd
    L_521224:
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [esp + 0x10]
        push edx
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        call dword ptr [unit_reset_field50_notify_4b1360]
        add esp, 0x8
        jmp L_5212b4
    L_521239:
        cmp eax, 0x1
        jnz L_521294
        test ebp, ebp
        jz L_521262
        mov edx, dword ptr [ebp + 0x50]
        mov eax, dword ptr [esp + 0x10]
        push edx
        push eax
        push esi
        call dword ptr [unit_slot_assign_4aeec0]
        mov ecx, dword ptr [ebx]
        push ebp
        mov edx, dword ptr [ecx + 0x18]
        push edx
        call dword ptr [unit_reset_field50_notify_4b1360]
        add esp, 0x14
        jmp L_5212b4
    L_521262:
        push esi
        call dword ptr [count_used_table23c_4b05b0]
        mov ecx, dword ptr [ebx + 0xd90]
        add esp, 0x4
        cmp eax, dword ptr [ecx + 0x94]
        jge L_5212fd
        mov eax, dword ptr [esp + 0x10]
        push eax
        push ebx
        mov dword ptr [eax + 0x50], 0x0
        call dword ptr [entry_apply_side_up_521920]
        add esp, 0x8
        jmp L_5212b4
    L_521294:
        cmp ecx, 0x1
        jnz L_5212b4
        test ebp, ebp
        jnz L_5212b4
        push esi
        call dword ptr [count_used_table1f4_4b0590]
        mov edx, dword ptr [ebx + 0xd90]
        add esp, 0x4
        cmp eax, dword ptr [edx + 0x90]
        jge L_5212fd
    L_5212b4:
        mov eax, dword ptr [esp + 0x14]
        mov edx, dword ptr [ebx]
        push 0x0
        push 0x0
        mov ecx, dword ptr [eax + 0x9c]
        mov eax, dword ptr [edx + 0x18]
        push 0x14
        mov dword ptr [eax + ecx*4 + 0x164], ebp
        mov ecx, dword ptr [esp + 0x24]
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [ecx + 0x9c]
        mov ecx, dword ptr [eax + 0x18]
        mov eax, dword ptr [esp + 0x1c]
        mov dword ptr [ecx + edx*4 + 0x164], eax
        mov ecx, dword ptr [esp + 0x140]
        mov edx, dword ptr [ecx + 0x14]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_5212fd:
        mov edi, dword ptr [esp + 0x134]
        mov ebp, dword ptr [esp + 0x13c]
    L_52130b:
        mov ecx, dword ptr [esp + 0x140]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x150]
        mov eax, esp
        mov dword ptr [eax], ebp
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x144]
        push eax
        push edi
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x120
        ret
    }
}
RE_HOOK(0x520b60, entry_2b_message_520b60, "81 ec 20 01 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x2e (eingetragen in text_52.cpp, register_entry_2e_5220e0), nur als
// Direktwert erreichbar. Ruft u. a. sub_402450, table_560990_entry, view_node_create_535ce0,
// sorted_entry_add_38_535c60; Texte "%s,_%s_0058b3eb+1"; 4 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x522140
__declspec(naked) int __cdecl entry_2e_message_522140(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x7c
        mov edx, dword ptr [esp + 0x8c]
        push ebx
        push ebp
        push esi
        push edi
        mov edi, dword ptr [esp + 0x90]
        mov eax, dword ptr [edi + 0x2c]
        mov ebx, dword ptr [eax + 0x8]
        mov eax, dword ptr [esp + 0x98]
        cmp eax, 0x823
        ja L_522f2b
        cmp eax, 0x823
        jz L_522d9a
        cmp eax, 0x14
        ja L_522d76
        jz L_522d41
        dec eax
        cmp eax, 0x7
        ja L_523415
        cmp eax, 0
        je L_522198
        cmp eax, 1
        je L_522a0a
        cmp eax, 2
        je L_523415
        cmp eax, 3
        je L_523415
        cmp eax, 4
        je L_523415
        cmp eax, 5
        je L_523415
        cmp eax, 6
        je L_523415
        cmp eax, 7
        je L_522cdd
        int 3  // Sprungtabelle 0x523458 (8 Einträge), eax vorher geprüft
    L_522198:
        mov eax, dword ptr [esp + 0x9c]
        mov esi, dword ptr [esp + 0x90]
        mov dword ptr [ebx], eax
        mov dword ptr [ebx + 0x18], esi
        mov edi, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x10], edi
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x2c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x34]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x30]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x38]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x24]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x34]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea ecx, dword ptr [esp + 0x38]
        push 0x0
        lea edx, dword ptr [esp + 0x44]
        push ecx
        push edx
        push 0x41200000
        push 0x9
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x4], eax
        mov ecx, dword ptr [esi + 0x2c]
        push ecx
        push 0x0
        push 0x523570
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        add esp, 0x38
        mov dword ptr [ebx + 0x8], eax
        push 0x0
        push 0x0
        push 0x0
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea edx, dword ptr [esp + 0x38]
        push 0x0
        lea eax, dword ptr [esp + 0x44]
        push edx
        push eax
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0xc], eax
        mov edx, dword ptr [esi + 0x2c]
        push edx
        push 0x0
        push 0x523650
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push esi
        mov dword ptr [ebx + 0x10], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [ebx + 0x14], eax
        mov eax, dword ptr [ebx]
        add esp, 0x48
        mov ecx, dword ptr [eax + 0x18]
        add ecx, 0xd8
        push ecx
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov dword ptr [ebx + 0x68], eax
        mov edx, dword ptr [edi + 0xc]
        add esp, 0x4
        lea ebp, dword ptr [ebx + 0x20]
        mov eax, dword ptr [edx + 0x58]
        mov dword ptr [esp + 0x14], eax
        xor eax, eax
    L_5222ef:
        mov ecx, dword ptr [esp + 0x14]
        lea edi, dword ptr [eax + 0x1]
        push edi
        push 0x0
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [ebp], eax
        mov eax, edi
        add esp, 0xc
        add ebp, 0x4
        cmp eax, 0x2
        jl L_5222ef
        mov eax, 0xffffffec
        lea ebp, dword ptr [ebx + 0x6c]
        sub eax, ebx
        mov edi, ebp
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x14], 0x7
    L_522327:
        mov edx, dword ptr [esp + 0x10]
        mov ecx, dword ptr [esp + 0x18]
        push 0x1
        mov eax, dword ptr [edx + 0x10]
        add eax, ecx
        mov eax, dword ptr [eax + edi*1]
        push eax
        mov dword ptr [edi], eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [edi]
        push 0x3fc00000
        push ecx
        call dword ptr [list_set_obj_48_405670]
        mov edx, dword ptr [edi]
        push esi
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [esp + 0x2c]
        add esp, 0x18
        add edi, 0x4
        dec eax
        mov dword ptr [esp + 0x14], eax
        jnz L_522327
        mov eax, dword ptr [ebp]
        push 0x1
        push eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov ecx, dword ptr [ebx + 0x70]
        push 0x1
        push ecx
        call dword ptr [obj_set_flag4_list_4056a0]
        mov edx, dword ptr [ebp]
        push 0x1
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0x70]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [ebp]
        push 0x0
        push 0x0
        push ecx
        call dword ptr [rect_update_all_405600]
        mov edx, dword ptr [ebx + 0x70]
        push 0x0
        push 0x0
        push edx
        call dword ptr [rect_update_all_405600]
        mov eax, dword ptr [ebp]
        push 0x3f800000
        push eax
        call dword ptr [list_set_obj_48_405670]
        mov ecx, dword ptr [ebx + 0x70]
        add esp, 0x40
        push 0x3f800000
        push ecx
        call dword ptr [list_set_obj_48_405670]
        mov edx, dword ptr [ebp]
        push esi
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [ebx + 0x70]
        push esi
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esp + 0x28]
        push 0x190
        push 0x0
        mov edx, dword ptr [ecx + 0xc]
        mov eax, dword ptr [edx + 0x58]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [eax + 0x18]
        mov edx, dword ptr [eax + 0x14]
        add esp, 0x24
        push ecx
        mov ecx, dword ptr [eax + 0x10]
        push edx
        mov edx, dword ptr [eax + 0xc]
        push ecx
        push edx
        push 0x20
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [ebp]
        push eax
        mov eax, dword ptr [ebx + 0x4]
        push eax
        push ecx
        call dword ptr [child_node_add_47a1d0]
        mov dword ptr [ebx + 0x88], eax
        mov edx, dword ptr [eax + 0xc]
        push esi
        push edx
        call dword ptr [node_reparent_537f10]
        mov eax, dword ptr [esi + 0x14]
        push 0x0
        push 0x0
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        push 0x0
        push 0x0
        push 0x8ac
        push esi
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x74]
        lea edx, dword ptr [ebx + 0x8c]
        add esp, 0x48
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x14], 0x0
        lea ebp, dword ptr [ebx + 0xd0]
        mov dword ptr [esp + 0x10], edx
    L_522470:
        mov eax, dword ptr [esp + 0x14]
        mov ecx, dword ptr [esp + 0x18]
        add eax, 0x81
        push eax
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [ecx], eax
        mov dword ptr [eax + 0x64], ebp
        mov edx, dword ptr [ecx]
        push edx
        call dword ptr [chain_405570]
        lea esi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        mov edi, ebp
        mov dword ptr [ebp + 0x9c], 0xffffffff
        rep movsd
        lea esi, dword ptr [eax + 0x60]
        lea edi, dword ptr [ebp + 0x34]
        mov ecx, 0xd
        add esp, 0xc
        rep movsd
        lea esi, dword ptr [eax + 0x94]
        lea edi, dword ptr [ebp + 0x68]
        mov ecx, 0xd
        add ebp, 0xa0
        rep movsd
        mov esi, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x24], 0xffc8c8c8
        mov dword ptr [eax + 0x20], 0xffc8c8ff
        mov eax, dword ptr [esp + 0x14]
        inc eax
        add esi, 0x4
        cmp eax, 0x7
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], esi
        jl L_522470
        mov eax, dword ptr [ebx + 0x78]
        lea ecx, dword ptr [ebx + 0xa8]
        mov dword ptr [esp + 0x18], eax
        mov dword ptr [esp + 0x14], 0x0
        lea ebp, dword ptr [ebx + 0x530]
        mov dword ptr [esp + 0x10], ecx
    L_52251b:
        mov edx, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x18]
        add edx, 0x88
        push edx
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [ecx], eax
        mov dword ptr [eax + 0x64], ebp
        mov ecx, dword ptr [ecx]
        push ecx
        call dword ptr [chain_405570]
        lea esi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        mov edi, ebp
        mov dword ptr [ebp + 0x9c], 0xffffffff
        rep movsd
        lea esi, dword ptr [eax + 0x60]
        lea edi, dword ptr [ebp + 0x34]
        mov ecx, 0xd
        add esp, 0xc
        rep movsd
        lea esi, dword ptr [eax + 0x94]
        lea edi, dword ptr [ebp + 0x68]
        mov ecx, 0xd
        add ebp, 0xa0
        rep movsd
        mov esi, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x24], 0xffc8c8c8
        mov dword ptr [eax + 0x20], 0xffc8c8ff
        mov eax, dword ptr [esp + 0x14]
        inc eax
        add esi, 0x4
        cmp eax, 0x3
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], esi
        jl L_52251b
        mov edx, dword ptr [ebx + 0x7c]
        lea eax, dword ptr [ebx + 0xb4]
        mov dword ptr [esp + 0x18], edx
        mov dword ptr [esp + 0x14], 0x0
        lea ebp, dword ptr [ebx + 0x710]
        mov dword ptr [esp + 0x10], eax
    L_5225c7:
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        add ecx, 0x8b
        push ecx
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [ecx], eax
        mov dword ptr [eax + 0x64], ebp
        mov eax, dword ptr [ecx]
        push eax
        call dword ptr [chain_405570]
        lea esi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        mov edi, ebp
        mov dword ptr [ebp + 0x9c], 0xffffffff
        rep movsd
        lea esi, dword ptr [eax + 0x60]
        lea edi, dword ptr [ebp + 0x34]
        mov ecx, 0xd
        add esp, 0xc
        rep movsd
        lea esi, dword ptr [eax + 0x94]
        lea edi, dword ptr [ebp + 0x68]
        mov ecx, 0xd
        add ebp, 0xa0
        rep movsd
        mov esi, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x24], 0xffc8c8c8
        mov dword ptr [eax + 0x20], 0xffc8c8ff
        mov eax, dword ptr [esp + 0x14]
        inc eax
        add esi, 0x4
        cmp eax, 0x3
        mov dword ptr [esp + 0x14], eax
        mov dword ptr [esp + 0x10], esi
        jl L_5225c7
        mov ecx, dword ptr [ebx + 0x80]
        mov edx, dword ptr [ebx + 0x84]
        lea eax, dword ptr [ebx + 0xc8]
        mov dword ptr [esp + 0x18], ecx
        mov dword ptr [esp + 0x20], edx
        mov dword ptr [esp + 0x14], 0x90
        mov dword ptr [esp + 0x10], eax
        lea ebp, dword ptr [ebx + 0x8f0]
    L_522680:
        mov ecx, dword ptr [esp + 0x14]
        mov edx, dword ptr [esp + 0x18]
        add ecx, -0x2
        push ecx
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esp + 0x18]
        mov dword ptr [ecx - 0x8], eax
        mov dword ptr [eax + 0x64], ebp
        mov eax, dword ptr [ecx - 0x8]
        push eax
        call dword ptr [chain_405570]
        lea esi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        mov edi, ebp
        mov dword ptr [ebp + 0x9c], 0xffffffff
        rep movsd
        lea esi, dword ptr [eax + 0x60]
        lea edi, dword ptr [ebp + 0x34]
        mov ecx, 0xd
        mov edx, dword ptr [esp + 0x2c]
        rep movsd
        lea esi, dword ptr [eax + 0x94]
        lea edi, dword ptr [ebp + 0x68]
        mov ecx, 0xd
        rep movsd
        mov ecx, dword ptr [esp + 0x20]
        mov dword ptr [eax + 0x24], 0xffc8c8c8
        push ecx
        push edx
        mov dword ptr [eax + 0x20], 0xffc8c8ff
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [esp + 0x24]
        lea edi, dword ptr [ebp + 0x140]
        mov dword ptr [ecx], eax
        mov dword ptr [eax + 0x64], edi
        mov eax, dword ptr [ecx]
        push eax
        call dword ptr [chain_405570]
        lea esi, dword ptr [eax + 0x2c]
        mov ecx, 0xd
        mov dword ptr [ebp + 0x1dc], 0xffffffff
        add esp, 0x18
        rep movsd
        lea esi, dword ptr [eax + 0x60]
        lea edi, dword ptr [ebp + 0x174]
        mov ecx, 0xd
        rep movsd
        lea esi, dword ptr [eax + 0x94]
        lea edi, dword ptr [ebp + 0x1a8]
        mov ecx, 0xd
        add ebp, 0xa0
        rep movsd
        mov edi, dword ptr [esp + 0x10]
        mov dword ptr [eax + 0x24], 0xffc8c8c8
        mov dword ptr [eax + 0x20], 0xffc8c8ff
        mov eax, dword ptr [esp + 0x14]
        add edi, 0x4
        inc eax
        mov dword ptr [esp + 0x14], eax
        add eax, 0xffffff70
        cmp eax, 0x2
        mov dword ptr [esp + 0x10], edi
        jl L_522680
        push ebx
        call dword ptr [clear_28_524730]
        xor esi, esi
        push esi
        push 0x1
        push 0x3f800000
        push esi
        call dword ptr [object_create_53ea20]
        push 0x3f490fdb
        mov dword ptr [ebx + 0xb7c], eax
        mov dword ptr [esp + 0x78], esi
        mov dword ptr [esp + 0x74], esi
        mov dword ptr [esp + 0x70], esi
        mov dword ptr [esp + 0x7c], 0x3f800000
        call dword ptr [fpu_sin]
        fstp dword ptr [esp + 0x70]
        push 0x3f490fdb
        mov dword ptr [esp + 0x78], esi
        mov dword ptr [esp + 0x7c], esi
        call dword ptr [fpu_cos]
        mov edx, dword ptr [ebx + 0xb7c]
        lea ecx, dword ptr [esp + 0x68]
        fstp dword ptr [esp + 0x80]
        push esi
        push ecx
        push -0x1
        push esi
        push 0x2bb
        push edx
        mov dword ptr [esp + 0x80], esi
        mov dword ptr [esp + 0x84], 0xc1100000
        mov dword ptr [esp + 0x88], 0x3fa66666
        mov dword ptr [esp + 0x9c], 0x3f800000
        call dword ptr [dynamic_object_create_5400b0]
        mov ecx, dword ptr [ebx + 0x20]
        mov dword ptr [ebx + 0xb80], eax
        add esp, 0x34
        fild dword ptr [ecx + 0x18]
        push 0x3f32b8c2
        fmul dword ptr ds:[0x55c4cc]
        fstp dword ptr [esp + 0x44]
        fild dword ptr [ecx + 0x14]
        fmul dword ptr ds:[0x55c4cc]
        fstp dword ptr [esp + 0x40]
        fild dword ptr [ecx + 0x18]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x4c]
        fild dword ptr [ecx + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x48]
        mov eax, dword ptr [ecx + 0x18]
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x24], eax
        fild dword ptr [esp + 0x24]
        fiadd dword ptr [ecx + 0x10]
        fstp dword ptr [esp + 0x20]
        mov eax, dword ptr [ecx + 0x14]
        cdq
        sub eax, edx
        sar eax, 0x1
        mov dword ptr [esp + 0x24], eax
        fild dword ptr [esp + 0x24]
        fiadd dword ptr [ecx + 0xc]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        push eax
        call dword ptr [atan_ratio_tan_tan_535640]
        fstp dword ptr [esp + 0x28]
        mov eax, dword ptr [esp + 0x28]
        add esp, 0x8
        push 0x3f
        push 0x3f32b8c2
        push eax
        push 0x3f800000
        push 0x3f800000
        push esi
        push 0x8
        call dword ptr [table_560990_entry]
        add esp, 0x4
        mov ecx, dword ptr [eax + 0x4]
        push ecx
        push 0x8
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax]
        add esp, 0x4
        push edx
        push esi
        push esi
        push 0x8
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0xc]
        add esp, 0x4
        push eax
        push 0x8
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x8]
        add esp, 0x4
        lea edx, dword ptr [esp + 0x44]
        lea eax, dword ptr [esp + 0x68]
        push ecx
        push edx
        push eax
        push 0x8
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ebx + 0xb80]
        mov eax, dword ptr [ebx + 0xb7c]
        add esp, 0x4
        push ecx
        push esi
        push edx
        push eax
        call dword ptr [sub_402450]
        push eax
        call dword ptr [view_create_535680]
        mov ecx, dword ptr [ebx + 0x4]
        push 0xffff0000
        push ecx
        mov dword ptr [ebx + 0xb70], eax
        call dword ptr [field58_exchange_5365d0]
        mov eax, dword ptr [ebx + 0x4]
        add esp, 0x54
        mov edx, dword ptr [eax + 0x34]
        and edx, 0xfffffffb
        mov dword ptr [eax + 0x34], edx
        mov edx, dword ptr [esp + 0x90]
        mov ecx, dword ptr [ebx + 0xb70]
        mov eax, dword ptr [edx + 0x2c]
        push eax
        push 0x190
        push 0x402d00
        push ecx
        call dword ptr [sorted_entry_add_38_535c60]
        mov edx, dword ptr [ebx + 0xb70]
        push esi
        push 0x1e0
        push 0x540b50
        push edx
        mov dword ptr [ebx + 0xb74], eax
        call dword ptr [sorted_entry_add_38_535c60]
        mov ecx, dword ptr [ebx + 0xb7c]
        mov dword ptr [ebx + 0xb78], eax
        mov eax, 0x43160000
        add esp, 0x20
        mov dword ptr [ecx + 0x138], eax
        mov edx, dword ptr [ebx + 0xb7c]
        mov dword ptr [edx + 0x13c], eax
        mov ecx, dword ptr [ebx + 0xb7c]
        mov dword ptr [ecx + 0x140], eax
        mov edx, dword ptr [ebx + 0xb7c]
        mov eax, 0x430c0000
        mov dword ptr [edx + 0x148], eax
        mov ecx, dword ptr [ebx + 0xb7c]
        mov dword ptr [ecx + 0x14c], eax
        mov edx, dword ptr [ebx + 0xb7c]
        mov dword ptr [edx + 0x150], eax
        mov eax, dword ptr [ebx + 0xb7c]
        mov dword ptr [eax + 0x158], esi
        mov ecx, dword ptr [ebx + 0xb7c]
        mov dword ptr [ecx + 0x15c], 0x3f800000
        mov edx, dword ptr [ebx + 0xb7c]
        mov dword ptr [edx + 0x160], esi
        call dword ptr [frame_stats_warmup]
        jmp L_523415
    L_522a0a:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        mov eax, dword ptr [ebx + 0x88]
        xor esi, esi
        add esp, 0x4
        cmp eax, esi
        jz L_522a33
        push eax
        mov eax, dword ptr [ebx + 0x6c]
        push eax
        call dword ptr [list_remove_by_8_405470]
        add esp, 0x8
        mov dword ptr [ebx + 0x88], esi
    L_522a33:
        cmp dword ptr [ebx + 0xb74], esi
        jz L_522a5c
        mov ecx, dword ptr [ebx + 0xb78]
        push ecx
        call dword ptr [node_delete_535cc0]
        mov edx, dword ptr [ebx + 0xb74]
        push edx
        call dword ptr [node_delete_535cc0]
        add esp, 0x8
        mov dword ptr [ebx + 0xb74], esi
    L_522a5c:
        mov eax, dword ptr [ebx + 0xb70]
        cmp eax, esi
        jz L_522a75
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0xb70], esi
    L_522a75:
        mov eax, dword ptr [ebx + 0xb80]
        cmp eax, esi
        jz L_522a8e
        push eax
        call dword ptr [spw_object_free_53f970]
        add esp, 0x4
        mov dword ptr [ebx + 0xb80], esi
    L_522a8e:
        mov eax, dword ptr [ebx + 0xb7c]
        cmp eax, esi
        jz L_522ab9
        push eax
        call dword ptr [object_destroy_53ec50]
        add esp, 0x4
        mov dword ptr [ebx + 0xb7c], esi
        mov dword ptr [ebx + 0xb84], esi
        mov dword ptr [ebx + 0xb88], esi
        mov dword ptr [ebx + 0xb8c], esi
    L_522ab9:
        lea ebp, dword ptr [ebx + 0x8c]
        mov dword ptr [esp + 0x14], 0x7
    L_522ac7:
        mov eax, dword ptr [ebp]
        push eax
        call dword ptr [chain_405570]
        mov ecx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        add esp, 0x4
        add ebp, 0x4
        mov edx, dword ptr [ecx + 0x64]
        mov ecx, 0xd
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea edi, dword ptr [eax + 0x94]
        mov eax, dword ptr [esp + 0x14]
        lea esi, dword ptr [edx + 0x68]
        mov ecx, 0xd
        dec eax
        rep movsd
        mov dword ptr [esp + 0x14], eax
        jnz L_522ac7
        lea ebp, dword ptr [ebx + 0xa8]
        mov dword ptr [esp + 0x14], 0x3
    L_522b1d:
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [chain_405570]
        mov ecx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        add esp, 0x4
        add ebp, 0x4
        mov edx, dword ptr [ecx + 0x64]
        mov ecx, 0xd
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea edi, dword ptr [eax + 0x94]
        mov eax, dword ptr [esp + 0x14]
        lea esi, dword ptr [edx + 0x68]
        mov ecx, 0xd
        dec eax
        rep movsd
        mov dword ptr [esp + 0x14], eax
        jnz L_522b1d
        lea ebp, dword ptr [ebx + 0xb4]
        mov dword ptr [esp + 0x14], 0x3
    L_522b73:
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [chain_405570]
        mov ecx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        add esp, 0x4
        add ebp, 0x4
        mov edx, dword ptr [ecx + 0x64]
        mov ecx, 0xd
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea edi, dword ptr [eax + 0x94]
        mov eax, dword ptr [esp + 0x14]
        lea esi, dword ptr [edx + 0x68]
        mov ecx, 0xd
        dec eax
        rep movsd
        mov dword ptr [esp + 0x14], eax
        jnz L_522b73
        lea ebp, dword ptr [ebx + 0xc8]
        mov dword ptr [esp + 0x14], 0x2
    L_522bc9:
        mov edx, dword ptr [ebp - 0x8]
        push edx
        call dword ptr [chain_405570]
        mov ecx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        mov edx, dword ptr [ecx + 0x64]
        mov ecx, 0xd
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea esi, dword ptr [edx + 0x68]
        lea edi, dword ptr [eax + 0x94]
        mov ecx, 0xd
        rep movsd
        mov edx, dword ptr [ebp]
        push edx
        call dword ptr [chain_405570]
        mov ecx, dword ptr [eax]
        lea edi, dword ptr [eax + 0x2c]
        add esp, 0x8
        add ebp, 0x4
        mov edx, dword ptr [ecx + 0x64]
        mov ecx, 0xd
        mov esi, edx
        rep movsd
        lea esi, dword ptr [edx + 0x34]
        lea edi, dword ptr [eax + 0x60]
        mov ecx, 0xd
        rep movsd
        lea edi, dword ptr [eax + 0x94]
        mov eax, dword ptr [esp + 0x14]
        lea esi, dword ptr [edx + 0x68]
        mov ecx, 0xd
        dec eax
        rep movsd
        mov dword ptr [esp + 0x14], eax
        jnz L_522bc9
        lea esi, dword ptr [ebx + 0x6c]
        mov edi, 0x7
        xor ebp, ebp
    L_522c52:
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [edx]
        push eax
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [esi]
        push ebp
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x10
        add esi, 0x4
        dec edi
        jnz L_522c52
        mov eax, dword ptr [ebx + 0x14]
        cmp eax, ebp
        jz L_522c84
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0x14], ebp
    L_522c84:
        mov eax, dword ptr [ebx + 0x10]
        cmp eax, ebp
        jz L_522c97
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x10], ebp
    L_522c97:
        mov eax, dword ptr [ebx + 0xc]
        cmp eax, ebp
        jz L_522caa
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], ebp
    L_522caa:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, ebp
        jz L_522cbd
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], ebp
    L_522cbd:
        mov eax, dword ptr [ebx + 0x4]
        cmp eax, ebp
        jz L_523415
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x4], 0x0
        jmp L_523415
    L_522cdd:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x1c]
        mov eax, dword ptr [ebx + 0xb84]
        test eax, eax
        fstp dword ptr [ebx + 0x1c]
        jz L_523415
        xor ecx, ecx
        mov dword ptr [eax + 0x24], ecx
        mov eax, dword ptr [ebx + 0xb84]
        push ecx
        mov dword ptr [eax + 0x28], ecx
        fld dword ptr [ebx + 0x1c]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [esp]
        call dword ptr [fpu_sin]
        mov ecx, dword ptr [ebx + 0xb84]
        fstp dword ptr [ecx + 0x2c]
        fld dword ptr [ebx + 0x1c]
        fmul dword ptr ds:[0x55c418]
        fstp dword ptr [esp]
        call dword ptr [fpu_cos]
        mov edx, dword ptr [ebx + 0xb84]
        add esp, 0x4
        fstp dword ptr [edx + 0x30]
        jmp L_523415
    L_522d41:
        push ebx
        call dword ptr [clear_28_524730]
        push ebx
        call dword ptr [unit_hires_view_setup_523f00]
        add esp, 0x8
        call dword ptr [global_5d2224_get]
        cmp eax, dword ptr [ebx + 0x88]
        jnz L_522d67
        push 0x1
        call dword ptr [message_deliver_814_404300]
        add esp, 0x4
    L_522d67:
        push 0x0
        push 0x0
        push 0x8ac
        push edi
        jmp L_52340d
    L_522d76:
        sub eax, 0x81f
        jz L_522d90
        sub eax, 0x2
        jnz L_523415
        call dword ptr [call_4f4870_37_52b500]
        jmp L_523415
    L_522d90:
        call dword ptr [call_4f4870_38_52b510]
        jmp L_523415
    L_522d9a:
        mov eax, dword ptr [edx + 0x10]
        lea ecx, dword ptr [eax - 0x7b]
        cmp ecx, 0xc
        ja L_522f20
        cmp ecx, 0
        je L_522db0
        cmp ecx, 1
        je L_522de1
        cmp ecx, 2
        je L_522db0
        cmp ecx, 3
        je L_522de1
        cmp ecx, 4
        je L_522e12
        cmp ecx, 5
        je L_522e55
        cmp ecx, 6
        je L_522ec3
        cmp ecx, 7
        je L_522ec3
        cmp ecx, 8
        je L_522ec3
        cmp ecx, 9
        je L_522ec3
        cmp ecx, 10
        je L_522ec3
        cmp ecx, 11
        je L_522ec3
        cmp ecx, 12
        je L_522ec3
        int 3  // Sprungtabelle 0x523478 (13 Einträge), ecx vorher geprüft
    L_522db0:
        cmp eax, 0x7b
        jnz L_522dbc
        mov eax, 0x3
        jmp L_522dca
    L_522dbc:
        cmp eax, 0x7d
        mov eax, 0x4
        jz L_522dca
        mov eax, dword ptr [esp + 0x20]
    L_522dca:
        mov edx, dword ptr [ebx + eax*4 + 0x28]
        push ebx
        dec edx
        mov dword ptr [ebx + eax*4 + 0x28], edx
        call dword ptr [unit_hires_view_setup_523f00]
        add esp, 0x4
        jmp L_523415
    L_522de1:
        cmp eax, 0x7c
        jnz L_522ded
        mov eax, 0x3
        jmp L_522dfb
    L_522ded:
        cmp eax, 0x7e
        mov eax, 0x4
        jz L_522dfb
        mov eax, dword ptr [esp + 0x20]
    L_522dfb:
        mov edx, dword ptr [ebx + eax*4 + 0x28]
        push ebx
        inc edx
        mov dword ptr [ebx + eax*4 + 0x28], edx
        call dword ptr [unit_hires_view_setup_523f00]
        add esp, 0x4
        jmp L_523415
    L_522e12:
        mov eax, dword ptr [ebx + 0x18]
        push 0x0
        push 0x0
        push 0x17
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [input_dispatch]
        mov esi, eax
        push esi
        call dword ptr [unit_apply_type_rows_4b0420]
        mov edx, dword ptr [ebx]
        push esi
        mov eax, dword ptr [edx + 0x18]
        push eax
        call dword ptr [slots88_revalidate_4b1560]
        push ebx
        call dword ptr [unit_hires_view_setup_523f00]
        mov ecx, dword ptr [edi + 0x14]
        push 0x0
        push 0x0
        push 0x14
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x30
        jmp L_523415
    L_522e55:
        mov edx, dword ptr [ebx + 0x18]
        push 0x0
        push 0x0
        push 0x17
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov esi, eax
        call dword ptr [global_5b7b3c_get]
        add eax, 0x7bb4
        push eax
        push esi
        call dword ptr [find_slot_table88_4b1330]
        add esp, 0x18
        cmp eax, -0x1
        jz L_522e94
        cmp dword ptr [esi + 0x8c], -0x1
        jz L_522e94
        push esi
        call dword ptr [unit_apply_type_rows_4b0420]
        add esp, 0x4
    L_522e94:
        push esi
        call dword ptr [unit_type_set_fields90_94_4b0490]
        mov ecx, dword ptr [ebx]
        push esi
        mov edx, dword ptr [ecx + 0x18]
        push edx
        call dword ptr [slots88_revalidate_4b1560]
        push ebx
        call dword ptr [unit_hires_view_setup_523f00]
        mov eax, dword ptr [edi + 0x14]
        push 0x0
        push 0x0
        push 0x14
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x20
        jmp L_523415
    L_522ec3:
        mov ecx, dword ptr [ebx + 0x18]
        mov esi, dword ptr [edx + 0x64]
        push 0x0
        push 0x0
        mov edx, dword ptr [ecx + 0x14]
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x10
        test eax, eax
        jz L_523415
        mov ecx, dword ptr [esi + 0x9c]
        mov edx, dword ptr [ebx]
        push ecx
        push eax
        mov eax, dword ptr [edx + 0x18]
        push eax
        call dword ptr [unit_slot_assign_4aeec0]
        push ebx
        call dword ptr [clear_28_524730]
        push ebx
        call dword ptr [unit_hires_view_setup_523f00]
        mov ecx, dword ptr [esp + 0xa4]
        push 0x0
        push 0x0
        push 0x14
        mov edx, dword ptr [ecx + 0x14]
        push edx
        call dword ptr [input_dispatch]
        add esp, 0x24
        jmp L_523415
    L_522f20:
        mov eax, dword ptr [ebx + 0x64]
        mov dword ptr [ebx + 0x60], eax
        jmp L_523415
    L_522f2b:
        add eax, 0xfffff7dc
        cmp eax, 0x88
        ja L_523415
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_5234d0]
        cmp ecx, 0
        je L_52306a
        cmp ecx, 1
        je L_5230d3
        cmp ecx, 2
        je L_523112
        cmp ecx, 3
        je L_522f4a
        cmp ecx, 4
        je L_523269
        cmp ecx, 5
        je L_5232d3
        cmp ecx, 6
        je L_523303
        cmp ecx, 7
        je L_523392
        cmp ecx, 8
        je L_523415
        int 3  // Sprungtabelle 0x5234ac (9 Einträge), ecx vorher geprüft
    L_522f4a:
        mov edx, dword ptr [esp + 0x90]
        push 0x0
        push 0x0
        push 0x17
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esp + 0xac]
        add esp, 0x10
        test eax, eax
        mov dword ptr [ebx + 0x64], 0x0
        jnz L_522f91
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_523415
    L_522f91:
        mov ecx, dword ptr [ecx + 0x10]
        cmp ecx, 0x8e
        jl L_522fcb
        cmp ecx, 0x91
        jg L_522fcb
        mov eax, dword ptr [eax + ecx*4 - 0x1b0]
        cmp eax, -0x1
        jz L_522fc1
        push eax
        push 0x0
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
    L_522fc1:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x7c
        ret
    L_522fcb:
        cmp ecx, 0x88
        jl L_522fee
        cmp ecx, 0x8a
        jg L_522fee
        lea edx, dword ptr [ecx + ecx*4 - 0x2a8]
        shl edx, 0x5
        mov ebx, dword ptr [edx + ebx*1 + 0x5cc]
        jmp L_523032
    L_522fee:
        cmp ecx, 0x8b
        jl L_523011
        cmp ecx, 0x8d
        jg L_523011
        lea eax, dword ptr [ecx + ecx*4 - 0x2b7]
        shl eax, 0x5
        mov ebx, dword ptr [eax + ebx*1 + 0x7ac]
        jmp L_523032
    L_523011:
        cmp ecx, 0x81
        jl L_523051
        cmp ecx, 0x87
        jg L_523051
        lea ecx, dword ptr [ecx + ecx*4 - 0x285]
        shl ecx, 0x5
        mov ebx, dword ptr [ecx + ebx*1 + 0x16c]
    L_523032:
        cmp ebx, -0x1
        jz L_523415
        push ebx
        push 0x0
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_523415
    L_523051:
        push ecx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_523415
    L_52306a:
        mov eax, dword ptr [esp + 0xa0]
        mov esi, dword ptr [esp + 0x9c]
        mov edx, dword ptr [ebx + 0x64]
        push eax
        push esi
        mov dword ptr [ebx + 0x60], edx
        call dword ptr [input_dispatch_16_47a150]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x8
        cmp eax, 0x88
        jl L_5230af
        cmp eax, 0x8a
        jg L_5230af
        mov ecx, dword ptr [ebx]
        xor eax, eax
        mov dword ptr [ecx + 0x1810], 0x2
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x7c
        ret
    L_5230af:
        cmp eax, 0x8b
        jl L_5230c9
        cmp eax, 0x8d
        jg L_5230c9
        mov edx, dword ptr [ebx]
        mov dword ptr [edx + 0x1810], 0x3
    L_5230c9:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x7c
        ret
    L_5230d3:
        push 0x0
        push 0x0
        call dword ptr [input_dispatch_16_47a150]
        push ebx
        call dword ptr [copy7_28_to_44_524750]
        mov eax, dword ptr [esp + 0x9c]
        push 0x0
        push 0x0
        push 0x14
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [input_dispatch]
        push ebx
        call dword ptr [copy_fields_44_to_28_call_523f00_524770]
        mov edx, dword ptr [ebx]
        add esp, 0x20
        mov dword ptr [edx + 0x1810], 0x0
        jmp L_523415
    L_523112:
        mov esi, dword ptr [esp + 0x9c]
        push esi
        call dword ptr [chain_405570]
        mov eax, dword ptr [esp + 0xa4]
        push eax
        call dword ptr [chain_405570]
        mov ecx, dword ptr [esp + 0x98]
        mov esi, dword ptr [esi + 0x64]
        push 0x0
        push 0x0
        mov edx, dword ptr [ecx + 0x14]
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x18
        test edi, edi
        jz L_523415
        mov eax, dword ptr [esp + 0xa0]
        mov eax, dword ptr [eax + 0x10]
        mov dword ptr [esp + 0x20], eax
        add eax, 0xffffff72
        cmp eax, 0x3
        ja L_523415
        cmp eax, 0
        je L_523175
        cmp eax, 1
        je L_523175
        cmp eax, 2
        je L_5231bd
        cmp eax, 3
        je L_5231bd
        int 3  // Sprungtabelle 0x52355c (4 Einträge), eax vorher geprüft
    L_523175:
        push eax
        call dword ptr [global_5b7b3c_get]
        mov ecx, dword ptr [esi + 0x9c]
        lea edx, dword ptr [ecx + ecx*4]
        shl edx, 0x3
        sub edx, ecx
        lea eax, dword ptr [eax + edx*4]
        push eax
        push edi
        call dword ptr [row_slot_set_4b1180]
        push ebx
        call dword ptr [copy7_28_to_44_524750]
        mov ecx, dword ptr [esp + 0xa0]
        push 0x0
        push 0x0
        push 0x14
        mov edx, dword ptr [ecx + 0x14]
        push edx
        call dword ptr [input_dispatch]
        push ebx
        call dword ptr [copy_fields_44_to_28_call_523f00_524770]
        add esp, 0x24
        jmp L_523415
    L_5231bd:
        mov eax, dword ptr [ebx + 0x18]
        push 0x0
        push 0x0
        push 0x17
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [input_dispatch]
        mov edi, eax
        add esp, 0x10
        test edi, edi
        jz L_523415
        mov edx, dword ptr [ebx]
        push edi
        mov eax, dword ptr [edx + 0x18]
        push eax
        call dword ptr [find_slot_table164_4b0010]
        add esp, 0x8
        cmp eax, 0x24
        jl L_52322e
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [esi + 0x9c]
        add edx, 0xa8
        push ecx
        push edx
        call dword ptr [entry1c_if_state1_52b580]
        mov ebp, eax
        add esp, 0x8
        test ebp, ebp
        jz L_52322e
        mov ecx, dword ptr [ebx]
        mov eax, dword ptr [esi + 0x9c]
        push eax
        mov edx, dword ptr [ecx + 0x18]
        push edx
        call dword ptr [count_matching_88_all_5220a0]
        mov ecx, dword ptr [ebp + 0x8]
        add esp, 0x8
        cmp eax, ecx
        jge L_523415
    L_52322e:
        mov ecx, dword ptr [esp + 0x20]
        mov eax, dword ptr [esi + 0x9c]
        push ebx
        mov dword ptr [edi + ecx*4 - 0x1b0], eax
        call dword ptr [copy7_28_to_44_524750]
        mov edx, dword ptr [esp + 0x94]
        push 0x0
        push 0x0
        push 0x14
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        push ebx
        call dword ptr [copy_fields_44_to_28_call_523f00_524770]
        add esp, 0x18
        jmp L_523415
    L_523269:
        mov edx, dword ptr [esp + 0x9c]
        mov ecx, dword ptr [ebx + 0x88]
        mov eax, dword ptr [edx + 0x10]
        mov edx, dword ptr [ecx + 0x10]
        cmp eax, edx
        jnz L_523415
        mov ecx, dword ptr [esp + 0x90]
        push 0x0
        push 0x0
        push 0x17
        mov edx, dword ptr [ecx + 0x14]
        push edx
        call dword ptr [input_dispatch]
        mov esi, eax
        mov eax, dword ptr [ebx + 0x88]
        push 0x0
        push 0x20
        mov ecx, dword ptr [eax + 0xc]
        push 0x8a3
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0x88]
        push 0x0
        push esi
        push 0x8a5
        mov eax, dword ptr [edx + 0xc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x30
        jmp L_523415
    L_5232d3:
        mov edx, dword ptr [esp + 0x9c]
        mov ecx, dword ptr [ebx + 0x88]
        mov eax, dword ptr [edx + 0x10]
        mov edx, dword ptr [ecx + 0x10]
        cmp eax, edx
        jnz L_523415
        mov ecx, dword ptr [esp + 0x90]
        push 0x0
        push 0x0
        push 0x8ac
        jmp L_52340c
    L_523303:
        mov edx, dword ptr [esp + 0x90]
        push 0x0
        push 0x0
        push 0x17
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx]
        mov esi, eax
        lea eax, dword ptr [esp + 0x5c]
        push 0x40
        mov edx, dword ptr [ecx + 0x18]
        mov ecx, dword ptr [ebx + 0x88]
        push eax
        push 0x8a4
        mov ebp, dword ptr [edx + 0x1f4]
        mov edx, dword ptr [ecx + 0xc]
        push edx
        call dword ptr [input_dispatch]
        lea edi, dword ptr [esp + 0x6c]
        or ecx, 0xffffffff
        xor eax, eax
        add esp, 0x20
        repne scasb
        not ecx
        dec ecx
        jz L_523380
        lea eax, dword ptr [esp + 0x4c]
        push 0x40
        push eax
        push esi
        call dword ptr [strncpy_crt]
        add esp, 0xc
        cmp esi, ebp
        jnz L_523380
        mov edx, dword ptr [ebx]
        lea ecx, dword ptr [esp + 0x4c]
        push 0x40
        push ecx
        mov eax, dword ptr [edx + 0x18]
        add eax, 0x50
        push eax
        call dword ptr [strncpy_crt]
        add esp, 0xc
    L_523380:
        mov ecx, dword ptr [esp + 0x90]
        push 0x0
        push 0x0
        push 0x8ac
        jmp L_52340c
    L_523392:
        mov edx, dword ptr [esp + 0x90]
        push 0x0
        push 0x0
        push 0x17
        mov eax, dword ptr [edx + 0x14]
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0x88]
        push 0x0
        push 0x20
        push 0x8a3
        mov edx, dword ptr [ecx + 0xc]
        mov esi, eax
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0x88]
        push 0x0
        push 0xffcfe1ff
        push 0x8aa
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x54]
        add esp, 0x30
        push 0x0
        push esi
        push edx
        call dword ptr [locale_text_1a7]
        add esp, 0x4
        push eax
        push 0x58b3ec
        call dword ptr [va_format]
        add esp, 0xc
        push eax
        mov eax, dword ptr [ebx + 0x88]
        push 0x8a5
        mov ecx, dword ptr [eax + 0xc]
    L_52340c:
        push ecx
    L_52340d:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_523415:
        mov eax, dword ptr [esp + 0x98]
        mov ecx, dword ptr [esp + 0x9c]
        sub esp, 0xc
        mov edx, esp
        mov dword ptr [edx], eax
        mov eax, dword ptr [esp + 0xac]
        mov dword ptr [edx + 0x4], ecx
        mov ecx, dword ptr [esp + 0xa0]
        push ecx
        mov dword ptr [edx + 0x8], eax
        mov edx, dword ptr [esp + 0xa0]
        push edx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x7c
        ret
    }
}
RE_HOOK(0x522140, entry_2e_message_522140, "83 ec 7c 8b 94 24 8c 00 00 00");

// Nachrichtenfunktion des Tabelleneintrags 0x2d (eingetragen in text_52.cpp, register_entry_2d_5247a0), nur als
// Direktwert erreichbar. Ruft u. a. message_deliver_814_404300, list_remove_by_8_405470, node_reparent_list_405710,
// input_dispatch_82f_all_4055b0; Texte "%s,_%s_0058b3eb+1"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x524800
__declspec(naked) int __cdecl entry_2d_message_524800(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x58
        push ebx
        mov ebx, dword ptr [esp + 0x60]
        push ebp
        mov ebp, dword ptr [esp + 0x6c]
        mov eax, dword ptr [ebx + 0x2c]
        push esi
        cmp ebp, 0x822
        push edi
        mov esi, dword ptr [eax + 0x8]
        ja L_524ab9
        jz L_524cbf
        cmp ebp, 0x8
        ja L_524a5b
        jz L_524a4b
        mov eax, ebp
        dec eax
        jz L_5248c7
        dec eax
        jnz L_524cbf
        push 0x1
        call dword ptr [message_deliver_814_404300]
        mov eax, dword ptr [esi + 0x1c]
        xor edi, edi
        add esp, 0x4
        cmp eax, edi
        jz L_524869
        mov ecx, dword ptr [esi + 0x18]
        push eax
        push ecx
        call dword ptr [list_remove_by_8_405470]
        add esp, 0x8
        mov dword ptr [esi + 0x1c], edi
    L_524869:
        mov edx, dword ptr [esi + 0x4]
        mov ecx, dword ptr [esi + 0x18]
        mov eax, dword ptr [edx]
        push eax
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [esi + 0x18]
        push edi
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x10]
        add esp, 0x10
        cmp eax, edi
        jz L_524898
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0x10], edi
    L_524898:
        mov eax, dword ptr [esi + 0xc]
        cmp eax, edi
        jz L_5248ab
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0xc], edi
    L_5248ab:
        mov eax, dword ptr [esi + 0x8]
        cmp eax, edi
        jz L_524cbf
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x8], edi
        jmp L_524cbf
    L_5248c7:
        mov eax, dword ptr [esp + 0x78]
        mov dword ptr [esi], ebx
        mov dword ptr [esi + 0x4], eax
        mov edi, dword ptr [eax + 0x10]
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
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea eax, dword ptr [esp + 0x24]
        push 0x0
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0x10]
        add esp, 0x4
        push edx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x8], eax
        mov ecx, dword ptr [ebx + 0x2c]
        push ecx
        push 0x0
        push 0x524da0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0xc], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0x10], eax
        mov edx, dword ptr [edi + 0x10]
        add esp, 0x48
        mov eax, dword ptr [edx + 0x2c]
        push 0x1
        push eax
        mov dword ptr [esi + 0x18], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov eax, dword ptr [esi + 0x18]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x18]
        push ebx
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [esi + 0x4]
        push 0x21
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x58b4c0
        call dword ptr [table_resolve_4037b0]
        mov eax, dword ptr ds:[0x58b4cc]
        add esp, 0x24
        mov ecx, dword ptr [eax + 0x18]
        mov edx, dword ptr [eax + 0x14]
        push ecx
        mov ecx, dword ptr [eax + 0x10]
        push edx
        mov edx, dword ptr [eax + 0xc]
        push ecx
        push edx
        push 0x20
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [esi + 0x18]
        push eax
        mov eax, dword ptr [esi + 0x8]
        push eax
        push ecx
        call dword ptr [child_node_add_47a1d0]
        mov dword ptr [esi + 0x1c], eax
        mov edx, dword ptr [eax + 0xc]
        push ebx
        push edx
        call dword ptr [node_reparent_537f10]
        mov eax, dword ptr [ebx + 0x14]
        push 0x0
        push 0x0
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        push 0x0
        push 0x0
        push 0x8ac
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x48
        push 0x0
        push 0x0
        push 0x14
        push ebx
        call dword ptr [input_dispatch]
        add esp, 0x10
        call dword ptr [frame_stats_warmup]
        jmp L_524cbf
    L_524a4b:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x14]
        fstp dword ptr [esi + 0x14]
        jmp L_524cbf
    L_524a5b:
        mov eax, ebp
        sub eax, 0x14
        jz L_524a86
        sub eax, 0x80b
        jz L_524a7c
        sub eax, 0x2
        jnz L_524cbf
        call dword ptr [call_4f4870_37_52b500]
        jmp L_524cbf
    L_524a7c:
        call dword ptr [call_4f4870_38_52b510]
        jmp L_524cbf
    L_524a86:
        push esi
        mov dword ptr [esi + 0x20], 0x0
        call dword ptr [list_slots_update_by_17_525a10]
        add esp, 0x4
        call dword ptr [global_5d2224_get]
        cmp eax, dword ptr [esi + 0x1c]
        jnz L_524aaa
        push 0x1
        call dword ptr [message_deliver_814_404300]
        add esp, 0x4
    L_524aaa:
        push 0x0
        push 0x0
        push 0x8ac
        push ebx
        jmp L_524cb7
    L_524ab9:
        lea eax, dword ptr [ebp - 0x823]
        cmp eax, 0x89
        ja L_524cbf
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_524d0c]
        cmp ecx, 0
        je L_524ad9
        cmp ecx, 1
        je L_524b16
        cmp ecx, 2
        je L_524b36
        cmp ecx, 3
        je L_524b8d
        cmp ecx, 4
        je L_524bb1
        cmp ecx, 5
        je L_524c4c
        cmp ecx, 6
        je L_524cbf
        int 3  // Sprungtabelle 0x524cf0 (7 Einträge), ecx vorher geprüft
    L_524ad9:
        mov edx, dword ptr [esp + 0x78]
        mov eax, dword ptr [edx + 0x10]
        sub eax, 0x79
        jz L_524b01
        dec eax
        jnz L_524cbf
        mov edx, dword ptr [esi + 0x20]
        push esi
        inc edx
        mov dword ptr [esi + 0x20], edx
        call dword ptr [list_slots_update_by_17_525a10]
        add esp, 0x4
        jmp L_524cbf
    L_524b01:
        mov edx, dword ptr [esi + 0x20]
        push esi
        dec edx
        mov dword ptr [esi + 0x20], edx
        call dword ptr [list_slots_update_by_17_525a10]
        add esp, 0x4
        jmp L_524cbf
    L_524b16:
        mov eax, dword ptr [esp + 0x78]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_524cbf
    L_524b36:
        mov eax, dword ptr [esp + 0x78]
        mov edx, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [eax + 0x10]
        mov eax, dword ptr [edx + 0x10]
        cmp ecx, eax
        jnz L_524cbf
        mov edx, dword ptr [ebx + 0x14]
        push 0x0
        push 0x0
        push 0x17
        push edx
        call dword ptr [input_dispatch]
        mov edi, eax
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push 0x20
        mov ecx, dword ptr [eax + 0xc]
        push 0x8a3
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push edi
        push 0x8a5
        mov eax, dword ptr [edx + 0xc]
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x30
        jmp L_524cbf
    L_524b8d:
        mov edx, dword ptr [esp + 0x78]
        mov ecx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [edx + 0x10]
        mov edx, dword ptr [ecx + 0x10]
        cmp eax, edx
        jnz L_524cbf
        push 0x0
        push 0x0
        push 0x8ac
        push ebx
        jmp L_524cb7
    L_524bb1:
        mov ecx, dword ptr [ebx + 0x14]
        push 0x0
        push 0x0
        push 0x17
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x4]
        mov ebp, eax
        push 0x40
        mov eax, dword ptr [edx + 0x18]
        lea edx, dword ptr [esp + 0x3c]
        push edx
        push 0x8a4
        mov ecx, dword ptr [eax + 0x1f4]
        mov eax, dword ptr [esi + 0x1c]
        mov dword ptr [esp + 0x88], ecx
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [input_dispatch]
        lea edi, dword ptr [esp + 0x48]
        or ecx, 0xffffffff
        xor eax, eax
        add esp, 0x20
        repne scasb
        not ecx
        dec ecx
        jz L_524c31
        lea edx, dword ptr [esp + 0x28]
        push 0x40
        push edx
        push ebp
        call dword ptr [strncpy_crt]
        mov eax, dword ptr [esp + 0x78]
        add esp, 0xc
        cmp ebp, eax
        jnz L_524c31
        mov ecx, dword ptr [esi + 0x4]
        lea eax, dword ptr [esp + 0x28]
        push 0x40
        push eax
        mov edx, dword ptr [ecx + 0x18]
        add edx, 0x50
        push edx
        call dword ptr [strncpy_crt]
        add esp, 0xc
    L_524c31:
        push 0x0
        push 0x0
        push 0x8ac
        push ebx
        call dword ptr [input_dispatch]
        mov ebp, dword ptr [esp + 0x84]
        add esp, 0x10
        jmp L_524cbf
    L_524c4c:
        mov eax, dword ptr [ebx + 0x14]
        push 0x0
        push 0x0
        push 0x17
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push 0x20
        push 0x8a3
        mov edx, dword ptr [ecx + 0xc]
        mov edi, eax
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push 0xffcfe1ff
        push 0x8aa
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [edi + 0x54]
        add esp, 0x30
        push 0x0
        push edi
        push edx
        call dword ptr [locale_text_1a7]
        add esp, 0x4
        push eax
        push 0x58b3ec
        call dword ptr [va_format]
        add esp, 0xc
        push eax
        mov eax, dword ptr [esi + 0x1c]
        push 0x8a5
        mov ecx, dword ptr [eax + 0xc]
        push ecx
    L_524cb7:
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_524cbf:
        mov eax, dword ptr [esp + 0x78]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x88]
        mov edx, esp
        mov dword ptr [edx], ebp
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x7c]
        push edx
        push ebx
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
RE_HOOK(0x524800, entry_2d_message_524800, "83 ec 58 53 8b 5c 24 60");

// Nachrichtenfunktion des Tabelleneintrags 0x25 (eingetragen in text_52.cpp, register_entry_25_525b10), nur als
// Direktwert erreichbar. Ruft u. a. message_deliver_814_404300, send_15_479fc0, list_remove_by_8_405470,
// node_reparent_list_405710; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt
// und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x525b70
__declspec(naked) int __cdecl entry_25_message_525b70(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x58
        push ebx
        mov ebx, dword ptr [esp + 0x60]
        push ebp
        push esi
        mov eax, dword ptr [ebx + 0x2c]
        push edi
        mov edi, dword ptr [esp + 0x74]
        mov esi, dword ptr [eax + 0x8]
        cmp edi, 0x821
        ja L_526133
        jz L_526129
        cmp edi, 0x7
        ja L_525f43
        jz L_526219
        mov eax, edi
        dec eax
        jz L_525c3f
        dec eax
        jnz L_526219
        push 0x1
        call dword ptr [message_deliver_814_404300]
        mov ecx, dword ptr [esi + 0x14]
        push ecx
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [esi + 0x1c]
        xor ebp, ebp
        add esp, 0x8
        cmp eax, ebp
        jz L_525be2
        mov edx, dword ptr [esi + 0x18]
        push eax
        push edx
        call dword ptr [list_remove_by_8_405470]
        add esp, 0x8
        mov dword ptr [esi + 0x1c], ebp
    L_525be2:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 0x18]
        mov ecx, dword ptr [eax]
        push ecx
        push edx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [esi + 0x18]
        push ebp
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x10
        cmp eax, ebp
        jz L_525c10
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], ebp
    L_525c10:
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebp
        jz L_525c23
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebp
    L_525c23:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebp
        jz L_526219
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], ebp
        jmp L_526219
    L_525c3f:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        push 0x0
        call dword ptr [input_dispatch_17_47a170]
        mov ecx, dword ptr [esp + 0x80]
        add esp, 0x8
        mov dword ptr [esi], ecx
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
        push 0x0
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
        push 0x7
        call dword ptr [table_560990_entry]
        mov ecx, dword ptr [eax + 0x10]
        add esp, 0x4
        push ecx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov edx, dword ptr [ebx + 0x2c]
        push edx
        push 0x0
        push 0x5263a0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        mov dword ptr [esi + 0xc], eax
        mov eax, dword ptr [esi]
        add esp, 0x48
        mov ecx, dword ptr [eax + 0x10]
        push 0x1
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0xc]
        push eax
        mov dword ptr [esi + 0x18], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        mov eax, dword ptr [esi + 0x18]
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x18]
        push ebx
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [esi + 0x18]
        mov edx, dword ptr [esp + 0x94]
        add esp, 0x18
        mov dword ptr [esi + 0x24], edx
        push 0x0
        push 0x0
        push 0x830
        push 0xa4
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [eax + 0xc]
        add esp, 0x8
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x18]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x830
        push 0xa5
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov eax, dword ptr [eax + 0xc]
        add esp, 0x8
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x18]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x830
        push 0xa6
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        mov edx, dword ptr [eax + 0xc]
        add esp, 0x8
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x830
        push 0xa7
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [eax + 0xc]
        add esp, 0x8
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x24]
        add esp, 0x10
        test eax, eax
        push 0x0
        push 0x0
        push 0x82f
        jnz L_525e41
        mov edx, dword ptr [esi + 0x18]
        push 0xa4
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov eax, dword ptr [eax + 0xc]
        add esp, 0x8
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x18]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x82f
        push 0xa5
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        mov edx, dword ptr [eax + 0xc]
        add esp, 0x8
        push edx
        jmp L_525e7c
    L_525e41:
        mov eax, dword ptr [esi + 0x18]
        push 0xa6
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        mov ecx, dword ptr [eax + 0xc]
        add esp, 0x8
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x18]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x82f
        push 0xa7
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        mov eax, dword ptr [eax + 0xc]
        add esp, 0x8
        push eax
    L_525e7c:
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi]
        add esp, 0x10
        mov edx, dword ptr [ecx + 0x10]
        push 0x2
        push 0x0
        mov eax, dword ptr [edx + 0xc]
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [eax + 0x18]
        mov ecx, dword ptr [eax + 0x14]
        add esp, 0xc
        push edx
        mov edx, dword ptr [eax + 0x10]
        mov eax, dword ptr [eax + 0xc]
        push ecx
        push edx
        push eax
        push 0x40
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [esi + 0x4]
        mov edx, dword ptr [esi + 0x18]
        push eax
        push ecx
        push edx
        call dword ptr [child_node_add_47a1d0]
        mov dword ptr [esi + 0x1c], eax
        mov eax, dword ptr [eax + 0xc]
        push ebx
        push eax
        call dword ptr [node_reparent_537f10]
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push 0x40
        push 0x8a3
        mov edx, dword ptr [ecx + 0xc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x1c]
        push 0x0
        push 0xffcfe1ff
        push 0x8aa
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x24]
        add esp, 0x48
        test eax, eax
        jnz L_525f13
        mov edx, dword ptr [esi + 0x1c]
        push 0x0
        push edx
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_525f13:
        push esi
        call dword ptr [platoon_files_list_5264f0]
        push ebx
        call dword ptr [send_15_479fc0]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push ebx
        mov dword ptr [esi + 0x14], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x1c
        call dword ptr [frame_stats_warmup]
        jmp L_526219
    L_525f43:
        cmp edi, 0x8
        jz L_525f5e
        cmp edi, 0x81f
        jnz L_526219
        call dword ptr [call_4f4870_38_52b510]
        jmp L_526219
    L_525f5e:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10]
        mov eax, dword ptr [esi + 0x28]
        or ebp, 0xffffffff
        cmp eax, ebp
        push 0x0
        fstp dword ptr [esi + 0x10]
        jz L_525fb5
        push 0x0
        push 0x0
        push 0xffff0000
        call dword ptr [global_5b1910_get]
        push eax
        push 0x429
        call dword ptr [locale_get_string]
        mov ecx, dword ptr [esi + 0x18]
        add esp, 0x4
        push eax
        mov eax, dword ptr [esi + 0x28]
        add eax, 0x99
        push eax
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [input_dispatch_843_4069c0]
        add esp, 0x1c
        jmp L_526219
    L_525fb5:
        mov edx, dword ptr [esi + 0x18]
        push 0xa4
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        mov eax, dword ptr [esi + 0x18]
        add esp, 0x8
        push 0x0
        push 0xa6
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        mov eax, dword ptr [esi + 0x20]
        add esp, 0x8
        cmp eax, ebp
        jz L_5260ac
        mov edx, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [esp + 0x28]
        push 0x40
        push ecx
        mov eax, dword ptr [edx + 0xc]
        push 0x8a4
        push eax
        call dword ptr [input_dispatch]
        lea edi, dword ptr [esp + 0x38]
        mov ecx, ebp
        xor eax, eax
        add esp, 0x10
        repne scasb
        not ecx
        dec ecx
        jz L_526058
        mov ecx, dword ptr [esi + 0x18]
        push 0x1
        push 0xa4
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        mov edx, dword ptr [esi + 0x18]
        add esp, 0x8
        push 0x1
        push 0xa6
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_526058:
        push 0x0
        push 0x0
        push 0x0
        push 0xffcf7d9b
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [esi + 0x20]
        mov edx, dword ptr [esi + 0x18]
        push eax
        lea eax, dword ptr [esp + 0x3c]
        add ecx, 0x99
        push eax
        push ecx
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [input_dispatch_843_4069c0]
        mov eax, dword ptr [esi + 0x24]
        add esp, 0x1c
        cmp eax, 0x1
        jnz L_526215
        mov eax, dword ptr [esi + 0x1c]
        push 0x1
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        jmp L_526215
    L_5260ac:
        mov ecx, dword ptr [esi + 0x1c]
        push 0x0
        push 0x40
        push 0x8a3
        mov edx, dword ptr [ecx + 0xc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x24]
        add esp, 0x10
        test eax, eax
        push 0x0
        jnz L_5260f4
        push 0x42a
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        mov eax, dword ptr [esi + 0x1c]
        push 0x8a5
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_526219
    L_5260f4:
        mov edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        push 0x0
        push 0x42b
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        mov eax, dword ptr [esi + 0x1c]
        push 0x8a5
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_526219
    L_526129:
        call dword ptr [call_4f4870_37_52b500]
        jmp L_526219
    L_526133:
        cmp edi, 0x82e
        ja L_5262e8
        jz L_5262b3
        mov eax, edi
        sub eax, 0x822
        jz L_526219
        dec eax
        jnz L_526219
        mov edx, dword ptr [esp + 0x78]
        mov edi, dword ptr [edx + 0x10]
        lea eax, dword ptr [edi - 0x99]
        cmp eax, 0xe
        ja L_526215
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_526390]
        cmp ecx, 0
        je L_52617e
        cmp ecx, 1
        je L_5261cd
        cmp ecx, 2
        je L_5262a6
        cmp ecx, 3
        je L_526247
        int 3  // Sprungtabelle 0x526380 (4 Einträge), ecx vorher geprüft
    L_52617e:
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x20], eax
        push 0x0
        push 0x40
        mov eax, dword ptr [edx + 0xc]
        push 0x8a3
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x20]
        mov eax, dword ptr [esi + 0x1c]
        shl ecx, 0x6
        push 0x0
        lea edx, dword ptr [ecx + esi*1 + 0x2c]
        mov ecx, dword ptr [eax + 0xc]
        push edx
        push 0x8a5
        push ecx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x24]
        add esp, 0x20
        cmp eax, 0x1
        jnz L_526215
        mov edx, dword ptr [esi + 0x1c]
        push edx
        call dword ptr [message_813_if_changed_404360]
        add esp, 0x4
        jmp L_526215
    L_5261cd:
        mov eax, dword ptr [esi + 0x20]
        mov ecx, dword ptr [eax*4 + 0x58b66c]
        push ecx
        call dword ptr [fn_4af440]
        mov esi, eax
        add esp, 0x4
        test esi, esi
        jz L_5261fb
        call dword ptr [global_5bb1a8_addr]
        push eax
        push esi
        call dword ptr [fn_4afa00]
        push esi
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0xc
    L_5261fb:
        mov edx, dword ptr [esp + 0x78]
        push 0x3ecccccd
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        push eax
    L_52620a:
        push 0x1
        push ebx
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
    L_526215:
        mov edi, dword ptr [esp + 0x74]
    L_526219:
        mov eax, dword ptr [esp + 0x78]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x88]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x7c]
        push edx
        push ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x58
        ret
    L_526247:
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [fn_4af440]
        mov edi, eax
        add esp, 0x4
        test edi, edi
        jz L_52628c
        mov edx, dword ptr [esi + 0x1c]
        lea ecx, dword ptr [edi + 0x10]
        push 0x40
        push ecx
        mov eax, dword ptr [edx + 0xc]
        push 0x8a4
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x20]
        mov edx, dword ptr [ecx*4 + 0x58b66c]
        push edx
        push edi
        call dword ptr [fn_4afa00]
        push edi
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0x1c
    L_52628c:
        mov eax, dword ptr [esi + 0x20]
        mov ecx, dword ptr [esp + 0x78]
        mov dword ptr [esi + 0x28], eax
        push 0x3ecccccd
        mov edx, dword ptr [ecx + 0x10]
        push 0x0
        push edx
        jmp L_52620a
    L_5262a6:
        push 0x3ecccccd
        push 0x0
        push edi
        jmp L_52620a
    L_5262b3:
        mov eax, dword ptr [esp + 0x78]
        mov eax, dword ptr [eax + 0x10]
        cmp eax, 0x99
        jl L_526219
        cmp eax, 0xa3
        jg L_526219
        shl eax, 0x9
        lea ecx, dword ptr [eax + esi*1 - 0x12f14]
        push ecx
        call dword ptr [call_47a170_47a510]
        add esp, 0x4
        jmp L_526219
    L_5262e8:
        cmp edi, 0x8ac
        jz L_526322
        cmp edi, 0x1016
        jnz L_526219
        mov edx, dword ptr [esp + 0x78]
        cmp dword ptr [edx + 0x8], 0x1
        jnz L_526219
        mov eax, edx
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_526219
    L_526322:
        mov eax, dword ptr [esi + 0x1c]
        lea edx, dword ptr [esp + 0x28]
        push 0x40
        push edx
        mov ecx, dword ptr [eax + 0xc]
        push 0x8a4
        push ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        push 0x0
        push 0x0
        push 0x0
        push 0xffcf7d9b
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [esi + 0x18]
        push eax
        mov eax, dword ptr [esi + 0x20]
        lea edx, dword ptr [esp + 0x3c]
        add eax, 0x99
        push edx
        push eax
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [input_dispatch_843_4069c0]
        add esp, 0x1c
        mov dword ptr [esi + 0x20], 0xffffffff
        jmp L_526219
    }
}
RE_HOOK(0x525b70, entry_25_message_525b70, "83 ec 58 53 8b 5c 24 60");

// Nachrichtenfunktion des Tabelleneintrags 0x24 (eingetragen in text_52.cpp, register_entry_24_526690), nur als
// Direktwert erreichbar. Ruft u. a. send_15_479fc0, list_remove_by_8_405470, node_reparent_list_405710,
// input_dispatch_82f_all_4055b0; Texte "Johnny", "Wildcats"; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem
// Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x5266f0
__declspec(naked) int __cdecl entry_24_message_5266f0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x24]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x34]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0x821
        mov ebx, dword ptr [eax + 0x8]
        ja L_526b97
        jz L_526b8d
        cmp edi, 0x7
        ja L_526ad4
        jz L_526aa9
        mov eax, edi
        dec eax
        jz L_5267d1
        dec eax
        jnz L_526aa9
        mov ecx, dword ptr [ebx + 0x14]
        push ecx
        call dword ptr [send_15_479fc0]
        mov edx, dword ptr [ebx]
        mov eax, dword ptr [edx + 0x10]
        mov edx, dword ptr [ebx + 0xa0]
        push edx
        mov ecx, dword ptr [eax + 0x10]
        mov esi, dword ptr [ecx + 0x1c]
        push esi
        call dword ptr [list_remove_by_8_405470]
        mov eax, dword ptr [ebx + 0xa4]
        push eax
        push esi
        call dword ptr [list_remove_by_8_405470]
        mov eax, dword ptr [ebx]
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax]
        push ecx
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [ebx]
        xor esi, esi
        push esi
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x24
        cmp eax, esi
        jz L_5267a2
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], esi
    L_5267a2:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, esi
        jz L_5267b5
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], esi
    L_5267b5:
        mov eax, dword ptr [ebx + 0x4]
        cmp eax, esi
        jz L_526aa9
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x4], esi
        jmp L_526aa9
    L_5267d1:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        push 0x0
        call dword ptr [input_dispatch_17_47a170]
        mov eax, dword ptr [esp + 0x40]
        add esp, 0x8
        mov dword ptr [ebx], eax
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
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea ecx, dword ptr [esp + 0x24]
        push 0x0
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x4], eax
        mov ecx, dword ptr [ebp + 0x2c]
        push ecx
        push 0x0
        push 0x526d40
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebp
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [timer_add_537610]
        add esp, 0x48
        mov dword ptr [ebx + 0xc], eax
        mov dword ptr [ebx + 0x98], 0x0
        push 0x2
        call dword ptr [table_592488_entry]
        mov edx, dword ptr [eax]
        lea eax, dword ptr [ebx + 0x18]
        push 0x40
        push 0x58b780
        mov dword ptr [ebx + 0x9c], edx
        push eax
        call dword ptr [strncpy_crt]
        lea eax, dword ptr [ebx + 0x58]
        push 0x40
        push 0x58b774
        push eax
        call dword ptr [strncpy_crt]
        mov eax, dword ptr [ebx]
        push 0x1
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x10]
        mov esi, dword ptr [edx + 0x1c]
        push esi
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        push esi
        call dword ptr [input_dispatch_82f_all_4055b0]
        push ebp
        push esi
        call dword ptr [node_reparent_list_405710]
        mov eax, dword ptr [ebx]
        push 0x1
        push 0x0
        mov edi, dword ptr [eax + 0x10]
        mov ecx, dword ptr [edi + 0xc]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [ebx + 0xa8], eax
        mov eax, dword ptr [edi + 0xc]
        add esp, 0x40
        mov ecx, dword ptr [eax + 0x1c]
        push 0x2
        push 0x0
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [ebx + 0xac], eax
        mov edx, dword ptr [edi + 0xc]
        push 0x3
        push 0x0
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, dword ptr [eax + 0x18]
        mov edx, dword ptr [eax + 0x14]
        add esp, 0x18
        push ecx
        mov ecx, dword ptr [eax + 0x10]
        push edx
        mov edx, dword ptr [eax + 0xc]
        push ecx
        push edx
        push 0x18
        call dword ptr [global_5b1910_get]
        push eax
        mov eax, dword ptr [ebx + 0x4]
        push eax
        push esi
        call dword ptr [child_node_add_47a1d0]
        mov dword ptr [ebx + 0xa0], eax
        mov ecx, dword ptr [eax + 0xc]
        push 0x0
        push 0xe
        push 0x8a3
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0xa0]
        lea eax, dword ptr [ebx + 0x58]
        push 0x0
        push eax
        mov eax, dword ptr [edx + 0xc]
        push 0x8a5
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [ebx + 0xa0]
        add esp, 0x40
        mov edx, dword ptr [ecx + 0xc]
        push 0x0
        push 0xffcfe1ff
        push 0x8aa
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [edi + 0xc]
        push 0x4
        push 0x0
        mov ecx, dword ptr [eax + 0x1c]
        push ecx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov edx, dword ptr [eax + 0x18]
        mov ecx, dword ptr [eax + 0x14]
        add esp, 0x1c
        push edx
        mov edx, dword ptr [eax + 0x10]
        mov eax, dword ptr [eax + 0xc]
        push ecx
        push edx
        push eax
        push 0x19
        call dword ptr [global_5b1910_get]
        mov ecx, dword ptr [ebx + 0x4]
        push eax
        push ecx
        push esi
        call dword ptr [child_node_add_47a1d0]
        mov dword ptr [ebx + 0xa4], eax
        mov edx, dword ptr [eax + 0xc]
        push 0x0
        push 0x10
        push 0x8a3
        push edx
        call dword ptr [input_dispatch]
        lea eax, dword ptr [ebx + 0x18]
        push 0x0
        push eax
        mov eax, dword ptr [ebx + 0xa4]
        push 0x8a5
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0xa4]
        add esp, 0x40
        mov eax, dword ptr [edx + 0xc]
        push 0x0
        push 0xffcfe1ff
        push 0x8aa
        push eax
        call dword ptr [input_dispatch]
        fild dword ptr [esi + 0xc]
        add esp, 0xc
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c708]
        fstp dword ptr [esp]
        fild dword ptr [esi + 0x8]
        push ecx
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c70c]
        fstp dword ptr [esp]
        push esi
        call dword ptr [rect_update_all_405600]
        push ebp
        call dword ptr [send_15_479fc0]
        push ebx
        mov dword ptr [ebx + 0x14], eax
        call dword ptr [cycle_text_send_8a5_527010]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x28
        call dword ptr [frame_stats_warmup]
    L_526aa5:
        mov edi, dword ptr [esp + 0x34]
    L_526aa9:
        mov ecx, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x48]
        mov eax, esp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x3c]
        push eax
        push ebp
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_526ad4:
        cmp edi, 0x8
        jz L_526ae8
        cmp edi, 0x81f
        jnz L_526aa9
        call dword ptr [call_4f4870_38_52b510]
        jmp L_526aa9
    L_526ae8:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x10]
        mov ecx, dword ptr [ebx + 0xa4]
        lea edi, dword ptr [ebx + 0x18]
        push 0x40
        push edi
        push 0x8a4
        fstp dword ptr [ebx + 0x10]
        mov edx, dword ptr [ecx + 0xc]
        push edx
        call dword ptr [input_dispatch]
        mov eax, dword ptr [ebx + 0xa0]
        lea esi, dword ptr [ebx + 0x58]
        push 0x40
        push esi
        mov ecx, dword ptr [eax + 0xc]
        push 0x8a4
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx]
        add esp, 0x20
        mov eax, dword ptr [edx + 0x10]
        push 0x1
        push 0x16
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        or ecx, 0xffffffff
        xor eax, eax
        add esp, 0x8
        repne scasb
        not ecx
        dec ecx
        jz L_526b67
        mov edi, esi
        or ecx, 0xffffffff
        repne scasb
        not ecx
        dec ecx
        jnz L_526aa5
    L_526b67:
        mov eax, dword ptr [ebx]
        push 0x0
        push 0x16
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x1c]
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        jmp L_526aa5
    L_526b8d:
        call dword ptr [call_4f4870_37_52b500]
        jmp L_526aa9
    L_526b97:
        cmp edi, 0x82e
        ja L_526ced
        jz L_526ccd
        mov eax, edi
        sub eax, 0x822
        jz L_526aa9
        dec eax
        jnz L_526aa9
        mov ecx, dword ptr [esp + 0x38]
        mov eax, dword ptr [ecx + 0x10]
        add eax, -0x12
        cmp eax, 0x5
        ja L_526aa9
        cmp eax, 0
        je L_526bd7
        cmp eax, 1
        je L_526bf2
        cmp eax, 2
        je L_526c0d
        cmp eax, 3
        je L_526c34
        cmp eax, 4
        je L_526c5b
        cmp eax, 5
        je L_526cb4
        int 3  // Sprungtabelle 0x526d20 (6 Einträge), eax vorher geprüft
    L_526bd7:
        mov edx, dword ptr [ebx + 0x98]
        push ebx
        dec edx
        mov dword ptr [ebx + 0x98], edx
        call dword ptr [cycle_text_send_8a5_527010]
        add esp, 0x4
        jmp L_526aa9
    L_526bf2:
        mov edx, dword ptr [ebx + 0x98]
        push ebx
        inc edx
        mov dword ptr [ebx + 0x98], edx
        call dword ptr [cycle_text_send_8a5_527010]
        add esp, 0x4
        jmp L_526aa9
    L_526c0d:
        mov ecx, dword ptr [ebx + 0x9c]
        dec ecx
        mov eax, ecx
        mov dword ptr [ebx + 0x9c], ecx
        cmp eax, 0x1
        jnz L_526aa9
        mov dword ptr [ebx + 0x9c], 0x13
        jmp L_526aa9
    L_526c34:
        mov ecx, dword ptr [ebx + 0x9c]
        inc ecx
        mov eax, ecx
        mov dword ptr [ebx + 0x9c], ecx
        cmp eax, 0x14
        jnz L_526aa9
        mov dword ptr [ebx + 0x9c], 0x2
        jmp L_526aa9
    L_526c5b:
        mov edx, dword ptr [ebx + 0xa4]
        lea esi, dword ptr [ebx + 0x18]
        push 0x40
        push esi
        mov eax, dword ptr [edx + 0xc]
        push 0x8a4
        push eax
        call dword ptr [input_dispatch]
        mov edx, dword ptr [ebx + 0xa0]
        lea ecx, dword ptr [ebx + 0x58]
        push 0x40
        push ecx
        mov eax, dword ptr [edx + 0xc]
        push 0x8a4
        push eax
        call dword ptr [input_dispatch]
        mov edi, dword ptr [ebx]
        push 0x3ecccccd
        push 0x0
        add edi, 0x20
        mov ecx, 0x22
        push 0x1
        push 0x1
        push ebp
        rep movsd
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x34
        jmp L_526aa5
    L_526cb4:
        push 0x3ecccccd
        push 0x0
        push 0x0
        push 0x1
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_526aa9
    L_526ccd:
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_526aa9
    L_526ced:
        cmp edi, 0x1016
        jnz L_526aa9
        mov eax, dword ptr [esp + 0x38]
        cmp dword ptr [eax + 0x8], 0x1
        jnz L_526aa9
        mov ecx, eax
        push 0x0
        mov edx, dword ptr [ecx + 0xc]
        push edx
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_526aa9
    }
}
RE_HOOK(0x5266f0, entry_24_message_5266f0, "83 ec 18 53 55 8b 6c 24 24");

// Nachrichtenfunktion des Tabelleneintrags 0x36 (eingetragen in text_52.cpp, register_entry_36_527070), nur als
// Direktwert erreichbar. Ruft u. a. message_deliver_814_404300, send_15_479fc0, node_reparent_list_405710,
// input_dispatch_82f_all_4055b0; 1 Sprungtabelle als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode (mit cl
// übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x5270d0
__declspec(naked) int __cdecl entry_36_message_5270d0(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x24]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x34]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0x821
        mov ebx, dword ptr [eax + 0x8]
        ja L_52731a
        jz L_527310
        cmp edi, 0x7
        ja L_5272e5
        jz L_527619
        mov eax, edi
        dec eax
        jz L_527186
        dec eax
        jnz L_527619
        push 0x1
        call dword ptr [message_deliver_814_404300]
        mov ecx, dword ptr [ebx + 0x14]
        push ecx
        call dword ptr [send_15_479fc0]
        mov edx, dword ptr [ebx]
        mov ecx, dword ptr [ebx + 0x18]
        mov eax, dword ptr [edx]
        push eax
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [ebx + 0x18]
        xor esi, esi
        push esi
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0xc]
        add esp, 0x18
        cmp eax, esi
        jz L_527152
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [ebx + 0xc], esi
    L_527152:
        mov eax, dword ptr [ebx + 0x8]
        cmp eax, esi
        jz L_527165
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [ebx + 0x8], esi
    L_527165:
        mov eax, dword ptr [ebx + 0x4]
        cmp eax, esi
        jz L_527178
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [ebx + 0x4], esi
    L_527178:
        push ebx
        call dword ptr [options_apply_reinit_5286b0]
        add esp, 0x4
        jmp L_527619
    L_527186:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        xor esi, esi
        push esi
        call dword ptr [input_dispatch_17_47a170]
        mov eax, dword ptr [esp + 0x40]
        add esp, 0x8
        mov dword ptr [ebx], eax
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
        push esi
        push esi
        push esi
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push esi
        lea ecx, dword ptr [esp + 0x24]
        push esi
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [ebx + 0x4], eax
        mov ecx, dword ptr [ebp + 0x2c]
        push ecx
        push esi
        push 0x5276e0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push esi
        push 0x1
        push ebp
        mov dword ptr [ebx + 0x8], eax
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [ebx]
        mov dword ptr [ebx + 0xc], eax
        add esp, 0x48
        mov eax, dword ptr [edx + 0x10]
        push 0x1
        mov ecx, dword ptr [eax + 0x10]
        mov eax, dword ptr [ecx + 0x8]
        push eax
        mov dword ptr [ebx + 0x18], eax
        call dword ptr [obj_set_flag4_list_4056a0]
        mov edx, dword ptr [ebx + 0x18]
        push 0x1
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [ebx + 0x18]
        push ebp
        push eax
        call dword ptr [node_reparent_list_405710]
        mov dword ptr [ebx + 0x20], esi
        mov dword ptr [ebx + 0x24], esi
        mov dword ptr [ebx + 0x28], esi
        call dword ptr [options_get]
        lea edi, dword ptr [ebx + 0x2c]
        mov ecx, 0xf
        mov esi, eax
        rep movsd
        lea ecx, dword ptr [ebx + 0x68]
        push ecx
        call dword ptr ds:[0x55c01c]
        push ebx
        call dword ptr [options_video_menu_init_527f60]
        push ebp
        call dword ptr [send_15_479fc0]
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push ebp
        mov dword ptr [ebx + 0x14], eax
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x38
        call dword ptr [frame_stats_warmup]
        mov edi, dword ptr [esp + 0x34]
        jmp L_527619
    L_5272e5:
        cmp edi, 0x8
        jz L_527300
        cmp edi, 0x81f
        jnz L_527619
        call dword ptr [call_4f4870_38_52b510]
        jmp L_527619
    L_527300:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [ebx + 0x10]
        fstp dword ptr [ebx + 0x10]
        jmp L_527619
    L_527310:
        call dword ptr [call_4f4870_37_52b500]
        jmp L_527619
    L_52731a:
        cmp edi, 0x82e
        ja L_5275f4
        jz L_5275d7
        mov eax, edi
        sub eax, 0x822
        jz L_527619
        dec eax
        jnz L_527619
        mov esi, dword ptr [esp + 0x38]
        mov ecx, dword ptr [esi + 0x10]
        lea eax, dword ptr [ecx - 0xa8]
        cmp eax, 0x24
        ja L_527619
        cmp eax, 0
        je L_52735d
        cmp eax, 1
        je L_52735d
        cmp eax, 2
        je L_52735d
        cmp eax, 3
        je L_52735d
        cmp eax, 4
        je L_52735d
        cmp eax, 5
        je L_52735d
        cmp eax, 6
        je L_52735d
        cmp eax, 7
        je L_52735d
        cmp eax, 8
        je L_52735d
        cmp eax, 9
        je L_52735d
        cmp eax, 10
        je L_52735d
        cmp eax, 11
        je L_527388
        cmp eax, 12
        je L_52739d
        cmp eax, 13
        je L_5273b2
        cmp eax, 14
        je L_5273c7
        cmp eax, 15
        je L_527401
        cmp eax, 16
        je L_52741d
        cmp eax, 17
        je L_5273dc
        cmp eax, 18
        je L_5273f8
        cmp eax, 19
        je L_527439
        cmp eax, 20
        je L_52744e
        cmp eax, 21
        je L_527463
        cmp eax, 22
        je L_527478
        cmp eax, 23
        je L_52748d
        cmp eax, 24
        je L_5274a2
        cmp eax, 25
        je L_5274b7
        cmp eax, 26
        je L_5274cc
        cmp eax, 27
        je L_5274e1
        cmp eax, 28
        je L_5274f6
        cmp eax, 29
        je L_52750b
        cmp eax, 30
        je L_527525
        cmp eax, 31
        je L_52753f
        cmp eax, 32
        je L_527559
        cmp eax, 33
        je L_527573
        cmp eax, 34
        je L_527594
        cmp eax, 35
        je L_52759f
        cmp eax, 36
        je L_5275b4
        int 3  // Sprungtabelle 0x527644 (37 Einträge), eax vorher geprüft
    L_52735d:
        lea edx, dword ptr [eax + eax*4]
        push ebx
        mov ecx, dword ptr [ebx + edx*4 + 0x7c]
        lea eax, dword ptr [ebx + edx*4]
        mov dword ptr [ebx + 0x68], ecx
        mov edx, dword ptr [eax + 0x80]
        mov dword ptr [ebx + 0x20], 0x1
        mov dword ptr [ebx + 0x6c], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_527388:
        mov edx, dword ptr [ebx + 0x1c]
        push ebx
        dec edx
        mov dword ptr [ebx + 0x1c], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_52739d:
        mov edx, dword ptr [ebx + 0x1c]
        push ebx
        inc edx
        mov dword ptr [ebx + 0x1c], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5273b2:
        mov edx, dword ptr [ebx + 0x3c]
        push ebx
        dec edx
        mov dword ptr [ebx + 0x3c], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5273c7:
        mov edx, dword ptr [ebx + 0x3c]
        push ebx
        inc edx
        mov dword ptr [ebx + 0x3c], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5273dc:
        mov dword ptr [ebx + 0x70], 0x10
    L_5273e3:
        push ebx
        mov dword ptr [ebx + 0x24], 0x1
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5273f8:
        mov dword ptr [ebx + 0x70], 0x20
        jmp L_5273e3
    L_527401:
        push ebx
        mov dword ptr [ebx + 0x74], 0x10
        mov dword ptr [ebx + 0x28], 0x1
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_52741d:
        push ebx
        mov dword ptr [ebx + 0x74], 0x20
        mov dword ptr [ebx + 0x28], 0x1
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_527439:
        mov edx, dword ptr [ebx + 0x40]
        push ebx
        dec edx
        mov dword ptr [ebx + 0x40], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_52744e:
        mov edx, dword ptr [ebx + 0x40]
        push ebx
        inc edx
        mov dword ptr [ebx + 0x40], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_527463:
        mov edx, dword ptr [ebx + 0x44]
        push ebx
        dec edx
        mov dword ptr [ebx + 0x44], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_527478:
        mov edx, dword ptr [ebx + 0x44]
        push ebx
        inc edx
        mov dword ptr [ebx + 0x44], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_52748d:
        mov edx, dword ptr [ebx + 0x48]
        push ebx
        dec edx
        mov dword ptr [ebx + 0x48], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5274a2:
        mov edx, dword ptr [ebx + 0x48]
        push ebx
        inc edx
        mov dword ptr [ebx + 0x48], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5274b7:
        push ebx
        mov dword ptr [ebx + 0x50], 0x0
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5274cc:
        push ebx
        mov dword ptr [ebx + 0x50], 0x1
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5274e1:
        mov edx, dword ptr [ebx + 0x4c]
        push ebx
        dec edx
        mov dword ptr [ebx + 0x4c], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_5274f6:
        mov edx, dword ptr [ebx + 0x4c]
        push ebx
        inc edx
        mov dword ptr [ebx + 0x4c], edx
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_52750b:
        fld dword ptr [ebx + 0x58]
        fsub dword ptr ds:[0x55c33c]
        push ebx
        fstp dword ptr [ebx + 0x58]
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_527525:
        fld dword ptr [ebx + 0x58]
        fadd dword ptr ds:[0x55c33c]
        push ebx
        fstp dword ptr [ebx + 0x58]
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_52753f:
        fld dword ptr [ebx + 0x5c]
        fsub dword ptr ds:[0x55c33c]
        push ebx
        fstp dword ptr [ebx + 0x5c]
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_527559:
        fld dword ptr [ebx + 0x5c]
        fadd dword ptr ds:[0x55c33c]
        push ebx
        fstp dword ptr [ebx + 0x5c]
        call dword ptr [options_video_menu_init_527f60]
        add esp, 0x4
        jmp L_527619
    L_527573:
        fld dword ptr [ebx + 0x60]
        fsub dword ptr ds:[0x55c33c]
    L_52757c:
        fstp dword ptr [ebx + 0x60]
        push ebx
        call dword ptr [options_video_menu_init_527f60]
        push 0x3c
        call dword ptr [sound_play_dialogue_4f4c30]
        add esp, 0x8
        jmp L_527619
    L_527594:
        fld dword ptr [ebx + 0x60]
        fadd dword ptr ds:[0x55c33c]
        jmp L_52757c
    L_52759f:
        push 0x3ecccccd
        push 0x0
        push ecx
        push 0x1
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_527619
    L_5275b4:
        call dword ptr [options_get]
        push eax
        call dword ptr [sub_402fe0]
        mov eax, dword ptr [esi + 0x10]
        push 0x3ecccccd
        push 0x0
        push eax
        push 0x1
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x18
        jmp L_527619
    L_5275d7:
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_527619
    L_5275f4:
        cmp edi, 0x1016
        jnz L_527619
        mov eax, dword ptr [esp + 0x38]
        cmp dword ptr [eax + 0x8], 0x1
        jnz L_527619
        mov ecx, eax
        push 0x0
        mov edx, dword ptr [ecx + 0xc]
        push edx
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_527619:
        mov ecx, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov edx, dword ptr [esp + 0x48]
        mov eax, esp
        mov dword ptr [eax], edi
        mov dword ptr [eax + 0x4], ecx
        mov dword ptr [eax + 0x8], edx
        mov eax, dword ptr [esp + 0x3c]
        push eax
        push ebp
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
RE_HOOK(0x5270d0, entry_36_message_5270d0, "83 ec 18 53 55 8b 6c 24 24");

// Rückruf, nur als Direktwert erreichbar (Fundstelle laut work/x_inventory.txt eine andere Rückruffunktion).
// Ruft u. a. send_35fff_table560990_7_51d490, list58_call_53a780_53b030, list_58_find_next_by_key_539f20,
// locale_get_string. naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe
// verglichen).
// FUNCTION: STTA 0x5276e0
__declspec(naked) int __cdecl fn_5276e0() {
    __asm {
        mov eax, dword ptr [esp + 0xc]
        mov edx, dword ptr [esp + 0x8]
        push ebx
        push ebp
        mov ebx, dword ptr [eax + 0x8]
        push esi
        mov esi, dword ptr [esp + 0x10]
        push edi
        mov ecx, dword ptr [ebx]
        push eax
        push edx
        push esi
        mov edi, dword ptr [ecx + 0x10]
        call dword ptr [send_35fff_table560990_7_51d490]
        mov eax, dword ptr [edi + 0xc]
        push 0x40000000
        push 0x0
        push 0x0
        mov edi, dword ptr [eax + 0x8]
        mov eax, dword ptr [eax]
        push eax
        push esi
        call dword ptr [list58_call_53a780_53b030]
        push 0x14
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x2c
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f0
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x15
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f1
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x16
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov ecx, dword ptr [ebx + 0x3c]
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [quality_text_528630]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x17
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f2
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x18
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        mov edx, dword ptr [ebx + 0x70]
        fstp dword ptr [esp]
        push edx
        push 0x3f3
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x19
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f4
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x1a
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [ebx + 0x74]
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push eax
        push 0x3f3
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [va_format]
        add esp, 0x8
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x1b
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f5
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x1c
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov ecx, dword ptr [ebx + 0x40]
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [quality_text_528630]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x1d
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f6
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x1e
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        mov edx, dword ptr [ebx + 0x44]
        mov dword ptr [esp + 0x28], eax
        push ecx
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push edx
        call dword ptr [quality_text_528630]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x1f
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f7
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x20
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        mov dword ptr [esp + 0x28], eax
        fild dword ptr [esp + 0x28]
        mov eax, dword ptr [ebx + 0x48]
        push ecx
        fstp dword ptr [esp]
        push eax
        call dword ptr [quality_text_528630]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x28
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f8
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        push 0x2
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x29
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3f9
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x2a
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ebp, eax
        mov eax, dword ptr [ebx + 0x50]
        add esp, 0x28
        cmp eax, 0x1
        jnz L_527c33
        push 0x3fa
        jmp L_527c38
    L_527c33:
        push 0x3fb
    L_527c38:
        call dword ptr [locale_get_string]
        mov ecx, eax
        mov eax, dword ptr [ebp + 0x14]
        fild dword ptr [ebp + 0x10]
        cdq
        add esp, 0x4
        sub eax, edx
        mov edx, dword ptr [ebp + 0xc]
        push 0xffcfe1ff
        push 0x3f800000
        sar eax, 0x1
        push ecx
        add eax, edx
        mov dword ptr [esp + 0x28], eax
        fstp dword ptr [esp]
        fild dword ptr [esp + 0x28]
        push ecx
        fstp dword ptr [esp]
        push ecx
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x2b
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3fc
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x2c
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov ecx, dword ptr [ebx + 0x4c]
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [quality_text_528630]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x2d
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3fd
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x2e
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        mov edx, dword ptr [ebx + 0x58]
        mov dword ptr [esp + 0x28], eax
        push ecx
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push edx
        call dword ptr [format_scaled_int_528680]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x2f
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3fe
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x30
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        mov eax, dword ptr [ebx + 0x5c]
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push eax
        call dword ptr [format_scaled_int_528680]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x31
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        mov ecx, eax
        add esp, 0x28
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        cdq
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push 0x3f800000
        push ecx
        sar eax, 0x1
        fstp dword ptr [esp]
        add eax, edx
        push ecx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push 0x3ff
        call dword ptr [locale_get_string]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        push 0x32
        push 0x0
        push edi
        call dword ptr [list_58_find_next_by_key_539f20]
        add esp, 0x28
        mov ecx, eax
        mov eax, dword ptr [ecx + 0x14]
        push 0xffcfe1ff
        fild dword ptr [ecx + 0x10]
        push 0x3f800000
        push ecx
        cdq
        fstp dword ptr [esp]
        sub eax, edx
        mov edx, dword ptr [ecx + 0xc]
        push ecx
        sar eax, 0x1
        mov ecx, dword ptr [ebx + 0x60]
        add eax, edx
        mov dword ptr [esp + 0x2c], eax
        fild dword ptr [esp + 0x2c]
        fstp dword ptr [esp]
        push ecx
        call dword ptr [format_scaled_int_528680]
        add esp, 0x4
        push eax
        call dword ptr [global_5b1910_get]
        push eax
        push esi
        call dword ptr [string_draw_minus_scaled_width_shadow_5387f0]
        fild dword ptr [edi + 0x50]
        add esp, 0x1c
        fmul dword ptr ds:[0x55c308]
        push 0x3fc00000
        push ecx
        fsubr dword ptr ds:[0x55c708]
        fstp dword ptr [esp]
        fild dword ptr [edi + 0x4c]
        push ecx
        fmul dword ptr ds:[0x55c308]
        fsubr dword ptr ds:[0x55c70c]
        fstp dword ptr [esp]
        push edi
        push esi
        call dword ptr [list58_call_53a780_53b030]
        mov edx, dword ptr [ebx + 0x18]
        push -0x1
        push edx
        push esi
        call dword ptr [input_dispatch_833_all_4054b0]
        add esp, 0x20
        mov eax, 0x1
        pop edi
        pop esi
        pop ebp
        pop ebx
        ret
    }
}
RE_HOOK(0x5276e0, fn_5276e0, "8b 44 24 0c 8b 54 24 08");

// Nachrichtenfunktion des Tabelleneintrags 0x28 (eingetragen in text_52.cpp, register_entry_28_528810), nur als
// Direktwert erreichbar. Ruft u. a. message_deliver_814_404300, input_dispatch_17_47a170, sub_402450,
// table_560990_entry; Texte "c1m1a", "c1m1b"; 4 Sprungtabellen als cmp/je-Kette. naked asm 1:1 aus dem Maschinencode
// (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x528870
__declspec(naked) int __cdecl entry_28_message_528870(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x2c]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x2c]
        cmp ebp, 0x17
        mov eax, dword ptr [edi + 0x2c]
        mov esi, dword ptr [eax + 0x8]
        ja L_528e5a
        jz L_528e31
        lea eax, dword ptr [ebp - 0x1]
        cmp eax, 0x15
        ja L_528f5f
        xor ecx, ecx
        mov cl, byte ptr [eax + re_sw_528fb0]
        cmp ecx, 0
        je L_5288af
        cmp ecx, 1
        je L_528b38
        cmp ecx, 2
        je L_528f5f
        cmp ecx, 3
        je L_528bd5
        cmp ecx, 4
        je L_528be5
        cmp ecx, 5
        je L_528d62
        cmp ecx, 6
        je L_528e0b
        cmp ecx, 7
        je L_528e26
        cmp ecx, 8
        je L_528f5f
        int 3  // Sprungtabelle 0x528f8c (9 Einträge), ecx vorher geprüft
    L_5288af:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        xor ebx, ebx
        push ebx
        call dword ptr [input_dispatch_17_47a170]
        mov eax, dword ptr [esp + 0x40]
        add esp, 0x8
        mov dword ptr [esi], eax
        mov dword ptr [eax + 0x1810], ebx
        mov edx, dword ptr [esi]
        mov dword ptr [edx + 0x1814], ebx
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
        push ebx
        push ebx
        push ebx
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push ebx
        lea eax, dword ptr [esp + 0x24]
        push ebx
        lea ecx, dword ptr [esp + 0x30]
        push eax
        push ecx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov edx, dword ptr [eax + 0x10]
        add esp, 0x4
        push edx
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov ecx, dword ptr [edi + 0x2c]
        push ecx
        push ebx
        push 0x529020
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push ebx
        push 0x1
        push edi
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0xc], eax
        add esp, 0x48
        mov eax, dword ptr [edx + 0x18]
        add eax, 0xd8
        push eax
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x24], eax
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x10]
        mov eax, dword ptr [eax + 0x30]
        mov dword ptr [esi + 0x14], eax
        fild dword ptr [eax + 0xc]
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        push ebx
        push eax
        call dword ptr [rect_update_all_405600]
        mov ecx, dword ptr [esi + 0x14]
        push edi
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [esi + 0x14]
        push 0x1
        push edx
        call dword ptr [obj_set_flag4_list_4056a0]
        mov eax, dword ptr [esi + 0x14]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x24]
        push 0x58b2d8
        mov edx, dword ptr [ecx + 0x4]
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x2c
        test eax, eax
        jz L_528a4d
        mov eax, dword ptr [esi + 0x24]
        push 0x58b800
        mov ecx, dword ptr [eax + 0x4]
        push ecx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_528a4d
        mov edx, dword ptr [esi + 0x24]
        push 0x58b7f8
        mov eax, dword ptr [edx + 0x4]
        push eax
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jz L_528a4d
        mov ecx, dword ptr [esi + 0x24]
        push 0x58b7f0
        mov edx, dword ptr [ecx + 0x4]
        push edx
        call dword ptr [strcmpi_crt]
        add esp, 0x8
        test eax, eax
        jnz L_528a95
    L_528a4d:
        mov eax, dword ptr [esi + 0x14]
        push ebx
        push 0x6
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        mov ecx, dword ptr [esi + 0x14]
        add esp, 0x8
        push ebx
        push 0x7
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        mov edx, dword ptr [esi + 0x14]
        add esp, 0x8
        push ebx
        push 0x8
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_528a95:
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x34]
        mov dword ptr [esi + 0x18], eax
        fild dword ptr [eax + 0xc]
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        push ebx
        push eax
        call dword ptr [rect_update_all_405600]
        mov eax, dword ptr [esi + 0x18]
        push edi
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esi + 0x18]
        push 0x1
        push ecx
        call dword ptr [obj_set_flag4_list_4056a0]
        mov edx, dword ptr [esi + 0x18]
        push ebx
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi]
        mov dword ptr [esi + 0x1c], ebx
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        call dword ptr [best_slot_le6_4affd0]
        mov eax, dword ptr [eax + 0x40]
        add esp, 0x28
        cmp eax, -0x1
        mov dword ptr [esi + 0x20], eax
        jnz L_528aff
        push 0x58b7c0
        call dword ptr [bt_fatal]
        add esp, 0x4
    L_528aff:
        mov edx, dword ptr [esi]
        push 0x2
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x58b7a8
        call dword ptr [table_resolve_4037b0]
        mov eax, dword ptr [esi]
        push ebx
        push eax
        push ebx
        push edi
        push 0x2b
        call dword ptr [table_instance_new_5379f0]
        push ebx
        push ebx
        push 0x13
        push edi
        mov dword ptr [esi + 0x2c], eax
        call dword ptr [input_dispatch]
        add esp, 0x30
        call dword ptr [frame_stats_warmup]
        jmp L_528f5f
    L_528b38:
        call dword ptr [sound_stream_close_all_4f5230]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x13
        push edi
        call dword ptr [input_dispatch]
        mov eax, dword ptr [esi + 0x2c]
        add esp, 0x10
        cmp eax, ebx
        jz L_528b60
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
    L_528b60:
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x14]
        mov edx, dword ptr [ecx]
        push edx
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esi]
        mov eax, dword ptr [esi + 0x18]
        mov edx, dword ptr [ecx]
        push edx
        push eax
        call dword ptr [node_reparent_list_405710]
        mov ecx, dword ptr [esi + 0x14]
        push ebx
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov edx, dword ptr [esi + 0x18]
        push ebx
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x20
        cmp eax, ebx
        jz L_528ba6
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], ebx
    L_528ba6:
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebx
        jz L_528bb9
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebx
    L_528bb9:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebx
        jz L_528f5f
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], ebx
        jmp L_528f5f
    L_528bd5:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        jmp L_528f5f
    L_528be5:
        mov eax, dword ptr [esi + 0x1c]
        xor ebx, ebx
        dec eax
        cmp eax, 0x3
        ja L_528c82
        cmp eax, 0
        je L_528bfb
        cmp eax, 1
        je L_528c10
        cmp eax, 2
        je L_528c3a
        cmp eax, 3
        je L_528c5f
        int 3  // Sprungtabelle 0x528fc8 (4 Einträge), eax vorher geprüft
    L_528bfb:
        mov eax, dword ptr [esi + 0x34]
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        add esp, 0x10
        mov dword ptr [esi + 0x34], ebx
        jmp L_528c82
    L_528c10:
        mov ecx, dword ptr [esi + 0x38]
        push ebx
        push ebx
        push 0x2
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x18]
        push ebx
        push edx
        mov dword ptr [esi + 0x38], ebx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0x14]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x20
        jmp L_528c82
    L_528c3a:
        mov ecx, dword ptr [esi + 0x30]
        push ebx
        push ebx
        push 0x2
        push ecx
        call dword ptr [input_dispatch]
        mov edx, dword ptr [esi + 0x3c]
        push ebx
        push ebx
        push 0x2
        push edx
        mov dword ptr [esi + 0x30], ebx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x3c], ebx
        jmp L_528c82
    L_528c5f:
        mov eax, dword ptr [esi + 0x30]
        push ebx
        push ebx
        push 0x2
        push eax
        call dword ptr [input_dispatch]
        mov ecx, dword ptr [esi + 0x40]
        push ebx
        push ebx
        push 0x2
        push ecx
        mov dword ptr [esi + 0x30], ebx
        call dword ptr [input_dispatch]
        add esp, 0x20
        mov dword ptr [esi + 0x40], ebx
    L_528c82:
        mov eax, dword ptr [esp + 0x38]
        mov dword ptr [esi + 0x1c], eax
        dec eax
        cmp eax, 0x3
        ja L_528d4f
        cmp eax, 0
        je L_528c9a
        cmp eax, 1
        je L_528cc0
        cmp eax, 2
        je L_528cff
        cmp eax, 3
        je L_528d26
        int 3  // Sprungtabelle 0x528fd8 (4 Einträge), eax vorher geprüft
    L_528c9a:
        mov eax, dword ptr [esi]
        push ebx
        push eax
        push ebx
        push edi
        push 0x29
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x14
        mov dword ptr [esi + 0x34], eax
        push ebx
        push 0x1
        push 0x14
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_528f5f
    L_528cc0:
        mov edx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [esi]
        push edx
        push eax
        push ebx
        push edi
        push 0x2a
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr [esi + 0x38], eax
        mov eax, dword ptr [esi + 0x18]
        push 0x1
        push eax
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov ecx, dword ptr [esi + 0x14]
        push ebx
        push ecx
        call dword ptr [input_dispatch_82f_all_4055b0]
        add esp, 0x24
        push ebx
        push 0x1
        push 0x14
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_528f5f
    L_528cff:
        mov ebp, dword ptr [esi]
        xor eax, eax
        push eax
        push ebp
        push ebx
        push edi
        push 0x2c
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr [esi + 0x30], eax
        xor eax, eax
        push eax
        push ebp
        push ebx
        push edi
        push 0x2d
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x28
        mov dword ptr [esi + 0x3c], eax
        jmp L_528d4b
    L_528d26:
        mov ebp, dword ptr [esi]
        xor eax, eax
        push eax
        push ebp
        push ebx
        push edi
        push 0x2c
        call dword ptr [table_instance_new_5379f0]
        mov dword ptr [esi + 0x30], eax
        xor eax, eax
        push eax
        push ebp
        push ebx
        push edi
        push 0x2e
        call dword ptr [table_instance_new_5379f0]
        add esp, 0x28
        mov dword ptr [esi + 0x40], eax
    L_528d4b:
        mov ebp, dword ptr [esp + 0x34]
    L_528d4f:
        push ebx
        push 0x1
        push 0x14
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_528f5f
    L_528d62:
        xor ebx, ebx
        push ebx
        push ebx
        push 0x14
        push edi
        call dword ptr [message_send_to_list_nodata_538220]
        mov eax, dword ptr [esp + 0x48]
        add esp, 0x10
        cmp eax, ebx
        jnz L_528d92
        mov edx, dword ptr [esi]
        mov eax, dword ptr [edx + 0x18]
        push eax
        call dword ptr [slots_swap_best_count6_all_4b0850]
        push ebx
        push 0x1
        push 0x14
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x14
    L_528d92:
        cmp dword ptr [esi + 0x1c], 0x2
        jz L_528f5f
        mov ecx, dword ptr [esi + 0x14]
        push ebx
        push 0x9
        push ecx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        push esi
        call dword ptr [entry_limits_ok_529300]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_528dd7
        mov edx, dword ptr [esi + 0x14]
        push eax
        push 0x9
        push edx
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_528dd7:
        push 0x2
        call dword ptr [table_58cd38_entry]
        mov ecx, dword ptr [eax + 0x4]
        add esp, 0x4
        cmp ecx, 0x1
        jnz L_528f5f
        mov eax, dword ptr [esi + 0x14]
        push 0x1
        push 0x9
        push eax
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        jmp L_528f5f
    L_528e0b:
        mov ecx, dword ptr [esp + 0x38]
        xor ebx, ebx
        push ebx
        push ebx
        push 0x14
        push edi
        mov dword ptr [esi + 0x20], ecx
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_528f5f
    L_528e26:
        mov eax, dword ptr [esi + 0x20]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_528e31:
        mov eax, dword ptr [esi + 0x20]
        cmp eax, -0x1
        jz L_528e50
        mov edx, dword ptr [esi]
        push eax
        mov eax, dword ptr [edx + 0x18]
        push eax
        call dword ptr [slot_by_field40_164_4b03a0]
        add esp, 0x8
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_528e50:
        xor eax, eax
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_528e5a:
        cmp ebp, 0x822
        ja L_528eaa
        jz L_528f5f
        mov eax, ebp
        sub eax, 0x18
        jz L_528e9f
        sub eax, 0x807
        jz L_528e89
        sub eax, 0x2
        jnz L_528f5f
        call dword ptr [call_4f4870_37_52b500]
        jmp L_528f5f
    L_528e89:
        call dword ptr [call_4f4870_38_52b510]
        push 0x0
        push 0x34
        call dword ptr [sound_play_slot_plain_4f4870]
        add esp, 0x8
        jmp L_528f5f
    L_528e9f:
        mov eax, dword ptr [esi + 0x24]
        pop edi
        pop esi
        pop ebp
        pop ebx
        add esp, 0x18
        ret
    L_528eaa:
        mov eax, ebp
        sub eax, 0x823
        jz L_528f03
        sub eax, 0xb
        jz L_528ee6
        sub eax, 0x7e8
        jnz L_528f5f
        mov ecx, dword ptr [esp + 0x38]
        cmp dword ptr [ecx + 0x8], 0x1
        jnz L_528f5f
        mov edx, ecx
        push 0x0
        mov eax, dword ptr [edx + 0xc]
        push eax
        push 0x2
        push edi
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
        jmp L_528f5f
    L_528ee6:
        mov ecx, dword ptr [esp + 0x38]
        mov edx, dword ptr [ecx + 0x10]
        push edx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_528f5f
    L_528f03:
        mov eax, dword ptr [esp + 0x38]
        mov eax, dword ptr [eax + 0x10]
        lea ecx, dword ptr [eax - 0x6]
        cmp ecx, 0xb
        ja L_528f5f
        cmp ecx, 0
        je L_528f19
        cmp ecx, 1
        je L_528f2a
        cmp ecx, 2
        je L_528f3b
        cmp ecx, 3
        je L_528f4c
        cmp ecx, 4
        je L_528f4c
        cmp ecx, 5
        je L_528f5f
        cmp ecx, 6
        je L_528f5f
        cmp ecx, 7
        je L_528f5f
        cmp ecx, 8
        je L_528f5f
        cmp ecx, 9
        je L_528f5f
        cmp ecx, 10
        je L_528f5f
        cmp ecx, 11
        je L_528f4c
        int 3  // Sprungtabelle 0x528fe8 (12 Einträge), ecx vorher geprüft
    L_528f19:
        push 0x0
        push 0x1
        push 0x13
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_528f5f
    L_528f2a:
        push 0x0
        push 0x3
        push 0x13
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_528f5f
    L_528f3b:
        push 0x0
        push 0x4
        push 0x13
        push edi
        call dword ptr [input_dispatch]
        add esp, 0x10
        jmp L_528f5f
    L_528f4c:
        push 0x3ecccccd
        push 0x0
        push eax
        push 0x1
        push edi
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
    L_528f5f:
        mov edx, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x48]
        mov ecx, esp
        mov dword ptr [ecx], ebp
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x3c]
        push ecx
        push edi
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
RE_HOOK(0x528870, entry_28_message_528870, "83 ec 18 53 55 8b 6c 24 2c");

// Nachrichtenfunktion des Tabelleneintrags 0x27 (eingetragen in text_52.cpp, register_entry_27_5293c0), nur als
// Direktwert erreichbar. Ruft u. a. send_15_479fc0, free_block_with_5_fields_51e4b0, node_reparent_list_405710,
// input_dispatch_82f_all_4055b0; Texte ">Destroying_all_DObject_inst", "<Destroying_all_DObject_inst". naked asm 1:1
// aus dem Maschinencode (mit cl übersetzt und Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x529420
__declspec(naked) int __cdecl entry_27_message_529420(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        mov ebx, dword ptr [esp + 0x20]
        push esi
        push edi
        mov eax, dword ptr [ebx + 0x2c]
        mov edi, dword ptr [esp + 0x30]
        cmp edi, 0x821
        mov esi, dword ptr [eax + 0x8]
        ja L_529841
        jz L_52983a
        cmp edi, 0x7
        ja L_52980f
        jz L_5298bf
        mov eax, edi
        dec eax
        jz L_52952a
        dec eax
        jnz L_5298bf
        push 0x0
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [esi + 0x28]
        add esp, 0x4
        test eax, eax
        jz L_529486
        push eax
        call dword ptr [free_block_with_5_fields_51e4b0]
        add esp, 0x4
        mov dword ptr [esi + 0x28], 0x0
    L_529486:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax]
        push ecx
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x14]
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [esi]
        push 0x0
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x14]
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x10
        test eax, eax
        jz L_5294c7
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], 0x0
    L_5294c7:
        mov eax, dword ptr [esi + 0x8]
        test eax, eax
        jz L_5294de
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], 0x0
    L_5294de:
        mov eax, dword ptr [esi + 0x4]
        test eax, eax
        jz L_5294f5
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], 0x0
    L_5294f5:
        push 0x58b8b8
        call dword ptr [bt_log]
        call dword ptr [engine_noop]
        call dword ptr [spw_types_release_all_546fc0]
        call dword ptr [engine_noop]
        call dword ptr [spw_types_recreate_532c90]
        call dword ptr [engine_noop]
        push 0x58b884
        call dword ptr [bt_log]
        add esp, 0x8
        jmp L_5298bf
    L_52952a:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        push 0x0
        call dword ptr [input_dispatch_17_47a170]
        mov eax, dword ptr [esp + 0x3c]
        add esp, 0x8
        mov dword ptr [esi], eax
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x14]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fchs
        fstp dword ptr [esp + 0x18]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x10]
        fmul dword ptr ds:[0x55c308]
        fstp dword ptr [esp + 0xc]
        call dword ptr [sub_402450]
        fld dword ptr [eax + 0x14]
        fmul dword ptr ds:[0x55c308]
        push 0x0
        push 0x0
        push 0x0
        fstp dword ptr [esp + 0x1c]
        call dword ptr [sub_402450]
        push eax
        push 0x0
        lea ecx, dword ptr [esp + 0x20]
        push 0x0
        lea edx, dword ptr [esp + 0x2c]
        push ecx
        push edx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov ecx, dword ptr [ebx + 0x2c]
        push ecx
        push 0x0
        push 0x5298f0
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push 0x0
        push 0x1
        push ebx
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0xc], eax
        add esp, 0x48
        mov eax, dword ptr [edx + 0x18]
        add eax, 0xd8
        push eax
        call dword ptr [table_596478_entry_by_name_4f03e0]
        mov ecx, dword ptr [esi]
        mov dword ptr [esi + 0x1c], eax
        mov edx, dword ptr [ecx + 0x10]
        mov eax, dword ptr [edx + 0x10]
        mov edi, dword ptr [eax + 0x14]
        push 0x1
        push edi
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        push edi
        call dword ptr [input_dispatch_82f_all_4055b0]
        push ebx
        push edi
        call dword ptr [node_reparent_list_405710]
        fild dword ptr [edi + 0xc]
        add esp, 0x18
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        fild dword ptr [edi + 0x8]
        push ecx
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp]
        push edi
        call dword ptr [rect_update_all_405600]
        add esp, 0xc
        call dword ptr [global_5bb1a4_get]
        cmp eax, 0x1
        jnz L_529686
        push 0x0
        push 0x1a
        push edi
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_529686:
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 0x1c]
        add ecx, 0xa8
        push ecx
        push edx
        call dword ptr [mission_interface_file_read_52b5d0]
        mov eax, dword ptr [esi]
        mov ecx, dword ptr [eax + 0x18]
        push ecx
        push esi
        call dword ptr [unit_slots_apply_types_529aa0]
        call dword ptr [sub_402450]
        push eax
        push 0x58b86c
        call dword ptr [call_53a030_zero_53a010]
        mov edx, dword ptr [esi + 0x1c]
        mov dword ptr [esi + 0x14], eax
        mov ecx, dword ptr [edx + 0x14]
        push ecx
        push eax
        call dword ptr [list_4_find_by_name_539ed0]
        mov dword ptr [esi + 0x18], eax
        call dword ptr [renderer_table]
        push 0x58b868
        call dword ptr [eax + 0x80]
        call dword ptr [renderer_table]
        mov edx, dword ptr [esi + 0x1c]
        mov ecx, dword ptr [edx + 0x10]
        push ecx
        call dword ptr [eax + 0x84]
        mov edx, dword ptr [esi + 0x1c]
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0x58b83c
        call dword ptr [bt_log]
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [ecx + 0x1c]
        push edx
        call dword ptr [heap_free_4aee60]
        call dword ptr [icon_tables_load_4ae7e0]
        mov ecx, dword ptr [esi]
        push 0x58b814
        mov dword ptr [ecx + 0x1c], eax
        call dword ptr [bt_log]
        mov edx, dword ptr [esi + 0x18]
        push 0x1
        push 0x0
        push edx
        call dword ptr [list_58_find_next_by_key_539f20]
        mov dword ptr [esi + 0x24], eax
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x44
        mov ecx, dword ptr [eax + 0x4]
        push ecx
        call dword ptr [mission_text_load_51e130]
        add esp, 0x4
        mov dword ptr [esi + 0x28], eax
        test eax, eax
        jz L_52979b
        mov ecx, dword ptr [esi + 0x24]
        mov edx, dword ptr [eax + 0xc]
        push ecx
        fild dword ptr [ecx + 0x18]
        fstp dword ptr [esp]
        fild dword ptr [ecx + 0x14]
        push ecx
        fstp dword ptr [esp]
        push edx
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [text_lines_while_below_538d70]
        mov ecx, dword ptr [esi + 0x28]
        mov edi, eax
        mov eax, dword ptr [esi + 0x24]
        add esp, 0xc
        mov edx, dword ptr [ecx + 0x4]
        fild dword ptr [eax + 0x14]
        fstp dword ptr [esp]
        push edx
        push 0x0
        call dword ptr [font_get_402d70]
        add esp, 0x4
        push eax
        call dword ptr [repeat_538a30_until_done_538d30]
        add esp, 0xc
        cmp eax, edi
        mov dword ptr [esi + 0x20], eax
        jle L_52979b
        sub eax, edi
        mov dword ptr [esi + 0x20], eax
    L_52979b:
        push ebx
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [esi + 0x1c]
        add esp, 0x4
        mov eax, dword ptr [eax + 0xc]
        sub eax, 0x0
        jz L_5297c3
        dec eax
        jz L_5297bc
        dec eax
        jnz L_5297ca
        mov esi, 0x5
        jmp L_5297ce
    L_5297bc:
        mov esi, 0x4
        jmp L_5297ce
    L_5297c3:
        mov esi, 0x3
        jmp L_5297ce
    L_5297ca:
        mov esi, dword ptr [esp + 0x28]
    L_5297ce:
        call dword ptr [sound_stream_close_all_4f5230]
        push esi
        call dword ptr [sound_channel_id_4f5320]
        add esp, 0x4
        cmp eax, -0x1
        jnz L_5297ea
        push esi
        call dword ptr [sound_stream_play_4f5260]
        add esp, 0x4
    L_5297ea:
        push 0x3ecccccd
        push 0x3f800000
        push 0x0
        push 0x0
        push ebx
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        call dword ptr [frame_stats_warmup]
        mov edi, dword ptr [esp + 0x30]
        jmp L_5298bf
    L_52980f:
        cmp edi, 0x8
        jz L_52982a
        cmp edi, 0x81f
        jnz L_5298bf
        call dword ptr [call_4f4870_38_52b510]
        jmp L_5298bf
    L_52982a:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        jmp L_5298bf
    L_52983a:
        call dword ptr [call_4f4870_37_52b500]
        jmp L_5298bf
    L_529841:
        cmp edi, 0x82e
        ja L_52989a
        jz L_52987d
        mov eax, edi
        sub eax, 0x822
        jz L_5298bf
        dec eax
        jnz L_5298bf
        mov ecx, dword ptr [esp + 0x34]
        mov eax, dword ptr [ecx + 0x10]
        cmp eax, 0x1a
        jl L_5298bf
        cmp eax, 0x1c
        jg L_5298bf
        push 0x3ecccccd
        push 0x0
        push eax
        push 0x1
        push ebx
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_5298bf
    L_52987d:
        mov edx, dword ptr [esp + 0x34]
        mov eax, dword ptr [edx + 0x10]
        push eax
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_5298bf
    L_52989a:
        cmp edi, 0x1016
        jnz L_5298bf
        mov ecx, dword ptr [esp + 0x34]
        cmp dword ptr [ecx + 0x8], 0x1
        jnz L_5298bf
        mov edx, ecx
        push 0x0
        mov eax, dword ptr [edx + 0xc]
        push eax
        push 0x2
        push ebx
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_5298bf:
        mov edx, dword ptr [esp + 0x34]
        sub esp, 0xc
        mov eax, dword ptr [esp + 0x44]
        mov ecx, esp
        mov dword ptr [ecx], edi
        mov dword ptr [ecx + 0x4], edx
        mov dword ptr [ecx + 0x8], eax
        mov ecx, dword ptr [esp + 0x38]
        push ecx
        push ebx
        call dword ptr [message_on_2_release_notify_538140]
        add esp, 0x14
        pop edi
        pop esi
        pop ebx
        add esp, 0x18
        ret
    }
}
RE_HOOK(0x529420, entry_27_message_529420, "83 ec 18 53 8b 5c 24 20");

// Nachrichtenfunktion des Tabelleneintrags 0x23 (eingetragen in text_52.cpp, register_entry_23_529ba0), nur als
// Direktwert erreichbar. Ruft u. a. message_deliver_814_404300, sound_stream_close_all_4f5230, send_15_479fc0,
// obj_free_with_slots_4aee70; Texte "platoons/inplay.plt". naked asm 1:1 aus dem Maschinencode (mit cl übersetzt und
// Befehl für Befehl gegen die Exe verglichen).
// FUNCTION: STTA 0x529c00
__declspec(naked) int __cdecl entry_23_message_529c00(void* /*self*/, int /*a2*/, uint32_t /*msg*/, void* /*data*/,
                                                      void* /*a5*/) {
    __asm {
        sub esp, 0x18
        push ebx
        push ebp
        mov ebp, dword ptr [esp + 0x24]
        push esi
        push edi
        mov edi, dword ptr [esp + 0x34]
        mov eax, dword ptr [ebp + 0x2c]
        cmp edi, 0x821
        mov esi, dword ptr [eax + 0x8]
        ja L_529f4c
        jz L_529f45
        cmp edi, 0x7
        ja L_529f1a
        jz L_529fca
        mov eax, edi
        dec eax
        jz L_529cec
        dec eax
        jnz L_529fca
        push 0x1
        call dword ptr [message_deliver_814_404300]
        mov eax, dword ptr [esp + 0x3c]
        add esp, 0x4
        cmp eax, 0x1
        jz L_529c63
        cmp eax, 0x3
        jz L_529c63
        call dword ptr [sound_stream_close_all_4f5230]
    L_529c63:
        xor ebx, ebx
        push ebx
        call dword ptr [send_15_479fc0]
        mov eax, dword ptr [esi + 0x14]
        add esp, 0x4
        cmp eax, ebx
        jz L_529c81
        push eax
        call dword ptr [obj_free_with_slots_4aee70]
        add esp, 0x4
        mov dword ptr [esi + 0x14], ebx
    L_529c81:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [eax + 0x10]
        mov ecx, dword ptr [eax]
        push ecx
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x4]
        push ecx
        call dword ptr [node_reparent_list_405710]
        mov edx, dword ptr [esi]
        push ebx
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x10]
        mov edx, dword ptr [ecx + 0x4]
        push edx
        call dword ptr [input_dispatch_82f_all_4055b0]
        mov eax, dword ptr [esi + 0xc]
        add esp, 0x10
        cmp eax, ebx
        jz L_529cbd
        push eax
        call dword ptr [timer_delete]
        add esp, 0x4
        mov dword ptr [esi + 0xc], ebx
    L_529cbd:
        mov eax, dword ptr [esi + 0x8]
        cmp eax, ebx
        jz L_529cd0
        push eax
        call dword ptr [node_delete_535cc0]
        add esp, 0x4
        mov dword ptr [esi + 0x8], ebx
    L_529cd0:
        mov eax, dword ptr [esi + 0x4]
        cmp eax, ebx
        jz L_529fca
        push eax
        call dword ptr [view_node_destroy_535f00]
        add esp, 0x4
        mov dword ptr [esi + 0x4], ebx
        jmp L_529fca
    L_529cec:
        push 0x1
        call dword ptr [message_deliver_814_404300]
        xor ebx, ebx
        push ebx
        call dword ptr [input_dispatch_17_47a170]
        push 0x1
        call dword ptr [swap_5b1cd0_47a520]
        push 0x1
        call dword ptr [swap_5b1cd4_47a540]
        push ebx
        call dword ptr [input_dispatch_14_479fe0]
        mov eax, dword ptr [esp + 0x4c]
        add esp, 0x14
        mov dword ptr [esi], eax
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
        push ebx
        push ebx
        push ebx
        fstp dword ptr [esp + 0x20]
        call dword ptr [sub_402450]
        push eax
        push ebx
        lea ecx, dword ptr [esp + 0x24]
        push ebx
        lea edx, dword ptr [esp + 0x30]
        push ecx
        push edx
        push 0x41200000
        push 0x7
        call dword ptr [table_560990_entry]
        mov eax, dword ptr [eax + 0x10]
        add esp, 0x4
        push eax
        call dword ptr [view_node_create_535ce0]
        mov dword ptr [esi + 0x4], eax
        mov ecx, dword ptr [ebp + 0x2c]
        push ecx
        push ebx
        push 0x52a000
        push eax
        call dword ptr [sorted_entry_add_38_535c60]
        push 0x1
        push ebx
        push 0x1
        push ebp
        mov dword ptr [esi + 0x8], eax
        call dword ptr [timer_add_537610]
        mov edx, dword ptr [esi]
        mov dword ptr [esi + 0xc], eax
        add esp, 0x48
        mov eax, dword ptr [edx + 0x10]
        mov ecx, dword ptr [eax + 0x10]
        push 0x1
        mov edi, dword ptr [ecx + 0x4]
        push edi
        call dword ptr [obj_set_flag4_list_4056a0]
        push 0x1
        push edi
        call dword ptr [input_dispatch_82f_all_4055b0]
        push ebp
        push edi
        call dword ptr [node_reparent_list_405710]
        fild dword ptr [edi + 0xc]
        add esp, 0x14
        fsubr dword ptr ds:[0x55c964]
        fstp dword ptr [esp]
        fild dword ptr [edi + 0x8]
        push ecx
        fsubr dword ptr ds:[0x55c960]
        fstp dword ptr [esp]
        push edi
        call dword ptr [rect_update_all_405600]
        mov eax, dword ptr ds:[0x5d2230]
        add esp, 0xc
        cmp eax, ebx
        jnz L_529e41
        push ebx
        push 0x1
        push edi
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
    L_529e41:
        push ebx
        call dword ptr [global_5bb1a4_exchange]
        push 0x58b8ec
        call dword ptr [global_5bb1a8_set]
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [file_exists]
        add esp, 0xc
        cmp eax, 0x1
        jnz L_529e8c
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [ini_uuid_check_4af3b0]
        add esp, 0x4
        cmp eax, 0x1
        jnz L_529e8c
        call dword ptr [global_5bb1a8_addr]
        push eax
        call dword ptr [fn_4af440]
        add esp, 0x4
        mov dword ptr [esi + 0x14], eax
        push 0x1
        jmp L_529e90
    L_529e8c:
        mov dword ptr [esi + 0x14], ebx
        push ebx
    L_529e90:
        push ebx
        push edi
        call dword ptr [list_find_obj_by_10_405530]
        add esp, 0x8
        push eax
        call dword ptr [obj_set_flag4_4056e0]
        add esp, 0x8
        push ebp
        call dword ptr [send_15_479fc0]
        push ebx
        call dword ptr [table_58cd38_entry]
        push -0x1
        mov dword ptr [eax + 0x14], ebx
        call dword ptr [next_known_key_index_52a3a0]
        push ebx
        mov esi, eax
        call dword ptr [table_58cd38_entry]
        push ebx
        mov dword ptr [eax + 0x14], esi
        call dword ptr [table_58cd38_entry]
        push 0x1
        mov dword ptr [eax + 0x4], ebx
        call dword ptr [table_58cd38_entry]
        push 0x2
        mov dword ptr [eax + 0x4], ebx
        call dword ptr [table_58cd38_entry]
        push 0x3
        mov dword ptr [eax + 0x4], ebx
        call dword ptr [table_58cd38_entry]
        mov dword ptr [eax + 0x4], ebx
        call dword ptr [sound_stream_close_all_4f5230]
        push 0x6
        call dword ptr [sound_stream_play_4f5260]
        push 0x3ecccccd
        push 0x3f800000
        push ebx
        push ebx
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x38
        call dword ptr [frame_stats_warmup]
        mov edi, dword ptr [esp + 0x34]
        jmp L_529fca
    L_529f1a:
        cmp edi, 0x8
        jz L_529f35
        cmp edi, 0x81f
        jnz L_529fca
        call dword ptr [call_4f4870_38_52b510]
        jmp L_529fca
    L_529f35:
        call dword ptr [frame_seconds_get]
        fadd dword ptr [esi + 0x10]
        fstp dword ptr [esi + 0x10]
        jmp L_529fca
    L_529f45:
        call dword ptr [call_4f4870_37_52b500]
        jmp L_529fca
    L_529f4c:
        cmp edi, 0x82e
        ja L_529fa5
        jz L_529f88
        mov eax, edi
        sub eax, 0x822
        jz L_529fca
        dec eax
        jnz L_529fca
        mov edx, dword ptr [esp + 0x38]
        xor ebx, ebx
        mov eax, dword ptr [edx + 0x10]
        cmp eax, ebx
        jl L_529fca
        cmp eax, 0x5
        jg L_529fca
        push 0x3ecccccd
        push ebx
        push eax
        push 0x1
        push ebp
        call dword ptr [input_dispatch_1014_p4_404210]
        add esp, 0x14
        jmp L_529fca
    L_529f88:
        mov eax, dword ptr [esp + 0x38]
        mov ecx, dword ptr [eax + 0x10]
        push ecx
        push 0xd8
        call dword ptr [locale_get_string_offset]
        push eax
        call dword ptr [call_47a170_47a510]
        add esp, 0xc
        jmp L_529fca
    L_529fa5:
        cmp edi, 0x1016
        jnz L_529fca
        mov edx, dword ptr [esp + 0x38]
        cmp dword ptr [edx + 0x8], 0x1
        jnz L_529fca
        mov eax, edx
        push 0x0
        mov ecx, dword ptr [eax + 0xc]
        push ecx
        push 0x2
        push ebp
        call dword ptr [message_queue_add_norc_5381f0]
        add esp, 0x10
    L_529fca:
        mov eax, dword ptr [esp + 0x38]
        sub esp, 0xc
        mov ecx, dword ptr [esp + 0x48]
        mov edx, esp
        mov dword ptr [edx], edi
        mov dword ptr [edx + 0x4], eax
        mov dword ptr [edx + 0x8], ecx
        mov edx, dword ptr [esp + 0x3c]
        push edx
        push ebp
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
RE_HOOK(0x529c00, entry_23_message_529c00, "83 ec 18 53 55 8b 6c 24 24");
